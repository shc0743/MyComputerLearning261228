#include "module.h"
#include <libnand.h>
bool XOR(bool _1, bool _2) {
    bool _n = NAND(_1, _2);
    return NAND(NAND(_1, _n), NAND(_2, _n));
}
