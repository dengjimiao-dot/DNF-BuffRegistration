#pragma once
#include "Buff38Host.h"
#include "NativeBuff38CastRead.h"
#include "ui/RegistrationUiPump.h"
namespace buffreg::client {
bool ReadNativeBuff38RoleBlock(std::uintptr_t,void*,std::size_t)noexcept;
// realm/account are explicit local storage namespaces supplied by the host, not
// account credentials or invented game account IDs. character is the exact UTF8
// native role name. Renaming needs profile migration; no permanent UID claimed.
class NativeBuff38RoleBinding {
 struct Raw {
  std::uintptr_t actor=0,namePointer=0;
  std::array<std::uint16_t,65> name{};unsigned length=0,job=0,grow=0;
 };
 std::string realm_,account_;NativeBuff38IdentityBlock block_;
 const std::thread::id thread_=std::this_thread::get_id();
 Raw observed_;CharacterKey owner_;
 std::uint64_t epoch_=0;bool available_=false,stopped_=false;
 bool Capture(Raw&)const noexcept;
 bool Refresh();
 static bool Same(const Raw&,const Raw&)noexcept;
public:
 NativeBuff38RoleBinding(std::string realm,std::string account,
  NativeBuff38IdentityBlock block=&ReadNativeBuff38RoleBlock);
 bool ReadCast(std::uintptr_t actor,std::uintptr_t skill,Buff38HostRole&);
 bool ReadUi(ui::UiRoleBinding&);
 // Context validation only. Does not hold an item/actor, lock inventory or prove
 // a native ownership guard. Normal host must invalidate on exit/re-entry,
 // including transitions where an allocator reuses the same actor address.
 bool IsCurrent(std::uint64_t roleEpoch,std::uint64_t readEpoch);
 void Invalidate()noexcept;
 bool Stop()noexcept;
};
}
