#pragma once
#include <array>
#include <cstdint>
namespace buffreg::client::inventory::enchantprofile {
constexpr unsigned Origin=0x189739d,Size=502;
constexpr std::array<unsigned char,32> Hash={0x86,0xff,0xe1,0x23,0x95,0x8c,0x5c,0x46,0x8e,0x59,0xd0,0x95,0xe5,0x72,0x2c,0x1b,0xd5,0xe7,0x62,0xb1,0xc6,0x17,0x23,0xa4,0x20,0x2c,0x2d,0x26,0xae,0xa4,0xf6,0x32};
struct Relative {unsigned offset,length;std::uint32_t target;bool call;};
constexpr std::array<Relative,48> Relatives={{
{14,6,0x18975dd,false},
{47,2,0x189740c,false},
{68,5,0x27bc0f0,true},
{73,2,0x1897416,false},
{80,5,0x27bc160,true},
{85,2,0x1897416,false},
{92,5,0x27bc1d0,true},
{97,2,0x1897416,false},
{104,5,0x27bc240,true},
{109,2,0x1897416,false},
{116,5,0x27bc390,true},
{125,6,0x18975dd,false},
{158,2,0x189747b,false},
{179,5,0x27bc0f0,true},
{184,2,0x1897485,false},
{191,5,0x27bc160,true},
{196,2,0x1897485,false},
{203,5,0x27bc1d0,true},
{208,2,0x1897485,false},
{215,5,0x27bc240,true},
{220,2,0x1897485,false},
{227,5,0x27bc390,true},
{244,5,0x2752a80,true},
{251,6,0x18975dd,false},
{269,6,0x18975dd,false},
{304,2,0x189750d,false},
{325,5,0x27bc0f0,true},
{330,2,0x1897517,false},
{337,5,0x27bc160,true},
{342,2,0x1897517,false},
{349,5,0x27bc1d0,true},
{354,2,0x1897517,false},
{361,5,0x27bc240,true},
{366,2,0x1897517,false},
{373,5,0x27bc390,true},
{407,2,0x1897574,false},
{428,5,0x27bc0f0,true},
{433,2,0x189757e,false},
{440,5,0x27bc160,true},
{445,2,0x189757e,false},
{452,5,0x27bc1d0,true},
{457,2,0x189757e,false},
{464,5,0x27bc240,true},
{469,2,0x189757e,false},
{476,5,0x27bc390,true},
{486,5,0x1a78eb0,true},
{498,2,0x18975dd,false},
{500,2,0x18975d4,false},
}};
struct JumpTable {unsigned instruction;std::array<std::uint32_t,5> targets;};
constexpr std::array<JumpTable,4> Jumps={{
{56,{{0x18973dc,0x18973e8,0x18973f4,0x1897400,0x189740c}}},
{167,{{0x189744b,0x1897457,0x1897463,0x189746f,0x189747b}}},
{313,{{0x18974dd,0x18974e9,0x18974f5,0x1897501,0x189750d}}},
{416,{{0x1897544,0x1897550,0x189755c,0x1897568,0x1897574}}},
}};
struct Selector {unsigned instruction;std::array<unsigned char,13> values;};
constexpr std::array<Selector,4> Selectors={{
{49,{{0,4,4,4,1,4,4,4,2,4,4,4,3}}},
{160,{{0,4,4,4,1,4,4,4,2,4,4,4,3}}},
{306,{{0,4,4,4,1,4,4,4,2,4,4,4,3}}},
{409,{{0,4,4,4,1,4,4,4,2,4,4,4,3}}},
}};
}
