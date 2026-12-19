---
slug: glossary
titre: Treadmill and sports watch glossary
titre_seo: Glossary: treadmills, sports watches and Bluetooth
desc: Pace, cadence, FTMS, foot pod, heart rate zone, RCD: the words of treadmills and sports watches, each explained in a sentence or two.
clair: The words you come across in the watch's menus, the treadmill's manual and the apps, explained in a sentence or two, with a link to the article that covers them.
publie: 2026-12-19
---
### allure | Pace
The time it takes to run one kilometre, in minutes and seconds. It is the inverse of speed: the smaller the pace, the faster you go. See [the conversion table](art:allure).

### vitesse | Speed
The distance covered in one hour, in km/h. This is what the treadmill shows. 60 divided by the speed gives the [pace](lex:allure).

### mph | mph (miles per hour)
American unit of speed. 1 mph is about 1.6 km/h. Worth checking in the settings of an imported treadmill.

### ant | ANT+
Low-power wireless link used by sports sensors. Several devices can listen to the same sensor. See [Bluetooth, ANT+ and FTMS](art:bluetooth).

### ble | Bluetooth Low Energy (BLE)
The form of Bluetooth used by watches, sensors and most connected treadmills. It sends little data and uses little power.

### appairage | Pairing
The first meeting between two wireless devices: they recognise each other and usually keep keys so they can find each other on their own later. A simple connection can do without it.

### diffusion-fc | Heart rate broadcasting
Setting that lets the watch send your heart rate to another device, such as a treadmill or a bike computer.

### ftms | FTMS (Fitness Machine Service)
Bluetooth's common language for fitness machines. It carries the measurements and, if the maker has planned for it, the [commands](art:commander).

### control-point | Control Point
The part of [FTMS](lex:ftms) that receives commands: start, stop, change speed or incline. Its number is `0x2AD9`.

### fec | FE-C
Variant of [ANT+](lex:ant) used to control fitness equipment, mainly bike trainers.

### rsc | RSC (Running Speed and Cadence)
Bluetooth service used by foot pods. It carries speed, cadence and sometimes distance. Its number is `0x1814`.

### gatt | GATT
The way a [BLE](lex:ble) device organises its data: services, which contain [characteristics](lex:caracteristique).

### caracteristique | Bluetooth characteristic
One specific piece of data in a service: it can be read, received or sometimes written. The treadmill's speed is one.

### uuid | UUID
Number that identifies a service or a measurement in Bluetooth. For example, `0x1826` stands for [FTMS](lex:ftms).

### protocole-proprietaire | Proprietary protocol
Language invented by a brand for its own products. Another app does not understand it unless someone has studied it.

### passerelle | Bridge
Device that translates between two systems that do not understand each other. [Trotalink](site:index.html) is one, between a treadmill and a watch.

### esp32 | ESP32
Small, cheap chip with Wi-Fi and Bluetooth, widely used in home-made projects. Trotalink runs on two ESP32-C3 boards.

### firmware | Firmware
Software stored inside a device: watch, treadmill console, box. It is updated to fix or add features.

### ota | Over-the-air update (OTA)
Replacing the [firmware](lex:firmware) over Wi-Fi or Bluetooth, without plugging in a cable.

### latence | Latency
Delay between an event and the moment it is shown or takes effect.

### lissage | Smoothing
Calculation that evens out the small variations of a measurement to make it readable. In return, the display reacts a little later.

### rssi | RSSI
Strength of the received radio signal, given in [dBm](lex:dbm). It helps to tell whether a device is too far away.

### dbm | dBm
Unit that measures the strength of a radio signal. For a received signal, it is almost always negative: −60 dBm is a good signal, −90 dBm a very weak one.

### footpod | Foot pod
Sensor that gives the watch speed and cadence, and often distance, without GPS. See [what it is for](art:footpod).

### accelerometre | Accelerometer
Small component that measures movement. In the watch, it is used to count steps and to estimate distance on a treadmill.

### gps | GPS
Satellite system that gives your position. It does not work properly indoors and cannot see the speed of a belt.

### etalonnage | Calibration
Correcting a measurement using a known value. On a watch, you enter the treadmill's distance. See [how to do it](art:etalonner).

### facteur-etalonnage | Calibration factor
Percentage applied to the measurement of a [foot pod](lex:footpod). 100.0 means "no correction".

### cadence | Cadence
Number of steps per minute. Many sensors count a single leg; the watch then doubles the value.

### foulee | Stride
In everyday use, one running step. Strictly speaking, it is the full cycle of one leg, so two steps.

### frequence-cardiaque | Heart rate (HR)
Number of heartbeats per minute, written bpm. See [running at a constant heart rate](art:cardio).

