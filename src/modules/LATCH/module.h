#pragma once
void* LATCH_Create(bool q0);
bool LATCH(void* hLatch, bool w, bool di);
bool LATCH_Free(void* hLatch);
