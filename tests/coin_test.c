#include "assets/objects.h"
#include <assert.h>

int main(void) {
    Obj *coin = createCoin();
    assert(coin && coin->edgeCount == 96 && coin->faceCount == 34);
    float minX = INFINITY, maxX = -INFINITY, minY = INFINITY, maxY = -INFINITY;
    for (unsigned int i = 0; i < coin->edgeCount; i++) {
        Point ends[] = {coin->edges[i]->a,coin->edges[i]->b};
        for (int j = 0; j < 2; j++) {
            Point p=ends[j];
            assert(fabsf(hypotf(p.x,p.y)-.75f)<1e-5f);
            assert(fabsf(fabsf(p.z)-.1f)<1e-5f);
            minX=fminf(minX,p.x);maxX=fmaxf(maxX,p.x);
            minY=fminf(minY,p.y);maxY=fmaxf(maxY,p.y);
        }
    }
    assert(fabsf(maxX-minX-1.5f)<1e-5f && fabsf(maxY-minY-1.5f)<1e-5f);
    Obj *objects[]={coin}; Scene scene={objects,1};
    Color frame[128*128];
    cameraPos=(Point){0,0,-5};f=200;
    for (int turn=0;turn<4;turn++) {
        drawFrame(&scene,frame,128,128);
        assert(frame[64*128+64].a==255 && frame[64*128+64].b==0);
        rotateObj(coin,Y,90);
    }
    moveObj(coin,(Point){0,-2.5f,10});
    destroyObj(&scene,coin);
    assert(objects[0]==NULL);
    puts("Coin dimensions, front/back/rim rendering, transforms and cleanup passed.");
}
