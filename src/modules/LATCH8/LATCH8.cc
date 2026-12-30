#include "module.h"
#include <liblatch.h>
#include <libmemoryprimitives.h>

struct Latch8 {
	void* bit[8];
};

void* LATCH8_Create(const bool q0[8]) {
	auto hLatch = (Latch8*)MALLOC(sizeof(Latch8));
	if (!hLatch) return nullptr;
	for (int i = 0; i < 8; ++i) {
		bool init = (q0 != nullptr) ? q0[i] : false;
		hLatch->bit[i] = LATCH_Create(init);
		if (!hLatch->bit[i]) {
			for (int j = 0; j < i; ++j) LATCH_Free(hLatch->bit[j]);
			FREE(hLatch);
			return nullptr;
		}
	}
	return hLatch;
}

bool LATCH8(void* hLatch, bool w, const bool di[8], bool qo[8]) {
	if (!hLatch) return false;
	for (int i = 0; i < 8; ++i) {
		bool din = (di != nullptr) ? di[i] : false;
		bool q = LATCH(((Latch8*)hLatch)->bit[i], w, din);
		if (qo != nullptr) qo[i] = q;
	}
	return true;
}

bool LATCH8_Free(void* hLatch) {
	if (!hLatch) return false;
	for (int i = 0; i < 8; ++i) LATCH_Free(((Latch8*)hLatch)->bit[i]);
	FREE(hLatch);
	return true;
}
