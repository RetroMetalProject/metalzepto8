// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (c) 2026 David Crespo Tascón
//
// zepto8's machine for components/emu_platform: zepto8's PICO-8 VM (upstream/, with our marked changes)
// behind an emu_machine_t.
//
// The cart: taken by its path (load_path: PICO8/<name>.p8 or .png), loaded and run as zepto8's libretro core does (no
// splash, no shell). zepto8 keeps its own files in PICO8/ (z8_home): cartdata in cdata/<id>.p8d.txt (PICO-8's format),
// cstore/, its config.txt (the pause menu's volumes); it writes the save data at most every 640 ticks, and when the cart
// is left (unload: the VM's destructor), which the platform does before it loads another or goes to the launcher.
//
// A frame: the buttons, one step (a tick; a 30 fps cart draws every second one), zepto8's 128 x 128 picture at 32 bits
// into the platform's frame (small_picture: INTEGER or FILTERED on HDMI, 2X or FIT on composite),
// its sound for the field: 22,050 Hz mono, 367 or 368 samples at 60 Hz, 441 at 50 Hz, so the music keeps its pitch and
// speed while the game runs a frame a field, 17 % slow (the ESP32 version's decision 4).
//
// The buttons (the ESP32 version's layout, changed):
//   the keyboard, player 0 (its whole layout read here: keyboard_own): the directions on the arrows and W A S D; O on
//   Z C N and T U O; X on X V M and Y I P; Enter (and the keypad's) PICO-8's pause. Esc and F12 stay the platform's
//   menu, Esc held 2 s the launcher;
//   the pads (frame6: each button its own), players 0 to 3 on the platform's joypads 1 to 4 (the launcher's players):
//   the d-pad or left stick;
//   south and north O, east and west X; Start the pause; Select + Start held the launcher (the platform's).
//
// A C++ exception out of zepto8 (a broken cart's parse, a library's throw) stops the cart, not the kernel: its last
// picture stays, the menu still works.
#include <cstdio>
#include <cstring>
#include <exception>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

#include "emu_platform.h"
#include "emu_outer.h"
extern "C" const emu_outer_t z8_outer;		// z8_outer.c
#include "esp_log.h"

#include "z8_raspmetal.h"
#include "zepto8.h"
#include "pico8/vm.h"

