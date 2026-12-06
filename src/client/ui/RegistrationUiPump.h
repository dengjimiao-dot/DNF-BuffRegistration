#pragma once
#include "NativeRegistrationBridge.h"
namespace buffreg::client::ui {
struct UiRoleBinding {CharacterKey owner;unsigned job=0,grow=0;std::uint64_t epoch=0;};
struct RegistrationWindowDriver {
 void* context=nullptr;
 WindowStatus (*start)(void*,WindowCallbacks,const wchar_t*)=nullptr;
 bool (*open)(void*)=nullptr;
 void (*toggle)(void*)=nullptr;
 void (*tick)(void*)=nullptr;
 void (*disable)(void*)=nullptr;
};
RegistrationWindowDriver NativeRegistrationWindowDriver() noexcept;
// Explicit normal-host game-thread pump. Owns no window callback context.
// Editor, bridge, store and reader callbacks must outlive a successful Stop().
// Stop must run on the creating game thread before callback owners are destroyed.
// Destroying only this pump does not unregister or destroy those external owners.
// togglePressed is a discrete host shortcut event, never a held-key poll.
class RegistrationUiPump {
 LocalRegistrationController& editor_;NativeRegistrationBridge& bridge_;
 std::function<bool(UiRoleBinding&)> readRole_;std::wstring layout_;RegistrationWindowDriver driver_;
 std::thread::id thread_=std::this_thread::get_id();std::optional<UiRoleBinding> role_;
 bool started_=false,stopped_=false,inside_=false;
 WindowStatus status_=WindowStatus::Dormant;
public:
 RegistrationUiPump(LocalRegistrationController&,NativeRegistrationBridge&,std::function<bool(UiRoleBinding&)>,std::wstring,RegistrationWindowDriver);
 RegistrationUiPump(const RegistrationUiPump&)=delete;
 RegistrationUiPump& operator=(const RegistrationUiPump&)=delete;
 RegistrationUiPump(RegistrationUiPump&&)=delete;
 RegistrationUiPump& operator=(RegistrationUiPump&&)=delete;
 bool Tick(bool togglePressed=false);
 bool Stop() noexcept;
 WindowStatus Status()const noexcept{return status_;}
};
}
