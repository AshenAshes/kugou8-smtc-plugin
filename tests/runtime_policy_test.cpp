#include "../src/runtime_policy.h"

#include <array>
#include <iostream>

int wmain() {
    using plugin::ProcessRole;
    plugin::TimelinePolicy policy;
    int updates = 0;
    for (int i = 0; i < 7200; ++i) {
        if (policy.Due(i / 2, 4000, true, i * 500ULL)) {
            ++updates;
            policy.Sent(i / 2, 4000, true, i * 500ULL);
        }
    }
    if (updates != 3600 || !policy.Due(40, 4000, true, 3600000) ||
        !policy.Due(3590, 4000, false, 3600000)) return 80;
    policy.Sent(40, 4000, false, 3600000);
    if (policy.Due(40, 4000, false, 7200000) ||
        !policy.Due(41, 4000, false, 7200000) ||
        !policy.Due(40, 4000, true, 7200000)) return 81;
    policy.ObserveThreads(95);
    if (policy.Reduced()) return 84;
    policy.ObserveThreads(96);
    policy.ObserveThreads(0);
    policy.ObserveThreads(86);
    if (!policy.Reduced() || policy.Throttled()) return 85;
    policy.Reset();
    int reduced_updates = 0;
    for (int i = 0; i < 7200; ++i) {
        if (policy.Due(i / 2, 4000, true, i * 500ULL)) {
            ++reduced_updates;
            policy.Sent(i / 2, 4000, true, i * 500ULL);
        }
    }
    if (reduced_updates != 720 ||
        !policy.Due(100, 4000, true, 3595500) ||
        !policy.Due(3800, 4000, true, 3595500) ||
        !policy.Due(3595, 4000, false, 3595500) ||
        !policy.Due(3595, 4100, true, 3595500)) return 86;
    policy.ObserveThreads(119);
    if (policy.Throttled()) return 87;
    policy.ObserveThreads(120);
    policy.ObserveThreads(0);
    policy.ObserveThreads(110);
    if (!policy.Throttled() || policy.Due(0, 100, false, 3600000)) return 82;
    policy.ObserveThreads(95);
    policy.Reset();
    if (policy.Throttled() || !policy.Due(40, 4000, false, 7200000)) return 83;
    if (!policy.Reduced()) return 88;
    policy.Sent(40, 4000, true, 7200000);
    if (policy.Due(41, 4000, true, 7201000)) return 89;
    policy.ObserveThreads(85);
    if (policy.Reduced() || !policy.Due(41, 4000, true, 7201000)) return 90;
    std::cout << "Reduced cadence updates: " << reduced_updates << "\n";
    std::cout << "Timeline simulation: 7200 polls -> " << updates << " updates; pressure test passed.\n";

    if (plugin::ClassifyProcessPath(
            L"C:\\Program Files (x86)\\KuGou\\KGMusic\\KuGou.exe") !=
        ProcessRole::publisher) {
        std::wcerr << L"FAIL: verified playback process was not publisher\n";
        return 1;
    }
    if (plugin::ClassifyProcessPath(
            L"C:\\Program Files (x86)\\KuGou\\KGMusic\\8.3.97.21592\\KuGou.exe") !=
        ProcessRole::metadata_provider) {
        std::wcerr << L"FAIL: verified UI process was not metadata provider\n";
        return 2;
    }
    if (plugin::ClassifyProcessPath(
            L"C:\\Program Files (x86)\\KuGou\\KGMusic\\helper.exe") !=
            ProcessRole::disabled ||
        plugin::ClassifyProcessPath(L"") != ProcessRole::disabled ||
        plugin::ClassifyProcessPath(
            L"C:\\Temp\\KuGou.exe") != ProcessRole::disabled) {
        std::wcerr << L"FAIL: unknown process did not fail closed\n";
        return 3;
    }

    if (plugin::PlaybackStateForActivity(
            plugin::AudioActivity::unavailable).has_value()) {
        std::wcerr << L"FAIL: unavailable audio was published as paused\n";
        return 4;
    }
    if (plugin::PlaybackStateForActivity(plugin::AudioActivity::active) !=
            true ||
        plugin::PlaybackStateForActivity(plugin::AudioActivity::inactive) !=
            false) {
        std::wcerr << L"FAIL: known audio states were mapped incorrectly\n";
        return 5;
    }

    plugin::MetadataScanBackoff backoff;
    const std::array<std::uint32_t, 7> expected = {
        2000, 2000, 2000, 5000, 10000, 30000, 30000};
    for (const auto delay : expected) {
        if (backoff.RecordFailure() != delay) {
            std::wcerr << L"FAIL: metadata scan did not back off\n";
            return 6;
        }
    }
    backoff.Reset();
    if (backoff.RecordFailure() != 2000) {
        std::wcerr << L"FAIL: metadata scan backoff did not reset\n";
        return 7;
    }

    for (const long error : {E_OUTOFMEMORY,
             HRESULT_FROM_WIN32(ERROR_NOT_ENOUGH_MEMORY),
             HRESULT_FROM_WIN32(ERROR_NO_SYSTEM_RESOURCES),
             HRESULT_FROM_WIN32(ERROR_NOT_ENOUGH_QUOTA)}) {
        if (!plugin::IsResourceAllocationFailure(error)) { return 8; }
    }
    if (plugin::IsResourceAllocationFailure(S_OK) ||
        plugin::IsResourceAllocationFailure(E_ACCESSDENIED)) { return 9; }

    std::wcout << L"PASS: runtime failure policies are safe\n";
    return 0;
}
