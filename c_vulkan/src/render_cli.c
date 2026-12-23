#define _POSIX_C_SOURCE 200809L
#include "render_cli.h"
#include "hud_cairo.h"
#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

double render_cli_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int render_cli_mkdir_p(const char *path) {
    if (!path || !*path) return -1;
    char tmp[512];
    size_t len = strlen(path);
    if (len >= sizeof(tmp)) return -1;
    memcpy(tmp, path, len + 1);
    while (len > 1 && tmp[len - 1] == '/') tmp[--len] = '\0';
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
    return 0;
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
        else if (strcmp(argv[i], "--ffmpeg-threads") == 0 && i + 1 < argc) o->ffmpeg_threads = atoi(argv[++i]);
    }
}

VkSampleCountFlagBits render_cli_msaa_flag(int msaa_num) {
    if (msaa_num == 4) return VK_SAMPLE_COUNT_4_BIT;
    if (msaa_num == 2) return VK_SAMPLE_COUNT_2_BIT;
    return VK_SAMPLE_COUNT_1_BIT;
}

int render_cli_run_keyframes(const RenderCliOpts *o, RenderFrameFn fn, void *userdata, double t_start) {
    if (render_cli_mkdir_p(o->preview_dir) != 0) {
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

// Double-buffered async pipe writer so Vulkan rendering overlaps with FFmpeg x264 encoding
typedef struct {
    int fd;
    size_t frame_bytes;
    uint8_t *buf[2];
    int ready[2];
    int write_err;
    int done;
    pthread_mutex_t mu;
    pthread_cond_t cv_empty;
    pthread_cond_t cv_full;
} AsyncPipeWriter;

static int write_all_fd(int fd, const uint8_t *data, size_t n) {
    size_t off = 0;
    while (off < n) {
        ssize_t w = write(fd, data + off, n - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        off += (size_t)w;
    }
    return 0;
}

static void *pipe_writer_thread(void *arg) {
    AsyncPipeWriter *pw = (AsyncPipeWriter *)arg;
    int slot = 0;
    for (;;) {
        pthread_mutex_lock(&pw->mu);
        while (!pw->ready[slot] && !pw->done) {
            pthread_cond_wait(&pw->cv_full, &pw->mu);
        }
        if (!pw->ready[slot] && pw->done) {
            pthread_mutex_unlock(&pw->mu);
            break;
        }
        pthread_mutex_unlock(&pw->mu);

        if (!pw->write_err && write_all_fd(pw->fd, pw->buf[slot], pw->frame_bytes) != 0) {
            pw->write_err = 1;
        }

        pthread_mutex_lock(&pw->mu);
        pw->ready[slot] = 0;
        pthread_cond_signal(&pw->cv_empty);
        pthread_mutex_unlock(&pw->mu);

        slot ^= 1;
    }
    return NULL;
}

static pid_t spawn_ffmpeg_pipe(const RenderCliOpts *o, int *out_fd) {
    int pfd[2];
    if (pipe(pfd) != 0) return -1;

    int ff_threads = o->ffmpeg_threads;
    if (ff_threads <= 0) {
        const char *lp = getenv("LP_NUM_THREADS");
        if (lp && atoi(lp) == 1) ff_threads = 2; // Avoid 24+ libx264 threads fighting in 4-chunk parallel mode
    }

    char size_arg[32], fps_arg[16], crf_arg[16], maxrate_arg[32], bufsize_arg[32], thr_arg[16];
    snprintf(size_arg, sizeof(size_arg), "%dx%d", o->width, o->height);
    snprintf(fps_arg, sizeof(fps_arg), "%d", o->fps);
    snprintf(crf_arg, sizeof(crf_arg), "%d", o->crf);
    snprintf(maxrate_arg, sizeof(maxrate_arg), "%dk", o->maxrate_kbps);
    snprintf(bufsize_arg, sizeof(bufsize_arg), "%dk", o->maxrate_kbps * 2);
    snprintf(thr_arg, sizeof(thr_arg), "%d", ff_threads);

    pid_t pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }
    if (pid == 0) {
        dup2(pfd[0], STDIN_FILENO);
        close(pfd[0]);
        close(pfd[1]);

        const char *argv[36];
        int k = 0;
        argv[k++] = "ffmpeg";
        argv[k++] = "-y";
        argv[k++] = "-loglevel"; argv[k++] = "error";
        argv[k++] = "-f"; argv[k++] = "rawvideo";
        argv[k++] = "-pix_fmt"; argv[k++] = "rgba";
        argv[k++] = "-s"; argv[k++] = size_arg;
        argv[k++] = "-r"; argv[k++] = fps_arg;
        argv[k++] = "-i"; argv[k++] = "pipe:0";
        argv[k++] = "-c:v"; argv[k++] = "libx264";
        argv[k++] = "-preset"; argv[k++] = "medium";
        argv[k++] = "-crf"; argv[k++] = crf_arg;
        if (ff_threads > 0) {
            argv[k++] = "-threads"; argv[k++] = thr_arg;
        }
        if (o->maxrate_kbps > 0) {
            argv[k++] = "-maxrate"; argv[k++] = maxrate_arg;
            argv[k++] = "-bufsize"; argv[k++] = bufsize_arg;
        }
        argv[k++] = "-pix_fmt"; argv[k++] = "yuv420p";
        argv[k++] = "-movflags"; argv[k++] = "+faststart";
        argv[k++] = o->out_path;
        argv[k++] = NULL;

        execvp("ffmpeg", (char *const *)argv);
        _exit(127);
    }

    close(pfd[0]);
    *out_fd = pfd[1];
    return pid;
}

int render_cli_run_video(const RenderCliOpts *o, const VkEngine *vk, float total_dur,
                         RenderFrameFn fn, void *userdata, double t_start) {
    int total_frames = (int)roundf(total_dur * (float)o->fps);
    int start_frame = o->start_frame < 0 ? 0 : o->start_frame;
    int end_frame = (o->end_frame < 0 || o->end_frame > total_frames) ? total_frames : o->end_frame;
    int render_count = end_frame - start_frame;
    if (render_count <= 0) return 0;

    size_t frame_bytes = (size_t)o->width * (size_t)o->height * 4;
    int ff_fd = -1;
    pid_t ff_pid = spawn_ffmpeg_pipe(o, &ff_fd);
    if (ff_pid < 0) {
        fprintf(stderr, "Failed to spawn ffmpeg pipe!\n");
        return 1;
    }

    AsyncPipeWriter pw;
    memset(&pw, 0, sizeof(pw));
    pw.fd = ff_fd;
    pw.frame_bytes = frame_bytes;
    pw.buf[0] = (uint8_t *)malloc(frame_bytes);
    pw.buf[1] = (uint8_t *)malloc(frame_bytes);
    if (!pw.buf[0] || !pw.buf[1]) {
        fprintf(stderr, "Failed to allocate async pipe buffers!\n");
        free(pw.buf[0]);
        free(pw.buf[1]);
        close(ff_fd);
        waitpid(ff_pid, NULL, 0);
        return 1;
    }
    pthread_mutex_init(&pw.mu, NULL);
    pthread_cond_init(&pw.cv_empty, NULL);
    pthread_cond_init(&pw.cv_full, NULL);

    pthread_t writer_tid;
    pthread_create(&writer_tid, NULL, pipe_writer_thread, &pw);

    printf("Rendering %s [%.2fs] frames [%d..%d) (%d frames, %dx%d @ %dfps, MSAA %dx) -> %s\n",
           o->label, total_dur, start_frame, end_frame, render_count,
           o->width, o->height, o->fps, (int)vk->msaa, o->out_path);
    fflush(stdout);

    double t_render0 = render_cli_now_sec();
    int slot = 0;
    for (int f = start_frame; f < end_frame; f++) {
        float sec = (float)f / (float)o->fps;
        uint8_t *rgba = NULL;
        fn(userdata, sec, &rgba);

        pthread_mutex_lock(&pw.mu);
        while (pw.ready[slot]) {
            pthread_cond_wait(&pw.cv_empty, &pw.mu);
        }
        int had_err = pw.write_err;
        pthread_mutex_unlock(&pw.mu);
        if (had_err) {
            fprintf(stderr, "Error writing frame %d\n", f);
            break;
        }

        memcpy(pw.buf[slot], rgba, frame_bytes);

        pthread_mutex_lock(&pw.mu);
        pw.ready[slot] = 1;
        pthread_cond_signal(&pw.cv_full);
        pthread_mutex_unlock(&pw.mu);
        slot ^= 1;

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

    pthread_mutex_lock(&pw.mu);
    pw.done = 1;
    pthread_cond_signal(&pw.cv_full);
    pthread_mutex_unlock(&pw.mu);
    pthread_join(writer_tid, NULL);

    pthread_cond_destroy(&pw.cv_full);
    pthread_cond_destroy(&pw.cv_empty);
    pthread_mutex_destroy(&pw.mu);
    free(pw.buf[0]);
    free(pw.buf[1]);
    close(ff_fd);

    int status = 0;
    waitpid(ff_pid, &status, 0);
    double total_s = render_cli_now_sec() - t_start;
    if (pw.write_err || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "ffmpeg failed (status=%d, write_err=%d)\n", status, pw.write_err);
        return 1;
    }
    printf("Finished %d frames -> %s in %.2fs (%.2f avg fps)!\n",
           render_count, o->out_path, total_s, render_count / (total_s > 0.001 ? total_s : 0.001));
    return 0;
}
