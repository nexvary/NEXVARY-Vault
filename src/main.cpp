#include "password_generator.h"
#include "kdbx_storage.h"
#include "vault_page.h"
#include "windows_session.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QEventLoop>
#include <QFontDatabase>
#include <QFormLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTabWidget>
#include <QTemporaryDir>
#include <memory>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wtsapi32.h>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    application.setApplicationName(QStringLiteral("NEXVARY Vault"));
    application.setApplicationVersion(QStringLiteral(NEXVARY_RC_VERSION));
    application.setOrganizationName(QStringLiteral("Nexvary Inc."));
    QApplication::setStyle(QStringLiteral("Fusion"));
    const QPalette light = application.palette();

    vault::KdbxStorage storage;
    vault::WindowsSession* nativeSession = nullptr;
    vault::VaultSession vaultSession(storage, [&] { return nativeSession && nativeSession->disclosureAllowed(); });
    vault::VaultPage* vaultPage = nullptr;
    QLabel* result = nullptr;
    QLabel* status = nullptr;
    QPushButton* copy = nullptr;
    QTimer lifetime;
    const auto clearResult = [&] {
        if (result) {
            result->clear();
        }
        if (copy) {
            copy->setEnabled(false);
        }
    };
    vault::WindowsSession window([&] {
        if (vaultPage) {
            vaultPage->lock();
        }
        lifetime.stop();
        clearResult();
        if (status) {
            status->clear();
        }
    });
    nativeSession = &window;
    window.setWindowTitle(QStringLiteral("NEXVARY Vault"));
    window.setMinimumWidth(420);

    auto* root = new QVBoxLayout(&window);
    auto* tabs = new QTabWidget(&window);
    root->addWidget(tabs);
    const auto page = std::make_unique<vault::VaultPage>(vaultSession,
        [&](const QString& password) { return window.copyPassword(password); },
        [&] { window.clearClipboard(); }, false, tabs);
    vaultPage = page.get();
    tabs->addTab(vaultPage, QStringLiteral("Vault"));
    auto* generator = new QWidget(tabs);
    tabs->addTab(generator, QStringLiteral("Generator"));
    auto* layout = new QVBoxLayout(generator);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(14);

    auto* title = new QLabel(&window);
    auto titleFont = title->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setText(QStringLiteral("NEXVARY Vault"));
    layout->addWidget(title);

    auto* notice = new QLabel(&window);
    notice->setWordWrap(true);
    layout->addWidget(notice);

    auto* form = new QFormLayout;
    layout->addLayout(form);
    auto* languageLabel = new QLabel(&window);
    auto* language = new QComboBox(&window);
    language->addItems({QStringLiteral("English"), QStringLiteral("العربية")});
    languageLabel->setBuddy(language);
    form->addRow(languageLabel, language);
    auto* lengthLabel = new QLabel(&window);
    auto* length = new QSpinBox(&window);
    length->setRange(20, 128);
    length->setValue(32);
    lengthLabel->setBuddy(length);
    form->addRow(lengthLabel, length);
    auto* theme = new QCheckBox(&window);
    form->addRow(theme);

    auto* generate = new QPushButton(&window);
    generate->setIcon(window.style()->standardIcon(QStyle::SP_BrowserReload));
    layout->addWidget(generate);

    result = new QLabel(&window);
    result->setFrameShape(QFrame::StyledPanel);
    result->setMinimumHeight(38);
    result->setMargin(8);
    result->setWordWrap(true);
    result->setTextFormat(Qt::PlainText);
    result->setTextInteractionFlags(Qt::NoTextInteraction);
    result->setLayoutDirection(Qt::LeftToRight);
    result->setAlignment(Qt::AlignLeft);
    result->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(result);

    copy = new QPushButton(&window);
    copy->setIcon(window.style()->standardIcon(QStyle::SP_DialogApplyButton));
    copy->setEnabled(false);
    layout->addWidget(copy);

    status = new QLabel(&window);
    status->setWordWrap(true);
    layout->addWidget(status);

    lifetime.setSingleShot(true);
    lifetime.setInterval(60000);
    lifetime.setTimerType(Qt::PreciseTimer);
    QObject::connect(&lifetime, &QTimer::timeout, result, clearResult);

    const bool canMonitorSession = window.registerSessionNotifications();
    const auto setLanguage = [&] {
        const bool arabic = language->currentIndex() == 1;
        window.setLayoutDirection(arabic ? Qt::RightToLeft : Qt::LeftToRight);
        vaultPage->setArabic(arabic);
        tabs->setTabText(0, arabic ? QStringLiteral("الخزنة") : QStringLiteral("Vault"));
        tabs->setTabText(1, arabic ? QStringLiteral("المولّد") : QStringLiteral("Generator"));
        notice->setText(arabic ? QStringLiteral("مرشح الإصدار %1 للاختبار.").arg(application.applicationVersion())
                               : QStringLiteral("Release candidate %1 for testing.").arg(application.applicationVersion()));
        languageLabel->setText(arabic ? QStringLiteral("اللغة") : QStringLiteral("Language"));
        lengthLabel->setText(arabic ? QStringLiteral("الطول") : QStringLiteral("Length"));
        theme->setText(arabic ? QStringLiteral("المظهر الليلي") : QStringLiteral("Dark theme"));
        generate->setText(arabic ? QStringLiteral("توليد كلمة مرور") : QStringLiteral("Generate password"));
        result->setAccessibleName(arabic ? QStringLiteral("كلمة المرور المُولّدة")
                                         : QStringLiteral("Generated password"));
        copy->setText(arabic ? QStringLiteral("نسخ كلمة المرور المُولّدة")
                             : QStringLiteral("Copy generated password"));
        status->clear();
        if (!canMonitorSession) {
            notice->setText(notice->text() + (arabic
                ? QStringLiteral(" تعذّر تفعيل إشعارات قفل Windows.")
                : QStringLiteral(" Windows session-lock notifications are unavailable.")));
        }
    };
    QObject::connect(language, &QComboBox::currentIndexChanged, &window, setLanguage);
    setLanguage();

    QObject::connect(theme, &QCheckBox::toggled, &window, [&](bool dark) {
        QPalette palette = light;
        if (dark) {
            palette.setColor(QPalette::Window, QColor(31, 35, 43));
            palette.setColor(QPalette::WindowText, QColor(237, 241, 247));
            palette.setColor(QPalette::Base, QColor(20, 24, 32));
            palette.setColor(QPalette::Text, QColor(237, 241, 247));
            palette.setColor(QPalette::Button, QColor(48, 56, 70));
            palette.setColor(QPalette::ButtonText, QColor(237, 241, 247));
            palette.setColor(QPalette::Highlight, QColor(46, 91, 166));
            palette.setColor(QPalette::HighlightedText, Qt::white);
        }
        application.setPalette(palette);
    });

    QObject::connect(copy, &QPushButton::clicked, &window, [&] {
        const bool copied = window.copyPassword(result->text());
        const bool arabic = language->currentIndex() == 1;
        status->setText(copied
            ? (arabic ? QStringLiteral("نُسخت كلمة المرور.") : QStringLiteral("Password copied."))
            : (arabic ? QStringLiteral("تعذّر النسخ.") : QStringLiteral("Copy unavailable.")));
    });

    QObject::connect(generate, &QPushButton::clicked, &window, [&] {
        clearResult();
        status->clear();
        try {
            auto password = vault::generatePassword(static_cast<std::size_t>(length->value()));
            result->setText(QString::fromLatin1(password.data(), static_cast<qsizetype>(password.size())));
            SecureZeroMemory(password.data(), password.size());
            copy->setEnabled(true);
            lifetime.start();
        } catch (const vault::RandomSourceError&) {
            status->setText(language->currentIndex() == 1
                ? QStringLiteral("تعذّر الوصول إلى مولّد Windows الآمن.")
                : QStringLiteral("The Windows secure random source is unavailable."));
        }
    });

    window.show();
    const auto args = application.arguments();
    if (args.contains(QStringLiteral("--smoke-test")) || args.contains(QStringLiteral("--test-display-expiry"))) {
        tabs->setCurrentWidget(generator);
    }
    if (args.contains(QStringLiteral("--test-display-expiry"))) {
        generate->click();
        QEventLoop loop;
        QTimer::singleShot(59000, Qt::PreciseTimer, &loop, &QEventLoop::quit);
        loop.exec();
        if (!copy->isEnabled() || result->text().size() != length->value()) {
            return 1;
        }
        QTimer::singleShot(2500, Qt::PreciseTimer, &loop, &QEventLoop::quit);
        loop.exec();
        return result->text().isEmpty() && !copy->isEnabled() ? 0 : 1;
    }
    if (args.contains(QStringLiteral("--smoke-test"))) {
        generate->click();
        if (result->text().size() != length->value()) {
            return 1;
        }
        QTemporaryDir generatedFixture;
        if (!generatedFixture.isValid()) {
            return 1;
        }
        const vault::Secret master(vault::generatePassword(32));
        const vault::Secret password(vault::generatePassword(32));
        const auto path = std::filesystem::path(generatedFixture.filePath(QStringLiteral("smoke.kdbx")).toStdWString());
        if (!vaultSession.create(path, master)
            || !vaultSession.add({"Synthetic account", "example.invalid", "", "", ""}, password)) {
            return 1;
        }
        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        SendMessageW(hwnd, WM_WTSSESSION_CHANGE, WTS_SESSION_LOCK, 0);
        if (vaultSession.isUnlocked() || !result->text().isEmpty() || copy->isEnabled()) {
            return 1;
        }
        const bool reopened = vaultSession.open(path, master) && vaultSession.search().size() == 1;
        vaultSession.lock();
        return reopened ? 0 : 1;
    }
    return application.exec();
}
