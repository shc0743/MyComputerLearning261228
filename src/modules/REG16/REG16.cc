#include "module.h"
#include <libreg8.h>
#include <libmemoryprimitives.h>

struct REG16 {
	HREG8 lo;
	HREG8 hi;
};

HREG16 REG16_Create(const bool q0[16]) {
	HREG16 hReg = (HREG16)MALLOC(sizeof(struct REG16));
	if (!hReg) return nullptr;
	hReg->lo = REG8_Create(q0 ? q0 : nullptr);
	hReg->hi = REG8_Create(q0 ? q0 + 8 : nullptr);
	if (!hReg->lo || !hReg->hi) {
		if (hReg->lo) REG8_Free(hReg->lo);
		if (hReg->hi) REG8_Free(hReg->hi);
		FREE(hReg);
		return nullptr;
	}
	return hReg;
}

bool REG16(HREG16 hReg, bool clk, bool we, const bool di[16], bool qo[16]) {
	if (!hReg) return false;
	REG8(hReg->lo, clk, we, di ? di : nullptr, qo ? qo : nullptr);
	REG8(hReg->hi, clk, we, di ? di + 8 : nullptr, qo ? qo + 8 : nullptr);
	return true;
}

bool REG16_Free(HREG16 hReg) {
	if (!hReg) return false;
	REG8_Free(hReg->lo);
	REG8_Free(hReg->hi);
	FREE(hReg);
	return true;
}
