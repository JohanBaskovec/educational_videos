#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>

#include "vk_engine.h"
#include "hud_16x9.h"
#include "yt_scene.h"
#include "render_cli.h"

typedef struct {
    YtScene *ys;
    VkEngine *vk;
    YtHudCairo *hud;
} YtRenderCtx;

static void yt_render_cb(void *ud, float sec, uint8_t **out_rgba) {
    YtRenderCtx *c = (YtRenderCtx *)ud;
    yt_scene_render_frame(c->ys, c->vk, c->hud, sec, out_rgba);
}

int main(int argc, char **argv) {
    RenderCliOpts o = {
        .label = "16:9 YouTube Electricity",
        .out_path = "../videos/how-electricity-works/output/how_electricity_works_16x9_youtube.mp4",
        .preview_dir = "preview_yt",
        .keyframe_prefix = "yt_",
        .fps = 30, .width = 1920, .height = 1080,
        .msaa_num = 4, .crf = 19, .maxrate_kbps = 3600,
        .start_frame = 0, .end_frame = -1,
    };
    render_cli_parse_common(&o, argc, argv);

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            const char *lg = argv[++i];
            if (strcmp(lg, "fr") == 0 || strcmp(lg, "FR") == 0) g_yt_lang_fr = 1;
        }
    }

    double t_start = render_cli_now_sec();
    VkEngine vk;
    if (vk_engine_init(&vk, (uint32_t)o.width, (uint32_t)o.height, render_cli_msaa_flag(o.msaa_num)) != 0) {
        fprintf(stderr, "Failed to initialize Vulkan 16:9 engine.\n");
        return 1;
    }

    YtHudCairo hud;
    yt_hud_init(&hud, o.width, o.height);

    YtScene ys;
    if (yt_scene_init(&ys, &vk) != 0) {
        fprintf(stderr, "Failed to initialize 16:9 YouTube scene.\n");
        yt_hud_destroy(&hud);
        vk_engine_destroy(&vk);
        return 1;
    }

    YtRenderCtx ctx = { &ys, &vk, &hud };
    int rc = o.keyframes_arg
        ? render_cli_run_keyframes(&o, yt_render_cb, &ctx, t_start)
        : render_cli_run_video(&o, &vk, yt_get_total_duration(), yt_render_cb, &ctx, t_start);

    yt_hud_destroy(&hud);
    vk_engine_destroy(&vk);
    return rc;
}
