#pragma once
#include <cstdint>
#include <functional>
namespace buffreg::client::inventory {
// Supplied by the current game-thread host. Check the same character and local
// read epoch before/after observation. No network, UID or inventory mirror involved.
using NativeReadValidation=std::function<bool(std::uint64_t roleEpoch,std::uint64_t readEpoch)>;
inline bool ValidateNativeRead(const NativeReadValidation& check,std::uint64_t role,std::uint64_t read) noexcept {
    if (!check || !role || !read) return false;
    try {return check(role,read);} catch (...) {return false;}
}
}
