#ifndef RENDER_CLI_H
#define RENDER_CLI_H

#include <stdint.h>
#include "vk_engine.h"

typedef struct {
    const char *label;
    const char *out_path;
    const char *keyframes_arg;
    const char *preview_dir;
    const char *keyframe_prefix;
    int fps;
    int width;
    int height;
    int msaa_num;
    int crf;
    int maxrate_kbps;
    int start_frame;
    int end_frame;
    int ffmpeg_threads; // 0 = auto (defaults to 2 when LP_NUM_THREADS=1 to avoid multi-chunk contention)
} RenderCliOpts;

typedef void (*RenderFrameFn)(void *userdata, float sec, uint8_t **out_rgba);

double render_cli_now_sec(void);
int render_cli_mkdir_p(const char *path);
void render_cli_parse_common(RenderCliOpts *o, int argc, char **argv);
VkSampleCountFlagBits render_cli_msaa_flag(int msaa_num);

int render_cli_run_keyframes(const RenderCliOpts *o, RenderFrameFn fn, void *userdata, double t_start);
int render_cli_run_video(const RenderCliOpts *o, const VkEngine *vk, float total_dur,
                         RenderFrameFn fn, void *userdata, double t_start);

#endif // RENDER_CLI_H
