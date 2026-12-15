#ifndef UTILS_H
#define UTILS_H

#include <stdint.h>

bool parse_u32(const char *str, uint32_t min, uint32_t max, uint32_t *out);

#endif // UTILS_H