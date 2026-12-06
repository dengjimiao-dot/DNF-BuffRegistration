#pragma once
#include "NativePreparation.h"
#include "NativeControlSkill.h"
#include <array>
namespace buffreg::client {
// Both level-control and selected-level work objects stay outside parameter
// getters. The original skill remains the native parameter receiver.
class Win32SkillOps final : public SkillOps {
 bool validated_=false;std::shared_ptr<NativeControlSkillPool> controls_;
 std::uintptr_t rowEntry_=0x184ea50,attributeEntry_=0x184ecd0;
public:
 explicit Win32SkillOps(bool validated):validated_(validated){}
 SkillAllocation NewSkill(std::uintptr_t source) override;
 SkillAllocation NewControlSkill(std::uintptr_t source) override;
 bool CollectControlSkills()noexcept;
 bool StopControlSkills()noexcept;
 void AbandonControlSkills()noexcept;
 ControlSkillDiagnostic ControlDiagnostic()const noexcept;
 unsigned Level(std::uintptr_t skill,unsigned index) override;
 void SetLevel(std::uintptr_t skill,unsigned index,unsigned value) override;
 void AddEquipmentRows(std::uintptr_t skill,std::uintptr_t rows,std::uintptr_t classInfo, unsigned targetId) override;
 void AddEquipmentAttribute(std::uintptr_t skill,std::uintptr_t attribute,std::uintptr_t classInfo, unsigned targetId) override;
 void FinishFallingSoul(std::uintptr_t skill,std::uintptr_t classInfo,std::uintptr_t dependency,std::uintptr_t source) override;
 void FinishEquipmentLevel(std::uintptr_t skill,std::uintptr_t ownedProgram, unsigned targetId) override;
};
}
