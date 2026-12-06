#include "NativeSetAttributeBank.h"
#include <stdexcept>
namespace buffreg::client::inventory {
std::uintptr_t NativeSetAttributeBank::Read(std::uintptr_t holder,unsigned count)const{
 if(!holder_ || holder!=holder_ || count>=values_.size() || !values_[count])throw std::runtime_error("Native set selector does not match its frozen holder/count");
 return values_[count].address;
}
SetBankResult CaptureNativeSetAttributeBank(NativeSetAttributeLookup& lookup,NativeAttributeSnapshotter& pool,std::uintptr_t holder){
 std::array<NativeAttributeSnapshot,33> values{};NativeAttributeSnapshot missing;
 if(holder)for(unsigned count=0;count<values.size();++count){
  BorrowedSetAttribute source;try{source=lookup.Find(holder,count);}catch(...){return {SetBankCode::LookupFailed,count,{}};}
  if((source.code!=SetLookupCode::Found && source.code!=SetLookupCode::Missing) ||
     (source.code==SetLookupCode::Found && !source.address) || (source.code==SetLookupCode::Missing && source.address))return {SetBankCode::LookupFailed,count,{}};
  if(source.code==SetLookupCode::Missing && missing){values[count]=missing;continue;}
  auto captured=source.code==SetLookupCode::Found?pool.Capture(source.address):pool.CreateDefault();
  if(captured.code!=AttributeCaptureCode::Ready || !captured.snapshot)return {SetBankCode::CaptureFailed,count,{}};
  values[count]=captured.snapshot;if(source.code==SetLookupCode::Missing)missing=std::move(captured.snapshot);
 }
 return {SetBankCode::Ready,0,std::shared_ptr<const NativeSetAttributeBank>(new NativeSetAttributeBank(holder,std::move(values)))};
}
}
