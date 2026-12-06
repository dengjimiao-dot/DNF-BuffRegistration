#pragma once
#include "ui/RegistrationPanelLayout.h"
namespace buffreg::client::ui {
// Hit returns -1 outside this window, 0 for owned background/other controls,
// or a registration cell ID. Post must capture native source values and enqueue
// immediately: the original outer release path clears the drag after return.
struct DropReleaseCallbacks {
 void* context=nullptr;bool(*dragging)(void*)=nullptr;int(*hit)(void*)=nullptr;
 bool(*post)(void*,int controlId)=nullptr;
};
struct DropReleaseResult {bool consumed=false,queued=false,fault=false;int controlId=0;};
inline DropReleaseResult HandleDropRelease(const DropReleaseCallbacks& callbacks)noexcept{
 DropReleaseResult result;
 try{
  if(!callbacks.dragging||!callbacks.hit){result.fault=true;return result;}
  if(!callbacks.dragging(callbacks.context))return result;
  const auto hit=callbacks.hit(callbacks.context);if(hit<0)return result;
  result.consumed=true;result.controlId=hit;
  if(hit>=buffreg::ui::FirstItem&&hit<buffreg::ui::FirstItem+buffreg::ui::SlotCount&&callbacks.post)
   result.queued=callbacks.post(callbacks.context,hit);
 }catch(...){result.fault=true;}
 return result;
}
}
