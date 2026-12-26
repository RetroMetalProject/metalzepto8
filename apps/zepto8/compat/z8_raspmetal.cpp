// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// RaspMetal: see z8_raspmetal.h.
#include "z8_raspmetal.h"

#include <algorithm>
#include <cstring>

#include <dirent.h>
#include <sys/stat.h>

namespace
{

std::string s_home = "/PICO8";
bool s_seeded;
int32_t s_seed;

} // namespace

void z8_set_home(char const *path)
{
    s_home = path;
    while (s_home.size() > 1 && s_home.back() == '/')
        s_home.pop_back();
}

std::string const &z8_home()
{
    return s_home;
}

void z8_set_seed(int32_t seed)
{
    s_seed = seed;
    s_seeded = true;
}

bool z8_seed(int32_t *seed)
{
    *seed = s_seed;
    return s_seeded;
}

bool z8_file_exists(std::string const &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

bool z8_make_dirs(std::string const &dir)
{
    // Each prefix ending before a '/', then the whole path; FatFs takes no trailing '/'
    std::string path = dir;
    while (path.size() > 1 && path.back() == '/')
        path.pop_back();
    for (size_t i = 1; i <= path.size(); ++i)
    {
        if (i < path.size() && path[i] != '/')
            continue;
        std::string const part = path.substr(0, i);
        struct stat st;
        if (stat(part.c_str(), &st) == 0)
            continue;
        if (mkdir(part.c_str(), 0777) != 0)
            return false;
    }
    return true;
}

bool z8_list_dir(std::string const &path, std::vector<std::string> &dirs, std::vector<std::string> &files)
{
    DIR *dir = opendir(path.c_str());
    if (!dir)
        return false;
    while (struct dirent *entry = readdir(dir))
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        std::string const full = path + "/" + entry->d_name;
        struct stat st;
        bool const is_dir = stat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
        (is_dir ? dirs : files).push_back(entry->d_name);
    }
    closedir(dir);
    std::sort(dirs.begin(), dirs.end());
    std::sort(files.begin(), files.end());
    return true;
}

unsigned char const *z8_built_in_file(char const *path, size_t *size)
{
    for (size_t i = 0; i < z8_built_in_count; ++i)
    {
        if (strcmp(z8_built_in_files[i].path, path) == 0)
        {
            *size = z8_built_in_files[i].size;
            return z8_built_in_files[i].data;
        }
    }
    return nullptr;
}
