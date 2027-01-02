// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// zepto8's save states, for the Pi and the PC's z8run: the cart's Lua coroutine through eris, which z8lua has (the BIOS's
// own functions by their names: bios.p8's __z8_state_*), then PICO-8's memory and the VM's own state. Between two ticks, on the main
// thread. Another BIOS's or another build's state is refused: a function of the BIOS may be halfway in the coroutine.
#include <lol/msg>      // lol::msg
#include <cstring>
#include <string>
#include <type_traits>
#include <vector>

#include "z8_raspmetal.h"
#include "zepto8.h"
#include "pico8/vm.h"
#include "bios.h"
#include "z8_cpu.h"
#include "3rdparty/z8lua/eris.h"

namespace z8::pico8
{

namespace
{
constexpr uint32_t VERSION = 1;
struct head { char magic[4]; uint32_t version, bios, plain, lua; };

uint32_t hash(void const *p, size_t n)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; ++i)
        h = (h ^ static_cast<uint8_t const *>(p)[i]) * 16777619u;
    return h;
}

std::vector<uint8_t> *s_out;
struct chunk { uint8_t const *p; size_t n; } s_in;

int writer(lua_State *, void const *p, size_t n, void *)
{
    s_out->insert(s_out->end(), static_cast<uint8_t const *>(p), static_cast<uint8_t const *>(p) + n);
    return 0;
}

char const *reader(lua_State *, void *, size_t *n)
{
    *n = s_in.n;
    s_in.n = 0;
    return *n ? reinterpret_cast<char const *>(s_in.p) : nullptr;
}

int dump(lua_State *l)          // protected: eris raises errors
{
    lua_settop(l, 0);
    lua_getglobal(l, "__z8_state_perms");
    lua_pushboolean(l, 0);
    lua_call(l, 1, 1);
    lua_getglobal(l, "__z8_state_get");
    lua_call(l, 0, 1);
    eris_dump(l, writer, nullptr);
    return 0;
}

int undump(lua_State *l)        // returns what __z8_state_get gave
{
    lua_settop(l, 0);
    lua_getglobal(l, "__z8_state_perms");
    lua_pushboolean(l, 1);
    lua_call(l, 1, 1);
    eris_undump(l, reader, nullptr);
    return 1;
}

bool protect(lua_State *l, int (*fn)(lua_State *), int results)
{
    lua_gc(l, LUA_GCSTOP, 0);
    lua_pushcfunction(l, fn);
    bool const ok = lua_pcall(l, 0, results, 0) == LUA_OK;
    if (!ok)
    {
        char const *message = lua_tostring(l, -1);
        lol::msg::error("state: %s\n", message ? message : "?");
        lua_pop(l, 1);
    }
    lua_gc(l, LUA_GCRESTART, 0);
    return ok;
}
} // namespace

// Everything the VM holds as plain memory, in one order for both ways
template<class T> void vm::plain_state(T xfer)
{
    // numbers and arrays of them, no pointer (fix32 has constructors, so they aren't "trivially copyable")
    static_assert(std::is_trivially_destructible_v<state> && std::is_trivially_destructible_v<memory>);
    xfer((void *)&m_ram, sizeof m_ram);
    xfer((void *)&m_state, sizeof m_state);
    xfer((void *)&m_front_buffer, sizeof m_front_buffer);
    xfer((void *)&m_front_draw_state, sizeof m_front_draw_state);
    xfer((void *)&m_front_hw_state, sizeof m_front_hw_state);
    xfer((void *)&m_multiscreen_current, sizeof m_multiscreen_current);
    xfer((void *)&m_multiscreens_x, sizeof m_multiscreens_x);
    xfer((void *)&m_multiscreens_y, sizeof m_multiscreens_y);
    xfer((void *)&m_time, sizeof m_time);
    xfer((void *)&m_instructions, sizeof m_instructions);
    xfer((void *)&m_max_instructions, sizeof m_max_instructions);
    xfer((void *)&m_flip_cycles, sizeof m_flip_cycles);
    xfer((void *)&z8_cycles, sizeof z8_cycles);
    xfer((void *)&m_time_by_updates, sizeof m_time_by_updates);
    xfer((void *)&m_print_flips, sizeof m_print_flips);
    xfer((void *)&m_pcm_read, sizeof m_pcm_read);
    xfer((void *)&m_pcm_phase, sizeof m_pcm_phase);
    xfer((void *)&m_pcm_cur, sizeof m_pcm_cur);
    xfer((void *)&m_pcm_lp, sizeof m_pcm_lp);
}

