#include "engine.h"
#include <assert.h>

int main(void) {
    Edge edgeA = {{-1,-1,-1}, {1,1,1}};
    Edge edgeB = {{0,0,0}, {2,2,2}};
    Edge *edgesA[] = {&edgeA}, *edgesB[] = {&edgeB};
    Obj a = {.edges=edgesA, .edgeCount=1};
    Obj b = {.edges=edgesB, .edgeCount=1};
    assert(isColliding(&a,&b) && isColliding(&b,&a));
    assert(isColliding(&a,&a));
    edgeB = (Edge){{-.5f,-.5f,-.5f},{.5f,.5f,.5f}};
    assert(isColliding(&a,&b)); // Containment
    Point shifts[] = {{4,0,0},{0,4,0},{0,0,4},{-4,0,0},{0,-4,0},{0,0,-4}};
    for (unsigned int i=0;i<6;i++) {
        edgeB = edgeA;
        moveObj(&b,shifts[i]);
        assert(!isColliding(&a,&b));
    }
    edgeB = (Edge){{1,-1,-1},{3,1,1}};
    assert(isColliding(&a,&b)); // Face touching
    edgeB = (Edge){{1,1,-1},{3,3,1}};
    assert(isColliding(&a,&b)); // Edge touching
    edgeB = (Edge){{1,1,1},{3,3,3}};
    assert(isColliding(&a,&b)); // Corner touching
    edgeB.a.x = 1.001f;
    assert(!isColliding(&a,&b));

    edgeA = (Edge){{-2,-.1f,-.1f},{2,.1f,.1f}};
    edgeB = (Edge){{-.2f,-.2f,1.5f},{.2f,.2f,1.8f}};
    assert(!isColliding(&a,&b));
    rotateObj(&a,Y,90);
    assert(isColliding(&a,&b));
    // Include both endpoints of every edge, even when they are reversed.
    Edge extra = {{5,5,5},{-5,-5,-5}};
    Edge *many[] = {&edgeA,&extra};
    Obj multi = {.edges=many,.edgeCount=2};
    assert(isColliding(&multi,&b));

    Obj empty = {0};
    assert(!isColliding(NULL,&a) && !isColliding(&a,NULL));
    assert(!isColliding(&empty,&a));
    empty.edgeCount=1;
    assert(!isColliding(&empty,&a));
    edgesA[0]=NULL;
    assert(!isColliding(&a,&b));
    edgesA[0]=&edgeA;
    edgeA.a.x=NAN;
    assert(!isColliding(&a,&b));
    edgeA.a.x=INFINITY;
    assert(!isColliding(&a,&b));
    puts("Collision overlap, separation, touching, transforms and invalid input checks passed.");
}
