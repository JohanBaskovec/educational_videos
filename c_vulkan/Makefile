CC := gcc
CFLAGS := -std=c11 -O3 -march=native -flto=auto -Wall -Wextra -Wno-unused-parameter -pthread $(shell pkg-config --cflags pangocairo)
LDFLAGS := -flto=auto -pthread -lvulkan $(shell pkg-config --libs pangocairo) -lm

BUILD_DIR := build
SHADERS_SRC := shaders/pbr.vert shaders/pbr.frag shaders/glow.vert shaders/glow.frag \
               shaders/cin_shadow.vert shaders/cin_shadow.frag shaders/cin_bg.vert shaders/cin_bg.frag \
               shaders/cin_pbr.vert shaders/cin_pbr.frag shaders/cin_glow.vert shaders/cin_post.vert shaders/cin_post.frag
SHADERS_SPV := $(SHADERS_SRC:=.spv)

COMMON_SRCS := src/mesh.c src/vk_engine.c src/hud_common.c src/hud_cairo.c src/render_cli.c
SRCS        := src/main.c $(COMMON_SRCS) src/scene.c src/scenes_ch3_5.c src/scenes_extended.c
YT_SRCS     := src/yt_main.c $(COMMON_SRCS) src/hud_16x9.c src/scene.c src/scenes_ch3_5.c src/scenes_extended.c src/yt_scenes_a.c src/yt_scenes_b.c src/yt_i18n_fr.c
SPK_SRCS    := src/spk_main.c $(COMMON_SRCS) src/bmesh_loader.c src/spk_hud.c src/spk_scenes_sw.c src/spk_scenes_hw.c
PLT_SRCS    := src/plt_main.c $(COMMON_SRCS) src/vk_cinema.c src/plt_hud.c

OBJS     := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRCS))
YT_OBJS  := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(YT_SRCS))
SPK_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SPK_SRCS))
PLT_OBJS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(PLT_SRCS))
ALL_DEPS := $(sort $(OBJS:.o=.d) $(YT_OBJS:.o=.d) $(SPK_OBJS:.o=.d) $(PLT_OBJS:.o=.d))

TARGET       := electricity_vk
YT_TARGET    := youtube_vk
SPK_TARGET   := speakers_vk
PLT_TARGET   := plants_vk
MUSIC_TARGET := music_gen
SFX_TARGET   := sfx_gen

.PHONY: all clean shaders

all: shaders $(TARGET) $(YT_TARGET) $(SPK_TARGET) $(PLT_TARGET) $(MUSIC_TARGET) $(SFX_TARGET)

shaders: $(SHADERS_SPV)

%.spv: %
	glslangValidator -V $< -o $@

$(BUILD_DIR)/%.o: src/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(OBJS) $(SHADERS_SPV)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(YT_TARGET): $(YT_OBJS) $(SHADERS_SPV)
	$(CC) $(YT_OBJS) -o $@ $(LDFLAGS)

$(SPK_TARGET): $(SPK_OBJS) $(SHADERS_SPV)
	$(CC) $(SPK_OBJS) -o $@ $(LDFLAGS)

$(PLT_TARGET): $(PLT_OBJS) $(SHADERS_SPV)
	$(CC) $(PLT_OBJS) -o $@ $(LDFLAGS)

$(MUSIC_TARGET): src/music_gen.c src/synth_dsp.h src/music_tracks.h
	$(CC) -std=c11 -O3 -ffast-math -Wall -Wextra src/music_gen.c -o $@ -lm

$(SFX_TARGET): src/sfx_gen.c
	$(CC) -std=c11 -O3 -ffast-math -Wall -Wextra src/sfx_gen.c -o $@ -lm

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(YT_TARGET) $(SPK_TARGET) $(PLT_TARGET) $(MUSIC_TARGET) $(SFX_TARGET) $(SHADERS_SPV)

-include $(ALL_DEPS)
