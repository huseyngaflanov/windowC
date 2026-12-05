//
// Created by Huseyn Gaflanov on 30.11.26.
//

#include "engine.h"
#include <stdint.h>
#include <limits.h>

Color pixels[WINDOW_HEIGHT][WINDOW_WIDTH];
Color skyColor = {130, 200, 229, 255};
static FrameRenderer frameRenderer;

void setFrameRenderer(FrameRenderer renderer) { frameRenderer = renderer; }

Point cameraPos = (Point){ 0, 0, -5 };
float f = (float)WINDOW_WIDTH / 2;

void setPixel(unsigned short int x, unsigned short int y, Color color) {
    if (x < WINDOW_WIDTH && y < WINDOW_HEIGHT) pixels[y][x] = color;
}

void drawLine(Pixel p1, Pixel p2, Color color) {
    if (p1.x == p2.x && p1.y == p2.y) {
        setPixel(p1.x, p1.y, color);
        return;
    }
    int dx = p2.x - p1.x;
    int dy = p2.y - p1.y;

    int ld = abs(dy) > abs(dx) ? abs(dy) : abs(dx);

    float xIncrement = (float)dx / (float)ld;
    float yIncrement = (float)dy / (float)ld;

    for (int i = 0; i <= ld; i++) {
        setPixel(
            (unsigned short int)roundf(p1.x + xIncrement * i),
            (unsigned short int)roundf(p1.y + yIncrement * i),
            color
        );
    }
}

