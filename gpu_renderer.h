#ifndef WINDOWC_GPU_RENDERER_H
#define WINDOWC_GPU_RENDERER_H
#include "engine.h"
// Requires a current OpenGL 3.2 core context. Installs the drawFrame backend.
bool initGpuRenderer(void);
void shutdownGpuRenderer(void);
// Called after update(), so all existing setPixel/setPixelGroup UI is included.
void drawGpuOverlay(const Color *frame, unsigned int width, unsigned int height);
bool gpuRendererHasError(void);
#endif
