#pragma once
#include "core/RegistrationModel.h"
#include <filesystem>
namespace buffreg {
constexpr std::uint32_t StoreFormatVersion = 2;
constexpr std::size_t MaxStoreBytes = 1024 * 1024;
enum class StoreCode { Ok, NotFound, InvalidData, UnsupportedVersion,
    OwnerMismatch, IoError, Busy, Conflict };
struct StoreResult {
    StoreCode code = StoreCode::Ok;
    std::string message;
    bool ok() const noexcept { return code == StoreCode::Ok; }
};
class RegistrationStore {
public:
    explicit RegistrationStore(std::filesystem::path root);
    std::filesystem::path PathFor(const CharacterKey& owner) const;
    StoreResult Load(const CharacterKey& owner, RegistrationProfile& output) const;
    // Increments revision only after a successful same-directory atomic commit.
    StoreResult Save(RegistrationProfile& profile) const;
private:
    std::filesystem::path root_;
};
}
