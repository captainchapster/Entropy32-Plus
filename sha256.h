/*
 * Minimal, self-contained SHA-256 implementation for AVR.
 * Standard FIPS 180-4 algorithm - no external library dependency.
 */
#ifndef SHA256_H
#define SHA256_H

#include <stdint.h>
#include <string.h>

// Zeroes n bytes at p. Writing through a volatile pointer stops the
// compiler from deleting the stores as "dead". A plain memset() on a
// local buffer that is never read again is exactly what -Os/-flto removes;
// avr-gcc 7.3 was confirmed to drop such wipes in generatePhrase().
static inline void secureZero(void* p, size_t n) {
  volatile uint8_t* v = (volatile uint8_t*)p;
  while (n--) *v++ = 0;
}

class SHA256 {
  public:
    SHA256();
    void update(const uint8_t* data, size_t len);
    // Writes the digest, then wipes the object's internal state (chaining
    // values, buffered input, length), since that state can contain or
    // reveal the hashed secret. The object is single-use after this.
    void finalize(uint8_t hash[32]);

  private:
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t  buffer[64];
    uint8_t  bufferLen;
    void transform(const uint8_t block[64]);
};

#endif
