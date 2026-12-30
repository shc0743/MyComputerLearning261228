#include "module.h"
#include <libdff8.h>
#include <libmux2.h>
#include <libmemoryprimitives.h>

struct REG8 {
	HDFF8 dff;
};

HREG8 REG8_Create(const bool q0[8]) {
	HREG8 hReg = (HREG8)MALLOC(sizeof(struct REG8));
	if (!hReg) return nullptr;
	hReg->dff = DFF8_Create(q0);
	if (!hReg->dff) {
		FREE(hReg);
		return nullptr;
	}
	return hReg;
}

bool REG8(HREG8 hReg, bool clk, bool we, const bool di[8], bool qo[8]) {
	if (!hReg) return false;

	// read the current value (clk=1, we=0: master holds, slave just copies it)
	bool cur[8];
	DFF8(hReg->dff, true, nullptr, cur);

	// d = we ? di : cur
	bool d[8];
	for (int i = 0; i < 8; ++i) {
		bool din = (di != nullptr) ? di[i] : false;
		d[i] = MUX2(we, cur[i], din);
	}

	return DFF8(hReg->dff, clk, d, qo);
}

bool REG8_Free(HREG8 hReg) {
	if (!hReg) return false;
	DFF8_Free(hReg->dff);
	FREE(hReg);
	return true;
}
