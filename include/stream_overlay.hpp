/*
 * ps5-native-app-boilerplate - Eclipse shared native/RADV stream overlays.
 * Copyright (C) 2026 BlackBearReloaded and contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "native_agc_present.hpp"
#include "moonlight_stream_keyboard.hpp"
#include "frame_pacing.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#define HUD_WIDTH 832u
#define HUD_HEIGHT 220u
#define HUD_MINIMAL_WIDTH 320u
#define HUD_MINIMAL_HEIGHT 28u
#define HUD_COMPACT_WIDTH 832u
#define HUD_COMPACT_HEIGHT 28u
#define HUD_X 16u
#define HUD_Y 16u
#define HUD_TEXT_X 16u
#define HUD_GLYPH_WIDTH 10u
#define HUD_GLYPH_HEIGHT 10u
#define HUD_LINE_HEIGHT 13u
#define HUD_Y_BYTES (HUD_WIDTH * HUD_HEIGHT)
#define HUD_UV_BYTES (HUD_WIDTH * (HUD_HEIGHT / 2u))
#define HUD_SURFACE_BYTES (HUD_Y_BYTES + HUD_UV_BYTES)
#define KEYBOARD_WIDTH 1120u
#define KEYBOARD_HEIGHT 400u
#define KEYBOARD_Y 180u
#define KEYBOARD_GLYPH_WIDTH 18u
#define KEYBOARD_GLYPH_HEIGHT 18u
#define KEYBOARD_Y_BYTES (KEYBOARD_WIDTH * KEYBOARD_HEIGHT)
#define KEYBOARD_UV_BYTES (KEYBOARD_WIDTH * (KEYBOARD_HEIGHT / 2u))
#define KEYBOARD_SURFACE_BYTES (KEYBOARD_Y_BYTES + KEYBOARD_UV_BYTES)
namespace stream_overlay
{
inline std::atomic<uint32_t> graph_total_stutters{0};
struct FrameGraph
{
    std::array<uint32_t, 180> samples{};
    unsigned count{}, next{};
    uint64_t previous{};
    bool active{};
    void record(bool enabled, uint64_t now, uint32_t target_fps = 60u)
    {
        if (!enabled)
        {
            active = false;
            return;
        }
        if (!active)
        {
            count = next = 0;
            previous = 0;
            graph_total_stutters.store(0, std::memory_order_relaxed);
            active = true;
        }
        if (previous && now >= previous)
        {
            const uint32_t dt_us = unsigned(std::min<uint64_t>(now - previous, 1000000));
            samples[next] = dt_us;
            next = (next + 1) % samples.size();
            count = std::min(count + 1u, unsigned(samples.size()));
            const uint32_t stutter_us = std::max(34000u, 2200000u / std::max(30u, target_fps));
            if (dt_us > stutter_us)
                graph_total_stutters.fetch_add(1u, std::memory_order_relaxed);
        }
        previous = now;
    }
};
// Owned solely by the active presentation worker; launcher never accesses it.
inline FrameGraph graph;
static const uint8_t hud_font[96 * 8] = {
#include "../src/native_hud_font.inc"
};

inline void hud_dimensions(int level, uint32_t *width, uint32_t *height)
{
    if (level == 1)
    {
        *width = HUD_MINIMAL_WIDTH;
        *height = HUD_MINIMAL_HEIGHT;
    }
    else if (level == 2)
    {
        *width = HUD_COMPACT_WIDTH;
        *height = HUD_COMPACT_HEIGHT;
    }
    else
    {
        *width = HUD_WIDTH;
        *height = HUD_HEIGHT;
    }
}

inline void overlay_fill_rect_nv12(uint8_t *surface, uint32_t width, uint32_t height, uint32_t x,
                                   uint32_t y, uint32_t rect_width, uint32_t rect_height,
                                   uint8_t luma, uint8_t u, uint8_t v, int hdr)
{
    if (x >= width || y >= height)
        return;
    if (rect_width > width - x)
        rect_width = width - x;
    if (rect_height > height - y)
        rect_height = height - y;
    for (uint32_t row = 0; row < rect_height; ++row)
        memset(surface + (size_t)(y + row) * width + x, luma, rect_width);
    if (hdr)
    {
        u = 128u;
        v = 128u;
    }
    uint8_t *uv = surface + (size_t)width * height;
    const uint32_t uv_x0 = x & ~1u;
    const uint32_t uv_x1 = std::min(width, (x + rect_width + 1u) & ~1u);
    const uint32_t uv_y0 = y / 2u;
    const uint32_t uv_y1 = std::min(height / 2u, (y + rect_height + 1u) / 2u);
    for (uint32_t row = uv_y0; row < uv_y1; ++row)
    {
        uint8_t *row_ptr = uv + (size_t)row * width;
        for (uint32_t col = uv_x0; col + 1u < uv_x1; col += 2u)
        {
            row_ptr[col] = u;
            row_ptr[col + 1u] = v;
        }
    }
}

inline void overlay_draw_text_scaled(uint8_t *luma, uint32_t width, uint32_t height,
                                     const char *text, uint32_t x, uint32_t y, uint8_t value,
                                     uint32_t glyph_width, uint32_t glyph_height)
{
    while (*text && x + glyph_width <= width && y + glyph_height <= height)
    {
        uint8_t character = (uint8_t)*text++;
        const uint8_t *glyph;

        if (character < 0x20u || character > 0x7fu)
            character = '?';
        glyph = hud_font + (character - 0x20u) * 8u;
        for (uint32_t row = 0; row < glyph_height; ++row)
        {
            uint32_t source_row = row * 8u / glyph_height;

            for (uint32_t bit = 0; bit < glyph_width; ++bit)
            {
                uint32_t source_bit = bit * 8u / glyph_width;

                if (glyph[source_row] & (uint8_t)(1u << source_bit))
                    luma[(y + row) * width + x + bit] = value;
            }
        }
        x += glyph_width;
    }
}

inline void overlay_draw_text_colored(uint8_t *surface, uint32_t width, uint32_t height,
                                      const char *text, uint32_t x, uint32_t y, uint8_t value,
                                      uint8_t u, uint8_t v, int hdr)
{
    const uint32_t start_x = x;
    overlay_draw_text_scaled(surface, width, height, text, x, y, value, HUD_GLYPH_WIDTH,
                             HUD_GLYPH_HEIGHT);
    if (hdr || (u == 128u && v == 128u))
        return;
    const size_t len = strlen(text);
    const uint32_t text_w = std::min<uint32_t>(width - start_x, (uint32_t)len * HUD_GLYPH_WIDTH);
    uint8_t *uv = surface + (size_t)width * height;
    const uint32_t uv_x0 = start_x & ~1u;
    const uint32_t uv_x1 = std::min(width, (start_x + text_w + 1u) & ~1u);
    const uint32_t uv_y0 = y / 2u;
    const uint32_t uv_y1 = std::min(height / 2u, (y + HUD_GLYPH_HEIGHT + 1u) / 2u);
    for (uint32_t row = uv_y0; row < uv_y1; ++row)
    {
        uint8_t *row_ptr = uv + (size_t)row * width;
        for (uint32_t col = uv_x0; col + 1u < uv_x1; col += 2u)
        {
            row_ptr[col] = u;
            row_ptr[col + 1u] = v;
        }
    }
}

inline void overlay_draw_text(uint8_t *luma, uint32_t width, uint32_t height, const char *text,
                              uint32_t x, uint32_t y, uint8_t value)
{
    overlay_draw_text_scaled(luma, width, height, text, x, y, value, HUD_GLYPH_WIDTH,
                             HUD_GLYPH_HEIGHT);
}

inline void hud_line(uint8_t *luma, unsigned index, uint8_t value, const char *text)
{
    overlay_draw_text(luma, HUD_WIDTH, HUD_HEIGHT, text, HUD_TEXT_X, 6u + HUD_LINE_HEIGHT * index,
                      value);
}

inline void draw_graph(uint8_t *surface, uint8_t ink, int hdr)
{
    overlay_draw_text_colored(surface, HUD_WIDTH, HUD_HEIGHT,
                              "Frame pacing interval (CPU), 0-50 ms", 16, 144, ink, 148u, 118u,
                              hdr);
    const unsigned base = 210;
    for (unsigned i = 0; i < graph.count; ++i)
    {
        const unsigned us = graph.samples[(graph.next + graph.samples.size() - graph.count + i) %
                                          graph.samples.size()];
        const unsigned ms = us / 1000u;
        const unsigned y = base - std::min(50u, ms);
        uint8_t bar_y = hdr ? ink : 176u;
        uint8_t bar_u = 82u;
        uint8_t bar_v = 110u;
        if (ms >= 35u)
        {
            bar_y = hdr ? ink : 172u;
            bar_u = 116u;
            bar_v = 172u;
        }
        else if (ms >= 22u)
        {
            bar_y = hdr ? ink : 180u;
            bar_u = 64u;
            bar_v = 162u;
        }
        overlay_fill_rect_nv12(surface, HUD_WIDTH, HUD_HEIGHT, 16u + i * 4u, y, 3u, base - y + 1u,
                               bar_y, bar_u, bar_v, hdr);
    }
}

inline uint32_t estimate_total_latency_ms(const native_agc_metrics_t *metrics)
{
    const uint32_t host_ms = (metrics->host_average_tenths_ms + 5u) / 10u;
    const uint32_t net_ms = metrics->rtt_valid ? (metrics->rtt_ms + 1u) / 2u : 0u;
    const uint32_t dec_ms = (uint32_t)((metrics->decode_average_us + 500u) / 1000u);
    return host_ms + net_ms + dec_ms;
}

inline void refresh_hud_surface(uint8_t *surface, const native_agc_metrics_t *metrics,
                                uint32_t video_width, uint32_t video_height, uint32_t output_width,
                                uint32_t output_height, uint32_t output_refresh_x100, int hdr,
                                int level = 3)
{
    uint32_t w = HUD_WIDTH;
    uint32_t h = HUD_HEIGHT;
    hud_dimensions(level, &w, &h);
    const size_t y_bytes = (size_t)w * h;
    const size_t uv_bytes = (size_t)w * (h / 2u);

    uint8_t *luma = surface;
    char line[112];
    const uint8_t text_luma = hdr ? 143u : 244u;
    const uint8_t bg_luma = hdr ? 28u : 30u;
    const uint8_t accent_luma = hdr ? 136u : 182u;

    memset(luma, bg_luma, y_bytes);
    memset(surface + y_bytes, 128, uv_bytes);
    if (!hdr)
        overlay_fill_rect_nv12(surface, w, h, 0, 0, w, h, bg_luma, 148u, 118u, hdr);

    const uint32_t total_ms = estimate_total_latency_ms(metrics);
    const uint32_t fps_int = (metrics->rendering_fps_x100 + 50u) / 100u;
    const uint32_t target = metrics->target_fps ? metrics->target_fps : 60u;
    const bool drop_warn = metrics->network_drop_percent_x100 > 50u;
    const bool fps_warn = (fps_int + 3u < target) || metrics->rtt_ms > 20u || total_ms > 30u;
    const uint8_t dot_luma = hdr ? text_luma : drop_warn ? 172u : fps_warn ? 180u : 176u;
    const uint8_t dot_u = drop_warn ? 116u : fps_warn ? 64u : 82u;
    const uint8_t dot_v = drop_warn ? 172u : fps_warn ? 162u : 110u;

    if (level == 1)
    {
        // Eclipse Minimal pill (320x28): cyan accent + health dot + FPS + latency
        overlay_fill_rect_nv12(surface, w, h, 0, 0, 4u, h, accent_luma, 158u, 52u, hdr);
        overlay_fill_rect_nv12(surface, w, h, 14u, 9u, 10u, 10u, dot_luma, dot_u, dot_v, hdr);
        snprintf(line, sizeof(line), "%u.%01u fps | ~%u ms", metrics->rendering_fps_x100 / 100u,
                 (metrics->rendering_fps_x100 % 100u) / 10u, total_ms);
        overlay_draw_text(luma, w, h, line, 34u, 9u, text_luma);
        return;
    }

    if (level == 2)
    {
        // Eclipse Compact bar (832x28)
        overlay_fill_rect_nv12(surface, w, h, 0, 0, 4u, h, accent_luma, 158u, 52u, hdr);
        overlay_fill_rect_nv12(surface, w, h, 12u, 9u, 10u, 10u, dot_luma, dot_u, dot_v, hdr);
        const char *codec = metrics->video_codec == 2 ? "Pyro"
                            : metrics->video_codec    ? "HEVC"
                                                      : "H264";
        const uint32_t mbps = metrics->bitrate_kbps ? (metrics->bitrate_kbps + 500u) / 1000u
                                                    : (metrics->target_bitrate_kbps + 500u) / 1000u;
        if (metrics->rtt_valid)
            snprintf(line, sizeof(line),
                     "%u fps | net %ums | dec %llu.%01llums | ~%ums | %uM | loss %u.%01u%% | %s%s",
                     fps_int, metrics->rtt_ms,
                     (unsigned long long)(metrics->decode_average_us / 1000u),
                     (unsigned long long)((metrics->decode_average_us % 1000u) / 100u), total_ms,
                     mbps, metrics->network_drop_percent_x100 / 100u,
                     (metrics->network_drop_percent_x100 % 100u) / 10u, codec, hdr ? " HDR" : "");
        else
            snprintf(line, sizeof(line),
                     "%u fps | dec %llu.%01llums | ~%ums | %uM | loss %u.%01u%% | %s%s", fps_int,
                     (unsigned long long)(metrics->decode_average_us / 1000u),
                     (unsigned long long)((metrics->decode_average_us % 1000u) / 100u), total_ms,
                     mbps, metrics->network_drop_percent_x100 / 100u,
                     (metrics->network_drop_percent_x100 % 100u) / 10u, codec, hdr ? " HDR" : "");
        overlay_draw_text(luma, w, h, line, 30u, 9u, text_luma);
        return;
    }

    // Eclipse Detailed panel (832x220): cyan header bar + full metrics + colored graph
    overlay_fill_rect_nv12(surface, HUD_WIDTH, HUD_HEIGHT, 0, 0, HUD_WIDTH, 3u, accent_luma, 158u,
                           52u, hdr);
    const uint64_t decode_us = metrics->decode_average_us;
    const uint64_t p95_us = metrics->decode_p95_us;

    snprintf(line, sizeof(line), "Video stream: %ux%u %u.%02u FPS (Codec: %s%s) / slices %u of %u",
             video_width, video_height, metrics->incoming_fps_x100 / 100u,
             metrics->incoming_fps_x100 % 100u,
             metrics->video_codec == 2 ? "PyroWave"
             : metrics->video_codec    ? "HEVC"
                                       : "H.264",
             hdr ? " / HDR" : "", metrics->slices_observed, metrics->slices_requested);
    hud_line(luma, 0, text_luma, line);
    snprintf(line, sizeof(line), "Output %ux%u %u.%02u Hz / %s / VSync %s / reserve %llu us%s",
             output_width, output_height, output_refresh_x100 / 100u, output_refresh_x100 % 100u,
             moonlight::effective_pacing_name(metrics->pacing_mode, metrics->vrr_api_active != 0),
             metrics->vsync_enabled ? "on" : "off", (unsigned long long)metrics->pacing_reserve_us,
             metrics->pacing_mode == 2 && !metrics->vrr_api_active ? " / fixed fallback" : "");
    hud_line(luma, 1, text_luma, line);
    if (metrics->video_codec == 2)
        snprintf(line, sizeof(line), "Decoder: PyroWave / RADV GPU");
    else if (metrics->pipeline_depth > 1u)
        snprintf(line, sizeof(line), "Decoder: Videodec2 adaptive x%u / %u cores (mask 0x%llx)",
                 metrics->pipeline_depth, metrics->decoder_cores,
                 (unsigned long long)metrics->decoder_cpu_mask);
    else
        snprintf(line, sizeof(line), "Decoder: Videodec2 classic / %u cores (mask 0x%llx)",
                 metrics->decoder_cores, (unsigned long long)metrics->decoder_cpu_mask);
    hud_line(luma, 2, text_luma, line);
    if (metrics->video_codec == 2)
        snprintf(
            line, sizeof(line), "GPU decode avg: %llu.%02llu ms / GPU render avg: %llu.%02llu ms",
            (unsigned long long)(decode_us / 1000), (unsigned long long)((decode_us % 1000) / 10),
            (unsigned long long)(metrics->gpu_render_average_us / 1000),
            (unsigned long long)((metrics->gpu_render_average_us % 1000) / 10));
    else
        snprintf(line, sizeof(line),
                 "Decode (last second): %llu.%02llu ms avg / %llu.%02llu ms p95 / "
                 "load %u%%",
                 (unsigned long long)(decode_us / 1000u),
                 (unsigned long long)((decode_us % 1000u) / 10u),
                 (unsigned long long)(p95_us / 1000u), (unsigned long long)((p95_us % 1000u) / 10u),
                 metrics->decoder_load_permille / 10u);
    hud_line(luma, 3, text_luma, line);
    snprintf(line, sizeof(line),
             "Frame rate: network %u.%02u / decoded %u.%02u / displayed %u.%02u FPS",
             metrics->incoming_fps_x100 / 100u, metrics->incoming_fps_x100 % 100u,
             metrics->decoded_fps_x100 / 100u, metrics->decoded_fps_x100 % 100u,
             metrics->rendering_fps_x100 / 100u, metrics->rendering_fps_x100 % 100u);
    hud_line(luma, 4, text_luma, line);
    if (metrics->video_codec == 2)
        snprintf(line, sizeof(line), "Network: rejected %u / partial %u / lost packets %llu",
                 metrics->rejected_frames, metrics->partial_frames,
                 (unsigned long long)metrics->lost_packets);
    else
        snprintf(
            line, sizeof(line), "Network drops: %u.%02u%%  |  Bitrate: %u/%u Mbps  |  Stutters: %u",
            metrics->network_drop_percent_x100 / 100u, metrics->network_drop_percent_x100 % 100u,
            (metrics->bitrate_kbps + 500u) / 1000u, (metrics->target_bitrate_kbps + 500u) / 1000u,
            graph_total_stutters.load(std::memory_order_relaxed));
    hud_line(luma, 5, text_luma, line);
    snprintf(line, sizeof(line), "Decoder drops: %u.%02u%% / not displayed: %u / est. total ~%u ms",
             metrics->decoder_drop_percent_x100 / 100u, metrics->decoder_drop_percent_x100 % 100u,
             metrics->not_displayed, total_ms);
    hud_line(luma, 6, text_luma, line);
    if (metrics->rtt_valid)
        snprintf(line, sizeof(line), "Average network latency: %u ms (variance: %u ms)",
                 metrics->rtt_ms, metrics->rtt_variance_ms);
    else
        snprintf(line, sizeof(line), "Average network latency: N/A");
    hud_line(luma, 7, text_luma, line);
    snprintf(line, sizeof(line),
             metrics->video_codec == 2
                 ? "Host processing latency: N/A"
                 : "Host processing latency min/max/average: %u.%u/%u.%u/%u.%u ms",
             metrics->host_min_tenths_ms / 10u, metrics->host_min_tenths_ms % 10u,
             metrics->host_max_tenths_ms / 10u, metrics->host_max_tenths_ms % 10u,
             metrics->host_average_tenths_ms / 10u, metrics->host_average_tenths_ms % 10u);
    hud_line(luma, 8, text_luma, line);
    snprintf(line, sizeof(line),
             metrics->video_codec == 2
                 ? "Queue: %u frames now / delay: N/A"
                 : "Queue: %u frames now / avg %llu.%02llu ms / max %llu.%02llu ms",
             metrics->pending_frames, (unsigned long long)(metrics->queue_delay_average_us / 1000u),
             (unsigned long long)((metrics->queue_delay_average_us % 1000u) / 10u),
             (unsigned long long)(metrics->queue_delay_max_us / 1000u),
             (unsigned long long)((metrics->queue_delay_max_us % 1000u) / 10u));
    hud_line(luma, 9, text_luma, line);
    draw_graph(surface, text_luma, hdr);
}

inline void overlay_fill_rect(uint8_t *luma, uint32_t width, uint32_t height, uint32_t x,
                              uint32_t y, uint32_t rect_width, uint32_t rect_height, uint8_t value)
{
    if (x >= width || y >= height)
        return;
    if (rect_width > width - x)
        rect_width = width - x;
    if (rect_height > height - y)
        rect_height = height - y;
    for (uint32_t row = 0; row < rect_height; ++row)
        memset(luma + (size_t)(y + row) * width + x, value, rect_width);
}

inline void refresh_keyboard_surface(uint8_t *surface, uint32_t selected, int shifted, int hdr)
{
    static const uint32_t margin = 18u;
    static const uint32_t gap = 8u;
    static const uint32_t row_height = 54u;
    static const uint32_t first_row_y = 70u;
    uint8_t *luma = surface;
    uint8_t text_luma = hdr ? 143u : 245u;

    memset(luma, 44, KEYBOARD_Y_BYTES);
    memset(surface + KEYBOARD_Y_BYTES, 128, KEYBOARD_UV_BYTES);
    overlay_draw_text(luma, KEYBOARD_WIDTH, KEYBOARD_HEIGHT, "Eclipse keyboard", margin, 10u,
                      text_luma);
    overlay_draw_text(luma, KEYBOARD_WIDTH, KEYBOARD_HEIGHT,
                      "Cross: type   Square: backspace   Triangle: shift   Options: enter   "
                      "Circle: close",
                      margin, 32u, text_luma);

    for (uint32_t row = 0; row < moonlight_keyboard_row_count; ++row)
    {
        uint32_t start = moonlight_keyboard_row_offsets[row];
        uint32_t count = moonlight_keyboard_row_offsets[row + 1] - start;
        uint32_t key_width = (KEYBOARD_WIDTH - margin * 2u - gap * (count - 1u)) / count;
        uint32_t row_width = key_width * count + gap * (count - 1u);
        uint32_t row_x = (KEYBOARD_WIDTH - row_width) / 2u;
        uint32_t y = first_row_y + row * (row_height + gap);

        for (uint32_t column = 0; column < count; ++column)
        {
            uint32_t index = start + column;
            uint32_t x = row_x + column * (key_width + gap);
            const char *label = moonlight_keyboard_label(index, shifted != 0);
            uint32_t label_width = (uint32_t)strlen(label) * KEYBOARD_GLYPH_WIDTH;
            uint8_t fill = index == selected ? (hdr ? 112u : 168u) : (hdr ? 60u : 72u);

            if (moonlight_keyboard_keys[index].action == moonlight_keyboard_action::shift &&
                shifted)
                fill = hdr ? 92u : 136u;
            overlay_fill_rect(luma, KEYBOARD_WIDTH, KEYBOARD_HEIGHT, x, y, key_width, row_height,
                              fill);
            overlay_draw_text_scaled(luma, KEYBOARD_WIDTH, KEYBOARD_HEIGHT, label,
                                     x + (key_width - label_width) / 2u,
                                     y + (row_height - KEYBOARD_GLYPH_HEIGHT) / 2u, text_luma,
                                     KEYBOARD_GLYPH_WIDTH, KEYBOARD_GLYPH_HEIGHT);
        }
    }
}

} // namespace stream_overlay
