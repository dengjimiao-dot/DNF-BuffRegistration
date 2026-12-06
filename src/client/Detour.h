#pragma once
#include <cstdint>
#include <cstddef>
#include <memory>
namespace buffreg::client {
struct Detour {
 std::uintptr_t target=0;void* bridge=nullptr;unsigned length=0;unsigned char original[16]{};bool installed=false;
 std::shared_ptr<const void> bridgeLease;
 bool Install(std::uintptr_t address,void* callback,unsigned count);
 bool Restore() noexcept;
};
}
