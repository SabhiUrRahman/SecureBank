#ifndef SHA256_H
#define SHA256_H

#include <string>

// SHA-256, written from scratch following the official standard (FIPS 180-4).
// It turns any text into a 256-bit fingerprint: change one letter and the
// fingerprint changes completely, and nobody can work backwards from it.
// tests/tests.cpp checks it against the standard's published test vectors.

std::string sha256Raw(const std::string& data);   // 32 raw bytes
std::string sha256Hex(const std::string& data);   // the same, as 64 hex characters
std::string toHexString(const std::string& bytes);

#endif
