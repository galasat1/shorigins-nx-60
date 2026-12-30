// ucontext toi thieu cho Switch (aarch64): chi luu thanh ghi callee-saved
#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { void *ss_sp; size_t ss_size; int ss_flags; } nx_stack_t;
typedef struct ucontext_t {
  unsigned long long r[12]; /* x19..x30 */
  unsigned long long sp;
  unsigned long long d[8];
  unsigned long long fpcr;
  nx_stack_t uc_stack;
  struct ucontext_t *uc_link;
} ucontext_t;
int getcontext(ucontext_t *);
void makecontext(ucontext_t *, void (*)(void), int, ...);
int swapcontext(ucontext_t *, const ucontext_t *);
#ifdef __cplusplus
}
#endif
