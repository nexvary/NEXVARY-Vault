# NEXVARY Vault release candidate for Windows

NEXVARY Vault by Nexvary Inc. stores accounts in a password-only KDBX 4.1 file and supports encrypted backup, restore, per-operation master-password re-authentication and an offline password generator. This Windows x64 build is unsigned and intended for engineering verification. Independent security and physical Windows/USB tests are pending.

## First use

Extract the portable ZIP, then run `bin/NEXVARYVault.exe`. The installer provides the same executable with Windows installation and uninstallation. Verify the published SHA-256 fingerprints. In the Vault tab, choose Create vault and browse for a new `.kdbx` path or enter the full path. Confirm the master password. To open a vault, browse for an existing `.kdbx` or enter its full path. For a portable vault, choose a path on the USB drive. Moving the executable does not move an existing vault.

Backup copies the encrypted image after a fresh master-password challenge. Lock the vault to use Restore. Restore authenticates the source with its own master password and creates a new file. Creation, backup and restore refuse to overwrite an existing path. Store a separate copy of backups. Losing the master password prevents recovery.

## Storage profile and limitations

New files use KDBX 4.1, Argon2id v1.3 at 64 MiB, three iterations and two lanes, and the KeePassXC AES-256 and authenticated KDBX block streams. The app opens the supported password-only profile and rejects files larger than 32 MiB, compressed payloads, other KDBX versions or KDFs and KDF costs outside 64–256 MiB, 2–10 iterations and 1–8 lanes. The Argon2id salt must be 32 bytes and the KDF version must be 1.3. KeePassXC normally saves with compression enabled, so a file that opens in KeePassXC may fall outside the NEXVARY profile. The existing reader delegates cipher validation to KeePassXC. AES-256 is the profile used for a new vault. KeePassXC generates a fresh salt, IV and seeds on save. The app never serializes a plaintext backup.

A lock file in the vault directory coordinates NEXVARY writers. Saves stage and flush an encrypted image, check whether the original changed since it was loaded, and commit through QSaveFile with direct writes disabled. Simultaneous writers that ignore the lock file can still race the check. File-system and device durability vary. Atomic installation of a new file and integrity verification do not guarantee survival of hardware failure or prevent rollback to a valid older snapshot.

The unlocked KeePassXC database holds parsed data and a password-derived composite key required for saving. The application does not retain the master password as plaintext and rederives the candidate with the active vault's KDF for each reveal, copy and backup. It compares the derived key using Botan's constant-time comparison and checks the active Windows session again before disclosure. Media removal reported by Windows locks the session. The app also checks the open vault path periodically and before disclosure. These checks depend on Windows reporting the event or the path becoming unavailable. Physical surprise removal during I/O and power loss remain unverified. UI strings, OS memory and clipboard history can retain copies beyond the application's control. Do not test with real passwords before independent review.

See `LICENSE`, `THIRD-PARTY-NOTICES.md` and `SOURCE-REVISION.txt` for redistribution and corresponding source information.

## Manual upgrade and recovery

For a signed upgrade, verify the installer signature against the owner-published signing identity and compare the installer or ZIP hash with the corresponding signed-build manifest. Open the old version, make an encrypted backup on a separate drive, and restore it to a new path. Confirm that the restored vault opens before upgrading. Close the running app, then run the installer or extract the portable version to a new application folder. Open the vault by its existing path.

If the new version fails, close it and return to the previous verified installer or portable application. Restore the pre-upgrade backup to a new filename and open that file with its master password. Keep the original vault and backup available while comparing the restored accounts. The upgrade and rollback procedure needs a clean Windows 10/11 field run. See the acceptance matrix for current evidence.
