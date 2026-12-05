#include "assets/objects.h"
#include "importer.h"
#include <assert.h>

int main(void) {
    Obj *sidewalk = createSidewalk();
    assert(sidewalk && sidewalk->faceCount==12 && sidewalk->edgeCount==48);
    for (unsigned int i=0;i<sidewalk->edgeCount;i++) {
        Point p=sidewalk->edges[i]->a;
        assert(fabsf(p.x)>=4.5f && fabsf(p.x)<=6.5f);
        assert(p.y>=-3.5f && p.y<=-3.25f && p.z>=0 && p.z<=100);
    }
    assert(sidewalk->edges[1]->b.z == 100.0f);
    Obj *big=importObj("big_tree.obj"), *small=importObj("small_tree.obj");
    assert(big && small);
    Obj *trees[]={big,small};float expectedHeight[]={6.5f,3.1f};
    for (unsigned int t=0;t<2;t++) {
        float minY=INFINITY,maxY=-INFINITY;
        unsigned int leaves=0,bark=0;
        for (unsigned int i=0;i<trees[t]->edgeCount;i++) {
            Point p[]={trees[t]->edges[i]->a,trees[t]->edges[i]->b};
            for (int j=0;j<2;j++) {minY=fminf(minY,p[j].y);maxY=fmaxf(maxY,p[j].y);}
        }
        assert(fabsf(minY)<1e-5f && fabsf(maxY-expectedHeight[t])<1e-4f);
        for (unsigned int i=0;i<trees[t]->faceCount;i++) {
            Color c=trees[t]->faces[i]->color;assert(c.a==255);
            leaves+=c.g>c.r;bark+=c.r>c.g;
        }
        assert(leaves && bark);
        // Center each tree in a small independent framebuffer.
        moveObj(trees[t],(Point){0,-expectedHeight[t]/2,8});
        Obj *objects[]={trees[t]};Scene scene={.objects=objects,.objCount=1};
        Color frame[128*128];f=100;drawFrame(&scene,frame,128,128);
        unsigned int colored=0;
        for (int i=0;i<128*128;i++) colored+=frame[i].g>frame[i].r && frame[i].b<frame[i].g;
        assert(colored>0);
    }
    Scene scene={0};
    assert(addObj(&scene,sidewalk) && addObj(&scene,big) && addObj(&scene,small));
    freeScene(&scene);
    puts("Sidewalk dimensions and tree imports, materials, rendering and cleanup passed.");
}
