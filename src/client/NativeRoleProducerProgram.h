#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <vector>
namespace buffreg::client {
struct NativeRoleProducerBindings {std::uintptr_t owner=0,base=0,instance=0,set=0,skill=0,tail=0,row=0,managerAttribute=0;};
struct NativeRoleProducerProgram {
 std::uintptr_t item=0,instance=0,set=0,manager=0;std::shared_ptr<const void> lease;
 explicit operator bool()const noexcept{return item && instance && set && manager && lease;}
};
// Owns four private RX copies. This builder does not invoke a game method or
// establish actor/item/metadata retention; caller must provide scoped callbacks.
NativeRoleProducerProgram BuildNativeRoleProducerProgram(const std::array<std::vector<unsigned char>,4>&,const NativeRoleProducerBindings&,std::uintptr_t preferred=0);
}
