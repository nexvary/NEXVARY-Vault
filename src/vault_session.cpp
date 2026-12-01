#include "vault_session.h"

#include <algorithm>
#include <utility>

namespace {

bool contains(std::string_view value, std::string_view query)
{
    const auto fold = [](unsigned char byte) {
        if (byte >= 'A' && byte <= 'Z') {
            return static_cast<unsigned char>(byte + ('a' - 'A'));
        }
        return byte;
    };
    return query.empty() || std::ranges::search(value, query, {}, fold, fold).begin() != value.end();
}

class Challenge final {
public:
    explicit Challenge(bool& active) : active_(active) { active_ = true; }
    ~Challenge() { active_ = false; }
    Challenge(const Challenge&) = delete;
    Challenge& operator=(const Challenge&) = delete;

private:
    bool& active_;
};

}

namespace vault {

Secret::Secret(std::string_view bytes) : bytes_(bytes.begin(), bytes.end()) {}
Secret::Secret(Secret&& other) noexcept = default;

Secret::~Secret()
{
    volatile char* data = bytes_.data();
    for (std::size_t i = 0; i < bytes_.size(); ++i) {
        data[i] = 0;
    }
}

std::span<const char> Secret::bytes() const { return bytes_; }

VaultSession::VaultSession(VaultStorage& storage, std::function<bool()> desktopUnlocked)
    : storage_(storage), desktopUnlocked_(std::move(desktopUnlocked))
{
}
VaultSession::~VaultSession() { lock(); }

bool VaultSession::start(const std::filesystem::path& path, const Secret& password, bool createNew)
{
    if (unlocked_ || inChallenge_ || path.empty() || password.bytes().empty()) {
        return false;
    }
    unlocked_ = createNew ? storage_.create(path, password) : storage_.open(path, password);
    return unlocked_;
}

bool VaultSession::open(const std::filesystem::path& path, const Secret& masterPassword)
{
    return start(path, masterPassword, false);
}

bool VaultSession::create(const std::filesystem::path& path, const Secret& masterPassword)
{
    return start(path, masterPassword, true);
}

void VaultSession::lock() noexcept
{
    if (unlocked_) {
        unlocked_ = false;
        storage_.close();
    }
}

bool VaultSession::checkAvailability()
{
    if (unlocked_ && !storage_.available()) {
        lock();
    }
    return unlocked_;
}

bool VaultSession::isUnlocked() const { return unlocked_; }
bool VaultSession::canUseAccounts() const { return unlocked_ && !inChallenge_; }

std::vector<Account> VaultSession::search(std::string_view query) const
{
    if (!canUseAccounts()) {
        return {};
    }
    auto accounts = storage_.accounts();
    std::erase_if(accounts, [query](const Account& account) {
        const auto& f = account.fields;
        return !contains(f.title, query) && !contains(f.website, query)
            && !contains(f.username, query) && !contains(f.category, query)
            && !contains(f.notes, query);
    });
    return accounts;
}

std::optional<AccountId> VaultSession::add(const AccountFields& fields, const Secret& password)
{
    if (!canUseAccounts() || fields.title.empty()) {
        return std::nullopt;
    }
    return storage_.add(fields, password);
}

bool VaultSession::edit(AccountId id, const AccountFields& fields, const Secret* replacement)
{
    return canUseAccounts() && !fields.title.empty() && storage_.edit(id, fields, replacement);
}

bool VaultSession::remove(AccountId id)
{
    return canUseAccounts() && storage_.remove(id);
}

SecretResult VaultSession::usePassword(
    AccountId id, SecretAction action, const Prompt& prompt, const Deliver& deliver)
{
    if (!deliver || (action != SecretAction::Reveal && action != SecretAction::Copy)) {
        return SecretResult::Unavailable;
    }
    return authorize(id, action, prompt, [&] {
        const auto password = storage_.readPassword(id);
        return password && deliver(action, password->bytes());
    });
}

SecretResult VaultSession::backup(const std::filesystem::path& destination, const Prompt& prompt)
{
    if (destination.empty()) {
        return SecretResult::Unavailable;
    }
    return authorize(0, SecretAction::Backup, prompt, [&] { return storage_.backup(destination); });
}

bool VaultSession::restore(const std::filesystem::path& source, const std::filesystem::path& destination,
                           const Secret& password)
{
    return !unlocked_ && !inChallenge_ && !source.empty() && !destination.empty()
        && !password.bytes().empty() && storage_.restore(source, destination, password);
}

SecretResult VaultSession::authorize(AccountId id, SecretAction action, const Prompt& prompt,
                                     const std::function<bool()>& perform)
{
    if (!checkAvailability()) {
        return SecretResult::Locked;
    }
    if (inChallenge_) {
        return SecretResult::Busy;
    }
    if (!prompt) {
        return SecretResult::Unavailable;
    }

    const Challenge challenge(inChallenge_);
    // Always prompt before looking up the account. A wrong password cannot
    // distinguish between a missing and an existing account.
    auto input = prompt(id, action);
    if (!checkAvailability()) {
        return SecretResult::Locked;
    }
    if (!input) {
        return SecretResult::Canceled;
    }
    if (std::chrono::steady_clock::now() < retryAfter_) {
        return SecretResult::Wait;
    }

    const bool verified = storage_.verifyMasterPassword(*input);
    input.reset();
    if (!verified) {
        failures_ = std::min(failures_ + 1U, 5U);
        retryAfter_ = std::chrono::steady_clock::now()
            + std::chrono::seconds(1U << (failures_ - 1U));
        return SecretResult::Denied;
    }
    if (!checkAvailability() || (desktopUnlocked_ && !desktopUnlocked_())) {
        lock();
        return SecretResult::Locked;
    }

    failures_ = 0;
    retryAfter_ = {};

    return perform() ? SecretResult::Completed : SecretResult::Unavailable;
}

}