// Printable ASCII (32..126), five columns by seven rows.
static const unsigned char textFont[95][7] = {
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, /* ASCII 32 */
    {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}, /* ASCII 33 */
    {0x0a, 0x0a, 0x0a, 0x00, 0x00, 0x00, 0x00}, /* ASCII 34 */
    {0x0a, 0x0a, 0x1f, 0x0a, 0x1f, 0x0a, 0x0a}, /* ASCII 35 */
    {0x04, 0x0f, 0x14, 0x0e, 0x05, 0x1e, 0x04}, /* ASCII 36 */
    {0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13}, /* ASCII 37 */
    {0x0c, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0d}, /* ASCII 38 */
    {0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}, /* ASCII 39 */
    {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}, /* ASCII 40 */
    {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}, /* ASCII 41 */
    {0x00, 0x04, 0x15, 0x0e, 0x15, 0x04, 0x00}, /* ASCII 42 */
    {0x00, 0x04, 0x04, 0x1f, 0x04, 0x04, 0x00}, /* ASCII 43 */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x08}, /* ASCII 44 */
    {0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00}, /* ASCII 45 */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04}, /* ASCII 46 */
    {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}, /* ASCII 47 */
    {0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e}, /* ASCII 48 */
    {0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e}, /* ASCII 49 */
    {0x0e, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1f}, /* ASCII 50 */
    {0x1e, 0x01, 0x01, 0x0e, 0x01, 0x01, 0x1e}, /* ASCII 51 */
    {0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02}, /* ASCII 52 */
    {0x1f, 0x10, 0x10, 0x1e, 0x01, 0x01, 0x1e}, /* ASCII 53 */
    {0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e}, /* ASCII 54 */
    {0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}, /* ASCII 55 */
    {0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e}, /* ASCII 56 */
    {0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c}, /* ASCII 57 */
    {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00}, /* ASCII 58 */
    {0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x08}, /* ASCII 59 */
    {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}, /* ASCII 60 */
    {0x00, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x00}, /* ASCII 61 */
    {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}, /* ASCII 62 */
    {0x0e, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}, /* ASCII 63 */
    {0x0e, 0x11, 0x17, 0x15, 0x17, 0x10, 0x0e}, /* ASCII 64 */
    {0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11}, /* ASCII 65 */
    {0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e}, /* ASCII 66 */
    {0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e}, /* ASCII 67 */
    {0x1e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1e}, /* ASCII 68 */
    {0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f}, /* ASCII 69 */
    {0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10}, /* ASCII 70 */
    {0x0e, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0f}, /* ASCII 71 */
    {0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11}, /* ASCII 72 */
    {0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e}, /* ASCII 73 */
    {0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0c}, /* ASCII 74 */
    {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}, /* ASCII 75 */
    {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f}, /* ASCII 76 */
    {0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11}, /* ASCII 77 */
    {0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}, /* ASCII 78 */
    {0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e}, /* ASCII 79 */
    {0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10}, /* ASCII 80 */
    {0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d}, /* ASCII 81 */
    {0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11}, /* ASCII 82 */
    {0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e}, /* ASCII 83 */
    {0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, /* ASCII 84 */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e}, /* ASCII 85 */
    {0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04}, /* ASCII 86 */
    {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0a}, /* ASCII 87 */
    {0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11}, /* ASCII 88 */
    {0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04}, /* ASCII 89 */
    {0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f}, /* ASCII 90 */
    {0x0e, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0e}, /* ASCII 91 */
    {0x10, 0x08, 0x08, 0x04, 0x02, 0x02, 0x01}, /* ASCII 92 */
    {0x0e, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0e}, /* ASCII 93 */
    {0x04, 0x0a, 0x11, 0x00, 0x00, 0x00, 0x00}, /* ASCII 94 */
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f}, /* ASCII 95 */
    {0x08, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00}, /* ASCII 96 */
    {0x00, 0x00, 0x0e, 0x01, 0x0f, 0x11, 0x0f}, /* ASCII 97 */
    {0x10, 0x10, 0x1e, 0x11, 0x11, 0x11, 0x1e}, /* ASCII 98 */
    {0x00, 0x00, 0x0e, 0x11, 0x10, 0x11, 0x0e}, /* ASCII 99 */
    {0x01, 0x01, 0x0f, 0x11, 0x11, 0x11, 0x0f}, /* ASCII 100 */
    {0x00, 0x00, 0x0e, 0x11, 0x1f, 0x10, 0x0e}, /* ASCII 101 */
    {0x06, 0x09, 0x08, 0x1c, 0x08, 0x08, 0x08}, /* ASCII 102 */
    {0x00, 0x0f, 0x11, 0x11, 0x0f, 0x01, 0x0e}, /* ASCII 103 */
    {0x10, 0x10, 0x1e, 0x11, 0x11, 0x11, 0x11}, /* ASCII 104 */
    {0x04, 0x00, 0x0c, 0x04, 0x04, 0x04, 0x0e}, /* ASCII 105 */
    {0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0c}, /* ASCII 106 */
    {0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12}, /* ASCII 107 */
    {0x0c, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e}, /* ASCII 108 */
    {0x00, 0x00, 0x1a, 0x15, 0x15, 0x15, 0x15}, /* ASCII 109 */
    {0x00, 0x00, 0x1e, 0x11, 0x11, 0x11, 0x11}, /* ASCII 110 */
    {0x00, 0x00, 0x0e, 0x11, 0x11, 0x11, 0x0e}, /* ASCII 111 */
    {0x00, 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10}, /* ASCII 112 */
    {0x00, 0x0f, 0x11, 0x11, 0x0f, 0x01, 0x01}, /* ASCII 113 */
    {0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10}, /* ASCII 114 */
    {0x00, 0x00, 0x0f, 0x10, 0x0e, 0x01, 0x1e}, /* ASCII 115 */
    {0x08, 0x08, 0x1c, 0x08, 0x08, 0x09, 0x06}, /* ASCII 116 */
    {0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0d}, /* ASCII 117 */
    {0x00, 0x00, 0x11, 0x11, 0x11, 0x0a, 0x04}, /* ASCII 118 */
    {0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0a}, /* ASCII 119 */
    {0x00, 0x00, 0x11, 0x0a, 0x04, 0x0a, 0x11}, /* ASCII 120 */
    {0x00, 0x11, 0x11, 0x11, 0x0f, 0x01, 0x0e}, /* ASCII 121 */
    {0x00, 0x00, 0x1f, 0x02, 0x04, 0x08, 0x1f}, /* ASCII 122 */
    {0x02, 0x04, 0x04, 0x08, 0x04, 0x04, 0x02}, /* ASCII 123 */
    {0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}, /* ASCII 124 */
    {0x08, 0x04, 0x04, 0x02, 0x04, 0x04, 0x08}, /* ASCII 125 */
    {0x00, 0x00, 0x09, 0x16, 0x00, 0x00, 0x00}, /* ASCII 126 */
};

