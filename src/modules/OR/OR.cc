#include "module.h"
#include <libnand.h>

bool OR(bool _1, bool _2) {
	return NAND(NAND(_1, _1), NAND(_2, _2));
}
