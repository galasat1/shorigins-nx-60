#include <cstdio>
#include "gfx/ps2x_glgpu.h"
namespace ps2x::glgpu {
bool running() { return false; }
const char *driverName() { return ""; }
}
extern "C" FILE *popen(const char *, const char *) { return nullptr; }
extern "C" int pclose(FILE *) { return -1; }
