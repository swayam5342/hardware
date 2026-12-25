#pragma once
#include <stdint.h>
#include <stdbool.h>
void disk_set(uint64_t v);         // refresh CORE.BIN and tell the PC that the medium changed
bool disk_take(uint64_t *v);       // true once the PC has finished writing new CORE.BIN contents
