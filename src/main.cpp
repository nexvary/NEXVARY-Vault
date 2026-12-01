#include "password_generator.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <algorithm>

int main(int argc, char* argv[])
{
    QApplication application(argc, argv);
    QApplication::setStyle(QStringLiteral("Fusion"));
    const QPalette light = application.palette();

    QWidget window;
    window.setWindowTitle(QStringLiteral("NEXVARY Vault"));
    window.setMinimumWidth(420);

    auto* layout = new QVBoxLayout(&window);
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

    auto* result = new QLineEdit(&window);
    result->setReadOnly(true);
    result->setLayoutDirection(Qt::LeftToRight);
    result->setAlignment(Qt::AlignLeft);
    result->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    layout->addWidget(result);

    auto* status = new QLabel(&window);
    status->setWordWrap(true);
    layout->addWidget(status);

    QTimer lifetime;
    lifetime.setSingleShot(true);
    lifetime.setInterval(60000);
    QObject::connect(&lifetime, &QTimer::timeout, result, &QLineEdit::clear);

    const auto setLanguage = [&] {
        const bool arabic = language->currentIndex() == 1;
        window.setLayoutDirection(arabic ? Qt::RightToLeft : Qt::LeftToRight);
        notice->setText(arabic ? QStringLiteral("نسخة تطويرية. تتضمن مولّد كلمات المرور فقط.")
                               : QStringLiteral("Development build. Password generator only."));
        languageLabel->setText(arabic ? QStringLiteral("اللغة") : QStringLiteral("Language"));
        lengthLabel->setText(arabic ? QStringLiteral("الطول") : QStringLiteral("Length"));
        theme->setText(arabic ? QStringLiteral("المظهر الليلي") : QStringLiteral("Dark theme"));
        generate->setText(arabic ? QStringLiteral("توليد كلمة مرور") : QStringLiteral("Generate password"));
        result->setAccessibleName(arabic ? QStringLiteral("كلمة المرور المُولّدة")
                                         : QStringLiteral("Generated password"));
        status->clear();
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

    QObject::connect(generate, &QPushButton::clicked, &window, [&] {
        result->clear();
        status->clear();
        try {
            auto password = vault::generatePassword(static_cast<std::size_t>(length->value()));
            result->setText(QString::fromLatin1(password.data(), static_cast<qsizetype>(password.size())));
            std::ranges::fill(password, '\0');
            lifetime.start();
        } catch (const vault::RandomSourceError&) {
            status->setText(language->currentIndex() == 1
                ? QStringLiteral("تعذّر الوصول إلى مولّد Windows الآمن.")
                : QStringLiteral("The Windows secure random source is unavailable."));
        }
    });

    window.show();
    if (application.arguments().contains(QStringLiteral("--smoke-test"))) {
        generate->click();
        return result->text().size() == length->value() ? 0 : 1;
    }
    return application.exec();
}
