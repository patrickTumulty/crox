
#include "ipv4_address.h"

#include <stdbool.h>
#include <stdio.h>

char *ipv4_address_to_string(const ipv4_address_t address, char *buffer, u32 size)
{
    if (buffer == NULL || size == 0)
    {
        return NULL;
    }
    snprintf(buffer, size, "%u.%u.%u.%u", address.o3, address.o2, address.o1, address.o0);
    return buffer;
}

/* Parse one decimal octet at *cursor and advance past it. Parsed by hand
 * rather than with sscanf("%u"), which silently wraps out-of-range values and
 * accepts signs and whitespace. Leading zeros are rejected, as inet_pton()
 * does, because other parsers (e.g. inet_aton()) read them as octal. */
static bool ipv4_parse_octet(const char **cursor, u8 *out)
{
    const char *p = *cursor;
    if (*p < '0' || *p > '9')
        return false;
    if (*p == '0' && p[1] >= '0' && p[1] <= '9')
        return false;

    unsigned int value = 0;
    int digits = 0;
    for (; *p >= '0' && *p <= '9'; p++)
    {
        if (++digits > 3)
            return false;
        value = value * 10 + (unsigned int)(*p - '0');
    }
    if (value > 255)
        return false;

    *out = (u8)value;
    *cursor = p;
    return true;
}

ipv4_address_t ipv4_address_from_string(const char *ip_str)
{
    if (ip_str == NULL)
        return (ipv4_address_t){0};

    const char *cursor = ip_str;
    u8 octets[4];
    for (int i = 0; i < 4; i++)
    {
        if (i > 0 && *cursor++ != '.')
            return (ipv4_address_t){0};
        if (!ipv4_parse_octet(&cursor, &octets[i]))
            return (ipv4_address_t){0};
    }
    if (*cursor != '\0')
        return (ipv4_address_t){0};

    return ipv4(octets[0], octets[1], octets[2], octets[3]);
}
