// SPDX-License-Identifier: GPL-3.0-only
#include "kdbx_storage.h"

#include "core/Database.h"
#include "core/Entry.h"
#include "core/EntryAttributes.h"
#include "core/Group.h"
#include "crypto/Crypto.h"
#include "crypto/CryptoHash.h"
#include "crypto/kdf/Argon2Kdf.h"
#include "format/Kdbx4Reader.h"
#include "format/Kdbx4Writer.h"
#include "keys/CompositeKey.h"
#include "keys/PasswordKey.h"

#include <botan/mem_ops.h>

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QSaveFile>
#include <QTemporaryFile>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>

#include <map>
#include <utility>

namespace {

bool cryptoReady()
{
    static const bool ready = Crypto::init();
    return ready;
}

constexpr qint64 MaxFileSize = 32 * 1024 * 1024;
constexpr auto MemoryKiB = 64ULL * 1024;
const auto CategoryKey = QStringLiteral("NEXVARY.Category");

QString toQtPath(const std::filesystem::path& path)
{
    return QFileInfo(QString::fromStdWString(path.wstring())).absoluteFilePath();
}

void wipe(QByteArray& bytes)
{
    if (!bytes.isEmpty()) {
        Botan::secure_scrub_memory(bytes.data(), static_cast<std::size_t>(bytes.size()));
    }
}

QSharedPointer<const CompositeKey> composite(const vault::Secret& password)
{
    const auto bytes = password.bytes();
    auto key = QSharedPointer<CompositeKey>::create();
    auto digest = CryptoHash::hash(QByteArray::fromRawData(bytes.data(), static_cast<qsizetype>(bytes.size())),
                                   CryptoHash::Sha256);
    key->addKey(PasswordKey::fromRawKey(digest));
    wipe(digest);
    return key;
}

class VaultReader final : public Kdbx4Reader {
public:
    bool readDatabaseImpl(QIODevice* device, const QByteArray& header,
                          QSharedPointer<const CompositeKey> key, Database* db) override
    {
        const auto kdf = db->kdf().dynamicCast<Argon2Kdf>();
        if (!kdf || kdf->type() != Argon2Kdf::Type::Argon2id
            || kdf->version() != 0x13 || kdf->seed().size() != 32
            || kdf->memory() < MemoryKiB || kdf->memory() > 256ULL * 1024
            || kdf->rounds() < 2 || kdf->rounds() > 10
            || kdf->parallelism() < 1 || kdf->parallelism() > 8
            || db->compressionAlgorithm() != Database::CompressionNone) {
            return false;
        }
        return Kdbx4Reader::readDatabaseImpl(device, header, std::move(key), db) && device->atEnd();
    }
};

std::unique_ptr<Database> decode(const QByteArray& encrypted, QSharedPointer<const CompositeKey> key)
{
    if (encrypted.isEmpty()) {
        return {};
    }
    QBuffer input;
    input.setData(encrypted);
    if (!input.open(QIODevice::ReadOnly)) {
        return {};
    }
    quint32 sig1 = 0, sig2 = 0, version = 0;
    if (!KdbxReader::readMagicNumbers(&input, sig1, sig2, version)
        || sig1 != KeePass2::SIGNATURE_1 || sig2 != KeePass2::SIGNATURE_2
        || version != KeePass2::FILE_VERSION_4_1) {
        return {};
    }
    auto db = std::make_unique<Database>();
    VaultReader reader;
    if (!reader.readDatabase(&input, std::move(key), db.get())) {
        return {};
    }
    return db;
}

QByteArray readEncrypted(const QString& path)
{
    QFile file(path);
    if (!QFileInfo(file).isFile() || !file.open(QIODevice::ReadOnly)
        || file.size() <= 0 || file.size() > MaxFileSize) {
        return {};
    }
    const auto image = file.read(MaxFileSize + 1);
    return image.size() > MaxFileSize || file.error() != QFileDevice::NoError || !file.atEnd() ? QByteArray{} : image;
}

QByteArray encode(Database& db)
{
    // KeePassXC recalculates the minimum version when the header sets a KDF.
    db.setFormatVersion(KeePass2::FILE_VERSION_4_1);
    QBuffer output;
    Kdbx4Writer writer;
    if (!output.open(QIODevice::WriteOnly) || !writer.writeDatabase(&output, &db)
        || output.size() > MaxFileSize) {
        return {};
    }
    return output.data();
}

bool flushEncrypted(QFileDevice& file)
{
    if (!file.flush()) {
        return false;
    }
    const auto handle = reinterpret_cast<HANDLE>(_get_osfhandle(file.handle()));
    return handle != INVALID_HANDLE_VALUE && FlushFileBuffers(handle) != FALSE;
}

bool writeNew(const QString& destination, const QByteArray& image)
{
    if (image.isEmpty() || QFileInfo::exists(destination)) {
        return false;
    }
    const auto folder = QFileInfo(destination).absolutePath();
    QTemporaryFile staging(QDir(folder).filePath(QStringLiteral(".nexvary-XXXXXX")));
    if (!staging.open() || staging.write(image) != image.size() || !flushEncrypted(staging)) {
        return false;
    }
    if (!staging.rename(destination)) {
        return false;
    }
    staging.setAutoRemove(false);
    return true;
}

void update(Entry& entry, const vault::AccountFields& fields, const vault::Secret* password)
{
    entry.setTitle(QString::fromStdString(fields.title));
    entry.setUrl(QString::fromStdString(fields.website));
    entry.setUsername(QString::fromStdString(fields.username));
    entry.setNotes(QString::fromStdString(fields.notes));
    entry.attributes()->set(CategoryKey, QString::fromStdString(fields.category));
    if (password) {
        const auto bytes = password->bytes();
        entry.setPassword(QString::fromUtf8(bytes.data(), static_cast<qsizetype>(bytes.size())));
    }
}

}

