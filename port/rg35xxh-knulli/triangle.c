#ifdef PORT_KNULLI
#include "../rg35xxh-knulli/sdl2.h"
#else
#include <SDL3/SDL.h>
#endif
#include <GLES3/gl3.h>
#include <stdio.h>
#include <stdlib.h>

static void check(bool ok, const char *what)
{
    if (!ok) {
        fprintf(stderr, "%s failed: %s\n", what, SDL_GetError());
        exit(1);
    }
}

static GLuint shader(GLenum type, const char *source)
{
    GLuint id = glCreateShader(type);
    glShaderSource(id, 1, &source, NULL);
    glCompileShader(id);
    GLint ok;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        glGetShaderInfoLog(id, sizeof log, NULL, log);
        fprintf(stderr, "compile: %s\n", log);
        exit(1);
    }
    return id;
}

static bool pixel(int x, int y, int r, int g, int b)
{
    GLubyte p[4] = {0};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    GLenum error = glGetError();
    printf("(%d,%d) RGB %u %u %u, GL error %#x\n", x, y, p[0], p[1], p[2], error);
    return !error && p[0] == r && p[1] == g && p[2] == b;
}

#ifdef PORT_GLES
#include "../runtime/render.h"
void port_render_init(void);
void port_render_to(uint32_t *, int, int);

static bool check_renderer(GLuint texture)
{
    port_render_init();
    const struct rvert vertices[] = {
        {.x=0, .y=8, .z=1, .u=0, .argb=0xffffffff},
        {.x=8, .y=8, .z=1, .u=1, .argb=0xffffffff},
        {.x=4, .y=0, .z=1, .u=0.5f, .argb=0xffffffff},
    };
    struct rdraw mode = {.texture=texture, .textured=1, .depth_func=7};
    uint32_t pixels[64];
    render_set_background(0, 0, 1);
    render_tris(vertices, 3, &mode);
    port_render_to(pixels, 8, 8);
    GLenum error = glGetError();
    printf("runtime RGBA words %#x %#x %#x, GL error %#x\n",
           pixels[50], pixels[53], pixels[8], error);
    return !error && pixels[50] == 0xff0000ff && pixels[53] == 0xff00ff00 && pixels[8] == 0xffff0000;
}
#endif

int main(void)
{
    check(SDL_Init(SDL_INIT_VIDEO), "video");
#ifdef PORT_KNULLI
    SDL_version version;
    SDL_GetVersion(&version);
    printf("SDL %d.%d.%d video=%s\n", version.major, version.minor, version.patch, SDL_GetCurrentVideoDriver());
#else
    int version = SDL_GetVersion();
    printf("SDL %d.%d.%d video=%s\n", SDL_VERSIONNUM_MAJOR(version),
           SDL_VERSIONNUM_MINOR(version), SDL_VERSIONNUM_MICRO(version), SDL_GetCurrentVideoDriver());
#endif
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        printf("audio=%s\n", SDL_GetCurrentAudioDriver());
    else
        fprintf(stderr, "audio unavailable: %s\n", SDL_GetError());

    check(SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES), "ES");
    check(SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3), "major");
    check(SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0), "minor");
    SDL_Window *window = SDL_CreateWindow("JSR GLES probe", 640, 480, SDL_WINDOW_OPENGL);
    check(window != NULL, "window");
    SDL_GLContext context = SDL_GL_CreateContext(window);
    check(context != NULL, "context");
    int w, h;
    check(SDL_GetWindowSizeInPixels(window, &w, &h) && w >= 8 && h >= 8, "drawable");
    printf("%dx%d vendor=%s renderer=%s version=%s\n", w, h, glGetString(GL_VENDOR),
           glGetString(GL_RENDERER), glGetString(GL_VERSION));

    GLuint program = glCreateProgram();
    glAttachShader(program, shader(GL_VERTEX_SHADER,
        "#version 300 es\n"
        "out vec2 uv;\n"
        "void main() {\n"
        "  vec2 p[3] = vec2[3](vec2(-1,-1), vec2(1,-1), vec2(0,1));\n"
        "  gl_Position = vec4(p[gl_VertexID], 0, 1);\n"
        "  uv = gl_Position.xy * 0.5 + 0.5;\n"
        "}"));
    glAttachShader(program, shader(GL_FRAGMENT_SHADER,
        "#version 300 es\n"
        "precision mediump float;\n"
        "in vec2 uv; uniform sampler2D tex; out vec4 color;\n"
        "void main() { color = texture(tex, uv); }"));
    glLinkProgram(program);
    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[2048] = {0};
        glGetProgramInfoLog(program, sizeof log, NULL, log);
        fprintf(stderr, "link: %s\n", log);
        return 1;
    }
    glUseProgram(program);
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    const GLubyte colors[] = {255, 0, 0, 255, 0, 255, 0, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, colors);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glViewport(0, 0, w, h);
    glClearColor(0, 0, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    bool ok = pixel(w / 4, h / 4, 255, 0, 0) &&
              pixel(3 * w / 4, h / 4, 0, 255, 0) &&
              pixel(w / 8, 3 * h / 4, 0, 0, 255);
    check(SDL_GL_SwapWindow(window), "swap");
#ifdef PORT_GLES
    ok = check_renderer(texture) && ok;
#endif
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    puts(ok ? "triangle PASS" : "triangle FAIL");
    return !ok;
}
