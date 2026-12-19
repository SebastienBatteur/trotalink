---
slug: bluetooth-ant-ftms
theme: connecter
titre: Bluetooth, ANT+ and FTMS explained simply
titre_seo: Bluetooth, ANT+ and FTMS: understand your smart treadmill
desc: Bluetooth and ANT+ carry the data, FTMS is the language of fitness machines. Who talks to whom between the treadmill, the watch and the phone.
clair: **Bluetooth** and **ANT+** are two ways of carrying data without wires. **FTMS** is a common language, spoken on top of Bluetooth, that lets a treadmill give its speed and sometimes take commands. A Garmin watch reads a foot pod, but a running activity does not control an FTMS treadmill: something has to sit in between.
publie: 2026-12-19
voir: detecter commander footpod
---
## The transport: Bluetooth or ANT+

| | Bluetooth Low Energy | ANT+ |
|---|---|---|
| Found on phones | Yes, nearly all | Rarely |
| Found on Garmin watches | Yes | Yes, on most |
| Number of receivers | Limited by the device, often just one | Several at once |
| Common use | Treadmills, watches, heart rate straps | Sports sensors |

The most annoying difference is the **number of connections**. Many treadmills accept only one Bluetooth app at a time. If the maker's app is open, another one will not find the treadmill.

Three things that are easy to confuse:

- **Classic Bluetooth and Bluetooth Low Energy.** The first is mainly for sound. Sports sensors use the second. A treadmill that plays your music therefore does not necessarily send its speed.
- **Connecting and pairing.** A connection is the link of the moment. During pairing, the devices exchange keys. They can then keep them to reconnect more easily. Not every device asks for it.
- **Linking the watch to the phone and adding a sensor to it.** A watch can do the first over Bluetooth without accepting the second.

## The language: Bluetooth profiles

Being connected is not enough: the two devices must understand each other. For this, Bluetooth defines **services**, each with a number.

| Service | Number | What it carries |
|---|---|---|
| FTMS (Fitness Machine) | `0x1826` | Treadmill speed, distance and incline, plus commands |
| RSC (Running Speed and Cadence) | `0x1814` | Speed and cadence of a foot pod, sometimes distance |
| Heart Rate | `0x180D` | Heart rate |

![The treadmill speaks FTMS, the watch expects a foot pod (RSC): a translator is needed between them.](roles)

## What FTMS allows

- **Reading:** speed, distance, incline, sometimes heart rate.
- **Controlling:** start, stop, change speed or incline.

The second point is **optional**. A treadmill can advertise "FTMS compatible" and refuse every command. See [how to tell whether your treadmill can be controlled](art:commander).

## Why the watch does not see the treadmill

A Garmin watch looks for sensors: heart rate, foot pod, bike. An FTMS treadmill does not present itself as a foot pod, so it is not in the list. A few treadmills can do both. For the others, you need a device that reads FTMS on one side and presents itself as a sensor on the other. That is what [Trotalink](site:index.html) does.

## Proprietary protocols

Before FTMS, every brand had its own language, and some keep it: older Domyos, iFit (NordicTrack, ProForm), WalkingPad, Echelon. These treadmills work with the brand's app. The open-source project **QZ (qdomyos-zwift)** makes many of them talk to other apps.

## Frequently asked questions

### My treadmill has Bluetooth: is it FTMS?

Not necessarily. Bluetooth may be there only for music or for the maker's app. Look for the word "FTMS" in the manual, or for the service `0x1826` with a diagnostic app.

### Can ANT+ control a treadmill?

We have not found any treadmill whose speed is controlled that way. The FE-C variant is mainly for bike trainers.

### Is Bluetooth a risk for treadmill safety?

A remote command is still a command: you need the safety key clipped on and the console within reach. Prefer a system protected by a code.

## Sources

- [Bluetooth SIG: Fitness Machine Service 1.0](https://www.bluetooth.com/specifications/specs/fitness-machine-service-1-0/)
- [Bluetooth SIG: Running Speed and Cadence Service 1.0](https://www.bluetooth.com/specifications/specs/running-speed-and-cadence-service-1-0/)
- [Decathlon: information for Domyos developers](https://github.com/Decathlon/domyos-developers)
- [QZ (qdomyos-zwift): open-source project and device list](https://github.com/cagnulein/qdomyos-zwift)
