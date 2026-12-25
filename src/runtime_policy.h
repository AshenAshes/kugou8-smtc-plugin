#pragma once

#include "audio_session.h"

#include <cstdint>
#include <optional>
#include <string>

namespace plugin {

// Poll locally at 500 ms. Publish only transitions, seeks and occasional
// corrections. Record the sample only after Windows accepts it.
class TimelinePolicy {
public:
    bool Due(std::int64_t pos, std::int64_t duration, bool playing,
             std::uint64_t now) const noexcept {
        if (!valid_ || duration != duration_ || playing != playing_) return true;
        if (pos == pos_) return false;
        const auto elapsed = now - at_;
        const auto expected = playing ? static_cast<std::int64_t>(elapsed / 1000) : 0;
        const auto drift = pos - pos_ - expected;
        return !playing || pos < pos_ || drift > 2 || drift < -2 ||
               pos == duration || elapsed >= 10000;
    }
    void Sent(std::int64_t pos, std::int64_t duration, bool playing,
              std::uint64_t now) noexcept {
        valid_ = true; pos_ = pos; duration_ = duration; playing_ = playing; at_ = now;
    }
    void Reset() noexcept { valid_ = false; }
    bool Throttled() const noexcept { return throttled_; }
    void ObserveThreads(unsigned count) noexcept {
        if (count >= 120) throttled_ = true;
        if (count > 0 && count <= 95) throttled_ = false;
    }
private:
    bool valid_ = false, playing_ = false, throttled_ = false;
    std::int64_t pos_ = 0, duration_ = 0;
    std::uint64_t at_ = 0;
};

enum class ProcessRole {
    publisher,
    metadata_provider,
    disabled,
};

ProcessRole ClassifyProcessPath(const std::wstring& executable_path);
std::optional<bool> PlaybackStateForActivity(AudioActivity activity);
bool IsResourceAllocationFailure(long error) noexcept;

class MetadataScanBackoff final {
public:
    std::uint32_t RecordFailure() noexcept;
    void Reset() noexcept;

private:
    unsigned failure_count_ = 0;
};

}  // namespace plugin
