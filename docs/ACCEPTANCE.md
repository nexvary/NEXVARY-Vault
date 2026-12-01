# NEXVARY Vault acceptance matrix

**Not implemented:** All acceptance statuses start as **PENDING**. No security or production readiness claims.

| ID | Acceptance criterion | Status | Evidence required |
| --- | --- | --- | --- |
| NV-001 | Create encrypted vault with a master password | PENDING | Windows test + corrupt-file negative tests |
| NV-002 | Unlock requires correct master password, no bypass | PENDING | Positive/negative + failure/restart tests |
| NV-003 | Saved passwords masked by default | PENDING | UI integration tests |
| NV-004 | **Every reveal** requires the same master password again | PENDING | Repeated actions, cancel, wrong input and shortcut tests |
| NV-005 | **Every copy** requires the same master password again | PENDING | Clipboard, keyboard, automation and canceled challenge tests |
| NV-006 | One operation cannot reuse prior authentication | PENDING | Replay/parallel-operation abuse tests |
| NV-007 | Credentials are authenticated encrypted at rest; no plaintext backup or logs | PENDING | Static audit and disk/trace tests |
| NV-008 | KDF parameters, salts, RNG and nonce handling reviewed | PENDING | Dependency review and cryptographic test vectors |
| NV-009 | Entry create/edit/delete, categories, search and generator | PENDING | UI tests, save/reopen tests |
| NV-010 | Lock on idle (default 3m), sleep, workstation lock and explicit lock | PENDING | Windows lifecycle tests |
| NV-011 | Reveal automatically re-masks (default 15s) | PENDING | Timing tests + lock races |
| NV-012 | Best-effort clipboard clear (default 30s) and documented limitations | PENDING | Windows clipboard tests |
| NV-013 | Installed Windows 10/11 x64 build works | PENDING | Hosted and physical Windows tests |
| NV-014 | Portable USB edition works without installation | PENDING | USB/host traces/disconnect tests |
| NV-015 | Portable edition does not intentionally write plaintext secrets to host disk | PENDING | File-system and app trace tests |
| NV-016 | Encrypted backup and independent restore | PENDING | Corruption/lost-device/disaster recovery |
| NV-017 | Crash-safe atomic saves and corruption recovery | PENDING | Crash/power-loss injection tests |
| NV-018 | Arabic/English UI and keyboard/screen-reader interactions | PENDING | RTL/LTR and accessibility QA |
| NV-019 | Locked state and re-auth policy cover export, IPC, accessibility and shortcuts | PENDING | Abuse-case coverage |
| NV-020 | Signed versioned installer/portable archive with provenance and hash | PENDING | Owner-controlled signing, reproducible build evidence |
| NV-021 | No telemetry, secrets in logging, analytics or unapproved networking | PENDING | Source, binary and runtime review |
| NV-022 | Independent security review before real-password use | PENDING | Audit report and remediation |
| NV-023 | Safe initial release, update and migration paths | PENDING | Version-pinned upgrade and rollback evidence |

**Milestone policy:** Mark VERIFIED only when evidence from a known remote commit, build/test environment and acceptance case is linked. Document residual risks and failures. No acceptance percentage inflation from documentation-only changes.
