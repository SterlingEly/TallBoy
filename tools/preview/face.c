// face.c -- the face's own main.c plus the SDK stand-in (shim.c), built to WebAssembly for the settings preview.
// build.sh passes the face's source path as FACE_MAIN.
#include <stdarg.h>
#define main face_main_unused
#include FACE_MAIN
#undef main
#include "shim.c"
