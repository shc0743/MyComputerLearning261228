#include "module.h"
#include <libhalfadd.h>
#include <libor.h>

void FULLADD(bool a, bool b, bool ci, bool* s, bool* co) {
	bool s1, c1, c2;
	HALFADD(a, b, &s1, &c1);
	HALFADD(s1, ci, s, &c2);
	*co = OR(c1, c2);
}
