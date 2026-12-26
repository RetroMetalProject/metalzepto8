// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// zepto8: PICO-8 0.2.7's virtual CPU (z8_cpu.h). The cycles an instruction, by z8lua's opcode, from stat (1)
// probes against PICO-8 0.2.7.
#include "z8_cpu.h"

#include "3rdparty/z8lua/lopcodes.h"
#include "3rdparty/z8lua/lstate.h"
#include "3rdparty/z8lua/lobject.h"

int64_t z8_cycles = 0;
bool z8_charge_new = false;

// In lopcodes.h's order
uint8_t const z8_op_cycles[] =
{
    1, // OP_MOVE
    1, // OP_LOADK
    1, // OP_LOADKX
    2, // OP_LOADBOOL
    2, // OP_LOADNIL
    2, // OP_GETUPVAL
    2, // OP_GETTABUP
    2, // OP_GETTABLE
    2, // OP_SETTABUP
    2, // OP_SETUPVAL
    2, // OP_SETTABLE
    2, // OP_NEWTABLE
    2, // OP_SELF
    1, // OP_ADD
    1, // OP_SUB
    2, // OP_MUL
    2, // OP_DIV
    2, // OP_MOD
    18, // OP_POW
    2, // OP_IDIV
    1, // OP_BAND
    1, // OP_BOR
    1, // OP_BXOR
    1, // OP_SHL
    1, // OP_SHR
    1, // OP_LSHR
    1, // OP_ROTL
    1, // OP_ROTR
    1, // OP_UNM
    1, // OP_BNOT
    2, // OP_NOT
    1, // OP_PEEK
    1, // OP_PEEK2
    1, // OP_PEEK4
    2, // OP_LEN
    2, // OP_CONCAT
    2, // OP_JMP
    2, // OP_EQ
    2, // OP_LT
    2, // OP_LE
    2, // OP_TEST
    2, // OP_TESTSET
    2, // OP_CALL
    2, // OP_TAILCALL
    2, // OP_RETURN
    2, // OP_FORLOOP
    2, // OP_FORPREP
    2, // OP_TFORCALL
    1, // OP_TFORLOOP
    2, // OP_SETLIST
    2, // OP_CLOSURE
    2, // OP_VARARG
    0, // OP_EXTRAARG
};
static_assert(sizeof(z8_op_cycles) == NUM_OPCODES, "a cost for each of z8lua's opcodes");

uint8_t const z8_op_free[NUM_OPCODES] = { 0 };

// Whether the call under way in L is the cart's: the nearest Lua function up the calls (direct: the caller itself) is
// the cart's (Proto::z8_charge 1), not the BIOS's (0) or its glue (2)
bool z8_from_cart(lua_State *L, bool direct)
{
    int depth = 0; // a bounded walk: a bad chain can't hold the board (Lua's own limit is 200 C levels)
    for (CallInfo *ci = L->ci ? L->ci->previous : nullptr; ci && depth < 1000; ci = ci->previous, ++depth)
    {
        if (!isLua(ci))
        {
            if (direct)
                return false;
            continue;
        }
        lu_byte const c = clLvalue(ci->func)->p->z8_charge;
        if (direct || c)
            return c == 1;
    }
    return false;
}
