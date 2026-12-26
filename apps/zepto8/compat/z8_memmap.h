// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// RaspMetal: PICO-8 0.2.7's memory mapping, probed against it, for zepto8's memory access (peek,
// poke, memcpy, memset), z8lua's peek operators (@ % $) and the drawing (the sprite sheet, the screen, the frame shown).
//
// The 8 KB blocks at 0x0000 (GFX, 0x5f54) and 0x6000 (SCREEN, 0x5f55) are pointers to the memory they show ("pointers to
// a separate video ram", the manual), each followed once: GFX 0x60 with SCREEN 0x00 swaps the two blocks.
// - A pointer's value is the block's address >> 8: 0x60, or a multiple of 0x20 from 0x80 (0x80, 0xa0, 0xc0, 0xe0);
//   SCREEN also 0x00. Any other value (0x10, 0x20, 0x40, 0x70, 0x81, 0x90, 0xff) is the default, 0x00 for GFX, 0x60
//   for SCREEN; the register keeps what was poked.
// - A map in upper memory (0x5f56 >= 0x80) takes from its address to 0xffff: a block that overlaps it is the default
//   (a map at 0x90 sends GFX 0x80 back to 0x0000; one at 0xa0 or 0xa1 doesn't).
#pragma once

#include <cstdint>

// The address of the memory a block shows: GFX (0x5f54, default 0x0000) or SCREEN (0x5f55, default 0x6000)
static inline int z8_block_base(uint8_t const *ram, bool screen)
{
    int const v = ram[screen ? 0x5f55 : 0x5f54];
    int const def = screen ? 0x6000 : 0x0000;
    if (!(v == 0x60 || (screen && v == 0x00) || (v >= 0x80 && (v & 0x1f) == 0)))
        return def;
    int const base = v << 8, map = ram[0x5f56];
    if (base >= 0x8000 && map >= 0x80 && base + 0x2000 > (map << 8))
        return def;
    return base;
}

// The memory an address reads and writes: 0x0000-0x1fff through GFX, 0x6000-0x7fff through SCREEN, the rest as is
static inline int z8_translate(uint8_t const *ram, int addr)
{
    addr &= 0xffff;
    if (addr < 0x2000)
        return z8_block_base(ram, false) + addr;
    if (addr >= 0x6000 && addr < 0x8000)
        return z8_block_base(ram, true) + (addr - 0x6000);
    return addr;
}
