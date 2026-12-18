# NEXVARY Vault licensing

Copyright (c) 2026 Nexvary Inc. NEXVARY Vault is licensed under GNU GPL version 3 only. The full license is provided in `LICENSE`. KeePassXC and other components retain their upstream copyright notices and license terms.

| Component | Distribution terms and corresponding source |
| --- | --- |
| KeePassXC 2.8.0 core | GPL-2.0-or-later, combined under GPLv3. Bundled support code retains the terms identified by upstream `COPYING`, including the MIT zxcvbn code, BSD-2-Clause ykcore files and LGPL stream code. The Windows build compiles the pinned core and excludes the KeePassXC GUI, browser integration, networking and update checks. [Exact source](https://github.com/keepassxreboot/keepassxc/tree/1c2f23ef5914c0f442a00533def1689857afb5a7) |
| Botan 3.12.0 | BSD-2-Clause. [Source](https://github.com/randombit/botan/tree/3.12.0) |
| libqrencode 4.1.1 | LGPL-2.1-or-later. The combined executable is distributed under GPLv3 under the permission in LGPL 2.1 section 3. [Source](https://github.com/fukuchi/libqrencode/tree/v4.1.1) |
| zlib and minizip 1.3.2 | zlib license. [Source](https://github.com/madler/zlib/tree/v1.3.2) |
| Qt 6.8.3 | Unmodified shared libraries under LGPLv3. Users can replace the DLLs with compatible modified builds. [Component notices](https://doc.qt.io/qt-6.8/licenses-used-in-qt.html) · [Corresponding Qt source](https://download.qt.io/archive/qt/6.8/6.8.3/single/qt-everywhere-src-6.8.3.tar.xz) |
| NSIS installer stub and bundled NSIS plugins | Distributed under the applicable NSIS and plugin terms. [Upstream source and license](https://nsis.sourceforge.io/License) |
| Microsoft Visual C++ runtime | Redistributable runtime DLLs from the Windows MSVC toolchain under the Microsoft redistribution terms. [Microsoft redistributable list](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files) |

The `licenses` directory in each package contains upstream notices and license texts. `SOURCE-REVISION.txt` identifies the exact NEXVARY Vault source, including build scripts and the KeePassXC integration patch. The [pinned vcpkg registry](https://github.com/microsoft/vcpkg/tree/1600ce2ba1b6b621bfc5a31a785c4963b817a1c7/ports) supplies dependency sources, checksums and any port patches. The workflow specifies the Windows toolchain, Qt version and packaging commands.

The Qt deployment omits the optional bundled Direct3D compiler and software OpenGL rasterizer. The Windows smoke test checks that the deployed Qt Widgets application starts with the included runtime files and the Windows system libraries.
