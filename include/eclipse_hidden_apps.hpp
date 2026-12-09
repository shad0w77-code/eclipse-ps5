/*
 * ps5-native-app-boilerplate - Eclipse persistent per-host hidden app list.
 * Copyright (C) 2026 BlackBearReloaded
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "app_storage.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace eclipse
{

struct HiddenAppsEntry
{
    std::string host;
    int app_id = 0;
};

inline std::vector<HiddenAppsEntry> &hidden_apps_cache(std::string &loaded_path)
{
    static std::vector<HiddenAppsEntry> cache;
    const std::string path = prosperolight::storage::setting_file("eclipse-hidden-apps.txt");
    if (loaded_path == path)
        return cache;
    loaded_path = path;
    cache.clear();
    FILE *f = std::fopen(path.c_str(), "rb");
    if (!f)
        return cache;
    char line[512];
    while (std::fgets(line, sizeof(line), f))
    {
        std::string s(line);
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
            s.pop_back();
        const std::size_t sep = s.rfind('|');
        if (sep == std::string::npos || sep == 0 || sep + 1 >= s.size())
            continue;
        char *end = nullptr;
        const long id = std::strtol(s.c_str() + sep + 1, &end, 10);
        if (end == s.c_str() + sep + 1 || *end != '\0' || id == 0)
            continue;
        cache.push_back({s.substr(0, sep), static_cast<int>(id)});
    }
    std::fclose(f);
    return cache;
}

inline std::vector<HiddenAppsEntry> &hidden_apps()
{
    static std::string loaded_path;
    return hidden_apps_cache(loaded_path);
}

inline bool save_hidden_apps(const std::vector<HiddenAppsEntry> &entries)
{
    const std::string path = prosperolight::storage::setting_file("eclipse-hidden-apps.txt");
    const std::string tmp = path + ".tmp";
    FILE *f = std::fopen(tmp.c_str(), "wb");
    if (!f)
        return false;
    bool ok = true;
    for (const auto &entry : entries)
    {
        if (entry.host.empty() || entry.app_id == 0)
            continue;
        if (std::fprintf(f, "%s|%d\n", entry.host.c_str(), entry.app_id) < 0)
        {
            ok = false;
            break;
        }
    }
    const int closed = std::fclose(f);
    if (!ok || closed != 0 || std::rename(tmp.c_str(), path.c_str()) != 0)
    {
        std::remove(tmp.c_str());
        return false;
    }
    return true;
}

inline bool is_app_hidden(const std::string &host, int app_id)
{
    if (host.empty() || app_id == 0)
        return false;
    for (const auto &entry : hidden_apps())
    {
        if (entry.host == host && entry.app_id == app_id)
            return true;
    }
    return false;
}

inline unsigned hidden_app_count(const std::string &host)
{
    if (host.empty())
        return 0u;
    unsigned count = 0u;
    for (const auto &entry : hidden_apps())
    {
        if (entry.host == host)
            ++count;
    }
    return count;
}

inline bool toggle_app_hidden(const std::string &host, int app_id, bool persist)
{
    if (host.empty() || app_id == 0)
        return false;
    auto &entries = hidden_apps();
    for (std::size_t i = 0; i < entries.size(); ++i)
    {
        if (entries[i].host == host && entries[i].app_id == app_id)
        {
            entries.erase(entries.begin() + static_cast<std::ptrdiff_t>(i));
            if (persist)
                (void)save_hidden_apps(entries);
            return false;
        }
    }
    entries.push_back({host, app_id});
    if (persist)
        (void)save_hidden_apps(entries);
    return true;
}

} // namespace eclipse
