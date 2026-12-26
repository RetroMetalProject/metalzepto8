// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// RaspMetal: a stand-in for Lol Engine's <lol/sys/init.h>. zepto8's PICO-8 core takes only get_data_path from it;
// paths are used as given (the card's on the Pi, the harness's on the PC).
#pragma once

#include <string>

namespace lol::sys
{

inline std::string get_data_path(std::string const &file) { return file; }

} // namespace lol::sys