namespace
{

const char TAG[] = "zepto8";

const int kSide = 128;					// PICO-8's screen
const int kMaxSamples = SOUND_HZ / 50 + 1;		// a 50 Hz field's

const char *const kExts[] = {".p8", ".png", nullptr};	// a .p8.png's extension is .png
const uint8_t kGui[8] = {0, 5, 6, 6, 7, 8, 11, 12};	// the ESP32's screens' colours (unused on the Pi)

std::unique_ptr<z8::pico8::vm> s_vm;
bool s_stopped;						// an exception stopped the cart
lol::u8vec4 s_rgba[kSide * kSide];
int16_t s_samples[kMaxSamples];
int s_nSamples;
long s_owed;						// the samples' fraction carried from field to field
int s_instr, s_instrMax;				// the last tick's Lua instructions, the most since the last `emu`
unsigned s_keys;					// the keyboard's buttons last frame, for `emu`

// PICO-8's buttons as bits: left 0, right 1, up 2, down 3, O 4, X 5, pause 6
enum { kLeft = 1, kRight = 2, kUp = 4, kDown = 8, kO = 16, kX = 32, kPause = 64 };

bool Held (const uint8_t held[32], unsigned usage)
{
	return (held[usage / 8] >> (usage % 8)) & 1;
}

// The keyboard by HID usage (positions, as a US keyboard's: the Spanish keyboard's Z, X, ... are where these are)
unsigned KeyboardButtons ()
{
	uint8_t held[32], pressed[32];
	emu_key_usages (held, pressed);
	auto any = [&held] (std::initializer_list<unsigned> usages)
	{
		for (unsigned u : usages)
			if (Held (held, u))
				return true;
		return false;
	};
	unsigned b = 0;
	if (any ({0x50, 0x04}))			b |= kLeft;	// Left, A
	if (any ({0x4F, 0x07}))			b |= kRight;	// Right, D
	if (any ({0x52, 0x1A}))			b |= kUp;	// Up, W
	if (any ({0x51, 0x16}))			b |= kDown;	// Down, S
	if (any ({0x1D, 0x06, 0x11, 0x17, 0x18, 0x12}))	b |= kO;	// Z C N, T U O
	if (any ({0x1B, 0x19, 0x10, 0x1C, 0x0C, 0x13}))	b |= kX;	// X V M, Y I P
	if (any ({0x28, 0x58}))			b |= kPause;	// Enter, the keypad's Enter
	return b;
}

// A six-button pad (EMU_PAD6_*: west A, south B, east C, north Y) as PICO-8's buttons
unsigned PadButtons (uint16_t p)
{
	unsigned b = 0;
	if (p & EMU_PAD6_LEFT)				b |= kLeft;
	if (p & EMU_PAD6_RIGHT)				b |= kRight;
	if (p & EMU_PAD6_UP)				b |= kUp;
	if (p & EMU_PAD6_DOWN)				b |= kDown;
	if (p & (EMU_PAD6_B | EMU_PAD6_Y))		b |= kO;	// south, north
	if (p & (EMU_PAD6_C | EMU_PAD6_A))		b |= kX;	// east, west
	if (p & EMU_PAD6_START)				b |= kPause;
	return b;
}

void Stop (const char *where, const std::exception &e)
{
	ESP_LOGE (TAG, "%s: %s: the cart is stopped", where, e.what ());
	s_stopped = true;
}

/* ---------------------------------------------------------------- the machine */

uint32_t ColorRgb (uint8_t value, int palette)
{
	(void) value; (void) palette;
	return 0;				// rgb32: the frame holds its own colours
}

cvbsfb_yuv_t Color (uint8_t value, int palette)
{
	(void) value; (void) palette;
	return cvbsfb_yuv_t {0, 0, 0};
}

const char *PaletteLabel (int palette)
{
	(void) palette;
	return "PICO-8";
}

esp_err_t Load (const char *name, uint8_t *rom, size_t size)
{
	(void) name; (void) rom; (void) size;
	return ESP_ERR_NOT_SUPPORTED;		// carts are taken by their path (load_path)
}

void Unload ()
{
	try
	{
		s_vm.reset ();			// zepto8 writes the save data and its config.txt
	}
	catch (const std::exception &e)
	{
		ESP_LOGE (TAG, "unload: %s", e.what ());
	}
	s_stopped = false;
}

esp_err_t LoadPath (const char *name, const char *path, const char *ext)
{
	(void) ext;
	Unload ();
	z8_set_home ((std::string ("/") + emu_machine ()->dir).c_str ());
	const std::string full = std::string ("/") + path;
	try
	{
		s_vm = std::make_unique<z8::pico8::vm> ();
		s_vm->load (full);
		if (s_vm->get_code ().empty ())		// zepto8 keeps no code from a file it couldn't read
		{
			ESP_LOGE (TAG, "%s: not a cart", full.c_str ());
			s_vm.reset ();
			return ESP_FAIL;
		}
		s_vm->run ();
	}
	catch (const std::exception &e)
	{
		ESP_LOGE (TAG, "%s: %s", full.c_str (), e.what ());
		s_vm.reset ();
		return ESP_FAIL;
	}
	s_owed = 0;
	s_instrMax = 0;
	memset (emu_framebuffer (), 0, (size_t) kSide * kSide * 4);
	ESP_LOGI (TAG, "%s loaded (%s)", name, full.c_str ());
	return ESP_OK;
}

bool Pal ()
{
	return false;				// PICO-8 runs 60 ticks a second
}

int Mapper ()
{
	return -1;
}

int ScreenWidth ()
{
	return kSide;
}

void Frame6 (const uint16_t pads[EMU_PADS])
{
	uint32_t *fb = (uint32_t *) emu_framebuffer ();
	if (!s_vm)
	{
		memset (fb, 0, (size_t) kSide * kSide * 4);
		s_nSamples = 0;
		return;
	}

	s_keys = KeyboardButtons ();
	for (int p = 0; p < EMU_PADS; p++)
	{
		const unsigned b = PadButtons (pads[p]) | (p == 0 ? s_keys : 0);
		for (int k = 0; k < 7; k++)
			s_vm->button (p, k, (b >> k) & 1);
	}

	if (!s_stopped)
	{
		try
		{
			s_vm->step (1.f / 60);
			s_instr = s_vm->get_last_instructions ();
			s_instrMax = s_instr > s_instrMax ? s_instr : s_instrMax;
		}
		catch (const std::exception &e)
		{
			Stop ("step", e);
		}
	}

	// The picture: zepto8's (its screen palette and modes applied) as 0xFFRRGGBB
	s_vm->render (s_rgba);
	for (int i = 0; i < kSide * kSide; i++)
		fb[i] = 0xFF000000U | (uint32_t) s_rgba[i].r << 16 | (uint32_t) s_rgba[i].g << 8 | s_rgba[i].b;

	// The sound for this field: SOUND_HZ / the display's rate, the fraction carried
	const int hz = emu_display_hz ();
	s_owed += SOUND_HZ;
	int n = (int) (s_owed / hz);
	s_owed -= (long) n * hz;
	n = n > kMaxSamples ? kMaxSamples : n;
	if (s_stopped)
		memset (s_samples, 0, sizeof s_samples);
	else
		s_vm->get_audio (s_samples, (size_t) n * 2);
	s_nSamples = n;
}

const int16_t *Samples (int *n)
{
	*n = s_nSamples;
	return s_samples;
}

void Reset ()
{
	if (!s_vm)
		return;
	try
	{
		s_vm->reset ();			// the cart read again from its file and run
		s_stopped = false;
	}
	catch (const std::exception &e)
	{
		Stop ("reset", e);
	}
}

// Save states (compat/z8_state.cpp), on a stack of their own: eris calls itself once a level of the cart's tables
extern "C" void z8_on_stack (void (*fn) (void), void *top);
const size_t kStack = 8 * 1024 * 1024;
std::vector<uint8_t> s_state;				// kept: Circle's heap never gives back a block over 512 KB
bool s_stateOk;

bool OnStack (void (*fn) (void))
{
	static uint8_t *s_stack;
	if (!s_stack) s_stack = (uint8_t *) malloc (kStack);
	if (!s_stack) return false;
	s_stateOk = false;
	z8_on_stack (fn, s_stack + kStack);
	return s_stateOk;
}

int StateWrite ()
{
	if (!s_vm || s_stopped)
	{
		emu_state_why ("the cart has stopped");
		return -1;
	}
	s_state.clear ();
	const bool ok = OnStack ([]
	{
		try { s_stateOk = s_vm->save_state (s_state); }
		catch (const std::exception &e) { ESP_LOGE (TAG, "state: %s", e.what ()); }
	});
	if (!ok) emu_state_why ("this cart can't be saved here");
	return ok && emu_state_out (s_state.data (), s_state.size ()) ? 0 : -1;
}

int StateRead (size_t n)
{
	if (!s_vm) return -1;
	s_state.resize (n);
	if (n == 0 || !emu_state_in (s_state.data (), n)) return -1;
	const bool ok = OnStack ([]
	{
		try { s_stateOk = s_vm->load_state (s_state.data (), s_state.size ()); }
		catch (const std::exception &e) { ESP_LOGE (TAG, "state: %s", e.what ()); }
	});
	if (ok) s_stopped = false;
	return ok ? 0 : -1;
}

// `emu`'s machine figures: the last tick's Lua instructions and the most since the last `emu` (zepto8's budget is
// 300,000 a tick), the keyboard's buttons, a stop
void Stat (char *out, size_t len)
{
	snprintf (out, len, "z8_instr %d z8_instr_max %d z8_keys 0x%02x z8_stopped %d", s_instr, s_instrMax, s_keys,
		  s_stopped ? 1 : 0);
	s_instrMax = 0;
}

} // namespace