PixelGroup strToPixels(char* src, Pixel pos, float scale) {
    PixelGroup result = {0};
    if (!src || !isfinite(scale) || scale <= 0 ||
        pos.x >= WINDOW_WIDTH || pos.y >= WINDOW_HEIGHT)
        return result;

    size_t capacity = 0;
    const double width = fmin(WINDOW_WIDTH, (double)USHRT_MAX + 1);
    const double height = fmin(WINDOW_HEIGHT, (double)USHRT_MAX + 1);
    double column = 0, line = 0;
    for (const unsigned char *text = (const unsigned char *)src; *text; text++) {
        unsigned char ch = *text;
        if (ch == '\n') { column = 0; line++; continue; }
        if (ch == '\r') { column = 0; continue; }
        if (ch == '\t') { column = (floor(column / 4) + 1) * 4; continue; }
        double originX = pos.x + column * 6.0 * scale;
        double originY = pos.y + line * 8.0 * scale;
        column++;
        if (originY >= height) break;
        if (originX >= width || ch == ' ') continue;
        if (ch < 32 || ch > 126) ch = '?';
        const unsigned char *glyph = textFont[ch - 32];
        for (unsigned int row = 0; row < 7; row++) {
            for (unsigned int col = 0; col < 5; col++) {
                if (!(glyph[row] & (1u << (4 - col)))) continue;
                // Sample at pixel centers. Adjacent scaled cells never overlap.
                double left = fmax(0, ceil(originX + col * (double)scale - 0.5));
                double right = fmin(width, ceil(originX + (col + 1) * (double)scale - 0.5));
                double top = fmax(0, ceil(originY + row * (double)scale - 0.5));
                double bottom = fmin(height, ceil(originY + (row + 1) * (double)scale - 0.5));
                if (left >= right || top >= bottom) continue;
                size_t x0 = (size_t)left, x1 = (size_t)right;
                size_t y0 = (size_t)top, y1 = (size_t)bottom;
                size_t added = (x1 - x0) * (y1 - y0);
                size_t limit = SIZE_MAX / sizeof(Pixel);
                if (limit > UINT_MAX) limit = UINT_MAX;
                if (added > limit - result.pixelCount) goto failed;
                size_t needed = result.pixelCount + added;
                if (needed > capacity) {
                    size_t grown = capacity ? capacity : 256;
                    if (grown > limit) grown = limit;
                    while (grown < needed)
                        grown = grown > limit / 2 ? limit : grown * 2;
                    Pixel *resized = realloc(result.pixels, grown * sizeof(*resized));
                    if (!resized) goto failed;
                    result.pixels = resized;
                    capacity = grown;
                }
                for (size_t y = y0; y < y1; y++)
                    for (size_t x = x0; x < x1; x++)
                        result.pixels[result.pixelCount++] = (Pixel){(unsigned short)x, (unsigned short)y};
            }
        }
    }
    return result;
failed:
    free(result.pixels);
    return (PixelGroup){0};
}

void setPixelGroup(PixelGroup pixelGroup, Color color) {
    for (unsigned int i = 0; i < pixelGroup.pixelCount; i++) {
        setPixel(pixelGroup.pixels[i].x, pixelGroup.pixels[i].y, color);
    }
}

Pixel virtualize(Point vertex) {
    float x = vertex.x - cameraPos.x;
    float y = vertex.y - cameraPos.y;
    float z = vertex.z - cameraPos.z;

    if (z <= 0.01f)
        return (Pixel){-1, -1};

    return (Pixel){
        (x * f) / z + WINDOW_WIDTH / 2,
        -(y * f) / z + WINDOW_HEIGHT / 2
    };
}

void moveObj(Obj* objP, Point vec) {
    for (int i = 0; i < objP->edgeCount; i++) {
        objP->edges[i]->a.x += vec.x;
        objP->edges[i]->a.y += vec.y;
        objP->edges[i]->a.z += vec.z;

        objP->edges[i]->b.x += vec.x;
        objP->edges[i]->b.y += vec.y;
        objP->edges[i]->b.z += vec.z;
    }
}

void moveGroup(Group* groupP, Point vec) {
    if (!groupP) return;
    for (int objPI = 0; objPI < groupP->objCount; objPI++) {
        if (groupP->objects[objPI] == NULL) continue;
        moveObj(groupP->objects[objPI], vec);
    }
}

