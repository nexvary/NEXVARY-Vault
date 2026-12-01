# NEXVARY Vault 1.0.0 development build

This Windows x64 development build contains the bilingual password generator and application shell. Vault storage, unlock, re-authentication, synchronization with Windows session events, backup and restore are pending. The build is unsigned and intended for engineering verification only.

The generator uses Windows CNG's system-preferred random source and fails closed if that API reports an error. Selection uses rejection sampling. Generated passwords are intentionally visible in the generator, are never saved by the app, and clear from the display after 60 seconds. OS memory and clipboard history remain outside the app's control.

Extract the development ZIP into a writable directory and run NEXVARYVault.exe. Both packages contain the same executable. The NSIS package adds Windows installation and uninstallation. Verify the SHA-256 fingerprints published alongside these files.

A production or public redistributable release requires a dependency license inventory, corresponding source obligations, SBOM, signing, security review and the Windows installation and removable-media verification described in the acceptance matrix.
