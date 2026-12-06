#pragma once
#include "NativeActorQualificationProgram.h"
#include "NativePreparation.h"
#include <limits>
#include <thread>
namespace buffreg::client {
enum class NativeActorLevelStateCode {Ready,InvalidInput,WrongThread,StaleContext,CaptureFailed,NativeFault};
struct NativeActorLevelStateRows {
 NativeActorLevelStateCode code=NativeActorLevelStateCode::InvalidInput;
 std::uintptr_t actor=0,sourceSkill=0;std::uint64_t revision=0;
 NativeLevelSource rows;
 inventory::AttributeCaptureCode copyCode=inventory::AttributeCaptureCode::Disabled;
};
//557C is the role's ALREADY RECORDED level state, including equipment-event
// outputs. Do not classify it as equipment-free, reconstruct events or reroll it.
// The validated reader supplies retained ownership or an explicit synchronous
// native-call borrow, plus the current-generation check;
// this function does not create that hold or certify a complete level baseline.
class NativeActorLevelStateRowsReader {
 const std::thread::id owner_=std::this_thread::get_id();
 NativeActorLevelStateRowsReader()=default;
 friend std::unique_ptr<NativeActorLevelStateRowsReader> OpenNativeActorLevelStateRowsReader();
public:
 NativeActorLevelStateRows Capture(const NativeActorQualificationInput& supplied,std::uintptr_t sourceSkill,std::uint64_t revision,
 inventory::NativeAttributeSnapshotter& snapshots)const{
 if(std::this_thread::get_id()!=owner_)return {NativeActorLevelStateCode::WrongThread};
 using Code=NativeActorLevelStateCode;
 try{
  const auto input=supplied;
  if(input.actor<0x10000 || input.actor>std::numeric_limits<std::uintptr_t>::max()-0x558c || sourceSkill<0x10000 || !revision ||
   (!input.actorLease && !input.nativeCallBorrowed) || !input.generation || !input.flag || !input.current)return {};
  if(!input.current())return {Code::StaleContext};
  auto copied=snapshots.CaptureLevelRows(input.actor+0x557c);
  if(copied.code!=inventory::AttributeCaptureCode::Ready || !copied.snapshot){NativeActorLevelStateRows result;result.code=copied.code==inventory::AttributeCaptureCode::NativeFault?Code::NativeFault:Code::CaptureFailed;result.copyCode=copied.code;return result;}
  if(!input.current())return {Code::StaleContext};
  NativeActorLevelStateRows result;result.code=Code::Ready;result.actor=input.actor;result.sourceSkill=sourceSkill;result.revision=revision;result.copyCode=copied.code;
  result.rows=NativeLevelSource::Rows(copied.snapshot.address+0x568,std::move(copied.snapshot.lease));return result;
 }catch(...){return {Code::CaptureFailed};}
 }
};
// Checks actual supported actor-vector writer and ordered consumer code windows.
// No constructor/copy/native skill function is called by Open.
std::unique_ptr<NativeActorLevelStateRowsReader> OpenNativeActorLevelStateRowsReader();
}
