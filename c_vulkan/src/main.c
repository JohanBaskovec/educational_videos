#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vk_engine.h"
#include "hud_cairo.h"
#include "scene.h"
#include "render_cli.h"

typedef struct {
    ElectricityScene *sc;
    VkEngine *vk;
    HudCairo *hud;
    float part_start;
    float part_dur;
} ElecRenderCtx;

static void elec_render_cb(void *ud, float sec, uint8_t **out_rgba) {
    ElecRenderCtx *c = (ElecRenderCtx *)ud;
    scene_render_frame(c->sc, c->vk, c->hud, sec, c->part_start, c->part_dur, out_rgba);
}

int main(int argc, char **argv) {
    RenderCliOpts o = {
        .label = "Electricity Shorts",
        .out_path = "../videos/how-electricity-works/output/part1_atoms_and_current.mp4",
        .preview_dir = "preview_vk",
        .keyframe_prefix = "vk_",
        .fps = 30, .width = 1080, .height = 1920,
        .msaa_num = 4, .crf = 19, .maxrate_kbps = 2200,
        .start_frame = 0, .end_frame = -1,
    };
    render_cli_parse_common(&o, argc, argv);

    int part = 0;
    float duration = -1.0f;
    const char *beat_durs_arg = NULL;
    int narrated = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--part") == 0 && i + 1 < argc) part = atoi(argv[++i]);
        else if (strcmp(argv[i], "--beat-durs") == 0 && i + 1 < argc) beat_durs_arg = argv[++i];
        else if (strcmp(argv[i], "--narrated") == 0) narrated = 1;
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration = (float)atof(argv[++i]);
    }

    if (beat_durs_arg) {
        float custom_durs[SC_COUNT];
        int cnt = 0;
        char *dup = strdup(beat_durs_arg);
        char *tok = strtok(dup, ",");
        while (tok && cnt < SC_COUNT) {
            custom_durs[cnt++] = (float)atof(tok);
            tok = strtok(NULL, ",");
        }
        free(dup);
        scene_set_beat_durs(custom_durs, cnt);
    }
    scene_set_narrated(narrated);

    float part_start = 0.0f, part_dur = 360.0f;
    scene_get_part_range(part, &part_start, &part_dur);
    if (duration > 0.0f) part_dur = duration;

    double t_start = render_cli_now_sec();
    VkEngine vk;
    if (vk_engine_init(&vk, (uint32_t)o.width, (uint32_t)o.height, render_cli_msaa_flag(o.msaa_num)) != 0) {
        fprintf(stderr, "Failed to initialize Vulkan engine.\n");
        return 1;
    }

    HudCairo hud;
    hud_init(&hud, o.width, o.height);

    ElectricityScene sc;
    if (scene_init(&sc, &vk) != 0) {
        fprintf(stderr, "Failed to initialize 3D scene.\n");
        hud_destroy(&hud);
        vk_engine_destroy(&vk);
        return 1;
    }

    ElecRenderCtx ctx = { &sc, &vk, &hud, part_start, part_dur };
    int rc = o.keyframes_arg
        ? render_cli_run_keyframes(&o, elec_render_cb, &ctx, t_start)
        : render_cli_run_video(&o, &vk, part_dur, elec_render_cb, &ctx, t_start);

    hud_destroy(&hud);
    vk_engine_destroy(&vk);
    return rc;
}
