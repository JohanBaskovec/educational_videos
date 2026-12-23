#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vk_engine.h"
#include "hud_cairo.h"
#include "spk_hud.h"
#include "spk_scene.h"
#include "render_cli.h"

typedef struct {
    SpkScene *sc;
    VkEngine *vk;
    SpkHudCairo *hud;
} SpkRenderCtx;

static void spk_render_cb(void *ud, float sec, uint8_t **out_rgba) {
    SpkRenderCtx *c = (SpkRenderCtx *)ud;
    spk_scene_render_frame(c->sc, c->vk, c->hud, sec, out_rgba);
}

int main(int argc, char **argv) {
    RenderCliOpts o = {
        .label = "How Speakers Work",
        .out_path = "../videos/how-speakers-work/output/how_speakers_work_16x9_youtube_fr.mp4",
        .preview_dir = "../videos/how-speakers-work/preview_keyframes",
        .keyframe_prefix = "kf_",
        .fps = 30, .width = 1920, .height = 1080,
        .msaa_num = 4, .crf = 19, .maxrate_kbps = 4000,
        .start_frame = 0, .end_frame = -1,
    };
    render_cli_parse_common(&o, argc, argv);

    const char *scenes_json = "../videos/how-speakers-work/voiceover_fr/scenes_fr.json";
    const char *assets_dir = "../videos/how-speakers-work/assets";
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--scenes-json") == 0 && i + 1 < argc) scenes_json = argv[++i];
        else if (strcmp(argv[i], "--assets-dir") == 0 && i + 1 < argc) assets_dir = argv[++i];
    }

    double t_start = render_cli_now_sec();
    VkEngine vk;
    if (vk_engine_init(&vk, (uint32_t)o.width, (uint32_t)o.height, render_cli_msaa_flag(o.msaa_num)) != 0) {
        fprintf(stderr, "Failed to initialize Vulkan engine.\n");
        return 1;
    }

    SpkHudCairo hud;
    spk_hud_init(&hud, o.width, o.height);

    SpkScene sc;
    if (spk_scene_init(&sc, &vk, scenes_json, assets_dir) != 0) {
        fprintf(stderr, "Failed to initialize Speakers 3D scene.\n");
        spk_hud_destroy(&hud);
        vk_engine_destroy(&vk);
        return 1;
    }

    SpkRenderCtx ctx = { &sc, &vk, &hud };
    int rc = 0;
    if (o.keyframes_arg && strcmp(o.keyframes_arg, "all") == 0) {
        char cmd_mkdir[512];
        snprintf(cmd_mkdir, sizeof(cmd_mkdir), "mkdir -p '%s'", o.preview_dir);
        if (system(cmd_mkdir) != 0) fprintf(stderr, "Warning: mkdir failed\n");
        for (int i = 0; i < SPK_SCENE_COUNT; i++) {
            float sec = sc.scenes[i].start + sc.scenes[i].dur * 0.55f;
            uint8_t *rgba = NULL;
            spk_scene_render_frame(&sc, &vk, &hud, sec, &rgba);
            char fname[512];
            snprintf(fname, sizeof(fname), "%s/sc%02d_%06.2fs.png", o.preview_dir, i, sec);
            if (save_rgba_png(fname, rgba, o.width, o.height) == 0) {
                printf("Saved SC%02d (%.2fs) -> %s\n", i, sec, fname);
            }
        }
        printf("Done keyframes in %.2fs\n", render_cli_now_sec() - t_start);
    } else if (o.keyframes_arg) {
        rc = render_cli_run_keyframes(&o, spk_render_cb, &ctx, t_start);
    } else {
        rc = render_cli_run_video(&o, &vk, sc.total_dur, spk_render_cb, &ctx, t_start);
    }

    spk_hud_destroy(&hud);
    vk_engine_destroy(&vk);
    return rc;
}
