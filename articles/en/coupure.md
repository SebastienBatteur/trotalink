---
slug: bluetooth-drops-during-run
theme: connecter
titre: What happens if Bluetooth drops during a treadmill run?
titre_seo: What happens if Bluetooth disconnects on a treadmill?
desc: If the Bluetooth connection drops, the treadmill may keep its last speed. What happens to the belt and the watch, what to do, and how to avoid it.
clair: **Do not count on a lost connection to stop the belt.** On the treadmill we measured, it keeps running at its last speed. Set the speed on the console, or press **Stop**. Always keep the safety key clipped on: it stops the belt without Bluetooth.
publie: 2026-12-19
voir: commander detecter cardio
---
> [!danger] The safety key and the Stop button on the console are your real emergency stops. An app, a watch or a box never replaces them.

## What the belt does

On the **Domyos T900D**, we cut the connection and switched off the controlling device: **the belt keeps its last speed**. This is unpleasant, but a sudden stop could also make you fall.

A speed change requested just **before** the dropout may also run to its end: the belt then keeps speeding up or slowing down for a few seconds.

Other treadmills may react differently, for example by stopping. To find out about yours:

1. Nobody on the belt, safety key in place.
2. Start the belt at the minimum speed with the app.
3. Turn off the phone's Bluetooth, or switch off the controlling device.
4. Watch what the belt does for a minute, then stop it on the console.

## What the watch does

It depends on which connection has dropped:

| Lost connection | Effect |
|---|---|
| Treadmill ↔ app or box | No more speed received, no more control |
| Foot pod ↔ watch | The watch loses the sensor's pace |
| Watch ↔ phone | No effect on the run: the activity stays in the watch |
| Heart rate sensor ↔ watch | Heart rate is missing or comes from the wrist |

When a foot pod disappears, does the watch go back to its own estimate? User reports disagree: for some, it takes over; for another, the distance stopped moving during a dropout of a second or two. We have not measured it on a treadmill yet. So check the distance at the end of the run.

## What Trotalink does

| What drops | Reaction |
|---|---|
| Connection to the treadmill | The session is suspended. After 2 seconds without news, the watch receives a speed of 0 |
| Treadmill back | No command is sent again by itself: you have to press **Resume** |
| Steps from the watch, more than 15 seconds | The speed is kept, then following resumes when the steps come back |
| Heart rate, more than 5 seconds | The control no longer raises the speed |
| Box switched off | The belt keeps its last speed |

Receiving 0 does not mean that the belt has stopped. The watch may then pause while you are still running. In our test, the box found the treadmill again in 6 seconds. The details are in [the manual](site:manuel.html#securite).

## What to do if the connection drops

1. Keep running, do not reach for your phone.
2. Lower the speed or press Stop **on the console**.
3. Once the belt has stopped, look at what dropped.
4. Before restarting a session, check the belt speed.

## Avoiding dropouts

- **Bring the device closer to the treadmill.** With our box, the signal was −61 to −67 dBm on the console, and −85 to −115 dBm at about 2 m, with dropouts.
- **Avoid metal** between the two devices.
- **Close the other apps** that may connect to the treadmill.
- **Charge** the phone, the watch and the sensors, and turn off battery saving for the app.

Signal strength is given in [dBm](lex:dbm): the closer the number is to 0, the better the signal.

## Frequently asked questions

### Can a Bluetooth dropout make the belt speed up?

Without a connection, no new command arrives. But a rise that was already requested may finish. The other risk is when it comes back: a system that sent the last setting again would change the speed without warning. Ask about this before choosing one.

### Will I lose my activity?

No, the activity is recorded in the watch. Part of the pace or distance may be missing.

### Can Wi-Fi cut off Bluetooth?

It can disturb it: 2.4 GHz Wi-Fi and Bluetooth use the same frequencies. Move the router away from the treadmill if dropouts are frequent.

## Sources

- [Garmin forum: what happens when a foot pod disconnects](https://forums.garmin.com/sports-fitness/sports-fitness/f/forerunner-935/143436/what-happens-when-a-footpod-disconnects-in-the-middle-of-a-run)
- [Trotalink: safety rules](site:manuel.html#securite)
- Trotalink measurements on a Domyos T900D and a Garmin Epix Pro, December 2026
