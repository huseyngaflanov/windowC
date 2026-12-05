#include "importer.h"
#include <assert.h>
#include <unistd.h>

static Obj *loadText(const char *text) {
    char path[] = WINDOWC_ASSETS_DIR "/windowc-obj-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    FILE *file = fdopen(fd, "w");
    assert(file);
    assert(fputs(text, file) >= 0);
    assert(fclose(file) == 0);
    Obj *obj = importObj(strrchr(path, '/') + 1);
    assert(unlink(path) == 0);
    return obj;
}

static void dispose(Obj *obj) {
    Obj *objects[] = {obj};
    Scene scene = {objects, 1};
    destroyObj(&scene, obj);
    assert(objects[0] == NULL);
}

static void testMaterials(void) {
    char path[] = WINDOWC_ASSETS_DIR "/windowc-mtl-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    FILE *file = fdopen(fd, "w");
    assert(file);
    fputs("newmtl red\nKd 1 0 0\nd 0.5\n"
          "newmtl blue\nKd -1 0.5 2\nTr 0.25\n", file);
    assert(fclose(file) == 0);
    char text[2048];
    snprintf(text, sizeof(text),
             "mtllib %s\nv 0 0 0\nv 1 0 0\nv 0 1 0\n"
             "f 1 2 3\nusemtl red\nf 1 2 3\nf 1 2 3\n"
             "usemtl blue\nf 1 2 3\nusemtl unknown\nf 1 2 3\n",
             strrchr(path, '/') + 1);
    Obj *obj = loadText(text);
    assert(obj && obj->faceCount == 5 && obj->edgeCount == 3);
    Color expected[] = {{255,255,255,255}, {255,0,0,128}, {255,0,0,128},
                        {0,128,255,191}, {255,255,255,255}};
    for (unsigned int i = 0; i < 5; i++) {
        Color c = obj->faces[i]->color;
        assert(c.r == expected[i].r && c.g == expected[i].g &&
               c.b == expected[i].b && c.a == expected[i].a);
    }
    dispose(obj);
    file = fopen(path, "w");
    assert(file);
    fputs("newmtl broken\nKd nan 0 0\n", file);
    assert(fclose(file) == 0);
    assert(loadText(text) == NULL);
    assert(unlink(path) == 0);
    assert(loadText(text) == NULL);
}

int main(void) {
    testMaterials();
    Obj *obj = loadText(
        "# two triangles sharing an edge\r\n"
        "v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n"
        "vt 0 0\nvn 0 0 1\nusemtl ignored\n"
        "f 1/1/1 2/1/1 3/1/1 # first\n"
        "f -4//1 -2//1 -1//1");
    assert(obj && obj->edgeCount == 5 && obj->faceCount == 2);
    assert(obj->faces[0]->edgesI[2] == obj->faces[1]->edgesI[0]);
    assert(obj->edges[0]->b.x == 1);
    moveObj(obj, (Point){1, 2, 3});
    rotateObj(obj, Y, 28.64789f);
    dispose(obj);

    obj = loadText("v 0 0 0\nv 2 0 0 2\nv 1 1 0\nv 0 1 0\n"
                   "f 1/1 2/1 3/1 4/1\n");
    assert(obj && obj->edgeCount == 4 && obj->faces[0]->edgeCount == 4);
    assert(obj->edges[0]->b.x == 1);
    assert(obj->faces[0]->edgesI[3] == 3);
    dispose(obj);

    const char *bad[] = {
        "", "v 0 0 0\n", "v nope 0 0\n", "v nan 0 0\n", "v 0 0\n",
        "v 1 2 3 0\n", "v 0 0 0\nf 1 1\n",
        "v 0 0 0\nf 0 1 1\n", "v 0 0 0\nf 1 2 1\n",
        "v 0 0 0\nf -2 1 1\n", "v 0 0 0\nf 1/ 1 1\n",
        "v 0 0 0\nf 1// 1 1\n", "v 0 0 0\nf 1/a 1 1\n",
        "v 0 0 0\nf 99999999999999999999999999999 1 1\n",
        "v 0 0 0\nf 1 1 1\nf 1 2 3\n"
    };
    for (size_t i = 0; i < sizeof(bad) / sizeof(*bad); i++)
        assert(loadText(bad[i]) == NULL);
    assert(importObj(NULL) == NULL);
    assert(importObj("windowc-missing.obj") == NULL);

    // Exercise dynamic growth and a face line longer than typical fixed buffers.
    char *large = calloc(1, 100000);
    assert(large);
    size_t used = 0;
    for (int i = 0; i < 1500; i++)
        used += (size_t)snprintf(large + used, 100000 - used, "v %d 0 0\n", i);
    used += (size_t)snprintf(large + used, 100000 - used, "f");
    for (int i = 1; i <= 1500; i++)
        used += (size_t)snprintf(large + used, 100000 - used, " %d", i);
    obj = loadText(large);
    assert(obj && obj->edgeCount == 1500 && obj->faces[0]->edgeCount == 1500);
    dispose(obj);
    free(large);
    puts("Importer tests passed.");
}
