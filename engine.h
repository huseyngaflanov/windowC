//
// Created by Huseyn Gaflanov on 30.11.26.
//

#ifndef WINDOWC_ENGINE_H
#define WINDOWC_ENGINE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>
#include <math.h>
#include <stdbool.h>
#include <time.h>

#define WINDOW_WIDTH 1000
#define WINDOW_HEIGHT 800
#define FPS 60
#define MAX_DEFAULT 10

typedef struct {
    unsigned char r, g, b, a;
} Color;

typedef struct {
    unsigned short int x, y;
} Pixel;

typedef struct {
    Pixel *pixels;
    unsigned int pixelCount;
} PixelGroup;

typedef struct {
    float x, y;  // Screen coordinates
    float invZ;  // 1.0f / camera-space depth
} ProjectedVertex;

typedef struct {
    float x, y, z;
} Point;

typedef struct {
    Point a, b;
} Edge;

typedef struct {
    int *edgesI;
    unsigned int edgeCount;
    Color color;
} Face;

typedef struct {
    Edge **edges;
    unsigned int edgeCount;
    Face **faces;
    unsigned int faceCount;
} Obj;

typedef struct {
    Obj **objects;
    unsigned int objCount;
    unsigned int capacity;
} Group;

typedef struct {
    Obj **objects;
    unsigned int objCount;
    unsigned int capacity;
} Scene;

enum Axis { X, Y, Z };

extern Color pixels[WINDOW_HEIGHT][WINDOW_WIDTH];
extern Color skyColor;
extern Point cameraPos;
extern float f;

void setPixel(unsigned short int x, unsigned short int y, Color color);
void drawLine(Pixel p1, Pixel p2, Color color);
PixelGroup strToPixels(char* src, Pixel pos, float scale);
void setPixelGroup(PixelGroup pixelGroup, Color color);
Pixel virtualize(Point vertex);
void moveObj(Obj* objP, Point vec);
// Uniform, relative scaling around geoCenterObj(): 2 doubles, 0.5 halves.
// Zero collapses to the center; negative factors also reflect through it.
// NULL/empty objects and non-finite factors are ignored.
void scaleObj(Obj* objP, float scale);
void moveGroup(Group* groupP, Point vec);
bool isColliding(const Obj *a, const Obj *b);
Point geoCenterObj(Obj obj);
void rotateObj(Obj* objP, enum Axis axis, float angleDegrees);
void rotateObjsInGroup(Group* groupP, enum Axis axis, float angleDegrees);
Obj* newObj(Edge** edges, unsigned int edgeCount, Face** faces, unsigned int faceCount);
Group* newGroup(void);
Scene *newScene(unsigned int initialCapacity);
bool addObj(Scene* sceneP, Obj* objP);
bool addObjToGroup(Group* groupP, Obj* objP);
void freeGroup(Group *groupP);
// CPU triangulation shared by the software and GPU renderers.
typedef void (*TriangleVisitor)(Point a, Point b, Point c, Color color, void *context);
bool visitSceneTriangles(const Scene *sceneP, TriangleVisitor visitor, void *context);
// NULL restores software rendering. GPU mode leaves frame as a transparent UI overlay.
typedef void (*FrameRenderer)(Scene *, Color *, unsigned int, unsigned int);
void setFrameRenderer(FrameRenderer renderer);
void drawFrame(Scene* sceneP, Color* frame, unsigned int frameWidth, unsigned int frameHeight);
void destroyObj(Scene* sceneP, Obj *objP);
void freeScene(Scene *sceneP);


#endif //WINDOWC_ENGINE_H
