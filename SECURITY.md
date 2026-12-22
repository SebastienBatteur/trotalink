# Security

**English** · [Français](SECURITY.fr.md)

## Reporting a vulnerability

Do not publish a vulnerability in a public *issue*. Use GitHub's private reporting:
**Security → Report a vulnerability** tab of the repository. Describe the problem, the affected
version and, if possible, how to reproduce it. Otherwise, write to **contact@trotalink.com**
(subject “Trotalink — security”). Remove personal data (passwords, Wi-Fi network names, addresses)
from attached logs. The project is maintained by volunteers: we aim for a first answer within
14 days, without commitment.

A publication date is agreed with you before the fix and the security advisory (GitHub Security
Advisory) are released. You are credited in the advisory if you wish.

In scope in particular: any way to move the belt without the access code or without the 5 s
warning, to bypass the speed cap, to install unwanted firmware, or to read the home Wi-Fi password.

Out of scope: the firmware of the treadmill and of the watch (report to Decathlon or Garmin), the
Connect IQ SDK, ESP-IDF and its components (report to Espressif, unless Trotalink misuses them),
and the limits described below as known (unencrypted watch connection, page over HTTP, flash
readable over USB).

**Never test a vulnerability on a treadmill with someone on it**, and keep the safety key clipped.

## Supported versions

Only the latest published version (*Releases* page) receives fixes.

## What the box protects, and what it does not

- **Web page**: served over HTTP on the local network only (“Trotalink” WPA2 access point or home
  Wi-Fi). Protections: check of the requested host (against *DNS rebinding*), mandatory header on
  every action (against requests forged by another site), security headers (no display inside
  another site's frame, content policy that allows only the board, no *Referer*), optional access
  code (at least 8 characters, derived with a salt and 2000 HMAC-SHA-256 iterations, 5 attempts then
  an increasing wait, constant-time comparison).
- **The access code does not travel over the network**: challenge-response login (random single-use
  challenge, HMAC response computed in the page); a new code is sent as a derived key, encrypted
  with the old one.
- **Every command is signed** with a key specific to the device, computed on both sides at login and
  never sent: HMAC-SHA-256 signature of the method, the path, the body and an ever-increasing
  counter. A command captured on the network can be neither replayed nor modified. Wi-Fi passwords
  and the watch code typed in the page are encrypted with this key (except before the first code, on
  the access point only). List of authorised devices in Settings → Access code, with “Forget” for a
  lost or borrowed phone; a device not used for 90 days is forgotten (based on the devices' clock,
  the box has none), 6 at most. Limits: someone who listens to a login can search for a short code
  offline (hence the 8 characters, and the longer the better); the derived key stored by the relay is
  enough to log in (so a copy of the flash is worth the code); the device key is kept by the browser
  (local storage of the page); the displayed state and STOP remain open.
- **Without an access code**, commands are only possible from the access point. On the home Wi-Fi,
  the page requires a code first.
- **Original access point password**: public and documented, “changez-moi”, the same for every box
  flashed with a published version (it could be read from the file anyway). **Until it has been
  changed, the page refuses every command** (except STOP and the change of this password), including
  choosing the first access code. The new password itself travels over a network whose password is
  public: change it at first use, with nobody else in range. Holding the relay's BOOT button for 10 s
  restores the original password (and blocks commands again). It is also the code for the Wi-Fi setup
  over Bluetooth (a mode open only at the first start, with the relay's BOOT button or from the page).
- **Watch → relay connection** (Bluetooth): not encrypted. An optional “watch code” authenticates it
  (random challenge at each connection, HMAC-SHA-256 response); without it, a watch or a device in
  range can send steps (always subject to the speed cap and the 5 s warning). A short code can be
  found offline by someone who recorded an exchange: the page requires at least 8 characters.
- **Updates**: downloaded from GitHub over HTTPS (verified certificate) or sent from the page
  (access code). Images are **signed** (RSA-3072 PSS, ESP-IDF Secure Boot V2 block) and each board
  checks by itself, at the end of the reception and before making it bootable, that the new image is
  signed by a **trusted key**: the project key or the **backup key** (kept offline, outside the CI),
  whose digests are compiled into the firmware, or the key of the running image (development
  versions). The main board checks what the relay sends it: a compromised relay is not enough. A lost
  or stolen project key is replaced with a version signed with the backup key that no longer trusts
  the old one.
  **Downgrade refused**: a published version older than the running one is not installed (a fixed
  version cannot be replaced with the one that had the flaw); to go back on purpose, flash over USB.
  Release signing: the CI build never sees the key; a separate job signs the images, only on a version
  tag and after approval in the protected GitHub environment “release”. GitHub Actions are pinned by
  commit hash. There is no hardware secure boot and no burned eFuse: flashing over USB remains free
  (physical access), and a board flashed with an image signed by another key (or unsigned) accepts
  only updates signed by a trusted key. Versions older than the signature still accept any image:
  install a signed version.
- **Unencrypted flash**: someone holding the board and a USB cable can copy its memory in a few
  seconds and read the home Wi-Fi password and that of the access point, the watch code and the watch
  pairing keys, and find a short access code offline. This is a deliberate choice: flash encryption
  burns eFuses irreversibly and would prevent installing your own version, and without secure boot,
  encrypting only the NVS can be bypassed by flashing a firmware that reads it. **Before giving away,
  selling, returning or throwing away a box: Settings → Maintenance → Full reset** (or the `usine`
  command on the main board's console): erases the NVS of both boards (codes, Wi-Fi, settings, course,
  pairings) and keeps the firmware. Isolated or unreachable board: `esptool --chip esp32c3 -p COMx
  erase-region 0x9000 0x6000` erases the same area; on the relay, add `erase-region 0x3E0000 0x20000` (session log). Do not reuse the access code elsewhere; if
  possible, put the box on a guest Wi-Fi.
- **Backup file** (Maintenance → Back up / restore): it contains the Wi-Fi and access point passwords,
  the watch code and what is needed to log in with the access code. It is encrypted in the page with a
  passphrase that the box never sees; its strength depends on that passphrase (only 20,000 derivation
  rounds, as the page has no native cryptography over HTTP): choose a long phrase and store the file
  like a password.
- **STOP** and reading the state are always accessible, on purpose. Reading includes the watch
  profiles (name, limit, HR and learned speeds): anyone on the same network can see them. Changing
  them requires the access code. **Until a code is chosen**, any device connected to the access point
  can change them, like the other settings: choose a code.
- **The safety of the belt** never depends on the relay or the page: speed cap, warning before any
  increase of 0.5 km/h or more, suspension at the slightest action on the console. The treadmill's
  safety key remains the ultimate protection: always keep it clipped.
