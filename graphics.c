#include "gl_platform.h"
#include "graphics.h"
#include "gpu_renderer.h"

static void glfwError(int code, const char *message) {
    fprintf(stderr, "GLFW error %d: %s\n", code, message);
}

int createWindow(void) {
    glfwSetErrorCallback(glfwError);
    if (!glfwInit()) return 1;
    srand((unsigned int)time(NULL));
    // macOS exposes modern OpenGL through a forward-compatible core context.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GLFW_FALSE);
#endif
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_STENCIL_BITS, 0);
    glfwWindowHint(GLFW_SAMPLES, 0);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    GLFWwindow *window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "3D Simulation", NULL, NULL);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    if (!initGpuRenderer()) {
        fprintf(stderr, "Failed to initialize GPU renderer.\n");
        glfwDestroyWindow(window); glfwTerminate(); return 1;
    }
    fprintf(stdout, "GPU renderer: %s\n", glGetString(GL_RENDERER));
    start();
    int result = 0;
    double lastTime = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        double deltaTime = currentTime - lastTime;
        lastTime = currentTime;
        glfwPollEvents();
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        update(deltaTime, window); // drawFrame renders geometry, then game draws UI pixels.
        drawGpuOverlay(&pixels[0][0], WINDOW_WIDTH, WINDOW_HEIGHT);
        if (gpuRendererHasError()) { result = 1; break; }
        glfwSwapBuffers(window);
    }
    stop();
    shutdownGpuRenderer();
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
