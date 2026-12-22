/* Included by platform.c. The game builds the next TA lists independently
   of draw.c's vertices. Hand the latter to the GLES thread until the next
   pvr_start_render. Only presentation may overlap game execution. */
#include "video.h"
void port_render_to(uint32_t *, int, int);
#ifndef PORT_KNULLI_RELEASE
static void screenshot(int, int);
#endif
static SDL_sem *ready, *done;
static SDL_Thread *renderer;
static int pending, attached;

struct video_job {
    enum { VIDEO_PRESENT, VIDEO_UPLOAD, VIDEO_TARGET, VIDEO_STOP } kind;
    int w, h, capture;
    unsigned *texture;
    uint32_t *pixels;
};
static struct video_job job;

/* Keep the scene off the window surface until the final copy. On the
   Mali framebuffer driver this reduces time blocked in SwapWindow.
   No rescaling. Render-to-texture jobs still use their own targets. */
static void draw_screen(int w, int h)
{
    static GLuint fbo, buffers[2];
    static int direct, width, height;
    if (!direct && (w != width || h != height) && w > 0 && h > 0) {
        if (!fbo) {
            glGenFramebuffers(1, &fbo);
            glGenRenderbuffers(2, buffers);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glBindRenderbuffer(GL_RENDERBUFFER, buffers[0]);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, buffers[0]);
        glBindRenderbuffer(GL_RENDERBUFFER, buffers[1]);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, buffers[1]);
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "jsr: incomplete presentation framebuffer, drawing directly\n");
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glDeleteFramebuffers(1, &fbo);
            glDeleteRenderbuffers(2, buffers);
            fbo = 0;
            direct = 1;
        }
        width = w;
        height = h;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    port_render_frame(w, h);
    if (fbo) {
        const GLenum discard = GL_DEPTH_ATTACHMENT;
        glInvalidateFramebuffer(GL_FRAMEBUFFER, 1, &discard);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
}

static void execute(struct video_job j)
{
    if (j.kind == VIDEO_UPLOAD) {
        if (!*j.texture) glGenTextures(1, j.texture);
        glBindTexture(GL_TEXTURE_2D, *j.texture);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, j.w, j.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, j.pixels);
    } else if (j.kind == VIDEO_TARGET) {
        port_render_to(j.pixels, j.w, j.h);
    } else {
#ifdef PORT_TIMING
        uint64_t start = stamp();
#endif
        draw_screen(j.w, j.h);
#ifdef PORT_TIMING
        timing.draw += stamp() - start;
#endif
#ifndef PORT_KNULLI_RELEASE
        if (j.capture) screenshot(j.w, j.h);
#endif
#ifdef PORT_TIMING
        start = stamp();
#endif
        SDL_GL_SwapWindow(window);
#ifdef PORT_TIMING
        timing.swap += stamp() - start;
#endif
    }
}

static int video_thread(void *unused)
{
    attached = SDL_GL_MakeCurrent(window, gl) == 0;
    if (attached) SDL_GL_SetSwapInterval(0);
    SDL_SemPost(done);
    if (!attached) return 1;
    for (;;) {
        SDL_SemWait(ready);
        if (job.kind == VIDEO_STOP) break;
        execute(job);
        SDL_SemPost(done);
    }
    SDL_GL_MakeCurrent(window, NULL);
    return 0;
}

void video_wait(void)
{
    if (pending) {
        SDL_SemWait(done);
        pending = 0;
    }
}

static void submit(struct video_job j)
{
    if (!renderer) {
        execute(j);
        return;
    }
    video_wait();
    job = j;
    pending = 1;
    SDL_SemPost(ready);
    if (j.kind != VIDEO_PRESENT || j.capture) video_wait();
}

void video_upload(unsigned *texture, uint32_t *pixels, int w, int h)
{
    submit((struct video_job){VIDEO_UPLOAD, w, h, 0, texture, pixels});
}

void video_target(uint32_t *pixels, int w, int h)
{
    submit((struct video_job){VIDEO_TARGET, w, h, 0, NULL, pixels});
}

static void video_stop(void)
{
    video_wait();
    job.kind = VIDEO_STOP;
    SDL_SemPost(ready);
    SDL_WaitThread(renderer, NULL);
    SDL_DestroySemaphore(ready);
    SDL_DestroySemaphore(done);
}

static int video_start(void)
{
#ifndef PORT_KNULLI_RELEASE
    if (getenv("JSR_SYNC_GL")) return 1;
#endif
    ready = SDL_CreateSemaphore(0);
    done = SDL_CreateSemaphore(0);
    if (ready && done && SDL_GL_MakeCurrent(window, NULL) == 0) {
        renderer = SDL_CreateThread(video_thread, "gles", NULL);
        if (renderer) {
            SDL_SemWait(done);
            if (attached) {
                atexit(video_stop);
#ifndef PORT_KNULLI_RELEASE
                fprintf(stderr, "jsr: threaded GLES\n");
#endif
                return 1;
            }
            SDL_WaitThread(renderer, NULL);
            renderer = NULL;
        }
    }
    if (ready) SDL_DestroySemaphore(ready);
    if (done) SDL_DestroySemaphore(done);
#ifndef PORT_KNULLI_RELEASE
    fprintf(stderr, "jsr: falling back to synchronous GLES\n");
#endif
    return SDL_GL_MakeCurrent(window, gl) == 0;
}
