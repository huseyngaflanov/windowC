//
// Created by Huseyn Gaflanov on 30.11.26.
//

#include "game.h"
#include "assets/objects.h"

Scene scene;

static Obj *car;

enum Lane { LEFT = -3, MIDDLE = 0, RIGHT = 3 };

enum Lane carLane = MIDDLE;
enum Lane carTargetLane = MIDDLE;
float laneSpeed = 10.0f;

Group *coins;

unsigned int coinScore = 0;

static void addSceneObject(Obj *obj) {
    if (addObj(&scene, obj))
        return;
    // Failed insertion leaves ownership with this caller.
    destroyObj(&scene, obj);
    stop();
    fprintf(stderr, "Failed to grow the scene object array.\n");
    exit(EXIT_FAILURE);
}

void start(void) {
    scene = (Scene){
        .objects = calloc(MAX_DEFAULT, sizeof(*scene.objects)),
        .objCount = 0,
        .capacity = MAX_DEFAULT
    };
    if (!scene.objects) {
        fprintf(stderr, "Failed to allocate the initial scene.\n");
        exit(EXIT_FAILURE);
    }

    car = importObj("aurora_gt.obj");
    if (!car) {
        free(scene.objects);
        scene.objects = NULL;
        fprintf(stderr, "Failed to load aurora_gt.obj.\n");
        exit(EXIT_FAILURE);
    }

    // rotateObj(car, Y, -31.51268f);
    // rotateObj(car, X, -16.04282f);
    moveObj(car, (Point){0.0f, -3.5f, 2.4f});
    rotateObj(car, Y, 180.0f);
    addSceneObject(car);

    Obj *road = createRoad();
    if (!road) {
        freeScene(&scene);
        car = NULL;
        fprintf(stderr, "Failed to create the road.\n");
        exit(EXIT_FAILURE);
    }
    moveObj(road, (Point){0.0f, 0, -2.4f});
    addSceneObject(road);

    Obj *sidewalk = createSidewalk();
    if (!sidewalk) {
        freeScene(&scene);
        car = NULL;
        fprintf(stderr, "Failed to create the sidewalk.\n");
        exit(EXIT_FAILURE);
    }
    moveObj(sidewalk, (Point){0.0f, 0, -2.4f});
    addSceneObject(sidewalk);


    coins = newGroup();
    if (!coins) {
        stop();
        fprintf(stderr, "Failed to create the coin group.\n");
        exit(EXIT_FAILURE);
    }

    for (unsigned int i = 0; i < 50; i++) {
        Obj *coin = createCoin();
        if (!coin) {
            stop();
            fprintf(stderr, "Failed to create a coin.\n");
            exit(EXIT_FAILURE);
        }

        enum Lane lvs[3] = {LEFT, MIDDLE, RIGHT};

        moveObj(coin, (Point){lvs[rand() % 3], -2.5f, 5.0f * (float)i});
        addSceneObject(coin); // The scene owns each coin exactly once.
        if (!addObjToGroup(coins, coin)) {
            stop();
            fprintf(stderr, "Failed to add a coin to its group.\n");
            exit(EXIT_FAILURE);
        }
    }
}

void update(double dt, GLFWwindow *window) {
    float speed = dt * MOVING_SPEED;
    float rotationDegrees = speed / 5.0f * 57.2957795f;

    if (scene.objects[0] && glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS) {
        destroyObj(&scene, scene.objects[0]);
        car = NULL;
    }
    if (!scene.objects[0]) {
        drawFrame(&scene, &pixels[0][0], WINDOW_WIDTH, WINDOW_HEIGHT);
        return;
    }


    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
        moveObj(scene.objects[0], (Point){0.0f, speed, 0.0f});
    } else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
        moveObj(scene.objects[0], (Point){0.0f, -speed, 0.0f});
    }

    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
        moveObj(scene.objects[0], (Point){-speed, 0.0f, 0.0f});
    } else if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        moveObj(scene.objects[0], (Point){speed, 0.0f, 0.0f});
    }

    if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) {
        rotateObj(scene.objects[0], Y, -rotationDegrees);
    } else if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) {
        rotateObj(scene.objects[0], Y, rotationDegrees);
    }

    // Choose a new target only after reaching the previous lane.
    if (carLane == carTargetLane) {
        if ((glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) && carLane != LEFT) {
            carTargetLane = (enum Lane)(carLane - 3);
        } else if ((glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) && carLane != RIGHT) {
            carTargetLane = (enum Lane)(carLane + 3);
        }
    }

    float currentX = geoCenterObj(*car).x;
    float remaining = (float)carTargetLane - currentX;
    float maxStep = laneSpeed * (float)dt; // World units per second

    if (fabsf(remaining) <= maxStep) {
        // Finish exactly at the target without overshooting.
        moveObj(car, (Point){remaining, 0.0f, 0.0f});
        carLane = carTargetLane;
    } else {
        float step = copysignf(maxStep, remaining);
        moveObj(car, (Point){step, 0.0f, 0.0f});
    }

    //COINS MOVEMENT AND SPINNING
    moveGroup(coins, (Point){0.0f, 0.0f, -speed/2});
    rotateObjsInGroup(coins, Y, (float)(180.0f * dt));

    for (int coinI = 0; coinI < coins->objCount; coinI++) {
        if (coins->objects[coinI] == NULL) continue;
        if (isColliding(car, coins->objects[coinI])) {
            destroyObj(&scene, coins->objects[coinI]);
            coins->objects[coinI] = NULL;
            coinScore++;
        }
    }

    drawFrame(&scene, &pixels[0][0], WINDOW_WIDTH, WINDOW_HEIGHT);

    // draw ui
    Pixel uiPixelP[4] = {
        (Pixel){0, 0},
        (Pixel){200, 0},
        (Pixel){200, 70},
        (Pixel){0, 70},
    };

    drawLine(uiPixelP[0], uiPixelP[1], (Color){0, 0, 0, 255});
    drawLine(uiPixelP[1], uiPixelP[2], (Color){0, 0, 0, 255});
    drawLine(uiPixelP[2], uiPixelP[3], (Color){0, 0, 0, 255});
    drawLine(uiPixelP[3], uiPixelP[0], (Color){0, 0, 0, 255});

    for (int x = 0; x < uiPixelP[2].x; x++) {
        for (int y = 0; y < uiPixelP[2].y; y++) {
            setPixel(x, y, (Color){220, 170, 0, 255});
        }
    }


    char coinStr[12];
    snprintf(coinStr, sizeof(coinStr), "Coins: %d", coinScore);

    PixelGroup text = strToPixels(coinStr, (Pixel){20, 20}, 3.0f);
    setPixelGroup(text, (Color){255, 255, 255, 255});
    free(text.pixels);
}

void stop(void) {
    freeGroup(coins);
    coins = NULL;
    freeScene(&scene);
    car = NULL;
}