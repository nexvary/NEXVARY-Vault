#pragma once

#include "vault_session.h"

#include <QPointer>
#include <QWidget>
#include <functional>

class QDialog;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class QTimer;

namespace vault {

// A backend and managed clipboard are provided by the owning application.
class VaultPage final : public QWidget {
public:
    using Copy = std::function<bool(const QString&)>;
    using ClearCopy = std::function<void()>;
    VaultPage(VaultSession& session, Copy copy, ClearCopy clearCopy, bool arabic, QWidget* parent = nullptr);
    ~VaultPage() override;

    void lock();
    void setArabic(bool arabic);

private:
    QString label(const char* english, const char* arabic) const;
    bool acceptDialog(QDialog& dialog);
    std::optional<Secret> promptMaster();
    void start(bool create);
    void backup();
    void restore();
    void refresh();
    void editSelected(bool create);
    void useSelected(SecretAction action);
    void clearReveal();

    VaultSession& session_;
    Copy copy_;
    ClearCopy clearCopy_;
    bool arabic_;
    QLineEdit* search_;
    QTableWidget* accounts_;
    QLabel* reveal_;
    QLabel* status_;
    QTimer* revealTimer_;
    QPushButton* create_;
    QPushButton* open_;
    QPushButton* lock_;
    QPushButton* backup_;
    QPushButton* restore_;
    QPushButton* add_;
    QPushButton* edit_;
    QPushButton* remove_;
    QPushButton* show_;
    QPushButton* copyButton_;
    std::vector<Account> rows_;
    QPointer<QDialog> activeDialog_;
    std::uint64_t selectionRevision_ = 0;
};

}
