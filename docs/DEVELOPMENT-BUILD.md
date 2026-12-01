# NEXVARY Vault 1.0.0 development build

This Windows x64 development build contains the bilingual password generator and application shell. Vault storage, unlock, re-authentication, synchronization with Windows session events, backup and restore are pending. The build is unsigned and intended for engineering verification only.

The generator uses Windows CNG's system-preferred random source and fails closed if that API reports an error. Selection uses rejection sampling. Generated passwords are intentionally visible in the generator, are never saved by the app, and clear from the display after 60 seconds. Windows lock, disconnect, suspend, resume, logout, close and three minutes of inactivity also clear the generator display. The dedicated copy button requests clipboard history and cloud-sync exclusion and attempts to remove its own clipboard item after 30 seconds and on session clear. Another application's replacement clipboard item is preserved. Windows notifications are best-effort, and operating-system memory, clipboard managers and prior copies remain outside the app's control.

Extract the development ZIP into a writable directory and run `bin/NEXVARYVault.exe`. Both packages contain the same executable. The NSIS package adds Windows installation and uninstallation. Verify the SHA-256 fingerprints published alongside these files.

A production or public redistributable release requires a dependency license inventory, corresponding source obligations, SBOM, signing, security review and the Windows installation and removable-media verification described in the acceptance matrix.


## Qt notices

This package dynamically links unmodified Qt 6.8.3 under LGPL-3.0. See the accompanying license texts, the [Qt third-party attribution notices](https://doc.qt.io/qt-6.8/licenses-used-in-qt.html), and the [corresponding Qt 6.8.3 source archive](https://download.qt.io/archive/qt/6.8/6.8.3/single/qt-everywhere-src-6.8.3.tar.xz). The bundled Qt DLLs may be replaced with compatible modified builds. Qt copyright notices are available with the corresponding source.
