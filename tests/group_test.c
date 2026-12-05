#include "engine.h"
#include <assert.h>
int main(void) {
    Group *group = newGroup();
    assert(group && group->objects && group->objCount == 0);
    Obj objects[35] = {0};
    for (unsigned int i=0;i<35;i++) {
        assert(addObjToGroup(group,&objects[i]));
        assert(group->objCount == i+1 && group->capacity >= i+1);
        for (unsigned int j=0;j<=i;j++) assert(group->objects[j] == &objects[j]);
    }
    assert(!addObjToGroup(NULL,&objects[0]));
    assert(!addObjToGroup(group,NULL));
    group->objects[2]=NULL;
    moveGroup(group,(Point){1,0,0});
    rotateObjsInGroup(group,Y,180);
    freeGroup(group); // Must not free the borrowed stack objects.
    freeGroup(NULL);
    puts("Group initialization, growth past capacity and borrowed ownership passed.");
}