bool vm::save_state(std::vector<uint8_t> &out)
{
    size_t const at = out.size();
    head h = {{'Z', '8', 'S', 'T'}, VERSION, hash(m_bios->get_code().data(), m_bios->get_code().size()), 0, 0};
    auto put = [&out](void const *p, size_t n) { out.insert(out.end(), (uint8_t const *)p, (uint8_t const *)p + n); };
    auto put_block = [&put](void const *p, size_t n) { uint32_t const size = uint32_t(n); put(&size, 4); put(p, n); };
    put(&h, sizeof h);
    put_block(m_cart.get_filename().data(), m_cart.get_filename().size());
    put_block(m_cartdata.data(), m_cartdata.size());
    uint8_t const has_param = m_run_param.has_value();
    put(&has_param, 1);
    put_block(has_param ? m_run_param->data() : "", has_param ? m_run_param->size() : 0);
    put_block(m_pcm.data(), m_pcm.size());
    uint32_t const crumbs = uint32_t(breadcrumbs.size()), screens = uint32_t(m_multiscreens.size());
    put(&crumbs, 4);
    for (auto const &b : breadcrumbs)
        for (auto const *s : {&b.cart_path, &b.title, &b.params})
            put_block(s->data(), s->size());
    put(&screens, 4);
    for (auto const &s : m_multiscreens)
        put(s.get(), sizeof *s);
    plain_state(put);
    h.plain = uint32_t(out.size() - at - sizeof h);

    s_out = &out;
    bool const ok = protect(m_lua, dump, 0);
    h.lua = uint32_t(out.size() - at - sizeof h - h.plain);
    memcpy(out.data() + at, &h, sizeof h);
    if (!ok)
        out.resize(at);
    return ok;
}

bool vm::load_state(uint8_t const *data, size_t size)
{
    head h;
    if (size < sizeof h)
        return false;
    memcpy(&h, data, sizeof h);
    if (memcmp(h.magic, "Z8ST", 4) != 0 || h.version != VERSION || h.bios != hash(m_bios->get_code().data(), m_bios->get_code().size())
        || h.plain > size - sizeof h || h.lua > size - sizeof h - h.plain)
        return false;

    // the VM's part read whole before anything changes
    uint8_t const *p = data + sizeof h, *const end = p + h.plain;
    bool ok = true;
    auto get = [&](void *to, size_t n) { if (n > size_t(end - p)) ok = false; else memcpy(to, p, n), p += n; };
    auto get_string = [&]
    {
        uint32_t n = 0;
        get(&n, 4);
        std::string s;
        if (n > size_t(end - p))
            ok = false;
        else
            s.assign(reinterpret_cast<char const *>(p), n), p += n;
        return s;
    };
    std::string const filename = get_string(), cartdata = get_string();
    uint8_t has_param = 0;
    get(&has_param, 1);
    std::string const param = get_string(), pcm = get_string();
    uint32_t crumbs = 0, screens = 0;
    get(&crumbs, 4);
    std::vector<breadcrumb_path> path;
    for (uint32_t i = 0; ok && i < crumbs; ++i)
    {
        breadcrumb_path b;
        b.cart_path = get_string(), b.title = get_string(), b.params = get_string();
        path.push_back(b);
    }
    get(&screens, 4);
    decltype(m_multiscreens) multi;
    for (uint32_t i = 0; ok && i < screens && i < 64; ++i)
    {
        multi.push_back(std::make_shared<u4mat2<128, 128>>());
        get(multi.back().get(), sizeof *multi.back());
    }
    size_t need = 0;
    plain_state([&need](void *, size_t n) { need += n; });
    if (!ok || need != size_t(end - p))
        return false;

    s_in = {data + sizeof h + h.plain, h.lua};
    if (!protect(m_lua, undump, 1))
        return false;
    // from here it goes through: the table is on the stack

    if (filename != m_cart.get_filename())      // a cart of several had loaded another
        load_cart(m_cart, filename);
    if (cartdata != m_cartdata)
        private_cartdata(cartdata);             // its save file open, before the memory it reads into
    m_run_param = has_param ? opt<std::string>(param) : std::nullopt;
    m_pcm.assign(pcm.begin(), pcm.end());
    breadcrumbs = path;
    m_multiscreens = multi;
    plain_state(get);
    m_in_pause = false;
    m_sandbox_lua = m_lua;                      // the coroutine that set it goes

    lua_getglobal(m_lua, "__z8_state_set");
    lua_insert(m_lua, -2);
    if (lua_pcall(m_lua, 1, 0, 0) != LUA_OK)
        lua_pop(m_lua, 1);
    return true;
}

} // namespace z8::pico8
