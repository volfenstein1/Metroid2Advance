CLANG ?= clang
OBJCOPY ?= llvm-objcopy
PYTHON ?= python3
TARGET := --target=arm-none-eabi -mcpu=arm7tdmi
CFLAGS := $(TARGET) -mthumb -O2 -ffreestanding -ffunction-sections -fno-builtin -Isrc -Wall
REF := ../references/M2RoS
BANKS := 0 1 2 3 4 5 8
GEN := $(addprefix build/generated/bank,$(addsuffix .c,$(BANKS))) build/generated/pages.c
OBJ := $(GEN:.c=.o) build/start.o build/assets.o build/scene.o build/video.o build/timing.o build/cartridge.o

all: build/metroid2.gba

$(GEN) build/generated/data.bin &: tools/translate.py tools/timing.py $(REF)/out/M2RoS.gb $(REF)/out/M2RoS.sym $(wildcard $(REF)/SRC/bank_*.asm) $(REF)/SRC/macros.asm
	$(PYTHON) -B tools/translate.py $(REF) build/generated

build/generated/%.o: build/generated/%.c src/logic.h Makefile
	$(CLANG) $(CFLAGS) -c $< -o $@

build/timing.o: CFLAGS += -marm

build/%.o: src/%.c src/logic.h Makefile | build
	$(CLANG) $(CFLAGS) -c $< -o $@

build/%.o: src/%.S | build
	$(CLANG) $(TARGET) -c $< -o $@

build/assets.o: build/generated/data.bin
build:
	mkdir -p $@

build/metroid2.elf: $(OBJ) gba.ld
	$(CLANG) $(TARGET) -nostdlib -fuse-ld=lld -Wl,-T,gba.ld,-Map,build/metroid2.map $(OBJ) -o $@

build/metroid2.gba: build/metroid2.elf tools/header.py
	$(OBJCOPY) -O binary $< $@
	$(PYTHON) -B tools/header.py $@

.PHONY: all
.DELETE_ON_ERROR:

WORLD ?= ../roms/Metroid II - Return of Samus (World).gb
VERIFY := ../verification
build/compare: $(VERIFY)/passage/compare.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

build/profile-native: $(VERIFY)/tools/profile-native.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check: build/metroid2.gba build/compare
	build/compare "$(WORLD)" build/metroid2.gba $(VERIFY)/standing-jump/expected.csv $(VERIFY)/passage/route.txt

.PHONY: check

build/check-queen-handler: $(VERIFY)/finish-game/queen-handler.c src/timing.c src/logic.h $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -ffunction-sections -fdata-sections $(filter %.c,$^) -Wl,--gc-sections -lmgba -o $@

check-queen-handler: build/check-queen-handler
	$< "$(WORLD)"

build/check-queen-raster: $(VERIFY)/finish-game/queen-raster.c src/video.c src/logic.h $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wno-attributes -Wno-pointer-to-int-cast -ffunction-sections -fdata-sections $(VERIFY)/finish-game/queen-raster.c $(VERIFY)/replay.c -Wl,--gc-sections -lmgba -o $@

check-queen-raster: build/check-queen-raster
	$< "$(WORLD)"

build/check-gameplay-loops: $(VERIFY)/finish-game/gameplay-loops.c src/scene.c src/timing.c src/logic.h $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -Wno-attributes -ffunction-sections -fdata-sections $(filter %.c,$^) -Wl,--gc-sections -lmgba -o $@

check-gameplay-loops: build/check-gameplay-loops
	$< "$(WORLD)"

.PHONY: check-gameplay-loops
check: check-queen-handler check-queen-raster check-gameplay-loops
.PHONY: check-queen-raster
.PHONY: check-queen-handler

