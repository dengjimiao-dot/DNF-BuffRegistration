#pragma once
#include "../core/RegistrationModel.h"
namespace buffreg::client {
enum class RecordActorRegister {Esi,Ebx,Edi};
struct BuffRecordLevelSite {SkillKey skill;std::uintptr_t returnAddress;RecordActorRegister reg;unsigned ownerOffset=0,childOffset=0;};
// These register meanings are taken from each original native Record caller.
// Parent contexts pass their actual caster at +24, even before the new Buff
// has been attached. No naked pointer scan or job-only matching is used.
inline constexpr BuffRecordLevelSite BuffRecordLevelSites[]={
 {{1,36},0x1e93af2,RecordActorRegister::Esi},
 {{0,38},0x2081b0b,RecordActorRegister::Esi},
 {{0,40},0x2081daf,RecordActorRegister::Esi},
 {{0,52},0x2082509,RecordActorRegister::Esi},
 {{11,14},0xd5b90f,RecordActorRegister::Esi,0x24,0xb8},
 {{11,84},0xd28c3d,RecordActorRegister::Esi,0x24,0xe4},
 {{11,32},0xd54e55,RecordActorRegister::Esi,0x24,0xac},
 {{11,35},0xd9549f,RecordActorRegister::Esi,0x24,0xa8},
 // Protected callers: archived native replays prove ESI is the caster for
 // both jobs; the new effect has not yet been attached at this entry.
 {{2,46},0x54de508,RecordActorRegister::Esi},
 {{5,46},0x54de508,RecordActorRegister::Esi},
 {{2,60},0x5555de1,RecordActorRegister::Esi},
 {{5,60},0x5555de1,RecordActorRegister::Esi},
 {{2,62},0x5555de1,RecordActorRegister::Esi},
 {{5,62},0x5555de1,RecordActorRegister::Esi},
 {{8,28},0x728184,RecordActorRegister::Esi,0x24,0xac},
 {{8,31},0x698759,RecordActorRegister::Esi,0x24,0xa8},
 {{7,36},0x1e24a5c,RecordActorRegister::Esi},
 {{7,37},0x1e239df,RecordActorRegister::Esi},
 {{1,37},0x1ea3687,RecordActorRegister::Esi},
 {{1,38},0x1ea3982,RecordActorRegister::Esi},
 {{3,41},0x1febeb5,RecordActorRegister::Ebx},
 {{3,41},0x1fec055,RecordActorRegister::Ebx},
 {{4,35},0x2011e87,RecordActorRegister::Esi},
 {{4,47},0x200fbc6,RecordActorRegister::Esi},
 {{4,48},0x200fdf4,RecordActorRegister::Esi},
 {{4,131},0xdd051a,RecordActorRegister::Esi},
 {{6,101},0x851859,RecordActorRegister::Esi,0x24,0xa8},
 {{12,80},0xbbc717,RecordActorRegister::Esi,0x24,0xa8},
 {{12,41},0xc13919,RecordActorRegister::Edi,0x24},
 {{12,41},0xc13d5e,RecordActorRegister::Edi,0x24},
 {{13,11},0x560575,RecordActorRegister::Esi,0x24},
 {{13,56},0x56c9a9,RecordActorRegister::Esi,0x24},
 {{13,56},0x210b266,RecordActorRegister::Esi},
};
}
