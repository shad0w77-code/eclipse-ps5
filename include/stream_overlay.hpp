/*
 * ps5-native-app-boilerplate - Eclipse shared native/RADV stream overlays.
 * Copyright (C) 2026 BlackBearReloaded and contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "../src/eclipse_hud_font.inc"
#include "frame_pacing.hpp"
#include "moonlight_stream_keyboard.hpp"
#include "native_agc_present.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#define HUD_WIDTH 1080u
#define HUD_HEIGHT 424u
#define HUD_MINIMAL_WIDTH 472u
#define HUD_MINIMAL_HEIGHT 80u
#define HUD_COMPACT_WIDTH 1440u
#define HUD_COMPACT_HEIGHT 80u
#define HUD_RGBA_MAX_BYTES (1480u * 460u * 4u)
#define HUD_X 16u
#define HUD_Y 16u
#define HUD_GLYPH_WIDTH 8u
#define HUD_GLYPH_HEIGHT 8u
#define HUD_Y_BYTES (HUD_WIDTH * HUD_HEIGHT)
#define HUD_UV_BYTES (HUD_WIDTH * (HUD_HEIGHT / 2u))
#define HUD_SURFACE_BYTES (HUD_Y_BYTES + HUD_UV_BYTES)
#define KEYBOARD_WIDTH 1080u
#define KEYBOARD_HEIGHT 412u
#define KEYBOARD_Y 620u
#define KEYBOARD_RGBA_BYTES (KEYBOARD_WIDTH * KEYBOARD_HEIGHT * 4u)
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

struct RgbaColor
{
    uint8_t r, g, b, a;
};

struct RgbaCanvas
{
    uint32_t *pixels;
    uint32_t w;
    uint32_t h;

    inline void clear() const
    {
        std::memset(pixels, 0, static_cast<size_t>(w) * h * sizeof(uint32_t));
    }

    inline void blend_px(int x, int y, RgbaColor c) const
    {
        if (x < 0 || y < 0 || static_cast<uint32_t>(x) >= w || static_cast<uint32_t>(y) >= h ||
            c.a == 0u)
            return;
        const size_t idx = static_cast<size_t>(y) * w + static_cast<size_t>(x);
        const uint32_t dst = pixels[idx];
        const uint32_t dr = dst & 0xffu;
        const uint32_t dg = (dst >> 8u) & 0xffu;
        const uint32_t db = (dst >> 16u) & 0xffu;
        const uint32_t da = (dst >> 24u) & 0xffu;

        const float sa = static_cast<float>(c.a) / 255.0f;
        const float daf = static_cast<float>(da) / 255.0f;
        const float out_a = sa + daf * (1.0f - sa);
        if (out_a <= 0.001f)
        {
            pixels[idx] = 0u;
            return;
        }
        const float inv = 1.0f / out_a;
        const uint32_t rr = static_cast<uint32_t>(
            std::clamp((c.r * sa + dr * daf * (1.0f - sa)) * inv + 0.5f, 0.0f, 255.0f));
        const uint32_t rg = static_cast<uint32_t>(
            std::clamp((c.g * sa + dg * daf * (1.0f - sa)) * inv + 0.5f, 0.0f, 255.0f));
        const uint32_t rb = static_cast<uint32_t>(
            std::clamp((c.b * sa + db * daf * (1.0f - sa)) * inv + 0.5f, 0.0f, 255.0f));
        const uint32_t ra = static_cast<uint32_t>(std::clamp(out_a * 255.0f + 0.5f, 0.0f, 255.0f));
        pixels[idx] = rr | (rg << 8u) | (rb << 16u) | (ra << 24u);
    }

    inline void blend_px_alpha(int x, int y, RgbaColor c, float cov) const
    {
        if (cov <= 0.0f)
            return;
        c.a = static_cast<uint8_t>(std::clamp(static_cast<float>(c.a) * cov + 0.5f, 0.0f, 255.0f));
        blend_px(x, y, c);
    }
};

inline float rounded_rect_sdf(float px, float py, float x, float y, float w, float h, float r)
{
    const float cx = x + w * 0.5f;
    const float cy = y + h * 0.5f;
    const float hx = std::max(0.0f, w * 0.5f - r);
    const float hy = std::max(0.0f, h * 0.5f - r);
    const float dx = std::max(0.0f, std::fabs(px - cx) - hx);
    const float dy = std::max(0.0f, std::fabs(py - cy) - hy);
    return std::sqrt(dx * dx + dy * dy) - r;
}

inline RgbaColor lerp_color(RgbaColor a, RgbaColor b, float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return {
        static_cast<uint8_t>(a.r + (b.r - a.r) * t + 0.5f),
        static_cast<uint8_t>(a.g + (b.g - a.g) * t + 0.5f),
        static_cast<uint8_t>(a.b + (b.b - a.b) * t + 0.5f),
        static_cast<uint8_t>(a.a + (b.a - a.a) * t + 0.5f),
    };
}

inline void fill_rounded_rect_grad(const RgbaCanvas &cv, int x, int y, int w, int h, float r,
                                   RgbaColor top_col, RgbaColor bot_col)
{
    const int x0 = std::max(0, x);
    const int y0 = std::max(0, y);
    const int x1 = std::min(static_cast<int>(cv.w), x + w);
    const int y1 = std::min(static_cast<int>(cv.h), y + h);
    const float inv_h = h > 1 ? 1.0f / static_cast<float>(h - 1) : 0.0f;

    for (int py = y0; py < y1; ++py)
    {
        const float t = static_cast<float>(py - y) * inv_h;
        const RgbaColor row_col = lerp_color(top_col, bot_col, t);
        for (int px = x0; px < x1; ++px)
        {
            const float d =
                rounded_rect_sdf(px + 0.5f, py + 0.5f, static_cast<float>(x), static_cast<float>(y),
                                 static_cast<float>(w), static_cast<float>(h), r);
            if (d <= -0.5f)
                cv.blend_px(px, py, row_col);
            else if (d < 0.5f)
                cv.blend_px_alpha(px, py, row_col, 0.5f - d);
        }
    }
}

inline void stroke_rounded_rect(const RgbaCanvas &cv, int x, int y, int w, int h, float r,
                                RgbaColor col, float thickness = 1.0f)
{
    const int x0 = std::max(0, x);
    const int y0 = std::max(0, y);
    const int x1 = std::min(static_cast<int>(cv.w), x + w);
    const int y1 = std::min(static_cast<int>(cv.h), y + h);
    const float half_t = std::max(0.5f, thickness * 0.5f);
    for (int py = y0; py < y1; ++py)
    {
        for (int px = x0; px < x1; ++px)
        {
            const float d =
                rounded_rect_sdf(px + 0.5f, py + 0.5f, static_cast<float>(x), static_cast<float>(y),
                                 static_cast<float>(w), static_cast<float>(h), r);
            const float ring = (half_t + 0.5f) - std::fabs(d + half_t);
            if (ring > 0.0f)
                cv.blend_px_alpha(px, py, col, std::clamp(ring, 0.0f, 1.0f));
        }
    }
}

inline void draw_glow_dot(const RgbaCanvas &cv, float cx, float cy, float core_r, float glow_r,
                          RgbaColor col)
{
    const int x0 = std::max(0, static_cast<int>(std::floor(cx - glow_r - 1.0f)));
    const int y0 = std::max(0, static_cast<int>(std::floor(cy - glow_r - 1.0f)));
    const int x1 =
        std::min(static_cast<int>(cv.w), static_cast<int>(std::ceil(cx + glow_r + 1.0f)));
    const int y1 =
        std::min(static_cast<int>(cv.h), static_cast<int>(std::ceil(cy + glow_r + 1.0f)));
    for (int py = y0; py < y1; ++py)
    {
        for (int px = x0; px < x1; ++px)
        {
            const float dist = std::hypot(px + 0.5f - cx, py + 0.5f - cy);
            if (dist <= core_r + 0.5f)
            {
                const float cov = std::clamp(core_r + 0.5f - dist, 0.0f, 1.0f);
                cv.blend_px_alpha(px, py, col, cov);
            }
            if (dist > core_r - 0.5f && dist < glow_r)
            {
                const float fall = 1.0f - (dist - core_r) / std::max(1.0f, glow_r - core_r);
                RgbaColor gcol = col;
                gcol.a = static_cast<uint8_t>(std::clamp(fall * fall * 115.0f, 0.0f, 255.0f));
                cv.blend_px(px, py, gcol);
            }
        }
    }
}

inline void draw_hline(const RgbaCanvas &cv, int x, int y, int w, RgbaColor col)
{
    for (int i = 0; i < w; ++i)
        cv.blend_px(x + i, y, col);
}

inline void draw_vline(const RgbaCanvas &cv, int x, int y, int h, RgbaColor col)
{
    for (int i = 0; i < h; ++i)
        cv.blend_px(x, y + i, col);
}

inline void draw_aa_segment(const RgbaCanvas &cv, float x0, float y0, float x1, float y1,
                            float half_thick, RgbaColor col)
{
    const int min_x = std::max(0, static_cast<int>(std::floor(std::min(x0, x1) - half_thick - 1)));
    const int max_x = std::min(static_cast<int>(cv.w) - 1,
                               static_cast<int>(std::ceil(std::max(x0, x1) + half_thick + 1)));
    const int min_y = std::max(0, static_cast<int>(std::floor(std::min(y0, y1) - half_thick - 1)));
    const int max_y = std::min(static_cast<int>(cv.h) - 1,
                               static_cast<int>(std::ceil(std::max(y0, y1) + half_thick + 1)));
    const float vx = x1 - x0;
    const float vy = y1 - y0;
    const float len2 = vx * vx + vy * vy;
    for (int py = min_y; py <= max_y; ++py)
    {
        for (int px = min_x; px <= max_x; ++px)
        {
            const float wx = (px + 0.5f) - x0;
            const float wy = (py + 0.5f) - y0;
            const float t =
                len2 > 0.0001f ? std::clamp((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
            const float dist = std::hypot(wx - t * vx, wy - t * vy);
            const float cov = std::clamp(half_thick + 0.5f - dist, 0.0f, 1.0f);
            if (cov > 0.0f)
                cv.blend_px_alpha(px, py, col, cov);
        }
    }
}

inline int measure_ttf(const HudFontSpec &font, const char *text)
{
    int w = 0;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(text); *p; ++p)
    {
        const unsigned ch = (*p >= 0x20u && *p <= 0x7eu) ? *p : static_cast<unsigned>('?');
        w += font.glyphs[ch - 0x20u].advance;
    }
    return w;
}

inline void draw_ttf(const RgbaCanvas &cv, const HudFontSpec &font, int x, int baseline_y,
                     RgbaColor col, const char *text)
{
    int pen_x = x;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(text); *p; ++p)
    {
        const unsigned ch = (*p >= 0x20u && *p <= 0x7eu) ? *p : static_cast<unsigned>('?');
        const HudGlyph &g = font.glyphs[ch - 0x20u];
        const int gx0 = pen_x + g.xoff;
        const int gy0 = baseline_y + g.yoff;
        for (uint8_t row = 0; row < g.h; ++row)
        {
            for (uint8_t bit = 0; bit < g.w; ++bit)
            {
                const uint8_t a = font.alpha[g.offset + static_cast<uint32_t>(row) * g.w + bit];
                if (a > 0u)
                {
                    RgbaColor px_col = col;
                    px_col.a = static_cast<uint8_t>(
                        (static_cast<uint32_t>(col.a) * static_cast<uint32_t>(a) + 127u) / 255u);
                    cv.blend_px(gx0 + bit, gy0 + row, px_col);
                }
            }
        }
        pen_x += g.advance;
    }
}

inline int draw_pill_chip(const RgbaCanvas &cv, int right_x, int y, int h, const char *text,
                          RgbaColor fill, RgbaColor border, RgbaColor text_col)
{
    const int tw = measure_ttf(kHudFontLabel, text);
    const int w = tw + 18;
    const int x = right_x - w;
    const float r = static_cast<float>(h) * 0.5f;
    fill_rounded_rect_grad(cv, x, y, w, h, r, fill, fill);
    stroke_rounded_rect(cv, x, y, w, h, r, border);
    draw_ttf(cv, kHudFontLabel, x + 9, y + (h + kHudFontLabel.ascent) / 2 - 2, text_col, text);
    return w;
}

inline int draw_pill_chip_2x(const RgbaCanvas &cv, int right_x, int y, int h, const char *text,
                             RgbaColor fill, RgbaColor border, RgbaColor text_col)
{
    const int tw = measure_ttf(kHudFontLabel2x, text);
    const int w = tw + 36;
    const int x = right_x - w;
    const float r = static_cast<float>(h) * 0.5f;
    fill_rounded_rect_grad(cv, x, y, w, h, r, fill, fill);
    stroke_rounded_rect(cv, x, y, w, h, r, border, 2.0f);
    // Center cap-height visually inside the pill
    const int baseline_y = y + (h + (kHudFontLabel2x.ascent * 3) / 4) / 2;
    draw_ttf(cv, kHudFontLabel2x, x + 18, baseline_y, text_col, text);
    return w;
}

inline void fill_rect_solid(const RgbaCanvas &cv, int x, int y, int w, int h, RgbaColor col)
{
    for (int py = y; py < y + h; ++py)
        for (int px = x; px < x + w; ++px)
            cv.blend_px(px, py, col);
}

inline void hud_rgba_dimensions(int level, uint32_t *width, uint32_t *height)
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

inline void hud_dimensions(int level, uint32_t *width, uint32_t *height)
{
    hud_rgba_dimensions(level, width, height);
}

inline uint32_t estimate_total_latency_ms(const native_agc_metrics_t *metrics)
{
    const uint32_t host_ms = (metrics->host_average_tenths_ms + 5u) / 10u;
    const uint32_t net_ms = metrics->rtt_valid ? (metrics->rtt_ms + 1u) / 2u : 0u;
    const uint32_t dec_ms = (uint32_t)((metrics->decode_average_us + 500u) / 1000u);
    return host_ms + net_ms + dec_ms;
}

inline void draw_frametime_area_graph(const RgbaCanvas &cv, int gx, int gy, int gw, int gh,
                                      uint32_t total_ms, uint32_t target_fps)
{
    const RgbaColor inset_top{9, 15, 29, 232};
    const RgbaColor inset_bot{7, 11, 21, 238};
    const RgbaColor inset_rim{42, 58, 88, 175};
    const RgbaColor muted{148, 163, 184, 255};
    const RgbaColor subtle_dash{56, 76, 110, 145};

    fill_rounded_rect_grad(cv, gx, gy, gw, gh, 20.0f, inset_top, inset_bot);
    stroke_rounded_rect(cv, gx, gy, gw, gh, 20.0f, inset_rim, 2.0f);

    draw_ttf(cv, kHudFontLabel2x, gx + 24, gy + 34, muted, "FRAMETIME");
    char right_lbl[64];
    const float target_ms = 1000.0f / static_cast<float>(target_fps ? target_fps : 60u);
    std::snprintf(right_lbl, sizeof(right_lbl), "Total ~%u ms  |  Alvo %.1f ms", total_ms,
                  static_cast<double>(target_ms));
    const int r_w = measure_ttf(kHudFontLabel2x, right_lbl);
    draw_ttf(cv, kHudFontLabel2x, gx + gw - 24 - r_w, gy + 34, muted, right_lbl);

    const int plot_x = gx + 24;
    const int plot_w = gw - 48;
    const int plot_top = gy + 48;
    const int plot_bot = gy + gh - 18;
    const int plot_h = plot_bot - plot_top;

    const float guide_norm = std::clamp(target_ms / 33.0f, 0.1f, 0.9f);
    const int guide_y = plot_bot - static_cast<int>(guide_norm * static_cast<float>(plot_h) + 0.5f);
    for (int dx = 0; dx < plot_w; dx += 12)
        fill_rect_solid(cv, plot_x + dx, guide_y, std::min(6, plot_w - dx), 2, subtle_dash);

    const unsigned max_pts = 160u;
    const unsigned count = std::min(graph.count, max_pts);
    if (count < 2u)
        return;

    const unsigned start_idx = graph.count > count ? (graph.count - count) : 0u;
    std::array<float, 160> pts_x{};
    std::array<float, 160> pts_y{};
    std::array<uint32_t, 160> pts_ms{};
    const float x_step = static_cast<float>(plot_w - 1) / static_cast<float>(count - 1u);

    for (unsigned i = 0; i < count; ++i)
    {
        const unsigned us =
            graph.samples[(graph.next + graph.samples.size() - graph.count + start_idx + i) %
                          graph.samples.size()];
        const uint32_t ms = std::min<uint32_t>(33u, us / 1000u);
        const float norm = std::clamp(static_cast<float>(us) / 33000.0f, 0.03f, 1.0f);
        pts_x[i] = static_cast<float>(plot_x) + static_cast<float>(i) * x_step;
        pts_y[i] = static_cast<float>(plot_bot) - norm * static_cast<float>(plot_h);
        pts_ms[i] = ms;
    }

    // Soft vertical translucent gradient under curve
    for (int px = plot_x; px < plot_x + plot_w; ++px)
    {
        const float u =
            static_cast<float>(px - plot_x) / std::max(1.0f, static_cast<float>(plot_w - 1));
        const float fi = u * static_cast<float>(count - 1u);
        const unsigned i0 = std::min(count - 2u, static_cast<unsigned>(fi));
        const float frac = fi - static_cast<float>(i0);
        const float cy = pts_y[i0] + (pts_y[i0 + 1u] - pts_y[i0]) * frac;
        const int y0 = std::max(plot_top, static_cast<int>(std::ceil(cy)));
        const bool spike = pts_ms[i0] >= 25u || pts_ms[i0 + 1u] >= 25u;
        const uint8_t cr = spike ? 251u : 34u;
        const uint8_t cg = spike ? 191u : 211u;
        const uint8_t cb = spike ? 36u : 238u;
        for (int py = y0; py <= plot_bot; ++py)
        {
            const float depth = 1.0f - static_cast<float>(py - y0) / std::max(1, plot_bot - y0 + 1);
            cv.blend_px(px, py, {cr, cg, cb, static_cast<uint8_t>(depth * 74.0f)});
        }
    }

    // Smooth anti-aliased glowing line (2x HiDPI thickness)
    for (unsigned i = 0; i + 1u < count; ++i)
    {
        const uint32_t peak = std::max(pts_ms[i], pts_ms[i + 1u]);
        const RgbaColor line_col = peak >= 28u   ? RgbaColor{248, 113, 113, 255}
                                   : peak >= 21u ? RgbaColor{251, 191, 36, 255}
                                                 : RgbaColor{56, 224, 244, 255};
        draw_aa_segment(cv, pts_x[i], pts_y[i], pts_x[i + 1u], pts_y[i + 1u], 2.1f, line_col);
    }
}

inline void refresh_hud_rgba_surface(uint32_t *surface, const native_agc_metrics_t *metrics,
                                     uint32_t video_width, uint32_t video_height,
                                     uint32_t output_width, uint32_t output_height,
                                     uint32_t output_refresh_x100, int hdr, int level = 3)
{
    (void)video_width;
    (void)output_width;
    (void)output_height;
    uint32_t w = HUD_WIDTH;
    uint32_t h = HUD_HEIGHT;
    hud_rgba_dimensions(level, &w, &h);
    const RgbaCanvas cv{surface, w, h};
    cv.clear();

    const RgbaColor card_top{13, 20, 36, 228};
    const RgbaColor card_bot{7, 11, 22, 238};
    const RgbaColor card_rim{68, 92, 134, 195};
    const RgbaColor tile_top{22, 33, 56, 222};
    const RgbaColor tile_bot{15, 24, 42, 228};
    const RgbaColor tile_rim{52, 72, 108, 175};

    const RgbaColor white{248, 250, 252, 255};
    const RgbaColor muted{148, 163, 184, 255};
    const RgbaColor cyan{56, 224, 244, 255};
    const RgbaColor ok_col{74, 222, 128, 255};
    const RgbaColor warn_col{251, 191, 36, 255};
    const RgbaColor bad_col{248, 113, 113, 255};

    const uint32_t total_ms = estimate_total_latency_ms(metrics);
    const uint32_t fps_int = (metrics->rendering_fps_x100 + 50u) / 100u;
    const uint32_t target = metrics->target_fps ? metrics->target_fps : 60u;
    const bool drop_warn = metrics->network_drop_percent_x100 > 50u;
    const bool fps_warn = (fps_int + 3u < target) || metrics->rtt_ms > 20u || total_ms > 30u;
    const RgbaColor health = drop_warn ? bad_col : fps_warn ? warn_col : ok_col;

    const char *codec_name = metrics->video_codec == 2 ? "PyroWave"
                             : metrics->video_codec    ? "HEVC"
                                                       : "H.264";
    const uint32_t mbps = metrics->bitrate_kbps ? (metrics->bitrate_kbps + 500u) / 1000u
                                                : (metrics->target_bitrate_kbps + 500u) / 1000u;
    const uint64_t dec_us = metrics->decode_average_us;
    char buf[96];

    if (level == 1)
    {
        fill_rounded_rect_grad(cv, 0, 0, static_cast<int>(w), static_cast<int>(h), 40.0f, card_top,
                               card_bot);
        stroke_rounded_rect(cv, 0, 0, static_cast<int>(w), static_cast<int>(h), 40.0f, card_rim,
                            2.0f);
        draw_glow_dot(cv, 40.0f, 40.0f, 7.6f, 18.0f, health);

        std::snprintf(buf, sizeof(buf), "%u.%01u", metrics->rendering_fps_x100 / 100u,
                      (metrics->rendering_fps_x100 % 100u) / 10u);
        draw_ttf(cv, kHudFontValue2x, 68, 52, white, buf);
        const int fps_w = measure_ttf(kHudFontValue2x, buf);
        draw_ttf(cv, kHudFontLabel2x, 76 + fps_w, 52, muted, "FPS");

        fill_rect_solid(cv, 216, 20, 2, 40, {56, 76, 110, 160});
        std::snprintf(buf, sizeof(buf), "~%u ms", total_ms);
        draw_ttf(cv, kHudFontValue2x, 236, 52, white, buf);

        if (hdr)
        {
            draw_pill_chip_2x(cv, static_cast<int>(w) - 20, 18, 44, "HDR", {72, 46, 14, 230},
                              {245, 158, 11, 180}, {252, 211, 77, 255});
        }
        return;
    }

    if (level == 2)
    {
        fill_rounded_rect_grad(cv, 0, 0, static_cast<int>(w), static_cast<int>(h), 28.0f, card_top,
                               card_bot);
        stroke_rounded_rect(cv, 0, 0, static_cast<int>(w), static_cast<int>(h), 28.0f, card_rim,
                            2.0f);
        draw_glow_dot(cv, 40.0f, 40.0f, 7.6f, 18.0f, health);

        std::snprintf(buf, sizeof(buf), "%u FPS", fps_int);
        draw_ttf(cv, kHudFontValue2x, 68, 52, white, buf);

        int rx = static_cast<int>(w) - 24;
        if (hdr)
        {
            const int cw = draw_pill_chip_2x(cv, rx, 18, 44, "HDR", {72, 46, 14, 230},
                                             {245, 158, 11, 180}, {252, 211, 77, 255});
            rx -= cw + 12;
        }
        draw_pill_chip_2x(cv, rx, 18, 44, codec_name, {14, 58, 78, 230}, {34, 211, 238, 170},
                          {103, 232, 249, 255});

        fill_rect_solid(cv, 204, 20, 2, 40, {56, 76, 110, 160});
        std::snprintf(buf, sizeof(buf), "%u Mbps", mbps);
        draw_ttf(cv, kHudFontValue2x, 228, 52, white, buf);

        fill_rect_solid(cv, 412, 20, 2, 40, {56, 76, 110, 160});
        if (metrics->rtt_valid)
            std::snprintf(buf, sizeof(buf), "Rede %u ms", metrics->rtt_ms);
        else
            std::snprintf(buf, sizeof(buf), "Total ~%u ms", total_ms);
        draw_ttf(cv, kHudFontValue2x, 436, 52, white, buf);

        fill_rect_solid(cv, 632, 20, 2, 40, {56, 76, 110, 160});
        std::snprintf(buf, sizeof(buf), "Dec %llu.%01llu ms",
                      static_cast<unsigned long long>(dec_us / 1000u),
                      static_cast<unsigned long long>((dec_us % 1000u) / 100u));
        draw_ttf(cv, kHudFontValue2x, 656, 52, cyan, buf);

        fill_rect_solid(cv, 860, 20, 2, 40, {56, 76, 110, 160});
        std::snprintf(buf, sizeof(buf), "Perda %u.%01u%%",
                      metrics->network_drop_percent_x100 / 100u,
                      (metrics->network_drop_percent_x100 % 100u) / 10u);
        draw_ttf(cv, kHudFontValue2x, 884, 52, drop_warn ? bad_col : ok_col, buf);
        return;
    }

    // Level 3: Detailed rounded glass HUD (2x HiDPI: 1080 x 424 px)
    fill_rounded_rect_grad(cv, 0, 0, static_cast<int>(w), static_cast<int>(h), 32.0f, card_top,
                           card_bot);
    stroke_rounded_rect(cv, 0, 0, static_cast<int>(w), static_cast<int>(h), 32.0f, card_rim, 2.0f);

    // Subtle top cyan accent bar inset cleanly inside top radius
    for (int x = 44; x < static_cast<int>(w) - 44; ++x)
    {
        const float u = static_cast<float>(x - 44) / static_cast<float>(w - 88);
        const RgbaColor ac = lerp_color({34, 211, 238, 235}, {56, 189, 248, 235}, u);
        for (int row = 2; row <= 5; ++row)
            cv.blend_px(x, row, ac);
    }

    // Hero FPS section
    draw_glow_dot(cv, 48.0f, 68.0f, 9.0f, 22.0f, health);
    std::snprintf(buf, sizeof(buf), "%u.%01u", metrics->rendering_fps_x100 / 100u,
                  (metrics->rendering_fps_x100 % 100u) / 10u);
    draw_ttf(cv, kHudFontHero2x, 80, 96, white, buf);
    const int hero_w = measure_ttf(kHudFontHero2x, buf);

    draw_ttf(cv, kHudFontLabel2x, 96 + hero_w, 58, cyan, "FPS");
    std::snprintf(buf, sizeof(buf), "%u.%01u rede", metrics->incoming_fps_x100 / 100u,
                  (metrics->incoming_fps_x100 % 100u) / 10u);
    draw_ttf(cv, kHudFontLabel2x, 96 + hero_w, 92, muted, buf);

    // Right-aligned status pills
    int pill_rx = static_cast<int>(w) - 28;
    if (hdr)
    {
        const int cw = draw_pill_chip_2x(cv, pill_rx, 42, 48, "HDR", {72, 46, 14, 230},
                                         {245, 158, 11, 185}, {252, 211, 77, 255});
        pill_rx -= cw + 12;
    }
    {
        const int cw = draw_pill_chip_2x(cv, pill_rx, 42, 48, codec_name, {14, 58, 78, 230},
                                         {34, 211, 238, 175}, {103, 232, 249, 255});
        pill_rx -= cw + 12;
    }
    {
        const char *res_tag = video_height >= 2000u   ? "4K"
                              : video_height >= 1400u ? "1440p"
                                                      : "1080p";
        std::snprintf(buf, sizeof(buf), "%s %uHz", res_tag, (output_refresh_x100 + 50u) / 100u);
        draw_pill_chip_2x(cv, pill_rx, 42, 48, buf, {28, 40, 66, 230}, {72, 92, 130, 190},
                          {203, 213, 225, 255});
    }

    fill_rect_solid(cv, 28, 118, static_cast<int>(w) - 56, 2, {46, 64, 98, 150});

    // 4 equal telemetry tiles
    const int tile_w = 244;
    const int tile_h = 116;
    const int tile_y = 136;
    const int tile_gap = 16;

    for (int i = 0; i < 4; ++i)
    {
        const int tx = 28 + i * (tile_w + tile_gap);
        fill_rounded_rect_grad(cv, tx, tile_y, tile_w, tile_h, 20.0f, tile_top, tile_bot);
        stroke_rounded_rect(cv, tx, tile_y, tile_w, tile_h, 20.0f, tile_rim, 2.0f);
    }

    // Tile 1: DECODE
    draw_ttf(cv, kHudFontLabel2x, 48, 168, muted, "DECODE");
    std::snprintf(buf, sizeof(buf), "%llu.%02llu ms",
                  static_cast<unsigned long long>(dec_us / 1000u),
                  static_cast<unsigned long long>((dec_us % 1000u) / 10u));
    draw_ttf(cv, kHudFontValue2x, 48, 212, white, buf);
    if (metrics->video_codec == 2)
        std::snprintf(
            buf, sizeof(buf), "GPU %llu.%02llu ms",
            static_cast<unsigned long long>(metrics->gpu_render_average_us / 1000u),
            static_cast<unsigned long long>((metrics->gpu_render_average_us % 1000u) / 10u));
    else
        std::snprintf(buf, sizeof(buf), "p95 %llu.%01llu ms",
                      static_cast<unsigned long long>(metrics->decode_p95_us / 1000u),
                      static_cast<unsigned long long>((metrics->decode_p95_us % 1000u) / 100u));
    draw_ttf(cv, kHudFontLabel2x, 48, 242, muted, buf);

    // Tile 2: REDE
    draw_ttf(cv, kHudFontLabel2x, 308, 168, muted, "REDE");
    if (metrics->rtt_valid)
    {
        std::snprintf(buf, sizeof(buf), "%u ms", metrics->rtt_ms);
        draw_ttf(cv, kHudFontValue2x, 308, 212, white, buf);
        std::snprintf(buf, sizeof(buf), "jitter %u ms", metrics->rtt_variance_ms);
    }
    else
    {
        std::snprintf(buf, sizeof(buf), "LAN");
        draw_ttf(cv, kHudFontValue2x, 308, 212, white, buf);
        std::snprintf(buf, sizeof(buf), "direta");
    }
    draw_ttf(cv, kHudFontLabel2x, 308, 242, muted, buf);

    // Tile 3: BANDA
    draw_ttf(cv, kHudFontLabel2x, 568, 168, muted, "BANDA");
    std::snprintf(buf, sizeof(buf), "%u Mbps", mbps);
    draw_ttf(cv, kHudFontValue2x, 568, 212, white, buf);
    std::snprintf(
        buf, sizeof(buf), "%s",
        moonlight::effective_pacing_name(metrics->pacing_mode, metrics->vrr_api_active != 0));
    draw_ttf(cv, kHudFontLabel2x, 568, 242, muted, buf);

    // Tile 4: PERDA
    draw_ttf(cv, kHudFontLabel2x, 828, 168, muted, "PERDA");
    std::snprintf(buf, sizeof(buf), "%u.%01u%%", metrics->network_drop_percent_x100 / 100u,
                  (metrics->network_drop_percent_x100 % 100u) / 10u);
    draw_ttf(cv, kHudFontValue2x, 828, 212, drop_warn ? bad_col : ok_col, buf);
    if (metrics->video_codec == 2)
        std::snprintf(buf, sizeof(buf), "%llu pacotes",
                      static_cast<unsigned long long>(metrics->lost_packets));
    else
        std::snprintf(buf, sizeof(buf), "%u stutters",
                      graph_total_stutters.load(std::memory_order_relaxed));
    draw_ttf(cv, kHudFontLabel2x, 828, 242, muted, buf);

    // Smooth frametime area chart
    draw_frametime_area_graph(cv, 28, 268, static_cast<int>(w) - 56, 132, total_ms, target);
}

// NV12 conversion wrapper for HEVC / H.264 Native AGC presenter (uses same modern glass design).
inline void refresh_hud_surface(uint8_t *surface, const native_agc_metrics_t *metrics,
                                uint32_t video_width, uint32_t video_height, uint32_t output_width,
                                uint32_t output_height, uint32_t output_refresh_x100, int hdr,
                                int level = 3)
{
    uint32_t w = HUD_WIDTH;
    uint32_t h = HUD_HEIGHT;
    hud_rgba_dimensions(level, &w, &h);

    static thread_local std::vector<uint32_t> rgba_scratch;
    const size_t pixels = static_cast<size_t>(w) * h;
    if (rgba_scratch.size() != pixels)
        rgba_scratch.resize(pixels);
    refresh_hud_rgba_surface(rgba_scratch.data(), metrics, video_width, video_height, output_width,
                             output_height, output_refresh_x100, hdr, level);

    auto sample_rgb = [&](uint32_t px, uint32_t py, float &r, float &g, float &b)
    {
        const uint32_t c = rgba_scratch[static_cast<size_t>(py) * w + px];
        const float a = static_cast<float>((c >> 24u) & 0xffu) / 255.0f;
        r = (static_cast<float>(c & 0xffu) * a + 10.0f * (1.0f - a)) / 255.0f;
        g = (static_cast<float>((c >> 8u) & 0xffu) * a + 14.0f * (1.0f - a)) / 255.0f;
        b = (static_cast<float>((c >> 16u) & 0xffu) * a + 24.0f * (1.0f - a)) / 255.0f;
    };

    const float max_luma = hdr ? 158.0f : 235.0f;
    const float min_luma = 16.0f;
    uint8_t *uv = surface + pixels;
    for (uint32_t py = 0; py < h; ++py)
    {
        for (uint32_t px = 0; px < w; ++px)
        {
            float r, g, b;
            sample_rgb(px, py, r, g, b);
            const float yf = 0.2126f * r + 0.7152f * g + 0.0722f * b;
            surface[static_cast<size_t>(py) * w + px] = static_cast<uint8_t>(
                std::clamp(min_luma + yf * (max_luma - min_luma), 16.0f, 235.0f));

            if ((px & 1u) == 0u && (py & 1u) == 0u)
            {
                float r0, g0, b0, r1, g1, b1, r2, g2, b2, r3, g3, b3;
                const uint32_t px1 = std::min(px + 1u, w - 1u);
                const uint32_t py1 = std::min(py + 1u, h - 1u);
                sample_rgb(px, py, r0, g0, b0);
                sample_rgb(px1, py, r1, g1, b1);
                sample_rgb(px, py1, r2, g2, b2);
                sample_rgb(px1, py1, r3, g3, b3);
                const float ra = (r0 + r1 + r2 + r3) * 0.25f;
                const float ga = (g0 + g1 + g2 + g3) * 0.25f;
                const float ba = (b0 + b1 + b2 + b3) * 0.25f;
                const float cbf = hdr ? 0.0f : (-0.1146f * ra - 0.3854f * ga + 0.5f * ba);
                const float crf = hdr ? 0.0f : (0.5f * ra - 0.4542f * ga - 0.0458f * ba);
                const size_t uv_idx = static_cast<size_t>(py / 2u) * w + px;
                uv[uv_idx] = static_cast<uint8_t>(std::clamp(128.0f + cbf * 224.0f, 16.0f, 240.0f));
                uv[uv_idx + 1u] =
                    static_cast<uint8_t>(std::clamp(128.0f + crf * 224.0f, 16.0f, 240.0f));
            }
        }
    }
}

inline void overlay_draw_text_scaled(uint8_t *luma, uint32_t width, uint32_t height,
                                     const char *text, uint32_t x, uint32_t y, uint8_t value,
                                     uint32_t glyph_width, uint32_t glyph_height)
{
    while (*text && x + glyph_width <= width && y + glyph_height <= height)
    {
        uint8_t character = static_cast<uint8_t>(*text++);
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
                if (glyph[source_row] & static_cast<uint8_t>(1u << source_bit))
                    luma[(y + row) * width + x + bit] = value;
            }
        }
        x += glyph_width;
    }
}

inline void overlay_draw_text(uint8_t *luma, uint32_t width, uint32_t height, const char *text,
                              uint32_t x, uint32_t y, uint8_t value)
{
    overlay_draw_text_scaled(luma, width, height, text, x, y, value, HUD_GLYPH_WIDTH,
                             HUD_GLYPH_HEIGHT);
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
        memset(luma + static_cast<size_t>(y + row) * width + x, value, rect_width);
}

inline void refresh_keyboard_rgba_surface(uint32_t *surface, uint32_t selected, int modifiers,
                                          int hdr)
{
    (void)hdr;
    const RgbaCanvas cv{surface, KEYBOARD_WIDTH, KEYBOARD_HEIGHT};
    cv.clear();

    const bool shift_on = (modifiers & MOONLIGHT_KBD_MOD_SHIFT) != 0;
    const bool ctrl_on = (modifiers & MOONLIGHT_KBD_MOD_CTRL) != 0;
    const bool alt_on = (modifiers & MOONLIGHT_KBD_MOD_ALT) != 0;

    // Outer Obsidian translucent glass card
    const RgbaColor card_top{11, 18, 34, 238};
    const RgbaColor card_bot{6, 10, 21, 246};
    const RgbaColor card_rim{68, 92, 134, 205};
    const RgbaColor white{248, 250, 252, 255};
    const RgbaColor muted{148, 163, 184, 255};
    const RgbaColor cyan{56, 224, 244, 255};
    const RgbaColor amber{251, 191, 36, 255};

    fill_rounded_rect_grad(cv, 0, 0, static_cast<int>(KEYBOARD_WIDTH),
                           static_cast<int>(KEYBOARD_HEIGHT), 18.0f, card_top, card_bot);
    stroke_rounded_rect(cv, 0, 0, static_cast<int>(KEYBOARD_WIDTH),
                        static_cast<int>(KEYBOARD_HEIGHT), 18.0f, card_rim);

    // Top Cyan -> Sky -> Amber accent line
    for (int x = 20; x < static_cast<int>(KEYBOARD_WIDTH) - 20; ++x)
    {
        const float u = static_cast<float>(x - 20) / static_cast<float>(KEYBOARD_WIDTH - 40u);
        const RgbaColor ac =
            u < 0.65f ? lerp_color({34, 211, 238, 235}, {56, 189, 248, 235}, u / 0.65f)
                      : lerp_color({56, 189, 248, 235}, {245, 158, 11, 235}, (u - 0.65f) / 0.35f);
        cv.blend_px(x, 1, ac);
        cv.blend_px(x, 2, ac);
    }

    // Header
    draw_glow_dot(cv, 26.0f, 28.0f, 4.2f, 10.5f, (shift_on || ctrl_on || alt_on) ? amber : cyan);
    draw_ttf(cv, kHudFontValue, 42, 34, white, "ECLIPSE TECLADO");

    int right_x = static_cast<int>(KEYBOARD_WIDTH) - 18;
    if (alt_on)
    {
        const int cw = draw_pill_chip(cv, right_x, 17, 22, "ALT", {72, 46, 14, 236},
                                      {245, 158, 11, 200}, {252, 211, 77, 255});
        right_x -= cw + 6;
    }
    if (ctrl_on)
    {
        const int cw = draw_pill_chip(cv, right_x, 17, 22, "CTRL", {72, 46, 14, 236},
                                      {245, 158, 11, 200}, {252, 211, 77, 255});
        right_x -= cw + 6;
    }
    if (shift_on)
    {
        const int cw = draw_pill_chip(cv, right_x, 17, 22, "SHIFT", {72, 46, 14, 236},
                                      {245, 158, 11, 200}, {252, 211, 77, 255});
        right_x -= cw + 6;
    }

    const char *hint = "X: Digitar  |  Quad: Apagar  |  Tri: Shift  |  Opt: Enter  |  O: Fechar";
    const int hint_w = measure_ttf(kHudFontLabel, hint);
    if (right_x - hint_w > 220)
        draw_ttf(cv, kHudFontLabel, right_x - hint_w, 33, muted, hint);

    draw_hline(cv, 16, 54, static_cast<int>(KEYBOARD_WIDTH) - 32, {46, 64, 98, 150});

    // Key grid
    constexpr int margin_x = 16;
    constexpr int first_row_y = 64;
    constexpr int row_h = 49;
    constexpr int row_gap = 7;
    constexpr int key_gap = 6;
    constexpr int total_span = static_cast<int>(KEYBOARD_WIDTH) - margin_x * 2;

    for (uint32_t row = 0; row < moonlight_keyboard_row_count; ++row)
    {
        const uint32_t start = moonlight_keyboard_row_offsets[row];
        const uint32_t end = moonlight_keyboard_row_offsets[row + 1];
        const uint32_t count = end - start;
        const int avail_w = total_span - static_cast<int>(count - 1u) * key_gap;
        const int y = first_row_y + static_cast<int>(row) * (row_h + row_gap);

        int widths[16]{};
        int used_w = 0;
        uint32_t widest_col = 0;
        uint8_t widest_units = 0;
        for (uint32_t col = 0; col < count; ++col)
        {
            const uint8_t u = moonlight_keyboard_keys[start + col].width_units;
            widths[col] = static_cast<int>(
                (static_cast<uint32_t>(avail_w) * u + moonlight_keyboard_row_units / 2u) /
                moonlight_keyboard_row_units);
            used_w += widths[col];
            if (u >= widest_units)
            {
                widest_units = u;
                widest_col = col;
            }
        }
        widths[widest_col] += avail_w - used_w;

        int x = margin_x;
        for (uint32_t col = 0; col < count; ++col)
        {
            const uint32_t index = start + col;
            const moonlight_keyboard_key &k = moonlight_keyboard_keys[index];
            const int kw = widths[col];
            const bool focused = index == selected;
            const bool mod_active = (k.action == moonlight_keyboard_action::shift && shift_on) ||
                                    (k.action == moonlight_keyboard_action::ctrl && ctrl_on) ||
                                    (k.action == moonlight_keyboard_action::alt && alt_on);

            RgbaColor top{26, 39, 66, 235};
            RgbaColor bot{17, 27, 48, 240};
            RgbaColor rim{58, 80, 120, 185};
            RgbaColor fg = white;

            if (focused)
            {
                top = {16, 86, 114, 248};
                bot = {11, 58, 82, 250};
                rim = cyan;
                fg = white;
            }
            else if (mod_active)
            {
                top = {86, 54, 16, 242};
                bot = {58, 36, 10, 246};
                rim = {245, 158, 11, 230};
                fg = {252, 211, 77, 255};
            }
            else if (k.action == moonlight_keyboard_action::alt_f4)
            {
                top = {64, 38, 14, 235};
                bot = {44, 26, 10, 240};
                rim = {245, 158, 11, 185};
                fg = {252, 211, 77, 255};
            }
            else if (k.style == moonlight_keyboard_style::primary)
            {
                top = {14, 60, 82, 236};
                bot = {10, 42, 60, 242};
                rim = {34, 211, 238, 175};
                fg = {103, 232, 249, 255};
            }
            else if (k.style == moonlight_keyboard_style::danger)
            {
                top = {58, 22, 34, 232};
                bot = {40, 15, 24, 238};
                rim = {248, 113, 113, 155};
                fg = {252, 165, 165, 255};
            }
            else if (row == 0u && k.style == moonlight_keyboard_style::func)
            {
                top = {19, 32, 56, 234};
                bot = {13, 22, 40, 240};
                rim = {52, 76, 116, 185};
                fg = {103, 232, 249, 255};
            }
            else if (k.style == moonlight_keyboard_style::func ||
                     k.style == moonlight_keyboard_style::modifier)
            {
                top = {19, 30, 52, 232};
                bot = {13, 21, 38, 238};
                rim = {48, 68, 104, 175};
                fg = {203, 213, 225, 255};
            }

            fill_rounded_rect_grad(cv, x, y, kw, row_h, 9.0f, top, bot);
            stroke_rounded_rect(cv, x, y, kw, row_h, 9.0f, rim);
            if (focused)
            {
                stroke_rounded_rect(cv, x + 1, y + 1, kw - 2, row_h - 2, 8.0f, cyan);
                draw_hline(cv, x + 10, y + 2, std::max(0, kw - 20), {165, 243, 252, 175});
            }
            else if (mod_active)
            {
                draw_glow_dot(cv, static_cast<float>(x + 10), static_cast<float>(y + 10), 2.5f,
                              5.5f, amber);
            }

            const char *label = moonlight_keyboard_label(index, shift_on);
            const bool use_value_font = measure_ttf(kHudFontValue, label) <= kw - 10;
            const HudFontSpec &font = use_value_font ? kHudFontValue : kHudFontLabel;
            const int tw = measure_ttf(font, label);
            const int tx = x + (kw - tw) / 2;
            const int ty = y + (row_h + font.ascent) / 2 - 2;

            // Show alternate shifted symbol in top-right corner on non-letter dual-symbol keys
            const bool dual_sym =
                k.action == moonlight_keyboard_action::key && k.normal[0] != '\0' &&
                k.normal[1] == '\0' && k.shifted[0] != '\0' && k.shifted[1] == '\0' &&
                k.normal[0] != k.shifted[0] && !(k.normal[0] >= 'a' && k.normal[0] <= 'z');
            if (dual_sym)
            {
                const char *alt_label = shift_on ? k.normal : k.shifted;
                const int alt_w = measure_ttf(kHudFontLabel, alt_label);
                draw_ttf(cv, kHudFontLabel, x + kw - alt_w - 6, y + 15, {130, 150, 182, 210},
                         alt_label);
            }

            draw_ttf(cv, font, tx, dual_sym ? (ty + 5) : ty, fg, label);
            x += kw + key_gap;
        }
    }
}

inline void refresh_keyboard_surface(uint8_t *surface, uint32_t selected, int shifted, int hdr)
{
    static thread_local std::vector<uint32_t> rgba_scratch;
    const size_t pixels = static_cast<size_t>(KEYBOARD_WIDTH) * KEYBOARD_HEIGHT;
    if (rgba_scratch.size() != pixels)
        rgba_scratch.resize(pixels);

    refresh_keyboard_rgba_surface(rgba_scratch.data(), selected, shifted, hdr);

    uint8_t *uv = surface + KEYBOARD_Y_BYTES;
    for (uint32_t py = 0; py < KEYBOARD_HEIGHT; ++py)
    {
        for (uint32_t px = 0; px < KEYBOARD_WIDTH; ++px)
        {
            const uint32_t c = rgba_scratch[static_cast<size_t>(py) * KEYBOARD_WIDTH + px];
            const float a = static_cast<float>((c >> 24u) & 0xffu) / 255.0f;
            const float r = (static_cast<float>(c & 0xffu) * a + 9.0f * (1.0f - a)) / 255.0f;
            const float g =
                (static_cast<float>((c >> 8u) & 0xffu) * a + 13.0f * (1.0f - a)) / 255.0f;
            const float b =
                (static_cast<float>((c >> 16u) & 0xffu) * a + 24.0f * (1.0f - a)) / 255.0f;

            const float yf = 0.2126f * r + 0.7152f * g + 0.0722f * b;
            const float max_luma = hdr ? 158.0f : 235.0f;
            surface[static_cast<size_t>(py) * KEYBOARD_WIDTH + px] =
                static_cast<uint8_t>(std::clamp(16.0f + yf * (max_luma - 16.0f), 16.0f, 235.0f));

            if ((px & 1u) == 0u && (py & 1u) == 0u)
            {
                const float cbf = hdr ? 0.0f : (-0.1146f * r - 0.3854f * g + 0.5f * b);
                const float crf = hdr ? 0.0f : (0.5f * r - 0.4542f * g - 0.0458f * b);
                const size_t uv_idx = static_cast<size_t>(py / 2u) * KEYBOARD_WIDTH + px;
                uv[uv_idx] = static_cast<uint8_t>(std::clamp(128.0f + cbf * 224.0f, 16.0f, 240.0f));
                uv[uv_idx + 1u] =
                    static_cast<uint8_t>(std::clamp(128.0f + crf * 224.0f, 16.0f, 240.0f));
            }
        }
    }
}

} // namespace stream_overlay
