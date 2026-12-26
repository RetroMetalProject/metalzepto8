// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// zepto8: PICO-8 carts through zepto8's PICO-8 core on components/emu_platform. The machine is z8_machine.cpp.
//
#include <circle/startup.h>

#include "emu_platform.h"

extern "C" const emu_machine_t Z8_MACHINE;

int main (void)
{
	if (emu_platform_run (&Z8_MACHINE) == 1)
	{
		reboot ();
		return EXIT_REBOOT;
	}
	halt ();
	return EXIT_HALT;
}
