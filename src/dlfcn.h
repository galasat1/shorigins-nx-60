#pragma once
#define RTLD_LAZY 1
#define RTLD_NOW 2
#define RTLD_LOCAL 0
#define RTLD_GLOBAL 4
static inline void *dlopen(const char *a, int b) { (void)a; (void)b; return 0; }
static inline void *dlsym(void *a, const char *b) { (void)a; (void)b; return 0; }
static inline int dlclose(void *a) { (void)a; return 0; }
static inline const char *dlerror(void) { return "khong co tren Switch"; }
