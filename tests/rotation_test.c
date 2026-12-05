#include "engine.h"
#include <assert.h>

static void closePoint(Point a, Point b) {
    assert(fabsf(a.x - b.x) < 0.00001f);
    assert(fabsf(a.y - b.y) < 0.00001f);
    assert(fabsf(a.z - b.z) < 0.00001f);
}

int main(void) {
    // Nonzero center verifies that rotation does not orbit the world origin.
    const Point center = {10, -3, 7};
    const Edge original = {{11, -1, 10}, {9, -5, 4}};
    Edge edge = original;
    Edge *edges[] = {&edge};
    Obj obj = {.edges = edges, .edgeCount = 1};
    Point expected90[] = {{11, -6, 9}, {13, -1, 6}, {8, -2, 10}};
    Point expected180[] = {{11, -5, 4}, {9, -1, 4}, {9, -5, 10}};
    for (enum Axis axis = X; axis <= Z; axis++) {
        edge = original;
        rotateObj(&obj, axis, 90);
        closePoint(edge.a, expected90[axis]);
        rotateObj(&obj, axis, -90);
        closePoint(edge.a, original.a);
        closePoint(edge.b, original.b);
        rotateObj(&obj, axis, 180);
        closePoint(edge.a, expected180[axis]);
        closePoint((Point){(edge.a.x+edge.b.x)/2, (edge.a.y+edge.b.y)/2,
                           (edge.a.z+edge.b.z)/2}, center);
        rotateObj(&obj, axis, 180);
        closePoint(edge.a, original.a);
        closePoint(edge.b, original.b);
        rotateObj(&obj, axis, 360);
        closePoint(edge.a, original.a);
        rotateObj(&obj, axis, 540);
        closePoint(edge.a, expected180[axis]);
    }
    puts("Degree rotations on X/Y/Z and translated rotation centers passed.");
}
