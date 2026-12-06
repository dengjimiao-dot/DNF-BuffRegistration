#pragma once
#include "A21RegistrationWindow.h"
#include "core/ClientEquipmentSelection.h"
#include "storage/RegistrationStore.h"
#include <functional>
#include <memory>
#include <optional>
#include <thread>
namespace buffreg::client::ui {
enum class EditorNotice {InvalidDrop,WrongSlot,UnsupportedSlot,SourceChanged,QueueFull};
class LocalRegistrationController {
 struct Event {int control=0,type=0;std::uint64_t session=0,epoch=0;bool drop=false,notice=false;ClientEquipmentCandidate item;EditorNotice why=EditorNotice::InvalidDrop;};
 RegistrationStore& store_;const std::thread::id thread_=std::this_thread::get_id();
 std::function<bool(const CharacterKey&,std::uint64_t)> current_;
 SkillKey activeSkill_{};RegistrationProfile saved_,edit_;std::optional<Slot> selected_;bool active_=false,persisted_=false;
 std::uint64_t serial_=0,epoch_=0;std::array<Event,64> queue_{};unsigned head_=0,count_=0,dropped_=0;
 std::string message_;StoreResult lastStore_;std::shared_ptr<const PanelFrame> frame_;
 bool OnThread()const noexcept;bool Current()const noexcept;bool Push(Event)noexcept;
 void Publish();void Invalidate(const char*);void Load(bool discard);void Save();bool Dirty()const;
public:
 LocalRegistrationController(RegistrationStore&,std::function<bool(const CharacterKey&,std::uint64_t)>);
 bool Open(const CharacterKey&,unsigned job,unsigned grow,std::uint64_t epoch);
 bool PostControl(int control,int type,std::uint64_t displayedSession=0)noexcept;
 bool PostDrop(int control,const ClientEquipmentCandidate&,std::uint64_t roleEpoch)noexcept;
 bool PostNotice(EditorNotice)noexcept;
 bool Suspend();
 bool Tick();bool CopyFrame(PanelFrame&)const;
 bool Accepts(std::uint64_t roleEpoch)const noexcept;
 bool AcceptsFrame(std::uint64_t session)const noexcept;
 const StoreResult& LastStore()const noexcept{return lastStore_;}
};
}
