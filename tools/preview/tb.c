// tb.c -- TallBoy's own main.c plus the SDK stand-in (shim.c), built to WebAssembly for the settings preview.
#include <stdarg.h>
#define main tb_main_unused
#include "../../src/main.c"
#undef main
#include "shim.c"
