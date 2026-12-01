# AGENTS.md — NEXVARY Vault Engineering Charter

## Mission
Build a Windows-first offline password manager, **NEXVARY Vault**, with both installed and portable USB editions. This is an extremely sensitive security product; correctness and resilience take priority over shipping speed or flashy UI.

## Explicit owner requirements
- Master password required to open the encrypted vault.
- Every attempt to **show or copy** a stored password requires re-entering **the same master password**, even when the vault is already unlocked.
- Passwords remain masked by default. Reveals expire automatically after 60 seconds by default. No "remember this verification" or "skip next time" option.
- Installed Windows edition and portable USB edition.
- Arabic/English support.

## Source of truth
Read README.md, docs/SECURITY-ARCHITECTURE.md, and docs/ACCEPTANCE.md before implementation. Convert all unverified behavior into a versioned acceptance matrix and keep implementation evidence in docs.

## Security constraints
1. Do not invent cryptographic algorithms, unauthenticated encryption, password recovery backdoors, hidden master passwords, insecure default passwords or plaintext backup modes.
2. No real secrets, production credentials, private keys, test-account credentials, authentic API tokens or user data in this repository. Tests use generated synthetic fixtures only.
3. Maintain encrypted-at-rest integrity and versioned migration. Review KDF and AEAD libraries, build flags, side-channel limits, release artifact trust and third-party licenses.
4. Do not persist the master password for re-authentication. Reverify via a well-designed constant-time derived-key check or equivalent reviewed pattern; discuss consequences for memory protection.
5. Block reveal/copy/export if re-authentication fails or is canceled. Challenge must be bound to a single intended operation, not an indefinite authorization window. Consider UI and IPC bypass attempts.
6. Safe encrypted backup and restore are required before storage format changes. Write atomically; test crash/power-loss scenarios.
7. Portable mode must not create unencrypted local user-profile data or logs; distinguish best-effort behavior from guarantees on compromised hosts.
8. Avoid claiming protection against malware/keyloggers, malicious administrators or all clipboard history. Document actual limitations.
9. Never disable security checks to pass CI. Do not silence warnings instead of fixing root causes. Test Windows MSVC with warnings-as-errors.
10. Keep source code public only if the owner continues to allow it. Do not change repository visibility without explicit owner authorization.
11. No release labeled safe for real passwords before independent cryptographic/security review and installation/portable test results.
12. No network calls by default. Any update mechanism requires owner consent, authenticated metadata, explicit review, and no credential access.
13. Commit/push completed and tested milestones; verify remote SHA and update acceptance evidence. Prefer small focused PRs and avoid merging without approval.

## Initial work order
A. Inspect repo and requirements; preserve existing work.
B. Produce threat model for a lost USB, hostile Windows host, accidentally exposed backups, offline password guessing, clipboard, crash dumps and rollback attacks.
C. Compare KeePass KDBX compatibility via audited mature libraries vs a new storage backend (discouraged). Record licenses and security tradeoffs.
D. Implement M0 before sensitive storage code.
E. Implement M1-M4 incrementally, tests and packaging; log every unverified item explicitly.

## Definition of done
A feature is complete only if implementation, automated tests, negative/abuse tests, UI integration, Windows verification, and acceptance evidence are linked to an exact remote commit. Unit tests do not imply independent cryptographic audit or safe commercial release.
