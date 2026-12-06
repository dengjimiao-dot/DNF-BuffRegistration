#include "NativeRegistrationBridge.h"
namespace buffreg::client::ui {
namespace {
bool Same(const inventory::NativeDragObservation& a,const inventory::NativeDragObservation& b){return a.payloadTag==b.payloadTag && a.nativeList==b.nativeList && a.position==b.position && a.templateId==b.templateId && a.roleEpoch==b.roleEpoch && a.readEpoch==b.readEpoch;}
}
NativeRegistrationBridge::NativeRegistrationBridge(LocalRegistrationController& editor,inventory::NativeDragReader& drag,inventory::NativeFeatureEquipmentReader& equipment,std::function<bool(UiReadContext&)> read):editor_(editor),drag_(drag),equipment_(equipment),readContext_(std::move(read)){}
void NativeRegistrationBridge::Control(void* context,int control,int type,std::uint64_t session){auto& bridge=*static_cast<NativeRegistrationBridge*>(context);if(bridge.editor_.AcceptsFrame(session))bridge.editor_.PostControl(control,type,session);}
bool NativeRegistrationBridge::Frame(void* context,PanelFrame* frame){if(!context || !frame)return false;try{return static_cast<NativeRegistrationBridge*>(context)->editor_.CopyFrame(*frame);}catch(...){return false;}}
bool NativeRegistrationBridge::Drop(void* context,int control,std::uint64_t displayedSession){return context && static_cast<NativeRegistrationBridge*>(context)->SubmitDrop(control,displayedSession);}
WindowCallbacks NativeRegistrationBridge::Callbacks()noexcept{return {this,&Control,&Frame,&Drop};}
bool NativeRegistrationBridge::SubmitDrop(int control,std::uint64_t session)noexcept{
 if(!editor_.AcceptsFrame(session))return false;
 auto reject=[&](EditorNotice notice){if(editor_.AcceptsFrame(session))editor_.PostNotice(notice);return false;};
 if(control<::buffreg::ui::FirstItem || control>=::buffreg::ui::FirstItem+::buffreg::ui::SlotCount)return reject(EditorNotice::InvalidDrop);
 const auto slot=AllSlots[static_cast<std::size_t>(control-::buffreg::ui::FirstItem)];if(!equipment_.Supports(slot))return reject(EditorNotice::UnsupportedSlot);
 try{
  UiReadContext current;if(!readContext_ || !readContext_(current) || !editor_.Accepts(current.roleEpoch) || !equipment_.IsCurrent(current.actor,current.roleEpoch,current.readEpoch))return reject(EditorNotice::SourceChanged);
  inventory::NativeDragObservation before;const auto first=drag_.Read(current.roleEpoch,current.readEpoch,before);
  if(first!=inventory::NativeDragReadCode::Observed)return reject(first==inventory::NativeDragReadCode::ChangedDuringRead || first==inventory::NativeDragReadCode::StaleContext?EditorNotice::SourceChanged:EditorNotice::InvalidDrop);
  ClientEquipmentCandidate item;const auto observed=equipment_.Read(slot,before.templateId,before.nativeList,before.position,current.actor,current.roleEpoch,current.readEpoch,item);
  if(observed!=inventory::FeatureReadCode::Observed)return reject(observed==inventory::FeatureReadCode::WrongSlot?EditorNotice::WrongSlot:observed==inventory::FeatureReadCode::ChangedDuringRead || observed==inventory::FeatureReadCode::StaleContext?EditorNotice::SourceChanged:EditorNotice::InvalidDrop);
  inventory::NativeDragObservation after;const auto last=drag_.Read(current.roleEpoch,current.readEpoch,after);
  if(last!=inventory::NativeDragReadCode::Observed || !Same(before,after) || !equipment_.IsCurrent(current.actor,current.roleEpoch,current.readEpoch))return reject(EditorNotice::SourceChanged);
  if(!editor_.AcceptsFrame(session))return false;
  return editor_.PostDrop(control,item,current.roleEpoch);
 }catch(...){return reject(EditorNotice::InvalidDrop);}
}
}
