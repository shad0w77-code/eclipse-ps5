/*
 * ps5-native-app-boilerplate - Eclipse quality and latency presets.
 * Copyright (C) 2026 shad0w77-code
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "moonlight_config.hpp"

#include <cstdint>

namespace eclipse
{

enum class QualityPreset : std::uint8_t
{
    balanced = 0,
    high,
    ultra_4k,
    competitive,
    economy,
    custom,
};

enum class LatencyPreset : std::uint8_t
{
    balanced = 0,
    responsive,
    vrr_smooth,
    custom,
};

inline QualityPreset detect_quality_preset(const moonlight_config_t &config)
{
    if (config.stream_resolution == MOONLIGHT_STREAM_RESOLUTION_1080P &&
        config.stream_fps == MOONLIGHT_STREAM_FPS_60 &&
        config.video_codec == MOONLIGHT_VIDEO_CODEC_HEVC && config.bitrate_mbps == 30u &&
        config.hdr_enabled == 0u)
        return QualityPreset::balanced;

    if (config.stream_resolution == MOONLIGHT_STREAM_RESOLUTION_1440P &&
        config.stream_fps == MOONLIGHT_STREAM_FPS_60 &&
        config.video_codec == MOONLIGHT_VIDEO_CODEC_HEVC && config.bitrate_mbps == 50u &&
        config.hdr_enabled == 0u)
        return QualityPreset::high;

    if (config.stream_resolution == MOONLIGHT_STREAM_RESOLUTION_2160P &&
        config.stream_fps == MOONLIGHT_STREAM_FPS_60 &&
        config.video_codec == MOONLIGHT_VIDEO_CODEC_HEVC && config.bitrate_mbps == 80u &&
        config.hdr_enabled == 1u)
        return QualityPreset::ultra_4k;

    if (config.stream_resolution == MOONLIGHT_STREAM_RESOLUTION_1440P &&
        config.stream_fps == MOONLIGHT_STREAM_FPS_120 &&
        config.video_codec == MOONLIGHT_VIDEO_CODEC_HEVC && config.bitrate_mbps == 70u &&
        config.hdr_enabled == 0u)
        return QualityPreset::competitive;

    if (config.stream_resolution == MOONLIGHT_STREAM_RESOLUTION_1080P &&
        config.stream_fps == MOONLIGHT_STREAM_FPS_60 &&
        config.video_codec == MOONLIGHT_VIDEO_CODEC_H264 && config.bitrate_mbps == 15u &&
        config.hdr_enabled == 0u)
        return QualityPreset::economy;

    return QualityPreset::custom;
}

inline void apply_quality_preset(QualityPreset preset, moonlight_config_t &config)
{
    switch (preset)
    {
    case QualityPreset::balanced:
        config.stream_resolution = MOONLIGHT_STREAM_RESOLUTION_1080P;
        config.stream_fps = MOONLIGHT_STREAM_FPS_60;
        config.video_codec = MOONLIGHT_VIDEO_CODEC_HEVC;
        config.bitrate_mbps = 30u;
        config.hdr_enabled = 0u;
        break;
    case QualityPreset::high:
        config.stream_resolution = MOONLIGHT_STREAM_RESOLUTION_1440P;
        config.stream_fps = MOONLIGHT_STREAM_FPS_60;
        config.video_codec = MOONLIGHT_VIDEO_CODEC_HEVC;
        config.bitrate_mbps = 50u;
        config.hdr_enabled = 0u;
        break;
    case QualityPreset::ultra_4k:
        config.stream_resolution = MOONLIGHT_STREAM_RESOLUTION_2160P;
        config.stream_fps = MOONLIGHT_STREAM_FPS_60;
        config.video_codec = MOONLIGHT_VIDEO_CODEC_HEVC;
        config.bitrate_mbps = 80u;
        config.hdr_enabled = 1u;
        break;
    case QualityPreset::competitive:
        config.stream_resolution = MOONLIGHT_STREAM_RESOLUTION_1440P;
        config.stream_fps = MOONLIGHT_STREAM_FPS_120;
        config.video_codec = MOONLIGHT_VIDEO_CODEC_HEVC;
        config.bitrate_mbps = 70u;
        config.hdr_enabled = 0u;
        break;
    case QualityPreset::economy:
        config.stream_resolution = MOONLIGHT_STREAM_RESOLUTION_1080P;
        config.stream_fps = MOONLIGHT_STREAM_FPS_60;
        config.video_codec = MOONLIGHT_VIDEO_CODEC_H264;
        config.bitrate_mbps = 15u;
        config.hdr_enabled = 0u;
        break;
    case QualityPreset::custom:
        break;
    }
}

inline const char *quality_preset_label(QualityPreset preset)
{
    switch (preset)
    {
    case QualityPreset::balanced:
        return "Balanced";
    case QualityPreset::high:
        return "High (1440p)";
    case QualityPreset::ultra_4k:
        return "Ultra (4K HDR)";
    case QualityPreset::competitive:
        return "Competitive (120)";
    case QualityPreset::economy:
        return "Economy";
    case QualityPreset::custom:
    default:
        return "Custom";
    }
}

inline LatencyPreset detect_latency_preset(std::uint32_t vsync_enabled, unsigned pacing_mode,
                                           unsigned vrr_profile)
{
    if (vsync_enabled != 0u && pacing_mode == 1u)
        return LatencyPreset::balanced;
    if (vsync_enabled == 0u && pacing_mode == 0u)
        return LatencyPreset::responsive;
    if (vsync_enabled != 0u && pacing_mode == 2u && vrr_profile == 2u)
        return LatencyPreset::vrr_smooth;
    return LatencyPreset::custom;
}

inline const char *latency_preset_label(LatencyPreset preset)
{
    switch (preset)
    {
    case LatencyPreset::balanced:
        return "Balanced";
    case LatencyPreset::responsive:
        return "Responsive";
    case LatencyPreset::vrr_smooth:
        return "VRR Smooth";
    case LatencyPreset::custom:
    default:
        return "Custom";
    }
}

} // namespace eclipse
