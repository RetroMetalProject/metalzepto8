#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 David Crespo Tascón
#
# RaspMetal: writes the C++ source of the files built into zepto8's kernel and harness (its BIOS), as
# z8_raspmetal.cpp's table: mkbuiltin.py OUT.cpp NAME=FILE...  (NAME is the path zepto8 asks for: pico8/bios.p8)
import sys

def main():
    out, pairs = sys.argv[1], [a.split('=', 1) for a in sys.argv[2:]]
    lines = ['// Made by tools/mkbuiltin.py: do not edit', '#include "z8_raspmetal.h"', '']
    for i, (name, path) in enumerate(pairs):
        data = open(path, 'rb').read()
        lines.append(f'static unsigned char const file{i}[] = {{  // {name}, {len(data)} bytes')
        for j in range(0, len(data), 24):
            lines.append('    ' + ''.join(f'{b},' for b in data[j:j + 24]))
        lines.append('};')
    lines.append('Z8BuiltIn const z8_built_in_files[] = {')
    for i, (name, path) in enumerate(pairs):
        lines.append(f'    {{"{name}", file{i}, sizeof file{i}}},')
    lines.append('};')
    lines.append(f'size_t const z8_built_in_count = {len(pairs)};')
    open(out, 'w').write('\n'.join(lines) + '\n')

main()
