#ifndef WINDOWC_OBJECTS_H
#define WINDOWC_OBJECTS_H

#include "../engine.h"

// Creates a heap-owned, 50-unit road with three lanes and two white dividers.
// Returns NULL on allocation failure. Release with destroyObj()/freeScene().
Obj *createRoad(void);

// Upright yellow coin centered at (0,0,0), facing along Z.
// Diameter 1.5, thickness 0.2. Heap ownership and failure behavior as above.
Obj *createCoin(void);

// Both sidewalks: x=-6.5..-4.5 and 4.5..6.5, z=0..100, top y=-3.25.
// Each is 2 units wide and 0.25 high. Same heap ownership as createRoad().
Obj *createSidewalk(void);

#endif // WINDOWC_OBJECTS_H