HUNT := $(VERIFY)/first-hunt
RUINS := $(VERIFY)/first-ruins
SECOND := $(VERIFY)/second-alpha
QUAKE := $(VERIFY)/second-quake
SECOND_RUINS := $(VERIFY)/second-ruins
VARIA := $(VERIFY)/varia-suit
GAMMA := $(VERIFY)/first-gamma
SECOND_GAMMA := $(VERIFY)/second-gamma
THIRD_QUAKE := $(VERIFY)/third-quake
SPACE_JUMP := $(VERIFY)/space-jump
LOWER_RUINS_GAMMA := $(VERIFY)/lower-ruins-gamma
PLASMA_BEAM := $(VERIFY)/plasma-beam
SPIKE_SHAFT_ALPHA := $(VERIFY)/spike-shaft-alpha
WESTERN_GAMMA := $(VERIFY)/western-gamma
EASTERN_GAMMA := $(VERIFY)/eastern-gamma
WEBBED_ALPHA := $(VERIFY)/webbed-alpha
WEBBED_GAMMA := $(VERIFY)/webbed-gamma
REFILL_GAMMA := $(VERIFY)/refill-gamma
HUSK_GAMMA := $(VERIFY)/husk-gamma
FOURTH_QUAKE := $(VERIFY)/fourth-quake
FINISH := $(VERIFY)/finish-game
CHECKPOINTS := $(RUINS) $(SECOND) $(QUAKE) $(SECOND_RUINS) $(VARIA) $(GAMMA) $(SECOND_GAMMA) $(THIRD_QUAKE) $(SPACE_JUMP) $(LOWER_RUINS_GAMMA) $(PLASMA_BEAM) $(SPIKE_SHAFT_ALPHA) $(WESTERN_GAMMA) $(EASTERN_GAMMA) $(WEBBED_ALPHA) $(WEBBED_GAMMA) $(REFILL_GAMMA) $(HUSK_GAMMA) $(FOURTH_QUAKE) $(FINISH)
build/check-hunt: $(HUNT)/compare.c $(addsuffix /compare.c,$(CHECKPOINTS)) $(addsuffix /compare.h,$(CHECKPOINTS)) $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

HUNT_REPLAY = build/check-hunt "$(WORLD)" build/metroid2.gba $(HUNT)/hunt.txt $(HUNT)/before-quake.txt $(HUNT)/resume.txt
RUINS_REPLAY = $(HUNT_REPLAY) $(RUINS)/route.txt $(RUINS)/resume.txt
SECOND_REPLAY = $(RUINS_REPLAY) $(SECOND)/route.txt $(SECOND)/resume.txt
QUAKE_REPLAY = $(SECOND_REPLAY) $(QUAKE)/route.txt $(QUAKE)/resume.txt
SECOND_RUINS_REPLAY = $(QUAKE_REPLAY) $(SECOND_RUINS)/route.txt $(SECOND_RUINS)/resume.txt
VARIA_REPLAY = $(SECOND_RUINS_REPLAY) $(VARIA)/route.txt $(VARIA)/resume.txt
GAMMA_REPLAY = $(VARIA_REPLAY) $(GAMMA)/supplies.txt $(GAMMA)/route.txt $(GAMMA)/resume.txt
SECOND_GAMMA_REPLAY = $(GAMMA_REPLAY) $(SECOND_GAMMA)/route.txt $(SECOND_GAMMA)/resume.txt
THIRD_QUAKE_REPLAY = $(SECOND_GAMMA_REPLAY) $(THIRD_QUAKE)/shaft.txt $(THIRD_QUAKE)/route.txt $(THIRD_QUAKE)/crossing.txt
SPACE_JUMP_REPLAY = $(THIRD_QUAKE_REPLAY) $(SPACE_JUMP)/route.txt $(SPACE_JUMP)/resume.txt
LOWER_RUINS_GAMMA_REPLAY = $(SPACE_JUMP_REPLAY) $(LOWER_RUINS_GAMMA)/route.txt $(LOWER_RUINS_GAMMA)/resume.txt
PLASMA_BEAM_REPLAY = $(LOWER_RUINS_GAMMA_REPLAY) $(PLASMA_BEAM)/route.txt $(PLASMA_BEAM)/resume.txt
SPIKE_SHAFT_ALPHA_REPLAY = $(PLASMA_BEAM_REPLAY) $(SPIKE_SHAFT_ALPHA)/route.txt $(SPIKE_SHAFT_ALPHA)/resume.txt
TIMING_REPLAYS = $(LOWER_RUINS_GAMMA)/alternate.txt $(SPIKE_SHAFT_ALPHA)/alternate-flame.txt $(SPIKE_SHAFT_ALPHA)/alternate-autrack.txt
WESTERN_GAMMA_REPLAY = $(SPIKE_SHAFT_ALPHA_REPLAY) $(WESTERN_GAMMA)/route.txt $(WESTERN_GAMMA)/resume.txt $(TIMING_REPLAYS)
EASTERN_GAMMA_REPLAY = $(WESTERN_GAMMA_REPLAY) $(EASTERN_GAMMA)/route.txt $(EASTERN_GAMMA)/resume.txt
check-hunt: build/metroid2.gba build/check-hunt
	$(HUNT_REPLAY)

