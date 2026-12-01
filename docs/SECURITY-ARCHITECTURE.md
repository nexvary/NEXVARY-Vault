# Security architecture — design draft

**Status:** The threat model below guides the implementation. The current development build uses the [KDBX 4.1 profile documented in the development guide](DEVELOPMENT-BUILD.md). Independent audit is pending.

## Threat boundaries
1. Offline possession of a stolen vault file or removable USB device.
2. A thief with access to encrypted backups.
3. Accidental disclosure through UI reveal, copy, support logs, screen sharing or generated reports.
4. A user leaving an unlocked Windows workstation unattended.
5. USB unplugging or device loss during save; disk full or power loss.
6. Attackers attempting many offline master-password guesses.
7. Rollback or tamper of local vault data or software update packages.
8. A compromised Windows host, keylogger, screen capture tool or administrator.

The design can mitigate cases 1–7 with strong passwords, KDF, reviewed encryption, authorization controls and backup discipline. It **cannot reliably defend against case 8**; do not market the portable version as safe on an untrusted computer.

## Proposed key design
- Use a reviewed, supported Argon2id implementation with measured parameters and a random per-vault salt. Set reasonable minimums and allow safe parameter upgrades. Do not bake sensitive secrets into code.
- Prefer a mature, reviewed encrypted file format / library such as KDBX if suitable. If an alternate authenticated vault format is ever proposed, require a formal review before coding.
- On unlock, validate encrypted integrity and derive key material; keep sensitive material only as long as needed, with documented memory protections and limitations.
- On **each** reveal/copy/export of a saved password, demand fresh input of the original master password and revalidate it without retaining its plaintext from login. The authorization must be single-use and scoped to that specific operation. Avoid dangerous master-password comparison using an unsalted stored hash.
- Use authenticated encryption with unique nonces, authenticated headers and format versions. Reject truncation, corruption or unsupported versions safely.
- Use OS cryptographic randomness for salts, nonces and generated passwords. Account for memory pressure and KDF denial of service.
- Encrypted backups only. Document backups, restore validation and recovery limitations; without the master password and a usable backup, data may be unrecoverable.
- Lock on idle, screen lock, sleep and explicit command. USB removal must invalidate the portable session where observable. Auto-lock during an active reveal must hide the secret.
- Exact UI semantics: mask by default; one re-authentication for each reveal or copy; 60-second visible reveal default; clipboard wipe attempt after 30 seconds; 3-minute idle lock default. Timeouts are configurable within safe limits.
- Accessibility, search, shortcut and export pathways must uphold the same authorization checks. Avoid putting secrets into UI metadata or diagnostic events.
- A wrong password must not reveal whether a given entry exists; rate-limit attempts for UI misuse. Offline file theft is resisted primarily by master-password entropy and KDF, not UI delays.
- Release signing, source provenance, SBOM and independent audit are release gates; unsigned developer artifacts are not production-grade.

## Data flow and UI
Vault file -> authenticated unlock -> session locked/unlocked -> visible entry metadata. A user selecting *Reveal* or *Copy* triggers an independent re-auth challenge -> one authorized operation -> automatic re-mask or clipboard-clearing attempt. Cancel, lock, suspend or device loss aborts pending actions.

## Design decisions pending review
- Reuse of a mature KDBX library versus another vetted storage stack.
- Qt Widgets vs QML and platform-specific clipboard protections.
- Removable-media storage/locking, atomic writes and USB removal semantics.
- Memory hardening details, Windows credential guard APIs and safe update flow.
- Export/import and recovery-code formats.

Do not claim security or readiness until the design has been implemented, tested, independently reviewed and accepted.
