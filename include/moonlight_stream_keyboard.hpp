/*
 * ps5-native-app-boilerplate - ProsperoLight component.
 * Copyright (C) 2026 BlackBearReloaded
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef MOONLIGHT_STREAM_KEYBOARD_HPP
#define MOONLIGHT_STREAM_KEYBOARD_HPP

#include <stddef.h>
#include <stdint.h>

#define MOONLIGHT_KBD_MOD_SHIFT 1
#define MOONLIGHT_KBD_MOD_CTRL 2
#define MOONLIGHT_KBD_MOD_ALT 4

enum class moonlight_keyboard_action : uint8_t
{
    key,
    shift,
    ctrl,
    alt,
    space,
    backspace,
    enter,
    alt_f4,
    close,
};

enum class moonlight_keyboard_style : uint8_t
{
    alpha,
    func,
    modifier,
    primary,
    danger,
};

struct moonlight_keyboard_key
{
    const char *normal;
    const char *shifted;
    uint16_t virtual_key;
    moonlight_keyboard_action action;
    uint8_t width_units;
    moonlight_keyboard_style style;
};

inline constexpr uint32_t moonlight_keyboard_row_units = 145u;

inline constexpr moonlight_keyboard_key moonlight_keyboard_keys[] = {
    // Row 0: Function row (14 keys, sum = 145)
    {"ESC", "ESC", 0x1b, moonlight_keyboard_action::key, 11, moonlight_keyboard_style::danger},
    {"F1", "F1", 0x70, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F2", "F2", 0x71, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F3", "F3", 0x72, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F4", "F4", 0x73, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F5", "F5", 0x74, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F6", "F6", 0x75, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F7", "F7", 0x76, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F8", "F8", 0x77, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F9", "F9", 0x78, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F10", "F10", 0x79, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F11", "F11", 0x7a, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"F12", "F12", 0x7b, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::func},
    {"DEL", "DEL", 0x2e, moonlight_keyboard_action::key, 14, moonlight_keyboard_style::func},

    // Row 1: Numbers row (14 keys, sum = 145)
    {"`", "~", 0xc0, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"1", "!", 0x31, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"2", "@", 0x32, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"3", "#", 0x33, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"4", "$", 0x34, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"5", "%", 0x35, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"6", "^", 0x36, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"7", "&", 0x37, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"8", "*", 0x38, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"9", "(", 0x39, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"0", ")", 0x30, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"-", "_", 0xbd, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"=", "+", 0xbb, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"BACK", "BACK", 0x08, moonlight_keyboard_action::backspace, 15,
     moonlight_keyboard_style::func},

    // Row 2: QWERTY row (14 keys, sum = 145)
    {"TAB", "TAB", 0x09, moonlight_keyboard_action::key, 15, moonlight_keyboard_style::func},
    {"q", "Q", 0x51, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"w", "W", 0x57, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"e", "E", 0x45, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"r", "R", 0x52, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"t", "T", 0x54, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"y", "Y", 0x59, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"u", "U", 0x55, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"i", "I", 0x49, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"o", "O", 0x4f, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"p", "P", 0x50, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"[", "{", 0xdb, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"]", "}", 0xdd, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"\\", "|", 0xdc, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},

    // Row 3: ASDF row (13 keys, sum = 145)
    {"SHIFT", "SHIFT", 0, moonlight_keyboard_action::shift, 18, moonlight_keyboard_style::modifier},
    {"a", "A", 0x41, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"s", "S", 0x53, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"d", "D", 0x44, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"f", "F", 0x46, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"g", "G", 0x47, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"h", "H", 0x48, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"j", "J", 0x4a, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"k", "K", 0x4b, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"l", "L", 0x4c, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {";", ":", 0xba, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"'", "\"", 0xde, moonlight_keyboard_action::key, 10, moonlight_keyboard_style::alpha},
    {"ENTER", "ENTER", 0x0d, moonlight_keyboard_action::enter, 17,
     moonlight_keyboard_style::primary},

    // Row 4: ZXCV row (14 keys, sum = 145)
    {"CTRL", "CTRL", 0, moonlight_keyboard_action::ctrl, 14, moonlight_keyboard_style::modifier},
    {"z", "Z", 0x5a, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"x", "X", 0x58, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"c", "C", 0x43, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"v", "V", 0x56, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"b", "B", 0x42, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"n", "N", 0x4e, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"m", "M", 0x4d, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {",", "<", 0xbc, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {".", ">", 0xbe, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"/", "?", 0xbf, moonlight_keyboard_action::key, 9, moonlight_keyboard_style::alpha},
    {"UP", "UP", 0x26, moonlight_keyboard_action::key, 11, moonlight_keyboard_style::func},
    {"HOME", "HOME", 0x24, moonlight_keyboard_action::key, 15, moonlight_keyboard_style::func},
    {"END", "END", 0x23, moonlight_keyboard_action::key, 15, moonlight_keyboard_style::func},

    // Row 5: Bottom row (8 keys, sum = 145)
    {"ALT", "ALT", 0, moonlight_keyboard_action::alt, 14, moonlight_keyboard_style::modifier},
    {"WIN", "WIN", 0x5b, moonlight_keyboard_action::key, 14, moonlight_keyboard_style::func},
    {"SPACE", "SPACE", 0x20, moonlight_keyboard_action::space, 48, moonlight_keyboard_style::alpha},
    {"ALT+F4", "ALT+F4", 0, moonlight_keyboard_action::alt_f4, 16,
     moonlight_keyboard_style::danger},
    {"LT", "LT", 0x25, moonlight_keyboard_action::key, 11, moonlight_keyboard_style::func},
    {"DN", "DN", 0x28, moonlight_keyboard_action::key, 11, moonlight_keyboard_style::func},
    {"RT", "RT", 0x27, moonlight_keyboard_action::key, 11, moonlight_keyboard_style::func},
    {"FECHAR", "FECHAR", 0, moonlight_keyboard_action::close, 20, moonlight_keyboard_style::danger},
};

inline constexpr uint8_t moonlight_keyboard_row_offsets[] = {0, 14, 28, 42, 55, 69, 77};
inline constexpr uint32_t moonlight_keyboard_key_count = 77;
inline constexpr uint32_t moonlight_keyboard_row_count = 6;

static_assert(sizeof(moonlight_keyboard_keys) / sizeof(moonlight_keyboard_keys[0]) ==
                  moonlight_keyboard_key_count,
              "keyboard layout and key count must agree");

constexpr bool moonlight_keyboard_rows_balanced()
{
    for (uint32_t row = 0; row < moonlight_keyboard_row_count; ++row)
    {
        uint32_t sum = 0;
        for (uint32_t i = moonlight_keyboard_row_offsets[row];
             i < moonlight_keyboard_row_offsets[row + 1]; ++i)
            sum += moonlight_keyboard_keys[i].width_units;
        if (sum != moonlight_keyboard_row_units)
            return false;
    }
    return true;
}

static_assert(moonlight_keyboard_rows_balanced(),
              "every keyboard row width_units must sum to moonlight_keyboard_row_units");

inline uint32_t moonlight_keyboard_row(uint32_t selected)
{
    for (uint32_t row = 0; row < moonlight_keyboard_row_count; ++row)
        if (selected < moonlight_keyboard_row_offsets[row + 1])
            return row;
    return moonlight_keyboard_row_count - 1;
}

inline uint32_t moonlight_keyboard_key_center2(uint32_t row, uint32_t index)
{
    uint32_t prefix = 0;
    for (uint32_t i = moonlight_keyboard_row_offsets[row]; i < index; ++i)
        prefix += moonlight_keyboard_keys[i].width_units;
    return prefix * 2u + moonlight_keyboard_keys[index].width_units;
}

inline uint32_t moonlight_keyboard_move(uint32_t selected, int horizontal, int vertical)
{
    if (selected >= moonlight_keyboard_key_count)
        selected = 0;
    uint32_t row = moonlight_keyboard_row(selected);
    uint32_t start = moonlight_keyboard_row_offsets[row];
    uint32_t count = moonlight_keyboard_row_offsets[row + 1] - start;
    uint32_t column = selected - start;

    if (horizontal)
        column = (column + count + horizontal) % count;
    uint32_t current = start + column;
    if (vertical)
    {
        const int target_center2 = static_cast<int>(moonlight_keyboard_key_center2(row, current));
        row = (row + moonlight_keyboard_row_count + vertical) % moonlight_keyboard_row_count;
        start = moonlight_keyboard_row_offsets[row];
        const uint32_t end = moonlight_keyboard_row_offsets[row + 1];
        uint32_t best = start;
        int best_dist = 0x7fffffff;
        for (uint32_t i = start; i < end; ++i)
        {
            const int center2 = static_cast<int>(moonlight_keyboard_key_center2(row, i));
            const int dist =
                center2 >= target_center2 ? (center2 - target_center2) : (target_center2 - center2);
            if (dist < best_dist)
            {
                best_dist = dist;
                best = i;
            }
        }
        current = best;
    }
    return current;
}

inline const char *moonlight_keyboard_label(uint32_t selected, bool shifted)
{
    if (selected >= moonlight_keyboard_key_count)
        selected = 0;
    return shifted ? moonlight_keyboard_keys[selected].shifted
                   : moonlight_keyboard_keys[selected].normal;
}

#endif
