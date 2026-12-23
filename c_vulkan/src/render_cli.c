#define _POSIX_C_SOURCE 200809L
#include "render_cli.h"
#include "hud_cairo.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

double render_cli_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

void render_cli_parse_common(RenderCliOpts *o, int argc, char **argv) {
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) o->out_path = argv[++i];
        else if (strcmp(argv[i], "--keyframes") == 0 && i + 1 < argc) o->keyframes_arg = argv[++i];
        else if (strcmp(argv[i], "--preview-dir") == 0 && i + 1 < argc) o->preview_dir = argv[++i];
        else if (strcmp(argv[i], "--fps") == 0 && i + 1 < argc) o->fps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--width") == 0 && i + 1 < argc) o->width = atoi(argv[++i]);
        else if (strcmp(argv[i], "--height") == 0 && i + 1 < argc) o->height = atoi(argv[++i]);
        else if (strcmp(argv[i], "--msaa") == 0 && i + 1 < argc) o->msaa_num = atoi(argv[++i]);
        else if (strcmp(argv[i], "--crf") == 0 && i + 1 < argc) o->crf = atoi(argv[++i]);
        else if (strcmp(argv[i], "--maxrate") == 0 && i + 1 < argc) o->maxrate_kbps = atoi(argv[++i]);
        else if (strcmp(argv[i], "--start-frame") == 0 && i + 1 < argc) o->start_frame = atoi(argv[++i]);
        else if (strcmp(argv[i], "--end-frame") == 0 && i + 1 < argc) o->end_frame = atoi(argv[++i]);
    }
}

VkSampleCountFlagBits render_cli_msaa_flag(int msaa_num) {
    if (msaa_num == 4) return VK_SAMPLE_COUNT_4_BIT;
    if (msaa_num == 2) return VK_SAMPLE_COUNT_2_BIT;
    return VK_SAMPLE_COUNT_1_BIT;
}

int render_cli_run_keyframes(const RenderCliOpts *o, RenderFrameFn fn, void *userdata, double t_start) {
    char cmd_mkdir[512];
    snprintf(cmd_mkdir, sizeof(cmd_mkdir), "mkdir -p '%s'", o->preview_dir);
    if (system(cmd_mkdir) != 0) {
        fprintf(stderr, "Warning: mkdir failed for %s\n", o->preview_dir);
    }

    const char *pfx = o->keyframe_prefix ? o->keyframe_prefix : "kf_";
    char *copy = strdup(o->keyframes_arg);
    char *tok = strtok(copy, ",");
    while (tok) {
        float sec = (float)atof(tok);
        uint8_t *rgba = NULL;
        fn(userdata, sec, &rgba);

        char fname[512];
        snprintf(fname, sizeof(fname), "%s/%s%06.2fs.png", o->preview_dir, pfx, sec);
        if (save_rgba_png(fname, rgba, o->width, o->height) == 0) {
            printf("Saved %s keyframe %.2fs -> %s\n", o->label, sec, fname);
        }
        tok = strtok(NULL, ",");
    }
    free(copy);
    printf("Done %s keyframes in %.2fs\n", o->label, render_cli_now_sec() - t_start);
    return 0;
}

int render_cli_run_video(const RenderCliOpts *o, const VkEngine *vk, float total_dur,
                         RenderFrameFn fn, void *userdata, double t_start) {
    int total_frames = (int)roundf(total_dur * (float)o->fps);
    int start_frame = o->start_frame < 0 ? 0 : o->start_frame;
    int end_frame = (o->end_frame < 0 || o->end_frame > total_frames) ? total_frames : o->end_frame;
    int render_count = end_frame - start_frame;
    if (render_count <= 0) return 0;

    size_t frame_bytes = (size_t)o->width * (size_t)o->height * 4;
    char ff_cmd[1024];
    if (o->maxrate_kbps > 0) {
        snprintf(ff_cmd, sizeof(ff_cmd),
                 "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i pipe:0 "
                 "-c:v libx264 -preset medium -crf %d -maxrate %dk -bufsize %dk -pix_fmt yuv420p -movflags +faststart '%s'",
                 o->width, o->height, o->fps, o->crf, o->maxrate_kbps, o->maxrate_kbps * 2, o->out_path);
    } else {
        snprintf(ff_cmd, sizeof(ff_cmd),
                 "ffmpeg -y -loglevel error -f rawvideo -pix_fmt rgba -s %dx%d -r %d -i pipe:0 "
                 "-c:v libx264 -preset medium -crf %d -pix_fmt yuv420p -movflags +faststart '%s'",
                 o->width, o->height, o->fps, o->crf, o->out_path);
    }

    FILE *ff = popen(ff_cmd, "w");
    if (!ff) {
        fprintf(stderr, "Failed to open ffmpeg pipe!\n");
        return 1;
    }

    printf("Rendering %s [%.2fs] frames [%d..%d) (%d frames, %dx%d @ %dfps, MSAA %dx) -> %s\n",
           o->label, total_dur, start_frame, end_frame, render_count,
           o->width, o->height, o->fps, (int)vk->msaa, o->out_path);
    fflush(stdout);

    double t_render0 = render_cli_now_sec();
    for (int f = start_frame; f < end_frame; f++) {
        float sec = (float)f / (float)o->fps;
        uint8_t *rgba = NULL;
        fn(userdata, sec, &rgba);
        if (fwrite(rgba, 1, frame_bytes, ff) != frame_bytes) {
            fprintf(stderr, "Error writing frame %d\n", f);
            break;
        }
        int done = (f - start_frame) + 1;
        if (done % 150 == 0 || done == render_count) {
            double el = render_cli_now_sec() - t_render0;
            double rate = done / (el > 0.001 ? el : 0.001);
            double eta = (render_count - done) / (rate > 0.001 ? rate : 0.001);
            printf("Progress: %d/%d (%d%%) | %.2f fps | ETA %.1fs\n",
                   done, render_count, (done * 100) / render_count, rate, eta);
            fflush(stdout);
        }
    }

    int rc = pclose(ff);
    double total_s = render_cli_now_sec() - t_start;
    if (rc != 0) {
        fprintf(stderr, "ffmpeg failed (%d)\n", rc);
        return 1;
    }
    printf("Finished %d frames -> %s in %.2fs (%.2f avg fps)!\n",
           render_count, o->out_path, total_s, render_count / (total_s > 0.001 ? total_s : 0.001));
    return 0;
}
