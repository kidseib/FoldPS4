#include "../src/recovery_ui.h"
#include <assert.h>
int main(void) {
    assert(fold_integer_check());
    assert(fold_new_press(0,1,1));
    assert(!fold_new_press(1,1,1));
    assert(!fold_new_press(1,0,1));
    assert(!fold_new_press(0,2,1));
    return 0;
}