static bool objectBounds(const Obj *obj, Point *min, Point *max) {
    if (!obj || !obj->edges || obj->edgeCount == 0)
        return false;

    for (unsigned int i = 0; i < obj->edgeCount; i++) {
        const Edge *edge = obj->edges[i];
        if (!edge)
            return false;
        Point endpoints[2] = {edge->a, edge->b};
        for (unsigned int j = 0; j < 2; j++) {
            Point p = endpoints[j];
            if (!isfinite(p.x) || !isfinite(p.y) || !isfinite(p.z))
                return false;
            if (i == 0 && j == 0) {
                *min = *max = p;
            } else {
                min->x = fminf(min->x, p.x);
                min->y = fminf(min->y, p.y);
                min->z = fminf(min->z, p.z);
                max->x = fmaxf(max->x, p.x);
                max->y = fmaxf(max->y, p.y);
                max->z = fmaxf(max->z, p.z);
            }
        }
    }
    return true;
}

bool isColliding(const Obj *a, const Obj *b) {
    Point minA, maxA, minB, maxB;
    if (!objectBounds(a, &minA, &maxA) || !objectBounds(b, &minB, &maxB))
        return false;

    return minA.x <= maxB.x && maxA.x >= minB.x &&
           minA.y <= maxB.y && maxA.y >= minB.y &&
           minA.z <= maxB.z && maxA.z >= minB.z;
}

Point geoCenterObj(Obj obj) {
    Point sum = {0, 0, 0};

    if (obj.edgeCount == 0)
        return sum;

    for (unsigned int i = 0; i < obj.edgeCount; i++) {
        sum.x += obj.edges[i]->a.x + obj.edges[i]->b.x;
        sum.y += obj.edges[i]->a.y + obj.edges[i]->b.y;
        sum.z += obj.edges[i]->a.z + obj.edges[i]->b.z;
    }

    return (Point){
        sum.x / (obj.edgeCount * 2),
        sum.y / (obj.edgeCount * 2),
        sum.z / (obj.edgeCount * 2)
    };
}

void scaleObj(Obj* objP, float scale) {
    if (!objP || !objP->edges || objP->edgeCount == 0 ||
        !isfinite(scale) || scale == 1.0f)
        return;
    for (unsigned int i = 0; i < objP->edgeCount; i++)
        if (!objP->edges[i])
            return;

    Point center = geoCenterObj(*objP);
    for (unsigned int i = 0; i < objP->edgeCount; i++) {
        Edge *edge = objP->edges[i];
        edge->a = (Point){
            center.x + (edge->a.x - center.x) * scale,
            center.y + (edge->a.y - center.y) * scale,
            center.z + (edge->a.z - center.z) * scale
        };
        edge->b = (Point){
            center.x + (edge->b.x - center.x) * scale,
            center.y + (edge->b.y - center.y) * scale,
            center.z + (edge->b.z - center.z) * scale
        };
    }
}

