#include "module.h"
#include <liband.h>
#include <libnot.h>
bool OR(bool _1, bool _2) {
    return NOT(AND(NOT(_1), NOT(_2)));
}
