#include "importer.h"
#include "resource_paths.h"
#include <stddef.h>

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>

// Portable getline equivalent: MinGW does not provide POSIX getline.
static ptrdiff_t readObjLine(char **line, size_t *capacity, FILE *file) {
    size_t length = 0;
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        if (length + 1 >= *capacity) {
            size_t next = *capacity ? *capacity * 2 : 256;
            if (next < *capacity || next > PTRDIFF_MAX) return -1;
            char *grown = realloc(*line, next);
            if (!grown) return -1;
            *line = grown;
            *capacity = next;
        }
        (*line)[length++] = (char)ch;
        if (ch == '\n') break;
    }
    if (!length || ferror(file)) return -1;
    (*line)[length] = 0;
    return (ptrdiff_t)length;
}

// Original vertex indices let adjacent faces share the same undirected edge.
typedef struct {
    size_t a, b;
} EdgeKey;

static void *reserve(void *data, size_t *capacity, size_t count, size_t size) {
    if (count <= *capacity)
        return data;
    size_t next = *capacity ? *capacity : 16;
    while (next < count) {
        if (next > SIZE_MAX / 2)
            return NULL;
        next *= 2;
    }
    if (next > SIZE_MAX / size)
        return NULL;
    void *grown = realloc(data, next * size);
    if (grown)
        *capacity = next;
    return grown;
}

static char *nextToken(char **cursor) {
    char *token = *cursor;
    while (isspace((unsigned char)*token))
        token++;
    if (!*token || *token == '#') {
        *cursor = token;
        return NULL;
    }
    char *end = token;
    while (*end && !isspace((unsigned char)*end) && *end != '#')
        end++;
    if (*end == '#') {
        *end = '\0';
        *cursor = end;
    } else {
        *cursor = *end ? end + 1 : end;
        *end = '\0';
    }
    return token;
}

static int readFloat(char *token, float *value) {
    if (!token)
        return 0;
    char *end;
    errno = 0;
    *value = strtof(token, &end);
    return end != token && !*end && errno != ERANGE && isfinite(*value);
}

typedef struct {
    char *name;
    Color color;
} Material;

static void freeMaterials(Material *materials, size_t count) {
    for (size_t i = 0; i < count; i++)
        free(materials[i].name);
    free(materials);
}

static unsigned char colorByte(float value) {
    return (unsigned char)lroundf(fminf(1.0f, fmaxf(0.0f, value)) * 255.0f);
}

// Material filenames are relative to the OBJ, including when it is in a subfolder.
static int loadMaterials(const char *objName, const char *library,
                         Material **materials, size_t *count, size_t *capacity) {
    const char *slash = strrchr(objName, '/');
    size_t directoryLength = slash ? (size_t)(slash - objName + 1) : 0;
    const char *assets = windowcAssetsDirectory();
    if (!assets) return 0;
    size_t rootLength = strlen(assets);
    size_t libraryLength = strlen(library);
    if (directoryLength > SIZE_MAX - rootLength - 2 ||
        libraryLength > SIZE_MAX - rootLength - directoryLength - 2)
        return 0;
    size_t length = rootLength + directoryLength + libraryLength + 2;
    char *path = malloc(length);
    if (!path)
        return 0;
    memcpy(path, assets, rootLength);
    path[rootLength] = '/';
    memcpy(path + rootLength + 1, objName, directoryLength);
    memcpy(path + rootLength + 1 + directoryLength, library, libraryLength + 1);
    FILE *file = fopen(path, "r");
    if (!file) {
        fprintf(stderr, "Cannot open MTL '%s': %s\n", path, strerror(errno));
        free(path);
        return 0;
    }
    char *line = NULL;
    size_t lineCapacity = 0, lineNumber = 0;
    Material *current = NULL;
    int success = 0;
    while (readObjLine(&line, &lineCapacity, file) != -1) {
        lineNumber++;
        char *cursor = line;
        char *kind = nextToken(&cursor);
        if (!kind)
            continue;
        if (strcmp(kind, "newmtl") == 0) {
            char *name = nextToken(&cursor);
            if (!name || nextToken(&cursor))
                goto done;
            Material *grown = reserve(*materials, capacity, *count + 1, sizeof(**materials));
            if (!grown)
                goto done;
            *materials = grown;
            char *copy = strdup(name);
            if (!copy)
                goto done;
            current = &grown[(*count)++];
            *current = (Material){copy, {255, 255, 255, 255}};
        } else if (strcmp(kind, "Kd") == 0) {
            float r, g, b;
            if (!current || !readFloat(nextToken(&cursor), &r) ||
                !readFloat(nextToken(&cursor), &g) ||
                !readFloat(nextToken(&cursor), &b) || nextToken(&cursor))
                goto done;
            current->color.r = colorByte(r);
            current->color.g = colorByte(g);
            current->color.b = colorByte(b);
        } else if (strcmp(kind, "d") == 0 || strcmp(kind, "Tr") == 0) {
            float alpha;
            char *value = nextToken(&cursor);
            if (value && strcmp(kind, "d") == 0 && strcmp(value, "-halo") == 0)
                value = nextToken(&cursor);
            if (!current || !readFloat(value, &alpha) || nextToken(&cursor))
                goto done;
            current->color.a = colorByte(strcmp(kind, "Tr") == 0 ? 1.0f - alpha : alpha);
        }
        // Other shading properties and texture maps are not represented by Color.
    }
    success = !ferror(file) && feof(file);
done:
    if (!success)
        fprintf(stderr, "Cannot parse MTL '%s' at line %zu\n", path, lineNumber);
    free(path);
    free(line);
    fclose(file);
    return success;
}

