# Trotalink

**English** · [Français](README.fr.md)

**Your Garmin watch drives your Domyos treadmill.**

Trotalink is a small open-source box that sits between a **Garmin Epix Pro** watch and a
**Domyos T900D** treadmill. Power it and forget it: the watch gets the treadmill speed and distance,
and the treadmill follows the workout started on the watch.

![The Trotalink box (3D model)](docs/img/boitier.png)

**Website and documentation: [trotalink.com](https://trotalink.com/en/)** (sources in [`docs/`](docs/)):
[Getting started](https://trotalink.com/en/guide.html) · [Manual](https://trotalink.com/en/manual.html) ·
[Compatibility](https://trotalink.com/en/compatibility.html) ·
[Download](https://trotalink.com/en/download.html)

The website is also available in [French](https://trotalink.com/), and in
[Dutch](https://trotalink.com/nl/) and [German](https://trotalink.com/de/) (without the manual).

**Support the project** (optional): [GitHub Sponsors](https://github.com/sponsors/SebastienBatteur).

> [!WARNING]
> **A treadmill can injure you.** Trotalink controls the speed of the belt: a software, wiring or
> settings error can cause an unexpected acceleration or start.
> - **Always keep the safety key clipped** to you: if the box loses power, the belt keeps its last
>   speed and only the console and the key can stop it.
> - Set a maximum speed that suits your level and stay within reach of the console's Stop button.
> - No children or animals near the treadmill.
>
> Trotalink is **not a medical device**. It comes **without any warranty**, use it at your own
> risk (see [NOTICE.md](NOTICE.md)).

## Features

- **Foot pod**: the watch's treadmill activity records the real speed of the belt (pace, distance,
  estimated cadence), even while it is accelerating.
- **The treadmill follows the watch**: pace or heart rate targets from Garmin Connect workouts,
  pause and stop with the timer, speed increases started early so that the belt is at the right
  speed in time.
- **Heart rate control**: with an HR target, the speed is gently corrected every 30 s, within set
  limits; the relation between HR and speed is learned over your runs and gives the starting speed.
- **Several watches**: one profile per watch (personal limit, HR speed limits, learned speeds),
  created the first time its data field connects; the watch to follow can be chosen on the page.
- **Real courses**: load the GPX or TCX file of a course (the same one as on the watch); the
  treadmill's incline follows the terrain, based on the distance covered by the belt.
- **Web page** on your phone: dashboard (speed, HR, distance, charts), big STOP button, sessions
  without the watch (“10.3”, “5:50”, “fc 135 …”), settings, log. In English, French, Dutch and German.
- **Safety**: capped speed, every increase of 0.5 km/h or more announced 5 s ahead, no start
  without an explicit action, and the box hands over control as soon as you touch the console.
- **Easy connection**: “Trotalink” Wi-Fi access point that opens the page by itself, home Wi-Fi
  (2.4 GHz) configurable over Bluetooth with the free “ESP BLE Provisioning” app, access code.
- **Updates** from the page: a single file for both boards, or straight from the GitHub releases.

## Hardware

| Item | Detail |
|---|---|
| Treadmill | Decathlon Domyos T900D (Bluetooth FTMS) |
| Watch | Garmin Epix Pro (Gen 2), 47 mm |
| Boards | 2 × ESP32-C3 Super Mini (4 MB, USB-C): main board and relay |
| Wiring | 4 wires between the boards: 5V, GND, and GPIO0/GPIO1 crossed (UART) |
| Power | 1 USB-C cable: USB port of the console or a 5 V charger |

Two boards are needed because the watch accepts only one Bluetooth connection with a given chip.
The main board handles the treadmill, the foot pod, the HR and safety; the relay handles Wi-Fi,
the web page, the steps from the data field and the updates.

Other FTMS treadmills or other watches might work but have not been tried: see the
[Compatibility](https://trotalink.com/en/compatibility.html) page.

## Quick start

1. Download `principale-vX.Y.Z-usb.bin` (main board) and `relais-vX.Y.Z-usb.bin` (relay) from the
   latest [release](../../releases/latest), and flash each board at address `0x0` with
   [esptool-js](https://espressif.github.io/esptool-js/) (Chrome or Edge).
2. Connect the two boards with their four wires and place the box **on the treadmill's console**
   (two metres away, the connection with the treadmill drops). On the page, the “Treadmill” badge
   must show a signal above −80 dBm.
3. Close the Domyos or Kinomap app, plug the box into the console's USB port and switch on the
   treadmill: the main board's blue light flashes once per second.
4. On the watch: Settings → Sensors & Accessories → Add New → Foot Pod → “Trotalink”.
   In the Treadmill activity settings: Broadcast Heart Rate → On.
5. Install the “Etape tapis” data field (its name is the same in every language) from the
   [Connect IQ Store](https://apps.garmin.com/apps/2610639f-d0fd-41ba-b3f6-ad2a8a9464b9), or copy the
   `.prg` file from the release into `GARMIN\APPS` on the watch (Epix Pro 47 mm; 62 models in the
   “toutes-montres” zip), then add it to a screen of the treadmill activity.
6. Join the “Trotalink” Wi-Fi with your phone (it appears after 3 min on the very first start;
   original password: `changez-moi`): the page opens (otherwise `http://192.168.4.1`). In Settings,
   change this password first, otherwise every command is refused, then choose an access code
   (8 characters or more) and a maximum speed.
7. Sessions → **Follow the watch**, then select a workout on the watch, wait until the field shows
   “connected” (about fifteen seconds) and start the timer: 5 s warning, and the belt starts.
8. To stop: pause or end on the watch, STOP on the page, Stop on the console, or the key.

The illustrated details are in the [guide](https://trotalink.com/en/guide.html).

## Building from source

Tools: [PlatformIO](https://platformio.org/) (espressif32 platform, ESP-IDF); a `gcc` for the PC
tests. On Windows / PowerShell:

```powershell
$pio = "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe"
& $pio test -e native                                         # PC tests of the pure components
& $pio run -e c3mini -t upload --upload-port COMx             # main board
& $pio run -d relay -e c3mini -t upload --upload-port COMy    # relay
& $pio device monitor -p COMx -b 115200                       # serial console
```

Before building the relay for the first time, copy `relay/src/wifi_config.example.h` to
`relay/src/wifi_config.h` and choose the access point password (8 characters or more). Git ignores
this file: do not publish it.

Images produced:

- `.pio/build/c3mini/firmware.bin` (main board) and `relay/.pio/build/c3mini/firmware.bin` (relay);
- releases are built by the CI ([`.github/workflows/ci.yml`](.github/workflows/ci.yml)) on each
  `vX.Y.Z` tag: `trotalink-vX.Y.Z.bin` (update for both boards), `principale-vX.Y.Z-usb.bin` and
  `relais-vX.Y.Z-usb.bin` (first installation at `0x0`), `SHA256SUMS.txt`; the watch data field,
  built outside the CI, is added afterwards (`trotalink-champ-vX.Y.Z-….prg` and `.zip`).

Both boards must use the same UART speed. To flash the relay without unplugging it, through the
main board: `python tools/flash_relais.py COMx relay/.pio/build/c3mini/firmware.bin` (refused if
the belt is running).

Connect IQ data field (`garmin/stepfield/`): Connect IQ SDK and your own developer key, for example
`monkeyc -f garmin/stepfield/monkey.jungle -d epix2pro47mm -o StepField.prg -y developer_key.der`,
then copy `StepField.prg` into `GARMIN\APPS` on the watch.

Layout: `src/` (main board), `relay/` (relay), `components/` (pure logic tested on a PC),
`garmin/stepfield/` (data field), `tools/` (tools), `traductions/` (translations), `docs/` (website).
The code comments and the detailed design notes ([CLAUDE.md](CLAUDE.md)) are in French.

## Licence

Trotalink is free software under the **GNU Affero General Public License v3.0 or later**
(`AGPL-3.0-or-later`): see [LICENSE](LICENSE) and [NOTICE.md](NOTICE.md) (warnings, third-party
software).

Garmin, Connect IQ and Epix are trademarks of Garmin Ltd.; Decathlon and Domyos are trademarks of
Decathlon SE; Bluetooth is a trademark of Bluetooth SIG, Inc. These names only indicate
compatibility: **Trotalink is neither affiliated with nor endorsed by these companies.**

## Support

Trotalink is a personal project shared as is: **no guaranteed support and no deadlines**. Issues
and pull requests are handled by volunteers, when time allows. Authors and contributors:
[AUTHORS](AUTHORS) and [CLA-signataires.md](CLA-signataires.md).

## Supporting Trotalink

Trotalink is and will remain **completely free**, with no reserved features. A donation is
**optional** and unlocks nothing: it helps to cover the time spent on development, hardware testing
and maintenance. [Become a sponsor on GitHub](https://github.com/sponsors/SebastienBatteur).

## Contributing

Contributions are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md) and the
[code of conduct](CODE_OF_CONDUCT.md). Code and documentation contributions require accepting the
contributor agreement [CLA.md](CLA.md) ([English translation](CLA.en.md); you keep your copyright);
hardware test reports are released into the public domain (CC0 1.0), without an agreement. The
safety rules are not negotiable. To report a vulnerability, see [SECURITY.md](SECURITY.md) (no
public issue).
