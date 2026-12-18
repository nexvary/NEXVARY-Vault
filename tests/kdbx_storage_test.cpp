// SPDX-License-Identifier: GPL-3.0-only
#include "kdbx_storage.h"
#include "vault_fixture.h"

#include "core/Database.h"
#include "core/Group.h"
#include "crypto/kdf/Argon2Kdf.h"
#include "format/Kdbx4Reader.h"
#include "format/Kdbx4Writer.h"
#include "keys/CompositeKey.h"
#include "keys/PasswordKey.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStorageInfo>
#include <QProcess>
#include <QTemporaryDir>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <thread>

using namespace vault;
using namespace vault_test;

namespace {

struct ProfileFixture {
    const char* filename;
    Database::CompressionAlgorithm compression = Database::CompressionNone;
    quint64 memoryKiB = 64ULL * 1024;
    int iterations = 3;
    quint32 lanes = 2;
};

void writeProfileFixture(const std::filesystem::path& path, const ProfileFixture& profile,
                         const std::string& master)
{
    auto kdf = QSharedPointer<Argon2Kdf>::create(Argon2Kdf::Type::Argon2id);
    verify(kdf->setVersion(0x13) && kdf->setMemory(profile.memoryKiB)
           && kdf->setRounds(profile.iterations) && kdf->setParallelism(profile.lanes),
           "Invalid KeePassXC fixture parameters");

    Database db;
    db.setCipher(KeePass2::CIPHER_AES256);
    db.setCompressionAlgorithm(profile.compression);
    db.rootGroup()->setUuid(QUuid::createUuid());
    db.setKdf(kdf);
    db.setFormatVersion(KeePass2::FILE_VERSION_4_1);
    auto key = QSharedPointer<CompositeKey>::create();
    key->addKey(QSharedPointer<PasswordKey>::create(QString::fromStdString(master)));
    verify(db.setKey(key, false, false, false), "Could not set the fixture key");

    QBuffer image;
    Kdbx4Writer writer;
    verify(image.open(QIODevice::ReadWrite) && writer.writeDatabase(&image, &db) && image.seek(0),
           "Could not write encrypted profile fixture");

    // Confirm the pinned reader authenticates the file without the application profile checks.
    quint32 sig1 = 0, sig2 = 0, version = 0;
    Database reopened;
    Kdbx4Reader reader;
    const bool authenticated = KdbxReader::readMagicNumbers(&image, sig1, sig2, version)
        && version == KeePass2::FILE_VERSION_4_1 && reader.readDatabase(&image, key, &reopened);
    verify(authenticated,
           qPrintable(QStringLiteral("KeePassXC could not open %1: %2")
                          .arg(QString::fromLatin1(profile.filename), reader.errorString())));
    const auto reopenedKdf = reopened.kdf().dynamicCast<Argon2Kdf>();
    verify(reopenedKdf && reopenedKdf->type() == Argon2Kdf::Type::Argon2id
           && reopenedKdf->memory() == profile.memoryKiB && reopenedKdf->rounds() == profile.iterations
           && reopenedKdf->parallelism() == profile.lanes && reopened.compressionAlgorithm() == profile.compression,
           "KeePassXC changed the requested fixture profile");

    QFile file(QString::fromStdWString(path.wstring()));
    verify(file.open(QIODevice::WriteOnly) && file.write(image.data()) == image.size() && file.flush(),
           "Could not save encrypted profile fixture");
}

void verifyFullVolume(const QString& root)
{
    QTemporaryDir volumeFiles(QDir(root).filePath(QStringLiteral("nexvary-full-XXXXXX")));
    QTemporaryDir recoveryFiles;
    verify(volumeFiles.isValid() && recoveryFiles.isValid(), "Could not create disk-full fixtures");
    const auto path = [](const QTemporaryDir& directory, const QString& name) {
        return std::filesystem::path(directory.filePath(name).toStdWString());
    };
    const auto original = path(volumeFiles, QStringLiteral("original.kdbx"));
    const auto backup = path(recoveryFiles, QStringLiteral("backup.kdbx"));
    const auto restore = path(volumeFiles, QStringLiteral("restored.kdbx"));
    const auto master = syntheticSecret();
    const auto password = syntheticSecret();
    const auto prompt = [&](AccountId, SecretAction) -> std::optional<Secret> { return Secret(master); };

    KdbxStorage storage;
    VaultSession session(storage);
    verify(session.create(original, Secret(master)), "Could not create vault on the test volume");
    AccountFields fields{"Committed account", "example.invalid", "synthetic user", "Test", std::string(1024 * 1024, 'x')};
    const auto id = session.add(fields, Secret(password));
    verify(id.has_value(), "Could not save the baseline account");
    verify(session.backup(backup, prompt) == SecretResult::Completed, "Could not back up the baseline vault");

    QFile diskFill(volumeFiles.filePath(QStringLiteral("disk-fill.bin")));
    verify(diskFill.open(QIODevice::WriteOnly | QIODevice::Unbuffered), "Could not open the disk fill file");
    const QByteArray block(64 * 1024, 'x');
    while (diskFill.write(block) == block.size()) {
    }
    diskFill.close();
    const QStorageInfo full(root);
    verify(full.bytesAvailable() >= 0 && full.bytesAvailable() < block.size(), "Test volume did not run out of space");

    auto changed = fields;
    changed.title = "Uncommitted edit";
    verify(!session.edit(*id, changed), "Save unexpectedly succeeded on the full volume");
    const auto active = session.search();
    verify(active.size() == 1 && active.front().fields.title == fields.title, "Failed save changed the active account");
    session.lock();
    verify(!session.restore(backup, restore, Secret(master))
           && !QFileInfo::exists(QString::fromStdWString(restore.wstring())), "Failed restore left a destination file");

    verify(diskFill.remove(), "Could not free space on the test volume");
    QFile originalFile(QString::fromStdWString(original.wstring()));
    QFile backupFile(QString::fromStdWString(backup.wstring()));
    verify(originalFile.open(QIODevice::ReadOnly) && backupFile.open(QIODevice::ReadOnly)
           && originalFile.readAll() == backupFile.readAll(), "Failed save changed the committed ciphertext");
    verify(session.open(original, Secret(master)), "Committed vault did not reopen after freeing space");
    const auto reopened = session.search();
    verify(reopened.size() == 1 && reopened.front().fields.title == fields.title, "Reopened vault lost the committed account");
    session.lock();
    verify(session.restore(backup, restore, Secret(master)) && session.open(restore, Secret(master)),
           "Could not restore and open the backup after freeing space");
    const auto restored = session.search();
    verify(restored.size() == 1 && restored.front().fields.title == fields.title
           && restored.front().fields.notes == fields.notes, "Restored vault lost committed account data");
    verify(session.usePassword(restored.front().id, SecretAction::Reveal, prompt,
                               [&](SecretAction, std::span<const char> bytes) { return std::ranges::equal(bytes, password); })
               == SecretResult::Completed,
           "Restored vault lost the committed password");
    qInfo("Disk-full save and recovery passed on %s", full.fileSystemType().constData());
}

}

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    if (app.arguments().value(1) == QStringLiteral("--full-test-volume")) {
        verify(app.arguments().size() == 3, "Specify the root of a disposable test volume");
        const auto root = app.arguments().at(2);
        const QStorageInfo volume(root);
        verify(volume.isValid() && volume.isReady() && !volume.isRoot() && volume.rootPath() == QDir::fromNativeSeparators(root)
               && volume.bytesTotal() > 0 && volume.bytesTotal() <= 128LL * 1024 * 1024
               && volume.name().startsWith(QStringLiteral("NVQA")),
               "Disk-full testing requires a disposable CI volume");
        verifyFullVolume(root);
        return 0;
    }
    QTemporaryDir dir;
    verify(dir.isValid(), "Could not create temporary test directory");
    const auto path = [&](const char* name) {
        return std::filesystem::path(dir.filePath(QString::fromUtf8(name)).toStdWString());
    };
    const auto read = [](const std::filesystem::path& file) {
        QFile input(QString::fromStdWString(file.wstring()));
        verify(input.open(QIODevice::ReadOnly), "Could not read encrypted fixture");
        return input.readAll();
    };
    const auto write = [](const std::filesystem::path& file, const QByteArray& bytes) {
        QFile output(QString::fromStdWString(file.wstring()));
        verify(output.open(QIODevice::WriteOnly) && output.write(bytes) == bytes.size(), "Could not write corrupt fixture");
    };

    KdbxStorage storage;
    VaultSession session(storage);
    const auto master = syntheticSecret();
    const auto password = syntheticSecret();
    const auto wrong = master + "!";
    const auto vaultFile = path("خزنة الاختبار.kdbx");
    const auto backupFile = path("backup.kdbx");
    const auto restoreDirectory = dir.filePath(QStringLiteral("%1/%1/%1").arg(QString(90, u'x')));
    verify(QDir().mkpath(restoreDirectory), "Could not create a long Windows directory");
    const auto restoredFile = std::filesystem::path(
        QDir(restoreDirectory).filePath(QStringLiteral("خزنة مستعادة.kdbx")).toStdWString());
    verify(restoredFile.native().size() > 260, "Restore fixture path was not longer than MAX_PATH");
    const auto damagedFile = path("damaged.kdbx");
    verify(session.create(vaultFile, Secret(master)), "KDBX create failed");

    AccountFields fields{"Synthetic account", "example.invalid", "synthetic user", "Work", "synthetic note"};
    const auto id = session.add(fields, Secret(password));
    verify(id.has_value(), "KDBX account save failed");
    fields.category = "Personal";
    verify(session.edit(*id, fields), "KDBX edit failed");
    const auto saved = read(vaultFile);
    verify(saved.startsWith(QByteArray::fromHex("03d9a29a67fb4bb501000400")), "Invalid KDBX 4.1 header");
    verify(!saved.contains(QByteArray::fromStdString(password))
           && !saved.contains(QByteArray::fromStdString(fields.title)), "Plaintext found in vault file");

    const auto correct = [&](AccountId, SecretAction) -> std::optional<Secret> { return Secret(master); };
    const auto incorrect = [&](AccountId, SecretAction) -> std::optional<Secret> { return Secret(wrong); };
    unsigned int deliveries = 0;
    const auto deliver = [&](SecretAction, std::span<const char> bytes) {
        ++deliveries;
        return std::ranges::equal(bytes, password);
    };
    verify(session.usePassword(*id, SecretAction::Reveal, correct, deliver) == SecretResult::Completed,
           "KDBX master re-authentication failed after save");
    verify(session.usePassword(*id, SecretAction::Copy, incorrect, deliver) == SecretResult::Denied
           && deliveries == 1, "Incorrect KDBX master authorized a copy");
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    verify(session.backup(backupFile, correct) == SecretResult::Completed && read(backupFile) == saved,
           "Encrypted backup did not match committed image");
    verify(session.backup(backupFile, correct) == SecretResult::Unavailable, "Backup overwrote an existing path");

    KdbxStorage secondStorage;
    VaultSession second(secondStorage);
    verify(!second.open(vaultFile, Secret(master)), "Second writer acquired an open vault");
    session.lock();
    verify(!session.create(vaultFile, Secret(master)) && read(vaultFile) == saved, "Create overwrote existing file");
    verify(!session.open(vaultFile, Secret(wrong)), "Wrong master opened vault");
    verify(session.open(vaultFile, Secret(master)), "Correct master failed to reopen vault");
    const auto found = session.search("Personal");
    verify(found.size() == 1 && found.front().fields.notes == fields.notes, "Saved account was not read back");
    verify(session.usePassword(found.front().id, SecretAction::Copy, correct, deliver) == SecretResult::Completed,
           "Fresh authentication failed after reopen");

    // Deny replacement while allowing the provider to read the original. This
    // reaches QSaveFile::commit on Windows instead of failing the snapshot check.
    const auto openHandle = CreateFileW(vaultFile.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    verify(openHandle != INVALID_HANDLE_VALUE, "Could not hold the original file open");
    auto failedEdit = fields;
    failedEdit.title = "This edit must not commit";
    const bool editSucceeded = session.edit(found.front().id, failedEdit);
    CloseHandle(openHandle);
    verify(!editSucceeded && read(vaultFile) == saved && session.search().front().fields.title == fields.title,
           "Sharing violation did not preserve live and on-disk data");

    auto changed = saved;
    changed.append('\0');
    write(vaultFile, changed);
    verify(!session.remove(found.front().id) && session.search().size() == 1
           && read(vaultFile) == changed, "Failed write changed the in-memory state or overwrote an external change");
    session.lock();
    verify(!session.open(vaultFile, Secret(master)), "Trailing bytes were accepted");

    auto unsupported = saved;
    unsupported[8] = 0; // Change the minor version to KDBX 4.0.
    write(damagedFile, unsupported);
    verify(!session.open(damagedFile, Secret(master)), "Unsupported KDBX minor version opened");
    verify(!session.restore(damagedFile, restoredFile, Secret(master)), "Unsupported KDBX minor version restored");

    auto tampered = saved;
    const auto ciphertextByte = tampered.size() - 37; // Immediately before the final 36-byte HMAC block.
    tampered[ciphertextByte] = static_cast<char>(tampered.at(ciphertextByte) ^ 1);
    write(damagedFile, tampered);
    verify(!session.restore(damagedFile, restoredFile, Secret(master)), "Tampered ciphertext was accepted");

    auto truncated = saved;
    truncated.chop(36);
    write(damagedFile, truncated);
    verify(!session.restore(damagedFile, restoredFile, Secret(master)), "Missing authenticated terminal block was accepted");

    const ProfileFixture rejectedProfiles[] = {
        {"compressed.kdbx", Database::CompressionGZip},
        {"memory-below-minimum.kdbx", Database::CompressionNone, 64ULL * 1024 - 1},
        {"memory-above-maximum.kdbx", Database::CompressionNone, 256ULL * 1024 + 1},
        {"iterations-below-minimum.kdbx", Database::CompressionNone, 64ULL * 1024, 1},
        {"iterations-above-maximum.kdbx", Database::CompressionNone, 64ULL * 1024, 11},
        {"lanes-above-maximum.kdbx", Database::CompressionNone, 64ULL * 1024, 3, 9},
    };
    const auto rejectedRestore = path("rejected-restore.kdbx");
    for (const auto& profile : rejectedProfiles) {
        const auto fixture = path(profile.filename);
        writeProfileFixture(fixture, profile, master);
        verify(!session.open(fixture, Secret(master)) && !session.isUnlocked(),
               qPrintable(QStringLiteral("Opened unsupported profile: %1").arg(QString::fromLatin1(profile.filename))));
        verify(!session.restore(fixture, rejectedRestore, Secret(master))
               && !QFileInfo::exists(QString::fromStdWString(rejectedRestore.wstring())),
               qPrintable(QStringLiteral("Restored unsupported profile: %1").arg(QString::fromLatin1(profile.filename))));
    }

    verify(!session.restore(backupFile, restoredFile, Secret(wrong)), "Wrong master restored a backup");
    verify(session.restore(backupFile, restoredFile, Secret(master)), "Valid backup restore failed");
    verify(read(restoredFile) == saved && second.open(restoredFile, Secret(master)), "Restored image did not reopen");
    const auto restored = second.search();
    verify(restored.size() == 1 && restored.front().fields.title == fields.title
           && restored.front().fields.website == fields.website && restored.front().fields.username == fields.username
           && restored.front().fields.category == fields.category && restored.front().fields.notes == fields.notes,
           "Restored account metadata differs");
    verify(second.usePassword(restored.front().id, SecretAction::Reveal, correct, deliver) == SecretResult::Completed,
           "Restored account password differs");
    verify(second.remove(restored.front().id) && second.search().empty(), "Restored account could not be deleted");
    second.lock();
    verify(session.open(restoredFile, Secret(master)) && session.search().empty(), "Deletion did not persist");
    session.lock();

    // A separate pinned KeePassXC CLI process must open the NEXVARY backup.
    // Supply the generated master on stdin and request only database metadata.
    const auto cli = app.arguments().value(1);
    verify(!cli.isEmpty(), "Pass the pinned keepassxc-cli executable path");
    QProcess compatibility;
    compatibility.start(cli, {QStringLiteral("db-info"), QStringLiteral("--quiet"),
        QString::fromStdWString(backupFile.wstring())});
    verify(compatibility.waitForStarted(5000), "Could not start the pinned KeePassXC CLI");
    const auto input = QByteArray::fromStdString(master) + '\n';
    verify(compatibility.write(input) == input.size(), "Could not supply the synthetic master to the CLI");
    compatibility.closeWriteChannel();
    verify(compatibility.waitForFinished(20000) && compatibility.exitStatus() == QProcess::NormalExit
           && compatibility.exitCode() == 0, "Pinned KeePassXC CLI could not open the NEXVARY backup");
    const auto info = compatibility.readAllStandardOutput();
    verify(info.contains("AES") && info.contains("Argon2id"), "Unexpected KDBX profile in KeePassXC CLI");
}
