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
| NV-011 | Reveal automatically re-masks (default 60s) | PENDING | Timing tests + lock races |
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

## Windows development evidence

[Commit f82ce95](https://github.com/nexvary/NEXVARY-Vault/commit/f82ce9594acb583282fe6e6fbda369beccd742da) passed [Windows Server 2022 / MSVC CI](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46637145757) with `/W4 /WX`. CTest passed the generator length and alphabet checks, rejection of out-of-range lengths, and Qt startup and generation. The workflow verified the extracted portable app's local Qt/MSVC DLLs and license files, ran the portable app with the build Qt DLL/plugin paths removed, and ran the installed app after silent installation.

| Acceptance items | Evidence and remaining work |
| --- | --- |
| NV-001–NV-008, NV-010–NV-012, NV-016–NV-017, NV-019 | PENDING. The storage integration, vault operations and their negative tests remain open. The generator display timer does not exercise stored-password reveal. |
| NV-009 | PENDING. Generator checks passed. Account management, categorization and search remain open. |
| NV-013–NV-015 | PENDING. Hosted development smoke tests passed. Still require clean Windows 10/11, physical removable media, disconnection and host trace testing. |
| NV-018 | PENDING. English/Arabic, RTL/LTR and day/night controls are present in the generator. Screen reader and keyboard verification remain open. |
| NV-020–NV-023 | PENDING. The development artifacts are unsigned. Signing, provenance, SBOM, security review, release/update/migration checks and runtime audit remain open. |

[Download the installer, portable ZIP and SHA-256 manifest](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46637145757/artifacts/15481777641). The artifact was downloaded and its outer digest and both package hashes were checked against GitHub and the embedded manifest.

| Development file | SHA-256 |
| --- | --- |
| NEXVARY-Vault-1.0.0-development-windows-x64.exe | `2213f7235fc2447f342a1515f519408934e0efbe3fa1ca0a8d20ac9fb9ac242a` |
| NEXVARY-Vault-1.0.0-development-windows-x64.zip | `0e93151dac02bddc2f6f7d6b0edb00da2fc54930d4340d77b01db8d53b23739c` |

### Generator session and clipboard evidence

[Commit b2ed13d](https://github.com/nexvary/NEXVARY-Vault/commit/b2ed13de59c1ee49327ddfa256a6c59680469ecd) passed [Windows Server 2022 / MSVC CI](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46654345725) with `/W4 /WX`. Four CTest cases passed. The application test checked the 60-second display deadline; the native session test exercised synthetic lock and suspend messages, preservation of replacement clipboard data, the 30-second clipboard deadline and the three-minute inactivity deadline. The tests used generated data. No actual Windows workstation lock, sleep or USB removal was exercised. NV-010–NV-012 remain PENDING for stored secrets, and all vault storage and authentication cases remain PENDING.

Both development deployments passed the CI launch check. The [GitHub artifact](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46654345725/artifacts/15491483763) was downloaded and checked against its published SHA-256 digest. Both contained packages matched the included `SHA256SUMS.txt`.

| Development file | SHA-256 |
| --- | --- |
| NEXVARY-Vault-1.0.0-development-windows-x64.exe | `2c5966906356086e117244d1a5626bc0eb1f1b4ccca50aeec391925e8841a7e6` |
| NEXVARY-Vault-1.0.0-development-windows-x64.zip | `3b2d0e02f40d20ea257ecc3bc99b0ea3239ae68ebb67589db3ce710456f80b33` |

### Vault session and account page

[Commit 29692c7](https://github.com/nexvary/NEXVARY-Vault/commit/29692c7649c7c3ffdfcb0ffd07f081a81d9784bb) built on [Windows / MSVC with /W4 /WX](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46657204108). The session and Qt page tests passed with a generated synthetic fixture. The tests cover account CRUD and category search, preserving the old account on a failed edit, locked state, a fresh masked prompt per reveal and copy, wrong and canceled challenges, a retry delay, rejection of nested operations, and lock during the prompt. The fixture exists only in the test targets. The shipped application has no KDBX provider and does not expose the vault page. The associated acceptance rows remain PENDING for a real encrypted vault, including on-disk persistence, the reviewed master-password verifier and integration with the workstation lifecycle and clipboard.

### KDBX 4.1 integration and Windows development packages

[Commit e3b5590](https://github.com/nexvary/NEXVARY-Vault/commit/e3b5590e4eb3e7543615f21240c3a536a76705bd) passed [Windows Server 2022 / MSVC CI](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46668775798) with application warnings treated as errors. The real KDBX test used generated fixtures and covered creation, save, edit, close and reopen, per-operation verification and wrong-password rejection, encrypted backup and independent restore, refusal to overwrite or acquire a second writer lock, preservation of external changes on save failure, rejection of trailing data and an absent authenticated terminal block, and persistent deletion. The test also checked the KDBX 4.1 header and absence of sample plaintext in the encrypted image.

The installed and extracted portable applications both created and reopened a synthetic KDBX during the CI smoke test. The tested app locked its vault on a synthetic native Windows lock message. A separate local compatibility check opened a synthetic NEXVARY-generated file in KeePassXC CLI 2.7.10 and reported AES-256 and Argon2id at 64 MiB and three iterations. The remaining acceptance work includes independent review, code signing, physical Windows/USB and power-loss testing, and storage-profile and KDF calibration review.

The [development artifact](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46668775798/artifacts/15502335417) contains an unsigned installer, portable ZIP, license notices, corresponding source revision and SHA-256 manifest. The downloaded artifact digest and both package hashes matched the published values.

| Development file | SHA-256 |
| --- | --- |
| NEXVARY-Vault-1.0.0-development-windows-x64.exe | `7aad226677635c0abcdf054f1fc9d11a2b18465f751dafbedcf67b1d3767df5d` |
| NEXVARY-Vault-1.0.0-development-windows-x64.zip | `b456d908c2b9d50a500812d5c1be53cfa7d4de3781b538b865748ef6d289264f` |
