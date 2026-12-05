#include "objects.h"

// Lane centers are -3, 0 and 3, so the road spans -4.5 to 4.5.
// Adjacent strips avoid overlapping faces and depth-buffer flickering.
Obj *createRoad(void) {
    const float boundaries[] = {-4.5f, -1.55f, -1.45f, 1.45f, 1.55f, 4.5f};
    const float roadY = -3.5f;
    const Color asphalt = {48, 52, 58, 255};
    const Color white = {245, 245, 240, 255};
    enum { FACE_COUNT = 5, EDGE_COUNT = FACE_COUNT * 4 };
    Edge **edges = calloc(EDGE_COUNT, sizeof(*edges));
    Face **faces = calloc(FACE_COUNT, sizeof(*faces));
    if (!edges || !faces)
        goto failed;

    for (unsigned int i = 0; i < FACE_COUNT; i++) {
        Point corners[4] = {
            {boundaries[i], roadY, 0.0f},
            {boundaries[i + 1], roadY, 0.0f},
            {boundaries[i + 1], roadY, 100.0f},
            {boundaries[i], roadY, 100.0f}
        };
        // Face and indices share one allocation, matching destroyObj().
        faces[i] = malloc(sizeof(*faces[i]) + 4 * sizeof(int));
        if (!faces[i])
            goto failed;
        faces[i]->edgesI = (int *)(faces[i] + 1);
        faces[i]->edgeCount = 4;
        faces[i]->color = (i == 1 || i == 3) ? white : asphalt;
        for (unsigned int j = 0; j < 4; j++) {
            unsigned int index = i * 4 + j;
            edges[index] = malloc(sizeof(*edges[index]));
            if (!edges[index])
                goto failed;
            *edges[index] = (Edge){corners[j], corners[(j + 1) % 4]};
            faces[i]->edgesI[j] = (int)index;
        }
    }
    Obj *road = newObj(edges, EDGE_COUNT, faces, FACE_COUNT);
    if (road)
        return road;

failed:
    if (edges)
        for (unsigned int i = 0; i < EDGE_COUNT; i++)
            free(edges[i]);
    if (faces)
        for (unsigned int i = 0; i < FACE_COUNT; i++)
            free(faces[i]);
    free(edges);
    free(faces);
    return NULL;
}

// Upright coin centered at the origin, with its circular faces in the XY plane.
Obj *createCoin(void) {
    enum { SEGMENTS = 32, EDGE_COUNT = SEGMENTS * 3, FACE_COUNT = SEGMENTS + 2 };
    const float radius = 0.75f; // Half of a 3-unit lane is a 1.5-unit diameter.
    const float halfThickness = 0.10f;
    const Color yellow = {255, 215, 0, 255};
    const Color rimYellow = {220, 170, 0, 255};
    Point front[SEGMENTS], back[SEGMENTS];
    Edge **edges = calloc(EDGE_COUNT, sizeof(*edges));
    Face **faces = calloc(FACE_COUNT, sizeof(*faces));
    if (!edges || !faces)
        goto failed;

    for (unsigned int i = 0; i < SEGMENTS; i++) {
        float angle = (float)(2.0 * 3.14159265358979323846 * i / SEGMENTS);
        float x = radius * cosf(angle), y = radius * sinf(angle);
        front[i] = (Point){x, y, -halfThickness};
        back[i] = (Point){x, y, halfThickness};
    }
    for (unsigned int i = 0; i < SEGMENTS; i++) {
        unsigned int next = (i + 1) % SEGMENTS;
        Edge segments[3] = {
            {front[i], front[next]},
            {back[i], back[next]},
            {front[i], back[i]}
        };
        for (unsigned int ring = 0; ring < 3; ring++) {
            unsigned int index = ring * SEGMENTS + i;
            edges[index] = malloc(sizeof(*edges[index]));
            if (!edges[index])
                goto failed;
            *edges[index] = segments[ring];
        }
    }
    for (unsigned int i = 0; i < FACE_COUNT; i++) {
        unsigned int count = i < 2 ? SEGMENTS : 4;
        faces[i] = malloc(sizeof(*faces[i]) + count * sizeof(int));
        if (!faces[i])
            goto failed;
        faces[i]->edgesI = (int *)(faces[i] + 1);
        faces[i]->edgeCount = count;
        faces[i]->color = i < 2 ? yellow : rimYellow;
        if (i < 2) {
            for (unsigned int j = 0; j < SEGMENTS; j++)
                faces[i]->edgesI[j] = (int)(i * SEGMENTS + j);
        } else {
            unsigned int segment = i - 2;
            unsigned int next = (segment + 1) % SEGMENTS;
            // Walk front edge -> next connector -> back edge -> connector.
            faces[i]->edgesI[0] = (int)segment;
            faces[i]->edgesI[1] = (int)(2 * SEGMENTS + next);
            faces[i]->edgesI[2] = (int)(SEGMENTS + segment);
            faces[i]->edgesI[3] = (int)(2 * SEGMENTS + segment);
        }
    }
    Obj *coin = newObj(edges, EDGE_COUNT, faces, FACE_COUNT);
    if (coin)
        return coin;

failed:
    if (edges)
        for (unsigned int i = 0; i < EDGE_COUNT; i++)
            free(edges[i]);
    if (faces)
        for (unsigned int i = 0; i < FACE_COUNT; i++)
            free(faces[i]);
    free(edges);
    free(faces);
    return NULL;
}

