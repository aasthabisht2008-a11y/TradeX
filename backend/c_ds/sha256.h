/* SHA-256 written in C, used for salted password hashes. */
#ifndef TX_SHA256_H
#define TX_SHA256_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void sha256_hex(const unsigned char *msg, size_t len, char out[65]);   /* out = 64 hex chars + NUL */
#ifdef __cplusplus
}
#endif
#endif
