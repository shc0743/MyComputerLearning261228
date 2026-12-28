#include "module.h"
#include <libnand.h>

bool NOT(bool _1) {
	return NAND(_1, _1);
}
