#include "engine.h"
#include <assert.h>

// Compile engine.c with -Drealloc=sceneTestRealloc to exercise allocation failure.
static bool failNext;
void *sceneTestRealloc(void *pointer, size_t size) {
    if (failNext) { failNext = false; return NULL; }
    return realloc(pointer, size);
}

int main(void) {
    Scene scene = {0};
    Obj *first = calloc(1,sizeof(*first));
    assert(first);
    failNext = true;
    assert(!addObj(&scene,first));
    assert(!scene.objects && !scene.objCount && !scene.capacity);
    assert(addObj(&scene,first));
    for (unsigned int i=1;i<MAX_DEFAULT;i++) {
        Obj *obj=calloc(1,sizeof(*obj));assert(obj);
        assert(addObj(&scene,obj));
    }
    Obj **old = scene.objects;
    unsigned int oldCapacity = scene.capacity;
    Obj *extra=calloc(1,sizeof(*extra));assert(extra);
    failNext=true;
    assert(!addObj(&scene,extra));
    assert(scene.objects==old && scene.capacity==oldCapacity && scene.objCount==MAX_DEFAULT);
    assert(scene.objects[0]==first);
    assert(addObj(&scene,extra)); // Previously crashed: the 11th object.
    for (int i=0;i<100;i++) {
        Obj *obj=calloc(1,sizeof(*obj));assert(obj);
        assert(addObj(&scene,obj));
    }
    assert(scene.objCount==111 && scene.capacity>=111 && scene.objects[0]==first);
    destroyObj(&scene,first);
    assert(!scene.objects[0]);
    Obj *last=calloc(1,sizeof(*last));assert(last);
    assert(addObj(&scene,last));
    assert(scene.objCount==112 && !scene.objects[0]);
    assert(!addObj(NULL,last) && !addObj(&scene,NULL));
    freeScene(&scene);
    assert(!scene.objects && !scene.capacity && !scene.objCount);
    Scene *heap=newScene(1);assert(heap && heap->capacity==1 && heap->objCount==0);
    Obj *a=calloc(1,sizeof(*a)),*b=calloc(1,sizeof(*b));assert(a&&b);
    assert(addObj(heap,a) && addObj(heap,b));
    freeScene(heap);free(heap);
    heap=newScene(0);assert(heap);
    a=calloc(1,sizeof(*a));assert(a && addObj(heap,a));
    freeScene(heap);free(heap);
    puts("Scene growth, failed realloc preservation, constructors and cleanup passed.");
}
