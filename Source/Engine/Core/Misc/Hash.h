#pragma once

#include <functional>

// Folds Value into Seed. Same mixing as boost::hash_combine, using the 64-bit golden ratio constant.
template<typename T>
void HashCombine(size_t& Seed, const T& Value)
{
    constexpr uint64 GoldenRatioConstant = 0x9E3779B97F4A7C15ull;

    Seed ^= std::hash<T>{}(Value) + GoldenRatioConstant + (Seed << 6) + (Seed >> 2);
}
