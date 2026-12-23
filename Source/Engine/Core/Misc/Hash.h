#pragma once

#include <functional>
#include <span>

// Folds Value into Seed. Same mixing as boost::hash_combine, using the 64-bit golden ratio constant.
template<typename T>
void HashCombine(size_t& Seed, const T& Value)
{
    constexpr uint64 GoldenRatioConstant = 0x9E3779B97F4A7C15ull;

    Seed ^= std::hash<T>{}(Value) + GoldenRatioConstant + (Seed << 6) + (Seed >> 2);
}

inline uint64 HashBytesFNV1a(const std::span<const uint8> Bytes, uint64 Hash = 0xCBF29CE484222325ull)
{
    for (const uint8 Byte : Bytes)
        Hash = (Hash ^ Byte) * 0x100000001B3ull;

    return Hash;
}
