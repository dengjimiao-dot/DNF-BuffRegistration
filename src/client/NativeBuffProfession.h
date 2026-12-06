#pragma once
#include <array>
#include <cstdint>

namespace buffreg::client {
struct NativeBuffProfession {
    unsigned job;
    std::uintptr_t table;
    std::array<std::uint32_t,3> roleMethods;
    std::uintptr_t accept;
    unsigned sharedJob=~0u;
    bool MatchesJob(unsigned value)const noexcept{return value==job || (sharedJob!=~0u && value==sharedJob);}
};

// Values from the A21 profession constructors and their native method tables.
inline constexpr NativeBuffProfession NativeBuffProfessions[] = {
    {0, 0x3461ff4, {0x1833a90,0x2081980,0x1560a50}, 0x1314660},
    {7, 0x343579c, {0x1833a90,0x1e27a40,0x1de32b0}, 0x1e4c320},
    {1, 0x343cdfc, {0x1833a90,0x1ea2ca0,0x1e80970}, 0x1e7a900},
    {2, 0x3446f74, {0x1833a90,0x1eff0c0,0x1560a50}, 0x466ce0, 5},
    {8, 0x30d7bbc, {0x1833a90,0x1560a40,0x1560a50}, 0x841df0},
    {6, 0x3463994, {0x1833a90,0x2110000,0x1560a50}, 0x1565910},
    {12,0x317a194, {0x1833a90,0x1560a40,0x1560a50}, 0x1565910},
    {13,0x3073fc4, {0x1833a90,0x1560a40,0x1560a50}, 0x466ce0},
    {4, 0x345a50c, {0x1833a90,0x200f980,0x2013410}, 0x20400f0},
    // A21 Avenger-specific actor, verified in ordinary form and native ctor.
    {4, 0x3437284, {0x1833a90,0x1e70580,0x1e705d0}, 0x1e751b0},
    {3, 0x3452de4, {0x1833a90,0x1faa590,0x1560a50}, 0x1565910},
    {11,0x31cdb94, {0x1833a90,0xd97230,0x1560a50}, 0x466ce0},
};
inline const NativeBuffProfession* BuffProfessionForTable(std::uintptr_t table) noexcept {
    for (const auto& profession : NativeBuffProfessions)
        if (profession.table == table) return &profession;
    return nullptr;
}
}
