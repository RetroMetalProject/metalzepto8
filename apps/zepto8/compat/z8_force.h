// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// RaspMetal: forced into every file of zepto8's copy and z8lua (-include): the standard headers they used
// without including them, which older libstdc++ headers brought in by the way and GCC 15's no longer do (memset, INT_MAX,
// std::as_const, the global abs (double) of <math.h>)
#pragma once

#ifdef __cplusplus
#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <math.h>
#include <stdlib.h>
#endif
