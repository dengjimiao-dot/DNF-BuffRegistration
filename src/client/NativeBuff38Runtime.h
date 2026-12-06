#pragma once
#include "NativeBuff38GameSources.h"
#include "NativeBuff38RoleBinding.h"
#include "NativeRoleRows.h"
namespace buffreg::client {
struct Buff38NativePrograms {
 NativeSlotProgram slots;NativeRoleProducerProgram roles;NativeRoleRowProgram rows;
 inventory::NativeExtraLevelProgram extra,enchant;inventory::NativeTitleLevelProgram title;
 explicit operator bool()const noexcept{return slots && roles && rows && extra && enchant && title;}
};
// Build owned programs from known native bodies, before installing hooks.
bool CaptureBuff38NativePrograms(NativeBuff38IdentityBlock,Buff38NativePrograms&);
struct NativeBuff38RuntimeOptions {
 std::filesystem::path profiles,layout;std::string realm,account;
 NativeBuff38IdentityBlock block=nullptr;NativeObservedRebuildReader observed=nullptr;
 std::shared_ptr<const Buff38EquipmentCodeSeeds> code;Buff38NativePrograms programs;
 Buff38NativeDiagnostic diagnostic;
 std::uintptr_t parameterBridge=0,eventBridge=0;std::shared_ptr<const void> parameterBridgeLease,eventBridgeLease;
};
// Created lazily by the original target cast callback, never by DllMain/init thread.
class NativeBuff38Runtime {
 struct State;std::unique_ptr<State> state_;
 explicit NativeBuff38Runtime(std::unique_ptr<State>);
public:
 static std::unique_ptr<NativeBuff38Runtime> Open(NativeBuff38RuntimeOptions,SkillOps&);
 ~NativeBuff38Runtime();
 bool Bind()noexcept;bool TickUi(bool toggle=false)noexcept;bool Collect()noexcept;bool Stop()noexcept;
 ui::WindowStatus UiStatus()const noexcept;
 Buff38Host& Host()noexcept;NativeBuff38RoleBinding& Role()noexcept;
};
}
