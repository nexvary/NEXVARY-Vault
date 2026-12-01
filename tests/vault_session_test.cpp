#include "vault_session.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <thread>

namespace {

using namespace vault;

void verify(bool condition, const char* description)
{
    if (!condition) {
        std::cerr << description << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::string syntheticSecret()
{
    std::random_device random;
    return std::to_string(random()) + std::to_string(random());
}

// Fixture only. The application has no in-memory fallback provider.
class Fixture final : public VaultStorage {
public:
    bool failWrite = false;
    unsigned int checks = 0;
    unsigned int reads = 0;

private:
    struct Row {
        AccountFields fields;
        std::string password;
    };

    bool open(const std::filesystem::path& path, const Secret& password) override
    {
        return path == path_ && std::ranges::equal(password.bytes(), master_);
    }

    bool create(const std::filesystem::path& path, const Secret& password) override
    {
        if (!path_.empty()) {
            return false;
        }
        path_ = path;
        master_.assign(password.bytes().begin(), password.bytes().end());
        return true;
    }

    void close() noexcept override {}

    std::vector<Account> accounts() const override
    {
        std::vector<Account> result;
        for (const auto& [id, row] : rows_) {
            result.push_back({id, row.fields});
        }
        return result;
    }

    std::optional<AccountId> add(const AccountFields& fields, const Secret& password) override
    {
        if (failWrite) {
            return std::nullopt;
        }
        const AccountId id = nextId_++;
        rows_.emplace(id, Row{fields, {password.bytes().begin(), password.bytes().end()}});
        return id;
    }

    bool edit(AccountId id, const AccountFields& fields, const Secret* replacement) override
    {
        const auto row = rows_.find(id);
        if (failWrite || row == rows_.end()) {
            return false;
        }
        row->second.fields = fields;
        if (replacement) {
            row->second.password.assign(replacement->bytes().begin(), replacement->bytes().end());
        }
        return true;
    }

    bool remove(AccountId id) override { return !failWrite && rows_.erase(id) == 1; }

    bool verifyMasterPassword(const Secret& input) override
    {
        ++checks;
        return std::ranges::equal(input.bytes(), master_);
    }

    std::optional<Secret> readPassword(AccountId id) override
    {
        ++reads;
        const auto row = rows_.find(id);
        if (row == rows_.end()) {
            return std::nullopt;
        }
        return Secret(row->second.password);
    }

    std::filesystem::path path_;
    std::string master_;
    std::map<AccountId, Row> rows_;
    AccountId nextId_ = 1;
};

}

int main()
{
    Fixture fixture;
    VaultSession session(fixture);
    const auto master = syntheticSecret();
    const auto password = syntheticSecret();
    const auto replacement = syntheticSecret();
    const auto wrong = master + "!";
    const std::filesystem::path path = "fixture-only.kdbx";
    AccountFields fields{"Sample", "example.invalid", "fixture", "Work", "synthetic note"};

    verify(!session.add(fields, Secret(password)), "Locked session accepted an addition");
    verify(session.create(path, Secret(master)), "Fixture create failed");
    verify(!session.create(path, Secret(master)), "Open session attempted to overwrite a vault");
    const auto id = session.add(fields, Secret(password));
    verify(id.has_value(), "Account addition failed");
    verify(session.search("WORK").size() == 1, "Category search failed");
    verify(session.search(password).empty(), "Search found a saved password");

    fields.category = "Personal";
    fixture.failWrite = true;
    verify(!session.edit(*id, fields), "Failed write was reported as a successful edit");
    verify(session.search("Work").size() == 1, "Failed edit modified the existing account");
    fixture.failWrite = false;
    verify(session.edit(*id, fields), "Metadata edit failed");
    verify(session.search("Personal").size() == 1, "Edited category was not searchable");

    session.lock();
    verify(session.search().empty(), "Locked session leaked accounts");
    verify(!session.open(path, Secret(wrong)), "Wrong password reopened the vault");
    verify(session.open(path, Secret(master)), "Correct password failed to reopen the vault");
    verify(session.search().size() == 1, "Fixture did not retain the committed account");

    unsigned int prompts = 0;
    unsigned int deliveries = 0;
    const auto prompt = [&](AccountId requested, SecretAction) -> std::optional<Secret> {
        ++prompts;
        verify(requested == *id, "Challenge was not scoped to the selected account");
        return Secret(master);
    };
    SecretAction delivered = SecretAction::Copy;
    std::string_view expected = password;
    const auto deliver = [&](SecretAction action, std::span<const char> value) {
        ++deliveries;
        delivered = action;
        return std::ranges::equal(value, expected);
    };

    verify(session.usePassword(*id, SecretAction::Reveal, prompt, deliver) == SecretResult::Completed,
           "Re-authenticated reveal failed");
    verify(delivered == SecretAction::Reveal, "Reveal was dispatched as a different action");
    verify(session.usePassword(*id, SecretAction::Copy, prompt, deliver) == SecretResult::Completed,
           "Re-authenticated copy failed");
    verify(delivered == SecretAction::Copy && prompts == 2 && fixture.checks == 2 && deliveries == 2,
           "Success was cached across operations");

    const auto cancel = [](AccountId, SecretAction) -> std::optional<Secret> { return std::nullopt; };
    verify(session.usePassword(*id, SecretAction::Reveal, cancel, deliver) == SecretResult::Canceled,
           "Canceled challenge was accepted");
    const auto wrongPrompt = [&](AccountId, SecretAction) -> std::optional<Secret> { return Secret(wrong); };
    verify(session.usePassword(*id, SecretAction::Copy, wrongPrompt, deliver) == SecretResult::Denied,
           "Wrong master password was accepted");
    verify(session.usePassword(*id, SecretAction::Copy, prompt, deliver) == SecretResult::Wait,
           "Rejected password did not start a retry delay");
    verify(fixture.reads == 2 && deliveries == 2, "Denied or canceled challenge reached the password");
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));

    const auto nested = [&](AccountId, SecretAction) -> std::optional<Secret> {
        verify(session.usePassword(*id, SecretAction::Copy, prompt, deliver) == SecretResult::Busy,
               "A second operation entered an active challenge");
        verify(!session.remove(*id), "An active challenge allowed account deletion");
        session.lock();
        verify(!session.open(path, Secret(master)), "An active canceled challenge allowed re-open");
        return Secret(master);
    };
    verify(session.usePassword(*id, SecretAction::Reveal, nested, deliver) == SecretResult::Locked,
           "A lock during the challenge did not invalidate the operation");
    verify(fixture.reads == 2, "A stale challenge reached the password");

    verify(session.open(path, Secret(master)), "Fixture reopen failed");
    const Secret updated(replacement);
    verify(session.edit(*id, fields, &updated), "Password replacement failed");
    expected = replacement;
    verify(session.usePassword(*id, SecretAction::Copy, prompt, deliver) == SecretResult::Completed,
           "Password replacement was not delivered after fresh verification");
    verify(session.remove(*id) && session.search().empty(), "Account deletion failed");
    verify(session.usePassword(*id, SecretAction::Reveal, wrongPrompt, deliver) == SecretResult::Denied,
           "A missing account exposed its existence before verification");
}
