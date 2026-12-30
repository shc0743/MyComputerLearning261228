#include "module.h"
#include <liblatch8.h>
#include <libnot.h>
#include <libmemoryprimitives.h>

struct DFF8 {
	void* master;
	void* slave;
};

HDFF8 DFF8_Create(const bool q0[8]) {
	HDFF8 hDff = (HDFF8)MALLOC(sizeof(struct DFF8));
	if (!hDff) return nullptr;
	hDff->master = LATCH8_Create(q0);
	hDff->slave = LATCH8_Create(q0);
	if (!hDff->master || !hDff->slave) {
		if (hDff->master) LATCH8_Free(hDff->master);
		if (hDff->slave) LATCH8_Free(hDff->slave);
		FREE(hDff);
		return nullptr;
	}
	return hDff;
}

bool DFF8(HDFF8 hDff, bool clk, const bool di[8], bool qo[8]) {
	if (!hDff) return false;
	bool m[8];
	LATCH8(hDff->master, NOT(clk), di, m);   // clk=0: master follows di
	return LATCH8(hDff->slave, clk, m, qo);  // clk=1: slave copies master -> qo
}

bool DFF8_Free(HDFF8 hDff) {
	if (!hDff) return false;
	LATCH8_Free(hDff->master);
	LATCH8_Free(hDff->slave);
	FREE(hDff);
	return true;
}
