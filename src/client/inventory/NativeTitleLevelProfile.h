#pragma once
#include <array>
#include <cstdint>
namespace buffreg::client::inventory::titleprofile {
constexpr unsigned Origin=0x18970d0,Size=717;
constexpr std::array<unsigned char,32> Hash={0x3e,0x66,0x7c,0x66,0xa4,0x72,0xb0,0x8a,0xf3,0xa5,0x67,0xa0,0x2d,0x3d,0x18,0x9c,0xc2,0x1f,0xde,0xd1,0xdf,0x14,0xa1,0xc7,0xde,0xd5,0xb4,0xf0,0x24,0x19,0xc6,0x65};
struct Relative {unsigned offset,length;std::uint32_t target;bool call;};
constexpr std::array<Relative,49> Relatives={{
{17,6,0x189739d,false},
{43,6,0x189739d,false},
{49,5,0x1102c30,true},
{56,6,0x189739d,false},
{62,5,0x1102c30,true},
{69,5,0x163d0c0,true},
{76,6,0x189739d,false},
{131,5,0x2bc7e10,true},
{138,6,0x18975dd,false},
{184,5,0x1895330,true},
{191,5,0x1871860,true},
{208,5,0x423460,true},
{218,6,0x1897669,false},
{258,6,0x1897327,false},
{285,5,0x19d2bc0,true},
{295,6,0x189731b,false},
{304,5,0x2919740,true},
{328,2,0x1897270,false},
{355,5,0x27bbbe0,true},
{360,2,0x1897280,false},
{373,5,0x27bbca0,true},
{378,2,0x1897280,false},
{391,5,0x27bbd50,true},
{396,2,0x1897280,false},
{409,5,0x27bbe10,true},
{414,2,0x1897280,false},
{427,5,0x27bba60,true},
{447,2,0x18972e7,false},
{474,5,0x27bbbe0,true},
{479,2,0x18972f7,false},
{492,5,0x27bbca0,true},
{497,2,0x18972f7,false},
{510,5,0x27bbd50,true},
{515,2,0x18972f7,false},
{528,5,0x27bbe10,true},
{533,2,0x18972f7,false},
{546,5,0x27bba60,true},
{558,5,0x10883c0,true},
{570,5,0x27bc0e0,true},
{582,5,0x27bc0e0,true},
{593,6,0x18971e0,false},
{606,5,0x184ea50,true},
{625,2,0x189737e,false},
{635,2,0x1897375,false},
{647,5,0x27bc0e0,true},
{659,5,0x27bc0e0,true},
{672,2,0x1897350,false},
{678,5,0x2c5f77e,true},
{706,5,0x2c5f77e,true},
}};
struct JumpTable {unsigned instruction;std::array<std::uint32_t,5> targets;};
constexpr std::array<JumpTable,2> Jumps={{
{337,{{0x1897228,0x189723a,0x189724c,0x189725e,0x1897270}}},
{456,{{0x189729f,0x18972b1,0x18972c3,0x18972d5,0x18972e7}}},
}};
struct Selector {unsigned instruction;std::array<unsigned char,13> values;};
constexpr std::array<Selector,2> Selectors={{
{330,{{0,4,4,4,1,4,4,4,2,4,4,4,3}}},
{449,{{0,4,4,4,1,4,4,4,2,4,4,4,3}}},
}};
}
