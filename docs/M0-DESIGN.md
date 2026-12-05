# M0 engineering proposal

Baseline: `97bf1aed93b2019766aeb172bf4e16ca242f0e49`. This is the original threat model and selection record. The owner subsequently approved GPLv3 and the KeePassXC core. See the [current development build](DEVELOPMENT-BUILD.md) and [third-party terms](../THIRD-PARTY-NOTICES.md). The acceptance matrix records verification separately from implementation.

| Threat | Proposed control and residual risk |
| --- | --- |
| Lost USB or stolen backup | Authenticate and encrypt every stored credential and all private metadata. A weak master password can still be guessed offline. |
| Offline guessing | Require Argon2id and a random per-vault salt. Bound accepted KDF resource costs before deriving and benchmark on representative Windows 10/11 hardware. |
| Hostile Windows host and crash dumps | Minimize plaintext lifetime, clear owned buffers on lock where feasible, and avoid secret-bearing logs and temporary files. Qt, the OS, crash dumps and paging may retain copies. A hostile host can observe keystrokes and output. |
| Clipboard and reveal | Bind each authentication to an immutable entry and one operation. Invalidate pending work on lock or session changes. Clear only the clipboard content we own after 30 seconds, and hide the reveal after 60 seconds. History, sync and third-party reads can retain copies. |
| Unattended session or drive removal | Lock on idle, workstation lock, suspend, logout, close and observable media loss. A Windows integration test must exercise events while a modal prompt is active. |
| Tampering and rollback | Authenticate headers and versions and reject malformed or unsupported files. An older authentic vault is still valid offline. Recover via a deliberately selected authenticated backup. |
| Interrupted write or restore | Disable direct-write fallback on atomic replacement. Validate a backup completely before replacement, require re-authentication for export, and test disk-full, disconnect and power-loss behavior on removable filesystems. |

## Storage and dependencies

- KDBX 4.1 is the preferred format to investigate. It supports Argon2id and a versioned authenticated format. KeePassXC provides a maintained C++/Qt implementation under GPL-2.0 or GPL-3.0 terms as specified by its source and licensing notices. KeePassXC 2.8.0 compiles its KDBX readers and writers into the static `keepassxc_core` target with Botan, Qt Core/Concurrent, zlib, minizip, PC/SC and other dependencies. This is an internal target maintained alongside the application. Assess a pinned integration and obtain a downstream licensing decision for distribution before adopting it, and verify that application-level re-authentication cannot be bypassed through imported content or unsupported features. [Specification](https://keepass.info/help/kb/kdbx_4.html) · [KeePassXC 2.8.0 core target](https://github.com/keepassxreboot/keepassxc/blob/2.8.0/src/CMakeLists.txt#L352) · [License](https://github.com/keepassxreboot/keepassxc/blob/2.8.0/COPYING)
- SQLCipher provides authenticated encrypted SQLite pages and uses a PBKDF2-based passphrase path. Using Argon2id requires an external key derivation and an additional versioned metadata design. Backup handling would need coverage of journals and sidecar files. Revisit only after formal review of this alternate storage design. [SQLCipher design](https://www.zetetic.net/sqlcipher/design/)
- libsodium supplies a mature Argon2id API, AEAD and OS-backed random generation under ISC terms. It is suitable for password generation independently of storage. Combining primitives into a new envelope requires formal review before coding. [libsodium](https://doc.libsodium.org/)
- Qt 6 Widgets provides native keyboard focus, translated labels and RTL layout support. Packaging must include applicable Qt LGPLv3 notices and corresponding-source information or establish a suitable commercial license. Verify all transitive DLLs, permissions and notices before redistribution. [Qt licensing](https://doc.qt.io/qt-6/licensing.html)

## Interaction and verification

Use a masked presentation by default. Prompt for the master password separately for each reveal, copy or encrypted export. Cancel, failed verification, auto-lock and session invalidation must leave the requested operation unexecuted. Verify retries and races, including a timer firing while re-authentication runs. Apply an increasing retry delay independent of selected entry metadata. Use icon and text labels, visible keyboard focus, RTL/LTR layouts and Windows screen-reader checks.

Windows MSVC must compile with warnings as errors. Maintain a versioned acceptance matrix linked to the tested remote commit and environment. Package development builds separately from any production release. Release requires independent security review, physical installed and USB testing, signing, provenance and an SBOM.

### KDBX integration decision before owner approval

KDBX with Argon2id was selected as the storage target. At this stage the development package had no linked storage backend.

- KeePassXC 2.8.0 exposes KDBX 4 through its internal static core, backed by Botan. The NEXVARY repository has no distribution license. Direct linking and redistribution require the owner's GPL-compatible licensing decision and license compliance for the combined package. For each protected app operation, independently rederive and compare the transformed key in constant time rather than treating a previous unlock as authorization. [Core target](https://github.com/keepassxreboot/keepassxc/blob/2.8.0/src/CMakeLists.txt#L352) · [License](https://github.com/keepassxreboot/keepassxc/blob/2.8.0/COPYING)
- The MIT-licensed gokeepasslib v3.7.1 KDBX transform uses Argon2d. [Key derivation](https://github.com/tobischo/gokeepasslib/blob/v3.7.1/credentials.go)
- The MIT-licensed keepass-rs 0.18.5 supports Argon2id, but upstream labels its KDBX 4.1 writer experimental. The reviewed parser uses ordinary equality for the keyed header check and can reach EOF without requiring the authenticated final block. These gaps need resolution before adopting it. [Versioned source](https://docs.rs/crate/keepass/0.18.5/source/)
