# Notice

**English** · [Français](NOTICE.fr.md)

Trotalink — Copyright © 2026 Sebastien Batteur (contact@trotalink.com, “Mainteneur” within the meaning
of [CLA.md](CLA.md)) and the Trotalink contributors (see the repository history and
[CLA-signataires.md](CLA-signataires.md)).

This program is free software: you can redistribute it and/or modify it under the terms of the GNU
Affero General Public License as published by the Free Software Foundation, either version 3 of the
License, or (at your option) any later version. See [LICENSE](LICENSE).

Code and documentation contributions are received under the contributor agreement [CLA.md](CLA.md):
their authors keep their rights and grant the maintainer a licence that also allows the project to be
distributed under other terms; they always remain available under the licence above.

Other content of the repository:

- Hardware **test reports** (`docs/essais/`, and the statuses and test notes of
  `docs/compat-data.js`): public domain,
  [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).
- **Decathlon data** taken from https://github.com/Decathlon/domyos-developers in
  `docs/compat-data.js`: © Decathlon, CC-BY-4.0 licence.

## No warranty — use at your own risk

This program is distributed **without any warranty**, not even the implied warranty of
merchantability or fitness for a particular purpose (sections 15 and 16 of the licence).

**A treadmill is a machine that can injure you.** Trotalink controls the speed of the belt: a
software, wiring or settings error can cause an unexpected acceleration or start. Before using it:

- **always keep the safety key clipped** to you: if the box loses power, the belt keeps its last
  speed and only the console and the key can stop it;
- set a maximum speed that suits your level;
- stay within reach of the console's STOP button;
- do not use the box with children or animals near the treadmill.

You alone are responsible for its use. The authors are not liable for damage, injuries or loss of the
manufacturer's warranty.

## Trademarks

Garmin, Connect IQ and Epix are trademarks of Garmin Ltd.; Decathlon and Domyos are trademarks of
Decathlon SE; Bluetooth is a trademark of Bluetooth SIG, Inc. These names are only used to indicate
compatibility. **Trotalink is neither affiliated with nor endorsed by these companies.**

## Third-party software

| Component | Licence |
|---|---|
| ESP-IDF (Espressif), including NimBLE (Apache Mynewt), lwIP, mbed TLS | Apache-2.0, BSD-3-Clause and others (see ESP-IDF) |
| espressif/mdns | Apache-2.0 |
| espressif/cjson (cJSON, Dave Gamble) | MIT |
| espressif/network_provisioning, espressif/json_generator | Apache-2.0 |
| Unity (PC tests, ThrowTheSwitch) | MIT |
| Connect IQ SDK (Garmin) — building the data field | Connect IQ SDK licence agreement |

The published binaries contain these components; their licences apply to their respective parts.
