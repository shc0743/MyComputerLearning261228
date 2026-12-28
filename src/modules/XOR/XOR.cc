#include "module.h"
#include <liband.h>
#include <libor.h>
#include <libnot.h>

bool XOR(bool _1, bool _2) {
	return OR(AND(_1, NOT(_2)), AND(NOT(_1), _2));
}