// UV/normal indices are checked syntactically but not stored by our engine.
static int readIndex(char *token, size_t vertexCount, size_t *index) {
    char *end;
    errno = 0;
    long value = strtol(token, &end, 10);
    if (end == token || errno == ERANGE || value == 0)
        return 0;
    if (value > 0) {
        if ((unsigned long)value > vertexCount)
            return 0;
        *index = (size_t)value - 1;
    } else {
        unsigned long distance = (unsigned long)(-(value + 1)) + 1;
        if (distance > vertexCount)
            return 0;
        *index = vertexCount - distance;
    }
    if (!*end)
        return 1;
    if (*end++ != '/')
        return 0;
    if (*end != '/') {
        char *begin = end;
        errno = 0;
        long uv = strtol(begin, &end, 10);
        if (begin == end || errno == ERANGE || uv == 0)
            return 0;
        if (!*end)
            return 1;
    }
    if (*end++ != '/')
        return 0;
    char *begin = end;
    errno = 0;
    long normal = strtol(begin, &end, 10);
    return begin != end && !*end && errno != ERANGE && normal != 0;
}

Obj *importObj(char *filedir) {
    if (!filedir || !*filedir)
        return NULL;

    // Use the packaged Windows directory or the configured macOS project path.
    const char *assets = windowcAssetsDirectory();
    if (!assets) return NULL;
    size_t assetsLength = strlen(assets);
    size_t filenameLength = strlen(filedir);
    if (filenameLength > SIZE_MAX - assetsLength - 2)
        return NULL;
    size_t pathLength = assetsLength + filenameLength + 2;
    char *path = malloc(pathLength);
    if (!path)
        return NULL;
    snprintf(path, pathLength, "%s/%s", assets, filedir);
    FILE *file = fopen(path, "r");
    if (!file)
        fprintf(stderr, "Cannot open OBJ '%s': %s\n", path, strerror(errno));
    free(path);
    if (!file)
        return NULL;

    Material *materials = NULL;
    size_t materialCount = 0, materialCapacity = 0;
    Color activeColor = {255, 255, 255, 255};
    Obj *obj = calloc(1, sizeof(*obj));
    Point *vertices = NULL;
    EdgeKey *keys = NULL;
    size_t *indices = NULL;
    char *line = NULL;
    size_t vertexCount = 0, vertexCapacity = 0, edgeCapacity = 0;
    size_t keyCapacity = 0, faceCapacity = 0, indexCapacity = 0;
    size_t lineCapacity = 0, lineNumber = 0;
    const char *error = "out of memory";
    if (!obj)
        goto failed;

    while (readObjLine(&line, &lineCapacity, file) != -1) {
        lineNumber++;
        char *cursor = line;
        char *kind = nextToken(&cursor);
        if (!kind)
            continue;
        if (strcmp(kind, "mtllib") == 0) {
            char *library = nextToken(&cursor);
            error = "missing or invalid material library";
            if (!library)
                goto failed;
            do {
                if (!loadMaterials(filedir, library, &materials, &materialCount, &materialCapacity))
                    goto failed;
            } while ((library = nextToken(&cursor)));
        } else if (strcmp(kind, "usemtl") == 0) {
            char *name = nextToken(&cursor);
            error = "invalid material name";
            if (!name || nextToken(&cursor))
                goto failed;
            activeColor = (Color){255, 255, 255, 255};
            // Later libraries override earlier definitions of the same name.
            for (size_t i = materialCount; i > 0; i--) {
                if (strcmp(materials[i - 1].name, name) == 0) {
                    activeColor = materials[i - 1].color;
                    break;
                }
            }
        } else if (strcmp(kind, "v") == 0) {
            Point point;
            error = "invalid vertex coordinates";
            if (!readFloat(nextToken(&cursor), &point.x) ||
                !readFloat(nextToken(&cursor), &point.y) ||
                !readFloat(nextToken(&cursor), &point.z))
                goto failed;
            // Optional homogeneous weight (defaults to 1).
            char *weight = nextToken(&cursor);
            if (weight) {
                float w;
                if (!readFloat(weight, &w) || w == 0 || nextToken(&cursor))
                    goto failed;
                point.x /= w;
                point.y /= w;
                point.z /= w;
                if (!isfinite(point.x) || !isfinite(point.y) || !isfinite(point.z))
                    goto failed;
            }
            error = "out of memory";
            Point *grown = reserve(vertices, &vertexCapacity, vertexCount + 1, sizeof(*vertices));
            if (!grown)
                goto failed;
            vertices = grown;
            vertices[vertexCount++] = point;
        } else if (strcmp(kind, "f") == 0) {
            size_t count = 0;
            char *token;
            while ((token = nextToken(&cursor))) {
                size_t index;
                error = "invalid or out-of-range face vertex index";
                if (!readIndex(token, vertexCount, &index))
                    goto failed;
                error = "out of memory";
                size_t *grown = reserve(indices, &indexCapacity, count + 1, sizeof(*indices));
                if (!grown)
                    goto failed;
                indices = grown;
                indices[count++] = index;
            }
            error = "invalid face size";
            if (count < 3 || count > UINT_MAX || obj->faceCount == UINT_MAX ||
                count > (SIZE_MAX - sizeof(Face)) / sizeof(int))
                goto failed;
            error = "out of memory";
            Face **grownFaces = reserve(obj->faces, &faceCapacity,
                                        (size_t)obj->faceCount + 1, sizeof(*obj->faces));
            if (!grownFaces)
                goto failed;
            obj->faces = grownFaces;
            // Matches destroyObj: freeing the face also frees its index storage.
            Face *face = malloc(sizeof(*face) + count * sizeof(int));
            if (!face)
                goto failed;
            face->edgesI = (int *)(face + 1);
            face->edgeCount = (unsigned int)count;
            face->color = activeColor;
            obj->faces[obj->faceCount++] = face;

            for (size_t i = 0; i < count; i++) {
                size_t a = indices[i], b = indices[(i + 1) % count];
                EdgeKey key = {a < b ? a : b, a < b ? b : a};
                unsigned int edge = 0;
                while (edge < obj->edgeCount &&
                       (keys[edge].a != key.a || keys[edge].b != key.b))
                    edge++;
                if (edge == obj->edgeCount) {
                    error = "too many edges";
                    if (obj->edgeCount >= INT_MAX)
                        goto failed;
                    error = "out of memory";
                    Edge **grownEdges = reserve(obj->edges, &edgeCapacity,
                                                (size_t)edge + 1, sizeof(*obj->edges));
                    if (!grownEdges)
                        goto failed;
                    obj->edges = grownEdges;
                    EdgeKey *grownKeys = reserve(keys, &keyCapacity, (size_t)edge + 1, sizeof(*keys));
                    if (!grownKeys)
                        goto failed;
                    keys = grownKeys;
                    Edge *newEdge = malloc(sizeof(*newEdge));
                    if (!newEdge)
                        goto failed;
                    *newEdge = (Edge){vertices[a], vertices[b]};
                    keys[edge] = key;
                    obj->edges[obj->edgeCount++] = newEdge;
                }
                face->edgesI[i] = (int)edge;
            }
        }
        // Groups, UVs, normals and non-polygon records are ignored.
    }
    error = "error reading file";
    if (ferror(file) || !feof(file))
        goto failed;
    error = "no polygon faces found";
    if (!obj->faceCount)
        goto failed;
    fclose(file);
    free(line);
    free(vertices);
    free(keys);
    free(indices);
    freeMaterials(materials, materialCount);
    return obj;

failed:
    fprintf(stderr, "Cannot import OBJ '%s' at line %zu: %s\n", filedir, lineNumber, error);
    fclose(file);
    free(line);
    free(vertices);
    free(keys);
    free(indices);
    freeMaterials(materials, materialCount);
    if (obj) {
        for (unsigned int i = 0; i < obj->faceCount; i++)
            free(obj->faces[i]);
        for (unsigned int i = 0; i < obj->edgeCount; i++)
            free(obj->edges[i]);
        free(obj->faces);
        free(obj->edges);
        free(obj);
    }
    return NULL;
}
