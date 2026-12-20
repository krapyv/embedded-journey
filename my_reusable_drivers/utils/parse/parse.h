#ifndef PARSE_H
#define PARSE_H

#include <stdint.h>

bool parse_u32(const char *str, uint32_t min, uint32_t max, uint32_t *out);

#endif // PARSE_H