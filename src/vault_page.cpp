#include "vault_page.h"

#include <QByteArray>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <utility>

namespace {

QString text(const std::string& value) { return QString::fromStdString(value); }

std::string field(const QLineEdit& input) { return input.text().toStdString(); }

vault::Secret readSecret(QLineEdit& input)
{
    auto bytes = input.text().toUtf8();
    vault::Secret result(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    volatile char* data = bytes.data();
    for (qsizetype i = 0; i < bytes.size(); ++i) {
        data[i] = 0;
    }
    input.clear();
    return result;
}

void passwordInput(QLineEdit& input)
{
    input.setEchoMode(QLineEdit::Password);
    input.setContextMenuPolicy(Qt::NoContextMenu);
    input.setInputMethodHints(Qt::ImhHiddenText | Qt::ImhSensitiveData | Qt::ImhNoPredictiveText);
}

void dialogButtons(QDialog& dialog, QFormLayout& form)
{
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    form.addRow(buttons);
}

}

namespace vault {

VaultPage::VaultPage(VaultSession& session, Copy copy, ClearCopy clearCopy, bool arabic, QWidget* parent)
    : QWidget(parent), session_(session), copy_(std::move(copy)), clearCopy_(std::move(clearCopy)),
      arabic_(arabic)
{
    setLayoutDirection(arabic ? Qt::RightToLeft : Qt::LeftToRight);
    auto* layout = new QVBoxLayout(this);
    auto* files = new QHBoxLayout;
    layout->addLayout(files);
    const auto button = [this](QHBoxLayout& bar, const QString& name) {
        auto* control = new QPushButton(name, this);
        bar.addWidget(control);
        return control;
    };
    create_ = button(*files, label("Create vault", "إنشاء خزنة"));
    open_ = button(*files, label("Open vault", "فتح الخزنة"));
    lock_ = button(*files, label("Lock", "قفل"));
    backup_ = button(*files, label("Backup", "نسخ احتياطي"));
    restore_ = button(*files, label("Restore", "استعادة"));
    search_ = new QLineEdit(this);
    search_->setPlaceholderText(label("Search accounts", "البحث في الحسابات"));
    search_->setAccessibleName(search_->placeholderText());
    layout->addWidget(search_);
    accounts_ = new QTableWidget(0, 4, this);
    accounts_->setHorizontalHeaderLabels({label("Account", "الحساب"), label("Website", "الموقع"),
        label("Username", "اسم المستخدم"), label("Category", "التصنيف")});
    accounts_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    accounts_->setAccessibleName(label("Accounts", "الحسابات"));
    accounts_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    accounts_->setSelectionMode(QAbstractItemView::SingleSelection);
    accounts_->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(accounts_);

    auto* controls = new QHBoxLayout;
    layout->addLayout(controls);
    add_ = button(*controls, label("Add", "إضافة"));
    edit_ = button(*controls, label("Edit", "تعديل"));
    remove_ = button(*controls, label("Delete", "حذف"));
    show_ = button(*controls, label("Reveal password", "إظهار كلمة المرور"));
    copyButton_ = button(*controls, label("Copy password", "نسخ كلمة المرور"));
    reveal_ = new QLabel(this);
    reveal_->setTextFormat(Qt::PlainText);
    reveal_->setTextInteractionFlags(Qt::NoTextInteraction);
    reveal_->setLayoutDirection(Qt::LeftToRight);
    reveal_->setWordWrap(true);
    layout->addWidget(reveal_);
    state_ = new QLabel(this);
    state_->setWordWrap(true);
    layout->addWidget(state_);
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    layout->addWidget(status_);
    revealTimer_ = new QTimer(this);
    revealTimer_->setSingleShot(true);
    revealTimer_->setTimerType(Qt::PreciseTimer);
    revealTimer_->setInterval(60000);
    connect(revealTimer_, &QTimer::timeout, this, &VaultPage::clearReveal);

    connect(create_, &QPushButton::clicked, this, [this] { start(true); });
    connect(open_, &QPushButton::clicked, this, [this] { start(false); });
    connect(lock_, &QPushButton::clicked, this, &VaultPage::lock);
    connect(backup_, &QPushButton::clicked, this, &VaultPage::backup);
    connect(restore_, &QPushButton::clicked, this, &VaultPage::restore);
    connect(search_, &QLineEdit::textChanged, this, &VaultPage::refresh);
    const auto selectionChanged = [this] {
        ++selectionRevision_;
        clearReveal();
        updateSelectionActions();
    };
    connect(accounts_, &QTableWidget::itemSelectionChanged, this, selectionChanged);
    connect(accounts_, &QTableWidget::currentItemChanged, this, selectionChanged);
    connect(add_, &QPushButton::clicked, this, [this] { editSelected(true); });
    connect(edit_, &QPushButton::clicked, this, [this] { editSelected(false); });
    connect(remove_, &QPushButton::clicked, this, &VaultPage::deleteSelected);
    connect(show_, &QPushButton::clicked, this, [this] { useSelected(SecretAction::Reveal); });
    connect(copyButton_, &QPushButton::clicked, this, [this] { useSelected(SecretAction::Copy); });
    auto* mediaCheck = new QTimer(this);
    connect(mediaCheck, &QTimer::timeout, this, [this] {
        if (session_.isUnlocked() && !session_.checkAvailability()) {
            lock();
            status_->setText(label("Vault file unavailable. Reconnect the drive and reopen the vault.",
                                   "ملف الخزنة غير متاح. أعد توصيل محرك الأقراص وافتح الخزنة."));
        }
    });
    mediaCheck->start(1000);
    refresh();
}

VaultPage::~VaultPage() { lock(); }

QString VaultPage::label(const char* english, const char* arabic) const
{
    return QString::fromUtf8(arabic_ ? arabic : english);
}

void VaultPage::setArabic(bool arabic)
{
    arabic_ = arabic;
    setLayoutDirection(arabic ? Qt::RightToLeft : Qt::LeftToRight);
    create_->setText(label("Create vault", "إنشاء خزنة"));
    open_->setText(label("Open vault", "فتح الخزنة"));
    lock_->setText(label("Lock", "قفل"));
    backup_->setText(label("Backup", "نسخ احتياطي"));
    restore_->setText(label("Restore", "استعادة"));
    add_->setText(label("Add", "إضافة"));
    edit_->setText(label("Edit", "تعديل"));
    remove_->setText(label("Delete", "حذف"));
    show_->setText(label("Reveal password", "إظهار كلمة المرور"));
    copyButton_->setText(label("Copy password", "نسخ كلمة المرور"));
    search_->setPlaceholderText(label("Search accounts", "البحث في الحسابات"));
    search_->setAccessibleName(search_->placeholderText());
    accounts_->setHorizontalHeaderLabels({label("Account", "الحساب"), label("Website", "الموقع"),
        label("Username", "اسم المستخدم"), label("Category", "التصنيف")});
    accounts_->setAccessibleName(label("Accounts", "الحسابات"));
    status_->clear();
    refresh();
}

void VaultPage::lock()
{
    session_.lock();
    if (filePicker_) {
        filePicker_->reject();
    }
    if (activeDialog_) {
        activeDialog_->reject();
    }
    clearReveal();
    if (clearCopy_) {
        clearCopy_();
    }
    search_->clear();
    status_->clear();
    refresh();
}

void VaultPage::clearReveal()
{
    revealTimer_->stop();
    reveal_->clear();
}

void VaultPage::refresh()
{
    ++selectionRevision_;
    clearReveal();
    const bool unlocked = session_.isUnlocked();
    create_->setEnabled(!unlocked);
    open_->setEnabled(!unlocked);
    restore_->setEnabled(!unlocked);
    backup_->setEnabled(unlocked);
    lock_->setEnabled(unlocked);
    add_->setEnabled(unlocked);
    search_->setEnabled(unlocked);
    rows_ = session_.search(search_->text().toStdString());
    accounts_->clearSelection();
    accounts_->clearContents();
    accounts_->setRowCount(static_cast<int>(rows_.size()));
    for (int row = 0; row < accounts_->rowCount(); ++row) {
        const auto& fields = rows_.at(static_cast<std::size_t>(row)).fields;
        accounts_->setItem(row, 0, new QTableWidgetItem(text(fields.title)));
        accounts_->setItem(row, 1, new QTableWidgetItem(text(fields.website)));
        accounts_->setItem(row, 2, new QTableWidgetItem(text(fields.username)));
        accounts_->setItem(row, 3, new QTableWidgetItem(text(fields.category)));
    }
    if (!unlocked) {
        state_->setText(label("Vault locked.", "الخزنة مقفلة."));
    } else if (rows_.empty()) {
        state_->setText(search_->text().isEmpty()
            ? label("No accounts. Add an account to get started.", "لا توجد حسابات. أضف حسابًا للبدء.")
            : label("No matching accounts.", "لا توجد حسابات مطابقة."));
    } else {
        state_->clear();
    }
    updateSelectionActions();
}

std::optional<AccountId> VaultPage::selectedAccount() const
{
    const int row = accounts_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rows_.size()
        || !accounts_->selectionModel()->isRowSelected(row, QModelIndex())) {
        return std::nullopt;
    }
    return rows_[static_cast<std::size_t>(row)].id;
}

void VaultPage::updateSelectionActions()
{
    const bool selected = session_.isUnlocked() && selectedAccount().has_value();
    for (auto* control : {edit_, remove_, show_, copyButton_}) {
        control->setEnabled(selected);
    }
}

void VaultPage::addPathField(QFormLayout& form, const QString& caption, QLineEdit& path, bool newFile)
{
    auto* dialog = form.parentWidget();
    auto* fieldLayout = new QHBoxLayout;
    auto* browse = new QPushButton(label("Browse…", "استعراض…"), dialog);
    browse->setAccessibleName(label("Browse for ", "استعراض: ") + caption);
    path.setAccessibleName(caption);
    path.setLayoutDirection(Qt::LeftToRight);
    fieldLayout->addWidget(&path);
    fieldLayout->addWidget(browse);
    form.addRow(caption, fieldLayout);
    connect(browse, &QPushButton::clicked, dialog, [this, dialog, &path, caption, newFile] {
        if (filePicker_) {
            return;
        }
        const auto directory = path.text().isEmpty()
            ? QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
            : QFileInfo(path.text()).absolutePath();
        QFileDialog picker(dialog, caption, directory, label("KDBX files (*.kdbx)", "ملفات KDBX (*.kdbx)"));
        picker.setAcceptMode(newFile ? QFileDialog::AcceptSave : QFileDialog::AcceptOpen);
        picker.setFileMode(newFile ? QFileDialog::AnyFile : QFileDialog::ExistingFile);
        if (newFile) {
            picker.setDefaultSuffix(QStringLiteral("kdbx"));
            picker.setOption(QFileDialog::DontConfirmOverwrite);
        }
        filePicker_ = &picker;
        const int result = picker.exec();
        filePicker_.clear();
        if (result == QDialog::Accepted && !picker.selectedFiles().isEmpty()) {
            path.setText(picker.selectedFiles().front());
        }
    });
}

bool VaultPage::acceptDialog(QDialog& dialog)
{
    if (activeDialog_) {
        return false;
    }
    activeDialog_ = &dialog;
    const int decision = dialog.exec();
    activeDialog_.clear();
    return decision == QDialog::Accepted;
}

std::optional<Secret> VaultPage::promptMaster()
{
    QDialog dialog(this);
    dialog.setWindowTitle(label("Master password", "كلمة المرور الرئيسية"));
    QFormLayout form(&dialog);
    QLineEdit input(&dialog);
    passwordInput(input);
    form.addRow(label("Master password", "كلمة المرور الرئيسية"), &input);
    dialogButtons(dialog, form);
    input.setFocus();
    if (!acceptDialog(dialog)) {
        input.clear();
        return std::nullopt;
    }
    return readSecret(input);
}

void VaultPage::start(bool create)
{
    QDialog dialog(this);
    dialog.setWindowTitle(create ? label("Create vault", "إنشاء خزنة") : label("Open vault", "فتح الخزنة"));
    QFormLayout form(&dialog);
    QLineEdit path(&dialog);
    QLineEdit password(&dialog);
    QLineEdit confirmation(&dialog);
    passwordInput(password);
    passwordInput(confirmation);
    addPathField(form, label("KDBX file path", "مسار ملف KDBX"), path, create);
    auto* pathHint = new QLabel(label("For portable use, choose a path on the USB drive.",
                                      "للاستخدام المحمول، اختر مسارًا على محرك USB."), &dialog);
    pathHint->setWordWrap(true);
    form.addRow(pathHint);
    form.addRow(label("Master password", "كلمة المرور الرئيسية"), &password);
    if (create) {
        form.addRow(label("Confirm master password", "تأكيد كلمة المرور الرئيسية"), &confirmation);
    } else {
        confirmation.hide();
    }
    dialogButtons(dialog, form);
    if (!acceptDialog(dialog)) {
        password.clear();
        confirmation.clear();
        return;
    }
    if (create && password.text() != confirmation.text()) {
        password.clear();
        confirmation.clear();
        status_->setText(label("Master passwords did not match.", "كلمتا المرور الرئيسيتان غير متطابقتين."));
        return;
    }
    confirmation.clear();
    const auto input = readSecret(password);
    const auto file = std::filesystem::path(path.text().toStdWString());
    const bool opened = create ? session_.create(file, input) : session_.open(file, input);
    status_->setText(opened ? QString{} : label("Could not open or create vault.", "تعذّر فتح الخزنة أو إنشاؤها."));
    refresh();
}

void VaultPage::backup()
{
    clearReveal();
    QDialog dialog(this);
    dialog.setWindowTitle(label("Encrypted backup", "نسخة احتياطية مشفّرة"));
    QFormLayout form(&dialog);
    QLineEdit path(&dialog);
    addPathField(form, label("New backup file path", "مسار ملف النسخة الاحتياطية الجديد"), path, true);
    dialogButtons(dialog, form);
    if (!acceptDialog(dialog) || path.text().isEmpty()) {
        return;
    }
    const auto result = session_.backup(std::filesystem::path(path.text().toStdWString()),
                                       [this](AccountId, SecretAction) { return promptMaster(); });
    if (result == SecretResult::Locked) {
        lock();
        return;
    }
    if (result == SecretResult::Canceled) {
        return;
    }
    status_->setText(result == SecretResult::Completed
        ? label("Encrypted backup saved.", "حُفظت النسخة الاحتياطية المشفّرة.")
        : label("Backup failed. Check the password and destination.", "تعذّر النسخ الاحتياطي. تحقّق من كلمة المرور والمسار."));
}

void VaultPage::restore()
{
    QDialog dialog(this);
    dialog.setWindowTitle(label("Restore encrypted backup", "استعادة نسخة احتياطية مشفّرة"));
    QFormLayout form(&dialog);
    QLineEdit source(&dialog);
    QLineEdit destination(&dialog);
    QLineEdit password(&dialog);
    passwordInput(password);
    addPathField(form, label("Backup file path", "مسار النسخة الاحتياطية"), source, false);
    addPathField(form, label("New vault file path", "مسار ملف الخزنة الجديد"), destination, true);
    form.addRow(label("Backup master password", "كلمة المرور الرئيسية للنسخة الاحتياطية"), &password);
    dialogButtons(dialog, form);
    if (!acceptDialog(dialog)) {
        password.clear();
        return;
    }
    const auto input = readSecret(password);
    const bool restored = session_.restore(std::filesystem::path(source.text().toStdWString()),
        std::filesystem::path(destination.text().toStdWString()), input);
    status_->setText(restored ? label("Vault restored. Open the new file.", "استُعيدت الخزنة. افتح الملف الجديد.")
                             : label("Restore failed.", "تعذّرت الاستعادة."));
}

void VaultPage::editSelected(bool create)
{
    const int row = accounts_->currentRow();
    if (!create && !selectedAccount()) {
        return;
    }
    const Account account = create ? Account{} : rows_.at(static_cast<std::size_t>(row));
    const auto& f = account.fields;
    QDialog dialog(this);
    dialog.setWindowTitle(create ? label("Add account", "إضافة حساب") : label("Edit account", "تعديل الحساب"));
    QFormLayout form(&dialog);
    QLineEdit title(text(f.title), &dialog);
    QLineEdit website(text(f.website), &dialog);
    QLineEdit username(text(f.username), &dialog);
    QLineEdit category(text(f.category), &dialog);
    QLineEdit notes(text(f.notes), &dialog);
    QLineEdit password(&dialog);
    passwordInput(password);
    form.addRow(label("Account", "الحساب"), &title);
    form.addRow(label("Website", "الموقع"), &website);
    form.addRow(label("Username", "اسم المستخدم"), &username);
    form.addRow(label("Category", "التصنيف"), &category);
    form.addRow(label("Notes", "الملاحظات"), &notes);
    form.addRow(create ? label("Password", "كلمة المرور")
                       : label("New password (optional)", "كلمة مرور جديدة (اختياري)"), &password);
    dialogButtons(dialog, form);
    if (!acceptDialog(dialog)) {
        password.clear();
        return;
    }
    const AccountFields fields{field(title), field(website), field(username), field(category), field(notes)};
    const auto secret = readSecret(password);
    const bool saved = create ? session_.add(fields, secret).has_value()
                              : session_.edit(account.id, fields, secret.bytes().empty() ? nullptr : &secret);
    status_->setText(saved ? QString{} : label(
        "Could not save account. Check the account name, drive and available space.",
        "تعذّر حفظ الحساب. تحقّق من اسم الحساب ومحرك الأقراص والمساحة المتاحة."));
    refresh();
}

void VaultPage::deleteSelected()
{
    const auto id = selectedAccount();
    if (!id) {
        return;
    }
    const auto revision = selectionRevision_;
    const auto& account = rows_.at(static_cast<std::size_t>(accounts_->currentRow()));
    QMessageBox confirmation(QMessageBox::Question, label("Delete account", "حذف الحساب"),
        label("Delete this account?\n%1", "هل تريد حذف هذا الحساب؟\n%1").arg(text(account.fields.title)),
        QMessageBox::NoButton, this);
    confirmation.setTextFormat(Qt::PlainText);
    auto* cancel = confirmation.addButton(label("Cancel", "إلغاء"), QMessageBox::RejectRole);
    auto* remove = confirmation.addButton(label("Delete", "حذف"), QMessageBox::DestructiveRole);
    confirmation.setDefaultButton(cancel);
    confirmation.setEscapeButton(cancel);
    acceptDialog(confirmation);
    if (confirmation.clickedButton() != remove || revision != selectionRevision_) {
        return;
    }
    if (!session_.remove(*id)) {
        status_->setText(label("Could not delete account.", "تعذّر حذف الحساب."));
    } else {
        status_->clear();
    }
    refresh();
}

void VaultPage::useSelected(SecretAction action)
{
    clearReveal();
    status_->clear();
    const auto id = selectedAccount();
    if (!id) {
        return;
    }
    const auto revision = selectionRevision_;
    const auto result = session_.usePassword(*id, action, [this, revision](AccountId, SecretAction) {
        auto input = promptMaster();
        if (selectionRevision_ != revision) {
            input.reset();
        }
        return input;
    }, [this](SecretAction operation, std::span<const char> bytes) {
        const auto password = QString::fromUtf8(bytes.data(), static_cast<qsizetype>(bytes.size()));
        if (operation == SecretAction::Copy) {
            return copy_ && copy_(password);
        }
        reveal_->setText(password);
        revealTimer_->start();
        return true;
    });
    if (result == SecretResult::Locked) {
        lock();
    } else if (result == SecretResult::Denied || result == SecretResult::Wait) {
        status_->setText(label("Verification failed. Wait before trying again.",
                               "تعذّر التحقق. انتظر قبل المحاولة مجددًا."));
    } else if (result == SecretResult::Unavailable) {
        status_->setText(label("Could not complete the operation.", "تعذّر إتمام العملية."));
    }
}

}