check-ruins: build/metroid2.gba build/check-hunt
	$(RUINS_REPLAY)

check-second-alpha: build/metroid2.gba build/check-hunt
	$(SECOND_REPLAY)

check-second-quake: build/metroid2.gba build/check-hunt
	$(QUAKE_REPLAY)

check-second-ruins: build/metroid2.gba build/check-hunt
	$(SECOND_RUINS_REPLAY)

check-varia-suit: build/metroid2.gba build/check-hunt
	$(VARIA_REPLAY)

check-first-gamma: build/metroid2.gba build/check-hunt
	$(GAMMA_REPLAY)

check-second-gamma: build/metroid2.gba build/check-hunt
	$(SECOND_GAMMA_REPLAY)

check-third-quake: build/metroid2.gba build/check-hunt
	$(THIRD_QUAKE_REPLAY)

check-space-jump: build/metroid2.gba build/check-hunt
	$(SPACE_JUMP_REPLAY)

check-lower-ruins-gamma: build/metroid2.gba build/check-hunt
	$(LOWER_RUINS_GAMMA_REPLAY)

check-plasma-beam: build/metroid2.gba build/check-hunt
	$(PLASMA_BEAM_REPLAY)

check-spike-shaft-alpha: build/metroid2.gba build/check-hunt
	$(SPIKE_SHAFT_ALPHA_REPLAY)

check-western-gamma: build/metroid2.gba build/check-hunt
	$(WESTERN_GAMMA_REPLAY)

check-eastern-gamma: build/metroid2.gba build/check-hunt
	$(EASTERN_GAMMA_REPLAY)

check-webbed-alpha: build/metroid2.gba build/check-hunt
	$(EASTERN_GAMMA_REPLAY) $(WEBBED_ALPHA)/route.txt $(WEBBED_ALPHA)/resume.txt

check: check-finish-game
.PHONY: check-hunt check-ruins check-second-alpha check-second-quake check-second-ruins check-varia-suit check-first-gamma check-second-gamma check-third-quake check-space-jump check-lower-ruins-gamma check-plasma-beam check-spike-shaft-alpha check-western-gamma check-eastern-gamma check-webbed-alpha

check-webbed-gamma: build/metroid2.gba build/check-hunt
	$(EASTERN_GAMMA_REPLAY) $(WEBBED_ALPHA)/route.txt $(WEBBED_ALPHA)/resume.txt $(WEBBED_GAMMA)/route.txt $(WEBBED_GAMMA)/resume.txt

.PHONY: check-webbed-gamma

check-refill-gamma: build/metroid2.gba build/check-hunt
	$(EASTERN_GAMMA_REPLAY) $(WEBBED_ALPHA)/route.txt $(WEBBED_ALPHA)/resume.txt $(WEBBED_GAMMA)/route.txt $(WEBBED_GAMMA)/resume.txt $(REFILL_GAMMA)/route.txt $(REFILL_GAMMA)/resume.txt

.PHONY: check-refill-gamma

check-husk-gamma: build/metroid2.gba build/check-hunt
	$(EASTERN_GAMMA_REPLAY) $(WEBBED_ALPHA)/route.txt $(WEBBED_ALPHA)/resume.txt $(WEBBED_GAMMA)/route.txt $(WEBBED_GAMMA)/resume.txt $(REFILL_GAMMA)/route.txt $(REFILL_GAMMA)/resume.txt $(HUSK_GAMMA)/route.txt $(HUSK_GAMMA)/resume.txt

.PHONY: check-husk-gamma

FOURTH_QUAKE_REPLAY = $(EASTERN_GAMMA_REPLAY) $(WEBBED_ALPHA)/route.txt $(WEBBED_ALPHA)/resume.txt $(WEBBED_GAMMA)/route.txt $(WEBBED_GAMMA)/resume.txt $(REFILL_GAMMA)/route.txt $(REFILL_GAMMA)/resume.txt $(HUSK_GAMMA)/route.txt $(HUSK_GAMMA)/resume.txt $(FOURTH_QUAKE)/before.txt $(FOURTH_QUAKE)/route.txt $(FOURTH_QUAKE)/crossing.txt
check-fourth-quake: build/metroid2.gba build/check-hunt
	$(FOURTH_QUAKE_REPLAY)

