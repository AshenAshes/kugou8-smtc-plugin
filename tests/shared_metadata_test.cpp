#include "../src/shared_metadata.h"

#include <windows.h>

#include <array>
#include <atomic>
#include <iostream>
#include <optional>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

static_assert(std::is_same_v<
              decltype(std::declval<const plugin::SharedMetadata&>().Read()),
              std::optional<std::wstring>>);

int wmain() {
    const std::wstring suffix =
        L".Test." + std::to_wstring(GetCurrentProcessId());
    plugin::SharedMetadata channel(suffix.c_str());
    if (!channel.Open()) {
        std::wcerr << L"FAIL: isolated shared metadata did not open\n";
        return 1;
    }

    const auto initial = channel.Read();
    if (!initial.has_value() || !initial->empty()) {
        std::wcerr << L"FAIL: initial snapshot was not a valid empty value\n";
        return 2;
    }

    plugin::SharedMetadata peer(suffix.c_str());
    if (!peer.Open()) return 10;
    const auto check = [&](int pos, int total, const wchar_t* expected) {
        channel.UpdateLegacyTime(pos, total);
        return std::wstring(peer.LegacyTime()) == expected;
    };
    if (!check(53, 290, L"00:53/04:50") || !check(53, 290, L"00:53/04:50") ||
        !check(3601, 7202, L"01:00:01/02:00:02") ||
        !check(0, 3600, L"00:00:00/01:00:00") ||
        !check(4, 4, L"00:04/00:04") || !check(5, 4, L"") ||
        !check(-1, 1, L"") || !check(0, 86401, L"") ||
        !check(0, 60, L"00:00/01:00") || !check(0, 0, L"")) return 11;

    channel.PublishLegacy(L"Artist - Test", true, 125, 322);
    if (std::wstring(peer.LegacyTime()) != L"02:05/05:22") return 12;
    channel.PublishLegacy(L"", false, 0, 0);
    if (*peer.LegacyTime()) return 13;
    constexpr size_t kWriterCount = 6;
    std::array<std::wstring, kWriterCount> values;
    for (size_t index = 0; index < values.size(); ++index) {
        values[index] = L"writer-" + std::to_wstring(index) + L":" +
                        std::wstring(480, static_cast<wchar_t>(L'A' + index));
    }

    std::atomic<bool> start{false};
    std::atomic<unsigned> running{kWriterCount};
    std::vector<std::thread> writers;
    for (size_t index = 0; index < values.size(); ++index) {
        writers.emplace_back([&, index] {
            while (!start.load(std::memory_order_acquire)) {
                SwitchToThread();
            }
            for (int iteration = 0; iteration < 3000; ++iteration) {
                channel.Publish(values[index]);
            }
            running.fetch_sub(1, std::memory_order_release);
        });
    }

    start.store(true, std::memory_order_release);
    bool torn_value = false;
    while (running.load(std::memory_order_acquire) != 0) {
        const auto snapshot = channel.Read();
        if (!snapshot.has_value() || snapshot->empty()) {
            continue;
        }
        bool valid = false;
        for (const auto& expected : values) {
            if (*snapshot == expected) {
                valid = true;
                break;
            }
        }
        if (!valid) {
            torn_value = true;
            break;
        }
    }
    for (auto& writer : writers) {
        writer.join();
    }
    if (torn_value) {
        std::wcerr << L"FAIL: reader observed a torn multi-writer value\n";
        return 3;
    }

    const auto final_snapshot = channel.Read();
    if (!final_snapshot.has_value() || final_snapshot->empty()) {
        std::wcerr << L"FAIL: final shared snapshot was unavailable\n";
        return 4;
    }

    std::wcout << L"PASS: shared metadata serializes writers and preserves read failures\n";
    return 0;
}
