#include "hash.h"

#define FNV_PRIME_64  0x100000001b3ULL
#define FNV_OFFSET_64 0xcbf29ce484222325ULL
#define SHIMOKITA_PRIME_64  1145141ULL
#define SHIMOKITA_OFFSET_64 1145141919810ULL

static uint64_t hash_str(const char *str) {
    uint64_t h = SHIMOKITA_OFFSET_64;
    for (const unsigned char *p = (const unsigned char *)str; *p; ++p) {
        h ^= *p;
        h *= SHIMOKITA_PRIME_64;
    }
    return h;
}
