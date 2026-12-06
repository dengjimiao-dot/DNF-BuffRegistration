#include "LocalRegistrationController.h"
#include "../../core/BuffSupportConfig.h"
#include <algorithm>
#include <atomic>
namespace buffreg::client::ui {
namespace {
namespace ids=::buffreg::ui;

const ClientItemSelector* Binding(const RegistrationProfile& profile,Slot slot,SkillKey skill){for(const auto& plan:profile.skills)if(plan.skill==skill)for(const auto& row:plan.bindings)if(row.slot==slot)return &row.item;return nullptr;}
bool Equal(const ClientItemSelector& a,const ClientItemSelector& b){return a.templateId==b.templateId && a.qualitySeed==b.qualitySeed && a.preferredList==b.preferredList && a.preferredPosition==b.preferredPosition;}
const char* StoreText(StoreCode code,bool save){
 switch(code){
 case StoreCode::Conflict:return "方案已在别处更新，本次操作未生效；请重新打开面板后再试。";
 case StoreCode::Busy:return "方案暂时忙，本次操作未生效，请重新拖入或点击。";
 case StoreCode::OwnerMismatch:return "本地方案的角色信息不匹配，未载入。";
 case StoreCode::UnsupportedVersion:return "本地方案版本不兼容，未覆盖。";
 case StoreCode::InvalidData:return "本地方案数据不完整，未覆盖。";
 default:return save?"登记未能保存，本次操作未生效，请重试。":"未能载入本地方案，请稍后重试。";
 }
}
const char* Notice(EditorNotice notice){switch(notice){
 case EditorNotice::WrongSlot:return "请将装备拖入对应部位。";
 case EditorNotice::UnsupportedSlot:return "此部位暂不可登记。";
 case EditorNotice::SourceChanged:return "拖动来源已变化，请重新拖入。";
 case EditorNotice::QueueFull:return "操作过快，请再试一次。";
 default:return "这里只能登记背包或穿戴栏的同部位装备。";
}}
bool SupportedSlot(Slot slot){return RegistrationBackpackRange(slot).has_value();}
}
LocalRegistrationController::LocalRegistrationController(RegistrationStore& store,std::function<bool(const CharacterKey&,std::uint64_t)> current):store_(store),current_(std::move(current)){message_="进入支持登记的角色后可编辑方案。";Publish();}
bool LocalRegistrationController::OnThread()const noexcept{return thread_==std::this_thread::get_id();}
bool LocalRegistrationController::Current()const noexcept{try{return active_ && current_ && current_(edit_.owner,epoch_);}catch(...){return false;}}
bool LocalRegistrationController::Push(Event event)noexcept{
 if(!OnThread() || !active_)return false;
 if(count_>=queue_.size()){++dropped_;return false;}
 event.session=serial_;event.epoch=epoch_;queue_[(head_+count_)%queue_.size()]=event;++count_;return true;
}
bool LocalRegistrationController::Dirty()const{
 if(!active_)return false;
 for(const auto& plan:edit_.skills)for(auto slot:AllSlots){const auto* a=Binding(saved_,slot,plan.skill);const auto* b=Binding(edit_,slot,plan.skill);if((a==nullptr)!=(b==nullptr) || (a && !Equal(*a,*b)))return true;}
 return false;
}
void LocalRegistrationController::Publish(){
 static const std::array<const char*,::buffreg::RegistrationSlotCount> names={"武器","护肩","上衣","下装","腰带","鞋","项链","手镯","戒指","左槽","右槽","称号","装扮上衣","装扮下装","宠物","帽子装扮","头部","脸部装扮","鞋装扮","胸部装扮","腰部装扮","皮肤装扮","光环","武器装扮","光环皮肤"};
 auto frame=std::make_shared<PanelFrame>();frame->session=active_?serial_:0;frame->dirty=Dirty();frame->saved=active_ && persisted_ && !frame->dirty && lastStore_.ok();frame->statusText=message_;
 if(active_)if(const auto* buff=FindRegistrationBuff(edit_.jobId,edit_.growType,activeSkill_.skillId))frame->skillName=buff->name;
 if(active_)for(unsigned i=0;i<std::size(BuffSupportConfig);++i){const auto& buff=BuffSupportConfig[i];if(buff.enabled && buff.skill.jobId==edit_.jobId && buff.specialization==edit_.growType)frame->skills.push_back({ids::FirstSkill+static_cast<int>(i),buff.skill.skillId,buff.skill==activeSkill_,buff.name});}
 for(std::size_t i=0;i<AllSlots.size();++i){auto& cell=frame->cells[i];const auto slot=AllSlots[i];cell.controlId=ids::FirstItem+static_cast<int>(i);cell.selected=selected_ && *selected_==slot;cell.label=cell.selected?std::string("【")+names[i]+"】":names[i];
  const auto* binding=active_?Binding(edit_,slot,activeSkill_):nullptr;cell.templateId=binding?binding->templateId:0;cell.stateText=binding?(SupportedSlot(slot)?"已登记":"暂不可用"):SupportedSlot(slot)?"沿用穿戴":"暂不可登记";
 }
 std::atomic_store_explicit(&frame_,std::shared_ptr<const PanelFrame>(std::move(frame)),std::memory_order_release);
}
void LocalRegistrationController::Invalidate(const char* text){active_=false;persisted_=false;edit_={};saved_={};selected_.reset();epoch_=0;head_=count_=dropped_=0;++serial_;message_=text;Publish();}
bool LocalRegistrationController::Open(const CharacterKey& owner,unsigned job,unsigned grow,std::uint64_t epoch){
 if(!OnThread())return false;
 const auto* buff=FindRegistrationBuff(job,grow);
 if(!buff || !epoch){Invalidate("当前职业没有启用的登记技能。" );return false;}
 RegistrationProfile empty;empty.owner=owner;empty.jobId=job;empty.growType=buff->specialization;for(const auto& row:BuffSupportConfig)if(row.enabled && row.skill.jobId==job && row.specialization==buff->specialization)empty.skills.push_back({row.skill,{}});
 if(!ValidateProfile(empty).ok()){Invalidate("尚未取得当前角色信息。" );return false;}
 if(active_ && epoch_==epoch && edit_.owner==owner && edit_.jobId==job && edit_.growType==buff->specialization){if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return false;}if(!lastStore_.ok() && lastStore_.code!=StoreCode::NotFound)Load(true);else Publish();return active_;}
 activeSkill_=buff->skill;edit_=saved_=std::move(empty);epoch_=epoch;active_=true;persisted_=false;selected_.reset();head_=count_=dropped_=0;++serial_;
 if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return false;}
 Load(false);return active_;
}
void LocalRegistrationController::Load(bool discard){
 if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return;}
 const auto* buff=FindRegistrationBuff(edit_.jobId,edit_.growType,activeSkill_.skillId);
 if(!buff)return;
 RegistrationProfile loaded;lastStore_=store_.Load(edit_.owner,loaded);
 if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return;}
 if(lastStore_.code==StoreCode::NotFound){
  if(persisted_){message_="已保存方案已不在原位置，当前修改仍保留。";Publish();return;}
  loaded.owner=edit_.owner;loaded.jobId=edit_.jobId;loaded.growType=buff->specialization;for(const auto& row:BuffSupportConfig)if(row.enabled && row.skill.jobId==edit_.jobId && row.specialization==edit_.growType)loaded.skills.push_back({row.skill,{}});
 }else if(!lastStore_.ok()){
  const auto message=StoreText(lastStore_.code,false);if(!discard)Invalidate(message);else{message_=message;Publish();}return;
 }
 if(loaded.jobId!=edit_.jobId || !RegistrationRoleSkillEnabled(loaded.jobId,loaded.growType,activeSkill_.skillId) || std::any_of(loaded.skills.begin(),loaded.skills.end(),[&](const auto& plan){return !RegistrationRoleSkillKnown(edit_.jobId,edit_.growType,plan.skill.skillId);})){if(!discard)Invalidate("这个本地方案不属于当前的登记技能，未载入。" );else{message_="本地方案已变化，当前修改仍保留。";Publish();}return;}
 for(const auto& row:BuffSupportConfig)if(row.enabled && row.skill.jobId==edit_.jobId && row.specialization==edit_.growType && std::none_of(loaded.skills.begin(),loaded.skills.end(),[&](const auto& plan){return plan.skill==row.skill;}))loaded.skills.push_back({row.skill,{}});
 loaded.growType=buff->specialization;persisted_=lastStore_.ok();saved_=edit_=std::move(loaded);
 message_.clear();Publish();
}
void LocalRegistrationController::Save(){
 if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return;}
 auto staged=edit_;lastStore_=store_.Save(staged);
 if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return;}
 if(lastStore_.ok()){edit_=saved_=std::move(staged);persisted_=true;message_.clear();}else{edit_=saved_;message_=StoreText(lastStore_.code,true);}
}
bool LocalRegistrationController::PostControl(int control,int type,std::uint64_t displayedSession)noexcept{
 if(displayedSession && !AcceptsFrame(displayedSession))return false;
 const bool tab=control>=ids::FirstSkill && control<ids::FirstSkill+ids::SkillControlCount;
 const bool close=control==0 && type==-1;const bool item=control>=ids::FirstItem && control<ids::FirstItem+ids::SlotCount;
 if(!close && (type!=13 || (!tab && !item)))return false;
 Event event;event.control=control;event.type=type;return Push(event);
}
bool LocalRegistrationController::PostNotice(EditorNotice notice)noexcept{Event event;event.notice=true;event.why=notice;return Push(event);}
bool LocalRegistrationController::PostDrop(int control,const ClientEquipmentCandidate& item,std::uint64_t roleEpoch)noexcept{
 if(!Accepts(roleEpoch))return false;
 if(control<ids::FirstItem || control>=ids::FirstItem+ids::SlotCount){PostNotice(EditorNotice::InvalidDrop);return false;}
 const auto slot=AllSlots[static_cast<std::size_t>(control-ids::FirstItem)];
 if(!SupportedSlot(slot)){PostNotice(EditorNotice::UnsupportedSlot);return false;}
 if(item.slot!=slot){PostNotice(EditorNotice::WrongSlot);return false;}
 const bool source=ValidClientEquipmentSource(slot,item.place,item.nativeList,item.position);
 if(!source || !item.eligible || !item.readSucceeded || !item.templateId || item.templateId>0x7fffffffu){PostNotice(EditorNotice::InvalidDrop);return false;}
 Event event;event.control=control;event.drop=true;event.item=item;return Push(event);
}
bool LocalRegistrationController::Suspend(){if(!OnThread())return false;Invalidate("进入支持登记的角色后可编辑方案。");return true;}
bool LocalRegistrationController::Tick(){
 if(!OnThread() || !active_)return false;
 if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return false;}
 if(!count_ && !dropped_)return true;
 const auto* buff=FindRegistrationBuff(edit_.jobId,edit_.growType,activeSkill_.skillId);
 if(!buff)return false;
 for(unsigned processed=0;processed<queue_.size() && count_ && active_;++processed){
  const auto event=queue_[head_];head_=(head_+1)%static_cast<unsigned>(queue_.size());--count_;
  if(event.session!=serial_ || event.epoch!=epoch_)continue;
  if(!Current()){Invalidate("当前角色已变化，请重新打开登记窗口。" );return false;}
  if(event.control>=ids::FirstSkill && event.control<ids::FirstSkill+ids::SkillControlCount && !event.drop && !event.notice){
   const auto& target=BuffSupportConfig[event.control-ids::FirstSkill];
   if(RegistrationRoleSkillEnabled(edit_.jobId,edit_.growType,target.skill.skillId) && target.skill.jobId==edit_.jobId){activeSkill_=target.skill;selected_.reset();message_.clear();}continue;
  }
  if(event.notice){message_=Notice(event.why);continue;}
  if(event.drop){const auto slot=AllSlots[static_cast<std::size_t>(event.control-ids::FirstItem)];const auto& item=event.item;
   const auto* previous=Binding(edit_,slot,activeSkill_);const ClientItemSelector replacement{item.templateId,item.qualitySeed,item.nativeList,item.position};
   if(previous && Equal(*previous,replacement)){message_.clear();continue;}
   const auto result=SetBinding(edit_,activeSkill_,slot,replacement);if(result.ok()){selected_.reset();Save();break;}message_=Notice(EditorNotice::InvalidDrop);continue;
  }
  if(event.control>=ids::FirstItem && event.control<ids::FirstItem+ids::SlotCount){
   const auto slot=AllSlots[static_cast<std::size_t>(event.control-ids::FirstItem)];
   if(Binding(edit_,slot,activeSkill_)){ClearBinding(edit_,activeSkill_,slot);selected_.reset();Save();break;}continue;
  }

 }
 if(dropped_){message_=Notice(EditorNotice::QueueFull);dropped_=0;}Publish();return active_;
}
bool LocalRegistrationController::CopyFrame(PanelFrame& output)const{const auto frame=std::atomic_load_explicit(&frame_,std::memory_order_acquire);if(!frame)return false;auto copy=*frame;output=std::move(copy);return true;}
bool LocalRegistrationController::AcceptsFrame(std::uint64_t session)const noexcept{return OnThread() && active_ && session && session==serial_;}
bool LocalRegistrationController::Accepts(std::uint64_t epoch)const noexcept{return OnThread() && active_ && epoch_==epoch;}
}
