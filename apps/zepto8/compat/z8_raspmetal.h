// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// RaspMetal: what zepto8's marked changes and our stand-ins call, the same on the Pi and the PC:
// - the base folder: the card's PICO8/ on the Pi, the harness's --home on the PC (zepto8's own is
//   $HOME/.lexaloffle/zepto-8);
// - folders made and listed through POSIX calls: newlib's glue to FatFs on the Pi (this toolchain's std::filesystem
//   has no mkdir or dirent behind it), the C library on the PC;
// - files built into the kernel (zepto8's BIOS), made by tools/mkbuiltin.py at build time.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

void z8_set_home(char const *path);
std::string const &z8_home();

// The first seed of each run (zepto8's private_init_ram): the one given (z8run --seed), else false and the clock
void z8_set_seed(int32_t seed);
bool z8_seed(int32_t *seed);

bool z8_make_dirs(std::string const &path);
bool z8_file_exists(std::string const &path);
// The folders and the files in path, each list sorted; false if it can't be opened
bool z8_list_dir(std::string const &path, std::vector<std::string> &dirs, std::vector<std::string> &files);

// A file built into the kernel by its path as zepto8 asks for it ("pico8/bios.p8"), or nullptr
unsigned char const *z8_built_in_file(char const *path, size_t *size);

// The table tools/mkbuiltin.py writes
struct Z8BuiltIn
{
    char const *path;
    unsigned char const *data;
    size_t size;
};
extern Z8BuiltIn const z8_built_in_files[];
extern size_t const z8_built_in_count;
