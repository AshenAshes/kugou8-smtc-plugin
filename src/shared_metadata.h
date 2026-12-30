#pragma once

#include <windows.h>

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace plugin {

class SharedMetadata final {
public:
    explicit SharedMetadata(const wchar_t* object_name_suffix = nullptr) noexcept;
    ~SharedMetadata();

    SharedMetadata(const SharedMetadata&) = delete;
    SharedMetadata& operator=(const SharedMetadata&) = delete;

    bool Open() noexcept;
    // Single writer (publisher only). The text is visible in both mapped views.
    void UpdateLegacyTime(std::int64_t position, std::int64_t duration) noexcept;
    void PublishLegacy(const std::wstring& title, bool playing,
                       std::int64_t position, std::int64_t duration) noexcept;
    const wchar_t* LegacyTime() const noexcept;
    void Publish(const std::wstring& title) noexcept;
    std::optional<std::wstring> Read() const;

private:
    struct Block;

    HANDLE mapping_ = nullptr;
    HANDLE writer_mutex_ = nullptr;
    Block* block_ = nullptr;
    std::array<wchar_t, 128> mapping_name_{};
    std::array<wchar_t, 128> writer_mutex_name_{};
};

}  // namespace plugin