extern "C" const emu_machine_t Z8_MACHINE = {
	.id = "zepto8",
	.title = "PICO-8",		// the console it plays, on the loading screens (the app: MetalZepto8)
	.dir = "PICO8",
	.exts = kExts,
	.pitch = kSide * 4,
	.overdraw = 0,
	.guard = 0,
	.lead_lines = 0,
	.ring_lines = 0,
	.video_heap_max = 0,
	.sample_phase = 0,
	.gui = kGui,
	.palettes = 1,
	.default_palette = 0,
	.palette_label = PaletteLabel,
	.color = Color,
	.load = Load,
	.unload = Unload,
	.pal = Pal,
	.mapper = Mapper,
	.frame = nullptr,
	.screen_width = ScreenWidth,
	.keyboard_free = false,
	.default_width = 0,
	.samples = Samples,
	.reset = Reset,
	.battery = nullptr,
	.stat = Stat,
	.setting = nullptr,
	.settings = 0,
	.default_setting = 0,
	.setting_label = nullptr,
	.setting_set = nullptr,
	.color_rgb = ColorRgb,
	.rgb32 = true,
	.tv_width = false,
	.samples_stereo = nullptr,
	.frame6 = Frame6,
	.release = nullptr,
	.pixel_shape = nullptr,
	.buttons_normal = true,
	.keyboard_own = true,
	.screen_height = kSide,
	.load_path = LoadPath,
	.small_picture = true,
	.ui = &emu_outer_ui,			// RaspMetal: every machine's own screens (in the
	.outer = &z8_outer,			// struct's order: C++ designated initializers)
	.state_write = StateWrite,
	.state_read = StateRead,
};
