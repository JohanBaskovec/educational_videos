CC := gcc
CFLAGS := -std=c11 -O3 -Wall -Wextra -Wno-unused-parameter $(shell pkg-config --cflags pangocairo)
LDFLAGS := -lvulkan $(shell pkg-config --libs pangocairo) -lm

SHADERS_SRC := shaders/pbr.vert shaders/pbr.frag shaders/glow.vert shaders/glow.frag
SHADERS_SPV := $(SHADERS_SRC:=.spv)

SRCS := src/main.c src/mesh.c src/vk_engine.c src/hud_cairo.c src/scene.c src/scenes_ch3_5.c
TARGET := electricity_vk

.PHONY: all clean shaders

all: shaders $(TARGET)

shaders: $(SHADERS_SPV)

%.spv: %
	glslangValidator -V $< -o $@

$(TARGET): $(SRCS) src/math3d.h src/mesh.h src/vk_engine.h src/hud_cairo.h src/scene.h $(SHADERS_SPV)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET) $(SHADERS_SPV)
