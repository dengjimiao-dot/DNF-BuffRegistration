#include "RegistrationUiPump.h"
#include "../../core/BuffSupportConfig.h"
namespace buffreg::client::ui {
namespace {
bool Target(const UiRoleBinding& r){return FindRegistrationBuff(r.job,r.grow) && r.epoch;}
bool Same(const UiRoleBinding& a,const UiRoleBinding& b){return a.owner==b.owner && a.job==b.job && a.grow==b.grow && a.epoch==b.epoch;}
struct Enter {bool& flag;explicit Enter(bool& value):flag(value){flag=true;}~Enter(){flag=false;}};
}
RegistrationUiPump::RegistrationUiPump(LocalRegistrationController& e,NativeRegistrationBridge& b,std::function<bool(UiRoleBinding&)> r,std::wstring l,RegistrationWindowDriver d):editor_(e),bridge_(b),readRole_(std::move(r)),layout_(std::move(l)),driver_(d){}
bool RegistrationUiPump::Tick(bool togglePressed){
 if(std::this_thread::get_id()!=thread_ || stopped_ || inside_)return false;
 Enter entered(inside_);UiRoleBinding next;bool available=false;
 try{available=readRole_ && readRole_(next) && Target(next);}catch(...){available=false;}
 if(available){
  if(!role_ || !Same(*role_,next) || togglePressed){available=editor_.Open(next.owner,next.job,next.grow,next.epoch);if(available)role_=next;}
  if(available)available=editor_.Tick();
 }
 if(!available){
  if(role_){editor_.Suspend();role_.reset();}
  if(started_){if(driver_.open(driver_.context))driver_.toggle(driver_.context);driver_.tick(driver_.context);}
  return false;
 }
 if(togglePressed){
  if(!started_){
   if(!driver_.start || !driver_.open || !driver_.toggle || !driver_.tick || !driver_.disable || layout_.empty()){status_=WindowStatus::HostUnavailable;return false;}
   status_=driver_.start(driver_.context,bridge_.Callbacks(),layout_.c_str());
   if(status_!=WindowStatus::Ready)return false;
   started_=true;
  }
  driver_.toggle(driver_.context);
 }
 if(started_)driver_.tick(driver_.context);
 return true;
}
bool RegistrationUiPump::Stop()noexcept{
 if(std::this_thread::get_id()!=thread_ || inside_)return false;
 if(stopped_)return true;
 try{
  if(started_)driver_.disable(driver_.context);
  if(!editor_.Suspend())return false;
  role_.reset();stopped_=true;status_=started_?WindowStatus::DisabledRestartRequired:WindowStatus::Dormant;return true;
 }catch(...){return false;}
}
RegistrationWindowDriver NativeRegistrationWindowDriver()noexcept{
 return {nullptr,[](void*,WindowCallbacks callbacks,const wchar_t* layout){return StartRegistrationWindow(callbacks,layout);},
  [](void*){return RegistrationWindowOpen();},[](void*){ToggleRegistrationWindow();},
  [](void*){TickRegistrationWindow();},[](void*){DisableRegistrationWindow();}};
}
}
