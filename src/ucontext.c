#include "ucontext.h"
#include <string.h>
_Static_assert(offsetof(ucontext_t, sp) == 96 && offsetof(ucontext_t, d) == 104 && offsetof(ucontext_t, fpcr) == 168, "layout");
int getcontext(ucontext_t *c) {
  memset(c->r, 0, sizeof c->r); memset(c->d, 0, sizeof c->d);
  __asm__ volatile("mrs %0, fpcr" : "=r"(c->fpcr));
  return 0;
}
void makecontext(ucontext_t *c, void (*fn)(void), int argc, ...) {
  (void)argc;
  c->sp = ((unsigned long long)c->uc_stack.ss_sp + c->uc_stack.ss_size) & ~15ull;
  c->r[10] = 0;                       /* x29 */
  c->r[11] = (unsigned long long)fn;  /* x30: swapcontext ret vao day */
}