void rotateObj(Obj* objP, enum Axis axis, float angleDegrees) {
    if (!objP || !isfinite(angleDegrees))
        return;
    Point center = geoCenterObj(*objP);

    // The public API takes degrees; C trigonometric functions take radians.
    double radians = remainder((double)angleDegrees, 360.0) *
                     (3.14159265358979323846 / 180.0);
    float c = (float)cos(radians);
    float s = (float)sin(radians);

    for (int edgeI = 0; edgeI < objP->edgeCount; edgeI++) {
        Point gZeroDeltaA = (Point){
            objP->edges[edgeI]->a.x - center.x,
            objP->edges[edgeI]->a.y - center.y,
            objP->edges[edgeI]->a.z - center.z
        };
        Point gZeroDeltaB = (Point){
            objP->edges[edgeI]->b.x - center.x,
            objP->edges[edgeI]->b.y - center.y,
            objP->edges[edgeI]->b.z - center.z,
        };

        Point zeroRotatedVertexA;
        Point zeroRotatedVertexB;

        switch (axis) {
            case X:
                zeroRotatedVertexA = (Point){
                    gZeroDeltaA.x,
                    gZeroDeltaA.y * c - gZeroDeltaA.z * s,
                    gZeroDeltaA.y * s + gZeroDeltaA.z * c
                };

                zeroRotatedVertexB = (Point){
                    gZeroDeltaB.x,
                    gZeroDeltaB.y * c - gZeroDeltaB.z * s,
                    gZeroDeltaB.y * s + gZeroDeltaB.z * c
                };
                break;
            case Y:
                zeroRotatedVertexA = (Point){
                    gZeroDeltaA.x * c + gZeroDeltaA.z * s,
                    gZeroDeltaA.y,
                    -gZeroDeltaA.x * s + gZeroDeltaA.z * c
                };

                zeroRotatedVertexB = (Point){
                    gZeroDeltaB.x * c + gZeroDeltaB.z * s,
                    gZeroDeltaB.y,
                    -gZeroDeltaB.x * s + gZeroDeltaB.z * c
                };
                break;
            case Z:
                zeroRotatedVertexA = (Point){
                    gZeroDeltaA.x * c - gZeroDeltaA.y * s,
                    gZeroDeltaA.x * s + gZeroDeltaA.y * c,
                    gZeroDeltaA.z
                  };
                zeroRotatedVertexB = (Point){
                    gZeroDeltaB.x * c - gZeroDeltaB.y * s,
                    gZeroDeltaB.x * s + gZeroDeltaB.y * c,
                    gZeroDeltaB.z
                  };
                break;
            default:
                return;
        }

        objP->edges[edgeI]->a = (Point){
            zeroRotatedVertexA.x + center.x,
            zeroRotatedVertexA.y + center.y,
            zeroRotatedVertexA.z + center.z
        };

        objP->edges[edgeI]->b = (Point){
            zeroRotatedVertexB.x + center.x,
            zeroRotatedVertexB.y + center.y,
            zeroRotatedVertexB.z + center.z
        };
    }
}

void rotateObjsInGroup(Group* groupP, enum Axis axis, float angleDegrees) {
    if (!groupP) return;
    for (unsigned int objI = 0; objI < groupP->objCount; objI++) {
        if (groupP->objects[objI] == NULL) continue;
        rotateObj(groupP->objects[objI], axis, angleDegrees);
    }
}

Obj* newObj(Edge** edges, unsigned int edgeCount, Face** faces, unsigned int faceCount) {
    Obj *objP = malloc(sizeof(Obj) + edgeCount * sizeof(Edge*) + faceCount * sizeof(Face*));

    if (!objP)
        return NULL;

    if (edgeCount == 0)
        return NULL;

    *objP = (Obj){
        .edges = edges,
        .edgeCount = edgeCount,
        .faces = faces,
        .faceCount = faceCount
    };

    return objP;
}

Scene *newScene(unsigned int initialCapacity) {
    size_t capacity = initialCapacity;
    if (capacity > SIZE_MAX / sizeof(Obj *))
        return NULL;
    Scene *sceneP = calloc(1, sizeof(*sceneP));
    if (!sceneP)
        return NULL;
    if (capacity) {
        sceneP->objects = calloc(capacity, sizeof(*sceneP->objects));
        if (!sceneP->objects) {
            free(sceneP);
            return NULL;
        }
    }
    sceneP->capacity = initialCapacity;
    return sceneP;
}

Group* newGroup(void) {
    Group *groupP = calloc(1, sizeof(*groupP));
    if (!groupP)
        return NULL;
    groupP->objects = calloc(MAX_DEFAULT, sizeof(*groupP->objects));
    if (!groupP->objects) {
        free(groupP);
        return NULL;
    }
    groupP->capacity = MAX_DEFAULT;
    return groupP;
}

void freeGroup(Group *groupP) {
    if (!groupP)
        return;
    free(groupP->objects);
    free(groupP);
}

