/*
 * ps5-native-app-boilerplate - Client launch preferences without config ABI changes.
 * Copyright (C) 2026 BlackBearReloaded
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include "app_storage.hpp"
#include <cstdint>
#include <cstdio>
namespace prosperolight
{
struct ClientPreferences
{
    bool custom_fps = false;
    bool optimize = true;
    bool mute_host = true;
    bool show_statistics_at_start = false;
    // Configure Videodec2 at least at the level 01.000.090 used for the selected resolution
    // and frame rate, instead of only the level the host encoder writes in its SPS.
    bool decoder_level_for_fps = false;
    // Reserve at least four decoder pictures, as 01.000.090 did, instead of the stream's
    // minimum plus one.
    bool decoder_four_pictures = false;
    // Eclipse HUD overlay level: 1 = Minimal, 2 = Compact, 3 = Detailed.
    std::uint8_t overlay_level = 1;
    // Post-session network/bitrate advisor popup (off by default).
    bool bitrate_advisor = false;
    // Eclipse HUD overlay scale in percent (75, 90, 100, 115, 130, 150).
    std::uint8_t overlay_scale_percent = 100;
};
inline std::uint8_t normalize_overlay_scale_percent(int value)
{
    switch (value)
    {
    case 75:
    case 90:
    case 100:
    case 115:
    case 130:
    case 150:
        return static_cast<std::uint8_t>(value);
    default:
        return 100u;
    }
}
inline ClientPreferences &client_preferences()
{
    static ClientPreferences value = []
    {
        ClientPreferences p;
        if (FILE *f = std::fopen(storage::setting_file("prosperolight-client.bin").c_str(), "rb"))
        {
            unsigned char b[7]{};
            if (std::fread(b, 1, 7, f) == 7 && b[0] == 'P' && b[1] == 'L' && b[2] == 'C' &&
                b[3] == 1 && b[4] <= 1 && b[5] <= 1 && b[6] <= 1)
            {
                // Optional trailing bytes are absent in older preferences (defaults apply).
                const bool statistics = std::fgetc(f) == 1;
                const bool level = std::fgetc(f) == 1;
                const bool pictures = std::fgetc(f) == 1;
                const int raw_overlay = std::fgetc(f);
                const std::uint8_t overlay = (raw_overlay >= 1 && raw_overlay <= 3)
                                                 ? static_cast<std::uint8_t>(raw_overlay)
                                                 : 1u;
                const bool advisor = std::fgetc(f) == 1;
                const int raw_scale = std::fgetc(f);
                const std::uint8_t scale = normalize_overlay_scale_percent(raw_scale);
                p = {b[4] != 0, b[5] != 0, b[6] != 0, statistics,
                     level,     pictures,  overlay,   advisor, scale};
            }
            std::fclose(f);
        }
        return p;
    }();
    return value;
}
inline bool client_preferences_save(ClientPreferences p)
{
    if (p.overlay_level < 1u || p.overlay_level > 3u)
        p.overlay_level = 1u;
    p.overlay_scale_percent = normalize_overlay_scale_percent(p.overlay_scale_percent);
    const auto path = storage::setting_file("prosperolight-client.bin"), tmp = path + ".tmp";
    FILE *f = std::fopen(tmp.c_str(), "wb");
    if (!f)
        return false;
    const unsigned char b[] = {'P',
                               'L',
                               'C',
                               1,
                               static_cast<unsigned char>(p.custom_fps),
                               static_cast<unsigned char>(p.optimize),
                               static_cast<unsigned char>(p.mute_host),
                               static_cast<unsigned char>(p.show_statistics_at_start),
                               static_cast<unsigned char>(p.decoder_level_for_fps),
                               static_cast<unsigned char>(p.decoder_four_pictures),
                               static_cast<unsigned char>(p.overlay_level),
                               static_cast<unsigned char>(p.bitrate_advisor),
                               static_cast<unsigned char>(p.overlay_scale_percent)};
    const bool ok = std::fwrite(b, 1, sizeof(b), f) == sizeof(b);
    const int closed = std::fclose(f);
    if (!ok || closed || std::rename(tmp.c_str(), path.c_str()))
    {
        std::remove(tmp.c_str());
        return false;
    }
    client_preferences() = p;
    return true;
}
} // namespace prosperolight
