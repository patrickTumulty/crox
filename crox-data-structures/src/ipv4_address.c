
#include "ipv4_address.h"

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

ipv4_address_t ipv4_address_from_string(const char *ip_str)
{
    unsigned int a, b, c, d;
    int len = 0;

    // %u matches unsigned ints; %n stores the number of characters read so far
    if (sscanf(ip_str, "%u.%u.%u.%u%n", &a, &b, &c, &d, &len) != 4)
    {
        return (ipv4_address_t){0};
    }

    // Ensure the entire string was consumed (no trailing characters)
    if (ip_str[len] != '\0')
    {
        return (ipv4_address_t){0};
    }

    // Validate octet bounds (0-255)
    if (a > 255 || b > 255 || c > 255 || d > 255)
    {
        return (ipv4_address_t){0};
    }

    ipv4_address_t addr = {0};

    addr.o3 = (uint8_t)a;
    addr.o2 = (uint8_t)b;
    addr.o1 = (uint8_t)c;
    addr.o0 = (uint8_t)d;

    return addr;
}
