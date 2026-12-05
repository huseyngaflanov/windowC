#include "gl_platform.h"
#include "gpu_renderer.h"
#include "resource_paths.h"
#include <stddef.h>
#include <stdint.h>
#include <limits.h>

typedef struct { Point position; Color color; } GpuVertex;
static GLuint sceneProgram, overlayProgram, vao, vbo, overlayTexture;
static GLint cameraLocation, screenLocation, focalLocation;
static GpuVertex *vertices;
static size_t vertexCount, vertexCapacity;
static unsigned int textureWidth, textureHeight;
static bool failed;

static GLuint shader(GLenum type, const char *name) {
    char path[32768];
    const char *directory = windowcShaderDirectory();
    if (!directory || snprintf(path, sizeof(path), "%s/%s", directory, name) >= (int)sizeof(path)) return 0;
    FILE *file = fopen(path, "rb");
    if (!file) { fprintf(stderr, "Cannot open shader %s\n", path); return 0; }
    if (fseek(file, 0, SEEK_END)) { fclose(file); return 0; }
    long size = ftell(file);
    if (size < 0 || size > INT_MAX || fseek(file, 0, SEEK_SET)) { fclose(file); return 0; }
    char *source = malloc((size_t)size + 1);
    if (!source) { fclose(file); return 0; }
    bool read = fread(source, 1, (size_t)size, file) == (size_t)size;
    fclose(file);
    if (!read) { free(source); return 0; }
    source[size] = 0;
    GLuint id = glCreateShader(type);
    const char *text = source;
    glShaderSource(id, 1, &text, NULL);
    glCompileShader(id);
    free(source);
    GLint ok;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096]; glGetShaderInfoLog(id, sizeof(log), NULL, log);
        fprintf(stderr, "%s: %s\n", path, log);
        glDeleteShader(id); return 0;
    }
    return id;
}

static GLuint program(const char *vertex, const char *fragment) {
    GLuint vs = shader(GL_VERTEX_SHADER, vertex), fs = shader(GL_FRAGMENT_SHADER, fragment);
    if (!vs || !fs) { glDeleteShader(vs); glDeleteShader(fs); return 0; }
    GLuint id = glCreateProgram();
    glAttachShader(id, vs); glAttachShader(id, fs);
    glBindAttribLocation(id, 0, "position");
    glBindAttribLocation(id, 1, "color");
    glBindFragDataLocation(id, 0, "outputColor");
    glLinkProgram(id);
    glDeleteShader(vs); glDeleteShader(fs);
    GLint ok; glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096]; glGetProgramInfoLog(id, sizeof(log), NULL, log);
        fprintf(stderr, "Shader link: %s\n", log); glDeleteProgram(id); return 0;
    }
    return id;
}

static void appendTriangle(Point a, Point b, Point c, Color color, void *context) {
    (void)context;
    if (failed) return;
    if (!isfinite(a.x) || !isfinite(a.y) || !isfinite(a.z) ||
        !isfinite(b.x) || !isfinite(b.y) || !isfinite(b.z) ||
        !isfinite(c.x) || !isfinite(c.y) || !isfinite(c.z)) return;
    size_t limit = (size_t)PTRDIFF_MAX / sizeof(*vertices);
    if (limit > INT_MAX) limit = INT_MAX;
    if (vertexCount > limit - 3) { failed = true; return; }
    size_t needed = vertexCount + 3;
    if (needed > vertexCapacity) {
        size_t capacity = vertexCapacity ? vertexCapacity : 4096;
        while (capacity < needed) capacity = capacity > limit / 2 ? limit : capacity * 2;
        GpuVertex *grown = realloc(vertices, capacity * sizeof(*grown));
        if (!grown) { failed = true; return; }
        vertices = grown; vertexCapacity = capacity;
    }
    vertices[vertexCount++] = (GpuVertex){a, color};
    vertices[vertexCount++] = (GpuVertex){b, color};
    vertices[vertexCount++] = (GpuVertex){c, color};
}

static void drawGpuScene(Scene *scene, Color *frame, unsigned int width, unsigned int height) {
    // Only UI pixels are written on the CPU now. Zero alpha means no overlay.
    memset(frame, 0, (size_t)width * height * sizeof(*frame));
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glClearColor(skyColor.r / 255.f, skyColor.g / 255.f, skyColor.b / 255.f, 1);
    glClearDepth(1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    vertexCount = 0;
    if (!visitSceneTriangles(scene, appendTriangle, NULL)) failed = true;
    if (failed) return;
    glUseProgram(sceneProgram);
    glUniform3f(cameraLocation, cameraPos.x, cameraPos.y, cameraPos.z);
    glUniform2f(screenLocation, (float)width, (float)height);
    glUniform1f(focalLocation, f);
    glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    // Stream current CPU-transformed geometry; no changes to moveObj/rotateObj.
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(vertexCount * sizeof(*vertices)), vertices, GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vertexCount);
}

bool initGpuRenderer(void) {
#ifdef _WIN32
    if (!gladLoadGL((GLADloadfunc)glfwGetProcAddress) || !GLAD_GL_VERSION_3_2) {
        fprintf(stderr, "OpenGL 3.2 is required. Update your graphics driver.\n");
        return false;
    }
#endif
    failed = false;
    sceneProgram = program("scene.vert", "scene.frag");
    overlayProgram = program("overlay.vert", "overlay.frag");
    if (!sceneProgram || !overlayProgram) { shutdownGpuRenderer(); return false; }
    cameraLocation = glGetUniformLocation(sceneProgram, "camera");
    screenLocation = glGetUniformLocation(sceneProgram, "screenSize");
    focalLocation = glGetUniformLocation(sceneProgram, "focalLength");
    glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GpuVertex), (void *)offsetof(GpuVertex, position));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(GpuVertex), (void *)offsetof(GpuVertex, color));
    glGenTextures(1, &overlayTexture); glBindTexture(GL_TEXTURE_2D, overlayTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (glGetError() != GL_NO_ERROR) { shutdownGpuRenderer(); return false; }
    setFrameRenderer(drawGpuScene);
    return true;
}

void drawGpuOverlay(const Color *frame, unsigned int width, unsigned int height) {
    glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(overlayProgram); glBindVertexArray(vao);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, overlayTexture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (textureWidth != width || textureHeight != height) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, frame);
        textureWidth = width; textureHeight = height;
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, frame);
    }
    glUniform1i(glGetUniformLocation(overlayProgram, "overlay"), 0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDisable(GL_BLEND); glDepthMask(GL_TRUE);
}

bool gpuRendererHasError(void) {
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        fprintf(stderr, "OpenGL error: 0x%x\n", error); failed = true;
    }
    return failed;
}

void shutdownGpuRenderer(void) {
    setFrameRenderer(NULL);
    glDeleteTextures(1, &overlayTexture); glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(sceneProgram); glDeleteProgram(overlayProgram);
    overlayTexture = vbo = vao = sceneProgram = overlayProgram = 0;
    textureWidth = textureHeight = 0;
    free(vertices); vertices = NULL; vertexCount = vertexCapacity = 0;
}
