#include "module.h"
#include <libfulladd.h>

void ADD8(const bool a[8], const bool b[8], bool ci, bool sum[8], bool* co) {
	bool carry = ci;
	for (unsigned char i = 0; i < 8; ++i) {
		bool s;
		FULLADD(a[i], b[i], carry, &s, &carry);
		sum[i] = s;
	}
	*co = carry;
}
