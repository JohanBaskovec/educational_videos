#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "vk_engine.h"
#include "hud_cairo.h"
#include "scene.h"

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    const char *out_path = "../videos/how-electricity-works/output/part1_atoms_and_current.mp4";
    const char *keyframes_arg = NULL;
    const char *preview_dir = "preview_vk";
    int part = 0; // 0 = full 360s, 1..5 = standalone Reels/TikTok episode!
    float duration = -1.0f;
    int fps = 30;
    int width = 1080;
    int height = 1920;
    int msaa_num = 4;
    int crf = 19;
    int maxrate_kbps = 2200;
    int start_frame = 0;
    int end_frame = -1;

    const char *beat_durs_arg = NULL;
    int narrated = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) out_path = argv[++i];
        else if (strcmp(argv[i], "--part") == 0 && i + 1 < argc) part = atoi(argv[++i]);
        else if (strcmp(argv[i], "--beat-durs") == 0 && i + 1 < argc) beat_durs_arg = argv[++i];
        else if (strcmp(argv[i], "--narrated") == 0) narrated = 1;
        else if (strcmp(argv[i], "--keyframes") == 0 && i + 1 < argc) keyframes_arg = argv[++i];
        else if (strcmp(argv[i], "--preview-dir") == 0 && i + 1 < argc) preview_dir = argv[++i];
        else if (strcmp(argv[i], "--duration") == 0 && i + 1 < argc) duration = (float)atof(argv[++i]);
        else if (strcmp(argv[i], "--fps") == 0 && i + 1 < argc) fps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) width = atoi(argv[++i]);
        else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) height = atoi(argv[++i]);
        else if (strcmp(argv[i], "--msaa") == 0 && i + 1 < argc) msaa_num = atoi(argv[++i]);
        else if (strcmp(argv[i], "--crf") == 0 && i + 1 < argc) crf = atoi(argv[++i]);
        else if (strcmp(argv[i], "--maxrate") == 0 && i + 1 < argc) maxrate_kbps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--start-frame") == 0 && i + 1 < argc) start_frame = atoi(argv[++i]);
        else if (strcmp(argv[i], "--end-frame") == 0 && i + 1 < argc) end_frame = atoi(argv[++i]);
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

    VkSampleCountFlagBits msaa = VK_SAMPLE_COUNT_1_BIT;
    if (msaa_num == 4) msaa = VK_SAMPLE_COUNT_4_BIT;
    else if (msaa_num == 2) msaa = VK_SAMPLE_COUNT_2_BIT;

    double t_start = now_sec();

    VkEngine vk;
    if (vk_engine_init(&vk, (uint32_t)width, (uint32_t)height, msaa) != 0) {
        fprintf(stderr, "Failed to initialize Vulkan engine.\n");
        return 1;
    }

    HudCairo hud;
    hud_init(&hud, width, height);

    ElectricityScene sc;
    if (scene_init(&sc, &vk) != 0) {
        fprintf(stderr, "Failed to initialize 3D scene.\n");
        return 1;
    }

    if (keyframes_arg) {
        char cmd_mkdir[512];
        snprintf(cmd_mkdir, sizeof(cmd_mkdir), "mkdir -p %s", preview_dir);
        if (system(cmd_mkdir) != 0) {
            fprintf(stderr, "Warning: mkdir failed for %s\n", preview_dir);
        }

        char *copy = strdup(keyframes_arg);
        char *tok = strtok(copy, ",");
        while (tok) {
            float sec = (float)atof(tok);
            uint8_t *rgba = NULL;
            scene_render_frame(&sc, &vk, &hud, sec, part_start, part_dur, &rgba);

            char fname[512];
            snprintf(fname, sizeof(fname), "%s/vk_%.2fs.png", preview_dir, sec);
            if (save_rgba_png(fname, rgba, width, height) == 0) {
                printf("Saved keyframe %.2fs -> %s\n", sec, fname);
            }
            tok = strtok(NULL, ",");
        }
        free(copy);
        printf("Done keyframes in %.2fs\n", now_sec() - t_start);
    } else {
        int total_frames = (int)roundf(part_dur * (float)fps);
        if (end_frame < 0 || end_frame > total_frames) end_frame = total_frames;
        if (start_frame < 0) start_frame = 0;
        int render_count = end_frame - start_frame;
        size_t frame_bytes = (size_t)width * (size_t)height * 4;

        char ff_cmd[1024];
        if (maxrate_kbps > 0) {
            snprintf(ff_cmd, sizeof(ff_cmd),
                     "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i pipe:0 "
                     "-c:v libx264 -preset medium -crf %d -maxrate %dk -bufsize %dk -pix_fmt yuv420p -movflags +faststart '%s'",
                     width, height, fps, crf, maxrate_kbps, maxrate_kbps * 2, out_path);
        } else {
            snprintf(ff_cmd, sizeof(ff_cmd),
                     "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i pipe:0 "
                     "-c:v libx264 -preset medium -crf %d -pix_fmt yuv420p -movflags +faststart '%s'",
                     width, height, fps, crf, out_path);
        }

        FILE *ff = popen(ff_cmd, "w");
        if (!ff) {
            fprintf(stderr, "Failed to launch ffmpeg pipe!\n");
            return 1;
        }

        printf("Rendering Part %d [%.1fs..%.1fs] frames [%d..%d) (%d frames, %dx%d @ %dfps, MSAA %dx) -> %s...\n",
               part, part_start, part_start + part_dur, start_frame, end_frame, render_count, width, height, fps, (int)vk.msaa, out_path);
        fflush(stdout);

        double t_render0 = now_sec();
        for (int f = start_frame; f < end_frame; f++) {
            float sec = (float)f / (float)fps;
            uint8_t *rgba = NULL;
            scene_render_frame(&sc, &vk, &hud, sec, part_start, part_dur, &rgba);

            if (fwrite(rgba, 1, frame_bytes, ff) != frame_bytes) {
                fprintf(stderr, "Error writing frame %d to ffmpeg pipe!\n", f);
                break;
            }

            int done = (f - start_frame) + 1;
            if (done % 150 == 0 || done == render_count) {
                double elapsed = now_sec() - t_render0;
                double rate = done / (elapsed > 0.001 ? elapsed : 0.001);
                double eta = (render_count - done) / (rate > 0.001 ? rate : 0.001);
                printf("Progress: %d/%d (%d%%) | %.2f fps | ETA %.1fs\n",
                       done, render_count, (done * 100) / render_count, rate, eta);
                fflush(stdout);
            }
        }

        int rc = pclose(ff);
        double total_s = now_sec() - t_start;
        if (rc != 0) {
            fprintf(stderr, "ffmpeg exited with status %d\n", rc);
            return 1;
        }
        printf("Finished %d frames + H.264 encode -> %s in %.2fs total (%.2f avg fps)!\n",
               render_count, out_path, total_s, render_count / total_s);
    }

    hud_destroy(&hud);
    vk_engine_destroy(&vk);
    return 0;
}
