SYSROOT ?= $(HOME)/.cache/q2/sysroot
Q2_CC ?= clang
Q2_LD ?= ld.lld
CFLAGS ?= -O2 -Wall -Wextra -Werror
Q2_FLAGS = --target=mipsel-linux-gnu --sysroot="$(SYSROOT)" -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008
Q2_OBJECTS = build/q2/app.o build/q2/platform_q2.o build/q2/browse.o build/q2/crt-q2.o build/q2/q2pod_scheme.o build/q2/worldclock.o build/q2/extra_tools.o
CARD = dist/.utilities-app
ICONS = $(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png

all: dist/.utilities-app.zip

check-sysroot:
	@test -r "$(SYSROOT)/usr/include/time.h" && \
		test -r "$(SYSROOT)/usr/include/mipsel-linux-gnu/gnu/stubs-o32_hard_2008.h" && \
		test -r "$(SYSROOT)/lib/libc.so.6" && test -r "$(SYSROOT)/lib/libgcc_s.so.1" && \
		test -r "$(SYSROOT)/lib/ld-linux-mipsn8.so.1" || { \
		echo 'Q2 sysroot is incomplete at $(SYSROOT).' >&2; \
		echo 'Run: bash tools/mksysroot.sh "Q2 Firmware V1.36.zip" "$(SYSROOT)"' >&2; exit 1; }

build/q2/%.o: src/%.c src/app.h src/font.h src/stopwatch_digits.h src/q2pod_scheme.h src/worldclock.h src/extra_tools.h src/utility_icons.h src/browse.h | check-sysroot
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) $(CFLAGS) -std=gnu11 -c $< -o $@

$(CARD)/q2-utilities-app: $(Q2_OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 \
		--image-base=0x400000 -z noexecstack --hash-style=sysv -s -o $@ $^ \
		"$(SYSROOT)/lib/libc.so.6" "$(SYSROOT)/lib/libgcc_s.so.1" "$(SYSROOT)/lib/ld-linux-mipsn8.so.1"

$(CARD)/q2app: q2app
	mkdir -p $(@D)
	cp $< $@

$(CARD)/run: run
	mkdir -p $(@D)
	cp $< $@
	chmod 755 $@

$(ICONS) &: tools/icons.py
	python3 tools/icons.py $(CARD)

dist/.utilities-app.zip: $(CARD)/q2-utilities-app $(CARD)/q2app $(CARD)/run $(ICONS)
	cd dist && rm -f .utilities-app.zip && zip -q .utilities-app.zip .utilities-app/q2app .utilities-app/q2-utilities-app .utilities-app/run .utilities-app/icon.png .utilities-app/icon-40.png .utilities-app/pane.png

build/host/check: tests/check.c src/app.c src/q2pod_scheme.c src/worldclock.c src/extra_tools.c src/app.h src/q2pod_scheme.h src/worldclock.h src/extra_tools.h src/utility_icons.h src/font.h src/stopwatch_digits.h
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Isrc -o $@ tests/check.c src/app.c src/q2pod_scheme.c src/worldclock.c src/extra_tools.c

build/host/test_scheme: tests/test_scheme.c src/q2pod_scheme.c src/q2pod_scheme.h
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Isrc -o $@ tests/test_scheme.c src/q2pod_scheme.c

build/host/test_worldclock: tests/test_worldclock.c src/worldclock.c src/worldclock.h
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Isrc -o $@ tests/test_worldclock.c src/worldclock.c

build/host/test_extra_tools: tests/test_extra_tools.c src/extra_tools.c src/extra_tools.h
	mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=gnu11 -Isrc -o $@ tests/test_extra_tools.c src/extra_tools.c

check: build/host/check build/host/test_scheme build/host/test_worldclock build/host/test_extra_tools
	./build/host/check
	./build/host/test_scheme
	./build/host/test_worldclock
	./build/host/test_extra_tools

clean:
	rm -rf build dist

.PHONY: all check clean check-sysroot

# Separate audio-enabled card: Utilities retains its non-audio manifest.
METRO_CARD = dist/.metronome
METRO_OBJECTS = $(filter-out build/q2/platform_q2.o,$(Q2_OBJECTS)) build/q2/platform_metro.o build/q2/metronome_audio.o

build/q2/platform_metro.o: src/platform_q2.c src/metronome_audio.h src/app.h src/browse.h | check-sysroot
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) $(CFLAGS) -std=gnu11 -DMETRO_AUDIO -c $< -o $@

build/q2/metronome_audio.o: src/metronome_audio.h

$(METRO_CARD)/q2-metronome: $(METRO_OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 --image-base=0x400000 -z noexecstack --hash-style=sysv -s -o $@ $^ "$(SYSROOT)/lib/libc.so.6" "$(SYSROOT)/lib/libgcc_s.so.1" "$(SYSROOT)/lib/libpthread.so.0" "$(SYSROOT)/lib/libasound.so.2" "$(SYSROOT)/lib/ld-linux-mipsn8.so.1"

$(METRO_CARD)/q2app:
	mkdir -p $(@D)
	printf 'name=Metronome\ngame=1\naudio=1\nrow=library\n' > $@

dist/metronome.zip: $(METRO_CARD)/q2-metronome $(METRO_CARD)/q2app
	cd dist && rm -f metronome.zip && zip -q metronome.zip .metronome/q2-metronome .metronome/q2app

metronome: dist/metronome.zip
.PHONY: metronome
