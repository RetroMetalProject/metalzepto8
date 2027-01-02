/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Copyright (c) 2026 David Crespo Tascón */
/*
 * ZEPTO-8's outer screen (emu_outer.h): its decoration PICO-8's palette as chips. Its keys as the guide's CONTROLS.
 * A .p8.png's extension is .png: every PNG shows.
 */
#include "emu_outer.h"
#include "version.h"

static const char *const s_Exts[] = {".p8", ".png", 0};

static const emu_control_t s_Keyboard[] = {
	{"Arrows, A D W S", "left, right, up, down"}, {"Z, C, N", "O"}, {"X, V, M", "X"}, {"Enter", "PAUSE (PICO-8's menu)"},
	{"Esc, F12", "this menu"}, {"Esc held 2 s", "the launcher"}, {"F11", "the OSD"}, {0, 0}};
static const emu_control_t s_Pads[] = {
	{"D-pad, left stick", "the directions"}, {"South, North", "O"}, {"East, West", "X"}, {"Start", "PAUSE"},
	{"Home", "this menu"}, {"Select + Start held", "the launcher"}, {0, 0}};
static const emu_control_t s_Boot[] = {{"C, H, A", "composite, HDMI, auto"}, {0, 0}};
static const emu_controls_page_t s_Controls[] = {{"KEYBOARD", s_Keyboard}, {"PADS", s_Pads}, {"AT BOOT (TAP)", s_Boot}};

// MetalZepto8: published on GitHub with a version
const emu_outer_t z8_outer = {
	"METALZEPTO8",
	{RMLOOK_DECO_CHIPS, 8, {RMLOOK_RGB (0xFF, 0x00, 0x4D), RMLOOK_RGB (0xFF, 0xA3, 0x00), RMLOOK_RGB (0xFF, 0xEC, 0x27),
				RMLOOK_RGB (0x00, 0xE4, 0x36), RMLOOK_RGB (0x29, 0xAD, 0xFF), RMLOOK_RGB (0x83, 0x76, 0x9C),
				RMLOOK_RGB (0xFF, 0x77, 0xA8), RMLOOK_RGB (0xFF, 0xCC, 0xAA)}},
	1, {{"CARTS", s_Exts, "PICO8", "No carts here."}},
	{"PICO-8 carts on the Raspberry Pi, through zepto8",
	 "Built on Circle (Rene Stange) and circle-stdlib (Stephan M\xFChlstrasser); zepto8 (Sam Hocevar).",
	 "Put your games in the PICO8/ folder. PICO-8 is Lexaloffle's; not affiliated.", 0},
	3, s_Controls,
	"MetalZepto8", METALZEPTO8_VERSION, "https://github.com/RetroMetalProject/metalzepto8", 0, 0, 0, "metalzepto8"};
