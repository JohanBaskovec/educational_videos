CC := gcc
CFLAGS := -std=c11 -O3 -Wall -Wextra -Wno-unused-parameter $(shell pkg-config --cflags pangocairo)
LDFLAGS := -lvulkan $(shell pkg-config --libs pangocairo) -lm

SHADERS_SRC := shaders/pbr.vert shaders/pbr.frag shaders/glow.vert shaders/glow.frag
SHADERS_SPV := $(SHADERS_SRC:=.spv)

SRCS := src/main.c src/mesh.c src/vk_engine.c src/hud_cairo.c src/scene.c src/scenes_ch3_5.c src/scenes_extended.c
TARGET := electricity_vk
MUSIC_TARGET := music_gen
SFX_TARGET := sfx_gen

.PHONY: all clean shaders

all: shaders $(TARGET) $(MUSIC_TARGET) $(SFX_TARGET)

shaders: $(SHADERS_SPV)

%.spv: %
	glslangValidator -V $< -o $@

$(TARGET): $(SRCS) src/math3d.h src/mesh.h src/vk_engine.h src/hud_cairo.h src/scene.h $(SHADERS_SPV)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

$(MUSIC_TARGET): src/music_gen.c src/synth_dsp.h src/music_tracks.h
	$(CC) -std=c11 -O3 -ffast-math -Wall -Wextra src/music_gen.c -o $(MUSIC_TARGET) -lm

$(SFX_TARGET): src/sfx_gen.c
	$(CC) -std=c11 -O3 -ffast-math -Wall -Wextra src/sfx_gen.c -o $(SFX_TARGET) -lm

clean:
	rm -f $(TARGET) $(MUSIC_TARGET) $(SFX_TARGET) $(SHADERS_SPV)