// Raised sidewalks on both sides of the road, extending 100 units along Z.
Obj *createSidewalk(void) {
    enum { FACE_COUNT = 12, EDGE_COUNT = FACE_COUNT * 4 };
    const float length = 100.0f;
    const unsigned int boxFaces[6][4] = {
        {3, 2, 6, 7}, {0, 4, 5, 1}, {0, 1, 2, 3},
        {4, 7, 6, 5}, {0, 3, 7, 4}, {1, 5, 6, 2}
    };
    Edge **edges = calloc(EDGE_COUNT, sizeof(*edges));
    Face **faces = calloc(FACE_COUNT, sizeof(*faces));
    if (!edges || !faces)
        goto failed;

    for (unsigned int side = 0; side < 2; side++) {
        float left = side ? 4.5f : -6.5f;
        float right = side ? 6.5f : -4.5f;
        Point corners[8] = {
            {left, -3.5f, 0}, {right, -3.5f, 0},
            {right, -3.25f, 0}, {left, -3.25f, 0},
            {left, -3.5f, length}, {right, -3.5f, length},
            {right, -3.25f, length}, {left, -3.25f, length}
        };
        for (unsigned int f = 0; f < 6; f++) {
            unsigned int fi = side * 6 + f;
            faces[fi] = malloc(sizeof(*faces[fi]) + 4 * sizeof(int));
            if (!faces[fi])
                goto failed;
            faces[fi]->edgesI = (int *)(faces[fi] + 1);
            faces[fi]->edgeCount = 4;
            faces[fi]->color = f == 0 ? (Color){180, 181, 175, 255}
                                      : (Color){135, 139, 138, 255};
            for (unsigned int j = 0; j < 4; j++) {
                unsigned int ei = fi * 4 + j;
                edges[ei] = malloc(sizeof(*edges[ei]));
                if (!edges[ei])
                    goto failed;
                *edges[ei] = (Edge){corners[boxFaces[f][j]],
                                   corners[boxFaces[f][(j + 1) % 4]]};
                faces[fi]->edgesI[j] = (int)ei;
            }
        }
    }
    Obj *sidewalk = newObj(edges, EDGE_COUNT, faces, FACE_COUNT);
    if (sidewalk)
        return sidewalk;

failed:
    if (edges)
        for (unsigned int i = 0; i < EDGE_COUNT; i++) free(edges[i]);
    if (faces)
        for (unsigned int i = 0; i < FACE_COUNT; i++) free(faces[i]);
    free(edges);
    free(faces);
    return NULL;
}
