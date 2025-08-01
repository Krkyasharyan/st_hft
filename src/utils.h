#ifndef UTILS_H
#define UTILS_H

#include <cstdint>
#include <cstddef>

// /**
//  * Decode a protobuf-style varint from \p ptr (up to 10 bytes).
//  * - Advances \p ptr and decreases \p remaining by the consumed bytes.
//  * - If decoding fails (not enough data or malformed), sets \p ok = false and returns 0.
//  */
// uint64_t decodeVarint(const uint8_t*& ptr, size_t& remaining, bool& ok);

/**
 * Decode a signed \p vint (aka zigzag + varint) from \p ptr.
 * - Also advances \p ptr.
 * - If decoding fails, sets \p ok = false and returns 0.
 */
int64_t decodeVint(const uint8_t*& ptr, size_t& remaining);

/**
 * Read a little-endian 16-bit integer from \p ptr (no pointer advancing).
 */
uint16_t readU16(const uint8_t* ptr);

uint16_t breadU16(const uint8_t* p);

/**
 * Read a little-endian 32-bit integer from \p ptr (no pointer advancing).
 */
uint32_t readU32(const uint8_t* ptr);

uint32_t breadU32(const uint8_t* p);


/**
 * Read a little-endian 64-bit integer from \p ptr (no pointer advancing).
 */
uint64_t readU64(const uint8_t* ptr);

#endif // UTILS_H
