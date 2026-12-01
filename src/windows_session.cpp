#include "windows_session.h"

#include <QApplication>
#include <QEvent>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dbt.h>
#include <wtsapi32.h>

#include <cstring>
#include <utility>

namespace {

class ClipboardAccess final {
public:
    explicit ClipboardAccess(HWND owner) : open_(OpenClipboard(owner) != FALSE) {}
    ~ClipboardAccess() { if (open_) { CloseClipboard(); } }
    ClipboardAccess(const ClipboardAccess&) = delete;
    ClipboardAccess& operator=(const ClipboardAccess&) = delete;

    [[nodiscard]] bool isOpen() const { return open_; }

private:
    bool open_;
};

HGLOBAL clipboardBuffer(const void* data, std::size_t size)
{
    const auto buffer = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!buffer) {
        return nullptr;
    }
    auto* bytes = GlobalLock(buffer);
    if (!bytes) {
        GlobalFree(buffer);
        return nullptr;
    }
    std::memcpy(bytes, data, size);
    GlobalUnlock(buffer);
    return buffer;
}

void setClipboardPrivacyFlag(const wchar_t* name)
{
    const UINT format = RegisterClipboardFormatW(name);
    constexpr DWORD disabled = 0;
    if (format != 0) {
        if (const auto value = clipboardBuffer(&disabled, sizeof(disabled))) {
            if (!SetClipboardData(format, value)) {
                GlobalFree(value);
            }
        }
    }
}

}

namespace vault {

WindowsSession::WindowsSession(std::function<void()> clearDisplay)
    : clearDisplay_(std::move(clearDisplay))
{
    idle_.setSingleShot(true);
    idle_.setTimerType(Qt::PreciseTimer);
    idle_.setInterval(180000);
    connect(&idle_, &QTimer::timeout, this, &WindowsSession::clearSession);

    clipboard_.setSingleShot(true);
    clipboard_.setTimerType(Qt::PreciseTimer);
    connect(&clipboard_, &QTimer::timeout, this, &WindowsSession::clearOwnedClipboard);
    qApp->installEventFilter(this);
    idle_.start();
}

WindowsSession::~WindowsSession()
{
    qApp->removeEventFilter(this);
    clearOwnedClipboard();
    if (registered_) {
        WTSUnRegisterSessionNotification(reinterpret_cast<HWND>(winId()));
    }
}

bool WindowsSession::registerSessionNotifications()
{
    if (!registered_) {
        registered_ = WTSRegisterSessionNotification(reinterpret_cast<HWND>(winId()),
                                                     NOTIFY_FOR_THIS_SESSION) != FALSE;
    }
    return registered_;
}

bool WindowsSession::disclosureAllowed() const
{
    // A synchronous KDF can finish after the idle deadline but before Qt
    // dispatches the timeout. Treat a due timer as locked immediately.
    if (idle_.remainingTime() <= 0) {
        return false;
    }
    LPWSTR sessionInfo = nullptr;
    DWORD bytes = 0;
    if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION, WTSSessionInfoEx,
                                     &sessionInfo, &bytes)) {
        return false;
    }
    const auto* info = reinterpret_cast<const WTSINFOEXW*>(sessionInfo);
    const bool unlocked = info && bytes >= sizeof(WTSINFOEXW) && info->Level == 1
        && info->Data.WTSInfoExLevel1.SessionState == WTSActive
        && info->Data.WTSInfoExLevel1.SessionFlags == WTS_SESSIONSTATE_UNLOCK;
    WTSFreeMemory(sessionInfo);
    return unlocked;
}

bool WindowsSession::copyPassword(const QString& password)
{
    if (password.isEmpty() || password.size() > 1024 * 1024 || password.contains(QChar(u'\0'))) {
        return false;
    }

    const ClipboardAccess clipboard(reinterpret_cast<HWND>(winId()));
    if (!clipboard.isOpen()) {
        return false;
    }

    const auto size = (static_cast<std::size_t>(password.size()) + 1) * sizeof(QChar);
    const auto secret = clipboardBuffer(password.utf16(), size);
    if (!secret) {
        return false;
    }
    if (!EmptyClipboard() || !SetClipboardData(CF_UNICODETEXT, secret)) {
        if (auto* bytes = GlobalLock(secret)) {
            SecureZeroMemory(bytes, size);
            GlobalUnlock(secret);
        }
        GlobalFree(secret);
        return false;
    }

    setClipboardPrivacyFlag(L"CanIncludeInClipboardHistory");
    setClipboardPrivacyFlag(L"CanUploadToCloudClipboard");
    clipboardOwned_ = true;
    clipboardRetries_ = 0;
    clipboard_.start(30000);
    idle_.start();
    return true;
}

void WindowsSession::clearClipboard()
{
    clipboardRetries_ = 0;
    clearOwnedClipboard();
}

void WindowsSession::clearOwnedClipboard()
{
    if (!clipboardOwned_) {
        return;
    }
    const auto window = reinterpret_cast<HWND>(winId());
    const ClipboardAccess clipboard(window);
    // A reader can cause Windows to synthesize additional clipboard formats.
    // Check ownership under the clipboard lock so a replacement cannot race the clear.
    if (!clipboard.isOpen() || (GetClipboardOwner() == window && !EmptyClipboard())) {
        if (++clipboardRetries_ <= 10) {
            clipboard_.start(100);
        }
        return;
    }
    clipboardOwned_ = false;
    clipboard_.stop();
}

bool WindowsSession::eventFilter(QObject* watched, QEvent* event)
{
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::MouseButtonPress:
    case QEvent::MouseMove:
    case QEvent::Wheel:
    case QEvent::TouchBegin:
        idle_.start();
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

bool WindowsSession::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
    const auto& msg = *static_cast<const MSG*>(message);
    const bool sessionEnds = msg.message == WM_WTSSESSION_CHANGE
        && (msg.wParam == WTS_SESSION_LOCK || msg.wParam == WTS_SESSION_LOGOFF
            || msg.wParam == WTS_CONSOLE_DISCONNECT || msg.wParam == WTS_REMOTE_DISCONNECT);
    const bool suspend = msg.message == WM_POWERBROADCAST
        && (msg.wParam == PBT_APMSUSPEND || msg.wParam == PBT_APMRESUMEAUTOMATIC);
    const bool deviceRemoved = msg.message == WM_DEVICECHANGE && msg.wParam == DBT_DEVICEREMOVECOMPLETE;
    if (sessionEnds || suspend || deviceRemoved || msg.message == WM_QUERYENDSESSION) {
        clearSession();
    }
    return QWidget::nativeEvent(eventType, message, result);
}

void WindowsSession::clearSession()
{
    idle_.stop();
    clipboardRetries_ = 0;
    clearOwnedClipboard();
    if (clearDisplay_) {
        clearDisplay_();
    }
}

void WindowsSession::closeEvent(QCloseEvent* event)
{
    clearSession();
    QWidget::closeEvent(event);
}

}
