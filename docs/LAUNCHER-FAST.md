# Launcher1.3 - fast verification / verificacao rapida

Previously every launch hashed6291 files (about473MB in the measured client). NTFS file identity and USN changes now invalidate a protected per-user verification cache. This is not a timestamp-only cache: same-size writes with restored last-write time, replacements, missing files and changed manifest hashes are detected. Executables/DLLs/scripts always hash. Unsupported file systems/journals fall back to complete SHA256 verification. First scan builds the cache; no daily expiry forces another full scan.

Manifest signatures and downloaded-file SHA256 checks remain mandatory; signature-verification code is unchanged. Cache is outside game folders under LocalAppData/MuZeus/Launcher, protected using Windows DPAPI for the current user. Unreadable/corrupt cache causes re-verification. Before/after identity checks avoid recording a baseline if a file changes during hashing.

Direct network access is default (avoids automatic proxy discovery), with15-second response/read timeouts. Use [Update] UseSystemProxy=1 if your network needs the Windows proxy. Use FullVerification=1 for a complete repair scan, then return it to0. Existing Config.ini and Launcher.ini are preserved when updating just the executable.

Measured on the existing warmed-up client: initial cache scan3435ms; next scan1300ms,6290 cache hits and1 executable fully hashed. This does not claim to reproduce the user's three-minute cold-start delay. Timing logs separately record manifest, signature and file scan time for the next cold start.

Tests cover persisted cache, manifest changes, same-size modifications with restored timestamps, file replacement, critical files, corruption and deletion. --diagnose-updates only inspects game files (writes verification cache/logs); --check-updates-only applies updates without opening the main window. Launcher does not update itself: replace it once or use the new complete download. No GameServer or main/web update is needed for this launcher optimization.

Microsoft API reference: https://learn.microsoft.com/en-us/windows/win32/api/winioctl/ni-winioctl-fsctl_read_file_usn_data