bool addObj(Scene* sceneP, Obj* objP) {
    if (!sceneP || !objP || sceneP->objCount > sceneP->capacity ||
        (sceneP->capacity && !sceneP->objects))
        return false;
    if (sceneP->objCount == sceneP->capacity) {
        size_t maxCapacity = SIZE_MAX / sizeof(*sceneP->objects);
        if (maxCapacity > UINT_MAX)
            maxCapacity = UINT_MAX;
        if (sceneP->capacity >= maxCapacity)
            return false;
        size_t capacity = sceneP->capacity ? sceneP->capacity : MAX_DEFAULT;
        if (sceneP->capacity)
            capacity = capacity > maxCapacity / 2 ? maxCapacity : capacity * 2;
        if (capacity > maxCapacity)
            capacity = maxCapacity;
        Obj **resized = realloc(sceneP->objects, capacity * sizeof(*resized));
        if (!resized)
            return false;
        sceneP->objects = resized;
        sceneP->capacity = (unsigned int)capacity;
    }
    sceneP->objects[sceneP->objCount++] = objP;
    return true;
}

bool addObjToGroup(Group* groupP, Obj* objP) {
    if (!groupP || !objP)
        return false;
    if (groupP->objCount == groupP->capacity) {
        if (groupP->capacity > UINT_MAX - MAX_DEFAULT)
            return false;
        size_t capacity = (size_t)groupP->capacity + MAX_DEFAULT;
        if (capacity > SIZE_MAX / sizeof(*groupP->objects))
            return false;
        Obj **resized = realloc(groupP->objects, capacity * sizeof(*resized));
        if (!resized)
            return false;
        groupP->objects = resized;
        groupP->capacity = (unsigned int)capacity;
    }
    groupP->objects[groupP->objCount++] = objP;
    return true;
}

#define NEAR_PLANE 0.01f

