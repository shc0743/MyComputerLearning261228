#include "module.h"
#include <libnand.h>

bool AND(bool _1, bool _2) {
	bool _n = NAND(_1, _2);
	return NAND(_n, _n);
}
