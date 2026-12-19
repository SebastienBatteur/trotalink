---
slug: controllable-treadmill
theme: connecter
titre: How to tell whether an app can control your treadmill
titre_seo: Can an app control my treadmill over Bluetooth?
desc: "Connected" does not mean "controllable". Three checks, from the manual to a look over Bluetooth, to find out whether an app can set the speed.
clair: A "connected" treadmill may send its speed **without accepting commands**. Some send nothing at all to apps other than the brand's own. To find out: search the manual for "FTMS" and "speed control", look at a compatibility list, then check over Bluetooth that the service `0x1826` contains the control point `0x2AD9`. Only a careful test confirms it.
publie: 2026-12-19
voir: coupure bluetooth fractionne
---
## Three levels of "connected"

| Level | What the app can do | Example of use |
|---|---|---|
| No standard data | Nothing, except the brand's own app | Music, the brand's coaching |
| Data only | Read speed and distance | Moving forward in Zwift |
| Data and commands | Set the speed, sometimes the incline | A session that changes speed by itself |

The Runna app says it plainly: not all FTMS treadmills support full control, some only share their data.

## Check 1: the manual

Look for these words: **FTMS**, "automatic control", "compatible with Zwift, Kinomap or Runna". Be careful: "Zwift compatible" often means that Zwift **reads** the speed, not that it sets it.

## Check 2: the lists

- Our [Compatibility](site:compatibilite.html#tapis) page: treadmills that are tested, announced or still to be checked.
- The QZ project's list: the widest one, but it mixes FTMS and proprietary protocols.

Check the **exact** model name. Two treadmills from the same range can have different consoles.

## Check 3: looking over Bluetooth

With a free diagnostic app such as **nRF Connect**:

1. Close every app connected to the treadmill.
2. Switch the treadmill on, belt stopped, nobody on it.
3. Look for the device and connect.
4. Find the **Fitness Machine** service (`0x1826`).
5. See whether it contains **Fitness Machine Control Point** (`0x2AD9`).
6. Read **Fitness Machine Feature** (`0x2ACC`): there the treadmill announces what it can do. Some apps translate this value into plain words.

| Item | Number | If it is missing |
|---|---|---|
| Treadmill Data | `0x2ACD` | No speed over FTMS |
| Fitness Machine Feature | `0x2ACC` | Treadmill functions unknown |
| Control Point | `0x2AD9` | No control |
| Supported Speed Range | `0x2AD4` | Speed range unknown |
| Supported Inclination Range | `0x2AD5` | Incline probably not controllable |

> [!warn] Look only. Do not write anything to these items with a diagnostic app: a command could start the belt.

## Why a test is still needed

The control point does not guarantee that speed **and** incline can both be set: a treadmill may accept only one, or refuse commands. What it announces is not always what it does. And every treadmill has its habits. Here is what we measured on the **Domyos T900D**:

- it accepts a speed of 1 to 18 km/h and an incline of 0 to 10%;
- a speed command sent while the belt is stopped is accepted, but **the belt does not start**: a start command is needed first;
- it accepts only one connection at a time;
- if the controlling device switches off or Bluetooth drops, **the belt keeps its last speed**.

This last point is the most important: remote control never replaces the safety key.

## The rules of a careful test

- Safety key clipped to your clothes, console within reach.
- First test with **nobody** on the belt, at the minimum speed.
- A low speed limit in the app.
- Try the Stop button on the console before any session.

Trotalink's test assistant follows this order and produces a [report to share](site:deposer.html).

## Frequently asked questions

### Why do makers limit control?

A belt that speeds up without warning can make you fall. Some brands therefore keep control for their own apps or for partners.

### Can a treadmill without Bluetooth become controllable?

Not simply. You would have to work on the console's electronics, which we advise against: you lose the warranty and the original safety features.

### Can Zwift set the speed of my treadmill?

As a rule, no. Zwift reads the treadmill's speed and moves your character forward.

## Sources

- [Runna: FTMS treadmills with control or data only](https://support.runna.com/en/articles/18489877-how-to-record-a-treadmill-workout)
- [QZ: compatibility list](https://github.com/cagnulein/qdomyos-zwift/wiki/Equipment-Compatibility)
- [Bluetooth SIG: Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- Trotalink measurements on a Domyos T900D, December 2026
