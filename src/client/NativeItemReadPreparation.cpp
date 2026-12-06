#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "NativeItemReadPreparation.h"
namespace buffreg::client {
namespace {
struct SourceLifetime {std::shared_ptr<const void> item,actor;};
bool Current(const NativeItemReadInput& input)noexcept{try{return input.current && input.current();}catch(...){return false;}}
bool Holder(std::uintptr_t item,std::uintptr_t& holder)noexcept{
 __try{if(!item || item>0xffffffffu-0x10b8)return false;std::memcpy(&holder,reinterpret_cast<const void*>(item+0x10b4),4);return true;}
 __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool Supported(const NativeItemReadInput& input,const NativeParameterCalls& calls)noexcept{
 return input.worn?calls.SupportedWorn(input.item,*input.worn):calls.Supported(input.item,input.selected);
}
bool Same(const NativeItemReadInput& input,const NativeParameterCalls& calls,std::uintptr_t holder)noexcept{
 std::uintptr_t now=0;return Current(input) && Supported(input,calls) && Holder(input.item,now) && now==holder;
}
}
NativeItemPreparation PrepareNativeItemRead(const NativeItemReadInput& input,const NativeItemReadSeeds& seeds,
 std::uint32_t generation,const NativeParameterCalls& calls,inventory::NativeSetAttributeLookup& lookup,inventory::NativeAttributeSnapshotter& pool){
 if(!input.item || input.actor<0x10000 || !input.current)return {};
 if(input.worn){if(input.worn->position>=32)return {};}
 else{const auto slot=EquippedPosition(input.selected.slot);if(!input.selected.readSucceeded || !input.selected.eligible || slot<0 || slot>=32)return {};}
 if((!input.itemLease || !input.actorLease) && !input.nativeCallBorrowed)return {NativeItemPrepareCode::UnownedSource,{}};
 if(!Current(input))return {NativeItemPrepareCode::StaleContext,{}};
 if(!Supported(input,calls))return {NativeItemPrepareCode::UnsupportedSource,{}};
 std::uintptr_t holder=0;if(!Holder(input.item,holder))return {NativeItemPrepareCode::UnsupportedSource,{}};
 try{
  auto bank=inventory::CaptureNativeSetAttributeBank(lookup,pool,holder);
  if(bank.code!=inventory::SetBankCode::Ready || !bank.bank)return {NativeItemPrepareCode::SetCaptureFailed,{},bank.code,bank.failedCount};
  if(!Same(input,calls,holder))return {NativeItemPrepareCode::StaleContext,{}};
  auto program=BuildWin32NativeItemReadProgram(seeds.condition,seeds.count,seeds.sets,static_cast<std::uint32_t>(input.actor),generation);
  if(!program)return {NativeItemPrepareCode::IncompatibleCode,{}};
  if(!Same(input,calls,holder))return {NativeItemPrepareCode::StaleContext,{}};
  std::shared_ptr<const void> hold;if(input.itemLease)hold=std::make_shared<const SourceLifetime>(SourceLifetime{input.itemLease,input.actorLease});
  HeldParameterItem prepared{input.item,program.condition,hold,program.lease,program.sets,program.lease,std::move(bank.bank)};
  prepared.nativeCallBorrowed=input.nativeCallBorrowed;return {NativeItemPrepareCode::Ready,std::move(prepared),inventory::SetBankCode::Ready,0};
 }catch(...){return {NativeItemPrepareCode::PreparationFailed,{}};}
}
}
