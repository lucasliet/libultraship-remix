#pragma once

#include <cstdint>

namespace Fast {

/* What a resolved vertex address says about itself on a 64-bit host. */
enum class LowAddressClass {
    Host,             // Null or at or above 4 GB: never a leftover of an N64 value.
    SegmentLeftover,  // Inside the N64 segmented range: valid only as registered or module data.
    AmbiguousLow,     // Below 4 GB but above the segments: a low host heap, or a stale token.
};

constexpr uint64_t kLastN64SegmentAddress = 0x0FFFFFFFull;
constexpr uint64_t kFirstAddressAbove4GB = 0x100000000ull;

/**
 * Classifies a resolved vertex address. Windows hands out heap blocks below 4 GB when the system runs without
 * high-entropy ASLR, so a low address alone does not make a pointer invalid.
 * @param address Address after segment and token resolution.
 * @return The class that decides which check the address still needs.
 */
constexpr LowAddressClass ClassifyLowAddress(uint64_t address) {
    if (address == 0 || address >= kFirstAddressAbove4GB) {
        return LowAddressClass::Host;
    }
    if (address <= kLastN64SegmentAddress) {
        return LowAddressClass::SegmentLeftover;
    }
    return LowAddressClass::AmbiguousLow;
}

} // namespace Fast
