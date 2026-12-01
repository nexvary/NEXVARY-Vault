#pragma once

#include <QTimer>
#include <QWidget>
#include <functional>

namespace vault {

class WindowsSession final : public QWidget {
public:
    explicit WindowsSession(std::function<void()> clearDisplay);
    ~WindowsSession() override;

    [[nodiscard]] bool registerSessionNotifications();
    [[nodiscard]] bool copyGeneratedPassword(const QString& password);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void clearSession();
    void clearOwnedClipboard();

    std::function<void()> clearDisplay_;
    QTimer idle_;
    QTimer clipboard_;
    unsigned long clipboardSequence_ = 0;
    int clipboardRetries_ = 0;
    bool registered_ = false;
};

}
