#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace vault {

// Owns the caller's copy of sensitive input. Providers and UI controls must
// manage and minimize any additional copies they create.
class Secret final {
public:
    explicit Secret(std::string_view bytes);
    ~Secret();
    Secret(Secret&& other) noexcept;
    Secret& operator=(Secret&&) = delete;
    Secret(const Secret&) = delete;
    Secret& operator=(const Secret&) = delete;

    [[nodiscard]] std::span<const char> bytes() const;

private:
    std::vector<char> bytes_;
};

using AccountId = std::uint64_t;

struct AccountFields {
    std::string title;
    std::string website;
    std::string username;
    std::string category;
    std::string notes;
};

struct Account {
    AccountId id;
    AccountFields fields;
};

enum class SecretAction { Reveal, Copy, Backup };
enum class SecretResult { Completed, Locked, Busy, Wait, Canceled, Denied, Unavailable };

class VaultSession;

class VaultStorage {
public:
    virtual ~VaultStorage() = default;

private:
    friend class VaultSession;

    // All calls are synchronous and must not pump the UI event loop.
    // A provider commits mutations atomically, leaving its active state
    // unchanged on failure. List results never include saved passwords.
    virtual bool open(const std::filesystem::path& path, const Secret& masterPassword) = 0;
    // Never replace an existing file when creating a vault.
    virtual bool create(const std::filesystem::path& path, const Secret& masterPassword) = 0;
    virtual void close() noexcept = 0;
    virtual bool available() const = 0;
    virtual bool backup(const std::filesystem::path& destination) = 0;
    virtual bool restore(const std::filesystem::path& source, const std::filesystem::path& destination,
                         const Secret& password) = 0;
    virtual std::vector<Account> accounts() const = 0;
    virtual std::optional<AccountId> add(const AccountFields& fields, const Secret& password) = 0;
    // A null replacement preserves the current password without reading it into the UI.
    virtual bool edit(AccountId id, const AccountFields& fields, const Secret* replacement) = 0;
    virtual bool remove(AccountId id) = 0;

    // Verify the opened vault's own credentials using a reviewed check.
    // Never retain the plaintext master password or authorize a later operation.
    virtual bool verifyMasterPassword(const Secret& masterPassword) = 0;
    virtual std::optional<Secret> readPassword(AccountId id) = 0;
};

// Use on a single owning thread. Only the prompt may run a nested event loop.
class VaultSession final {
public:
    using Prompt = std::function<std::optional<Secret>(AccountId, SecretAction)>;
    // The view is valid only during this call. The presentation layer owns
    // the visibility deadline and clipboard lifecycle.
    using Deliver = std::function<bool(SecretAction, std::span<const char>)>;

    explicit VaultSession(VaultStorage& storage, std::function<bool()> desktopUnlocked = {});
    ~VaultSession();
    VaultSession(const VaultSession&) = delete;
    VaultSession& operator=(const VaultSession&) = delete;

    [[nodiscard]] bool open(const std::filesystem::path& path, const Secret& masterPassword);
    [[nodiscard]] bool create(const std::filesystem::path& path, const Secret& masterPassword);
    void lock() noexcept;
    [[nodiscard]] bool checkAvailability();
    [[nodiscard]] SecretResult backup(const std::filesystem::path& destination, const Prompt& prompt);
    [[nodiscard]] bool restore(const std::filesystem::path& source, const std::filesystem::path& destination,
                               const Secret& password);
    [[nodiscard]] bool isUnlocked() const;
    [[nodiscard]] std::vector<Account> search(std::string_view query = {}) const;
    [[nodiscard]] std::optional<AccountId> add(const AccountFields& fields, const Secret& password);
    [[nodiscard]] bool edit(AccountId id, const AccountFields& fields, const Secret* replacement = nullptr);
    [[nodiscard]] bool remove(AccountId id);

    [[nodiscard]] SecretResult usePassword(
        AccountId id, SecretAction action, const Prompt& prompt, const Deliver& deliver);

private:
    [[nodiscard]] SecretResult authorize(AccountId id, SecretAction action, const Prompt& prompt,
                                         const std::function<bool()>& perform);
    [[nodiscard]] bool canUseAccounts() const;
    [[nodiscard]] bool start(const std::filesystem::path& path, const Secret& password, bool createNew);

    VaultStorage& storage_;
    std::function<bool()> desktopUnlocked_;
    bool unlocked_ = false;
    bool inChallenge_ = false;
    unsigned int failures_ = 0;
    std::chrono::steady_clock::time_point retryAfter_{};
};

}
