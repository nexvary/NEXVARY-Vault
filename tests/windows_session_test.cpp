#include "password_generator.h"
#include "windows_session.h"

#include <QApplication>
#include <QClipboard>
#include <QEventLoop>
#include <QTimer>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wtsapi32.h>

#include <future>
#include <iostream>
#include <thread>

namespace {

void waitForEvents(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, Qt::PreciseTimer, &loop, &QEventLoop::quit);
    loop.exec();
}

int fail(const char* message)
{
    std::cerr << message << '\n';
    return 1;
}

}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    int clearCount = 0;
    vault::WindowsSession window([&] { ++clearCount; });
    auto* clipboard = app.clipboard();
    const auto secret = QString::fromStdString(vault::generatePassword(32));
    const auto replacement = QString::fromStdString(vault::generatePassword(32));
    window.show();
    const auto hwnd = reinterpret_cast<HWND>(window.winId());

    if (!window.copyPassword(secret) || clipboard->text() != secret) {
        return fail("Could not copy synthetic password");
    }
    SendMessageW(hwnd, WM_WTSSESSION_CHANGE, WTS_SESSION_LOCK, 0);
    if (clearCount != 1) {
        return fail("The application did not handle the synthetic session lock");
    }
    if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        return fail("Session lock did not remove owned clipboard text");
    }

    if (!window.copyPassword(secret)) {
        return fail("Could not copy synthetic password for replacement test");
    }
    clipboard->setText(replacement);
    SendMessageW(hwnd, WM_POWERBROADCAST, PBT_APMSUSPEND, 0);
    if (clearCount != 2) {
        return fail("The application did not handle the synthetic suspend");
    }
    if (clipboard->text() != replacement) {
        return fail("Suspend erased replacement clipboard contents");
    }

    std::promise<bool> acquired;
    std::promise<void> release;
    auto acquiredResult = acquired.get_future();
    auto releaseSignal = release.get_future();
    std::jthread owner([&] {
        const bool opened = OpenClipboard(nullptr) != FALSE;
        acquired.set_value(opened);
        if (opened) {
            releaseSignal.wait();
            CloseClipboard();
        }
    });
    const bool held = acquiredResult.get();
    const bool copied = held && window.copyPassword(secret);
    release.set_value();
    owner.join();
    if (!held || copied || clipboard->text() != replacement) {
        return fail("A busy clipboard did not reject copy while preserving its existing contents");
    }

    window.hide();
    if (!window.copyPassword(secret)) {
        return fail("Could not copy synthetic password for expiry test");
    }
    waitForEvents(29000);
    if (clipboard->text() != secret) {
        return fail("Clipboard cleared before 30 seconds");
    }
    waitForEvents(2500);
    if (IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        return fail("Clipboard remained after expiry");
    }

    waitForEvents(147000);
    if (clearCount != 2) {
        return fail("Session cleared before three minutes of inactivity");
    }
    waitForEvents(3500);
    if (clearCount != 3) {
        return fail("Three-minute idle timer did not clear the session");
    }
    return 0;
}
