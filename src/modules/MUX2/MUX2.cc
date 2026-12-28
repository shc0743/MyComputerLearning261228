#include "module.h"
#include <liband.h>
#include <libor.h>
#include <libnot.h>

bool MUX2(bool sel, bool a, bool b) {
	bool nsel = NOT(sel);
	return OR(AND(a, nsel), AND(b, sel));
}
