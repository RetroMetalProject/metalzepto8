# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (c) 2026 David Crespo Tascón
#
# zepto8: build with `tools/rpi build zepto8`. A standard-library kernel
# on components/emu_platform: zepto8's PICO-8 core (upstream/, imported by tools/import.sh, our changes marked
# "RaspMetal" and built only with Z8_RASPMETAL), the stand-ins for Lol Engine (compat/), the BIOS built in
# (tools/mkbuiltin.py) and our machine (z8_machine.cpp). The same upstream/ and compat/ build on the PC (host/Makefile)
# with the same flags, so the PC's frames are the Pi's (checked in QEMU, P0).

COMPONENTS = rmlink rmfiles rmsettings rmapps rmui rmlook rmbrowse rminput rminputui rmvideo rmsound rmnet rmnetui emu_platform filecmd rmboot

include ../../mk/circle-stdlib.mk

UP	 = upstream/src
CORE	 = $(addprefix $(UP)/,vm.o bios.o synth.o filter.o textfile.o pico8/vm.o pico8/cart.o pico8/private.o \
	   pico8/gfx.o pico8/code.o pico8/render.o pico8/sfx.o pico8/api.o)
LUA	 = $(addprefix $(UP)/3rdparty/z8lua/,lapi.o lcode.o ldebug.o ldo.o ldump.o lfunc.o lgc.o llex.o lmem.o \
	   lobject.o lopcodes.o lparser.o lstate.o lstring.o ltable.o ltm.o lundump.o lvm.o lzio.o lctype.o lauxlib.o \
	   lbaselib.o lcorolib.o ltablib.o lstrlib.o lpico8lib.o linit.o ldblib.o eris.o)
OURS	 = z8_machine.o compat/z8_raspmetal.o compat/z8_cpu.o compat/z8_state.o compat/z8_stack.o compat/z8_lodepng.o z8_builtin.o
Z8OBJS	 = $(OURS) $(CORE)
OBJS	 = main.o $(Z8OBJS) $(LUA) \
	   emu_kernel.o rmfan.o rmsplash.o rmsplashdraw.o emu_screens.o emu_states.o rmui.o rmlink.o rmsettings.o rmclock.o rmnet.o udpconnection.o rmnetui.o rmnetui_pi.o rmfileserver.o qrcodegen.o rmfiles.o rmapps.o rminput.o rmpadmap.o rmvideo.o \
	   rmsound.o usbdevicefactory.o usbgamepadxboxone.o \
	  emu_outer.o rminputui.o rminputui_pi.o emu_card.o emu_files.o rmlook.o rmlookvideo.o rmbrowse.o rmimage.o rmimagedevice.o fm.o fmscreen.o fmkeys.o fmhost.o z8_outer.o

# As host/Makefile: C++20 (zepto8's <format>), -ffp-contract=off (the PC's arithmetic: zepto8 draws lines and makes its
# sound in floating point), NDEBUG, Z8_RASPMETAL, the forced header, compat/ before the lol headers
Z8INC	 = -I compat -I $(UP) -I $(UP)/3rdparty/lolengine/lol/include -I $(RASPMETAL)/apps/pixphant01/third_party/lodepng
Z8FLAGS	 = -std=c++20 -O2 -ffp-contract=off -DNDEBUG -DZ8_RASPMETAL=1 -include compat/z8_force.h $(Z8INC)
EXTRAINCLUDE += -I$(RASPMETAL)/components/emu_platform/compat
$(Z8OBJS) $(Z8OBJS:.o=.d): CPPFLAGS += $(Z8FLAGS)
# upstream as it ships (its warnings are upstream's), and lodepng
$(CORE) $(CORE:.o=.d) compat/z8_lodepng.o compat/z8_lodepng.d: CPPFLAGS += -w

# rmnet (the cable or Wi-Fi, as the launcher) and NETWORK (rmnetui), the Wi-Fi libraries before
# circle-stdlib's own list; the DHCP fix (patches/circle/0002) through udpconnection.o
DEFINE	+= -DEMU_RMNET
EXTRALIBS = $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a $(CIRCLEHOME)/addon/wlan/libwlan.a \
	    $(CIRCLEHOME)/lib/sound/libsound.a
EXTRACLEAN = z8_builtin.cpp compat/*.o compat/*.d $(UP)/*.o $(UP)/*.d $(UP)/pico8/*.o $(UP)/pico8/*.d \
	     $(UP)/3rdparty/z8lua/*.o $(UP)/3rdparty/z8lua/*.d

include $(CIRCLEHOME)/Rules.mk
include ../../mk/circle-stdlib-end.mk

# z8lua as C++, with its build's defines (after Rules.mk: its own rules come first)
$(LUA): %.o: %.c
	@echo "  CPP   $@"
	@$(CPP) $(CPPFLAGS) $(Z8FLAGS) -xc++ -w -DLUA_USE_POSIX -DLUA_USE_STRTODHEX -c -o $@ $<
$(LUA:.o=.d): %.d: %.c
	@$(CPP) $(CPPFLAGS) $(Z8FLAGS) -xc++ -M -MG -MT $*.o -MT $@ -MF $@ $<

# The BIOS built in
z8_builtin.cpp: $(UP)/pico8/bios.p8 tools/mkbuiltin.py
	python3 tools/mkbuiltin.py $@ pico8/bios.p8=$(UP)/pico8/bios.p8

-include $(DEPS)