static bool samePoint(Point a, Point b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Face edges are in boundary order, but shared edges may point either way.
static bool faceVertices(const Obj *obj, const Face *face, Point *vertices) {
    for (unsigned int i = 0; i < face->edgeCount; i++) {
        int index = face->edgesI[i];
        if (index < 0 || (unsigned int)index >= obj->edgeCount || !obj->edges[index])
            return false;
    }
    Edge first = *obj->edges[face->edgesI[0]];
    for (int reverse = 0; reverse < 2; reverse++) {
        vertices[0] = reverse ? first.b : first.a;
        Point end = reverse ? first.a : first.b;
        bool connected = true;
        for (unsigned int i = 1; i < face->edgeCount; i++) {
            vertices[i] = end;
            Edge edge = *obj->edges[face->edgesI[i]];
            if (samePoint(end, edge.a)) end = edge.b;
            else if (samePoint(end, edge.b)) end = edge.a;
            else { connected = false; break; }
        }
        if (connected && samePoint(end, vertices[0]))
            return true;
    }
    return false;
}

static double edgeFunction(ProjectedVertex a, ProjectedVertex b, double x, double y) {
    return ((double)b.x - a.x) * (y - a.y) - ((double)b.y - a.y) * (x - a.x);
}

// Assign shared boundary pixels to exactly one triangle (top-left rule).
static bool covered(double edge, ProjectedVertex a, ProjectedVertex b) {
    return edge > 0 || (edge == 0 && (b.y < a.y || (b.y == a.y && b.x > a.x)));
}

static void rasterTriangle(ProjectedVertex a, ProjectedVertex b, ProjectedVertex c,
                           Color color, Color *frame, float *depth,
                           unsigned int width, unsigned int height) {
    if (!isfinite(a.x) || !isfinite(a.y) || !isfinite(b.x) || !isfinite(b.y) ||
        !isfinite(c.x) || !isfinite(c.y)) return;
    double area = edgeFunction(a, b, c.x, c.y);
    if (area == 0) return;
    if (area < 0) {
        ProjectedVertex temp = b; b = c; c = temp;
        area = -area;
    }
    // Clamp in floating point before any integer conversion.
    double minX = fmax(0, ceil(fmin(a.x, fmin(b.x, c.x)) - 0.5));
    double maxX = fmin((double)width - 1, floor(fmax(a.x, fmax(b.x, c.x)) - 0.5));
    double minY = fmax(0, ceil(fmin(a.y, fmin(b.y, c.y)) - 0.5));
    double maxY = fmin((double)height - 1, floor(fmax(a.y, fmax(b.y, c.y)) - 0.5));
    if (minX > maxX || minY > maxY) return;
    for (unsigned int y = (unsigned int)minY; y <= (unsigned int)maxY; y++) {
        for (unsigned int x = (unsigned int)minX; x <= (unsigned int)maxX; x++) {
            double e0 = edgeFunction(b, c, x + 0.5, y + 0.5);
            double e1 = edgeFunction(c, a, x + 0.5, y + 0.5);
            double e2 = edgeFunction(a, b, x + 0.5, y + 0.5);
            if (!covered(e0, b, c) || !covered(e1, c, a) || !covered(e2, a, b)) continue;
            float invZ = (float)((e0 * a.invZ + e1 * b.invZ + e2 * c.invZ) / area);
            size_t index = (size_t)y * width + x;
            if (invZ > depth[index]) {
                depth[index] = invZ;
                frame[index] = color;
            }
        }
    }
}

static Point nearIntersection(Point a, Point b) {
    // Always interpolate from the nearer-z endpoint for consistent shared edges.
    if (a.z > b.z) { Point temp = a; a = b; b = temp; }
    double t = ((double)NEAR_PLANE - a.z) / ((double)b.z - a.z);
    return (Point){(float)(a.x + t * ((double)b.x - a.x)),
                   (float)(a.y + t * ((double)b.y - a.y)), NEAR_PLANE};
}

static void drawTriangle(Point a, Point b, Point c, Color color, Color *frame,
                         float *depth, unsigned int width, unsigned int height) {
    Point input[3] = {a, b, c}, clipped[4];
    for (int i = 0; i < 3; i++) {
        input[i].x -= cameraPos.x;
        input[i].y -= cameraPos.y;
        input[i].z -= cameraPos.z;
        if (!isfinite(input[i].x) || !isfinite(input[i].y) || !isfinite(input[i].z)) return;
    }
    // Sutherland-Hodgman clipping of a triangle against z >= NEAR_PLANE.
    unsigned int count = 0;
    Point previous = input[2];
    for (int i = 0; i < 3; i++) {
        Point current = input[i];
        bool inside = current.z >= NEAR_PLANE;
        if (inside != (previous.z >= NEAR_PLANE))
            clipped[count++] = nearIntersection(previous, current);
        if (inside) clipped[count++] = current;
        previous = current;
    }
    ProjectedVertex projected[4];
    for (unsigned int i = 0; i < count; i++) {
        float invZ = 1.0f / clipped[i].z;
        projected[i] = (ProjectedVertex){
            (float)((double)clipped[i].x * f * invZ + width * 0.5),
            (float)(-(double)clipped[i].y * f * invZ + height * 0.5), invZ};
    }
    for (unsigned int i = 1; i + 1 < count; i++)
        rasterTriangle(projected[0], projected[i], projected[i + 1], color, frame, depth, width, height);
}

static double polygonCross(Point a, Point b, Point c, int dropAxis) {
    double ax = dropAxis == 0 ? a.y : a.x, ay = dropAxis == 2 ? a.y : a.z;
    double bx = dropAxis == 0 ? b.y : b.x, by = dropAxis == 2 ? b.y : b.z;
    double cx = dropAxis == 0 ? c.y : c.x, cy = dropAxis == 2 ? c.y : c.z;
    return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
}

// Ear clipping supports simple planar concave polygons as well as triangles/quads.
static void drawPolygon(Point *points, unsigned int count, Color color,
                        TriangleVisitor visitor, void *context) {
    if (count == 3) {
        visitor(points[0], points[1], points[2], color, context);
        return;
    }
    double nx = 0, ny = 0, nz = 0;
    for (unsigned int i = 0; i < count; i++) {
        Point a = points[i], b = points[(i + 1) % count];
        nx += ((double)a.y - b.y) * ((double)a.z + b.z);
        ny += ((double)a.z - b.z) * ((double)a.x + b.x);
        nz += ((double)a.x - b.x) * ((double)a.y + b.y);
    }
    int axis = fabs(nx) > fabs(ny) ? 0 : 1;
    if (fabs(nz) > (axis == 0 ? fabs(nx) : fabs(ny))) axis = 2;
    double area = 0;
    for (unsigned int i = 1; i + 1 < count; i++)
        area += polygonCross(points[0], points[i], points[i + 1], axis);
    if (!isfinite(area) || area == 0) return;
    double sign = area > 0 ? 1 : -1;
    while (count > 3) {
        bool removed = false;
        for (unsigned int i = 0; i < count; i++) {
            unsigned int prev = (i + count - 1) % count, next = (i + 1) % count;
            double turn = sign * polygonCross(points[prev], points[i], points[next], axis);
            if (turn < 0) continue;
            bool contains = false;
            for (unsigned int j = 0; turn > 0 && j < count; j++) {
                if (j == prev || j == i || j == next) continue;
                if (sign * polygonCross(points[prev], points[i], points[j], axis) >= 0 &&
                    sign * polygonCross(points[i], points[next], points[j], axis) >= 0 &&
                    sign * polygonCross(points[next], points[prev], points[j], axis) >= 0) {
                    contains = true; break;
                }
            }
            if (contains) continue;
            if (turn > 0)
                visitor(points[prev], points[i], points[next], color, context);
            memmove(points + i, points + i + 1, (count - i - 1) * sizeof(*points));
            count--;
            removed = true;
            break;
        }
        if (!removed) return; // Degenerate or self-intersecting boundary.
    }
    visitor(points[0], points[1], points[2], color, context);
}

bool visitSceneTriangles(const Scene *sceneP, TriangleVisitor visitor, void *context) {
    if (!visitor) return false;
    if (!sceneP || !sceneP->objects) return true;
    for (unsigned int oi = 0; oi < sceneP->objCount; oi++) {
        Obj *obj = sceneP->objects[oi];
        if (!obj || !obj->faces || !obj->edges) continue;
        for (unsigned int fi = 0; fi < obj->faceCount; fi++) {
            Face *face = obj->faces[fi];
            if (!face || !face->edgesI || face->edgeCount < 3) continue;
            // Most imported geometry is triangular: avoid allocating per triangle.
            Point local[4];
            size_t size = face->edgeCount;
            if (size > SIZE_MAX / sizeof(Point)) return false;
            Point *points = size <= 4 ? local : malloc(size * sizeof(*points));
            if (!points) return false;
            if (faceVertices(obj, face, points))
                drawPolygon(points, face->edgeCount, face->color, visitor, context);
            if (points != local) free(points);
        }
    }
    return true;
}

typedef struct {
    Color *frame;
    float *depth;
    unsigned int width, height;
} SoftwareFrame;

static void softwareTriangle(Point a, Point b, Point c, Color color, void *context) {
    SoftwareFrame *target = context;
    drawTriangle(a, b, c, color, target->frame, target->depth, target->width, target->height);
}

void drawFrame(Scene *sceneP, Color *frame, unsigned int frameWidth, unsigned int frameHeight) {
    if (!frame || !frameWidth || !frameHeight || frameWidth > INT_MAX || frameHeight > INT_MAX ||
        (size_t)frameWidth > SIZE_MAX / frameHeight) return;
    size_t count = (size_t)frameWidth * frameHeight;
    if (count > SIZE_MAX / sizeof(Color) || count > SIZE_MAX / sizeof(float)) return;
    if (frameRenderer) {
        frameRenderer(sceneP, frame, frameWidth, frameHeight);
        return;
    }
    for (size_t i = 0; i < count; i++) frame[i] = skyColor;
    if (!sceneP || !sceneP->objects) return;
    float *depth = calloc(count, sizeof(*depth));
    if (!depth) return;
    SoftwareFrame target = {frame, depth, frameWidth, frameHeight};
    visitSceneTriangles(sceneP, softwareTriangle, &target);
    free(depth);
}

void destroyObj(Scene* sceneP, Obj *objP) {
    if (!objP)
        return;

    for (int fi = 0; fi < objP->faceCount; fi++) {
        if (!objP->faces[fi]) continue;
        free(objP->faces[fi]);
    }
    free(objP->faces);

    for (int ei = 0; ei < objP->edgeCount; ei++) {
        if (!objP->edges[ei]) continue;
        free(objP->edges[ei]);
    }
    free(objP->edges);

    free(objP);

    for (int oi = 0; oi < sceneP->objCount; oi++) {
        if (sceneP->objects[oi] == objP) sceneP->objects[oi] = NULL;
    }
}

void freeScene(Scene* sceneP) {
    if (!sceneP)
        return;
    for (unsigned int i = 0; i < sceneP->objCount; i++)
        destroyObj(sceneP, sceneP->objects[i]);
    free(sceneP->objects);
    *sceneP = (Scene){0};
}
