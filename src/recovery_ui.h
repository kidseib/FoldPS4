#ifndef FOLD_RECOVERY_UI_H
#define FOLD_RECOVERY_UI_H
#include <stdint.h>
enum FoldScreen { FOLD_WELCOME, FOLD_INTEGER_OK, FOLD_INTEGER_FAIL,
                  FOLD_MATH_RUNNING, FOLD_MATH_PASS, FOLD_MATH_FAIL };
/* One deliberate new press per stage; a held button cannot advance two. */
static inline int fold_new_press(uint32_t prev, uint32_t now, uint32_t mask) {
    return (now & mask) && !(prev & mask);
}
static inline int fold_integer_check(void) {
    volatile uint32_t x=1;
    for(unsigned i=0;i<1000;i++) x=x*1664525u+1013904223u;
    return x==645503657u;
}
#endif
