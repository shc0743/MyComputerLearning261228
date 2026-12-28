#include "module.h"
#include <libadd8.h>
#include <liband.h>
#include <libor.h>
#include <libxor.h>
#include <libnot.h>
#include <libmux2.h>

// pick v[index] with index = (s2 s1 s0): 7 MUX2 in a tree
static bool mux8(bool s2, bool s1, bool s0, const bool v[8]) {
	bool l1[4], l2[2];
	for (int i = 0; i < 4; ++i) l1[i] = MUX2(s0, v[2 * i], v[2 * i + 1]);
	for (int i = 0; i < 2; ++i) l2[i] = MUX2(s1, l1[2 * i], l1[2 * i + 1]);
	return MUX2(s2, l2[0], l2[1]);
}

void ALU8(const bool a[8], const bool b[8], const bool op[3], bool cin,
		  bool y[8], bool* z, bool* c) {
	bool op0 = op[0], op1 = op[1], op2 = op[2];

	// is_sub = (op == 001)
	bool is_sub = AND(NOT(op2), AND(NOT(op1), op0));

	// b path: inverted when subtracting
	bool beff[8];
	for (int i = 0; i < 8; ++i) beff[i] = MUX2(is_sub, b[i], NOT(b[i]));

	// one shared adder, cin forced to 1 for SUB (two's complement)
	bool cin_eff = MUX2(is_sub, cin, true);
	bool sum[8], co;
	ADD8(a, beff, cin_eff, sum, &co);

	// shifts
	bool shl[8], shr[8];
	for (int i = 0; i < 8; ++i) {
		shl[i] = (i == 0) ? false : a[i - 1];
		shr[i] = (i == 7) ? false : a[i + 1];
	}

	// per-bit candidates, indexed by op
	for (int i = 0; i < 8; ++i) {
		bool v[8];
		v[0] = sum[i];                   // ADD
		v[1] = sum[i];                   // SUB
		v[2] = AND(a[i], b[i]);          // AND
		v[3] = OR(a[i], b[i]);           // OR
		v[4] = XOR(a[i], b[i]);          // XOR
		v[5] = NOT(a[i]);                // NOT
		v[6] = shl[i];                   // SHL
		v[7] = shr[i];                   // SHR
		y[i] = mux8(op2, op1, op0, v);
	}

	// carry candidates: adder carry for ADD/SUB, shifted-out bit for SHL/SHR
	bool cv[8] = { co, co, false, false, false, false, a[7], a[0] };
	*c = mux8(op2, op1, op0, cv);

	// zero flag = NOR of all result bits
	bool any = false;
	for (int i = 0; i < 8; ++i) any = OR(any, y[i]);
	*z = NOT(any);
}
