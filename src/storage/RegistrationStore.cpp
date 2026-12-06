#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "RegistrationStore.h"
#include "ProfileCodec.h"
#include <atomic>
#include <limits>
#include <utility>
#include <vector>
namespace buffreg {
namespace {
namespace fs=std::filesystem;
class Handle {
public:
    explicit Handle(HANDLE value=INVALID_HANDLE_VALUE):value_(value){}
    ~Handle(){Close();}
    Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;
    HANDLE Get()const{return value_;}bool Valid()const{return value_!=INVALID_HANDLE_VALUE;}
    void Close(){if(Valid()){CloseHandle(value_);value_=INVALID_HANDLE_VALUE;}}
private:HANDLE value_;
};
StoreResult Io(const char* what,DWORD error=GetLastError()){return {StoreCode::IoError,std::string(what)+" (Win32 "+std::to_string(error)+")."};}
fs::path NativePath(const fs::path& p){auto s=p.wstring();if(s.rfind(L"\\\\?\\",0)==0)return p;if(s.rfind(L"\\\\",0)==0)return fs::path(L"\\\\?\\UNC\\"+s.substr(2));return fs::path(L"\\\\?\\"+s);}
bool OwnerValid(const CharacterKey& owner){RegistrationProfile p;p.owner=owner;p.growType=1;return ValidateProfile(p).ok();}
std::string Hex(const std::string& s){constexpr char hex[]="0123456789abcdef";std::string out;for(const auto c:s){auto byte=static_cast<unsigned char>(c);out.push_back(hex[byte>>4]);out.push_back(hex[byte&15]);}return out;}
// All cooperating readers and writers use a persistent, separate lock file.
// This keeps rename/delete-pending transitions outside readers' open windows.
class ProfileLock {
public:
    ~ProfileLock(){if(file_!=INVALID_HANDLE_VALUE){if(locked_)UnlockFileEx(file_,0,1,0,&offset_);CloseHandle(file_);}}
    ProfileLock()=default;ProfileLock(const ProfileLock&)=delete;ProfileLock& operator=(const ProfileLock&)=delete;
    StoreResult Acquire(const fs::path& dataPath,bool exclusive){
        const auto path=fs::path(dataPath.wstring()+L".lock");
        file_=CreateFileW(NativePath(path).c_str(),exclusive?(GENERIC_READ|GENERIC_WRITE):GENERIC_READ,
            FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file_==INVALID_HANDLE_VALUE){const auto error=GetLastError();
            if(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND)return {StoreCode::NotFound,"No profile directory exists."};
            if(error==ERROR_SHARING_VIOLATION || error==ERROR_LOCK_VIOLATION)return {StoreCode::Busy,"Profile lock is held by another process."};
            return Io("Cannot open profile lock",error);}
        const DWORD flags=LOCKFILE_FAIL_IMMEDIATELY|(exclusive?LOCKFILE_EXCLUSIVE_LOCK:0);
        const auto started=GetTickCount64();
        for(;;){if(LockFileEx(file_,flags,0,1,0,&offset_)){locked_=true;return {};}
            const auto error=GetLastError();if(error!=ERROR_LOCK_VIOLATION)return Io("Cannot lock profile",error);
            if(GetTickCount64()-started>=1000)return {StoreCode::Busy,"Profile is busy; retry without discarding edits."};
            Sleep(1);}
    }
private:
    HANDLE file_=INVALID_HANDLE_VALUE;OVERLAPPED offset_{};bool locked_=false;
};
StoreResult ReadBytes(const fs::path& p,std::vector<std::uint8_t>& bytes){
    Handle file(CreateFileW(NativePath(p).c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr));
    if(!file.Valid()){const auto error=GetLastError();if(error==ERROR_FILE_NOT_FOUND || error==ERROR_PATH_NOT_FOUND)return {StoreCode::NotFound,"No saved profile for this character."};return Io("Cannot open profile",error);}
    LARGE_INTEGER size{};if(!GetFileSizeEx(file.Get(),&size))return Io("Cannot read file size");
    if(size.QuadPart<24 || static_cast<std::uint64_t>(size.QuadPart)>MaxStoreBytes)return {StoreCode::InvalidData,"Registration file size is invalid."};
    bytes.resize(static_cast<std::size_t>(size.QuadPart));DWORD got=0;
    if(!ReadFile(file.Get(),bytes.data(),static_cast<DWORD>(bytes.size()),&got,nullptr))return Io("Cannot read profile");
    if(got!=bytes.size())return {StoreCode::InvalidData,"Registration file was truncated."};return {};
}
StoreResult CommitBytes(const fs::path& path,const std::vector<std::uint8_t>& bytes){
    static std::atomic<std::uint64_t> counter{0};
    for(unsigned attempt=0;attempt<32;++attempt){
        const auto temp=fs::path(path.wstring()+L".tmp-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L"-"+std::to_wstring(++counter));
        const auto nativeTemp=NativePath(temp);
        Handle file(CreateFileW(nativeTemp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,nullptr));
        if(!file.Valid()){const auto error=GetLastError();if(error==ERROR_FILE_EXISTS || error==ERROR_ALREADY_EXISTS)continue;return Io("Cannot stage profile",error);}
        DWORD written=0;bool ok=WriteFile(file.Get(),bytes.data(),static_cast<DWORD>(bytes.size()),&written,nullptr)!=FALSE;
        if(ok && written!=bytes.size()){SetLastError(ERROR_WRITE_FAULT);ok=false;}
        if(ok)ok=FlushFileBuffers(file.Get())!=FALSE;
        const auto writeError=GetLastError();file.Close();
        if(!ok){DeleteFileW(nativeTemp.c_str());return Io("Cannot flush staged profile",writeError);}
        if(!MoveFileExW(nativeTemp.c_str(),NativePath(path).c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
            const auto error=GetLastError();DeleteFileW(nativeTemp.c_str());return Io("Cannot atomically commit profile",error);}
        return {};
    }
    return {StoreCode::IoError,"Cannot reserve a unique staging file."};
}
}
RegistrationStore::RegistrationStore(fs::path root){if(!root.empty()){std::error_code error;root_=fs::absolute(root,error).lexically_normal();if(error)root_.clear();}}
fs::path RegistrationStore::PathFor(const CharacterKey& owner)const {
    if(root_.empty() || !OwnerValid(owner))return {};
    return root_/("r-"+Hex(owner.realm))/("a-"+Hex(owner.account))/("c-"+Hex(owner.character)+".breg");
}
StoreResult RegistrationStore::Load(const CharacterKey& owner,RegistrationProfile& output)const {
    if(!OwnerValid(owner))return {StoreCode::InvalidData,"A stable full character namespace is required."};
    const auto path=PathFor(owner);if(path.empty())return {StoreCode::IoError,"An explicit valid store directory is required."};
    ProfileLock lock;const auto locked=lock.Acquire(path,false);if(!locked.ok())return locked;
    std::vector<std::uint8_t> bytes;auto result=ReadBytes(path,bytes);if(!result.ok())return result;
    return detail::DecodeProfile(bytes,owner,output);
}
StoreResult RegistrationStore::Save(RegistrationProfile& profile)const {
    const auto valid=ValidateProfile(profile);if(!valid.ok())return {StoreCode::InvalidData,valid.message};
    if(profile.revision==std::numeric_limits<std::uint64_t>::max())return {StoreCode::InvalidData,"Revision overflow; explicit migration is required."};
    const auto path=PathFor(profile.owner);if(path.empty())return {StoreCode::IoError,"An explicit valid store directory is required."};
    std::error_code error;fs::create_directories(NativePath(path.parent_path()),error);if(error)return {StoreCode::IoError,"Cannot create profile directory: "+error.message()};
    ProfileLock lock;const auto locked=lock.Acquire(path,true);if(!locked.ok())return locked;
    RegistrationProfile existing;std::vector<std::uint8_t> previous;
    auto loaded=ReadBytes(path,previous);
    if(loaded.ok())loaded=detail::DecodeProfile(previous,profile.owner,existing);
    if(loaded.code==StoreCode::NotFound){if(profile.revision!=0)return {StoreCode::Conflict,"Previously saved profile is missing; do not silently recreate stale data."};}
    else if(!loaded.ok())return loaded;
    else if(existing.revision!=profile.revision)return {StoreCode::Conflict,"A newer edit exists. Reload before saving."};
    auto staged=profile;++staged.revision;std::vector<std::uint8_t> bytes;auto encoded=detail::EncodeProfile(staged,bytes);if(!encoded.ok())return encoded;
    auto committed=CommitBytes(path,bytes);if(committed.ok())profile.revision=staged.revision;return committed;
}
}
