#pragma once
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

void ALU8(const bool a[8], const bool b[8], const bool op[3], bool cin, bool y[8], bool* z, bool* c);

#ifdef __cplusplus
}
#endif // __cplusplus
