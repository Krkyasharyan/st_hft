#include "utils.h"

// static inline int64_t zigZagDecode64(uint64_t val)
// {
//     return (val >> 1) ^ -static_cast<int64_t>(val & 1);
// }


// uint64_t decodeVarint(const uint8_t*& ptr, size_t& remaining)
// {
//     // Google protobuf-like varint decoding
//     // Up to 10 bytes for a 64-bit value
//     uint64_t result = 0;
//     int shift = 0;
//     for (int i = 0; i < 10; ++i) {
//         if (remaining == 0) {
//             ok = false;
//             return 0;
//         }
//         uint8_t byte = *ptr++;
//         remaining--;

//         result |= (uint64_t)(byte & 0x7F) << shift;
//         if ((byte & 0x80) == 0) {
//             ok = true;
//             return result;
//         }
//         shift += 7;
//     }
//     // If we get here, we never saw a terminating byte
//     return 0;
// }

int64_t decodeVint(const uint8_t*& ptr, size_t& remaining)
{
    uint64_t result = 0;
    int shift = 0;
    for (int i = 0; i < 10; ++i) {
        if (remaining == 0) {
            return 0;
        }
        uint8_t byte = *ptr++;
        remaining--;

        result |= (uint64_t)(byte & 0x7F) << shift;
        if ((byte & 0x80) == 0) {
            return (result >> 1) ^ -static_cast<int64_t>(result & 1);
        }
        shift += 7;
    }
    // If we get here, we never saw a terminating byte
    return 0;
}

// uint16_t readU16(const uint8_t* p)
// {
//     // Little-endian
//     return (uint16_t)p[0]
//          | ((uint16_t)p[1] << 8);
// }

uint16_t breadU16(const uint8_t* p)
{
    // Big-endian
    return (static_cast<uint16_t>(p[0]) << 8) | p[1];
}

// uint32_t readU32(const uint8_t* p)
// {
//     return (uint32_t)p[0]
//          | ((uint32_t)p[1] << 8)
//          | ((uint32_t)p[2] << 16)
//          | ((uint32_t)p[3] << 24);
// }

uint32_t breadU32(const uint8_t* p)
{
    return (static_cast<uint32_t>(p[0]) << 24)
         | ((uint32_t)p[1] << 16)
         | ((uint32_t)p[2] << 8)
         | p[3];
}

// uint64_t readU64(const uint8_t* p)
// {
//     return (uint64_t)p[0]
//          | ((uint64_t)p[1] << 8)
//          | ((uint64_t)p[2] << 16)
//          | ((uint64_t)p[3] << 24)
//          | ((uint64_t)p[4] << 32)
//          | ((uint64_t)p[5] << 40)
//          | ((uint64_t)p[6] << 48)
//          | ((uint64_t)p[7] << 56);
// }
    

uint16_t readU16(const uint8_t* p)
{
    return *reinterpret_cast<const uint16_t*>(p);
}

uint32_t readU32(const uint8_t* p)
{
    return *reinterpret_cast<const uint32_t*>(p);
}

uint64_t readU64(const uint8_t* p)
{
    return *reinterpret_cast<const uint64_t*>(p);
}
