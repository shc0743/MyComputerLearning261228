#include "module.h"
#include <liband.h>
#include <libnot.h>
bool NAND(bool _1, bool _2) {
    return NOT(AND(_1, _2));
}
