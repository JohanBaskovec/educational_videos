CC := gcc
CFLAGS := -std=c11 -O3 -Wall -Wextra -Wno-unused-parameter $(shell pkg-config --cflags pangocairo)
LDFLAGS := -lvulkan $(shell pkg-config --libs pangocairo) -lm

SHADERS_SRC := shaders/pbr.vert shaders/pbr.frag shaders/glow.vert shaders/glow.frag
SHADERS_SPV := $(SHADERS_SRC:=.spv)

COMMON_SRCS := src/mesh.c src/vk_engine.c src/hud_common.c src/hud_cairo.c src/render_cli.c
COMMON_HDRS := src/math3d.h src/mesh.h src/vk_engine.h src/hud_common.h src/hud_cairo.h src/render_cli.h

SRCS     := src/main.c $(COMMON_SRCS) src/scene.c src/scenes_ch3_5.c src/scenes_extended.c
YT_SRCS  := src/yt_main.c $(COMMON_SRCS) src/hud_16x9.c src/scene.c src/scenes_ch3_5.c src/scenes_extended.c src/yt_scenes_a.c src/yt_scenes_b.c src/yt_i18n_fr.c
SPK_SRCS := src/spk_main.c $(COMMON_SRCS) src/bmesh_loader.c src/spk_hud.c src/spk_scenes_sw.c src/spk_scenes_hw.c

TARGET       := electricity_vk
YT_TARGET    := youtube_vk
SPK_TARGET   := speakers_vk
MUSIC_TARGET := music_gen
SFX_TARGET   := sfx_gen

.PHONY: all clean shaders

all: shaders $(TARGET) $(YT_TARGET) $(SPK_TARGET) $(MUSIC_TARGET) $(SFX_TARGET)

shaders: $(SHADERS_SPV)

%.spv: %
	glslangValidator -V $< -o $@

$(TARGET): $(SRCS) $(COMMON_HDRS) src/scene.h $(SHADERS_SPV)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

$(YT_TARGET): $(YT_SRCS) $(COMMON_HDRS) src/hud_16x9.h src/scene.h src/yt_scene.h $(SHADERS_SPV)
	$(CC) $(CFLAGS) $(YT_SRCS) -o $(YT_TARGET) $(LDFLAGS)

$(SPK_TARGET): $(SPK_SRCS) $(COMMON_HDRS) src/bmesh_loader.h src/spk_hud.h src/spk_scene.h $(SHADERS_SPV)
	$(CC) $(CFLAGS) $(SPK_SRCS) -o $(SPK_TARGET) $(LDFLAGS)

$(MUSIC_TARGET): src/music_gen.c src/synth_dsp.h src/music_tracks.h
	$(CC) -std=c11 -O3 -ffast-math -Wall -Wextra src/music_gen.c -o $(MUSIC_TARGET) -lm

$(SFX_TARGET): src/sfx_gen.c
	$(CC) -std=c11 -O3 -ffast-math -Wall -Wextra src/sfx_gen.c -o $(SFX_TARGET) -lm

clean:
	rm -f $(TARGET) $(YT_TARGET) $(SPK_TARGET) $(MUSIC_TARGET) $(SFX_TARGET) $(SHADERS_SPV)
