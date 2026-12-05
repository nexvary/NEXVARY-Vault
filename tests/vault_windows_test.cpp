// SPDX-License-Identifier: GPL-3.0-only
#include "kdbx_storage.h"
#include "vault_fixture.h"
#include "vault_page.h"
#include "windows_session.h"

#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbt.h>

using namespace vault;
using namespace vault_test;

namespace {

void waitUntil(const QElapsedTimer& time, int deadline)
{
    const qint64 remaining = deadline - time.elapsed();
    if (remaining > 0) {
        QEventLoop loop;
        QTimer::singleShot(static_cast<int>(remaining), Qt::PreciseTimer, &loop, &QEventLoop::quit);
        loop.exec();
    }
}

}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QTemporaryDir folder;
    verify(folder.isValid(), "Could not prepare test vault path");
    const auto file = folder.filePath(QStringLiteral("real.kdbx"));
    const auto vaultPath = std::filesystem::path(file.toStdWString());
    const auto master = syntheticSecret();
    const auto saved = syntheticSecret();
    const auto savedText = QString::fromStdString(saved);

    KdbxStorage storage;
    bool desktopUnlocked = true;
    VaultSession session(storage, [&] { return desktopUnlocked; });
    verify(session.create(vaultPath, Secret(master)), "Could not create real KDBX");
    verify(session.add({"Synthetic", "example.invalid", "", "", ""}, Secret(saved)).has_value(),
           "Could not add test credential");

    VaultPage* page = nullptr;
    WindowsSession window([&] { page->lock(); });
    auto* layout = new QVBoxLayout(&window);
    VaultPage body(session, [&](const QString& password) { return window.copyPassword(password); },
                   [&] { window.clearClipboard(); }, false, &window);
    page = &body;
    layout->addWidget(page);
    window.show();
    auto* table = body.findChild<QTableWidget*>();
    verify(table && table->rowCount() == 1, "Real stored entry missing");
    const auto select = [&] { table->selectRow(0); };
    const auto action = [&](const char* name) -> QPushButton* {
        for (auto* button : body.findChildren<QPushButton*>()) {
            if (button->text() == QString::fromUtf8(name)) {
                return button;
            }
        }
        verify(false, "Vault action was not found");
        return nullptr;
    };
    const auto shown = [&] {
        for (const auto* label : body.findChildren<QLabel*>()) {
            if (label->isVisible() && label->text() == savedText) {
                return true;
            }
        }
        return false;
    };

    unsigned int prompts = 0;
    const auto answer = [&](const std::string& input, bool accept) {
        QTimer::singleShot(0, &body, [&, input, accept] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            verify(dialog != nullptr, "A fresh password prompt was missing");
            auto* password = dialog->findChild<QLineEdit*>();
            verify(password && password->echoMode() == QLineEdit::Password, "Password prompt was unmasked");
            ++prompts;
            password->setText(QString::fromStdString(input));
            if (accept) {
                dialog->accept();
            } else {
                dialog->reject();
            }
        });
    };

    const auto reopen = [&] {
        verify(session.open(vaultPath, Secret(master)), "Could not reopen real KDBX");
        auto* search = body.findChild<QLineEdit*>();
        verify(search != nullptr, "Search input missing");
        search->setText(QStringLiteral("Synthetic"));
        select();
    };

    select();
    verify(!shown(), "Stored password was revealed by default");
    app.clipboard()->setText(QStringLiteral("replacement fixture"));
    answer(master + "!", true);
    action("Copy password")->click();
    verify(app.clipboard()->text() == QStringLiteral("replacement fixture"), "Wrong master changed clipboard");
    answer(master, false);
    action("Reveal password")->click();
    verify(!shown() && prompts == 2, "Canceled attempt revealed a password");
    QElapsedTimer clock;
    clock.start();
    waitUntil(clock, 1100);

    answer(master, true);
    action("Copy password")->click();
    verify(app.clipboard()->text() == savedText, "First verified copy failed");
    answer(master, true);
    action("Copy password")->click();
    clock.restart();
    verify(app.clipboard()->text() == savedText, "Verified copy did not reach Windows clipboard");
    answer(master, true);
    action("Reveal password")->click();
    verify(shown(), "First verified reveal failed");
    answer(master, true);
    action("Reveal password")->click();
    const auto revealTime = static_cast<int>(clock.elapsed());
    verify(shown() && prompts == 6, "Repeated reveal or copy reused a previous challenge");
    window.hide();
    // Hidden windows should not receive incidental desktop mouse movement.
    const auto revealTextPresent = [&] {
        for (const auto* label : body.findChildren<QLabel*>()) {
            if (label->text() == savedText) {
                return true;
            }
        }
        return false;
    };
    waitUntil(clock, 28500);
    verify(app.clipboard()->text() == savedText, "Clipboard expired early");
    waitUntil(clock, 32000);
    verify(!IsClipboardFormatAvailable(CF_UNICODETEXT), "Clipboard did not expire");
    waitUntil(clock, revealTime + 58500);
    verify(revealTextPresent(), "Reveal expired early");
    waitUntil(clock, revealTime + 62000);
    verify(!revealTextPresent(), "Reveal did not expire");
    waitUntil(clock, 178000);
    verify(session.isUnlocked(), "Vault locked early");
    waitUntil(clock, 183000);
    verify(!session.isUnlocked() && table->rowCount() == 0, "Three-minute idle did not clear the real vault");

    window.show();
    reopen();
    desktopUnlocked = false;
    answer(master, true);
    action("Reveal password")->click();
    verify(!shown() && !session.isUnlocked(), "A successful KDF bypassed the desktop lock check");
    desktopUnlocked = true;
    reopen();

    QTimer::singleShot(0, &body, [&] {
        SendMessageW(reinterpret_cast<HWND>(window.winId()), WM_POWERBROADCAST, PBT_APMSUSPEND, 0);
    });
    action("Reveal password")->click();
    verify(!session.isUnlocked() && !shown(), "Suspend did not cancel the password prompt");
    reopen();

    const auto mediaImage = folder.filePath(QStringLiteral("detached.kdbx"));
    QTimer::singleShot(0, &body, [&] {
        verify(QFile::rename(file, mediaImage), "Could not simulate unavailable vault path");
        DEV_BROADCAST_VOLUME event{};
        event.dbcv_size = sizeof(event);
        event.dbcv_devicetype = DBT_DEVTYP_VOLUME;
        SendMessageW(reinterpret_cast<HWND>(window.winId()), WM_DEVICECHANGE, DBT_DEVICEREMOVECOMPLETE,
                     reinterpret_cast<LPARAM>(&event));
    });
    action("Reveal password")->click();
    verify(!session.isUnlocked() && !shown() && table->rowCount() == 0,
           "Volume removal did not cancel the prompt and lock the vault");
    verify(QFile::rename(mediaImage, file), "Could not restore simulated volume path");
    reopen();
    verify(QFile::rename(file, mediaImage), "Could not simulate missing vault without volume message");
    clock.restart();
    waitUntil(clock, 2500);
    verify(!session.isUnlocked() && table->rowCount() == 0, "Missing path was not detected without a native notification");
}
