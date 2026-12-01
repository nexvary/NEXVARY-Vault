#include "vault_fixture.h"

#include <thread>

using namespace vault;
using namespace vault_test;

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
