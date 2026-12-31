# Makefile - tests and tools of the sound engine on the computer.
# Build the firmware itself with ./build.sh.
#   make test           all test programs
#   make pages          the pages for the browser (needs node)
#   make check          the firmware code: no libc, no float, needs only memset/memcpy
#   make tools          the render programs (build/n434/render_*)
CC      ?= cc
CFLAGS  ?= -O2 -std=c99 -Wall -Wextra
S       = firmware/src/n434
T       = tests/n434
O       = build/n434
G       = tools/n434
FXSRC   = $(S)/n434_params.c $(S)/n434_patch.c $(S)/n434_fx.c $(S)/n434_tables.c
PLSRC   = $(FXSRC) $(S)/n434_arp.c $(S)/n434_arp_data.c $(S)/n434_player.c $(S)/n434_drums.c $(S)/n434_rhythm.c \
          $(S)/n434_rhythm_data.c $(S)/n434_roll.c $(S)/n434_effects.c $(S)/n434_presets.c
HDR     = $(wildcard $(S)/*.h)
SAN     = -fsanitize=address,undefined
TESTS   = hush patch engine fx arp drums effects live parts roll song next groove master store own setups gig
RENDER  = demos arp drums effects sounds parts

test: $(TESTS:%=$(O)/test_%)
	@for t in $(TESTS); do $(O)/test_$$t > $(O)/test_$$t.log 2>&1; r=$$?; tail -n 1 $(O)/test_$$t.log | sed "s/^/$$t: /"; [ $$r = 0 ] || { cat $(O)/test_$$t.log; exit 1; }; done

$(O)/test_hush: $(T)/test_hush.c $(HDR) | $(O)
	$(CC) $(CFLAGS) $(SAN) -o $@ $<
$(O)/test_patch: $(T)/test_patch.c $(S)/n434_params.c $(S)/n434_patch.c $(HDR) | $(O)
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^)
$(O)/test_engine: $(T)/test_engine.c $(S)/n434_params.c $(S)/n434_patch.c $(S)/n434_engine.c $(HDR) | $(O)
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) -lm
$(O)/test_fx: $(T)/test_fx.c $(FXSRC) $(HDR) | $(O)
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) -lm
$(O)/test_arp: $(T)/test_arp.c $(PLSRC) $(HDR) | $(O)
	$(CC) $(CFLAGS) -o $@ $(filter %.c,$^) -lm
$(O)/test_drums $(O)/test_effects $(O)/test_live $(O)/test_parts $(O)/test_roll $(O)/test_song: $(O)/test_%: $(T)/test_%.c $(PLSRC) $(HDR) | $(O)
	$(CC) $(CFLAGS) $(SAN) -o $@ $(filter %.c,$^) -lm

# (the player itself is included there, with the sound left out)
$(O)/test_next $(O)/test_groove: $(O)/test_%: $(T)/test_%.c $(T)/player_log.h $(PLSRC) $(HDR) | $(O)
	$(CC) $(CFLAGS) $(SAN) -Wno-unused-function -o $@ $(filter-out %/n434_player.c,$(filter %.c,$^)) -lm

$(O)/test_master: $(T)/test_master.c firmware/src/master_glide.h | $(O)
	$(CC) $(CFLAGS) $(SAN) -o $@ $(filter %.c,$^) -lm

$(O)/test_own $(O)/test_setups $(O)/test_gig: $(O)/test_%: $(T)/test_%.c tests/host.c firmware/src/n434.c $(wildcard firmware/src/*.[ch]) $(wildcard $(S)/*) | $(O)
	$(CC) -O1 $(SAN) -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o $@ $<

$(O)/test_store: $(T)/test_store.c $(S)/setup_store.h $(S)/sector_load.h firmware/src/store.h | $(O)
	$(CC) $(CFLAGS) $(SAN) -Ifirmware/hal -Ifirmware/src -o $@ $(filter %.c,$^)

tools: $(RENDER:%=$(O)/render_%)
$(O)/render_%: $(G)/render/render_%.c $(PLSRC) $(HDR) | $(O)
	$(CC) $(CFLAGS) -DUSE_FX -DSR=44100 -o $@ $(filter %.c,$^) -lm
$(O):
	mkdir -p $@

# generated files
data:
	python3 $(G)/gen_tables.py $(S)
	python3 $(G)/gen_arp.py $(S)
	python3 $(G)/gen_rhythm.py $(S)

RV      = clang --target=riscv32-unknown-elf -march=rv32imac -mabi=ilp32 -ffreestanding
TARGET  = fx tables params arp arp_data player drums rhythm rhythm_data effects roll presets
check: | $(O)
	$(RV) -Os -fno-builtin -nostdinc -isystem $$(clang -print-resource-dir)/include -fsyntax-only -Wall -Wno-unused-function \
	  -Ifirmware/hal -Ifirmware/src -Ifirmware/gen firmware/src/n434.c
	@for f in $(TARGET); do $(RV) -O2 -I$(G)/riscv_stub -c $(S)/n434_$$f.c -o $(O)/rv_$$f.o || exit 1; done
	@extra=$$(llvm-nm -u $(TARGET:%=$(O)/rv_%.o) | awk '{print $$2}' | grep -v '^n434\|^$$' | sort -u | grep -v '^memcpy$$\|^memset$$\|^memcmp$$'); \
	 if [ -n "$$extra" ]; then echo "Not available on the FM-1: $$extra"; exit 1; fi; echo "firmware code: no libc, no float helpers, needs only memset/memcpy"

clean:
	rm -rf $(O)

# the pages for the browser (needs node): backup and MIDI files
pages: | $(O)
	$(CC) -O1 -w -Ifirmware/hal -Ifirmware/src -o $(O)/backup_dev $(T)/backup_dev.c && node $(T)/backup_page_test.js $(O)/backup_dev
	$(CC) -O1 -w $(SAN) -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o $(O)/erase_fw $(T)/erase_fw.c && ASAN_OPTIONS=detect_leaks=0 node $(T)/erase_test.js $(O)/erase_fw
	ASAN_OPTIONS=detect_leaks=0 node $(T)/keep_test.js $(O)/erase_fw
	$(CC) -O2 -w -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o $(O)/midi_ref $(T)/midi_ref.c
	$(O)/midi_ref $(O)/midi_ref.n434bak > $(O)/midi_ref.txt && node $(T)/midi_page_test.js $(O)/midi_ref.n434bak $(O)/midi_ref.txt
	sh tools/n434/sounds/make.sh check
	python3 tools/n434/page/make.py check
	$(CC) -O1 -w $(SAN) -DDINGHY_HOST -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o $(O)/edit_fw $(T)/edit_fw.c -lm && node $(T)/sounds_page_test.js $(O)/edit_fw $(O)/sounds.json
	node $(T)/lists_page_test.js $(O)/edit_fw
	node $(T)/beats_page_test.js $(O)/edit_fw
	node $(T)/cockpit_page_test.js $(O)/edit_fw

# n434.html in a real browser: speed, stability, accessibility (needs playwright; after make pages)
page-check:
	ASAN_OPTIONS=detect_leaks=0 node $(T)/page_check.js $(CURDIR) $(O)/edit_fw $(O)/backup_dev $(PLAYWRIGHT)
	node $(T)/lists_check.js $(CURDIR) $(O)/edit_fw $(PLAYWRIGHT)
	node $(T)/beats_check.js $(CURDIR) $(O)/edit_fw $(PLAYWRIGHT)
	node $(T)/cockpit_check.js $(CURDIR) $(O)/edit_fw $(PLAYWRIGHT)

.PHONY: page-check pages test tools data check clean
