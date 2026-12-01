# NEXVARY Vault

**Status: Windows release candidate 1.0.0-rc.1 for synthetic-data testing. Independent security review and physical Windows/USB testing are pending.**

NEXVARY Vault by Nexvary Inc. is an offline Windows password manager with installed and portable development builds. The Windows app uses the pinned KeePassXC core for KDBX 4.1 and Argon2id. See the [development guide](docs/DEVELOPMENT-BUILD.md), [third-party notices](THIRD-PARTY-NOTICES.md), and [acceptance evidence](docs/ACCEPTANCE.md).

## Owner-approved interaction

1. Unlock the encrypted vault with a **master password**.
2. Keep stored passwords masked in the unlocked interface.
3. **Re-enter that same master password every time** a saved secret is revealed or copied. Also re-authenticate for secret export and other sensitive actions. The reveal/copy operation must never silently bypass this second challenge.

The second challenge is repeated verification, **not a second master password or USB key**.

## Intended capabilities

- Manage credentials, secure notes, API keys and recovery codes, grouped by category and project.
- Search entries while displaying the minimum metadata needed.
- Generate unique strong passwords with an operating-system cryptographic RNG.
- Manual lock, idle auto-lock, lock on workstation sleep/lock, and close-to-lock behavior.
- Windows installer and portable USB build using the **same reviewed encryption and policy engine**.
- Encrypted backups and explicit, safe restore procedure.
- Arabic and English UI, with keyboard and screen-reader support.

## Non-negotiable security baseline

- **Never implement custom cryptography.** Select a maintained, reviewed cryptographic library and threat-model its bindings.
- Use a well-reviewed authenticated encryption design such as AES-256-GCM, a versioned envelope format, independent nonces, and an authenticated metadata strategy.
- Use **Argon2id** with calibrated, documented parameters and a unique random salt to derive the vault unlock key. Design a secure key hierarchy and authenticated password verification so re-authentication can be performed without embedding the original master password in plaintext, logs, or UI caches.
- Zero sensitive buffers as far as realistically supported; do not claim absolute elimination from managed memory, Windows paging, clipboard history, crash dumps or malware.
- A reveal/copy challenge must verify the master password again, enforce anti-bruteforce delay, avoid persistent plaintext secrets, and limit display duration to 60 seconds by default. Re-authentication should not become a password oracle.
- Apply the same security controls to keyboard shortcuts, accessibility access where feasible, exports, backups, drag/drop, IPC, automation, and the portable edition.
- Lock the vault on idle, screen lock, sleep, logout, explicit lock and USB removal (where observable). Define a safe loss-of-device behavior.
- Clipboard clearing is best-effort and must not claim to erase clipboard history or content already read by other applications.
- For portable mode, keep data encrypted and avoid writing secrets to the host's temporary directories. Document residual host traces and risks on untrusted PCs.
- No telemetry, analytics, plaintext cloud sync, embedded third-party trackers, secret-bearing exception messages or password logging.
- Never commit secrets, real password databases, encryption keys, recovery phrases, sample live credentials or signing private keys to GitHub.
- Threat model offline theft, brute force, memory exposure, clipboard spying, disk removal, lost USB and rollback/tamper scenarios. Clearly warn that a compromised host can observe input and screen output.

## Proposed engineering direction (not yet finalized)

- C++20 with Qt 6 Widgets or QML, chosen after an explicit dependency/licensing review.
- Prefer a mature, audited vault file format or compatible cryptographic core over inventing a novel format. SQLCipher is an option only after evaluating its licensing, Argon2id integration, backup and portability properties.
- Windows 10/11 x64 first; reproducible CI for Windows, tests and portable packaging.
- Unit, fuzz/property-based, corrupt-file, power-failure, migration, recovery and Windows UI security tests.
- Build unsigned *development* artifacts first. Final release requires code review, security audit, reproducible hashes, and owner-controlled code signing.

## Milestones

- **M0:** requirements, architecture, threat model, selection/verification of crypto dependencies, accessibility and acceptance matrix.
- **M1:** encrypted vault creation/unlock/lock, atomic saving and backup/restore; no real-secret use until independently reviewed.
- **M2:** entry CRUD, mask/reveal/copy with mandatory master-password re-authentication every operation, search and password generator.
- **M3:** auto-lock/session handling, portable USB isolation, secure import/export and recovery.
- **M4:** bilingual UI, installer, signing workflow, Windows CI, adversarial testing, external security review.

See [AGENTS.md](AGENTS.md), [security architecture](docs/SECURITY-ARCHITECTURE.md), and [acceptance checklist](docs/ACCEPTANCE.md).

**This repository may be public. It must never contain real user secrets.**
