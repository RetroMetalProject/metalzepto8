// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// RaspMetal: a stand-in for Lol Engine's <lol/engine.h>. zepto8's PICO-8 core takes only lol::net::http::client from
// it, for the BBS (`load #id`). Until the BBS phase the client answers at once with an
// error: no network. The interface is the engine's src/lol/net/http.h at lolengine 63e049da.
#pragma once

#include <cstdint>
#include <string>

namespace lol::net::http
{

enum class status : uint8_t
{
    ready   = 0,
    pending = 1,
    success = 2,
    error   = 3,
};

class client
{
public:
    void get(std::string const &url) { m_url = url; m_status = status::error; }
    void reset() { m_url.clear(); m_result.clear(); m_status = status::ready; }
    status get_status() const { return m_status; }
    std::string const &get_url() const { return m_url; }
    std::string const &get_result() const { return m_result; }

private:
    status m_status = status::ready;
    std::string m_url, m_result;
};

} // namespace lol::net::http