### bpm | bpm
Beats per minute: the unit of [heart rate](lex:frequence-cardiaque).

### fc-max | Maximum heart rate
The highest rate your heart reaches during effort. Formulas based on age give an average, not your own value.

### fc-reserve | Heart rate reserve
Gap between the [maximum rate](lex:fc-max) and the resting rate. Some methods use it to work out the zones.

### zone-cardiaque | Heart rate zone
Range of heartbeats that matches a level of effort, from very easy to very hard. Watches often use 5 of them.

### derive-cardiaque | Cardiac drift
Slow rise in heart rate although the speed does not change. It is stronger when it is hot.

### ceinture-cardio | Heart rate strap
Sensor worn on the chest that measures the heart's electrical activity. It responds faster than a wrist sensor.

### endurance | Easy running
Gentle running that you can keep up for a long time while still talking comfortably.

### fractionne | Intervals
Session that alternates fast efforts and recoveries. See [treadmill intervals](art:fractionne).

### recuperation | Recovery
Easy part between two efforts. It can be walking or jogging.

### echauffement | Warm-up
Gradual start of a session, to prepare the heart and muscles before a faster effort.

### retour-au-calme | Cool-down
Slow end of a session, which lets the heart rate come down gradually.

### seuil | Threshold pace
Hard pace beyond which fatigue builds much faster. A trained runner holds it for about an hour. The exact definition varies between authors.

### vma | MAS (maximal aerobic speed)
Lowest speed at which the body uses as much oxygen as it can. It is used to set interval speeds.

### vo2max | VO₂ max
The most oxygen the body can use during effort. The watch gives an estimate, not a measurement.

### entrainement-structure | Structured workout
Session split into steps, each with an end (time, distance or Lap button) and, if you like, a target. The watch announces the steps one by one.

### cible | Target
Range to stay in during a step: a pace, a heart rate or another measurement.

### lap | Lap
Button on the watch that marks a lap or moves to the next step of a workout.

### pause-auto | Auto Pause
Setting that stops the timer when you are no longer moving. On a treadmill, the watch has to know the speed.

### champ-de-donnees | Data field
Small box on a watch screen that shows one piece of information during the activity. You can install more of them from the [Connect IQ Store](lex:connect-iq).

### connect-iq | Connect IQ
Garmin's system for adding apps, watch faces and [data fields](lex:champ-de-donnees) to a watch.

### inclinaison | Incline
Slope of the treadmill, in per cent. 5% means 5 m of climbing for every 100 m measured horizontally. See [setting the incline](art:inclinaison).

### denivele | Elevation gain (D+)
Total of the climbs on a route, in metres. Descents are not subtracted.

### fit | FIT
File format of Garmin watches. It holds all the measurements of an activity, or a workout to follow.

### gpx | GPX
File format that describes a route: a series of points with their position and, in most cases, their altitude.

### tcx | TCX
Garmin file format for an activity or a route. It can hold distance, altitude and heart rate.

### bande | Running belt
Surface that moves under your feet. Its tension, centring and lubrication affect noise, wear and [consumption](art:consommation).

### plateau | Deck
Board under the [belt](lex:bande) on which you run. A motor lifts it to create the slope.

### console | Console
Control panel of the treadmill: screen, speed and incline buttons, Stop button.

### cle-de-securite | Safety key
Cord clipped to your clothes. If it comes away from the [console](lex:console), the belt stops. It is the treadmill's most important protection.

### rampe | Ramp
Time the belt takes to go from one speed to another. See [treadmill intervals](art:fractionne).

### consigne | Setpoint
Speed or slope requested from the treadmill. The belt gets there gradually: the setpoint and the real speed differ during the [ramp](lex:rampe).

### watt | Watt (W)
Unit of power: what an appliance asks for at a given moment. See [treadmill electricity use](art:consommation).

### kwh | Kilowatt-hour (kWh)
Unit of energy, the one on your bill. A 1,000 W appliance used for 1 hour consumes 1 kWh.

### puissance-nominale | Rated power
Power written on an appliance's label. The real consumption is often lower.

### courant-appel | Inrush current
Brief peak of current when a motor or a power supply starts.

### courant-fuite | Leakage current
Current that escapes to earth. A very small one is normal with a filter; a larger one points to a fault and trips the [RCD](lex:differentiel).

### disjoncteur | Circuit breaker
Protection in the electrical panel that cuts a circuit when the current is too high. See [what to do if it trips](art:disjoncte).

### differentiel | Residual current device (RCD)
Protection that cuts the power when current escapes to earth, for example through a person. It is never removed. See [treadmills that trip the power](art:disjoncte).

### autoconsommation | Self-consumption
Share of your solar panels' production that you use on site. SBG Energy explains it in [this article](https://sbg-energy.com/autoconsommation) (in French).
