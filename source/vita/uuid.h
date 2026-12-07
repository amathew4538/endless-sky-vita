// Converted from libuuid
#ifdef ES_VITA

#ifndef _VITA_UUID_H
#define _VITA_UUID_H

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <psp2/kernel/rng.h>

typedef unsigned char uuid_t[16];

#ifdef __cplusplus
extern "C" {
#endif

static inline int uuid_parse(const char *in, uuid_t uu) {
    unsigned int val[16];
    if (sscanf(in, "%2x%2x%2x%2x-%2x%2x-%2x%2x-%2x%2x-%2x%2x%2x%2x%2x%2x",
               &val[0], &val[1], &val[2], &val[3],
               &val[4], &val[5],
               &val[6], &val[7],
               &val[8], &val[9],
               &val[10], &val[11], &val[12], &val[13], &val[14], &val[15]) != 16) {
        return -1;
    }
    for (int i = 0; i < 16; i++) {
        uu[i] = static_cast<unsigned char>(val[i]);
    }
    return 0;
}

static inline int uuid_is_null(const uuid_t uu) {
    for (int i = 0; i < 16; i++) {
        if (uu[i] != 0) return 0;
    }
    return 1;
}

static inline void uuid_unparse_lower(const uuid_t uu, char *out) {
    sprintf(out, "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
            uu[0], uu[1], uu[2], uu[3],
            uu[4], uu[5],
            uu[6], uu[7],
            uu[8], uu[9],
            uu[10], uu[11], uu[12], uu[13], uu[14], uu[15]);
}

static inline int uuid_compare(const uuid_t uu1, const uuid_t uu2) {
    return memcmp(uu1, uu2, sizeof(uuid_t));
}

static inline void uuid_copy(uuid_t dst, const uuid_t src) {
    memcpy(dst, src, sizeof(uuid_t));
}

static inline void uuid_generate_random(uuid_t out) {
    sceKernelGetRandomNumber(out, 16);
    out[6] = (out[6] & 0x0F) | 0x40; // Version 4
    out[8] = (out[8] & 0x3F) | 0x80; // Variant RFC 4122
}

#ifdef __cplusplus
}
#endif

#endif // _VITA_UUID_H
#endif // ES_VITA
