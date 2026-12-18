#pragma once

#include "vault_session.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>

namespace vault_test {

using namespace vault;

inline void verify(bool condition, const char* description)
{
    if (!condition) {
        std::cerr << description << '\n';
        std::exit(EXIT_FAILURE);
    }
}

inline std::string syntheticSecret()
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
    bool available() const override { return true; }

    bool backup(const std::filesystem::path&) override { return false; }
    bool restore(const std::filesystem::path&, const std::filesystem::path&, const Secret&) override
    {
        return false;
    }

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

