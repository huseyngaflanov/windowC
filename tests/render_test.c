#include "engine.h"
#include <assert.h>

#define W 64
#define H 64
static const Color red = {255, 0, 0, 255}, blue = {0, 0, 255, 255};
typedef struct {
    Edge storage[8];
    Edge *edges[8];
    int indices[8];
    Face face;
    Face *faces[1];
    Obj obj;
} Mesh;

static Point at(float x, float y, float z) {
    return (Point){(x - W / 2) * z / f, -(y - H / 2) * z / f, z};
}

static void makeMesh(Mesh *mesh, Point *points, unsigned int count, Color color) {
    for (unsigned int i = 0; i < count; i++) {
        // Reverse alternating edges to exercise shared-edge orientation recovery.
        mesh->storage[i] = i % 2 ? (Edge){points[(i + 1) % count], points[i]}
                                 : (Edge){points[i], points[(i + 1) % count]};
        mesh->edges[i] = &mesh->storage[i];
        mesh->indices[i] = (int)i;
    }
    mesh->face = (Face){mesh->indices, count, color};
    mesh->faces[0] = &mesh->face;
    mesh->obj = (Obj){mesh->edges, count, mesh->faces, 1};
}

static int equal(Color a, Color b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

int main(void) {
    cameraPos = (Point){0, 0, 0}; f = 32;
    Color guarded[W * H + 2], other[W * H];
    Color *frame = guarded + 1;
    guarded[0] = guarded[W * H + 1] = (Color){1, 2, 3, 4};
    Point tilted[] = {at(8, 8, 1), at(56, 8, 8), at(32, 56, 8)};
    Point flat[] = {at(8, 8, 3), at(56, 8, 3), at(32, 56, 3)};
    Mesh a, b;
    makeMesh(&a, tilted, 3, red); makeMesh(&b, flat, 3, blue);
    Obj *objects[] = {&a.obj, &b.obj}; Scene scene = {objects, 2};
    drawFrame(&scene, frame, W, H);
    assert(equal(frame[16 * W + 16], red));
    assert(equal(frame[16 * W + 48], blue));
    objects[0] = &b.obj; objects[1] = &a.obj;
    drawFrame(&scene, other, W, H);
    assert(memcmp(frame, other, sizeof(other)) == 0);
    // A later frame must not retain depths from the previous frame.
    scene.objCount = 1;
    drawFrame(&scene, frame, W, H);
    assert(equal(frame[16 * W + 16], blue));

    Point concave[] = {at(8,8,2), at(56,8,2), at(56,24,2),
                       at(24,24,2), at(24,56,2), at(8,56,2)};
    makeMesh(&a, concave, 6, red); objects[0] = &a.obj;
    drawFrame(&scene, frame, W, H);
    assert(equal(frame[16 * W + 40], red));
    assert(equal(frame[40 * W + 16], red));
    assert(frame[40 * W + 40].a == 0);
    Point reverse[6];
    for (int i = 0; i < 6; i++) reverse[i] = concave[5 - i];
    makeMesh(&a, reverse, 6, red);
    drawFrame(&scene, other, W, H);
    assert(memcmp(frame, other, sizeof(other)) == 0);

    Point crossing[] = {{-0.5f,-0.5f,1}, {0.5f,-0.5f,1}, {0,0.5f,-0.5f}};
    makeMesh(&a, crossing, 3, red);
    drawFrame(&scene, frame, W, H);
    size_t lit = 0;
    for (int i = 0; i < W * H; i++) lit += frame[i].a != 0;
    assert(lit > 0);
    // Entirely behind the near plane: no visible pixels.
    for (int i = 0; i < 3; i++) crossing[i].z = -1;
    makeMesh(&a, crossing, 3, red);
    drawFrame(&scene, frame, W, H);
    for (int i = 0; i < W * H; i++) assert(frame[i].a == 0);

    Point offscreen[] = {at(-10000,-10000,1), at(10000,-10000,1), at(32,10000,1)};
    makeMesh(&a, offscreen, 3, red);
    drawFrame(&scene, frame, W, H);
    for (int i = 0; i < W * H; i++) assert(equal(frame[i], red));
    Point degenerate[] = {at(8,8,1), at(16,16,1), at(24,24,1)};
    makeMesh(&a, degenerate, 3, red);
    drawFrame(&scene, frame, W, H);
    for (int i = 0; i < W * H; i++) assert(frame[i].a == 0);
    assert(equal(guarded[0], (Color){1,2,3,4}));
    assert(equal(guarded[W * H + 1], (Color){1,2,3,4}));
    puts("Depth order, perspective interpolation, clipping, concave polygons, winding, bounds and reset passed.");
}
