#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "vk_engine.h"
#include "hud_16x9.h"
#include "yt_scene.h"

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    const char *out_path = "../videos/how-electricity-works/output/how_electricity_works_16x9_youtube.mp4";
    const char *keyframes_arg = NULL;
    const char *preview_dir = "preview_yt";
    int fps = 30;
    int width = 1920;
    int height = 1080;
    int msaa_num = 4;
    int crf = 19;
    int maxrate_kbps = 3600;
    int start_frame = 0;
    int end_frame = -1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--keyframes") == 0 && i + 1 < argc) keyframes_arg = argv[++i];
        else if (strcmp(argv[i], "--preview-dir") == 0 && i + 1 < argc) preview_dir = argv[++i];
        else if (strcmp(argv[i], "--fps") == 0 && i + 1 < argc) fps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) width = atoi(argv[++i]);
        else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) height = atoi(argv[++i]);
        else if (strcmp(argv[i], "--msaa") == 0 && i + 1 < argc) msaa_num = atoi(argv[++i]);
        else if (strcmp(argv[i], "--crf") == 0 && i + 1 < argc) crf = atoi(argv[++i]);
        else if (strcmp(argv[i], "--maxrate") == 0 && i + 1 < argc) maxrate_kbps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--start-frame") == 0 && i + 1 < argc) start_frame = atoi(argv[++i]);
        else if (strcmp(argv[i], "--end-frame") == 0 && i + 1 < argc) end_frame = atoi(argv[++i]);
        else if (strcmp(argv[i], "--lang") == 0 && i + 1 < argc) {
            const char *lg = argv[++i];
            if (strcmp(lg, "fr") == 0 || strcmp(lg, "FR") == 0) g_yt_lang_fr = 1;
        }
    }

    float total_dur = yt_get_total_duration();
    VkSampleCountFlagBits msaa = VK_SAMPLE_COUNT_1_BIT;
    if (msaa_num == 4) msaa = VK_SAMPLE_COUNT_4_BIT;
    else if (msaa_num == 2) msaa = VK_SAMPLE_COUNT_2_BIT;

    double t_start = now_sec();
    VkEngine vk;
    if (vk_engine_init(&vk, (uint32_t)width, (uint32_t)height, msaa) != 0) {
        fprintf(stderr, "Failed to initialize Vulkan 16:9 engine.\n");
        return 1;
    }

    YtHudCairo hud;
    yt_hud_init(&hud, width, height);

    YtScene ys;
    if (yt_scene_init(&ys, &vk) != 0) {
        fprintf(stderr, "Failed to initialize 16:9 YouTube scene.\n");
        return 1;
    }

    if (keyframes_arg) {
        char cmd_mkdir[512];
        snprintf(cmd_mkdir, sizeof(cmd_mkdir), "mkdir -p %s", preview_dir);
        if (system(cmd_mkdir) != 0) fprintf(stderr, "Warning: mkdir failed\n");

        char *copy = strdup(keyframes_arg);
        char *tok = strtok(copy, ",");
        while (tok) {
            float sec = (float)atof(tok);
            uint8_t *rgba = NULL;
            yt_scene_render_frame(&ys, &vk, &hud, sec, &rgba);

            char fname[512];
            snprintf(fname, sizeof(fname), "%s/yt_%06.2fs.png", preview_dir, sec);
            if (save_rgba_png(fname, rgba, width, height) == 0) {
                printf("Saved 16:9 keyframe %.2fs -> %s\n", sec, fname);
            }
            tok = strtok(NULL, ",");
        }
        free(copy);
        printf("Done 16:9 keyframes in %.2fs\n", now_sec() - t_start);
    } else {
        int total_frames = (int)roundf(total_dur * (float)fps);
        if (end_frame < 0 || end_frame > total_frames) end_frame = total_frames;
        if (start_frame < 0) start_frame = 0;
        int render_count = end_frame - start_frame;
        size_t frame_bytes = (size_t)width * (size_t)height * 4;

        char ff_cmd[1024];
        snprintf(ff_cmd, sizeof(ff_cmd),
                 "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i pipe:0 "
                 "-c:v libx264 -preset medium -crf %d -maxrate %dk -bufsize %dk -pix_fmt yuv420p -movflags +faststart '%s'",
                 width, height, fps, crf, maxrate_kbps, maxrate_kbps * 2, out_path);

        FILE *ff = popen(ff_cmd, "w");
        if (!ff) { fprintf(stderr, "Failed to open ffmpeg pipe\n"); return 1; }

        printf("Rendering 16:9 YouTube [%.2fs] frames [%d..%d) (%d frames, %dx%d @ %dfps, MSAA %dx) -> %s...\n",
               total_dur, start_frame, end_frame, render_count, width, height, fps, (int)vk.msaa, out_path);
        fflush(stdout);

        double t_render0 = now_sec();
        for (int f = start_frame; f < end_frame; f++) {
            float sec = (float)f / (float)fps;
            uint8_t *rgba = NULL;
            yt_scene_render_frame(&ys, &vk, &hud, sec, &rgba);
            if (fwrite(rgba, 1, frame_bytes, ff) != frame_bytes) {
                fprintf(stderr, "Error writing frame %d\n", f);
                break;
            }
            int done = (f - start_frame) + 1;
            if (done % 150 == 0 || done == render_count) {
                double el = now_sec() - t_render0;
                double rate = done / (el > 0.001 ? el : 0.001);
                double eta = (render_count - done) / (rate > 0.001 ? rate : 0.001);
                printf("Progress: %d/%d (%d%%) | %.2f fps | ETA %.1fs\n",
                       done, render_count, (done * 100) / render_count, rate, eta);
                fflush(stdout);
            }
        }
        int rc = pclose(ff);
        if (rc != 0) { fprintf(stderr, "ffmpeg failed (%d)\n", rc); return 1; }
        printf("Finished %d frames -> %s in %.2fs (%.2f avg fps)!\n",
               render_count, out_path, now_sec() - t_start, render_count / (now_sec() - t_start));
    }

    yt_hud_destroy(&hud);
    vk_engine_destroy(&vk);
    return 0;
}
