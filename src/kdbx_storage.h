// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "vault_session.h"

#include <memory>

namespace vault {

class KdbxStorage final : public VaultStorage {
public:
    KdbxStorage();
    ~KdbxStorage() override;

private:
    bool open(const std::filesystem::path& path, const Secret& masterPassword) override;
    bool create(const std::filesystem::path& path, const Secret& masterPassword) override;
    void close() noexcept override;
    bool available() const override;
    bool backup(const std::filesystem::path& destination) override;
    bool restore(const std::filesystem::path& source, const std::filesystem::path& destination,
                 const Secret& password) override;
    std::vector<Account> accounts() const override;
    std::optional<AccountId> add(const AccountFields& fields, const Secret& password) override;
    bool edit(AccountId id, const AccountFields& fields, const Secret* replacement) override;
    bool remove(AccountId id) override;
    bool verifyMasterPassword(const Secret& masterPassword) override;
    std::optional<Secret> readPassword(AccountId id) override;

    struct State;
    std::unique_ptr<State> state_;
};

}
