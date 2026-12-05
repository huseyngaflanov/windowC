//
// Created by Huseyn Gaflanov on 01.12.26.
//

#ifndef WINDOWC_IMPORTER_H
#define WINDOWC_IMPORTER_H
#include "engine.h"

// filedir is relative to the project assets folder, e.g. "cube.obj".
// Windows uses assets beside the executable; macOS uses the CMake project path.
// Neither depends on the working directory in packaged/CMake builds.
// Imports polygon geometry; returns NULL on I/O, parse or allocation failure.
// Supports v and f records, negative indices and v/vt/vn references.
// Loads mtllib/usemtl: Kd -> RGB, d or Tr -> alpha (clamped to 0..255).
// MTL paths are relative to the OBJ; load libraries before using their materials.
// Unassigned/unknown materials default to opaque white; invalid/missing MTL fails.
// Ignores texture maps, groups, normals, UV data and non-polygon primitives.
// Vertices must precede their faces. Returned geometry is heap-owned and
// compatible with destroyObj(); face index storage is part of each Face.
Obj* importObj(char* filedir);

#endif //WINDOWC_IMPORTER_H
