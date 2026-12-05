//
// Created by Huseyn Gaflanov on 30.11.26.
//

#ifndef WINDOWC_GAME_H
#define WINDOWC_GAME_H

#include "engine.h"
#include "importer.h"

#define MOVING_SPEED 10

extern Scene scene;

void start(void);
void stop(void);
void update(double dt, GLFWwindow *window);

#endif //WINDOWC_GAME_H
