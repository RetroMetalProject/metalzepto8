// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// zepto8: PICO-8 0.2.7's virtual CPU, as measured by probes against it. Its unit is the cycle of a
// 2^23 Hz clock (the manual's "8MHz"): a 30 fps frame is 2^23 / 30 = 279,620 cycles, a 60 fps one 139,810, and
// stat (1) is the cycles since the last flip over the frame's (in its 16.16 bits: cycles * 15 / 64 at 30 fps).
//
// The cart's Lua is charged per instruction (z8_op_cycles, in z8lua's opcode order), PICO-8's API by its own functions
// (z8_charge). Only functions compiled after the BIOS are charged (z8lua's Proto::z8_charge, from z8_charge_new): zepto8
// writes part of PICO-8's API in Lua, which PICO-8 runs natively at its own cost.
#pragma once

#include <cstdint>

extern int64_t z8_cycles;               // the cart's cycles since the VM started
extern bool z8_charge_new;              // functions compiled from now on are the cart's
extern uint8_t const z8_op_cycles[];    // cycles an instruction, by opcode
extern uint8_t const z8_op_free[];      // zeros: the BIOS's functions

inline void z8_charge(int64_t n) { z8_cycles += n; }

// The API's own cycles, charged when the call is the cart's: z8_api for zepto8's C++ API (L its calling thread,
// vm::m_sandbox_lua), the cart's code anywhere up the calls (the BIOS's Lua wrappers, such as rnd's, call it on the
// cart's behalf); z8_api_direct for z8lua's C functions, called by the cart's code itself (not when the BIOS uses them).
// Proto::z8_charge: 1 the cart's, 2 the BIOS's glue in the cart's chunk (free, not the cart's), 0 the BIOS's
struct lua_State;
bool z8_from_cart(lua_State *L, bool direct);
inline void z8_api(lua_State *L, int64_t n) { if (n && L && z8_from_cart(L, false)) z8_cycles += n; }
inline void z8_api_direct(lua_State *L, int64_t n) { if (n && z8_from_cart(L, true)) z8_cycles += n; }

// Charges what it has gathered when the function returns, at least floor (print, map, tline)
struct z8_api_guard
{
    lua_State *L;
    int64_t n = 0, floor = 0;
    ~z8_api_guard() { z8_api(L, n > floor ? n : floor); }
};

// ^ beyond its opcode's 18: 16 for each fractional bit down to the exponent's lowest set one (0.5: 16, 0.25: 32, 0.0001's
// 0x0.0006: 240), 16 less with a negative base; an exponent of 0 16 less, 2 in all whatever the base (probed: a probe labelled
// 0.0001 "0" too, and the comparison kept the last, so exponent 0 had taken 0.0001's 240)
inline int z8_pow_extra(int32_t base_bits, int32_t exp_bits)
{
    uint32_t const f = uint32_t(exp_bits) & 0xffff;
    int k = f ? 16 - __builtin_ctz(f) : exp_bits == 0 ? -1 : 0;
    if (base_bits < 0 && k > 0)
        --k;
    return 16 * k;
}
