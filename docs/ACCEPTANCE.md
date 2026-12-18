# NEXVARY Vault acceptance matrix

**Release candidate review.** The Windows Server 2022 baseline for 1.0.0-rc.2 is [`2bc7952`](https://github.com/nexvary/NEXVARY-Vault/commit/2bc7952e6ee073e2de31d1dadda58975bc2b2f33), verified in [run 47483182017](https://github.com/nexvary/NEXVARY-Vault/actions/runs/47483182017). Programmatic native messages, file renaming and sharing violations in this suite cover specific software paths. Physical Windows 10/11 and USB work and independent review each require separate evidence. **PENDING** means the stated release evidence is outstanding.

| ID | Baseline behavior and evidence | Candidate changes and remaining release evidence |
| --- | --- | --- |
| NV-001 | Create a password-only KDBX 4.1 using the production storage provider. CTest created and inspected an encrypted fixture. | PENDING. The portable build created and reopened a synthetic vault on an existing Windows 10 Home installation. Clean Windows 10 and 11 installations remain open. |
| NV-002 | Correct password reopened the KDBX. Wrong master password and a second NEXVARY writer were rejected in CTest. | PENDING. Field QA must verify process restart and reconnect using the generated vault. Independent reviewer assesses the unlock path. |
| NV-003 | Saved passwords start hidden. Both the Qt test and the Windows vault test check the initial display. | PENDING. Field QA must verify masked keyboard and Narrator behavior before a reveal and after clearing it. |
| NV-004 | Every reveal prompts. The Windows test covers repetition, cancellation and denied desktop state. | PENDING. The selection-change regression checks that the old prompt cannot reveal after reselection. Field QA must exercise accessibility, sleep and lock during verification. |
| NV-005 | Every copy prompts. The Windows test covers separate approvals and preservation of existing clipboard contents after a wrong password. | PENDING. Field QA must test entering through accessible controls and holding the Windows clipboard open during copy. |
| NV-006 | Session rejects nested challenges and refuses reopening while the old challenge unwinds. | PENDING. Recheck of desktop and media applies after both results of verification. Selection changes invalidate a pending approval. Independent reviewer assesses the lifecycle through secret delivery. |
| NV-007 | KDBX ciphertext, authenticated terminal block and plaintext absence were checked with generated data. | PENDING. Field QA must trace files, logs and crash behavior. Independent reviewer assesses the format integration and in-memory exposure. |
| NV-008 | In rc.2 CI, the pinned KeePassXC 2.8.0 CLI read the synthetic backup. The reader checks KDBX 4.1, Argon2id v1.3, 32-byte salt, cost bounds, no compression and maximum encrypted input size. | PENDING. The follow-up regression uses authenticated fixtures to check that both open and restore reject gzip and out-of-range Argon2id costs. Calibration on representative hardware and independent review of parameters, accepted ciphers and RNG/key handling remain open. |
| NV-009 | KDBX account CRUD, category search and generated passwords passed CTest. | PENDING. The Qt test checks that canceling the delete dialog leaves the account intact. Field QA must walk the full bilingual account and search flow. |
| NV-010 | Windows suite covered 180 seconds idle and native lock, suspend and removal messages. | PENDING. Field QA must use actual workstation lock, suspend/resume, idle during verification and physical USB removal. |
| NV-011 | Windows vault test checked expiry of an authenticated reveal at 60 seconds. | PENDING. Field QA must verify actual timing across a Windows session change and Narrator interaction. |
| NV-012 | Windows tests covered 30-second cleanup, native lock cleanup and preservation of replacement contents. | PENDING. The Windows suite adds a busy-clipboard rejection regression. Field QA must exercise Windows history, sync settings and third-party clipboard consumers. |
| NV-013 | NSIS silent installation and launch passed on Windows Server 2022. | PENDING. Field QA must install as a standard user on clean Windows 10/11, launch from Start, upgrade and uninstall while retaining the vault. |
| NV-014 | Extracted ZIP launched on Windows Server 2022 and Windows 10 Home. A KDBX test simulated loss of media during a prompt. | PENDING. Field QA must run both packaged binaries from clean Windows and use physical NTFS and exFAT USB media, including disconnect during a prompt and write. |
| NV-015 | The portable CI smoke test used a temporary synthetic encrypted vault. | PENDING. Field QA must capture filesystem and registry traces for actual portable use, including user profile, TEMP, logs and lock files. |
| NV-016 | Backup copied committed ciphertext after fresh verification. Restore rejected corrupted input, a wrong password and existing destination. | PENDING. CTest verifies recovery using an Arabic filename over 260 characters. The Windows 10 portable UI restored to a fresh path on fixed NTFS and reopened the account. Field QA must restore to a separate physical drive. |
| NV-017 | Sharing violation preserved the active account and encrypted image. Snapshot mismatch preserved the external change. | PENDING. Disk-full save and restore passed on disposable NTFS and exFAT virtual volumes on Windows Server 2022. Field QA must exercise disk full on physical USB, removal during a write and power loss on NTFS and exFAT. |
| NV-018 | Arabic/English and RTL/LTR controls exist. | PENDING. Native browsing and explicit lock/empty messages are wired. Field QA must cover Narrator, labels, focus order, keyboard-only navigation, scaling and both directions. |
| NV-019 | Buttons dispatch through the same VaultSession path for reveal and copy. Backup uses independent re-authentication. | PENDING. Field QA and independent reviewer must exercise keyboard and UI Automation activation, prompt cancellation and repeated backup attempts. |
| NV-020 | The rc.2 artifact includes source revision, redistribution notices, SHA-256 checksums and an SPDX SBOM. A fresh Windows runner verified and smoke-tested the downloaded packages. | PENDING. Owner must provide the signing identity/channel. Field QA must verify the signed installer and executable, record post-signing sizes and hashes, and rerun deployment. |
| NV-021 | App builds KeePassXC with the networking and updater features disabled. | PENDING. Field QA must trace process and filesystem activity offline and verify no telemetry or connections during the full vault journey. |
| NV-022 | In-project review and hosted CI cover specific checks. | PENDING. Owner must commission independent security and cryptographic review. Record findings, remediation and retest before use with real passwords. |
| NV-023 | Current guide records manual upgrade, pre-upgrade encrypted backup and restore to a fresh path. | PENDING. Field QA must upgrade from rc.1 and roll back with a verified backup using the signed Windows builds. |

**Milestone policy:** Mark VERIFIED only when evidence from a known remote commit, build/test environment and acceptance case is linked. Document residual risks and failures. No acceptance percentage inflation from documentation-only changes.

### Release candidate 1.0.0-rc.2

[Run 47483182017](https://github.com/nexvary/NEXVARY-Vault/actions/runs/47483182017) checked out [`2bc7952e6ee073e2de31d1dadda58975bc2b2f33`](https://github.com/nexvary/NEXVARY-Vault/commit/2bc7952e6ee073e2de31d1dadda58975bc2b2f33) and passed all eight CTest cases on Windows Server 2022 with MSVC `/W4 /WX`. The build job packaged the NSIS installer and portable ZIP, generated their SHA-256 manifest and SPDX SBOM, and reported `NotSigned` for both the installer and the application executable. The [downloaded-package job](https://github.com/nexvary/NEXVARY-Vault/actions/runs/47483182017/job/145562021396) checked the package hashes and smoke-tested both deployments on a fresh runner. The [rc.2 artifact](https://github.com/nexvary/NEXVARY-Vault/actions/runs/47483182017/artifacts/15917741330) carries the packages and their associated evidence.

### Phase 2 save and recovery evidence

| Environment | Scenario | Observed result |
| --- | --- | --- |
| Windows 10 Home 22H2, build 19045, fixed NTFS volume | SHA-256 verification of the [portable artifact](https://github.com/nexvary/NEXVARY-Vault/actions/runs/50312163681/artifacts/17235010614) at [`dad3442`](https://github.com/nexvary/NEXVARY-Vault/commit/dad34425d948e74312d5cc9ebfa5e8b850fa0227), then portable smoke and save, backup, restore and reopen through the UI | PASS. The ZIP matched SHA-256 `29f2551aed75e30eee3f1a88b8c8c86a66afc67edc5b92fa4d69bc4500210187`. The smoke case created, wrote, locked and reopened a synthetic KDBX. UI Automation confirmed that the committed vault, backup and restored file had identical SHA-256 hashes and that the restored vault reopened with the saved test account. |
| Windows Server 2022, separate 96 MiB disposable NTFS and exFAT virtual disks | Fill each volume after committing a vault and backing it up outside the volume. Try an account edit and a restore to a new path while full, then free space and recover. [Test revision `2b43a04`](https://github.com/nexvary/NEXVARY-Vault/commit/2b43a04e26fe95addc7652f38bded0957887e809) · [Windows run](https://github.com/nexvary/NEXVARY-Vault/actions/runs/50320199166/job/155220738949) | PASS on both filesystems. Both operations failed while the volume was full. The failed save preserved the active account and the committed encrypted file byte for byte. The failed restore left no destination file. After removing the filler, the original reopened and the restored vault returned the committed account, notes and password. |
| Windows 11 | Save, backup, restore and reopen | PENDING. A Windows 11 device was not available. |
| Windows 10 and 11, physical NTFS and exFAT USB | Disk full and USB removal during save, followed by reconnect and recovery | PENDING. No physical USB test media was available. Restore to a separate physical drive is also pending. |

### Baseline rebuild and package inspection, December 5, 2026

[Run 46710603291, attempt 2](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46710603291/attempts/2) passed 8 of 8 CTest cases on Windows Server 2022 with MSVC /W4 /WX. The workflow checked out PR merge commit `a78d542d787c3666df01f3fecf7bcaad717f83b8`. Its source tree `c260a227bf1ca48d423a02060a122d8bd3038017` matched the pinned development head. Its [artifact](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46710603291/artifacts/15917276535) matched the GitHub digest and both inner checksums. New PR builds explicitly check out the pull request head and record the actual revision in the manifest.

The [original push artifact](https://github.com/nexvary/NEXVARY-Vault/actions/runs/46710591561/artifacts/15521987603) recorded exact source revision `d9df85b690b120f5acaf388ebf49e0c411d9cb0b`. Outer and inner SHA-256 comparisons passed. On Linux, p7zip-compatible 7-Zip extraction and ZIP extraction matched the SHA-256 of 74 shared payload files. The original installer and packaged application PE files had empty certificate directories. The package included Qt's optional software OpenGL rasterizer and the Direct3D compiler. The candidate omits those optional binaries and checks their absence in deployment CI. The baseline package digests identify specific builds.


## Historical Windows development evidence — December 1, 2026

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
