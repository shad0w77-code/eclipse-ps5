/*
 * ps5-native-app-boilerplate - Eclipse post-session bitrate advisor.
 * Copyright (C) 2026 shad0w77-code
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "app_storage.hpp"
#include "moonlight_config.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace eclipse
{

struct BitrateAdvice
{
    bool valid = false;
    std::uint32_t current_mbps = 0;
    std::uint32_t suggested_mbps = 0;
    std::uint32_t avg_loss_x100 = 0;
    std::uint32_t stutters_per_min = 0;
    std::uint32_t seconds_near_budget = 0;
};

// Watches a streaming session once per second and, after at least two minutes,
// suggests a conservative bitrate adjustment capped to PS5 decoder limits.
class BitrateAdvisor
{
  public:
    static constexpr std::uint32_t kMinSamples = 120u;
    static constexpr std::uint32_t kMinMbps = 10u;

    void reset(std::uint32_t target_mbps, std::uint32_t video_codec,
               std::uint32_t stream_resolution, std::uint32_t stream_fps)
    {
        target_mbps_ = target_mbps;
        video_codec_ = video_codec;
        stream_resolution_ = stream_resolution;
        stream_fps_ = stream_fps;
        samples_ = 0;
        loss_sum_ = 0.0;
        stutters_ = 0;
        seconds_near_budget_ = 0;
    }

    void record_second(float loss_pct, std::uint32_t stutters, float actual_mbps)
    {
        if (target_mbps_ == 0u)
            return;
        ++samples_;
        if (loss_pct > 0.0f)
            loss_sum_ += static_cast<double>(loss_pct);
        stutters_ += stutters;
        if (actual_mbps >= static_cast<float>(target_mbps_) * 0.9f)
            ++seconds_near_budget_;
    }

    BitrateAdvice evaluate() const
    {
        BitrateAdvice advice{};
        if (samples_ < kMinSamples || target_mbps_ == 0u)
            return advice;

        const float avg_loss = static_cast<float>(loss_sum_ / static_cast<double>(samples_));
        const float stutters_per_min =
            static_cast<float>(stutters_) * 60.0f / static_cast<float>(samples_);

        std::uint32_t suggested = 0;
        if (avg_loss > 1.0f || stutters_per_min > 6.0f)
        {
            const long rounded = std::lround(static_cast<float>(target_mbps_) * 0.8f / 5.0f) * 5L;
            suggested = rounded > 0 ? static_cast<std::uint32_t>(rounded) : 0u;
        }
        else if (avg_loss < 0.2f && stutters_per_min < 1.0f &&
                 seconds_near_budget_ * 10u >= samples_)
        {
            const long rounded = std::lround(static_cast<float>(target_mbps_) * 1.25f / 5.0f) * 5L;
            suggested = rounded > 0 ? static_cast<std::uint32_t>(rounded) : 0u;
        }
        else
        {
            return advice;
        }

        suggested = std::clamp(suggested, kMinMbps, max_safe_mbps());
        const std::uint32_t diff =
            suggested > target_mbps_ ? suggested - target_mbps_ : target_mbps_ - suggested;
        if (diff < 5u)
            return advice;

        advice.valid = true;
        advice.current_mbps = target_mbps_;
        advice.suggested_mbps = suggested;
        advice.avg_loss_x100 = static_cast<std::uint32_t>(std::lround(avg_loss * 100.0f));
        advice.stutters_per_min = static_cast<std::uint32_t>(std::lround(stutters_per_min));
        advice.seconds_near_budget = seconds_near_budget_;
        return advice;
    }

    std::uint32_t samples() const
    {
        return samples_;
    }

  private:
    std::uint32_t max_safe_mbps() const
    {
        if (video_codec_ == MOONLIGHT_VIDEO_CODEC_PYROWAVE)
            return 500u;
        if (stream_resolution_ == MOONLIGHT_STREAM_RESOLUTION_2160P)
        {
            if (video_codec_ == MOONLIGHT_VIDEO_CODEC_H264)
                return 80u;
            if (stream_fps_ >= MOONLIGHT_STREAM_FPS_120)
                return 80u;
            return 115u;
        }
        return 150u;
    }

    std::uint32_t target_mbps_ = 0;
    std::uint32_t video_codec_ = 0;
    std::uint32_t stream_resolution_ = 0;
    std::uint32_t stream_fps_ = 60;
    std::uint32_t samples_ = 0;
    double loss_sum_ = 0.0;
    std::uint32_t stutters_ = 0;
    std::uint32_t seconds_near_budget_ = 0;
};

struct AdviceDiskRecord
{
    char magic[4];
    std::uint32_t version;
    std::uint32_t current_mbps;
    std::uint32_t suggested_mbps;
    std::uint32_t avg_loss_x100;
    std::uint32_t stutters_per_min;
    std::uint32_t seconds_near_budget;
};

inline bool save_bitrate_advice(const BitrateAdvice &advice)
{
    if (!advice.valid || advice.suggested_mbps == 0u ||
        advice.suggested_mbps == advice.current_mbps)
        return false;

    const auto path = storage::setting_file("eclipse-advisor.bin");
    const auto tmp = path + ".tmp";
    FILE *file = std::fopen(tmp.c_str(), "wb");
    if (!file)
        return false;

    const AdviceDiskRecord record{
        {'E', 'C', 'A', '1'},       1u,
        advice.current_mbps,        advice.suggested_mbps,
        advice.avg_loss_x100,       advice.stutters_per_min,
        advice.seconds_near_budget,
    };
    const bool ok = std::fwrite(&record, sizeof(record), 1, file) == 1;
    const int closed = std::fclose(file);
    if (!ok || closed != 0 || std::rename(tmp.c_str(), path.c_str()) != 0)
    {
        std::remove(tmp.c_str());
        return false;
    }
    return true;
}

inline bool take_bitrate_advice(BitrateAdvice *out)
{
    if (!out)
        return false;
    *out = BitrateAdvice{};

    const auto path = storage::setting_file("eclipse-advisor.bin");
    FILE *file = std::fopen(path.c_str(), "rb");
    if (!file)
        return false;

    AdviceDiskRecord record{};
    const bool read_ok = std::fread(&record, sizeof(record), 1, file) == 1;
    std::fclose(file);
    (void)std::remove(path.c_str());

    if (!read_ok || record.magic[0] != 'E' || record.magic[1] != 'C' || record.magic[2] != 'A' ||
        record.magic[3] != '1' || record.version != 1u || record.suggested_mbps == 0u)
    {
        return false;
    }

    out->valid = true;
    out->current_mbps = record.current_mbps;
    out->suggested_mbps = record.suggested_mbps;
    out->avg_loss_x100 = record.avg_loss_x100;
    out->stutters_per_min = record.stutters_per_min;
    out->seconds_near_budget = record.seconds_near_budget;
    return true;
}

} // namespace eclipse
