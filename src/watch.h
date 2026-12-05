#pragma once
#include <cstdint>

namespace watch {

void init();
void set(uintptr_t a0, uintptr_t a1, uintptr_t a2 = 0, int off2 = 0x164);
bool active2();
bool active();
int hits(uintptr_t* out, int max);
bool hit_write(int i);
unsigned long long writes();
int sources(uintptr_t* out, int max);
unsigned long long count();

}
