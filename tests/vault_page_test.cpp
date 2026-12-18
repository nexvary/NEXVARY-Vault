#include "vault_fixture.h"
#include "vault_page.h"

#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>

using namespace vault;
using namespace vault_test;

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    Fixture fixture;
    VaultSession session(fixture);
    const auto master = syntheticSecret();
    const auto saved = syntheticSecret();
    const auto savedText = QString::fromStdString(saved);
    verify(session.create("fixture-only.kdbx", Secret(master)), "Fixture create failed");
    verify(session.add({"sample", "", "", "category", ""}, Secret(saved)).has_value(),
           "Fixture addition failed");

    unsigned int copies = 0;
    VaultPage page(session, [&](const QString& password) {
        ++copies;
        return password == savedText;
    }, [] {}, false);
    page.show();
    auto* table = page.findChild<QTableWidget*>();
    verify(table && table->rowCount() == 1, "The account was not listed");
    table->selectRow(0);

    const auto button = [&](const char* name) -> QPushButton* {
        for (auto* control : page.findChildren<QPushButton*>()) {
            if (control->text() == QString::fromUtf8(name)) {
                return control;
            }
        }
        verify(false, "Expected vault button missing");
        return nullptr;
    };
    const auto visible = [&] {
        for (auto* label : page.findChildren<QLabel*>()) {
            if (label->text() == savedText && label->isVisible()) {
                return true;
            }
        }
        return false;
    };
    const auto answer = [&](const std::string& value, bool accept) {
        QTimer::singleShot(0, &page, [&, value, accept] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            verify(dialog, "Expected a fresh master-password dialog");
            auto* input = dialog->findChild<QLineEdit*>();
            verify(input && input->echoMode() == QLineEdit::Password, "Master prompt was unmasked");
            input->setText(QString::fromStdString(value));
            if (accept) {
                dialog->accept();
            } else {
                dialog->reject();
            }
        });
    };

    verify(!visible(), "Saved password was shown by default");
    answer(master, true);
    button("Reveal password")->click();
    verify(visible() && fixture.checks == 1, "Fresh reveal did not display the password");
    answer(master, false);
    button("Copy password")->click();
    verify(!visible() && copies == 0 && fixture.checks == 1, "Cancel copied or left the password exposed");
    answer(master, true);
    button("Copy password")->click();
    verify(copies == 1 && fixture.checks == 2, "Fresh copy did not verify independently");

    QTimer::singleShot(0, &page, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        verify(dialog, "Expected a master-password dialog before selection changed");
        table->clearSelection();
        table->selectRow(0);
        dialog->findChild<QLineEdit*>()->setText(QString::fromStdString(master));
        dialog->accept();
    });
    button("Reveal password")->click();
    verify(!visible() && fixture.checks == 2, "A changed selection preserved an old challenge");

    QTimer::singleShot(0, &page, [&] {
        auto* confirmation = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        verify(confirmation && confirmation->text().contains(QStringLiteral("sample"))
               && !confirmation->text().contains(savedText), "Unexpected deletion confirmation");
        confirmation->defaultButton()->click();
    });
    button("Delete")->click();
    verify(table->rowCount() == 1 && session.search().size() == 1, "Cancel changed the vault");

    QTimer::singleShot(0, &page, [&] { page.lock(); });
    button("Reveal password")->click();
    verify(!visible() && !session.isUnlocked() && fixture.checks == 2 && table->rowCount() == 0,
           "Lock during prompt did not clear the page and reject the challenge");
}
