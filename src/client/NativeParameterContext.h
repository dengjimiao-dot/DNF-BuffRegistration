#pragma once
#include <cstdint>
namespace buffreg::client {
// Immutable prepared native context. Concrete construction validates held sources
// and owns generated code/callback data; no entry is loaded from player config.
class NativeParameterContext {
public:
 virtual ~NativeParameterContext()=default;
 virtual bool WeaponKind(unsigned&)const noexcept{return false;}
 virtual bool CastEligible()const noexcept{return true;}
 virtual bool Matches(std::uintptr_t actor,std::uintptr_t source,std::uint64_t revision)const noexcept=0;
 virtual std::uintptr_t Entry()const noexcept=0;
 virtual float Enumerate(std::uintptr_t skill,std::uintptr_t actor,float value,unsigned column,unsigned job,unsigned id,unsigned phase)const=0;
};
}
