#ifndef WINDOWC_RESOURCE_PATHS_H
#define WINDOWC_RESOURCE_PATHS_H
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

// Resolve bundled folders beside program.exe, not relative to the working directory.
static const char *windowcDirectory(const char *folder, char *path, size_t size) {
    DWORD length = GetModuleFileNameA(NULL, path, (DWORD)size);
    if (!length || length >= size) return NULL;
    char *slash = strrchr(path, '\\');
    if (!slash) return NULL;
    size_t prefix = (size_t)(slash - path + 1);
    if (strlen(folder) >= size - prefix) return NULL;
    strcpy(path + prefix, folder);
    return path;
}
static inline const char *windowcAssetsDirectory(void) {
    static char path[32768];
    return windowcDirectory("assets", path, sizeof(path));
}
static inline const char *windowcShaderDirectory(void) {
    static char path[32768];
    return windowcDirectory("shaders", path, sizeof(path));
}
#else
#ifndef WINDOWC_ASSETS_DIR
#define WINDOWC_ASSETS_DIR "assets"
#endif
#ifndef WINDOWC_SHADER_DIR
#define WINDOWC_SHADER_DIR "shaders"
#endif
static inline const char *windowcAssetsDirectory(void) { return WINDOWC_ASSETS_DIR; }
static inline const char *windowcShaderDirectory(void) { return WINDOWC_SHADER_DIR; }
#endif
#endif