namespace vault {

struct KdbxStorage::State {
    std::unique_ptr<Database> db;
    QByteArray image;
    QString path;
    std::unique_ptr<QLockFile> lock;
    std::map<AccountId, QUuid> ids;
    AccountId nextId = 1;

    void index()
    {
        for (const auto* entry : db->rootGroup()->entriesRecursive()) {
            ids.emplace(nextId++, entry->uuid());
        }
    }

    Entry* find(Database& database, AccountId id) const
    {
        const auto it = ids.find(id);
        return it == ids.end() ? nullptr : database.rootGroup()->findEntryByUuid(it->second);
    }

    bool apply(const std::function<bool(Database&)>& change)
    {
        auto staged = decode(image, db->key());
        if (!staged || !change(*staged)) {
            return false;
        }
        const auto encrypted = encode(*staged);
        if (encrypted.isEmpty()) {
            return false;
        }
        QSaveFile transaction(path);
        transaction.setDirectWriteFallback(false);
        if (!transaction.open(QIODevice::WriteOnly) || transaction.write(encrypted) != encrypted.size()
            || !flushEncrypted(transaction) || readEncrypted(path) != image || !transaction.commit()) {
            return false;
        }
        db = std::move(staged);
        image = encrypted;
        return true;
    }
};

KdbxStorage::KdbxStorage() = default;
KdbxStorage::~KdbxStorage() = default;

bool KdbxStorage::open(const std::filesystem::path& path, const Secret& password)
{
    if (state_ || !cryptoReady()) {
        return false;
    }
    auto next = std::make_unique<State>();
    next->path = toQtPath(path);
    const auto canonical = QFileInfo(next->path).canonicalFilePath();
    if (canonical.isEmpty()) {
        return false;
    }
    next->path = canonical;
    next->lock = std::make_unique<QLockFile>(next->path + QStringLiteral(".lock"));
    next->lock->setStaleLockTime(0);
    if (!next->lock->tryLock(0)) {
        return false;
    }
    next->image = readEncrypted(next->path);
    next->db = decode(next->image, composite(password));
    if (!next->db) {
        return false;
    }
    next->index();
    state_ = std::move(next);
    return true;
}

bool KdbxStorage::create(const std::filesystem::path& path, const Secret& password)
{
    if (state_ || !cryptoReady()) {
        return false;
    }
    auto next = std::make_unique<State>();
    next->path = toQtPath(path);
    next->lock = std::make_unique<QLockFile>(next->path + QStringLiteral(".lock"));
    next->lock->setStaleLockTime(0);
    if (!next->lock->tryLock(0) || QFileInfo::exists(next->path)) {
        return false;
    }
    next->db = std::make_unique<Database>();
    auto& db = *next->db;
    db.setCipher(KeePass2::CIPHER_AES256);
    db.setCompressionAlgorithm(Database::CompressionNone);
    db.rootGroup()->setUuid(QUuid::createUuid());
    db.rootGroup()->setName(QStringLiteral("NEXVARY Vault"));
    auto kdf = QSharedPointer<Argon2Kdf>::create(Argon2Kdf::Type::Argon2id);
    if (!kdf->setMemory(MemoryKiB) || !kdf->setParallelism(2)
        || !kdf->setRounds(3) || !kdf->setVersion(0x13)) {
        return false;
    }
    db.setKdf(kdf);
    if (!db.setKey(composite(password), true, true)) {
        return false;
    }
    next->image = encode(db);
    if (!writeNew(next->path, next->image)) {
        return false;
    }
    state_ = std::move(next);
    return true;
}

void KdbxStorage::close() noexcept { state_.reset(); }

bool KdbxStorage::available() const
{
    return state_ && QFileInfo(state_->path).isFile();
}

bool KdbxStorage::backup(const std::filesystem::path& destination)
{
    return state_ && writeNew(toQtPath(destination), state_->image);
}

bool KdbxStorage::restore(const std::filesystem::path& source, const std::filesystem::path& destination,
                          const Secret& password)
{
    if (state_ || !cryptoReady()) {
        return false;
    }
    const auto image = readEncrypted(toQtPath(source));
    const auto target = toQtPath(destination);
    return decode(image, composite(password)) && writeNew(target, image);
}

std::vector<Account> KdbxStorage::accounts() const
{
    std::vector<Account> result;
    if (state_) {
        for (const auto& [id, uuid] : state_->ids) {
            const auto* entry = state_->db->rootGroup()->findEntryByUuid(uuid);
            if (entry) {
                result.push_back({id, {entry->title().toStdString(), entry->url().toStdString(),
                    entry->username().toStdString(), entry->attributes()->value(CategoryKey).toStdString(),
                    entry->notes().toStdString()}});
            }
        }
    }
    return result;
}

std::optional<AccountId> KdbxStorage::add(const AccountFields& fields, const Secret& password)
{
    const auto uuid = QUuid::createUuid();
    if (!state_ || !state_->apply([&](Database& db) {
        auto* entry = new Entry();
        entry->setUuid(uuid);
        update(*entry, fields, &password);
        entry->setGroup(db.rootGroup());
        return true;
    })) {
        return std::nullopt;
    }
    const auto id = state_->nextId++;
    state_->ids.emplace(id, uuid);
    return id;
}

bool KdbxStorage::edit(AccountId id, const AccountFields& fields, const Secret* replacement)
{
    return state_ && state_->apply([&](Database& db) {
        auto* entry = state_->find(db, id);
        if (!entry) {
            return false;
        }
        update(*entry, fields, replacement);
        return true;
    });
}

bool KdbxStorage::remove(AccountId id)
{
    if (!state_ || !state_->apply([&](Database& db) {
        auto* entry = state_->find(db, id);
        if (!entry) {
            return false;
        }
        delete entry;
        return true;
    })) {
        return false;
    }
    state_->ids.erase(id);
    return true;
}

bool KdbxStorage::verifyMasterPassword(const Secret& password)
{
    if (!state_ || password.bytes().empty()) {
        return false;
    }
    QByteArray candidate;
    const bool derived = composite(password)->transform(*state_->db->kdf(), candidate);
    auto expected = state_->db->transformedDatabaseKey();
    const bool matches = derived && candidate.size() == 32 && expected.size() == 32
        && Botan::constant_time_compare(reinterpret_cast<const uint8_t*>(candidate.constData()),
                                        reinterpret_cast<const uint8_t*>(expected.constData()), 32);
    wipe(candidate);
    wipe(expected);
    return matches;
}

std::optional<Secret> KdbxStorage::readPassword(AccountId id)
{
    const auto* entry = state_ ? state_->find(*state_->db, id) : nullptr;
    if (!entry) {
        return std::nullopt;
    }
    auto bytes = entry->password().toUtf8();
    Secret password(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    wipe(bytes);
    return password;
}

}
