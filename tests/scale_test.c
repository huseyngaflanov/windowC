#include "engine.h"
#include <assert.h>
static void check(Point a,Point b) {
    assert(fabsf(a.x-b.x)<1e-5f && fabsf(a.y-b.y)<1e-5f && fabsf(a.z-b.z)<1e-5f);
}
int main(void) {
    Edge storage[]={{{9,18,27},{11,22,33}},{{11,22,33},{9,18,27}}};
    Edge *edges[]={&storage[0],&storage[1]};
    Obj obj={.edges=edges,.edgeCount=2};
    Point center=geoCenterObj(obj);
    scaleObj(&obj,2);
    check(storage[0].a,(Point){8,16,24});check(storage[0].b,(Point){12,24,36});
    check(storage[1].a,storage[0].b);check(storage[1].b,storage[0].a);
    check(geoCenterObj(obj),center);
    scaleObj(&obj,.5f);check(storage[0].a,(Point){9,18,27});
    scaleObj(&obj,1);scaleObj(&obj,NAN);scaleObj(&obj,INFINITY);
    check(storage[0].a,(Point){9,18,27});
    scaleObj(&obj,-1);check(storage[0].a,(Point){11,22,33});
    scaleObj(&obj,0);check(storage[0].a,center);check(storage[0].b,center);
    Obj empty={0};scaleObj(NULL,2);scaleObj(&empty,2);
    edges[1]=NULL;scaleObj(&obj,2);check(storage[0].a,center);
    puts("Scaling factors, center preservation, shared vertices and invalid inputs passed.");
}
