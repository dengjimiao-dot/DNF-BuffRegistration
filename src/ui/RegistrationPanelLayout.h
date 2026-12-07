#pragma once
#include "core/RegistrationModel.h"
namespace buffreg::ui {
inline constexpr int FirstItem=1000,FirstLabel=1100,FirstState=1200;
inline constexpr int Help=26,SkillCaption=25,FirstSkill=5000,SkillControlCount=41;
inline constexpr int FirstBackground=4000;
inline constexpr const char* Instructions="装备拖动到对应槽位进行登记，点击槽位清空对应槽位。\n登记装备需留在背包内生效。";
// Legacy storage keeps its IDs; aura-skin is no longer a visible or editable cell.
inline constexpr int SlotCount=static_cast<int>(::buffreg::Slot::AvatarAuraSkin);
inline constexpr int NormalizeRegistrationControl(int id) noexcept {
 return id>=FirstBackground && id<FirstBackground+SlotCount ? FirstItem+id-FirstBackground : id;
}
}
