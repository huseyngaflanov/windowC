#include "game.h"
#include <assert.h>

static int pressedKey = -1;
int glfwGetKey(GLFWwindow *window, int key) {
    (void)window;
    return key == pressedKey ? GLFW_PRESS : GLFW_RELEASE;
}

int main(void) {
    start();
    assert(scene.objCount == 10 && scene.objects[0] && scene.objects[1]);
    for (unsigned int i = 2; i < scene.objCount; i++) {
        assert(scene.objects[i]);
        for (unsigned int j = 0; j < i; j++)
            assert(scene.objects[i] != scene.objects[j]);
    }
    Obj *road = scene.objects[1];
    assert(road->edgeCount == 20 && road->faceCount == 5);
    for (unsigned int i = 0; i < 5; i++) {
        assert(road->faces[i]->edgeCount == 4);
        assert(road->faces[i]->color.r == ((i == 1 || i == 3) ? 245 : 48));
        for (unsigned int j = 0; j < 4; j++) {
            Edge *edge = road->edges[road->faces[i]->edgesI[j]];
            assert(edge->a.y == -3.5f && edge->b.y == -3.5f);
        }
    }
    assert(road->edges[0]->a.x == -4.5f);
    assert(road->edges[17]->a.x == 4.5f);
    // Verify the two divider strips and three asphalt lanes in an isolated frame.
    Obj *roadObjects[] = {road};
    Scene roadScene = {roadObjects, 1};
    drawFrame(&roadScene, &pixels[0][0], WINDOW_WIDTH, WINDOW_HEIGHT);
    float sampleX[] = {-3, -1.5f, 0, 1.5f, 3};
    for (int i = 0; i < 5; i++) {
        Pixel p = virtualize((Point){sampleX[i], -3.5f, 5});
        assert(pixels[p.y][p.x].r == ((i == 1 || i == 3) ? 245 : 48));
    }
    update(1.0 / 60.0, NULL);
    size_t lit = 0;
    for (size_t y = 0; y < WINDOW_HEIGHT; y++)
        for (size_t x = 0; x < WINDOW_WIDTH; x++)
            lit += pixels[y][x].a != 0;
    assert(lit > 0);
    int keys[] = {GLFW_KEY_UP, GLFW_KEY_DOWN, GLFW_KEY_LEFT,
                  GLFW_KEY_RIGHT, GLFW_KEY_P, GLFW_KEY_O};
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); i++) {
        pressedKey = keys[i];
        update(1.0 / 60.0, NULL);
    }
    // Put the center coin on the car, collect it, then update the group again.
    Point carCenter = geoCenterObj(*scene.objects[0]);
    unsigned int coinIndex = 2;
    while (coinIndex < scene.objCount && !scene.objects[coinIndex]) coinIndex++;
    assert(coinIndex < scene.objCount);
    Point coinCenter = geoCenterObj(*scene.objects[coinIndex]);
    moveObj(scene.objects[coinIndex], (Point){carCenter.x-coinCenter.x,
        carCenter.y-coinCenter.y, carCenter.z-coinCenter.z});
    pressedKey = -1;
    update(0, NULL);
    assert(scene.objects[coinIndex] == NULL);
    update(1.0 / 60.0, NULL);
    // Idle frames must not delete the car.
    pressedKey = -1;
    update(1.0 / 60.0, NULL);
    update(1.0 / 60.0, NULL);
    assert(scene.objects[0]);
    pressedKey = GLFW_KEY_C;
    update(1.0 / 60.0, NULL);
    assert(scene.objects[0] == NULL);
    update(1.0 / 60.0, NULL); // Holding C must not free twice.
    pressedKey = -1;
    update(1.0 / 60.0, NULL);
    for (size_t i = 0; i < sizeof(keys) / sizeof(*keys); i++) {
        pressedKey = keys[i];
        update(1.0 / 60.0, NULL); // Controls after deletion must be safe.
    }
    pressedKey = GLFW_KEY_C;
    update(1.0 / 60.0, NULL);
    stop();
    assert(!scene.objects && scene.objCount == 0);
    stop();
    puts("Game rendering, deletion, controls after deletion and scene cleanup passed.");
}
