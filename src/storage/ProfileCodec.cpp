#include "ProfileCodec.h"
#include <algorithm>
#include <array>
#include <utility>
namespace buffreg::detail {
namespace {
constexpr std::array<std::uint8_t,8> Magic{'B','R','E','G','C','L','N','T'};
constexpr std::size_t HeaderBytes=24;
void U32(std::vector<std::uint8_t>& b,std::uint32_t v){for(unsigned k=0;k<4;++k)b.push_back(static_cast<std::uint8_t>(v>>(k*8)));}
void U64(std::vector<std::uint8_t>& b,std::uint64_t v){for(unsigned k=0;k<8;++k)b.push_back(static_cast<std::uint8_t>(v>>(k*8)));}
void Text(std::vector<std::uint8_t>& b,const std::string& s){U32(b,static_cast<std::uint32_t>(s.size()));b.insert(b.end(),s.begin(),s.end());}
std::uint64_t Checksum(const std::uint8_t* data,std::size_t size){std::uint64_t v=14695981039346656037ULL;for(std::size_t i=0;i<size;++i){v^=data[i];v*=1099511628211ULL;}return v;}
struct Reader {
    const std::vector<std::uint8_t>& b;std::size_t at=0;bool good=true;
    bool Has(std::size_t n){if(at>b.size()||n>b.size()-at){good=false;return false;}return true;}
    std::uint8_t Byte(){if(!Has(1))return 0;return b[at++];}
    std::uint32_t U32(){std::uint32_t v=0;for(unsigned k=0;k<4;++k)v|=static_cast<std::uint32_t>(Byte())<<(k*8);return v;}
    std::uint64_t U64(){std::uint64_t v=0;for(unsigned k=0;k<8;++k)v|=static_cast<std::uint64_t>(Byte())<<(k*8);return v;}
    std::string Text(std::size_t limit){const auto n=U32();if(!good || n>limit || !Has(n)){good=false;return {};}
        std::string s(b.begin()+static_cast<std::ptrdiff_t>(at),b.begin()+static_cast<std::ptrdiff_t>(at+n));at+=n;return s;}
};
StoreResult Invalid(){return {StoreCode::InvalidData,"Invalid registration file structure, checksum or profile."};}
}
StoreResult EncodeProfile(const RegistrationProfile& p,std::vector<std::uint8_t>& output){
    if(!ValidateProfile(p).ok() || p.revision==0)return Invalid();
    std::vector<std::uint8_t> payload;Text(payload,p.owner.realm);Text(payload,p.owner.account);Text(payload,p.owner.character);
    U32(payload,p.jobId);U32(payload,p.growType);U64(payload,p.revision);U32(payload,static_cast<std::uint32_t>(p.skills.size()));
    for(const auto& plan:p.skills){U32(payload,plan.skill.jobId);U32(payload,plan.skill.skillId);U32(payload,static_cast<std::uint32_t>(plan.bindings.size()));
        for(const auto& b:plan.bindings){payload.push_back(static_cast<std::uint8_t>(b.slot));U32(payload,b.item.templateId);U32(payload,static_cast<std::uint32_t>(b.item.qualitySeed));U32(payload,b.item.preferredList);U32(payload,static_cast<std::uint32_t>(b.item.preferredPosition));}}
    if(payload.size()>MaxStoreBytes-HeaderBytes)return Invalid();
    std::vector<std::uint8_t> result(Magic.begin(),Magic.end());U32(result,StoreFormatVersion);U32(result,static_cast<std::uint32_t>(payload.size()));U64(result,Checksum(payload.data(),payload.size()));result.insert(result.end(),payload.begin(),payload.end());
    output=std::move(result);return {};
}
StoreResult DecodeProfile(const std::vector<std::uint8_t>& b,const CharacterKey& expected,RegistrationProfile& output){
    if(b.size()<HeaderBytes || b.size()>MaxStoreBytes || !std::equal(Magic.begin(),Magic.end(),b.begin()))return Invalid();
    Reader r{b,8};const auto version=r.U32();if(version!=StoreFormatVersion)return {StoreCode::UnsupportedVersion,"Unknown schema; automatic overwrite and downgrade are disabled."};
    const auto length=r.U32();const auto hash=r.U64();if(length!=b.size()-HeaderBytes || Checksum(b.data()+HeaderBytes,length)!=hash)return Invalid();
    RegistrationProfile p;p.owner={r.Text(MaxKeyBytes),r.Text(MaxKeyBytes),r.Text(MaxKeyBytes)};p.jobId=r.U32();p.growType=r.U32();p.revision=r.U64();const auto count=r.U32();
    if(!r.good || count>MaxSkillPlans)return Invalid();
    for(std::uint32_t i=0;i<count;++i){SkillPlan plan;plan.skill={r.U32(),r.U32()};const auto bindings=r.U32();if(!r.good || bindings>AllSlots.size())return Invalid();
        for(std::uint32_t j=0;j<bindings;++j){SlotBinding binding;binding.slot=static_cast<Slot>(r.Byte());binding.item.templateId=r.U32();binding.item.qualitySeed=static_cast<std::int32_t>(r.U32());binding.item.preferredList=r.U32();binding.item.preferredPosition=static_cast<std::int32_t>(r.U32());if(!r.good)return Invalid();plan.bindings.push_back(std::move(binding));}p.skills.push_back(std::move(plan));}
    if(!r.good || r.at!=b.size() || p.revision==0 || !ValidateProfile(p).ok())return Invalid();
    if(!(p.owner==expected))return {StoreCode::OwnerMismatch,"File ownership does not match the requested character."};
    output=std::move(p);return {};
}
}
