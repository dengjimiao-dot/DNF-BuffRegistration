#include "NativeBuff38CodeSeeds.h"
#include "NativeItemConditionImage.h"
#include "NativeSetCountImage.h"
#include "NativeSetAccessImage.h"
#include "NativeActorQualificationImage.h"
#include "NativeActorConditionImage.h"
#include "NativeLevelModeProgram.h"
#include <array>
#include <algorithm>
#include <new>
namespace buffreg::client {
Buff38CodeSeedReadCode CaptureNativeBuff38CodeSeeds(NativeBuff38IdentityBlock read,Buff38EquipmentCodeSeeds& output){
 using Code=Buff38CodeSeedReadCode;output={};if(!read)return Code::InvalidReader;
 try{
  Buff38EquipmentCodeSeeds captured;std::vector<unsigned char> enumeration,item,event;
  struct Source {std::uintptr_t address;std::size_t size;std::vector<unsigned char>* bytes;std::size_t offset=0;};
  const std::array<Source,10> sources{{{0x19b87a0,0x33c,&enumeration},{0x19b7ce0,0xcc,&item},{0x169be40,0x610,&captured.item.condition},{0x16a6160,0x389,&captured.item.count},{0x16a9280,0x170,&captured.item.sets},{0x16aa830,0x22,&captured.item.sets,0x170},{0x17b2a40,0xe7,&event},{0x1803ae0,0x234,&captured.actor.qualification},{0x17fa1d0,0xbb8,&captured.actor.condition},{0x1836d50,0xa1,&captured.levelFinalizer}}};
  // Getter and dispatcher live at separate addresses; preserve the joined image layout.
  for(const auto& source:sources){source.bytes->resize(source.offset+source.size);if(!read(source.address,source.bytes->data()+source.offset,source.size))return Code::ReadFailed;}
  // These builders only generate data. Dummy relocation addresses are never
  // dereferenced/executed; validation reuses the original full-body hashes and
  // instruction layouts rather than accepting an entry-prefix check alone.
  if(BuildNativeItemConditionImage(captured.item.condition,0x100000,0x300000,0x500000).status!=SetCountImageStatus::Ready ||
   BuildNativeSetCountImage(captured.item.count,0x100000,0x300000,0x500000,0x600000,0x700000).status!=SetCountImageStatus::Ready ||
   BuildNativeSetAccessImage(captured.item.sets,0x200000,0x500000,0x600000).status!=SetCountImageStatus::Ready ||
   BuildNativeActorQualificationImage(captured.actor.qualification,0x400000,0x700000,0x900000,0x300000).status!=SetCountImageStatus::Ready ||
   BuildNativeActorConditionImage(captured.actor.condition,0x300000,0x700000,0x800000).status!=SetCountImageStatus::Ready)return Code::IncompatibleCode;
  captured.parameters=BuildWin32NativeParameterProgram(enumeration,item);captured.events=BuildWin32NativeEventProgram(event);
  if(!captured.parameters || !captured.events || !BuildNativeLevelModeProgram(captured.levelFinalizer,NativeLevelModeSnapshot{}))return Code::IncompatibleCode;
  for(const auto& source:sources){std::vector<unsigned char> after(source.size);if(!read(source.address,after.data(),after.size()))return Code::ReadFailed;if(!std::equal(after.begin(),after.end(),source.bytes->begin()+source.offset))return Code::ChangedDuringRead;}
  output=std::move(captured);return Code::Ready;
 }catch(const std::bad_alloc&){return Code::AllocationFailed;}
 catch(...){return Code::ReadFailed;}
}
}
