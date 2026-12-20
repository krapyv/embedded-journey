#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

bool parse_u32(const char *str, uint32_t min, uint32_t max, uint32_t *out)
{
    char *endptr = NULL;

    unsigned long val = strtoul(str, &endptr, 10);

    // the range check reject overflow and underflow, so there is no need to check errno
    if ((endptr == str) || (*endptr != '\0') || (val < min) || (val > max))
    {
        return false;
    }

    *out = (uint32_t)val;
    return true;
}