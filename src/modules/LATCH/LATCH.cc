#include "module.h"
#include <libnand.h>
#include <libnot.h>
#include <libmemoryprimitives.h>

struct Latch {
	bool q;
	bool qn;
};

static void settle(bool s_n, bool r_n, void* hLatch_1) {
	auto hLatch = (Latch*)hLatch_1;
	for (int i = 0; i < 8; ++i) {
		bool oq = hLatch->q, oqn = hLatch->qn;
		hLatch->q  = NAND(s_n, hLatch->qn);
		hLatch->qn = NAND(r_n, hLatch->q);
		if (hLatch->q == oq && hLatch->qn == oqn) break;
	}
}

void* LATCH_Create(bool q0) {
	auto hLatch = (Latch*)MALLOC(sizeof(struct Latch));
	if (!hLatch) return nullptr;
	hLatch->q = q0;
	hLatch->qn = !q0;
	return hLatch;
}

bool LATCH_Free(void* hLatch) {
	if (NOT(hLatch)) return false;
	FREE(hLatch);
	return true;
}

bool LATCH(void* hLatch_1, bool w, bool di) {
	auto hLatch = (Latch*)hLatch_1;
	if (NOT(hLatch)) return false;
	settle(NAND(di, w), NAND(NOT(di), w), hLatch);
	return hLatch->q;
}
