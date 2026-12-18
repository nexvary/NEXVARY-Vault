# NEXVARY Vault

**Status: Windows release candidate development for synthetic-data testing. Independent security review and physical Windows/USB testing are pending.**

NEXVARY Vault by Nexvary Inc. is an offline Windows password manager with installed and portable development builds. The Windows app uses the pinned KeePassXC core for KDBX 4.1 and Argon2id. See the [development guide](docs/DEVELOPMENT-BUILD.md), [third-party notices](THIRD-PARTY-NOTICES.md), and [acceptance evidence](docs/ACCEPTANCE.md).

## Owner-approved interaction

1. Unlock the encrypted vault with a **master password**.
2. Keep stored passwords masked in the unlocked interface.
3. **Re-enter that same master password every time** a saved secret is revealed or copied. Encrypted backups from an unlocked session also require a fresh challenge. The reveal/copy operation must never silently bypass this second challenge.

The second challenge is repeated verification, **not a second master password or USB key**.

## Current capabilities

- Manage accounts with passwords and account metadata, and group them by category.
- Search entries while displaying the minimum metadata needed.
- Generate unique strong passwords with an operating-system cryptographic RNG.
- Manual lock, idle auto-lock, lock on workstation sleep/lock, and close-to-lock behavior.
- Windows installer and portable USB build using the same KeePassXC storage and re-authentication policy.
- Encrypted backups and explicit, safe restore procedure.
- Arabic and English Qt Widgets UI. See the acceptance matrix for keyboard and Narrator coverage.

## Non-negotiable security baseline

- **Never implement custom cryptography.** Select a maintained, reviewed cryptographic library and threat-model its bindings.
- Use the KDBX 4.1 authenticated header and block format through the pinned KeePassXC core.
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

## Build and evidence

The Windows x64 workflow builds C++20 and Qt 6 Widgets with MSVC /W4 /WX and runs CTest. CPack builds an NSIS installer and a portable ZIP. The artifact carries source provenance, package SHA-256 hashes, an SPDX SBOM and redistribution notices. Each candidate remains unsigned until the owner provides a signing channel.

See [AGENTS.md](AGENTS.md), [security architecture](docs/SECURITY-ARCHITECTURE.md), and [acceptance checklist](docs/ACCEPTANCE.md).

**This repository may be public. It must never contain real user secrets.**