# The optional reference correction applies only to the end-to-end replay.
ifeq ($(CORRECT_SCX),1)
check-finish-game: check-mgba-scx
FINISH_ENV := env LD_PRELOAD=./build/mgba-scx-latch.so
endif
check-finish-game: build/metroid2.gba build/check-hunt
	$(FINISH_ENV) $(FOURTH_QUAKE_REPLAY) $(FINISH)

.PHONY: check-fourth-quake check-finish-game

# Experimental reference-core diagnostic; not enabled for ordinary replay checks.
build/mgba-scx-latch.so: $(VERIFY)/tools/mgba-scx-latch.c | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -shared -fPIC $< -ldl -lmgba -o $@

build/check-mgba-scx: $(VERIFY)/tools/mgba-scx-check.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-mgba-scx: build/check-mgba-scx build/mgba-scx-latch.so
	build/check-mgba-scx "$(WORLD)" 0
	LD_PRELOAD=./build/mgba-scx-latch.so build/check-mgba-scx "$(WORLD)" 1

.PHONY: check-mgba-scx

# Color edition uses the same translated game code and a separate video object.
REDUX := ../references/Metroid2-Redux/SRC
REDUX_INPUTS := $(shell find $(REDUX)/gfx $(REDUX)/tilesets -type f 2>/dev/null)
build/generated/redux_colors.h build/generated/diagonal_art.h &: tools/redux_colors.py tools/redux_art.py tools/diagonal_art.py art/samus-ledge.bmp $(REDUX)/bank_006.asm $(REDUX)/data/sprites_credits.asm $(REDUX)/data/sprites_samus.asm $(REF)/SRC/data/sprites_samus.asm $(REF)/SRC/data/sprites_credits.asm $(REF)/SRC/data/sprites_creditsPointers.asm $(REF)/SRC/gfx/titleCredits/creditsSprTiles.chr $(wildcard $(REF)/SRC/tilesets/*.chr $(REF)/SRC/gfx/samus/*.chr) $(REDUX)/colors.asm $(REDUX)/maps/doors.asm $(REDUX_INPUTS) $(REF)/out/M2RoS.sym $(wildcard $(REF)/SRC/tilesets/*_metatiles.asm) $(REF)/SRC/data/title_tilemap.asm | build
	mkdir -p $(@D)
	$(PYTHON) -B $< $(REDUX) $(REF) build/generated/redux_colors.h.tmp build/generated/diagonal_art.h.tmp
	mv build/generated/redux_colors.h.tmp build/generated/redux_colors.h
	mv build/generated/diagonal_art.h.tmp build/generated/diagonal_art.h

build/redux-video.o: src/video.c src/redux_video.h src/logic.h build/generated/redux_colors.h
	$(CLANG) $(CFLAGS) -DREDUX_COLORS -Ibuild/generated -c $< -o $@

build/metroid2-redux.elf: $(filter-out build/video.o,$(OBJ)) build/redux-video.o gba.ld
	$(CLANG) $(TARGET) -nostdlib -fuse-ld=lld -Wl,-T,gba.ld,-Map,build/metroid2-redux.map $(filter-out gba.ld,$^) -o $@

build/metroid2-redux.gba: build/metroid2-redux.elf tools/header.py
	$(OBJCOPY) -O binary $< $@
	$(PYTHON) tools/header.py $@

redux: build/metroid2-redux.gba
.PHONY: redux

build/check-redux: $(VERIFY)/redux/passage.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-redux: redux build/check-redux
	build/check-redux "$(WORLD)" build/metroid2-redux.gba $(VERIFY)/passage/route.txt
.PHONY: check-redux

WIDE_BANKS := $(addprefix build/wide/bank,$(addsuffix .c,0 1 2 3 4))
$(WIDE_BANKS) &: tools/translate.py tools/timing.py $(REF)/out/M2RoS.gb $(REF)/out/M2RoS.sym $(wildcard $(REF)/SRC/bank_*.asm) $(REF)/SRC/macros.asm
	$(PYTHON) -B tools/translate.py --wide $(REF) build/wide

build/wide/%.o: build/wide/%.c src/logic.h src/wide_gameplay.h src/wide_map.h Makefile
	$(CLANG) $(CFLAGS) -c $< -o $@

build/generated/map_points.h: tools/map_points.py $(REF)/SRC/maps/enemyData.asm | build
	mkdir -p $(@D)
	$(PYTHON) -B $^ $@

build/wide-map.o: src/wide_map.c src/wide_map.h src/logic.h build/generated/map_points.h
	$(CLANG) $(CFLAGS) -Ibuild/generated -c $< -o $@

build/wide-aim.o: src/wide_aim.c src/wide_gameplay.h src/logic.h build/generated/diagonal_art.h
	$(CLANG) $(CFLAGS) -DWIDE_HUD -Ibuild/generated -c $< -o $@

build/wide-scene.o: src/scene.c src/logic.h src/wide_gameplay.h src/wide_map.h Makefile
	$(CLANG) $(CFLAGS) -DWIDE_HUD -c $< -o $@

build/wide-video.o: src/video.c src/wide_gameplay.h src/wide_map.h src/redux_video.h src/wide_hud.h src/wide_ambient.h src/logic.h build/generated/redux_colors.h
	$(CLANG) $(CFLAGS) -DREDUX_COLORS -DWIDE_HUD -Ibuild/generated -c $< -o $@

build/wide-ledge.o: src/wide_ledge.c src/wide_gameplay.h src/wide_map.h src/logic.h | build
	$(CLANG) $(CFLAGS) -c $< -o $@

build/wide-physics.o: src/wide_physics.c src/wide_gameplay.h src/logic.h | build
	$(CLANG) $(CFLAGS) -c $< -o $@

build/wide-enemies.o: src/wide_enemies.c src/wide_gameplay.h src/logic.h | build
	$(CLANG) $(CFLAGS) -c $< -o $@

build/generated/projectile_art.h: tools/projectile_art.py $(REF)/SRC/gfx/samus/samusPowerSuit.chr | build
	mkdir -p $(@D)
	$(PYTHON) -B $< $@ $(word 2,$^)

build/wide-projectile-fx.o: src/wide_projectile_fx.c src/wide_gameplay.h src/logic.h build/generated/projectile_art.h
	$(CLANG) $(CFLAGS) -Ibuild/generated -c $< -o $@

# Keep the layout fixed so the IPS overlays can be applied in any order.
WIDE_OBJ := $(filter-out build/scene.o build/video.o $(WIDE_BANKS:build/wide/%.c=build/generated/%.o),$(OBJ)) $(WIDE_BANKS:.c=.o) build/wide-scene.o build/wide-map.o build/wide-aim.o build/wide-ledge.o build/wide-physics.o build/wide-enemies.o build/wide-projectile-fx.o build/wide-video.o
WIDE_STEMS := metroid2-wide metroid2-wide-ledge metroid2-wide-slow-beep metroid2-wide-both \
              metroid2-wide-heavy metroid2-wide-heavy-ledge metroid2-wide-heavy-slow-beep metroid2-wide-heavy-both
with_projectile_fx = $(1) $(addsuffix -projectile-fx,$(1))
with_arrival = $(1) $(addsuffix -arrival,$(1))
wide_variants = $(call with_arrival,$(call with_projectile_fx,$(1)))
wide_option_objects = $(patsubst %,build/options/%.o,$(call wide_variants,$(1)))
WIDE_ELF := $(patsubst %,build/%.elf,$(call wide_variants,$(WIDE_STEMS)))
WIDE_ROM := $(WIDE_ELF:.elf=.gba)
WIDE_BASE_ROM := $(patsubst %,build/%.gba,$(WIDE_STEMS))
WIDE_LEDGE_STEMS := $(filter %-ledge %-both,$(WIDE_STEMS))
$(call wide_option_objects,$(WIDE_LEDGE_STEMS)): LEDGE := 1
$(call wide_option_objects,$(filter %-slow-beep %-both,$(WIDE_STEMS))): SLOW_BEEP := 1
$(call wide_option_objects,$(filter metroid2-wide-heavy%,$(WIDE_STEMS))): HEAVY_PHYSICS := 1
$(patsubst %,build/options/%.o,$(call with_arrival,$(addsuffix -projectile-fx,$(WIDE_STEMS)))): PROJECTILE_FX := 1
$(filter %-arrival.o,$(call wide_option_objects,$(WIDE_STEMS))): ARRIVAL := 1
build/options/%.o: src/wide_options.S Makefile | build
	mkdir -p $(@D)
	$(CLANG) $(TARGET) -DARRIVAL=$(or $(ARRIVAL),0) -DLEDGE=$(or $(LEDGE),0) -DSLOW_BEEP=$(or $(SLOW_BEEP),0) \
		-DHEAVY_PHYSICS=$(or $(HEAVY_PHYSICS),0) -DPROJECTILE_FX=$(or $(PROJECTILE_FX),0) -c $< -o $@

$(WIDE_ELF): build/%.elf: $(WIDE_OBJ) build/options/%.o gba.ld
	$(CLANG) $(TARGET) -nostdlib -fuse-ld=lld -Wl,-T,gba.ld,-Map,$(@:.elf=.map) $(filter-out gba.ld,$^) -o $@

$(patsubst %,build/%.gba,$(call wide_variants,$(filter-out $(WIDE_LEDGE_STEMS),$(WIDE_STEMS)))): DROP_ART := --remove-section=.ledge_art
$(WIDE_ROM): build/%.gba: build/%.elf tools/header.py
	$(OBJCOPY) $(DROP_ART) -O binary $< $@
	$(PYTHON) tools/header.py $@

wide: build/metroid2-wide.gba
.PHONY: wide

PATCH_DIR := ../releases/playtest
PATCH_BASE := $(PATCH_DIR)/Advance-playtest.bps
PATCH_LEDGE := $(PATCH_DIR)/Ledge-hang.ips
PATCH_BEEP := $(PATCH_DIR)/Slower-low-health-beep.ips
PATCH_HEAVY := $(PATCH_DIR)/Heavy-physics.ips
PATCH_PROJECTILE_FX := $(PATCH_DIR)/Projectile-effects.ips
$(PATCH_DIR):
	mkdir -p $@
# The translator validates this reconstruction against the World SHA-256.
$(PATCH_BASE): build/metroid2-wide.gba $(REF)/out/M2RoS.gb | $(PATCH_DIR)
	flips --create --bps $(REF)/out/M2RoS.gb $< $@
$(PATCH_LEDGE): build/metroid2-wide.gba build/metroid2-wide-ledge.gba | $(PATCH_DIR)
	flips --create --ips $^ $@
$(PATCH_BEEP): build/metroid2-wide.gba build/metroid2-wide-slow-beep.gba | $(PATCH_DIR)
	flips --create --ips $^ $@
$(PATCH_HEAVY): build/metroid2-wide.gba build/metroid2-wide-heavy.gba | $(PATCH_DIR)
	flips --create --ips $^ $@
$(PATCH_PROJECTILE_FX): build/metroid2-wide.gba build/metroid2-wide-projectile-fx.gba | $(PATCH_DIR)
	flips --create --ips $^ $@
PATCH_ARRIVAL := $(PATCH_DIR)/Gunship-arrival.ips
$(PATCH_ARRIVAL): build/metroid2-wide.gba build/metroid2-wide-arrival.gba | $(PATCH_DIR)
	flips --create --ips $^ $@

patches: $(PATCH_ARRIVAL) $(PATCH_BASE) $(PATCH_LEDGE) $(PATCH_BEEP) $(PATCH_HEAVY) $(PATCH_PROJECTILE_FX)
.PHONY: patches

build/check-wide: $(VERIFY)/redux/passage.c $(VERIFY)/redux/wide.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra -DCHECK_WIDE $(filter %.c,$^) -lmgba -o $@

build/check-ledge: $(VERIFY)/redux/ledge.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-ledge: wide build/metroid2-wide-ledge.gba build/check-ledge
	build/check-ledge "$(WORLD)" build/metroid2-wide.gba off
	build/check-ledge "$(WORLD)" build/metroid2-wide-ledge.gba
.PHONY: check-ledge

build/check-spider: $(VERIFY)/redux/spider.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-spider: $(WIDE_BASE_ROM) build/check-spider
	build/check-spider "$(WORLD)" build/metroid2-wide.gba
	build/check-spider "$(WORLD)" build/metroid2-wide-ledge.gba
	build/check-spider "$(WORLD)" build/metroid2-wide-slow-beep.gba
	build/check-spider "$(WORLD)" build/metroid2-wide-both.gba
.PHONY: check-spider

check-wide: wide build/check-wide check-ledge check-spider
	build/check-wide "$(WORLD)" build/metroid2-wide.gba $(VERIFY)/passage/route.txt
.PHONY: check-wide

build/check-health: $(VERIFY)/redux/low-health.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-patches: patches $(WIDE_ROM) build/check-health check-ledge
	$(PYTHON) $(VERIFY)/redux/patches.py "$(WORLD)" $(PATCH_BASE) $(PATCH_LEDGE) $(PATCH_BEEP) $(PATCH_HEAVY) $(PATCH_PROJECTILE_FX) $(PATCH_ARRIVAL)
	build/check-ledge "$(WORLD)" build/metroid2-wide-slow-beep.gba off
	build/check-ledge "$(WORLD)" build/metroid2-wide-both.gba
	build/check-health "$(WORLD)" build/metroid2-wide.gba original
	build/check-health "$(WORLD)" build/metroid2-wide-ledge.gba original
	build/check-health "$(WORLD)" build/metroid2-wide-slow-beep.gba slow
	build/check-health "$(WORLD)" build/metroid2-wide-both.gba slow
.PHONY: check-patches

# Starting cannon artwork must survive both missile controls.
build/check-cannon: $(VERIFY)/redux/cannon.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-cannon: $(WIDE_BASE_ROM) build/check-cannon
	build/check-cannon "$(WORLD)" build/metroid2-wide.gba
	build/check-cannon "$(WORLD)" build/metroid2-wide-ledge.gba
	build/check-cannon "$(WORLD)" build/metroid2-wide-slow-beep.gba
	build/check-cannon "$(WORLD)" build/metroid2-wide-both.gba
.PHONY: check-cannon
check-wide: check-cannon

build/check-enemy-edge-turn: $(VERIFY)/redux/enemy-edge-turn.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-enemy-edge-turn: build/check-enemy-edge-turn build/metroid2-wide-heavy.gba build/metroid2-wide-heavy-both-projectile-fx.gba
	build/check-enemy-edge-turn build/metroid2-wide-heavy.gba $(VERIFY)/passage/route.txt
	build/check-enemy-edge-turn build/metroid2-wide-heavy-both-projectile-fx.gba $(VERIFY)/passage/route.txt
.PHONY: check-enemy-edge-turn
check-wide: check-enemy-edge-turn

build/check-heavy-physics: $(VERIFY)/redux/heavy-physics.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-heavy-physics: $(filter build/metroid2-wide-heavy%,$(WIDE_BASE_ROM)) build/check-heavy-physics
	build/check-heavy-physics "$(WORLD)" build/metroid2-wide-heavy.gba
	build/check-heavy-physics "$(WORLD)" build/metroid2-wide-heavy-ledge.gba ledge
	build/check-heavy-physics "$(WORLD)" build/metroid2-wide-heavy-slow-beep.gba
	build/check-heavy-physics "$(WORLD)" build/metroid2-wide-heavy-both.gba ledge
.PHONY: check-heavy-physics
check-patches: check-heavy-physics

build/check-projectile-effects: $(VERIFY)/redux/projectile-effects.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-projectile-effects: build/check-projectile-effects \
                         build/metroid2-wide.gba build/metroid2-wide-projectile-fx.gba \
                         build/metroid2-wide-heavy-both.gba build/metroid2-wide-heavy-both-projectile-fx.gba
	build/check-projectile-effects build/metroid2-wide.gba build/metroid2-wide-projectile-fx.gba
	build/check-projectile-effects build/metroid2-wide-heavy-both.gba build/metroid2-wide-heavy-both-projectile-fx.gba
	build/check-projectile-effects build/metroid2-wide.gba build/metroid2-wide-projectile-fx.gba --impact $(VERIFY)/passage/route.txt
.PHONY: check-projectile-effects
check-patches: check-projectile-effects

build/check-arrival: $(VERIFY)/redux/arrival.c $(VERIFY)/replay.c $(VERIFY)/replay.h | build
	$(CC) -std=gnu11 -O2 -Wall -Wextra $(filter %.c,$^) -lmgba -o $@

check-arrival: build/check-arrival build/metroid2-wide-arrival.gba
	build/check-arrival "$(WORLD)" build/metroid2-wide-arrival.gba
.PHONY: check-arrival
check-patches: check-arrival
