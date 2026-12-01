# NEXVARY Vault acceptance matrix

**Release candidate review.** CI evidence covers the observations listed below. **PENDING** items still require the stated acceptance work before release.

| ID | Acceptance criterion | Status | Evidence and remaining work |
| --- | --- | --- | --- |
| NV-001 | Create encrypted vault with a master password | PENDING | Created a real KDBX 4.1 on Windows and checked its encrypted image. Complete sign-off pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-002 | Unlock requires correct master password, no bypass | PENDING | Correct password reopened the file and an incorrect one was rejected. Restart and abuse coverage pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-003 | Saved passwords masked by default | PENDING | The real-vault UI test verified that the stored password starts hidden. Accessibility QA pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-004 | **Every reveal** requires the same master password again | PENDING | Repeated successful reveals required separate prompts. Cancellation and locked-desktop denial were checked. Shortcut and accessibility QA pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-005 | **Every copy** requires the same master password again | PENDING | Repeated successful copies required separate prompts. Incorrect password preserved the previous clipboard item. Shortcut and accessibility QA pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-006 | One operation cannot reuse prior authentication | PENDING | Tests exercised separate challenges, denial of nested requests, and cancellation during media-loss lock. Independent abuse review pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-007 | Credentials are authenticated encrypted at rest; no plaintext backup or logs | PENDING | No fixture credentials appeared in the encrypted file. Changed ciphertext and a missing terminal block were rejected. Runtime trace and independent review pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-008 | KDF parameters, salts, RNG and nonce handling reviewed | PENDING | An earlier independent KeePassXC CLI process confirmed AES-256 and Argon2id on the pinned profile. Calibration, vectors and independent review pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-009 | Entry create/edit/delete, categories, search and generator | PENDING | Real KDBX tests exercised account writes, category queries, reopen and deletion. Full GUI and accessibility QA pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-010 | Lock on idle (default 3m), sleep, workstation lock and explicit lock | PENDING | An open KDBX locked after three minutes; simulated Windows lock and device removal also locked. Physical lock/suspend and USB tests pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-011 | Reveal automatically re-masks (default 60s) | PENDING | The test checked that a real stored password was visible before 60 seconds and cleared afterward. Additional physical race testing pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-012 | Best-effort clipboard clear (default 30s) and documented limitations | PENDING | The Windows clipboard held the real stored password shortly before 30 seconds and was clear afterward. Clipboard history and manager behavior remain best-effort. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-013 | Installed Windows 10/11 x64 build works | PENDING | Silent installation and a real KDBX smoke test passed on Windows Server 2022. Physical Windows 10/11 pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-014 | Portable USB edition works without installation | PENDING | Extracted ZIP opened a real KDBX without installation; a simulated removal canceled disclosure. Physical USB, disconnect during I/O and host traces pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-015 | Portable edition does not intentionally write plaintext secrets to host disk | PENDING | Portable runtime launched and used encrypted storage in CI. Physical host-profile tracing pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-016 | Encrypted backup and independent restore | PENDING | Encrypted backup reopened after independent restore. Wrong password, corruption and overwrite attempts were rejected. Physical recovery exercise pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-017 | Crash-safe atomic saves and corruption recovery | PENDING | Windows replacement sharing violation preserved the live session and encrypted file. External changes were retained. Power loss and physical surprise removal during I/O pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-018 | Arabic/English UI and keyboard/screen-reader interactions | PENDING | RTL/LTR and accessibility QA |
| NV-019 | Locked state and re-auth policy cover export, IPC, accessibility and shortcuts | PENDING | Locked and rejected challenges did not deliver a secret. Backup requires a separate prior verification. Accessibility, shortcut and abuse review pending. [RC Windows evidence](#release-candidate-100-rc1) |
| NV-020 | Signed versioned installer/portable archive with provenance and hash | PENDING | Versioned unsigned packages, source revision and hashes published and checked. Signing and reproducible build evidence pending. [RC Windows evidence](#release-candidate-100-rc1) |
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

### Release candidate 1.0.0-rc.1

The review resumed from [13d76d3](https://github.com/nexvary/NEXVARY-Vault/commit/13d76d36243f5dc766b7aaedef3f579da5c97031). [Commit 852a544](https://github.com/nexvary/NEXVARY-Vault/commit/852a54404758d8481e0fc9d0f462e77bccfdee31) passed [Windows Server 2022 CI](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46708223795) with MSVC `/W4 /WX`. The same KeePassXC core and GPLv3 distribution apply.

The integration review found that loss of the backing path could leave an in-memory vault unlocked and that a synchronous KDF could finish before queued lock or idle events were dispatched. The application now checks the backing path after authentication and polls it while open, reacts to native device removal, and checks the Windows session state and idle deadline before delivering a secret.

- `vault_windows` used the application page, native Windows clipboard and a real KDBX with synthetic credentials. It checked separate prompts on repeated copy and reveal; wrong or canceled input; 30-second clipboard cleanup; 60-second display expiry; and 180-second idle lock. A denied desktop-state callback prevented display after successful re-authentication.
- The same test renamed the backing file to simulate loss of access. It sent a synthetic Windows removable-volume notification during a prompt and verified cancellation and lock. It separately verified polling-based lock with no notification. This does not exercise physical USB disconnection or loss during an active filesystem write.
- `kdbx_storage` exercised save, independent restore, password rejection, authenticated corruption checks, and a real Windows file-sharing violation at replacement. The encrypted bytes and current account survived the failed write. An external change test separately confirmed the application would not overwrite an altered snapshot.
- The installer and extracted ZIP passed the real KDBX smoke test in CI. The unsigned [release candidate artifact](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46708223795/artifacts/15522835565) includes source and redistribution notices and the SHA-256 manifest. Both hashes were verified after download.

| Package | SHA-256 |
| --- | --- |
| Installer EXE | `935937295b1dbb64cf9906107f39a9ef914110cdae4c67b266968f4340bb8467` |
| Portable ZIP | `785dab1aed83e7cb5b7a15aff2f5ebebd6f43ee91bc888c8d7c03adfb4ce4ec7` |

The review was performed in the project. Independent audit, signing, physical Windows 10/11 and USB verification, abrupt disconnection during write and power-loss testing remain pending.
