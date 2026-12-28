#include "module.h"
#include <libxor.h>
#include <liband.h>

void HALFADD(bool a, bool b, bool* s, bool* co) {
	*s = XOR(a, b);
	*co = AND(a, b);
}
