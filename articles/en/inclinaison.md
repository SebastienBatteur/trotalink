---
slug: incline-real-route
theme: courir
titre: Setting the incline and running a real route on a treadmill
titre_seo: Treadmill incline: the 1% rule, elevation and GPX routes
desc: Should you always set 1%? How to work out elevation gain on a treadmill, and how to follow the hills of a real race from a GPX file.
clair: The **1%** rule is a guide, not a law: it comes from a small study published in 1996, and later studies contradict each other. At an easy pace, 0% is fine too. Elevation gain is easy to work out: 1 km at 5% makes about **50 m** of climbing. To run a real race again, you start from its GPX file and turn the altitude into slopes.
publie: 2026-12-20
maj: 2026-12-29
voir: allure fractionne commander
---
## Should you always set 1%?

This rule comes from a study published in 1996. Nine trained runners ran at 10.5 to 18 km/h, on a treadmill at several slopes and on a flat road. The idea: on a treadmill, the air does not slow the runner down, so the effort is slightly lower.

| Speed | Slope closest to the road |
|---|---|
| 10.5 and 12 km/h | 0% or 1%: no clear difference |
| 13.5 km/h | 1% |
| 15 and 16.5 km/h | 1 to 2% |
| 18 km/h | Oxygen uptake on the road fell between the values at 1% and 2%. No tested grade differed significantly from road running. |

The study covers nine trained men and efforts of 6 minutes. Since then, others have compared the treadmill with running outdoors, without agreeing:

| Study | Comparison | Result |
|---|---|---|
| 2015, 13 runners | track and treadmill at 1%, 16 km/h | treadmill harder: runners used about 9% less oxygen on the track |
| 2019, review of 34 studies | outdoors and treadmill at 0% or 1% | no clear difference in oxygen at moderate effort |
| 2024, 14 runners | track and treadmill, 14 km/h | treadmill harder |
| 2026, 12 runners | track and treadmill at 1%, 8 to 15 km/h | treadmill easier: runners used about 3.6% more oxygen on the track |

These groups are small and often highly trained. The treadmill, the ground, the wind and the runner all change the result.

In practice: at an easy pace, run flat if you prefer. For a fast session that should feel like the road, 1% is still a reasonable choice, with no guarantee that the effort is the same. If you follow your heart rate, it already sets the effort, with or without a slope.

## Working out elevation gain

Elevation gain (m) = distance (m) × slope (%) ÷ 100

| Distance | 2% | 5% | 8% |
|---|---|---|---|
| 500 m | 10 m | 25 m | 40 m |
| 1 km | 20 m | 50 m | 80 m |
| 5 km | 100 m | 250 m | 400 m |

The treadmill does not really lift you: this is the climb that a road of the same slope would have. Garmin does not always add it to the activity.

Strictly speaking, slope is worked out from the horizontal distance, not the belt distance. At 10%, the difference is only about 0.5%: the formula is good enough.

## Running a real route

A **GPX** file holds the points of the route and, in most cases, their altitude. Without altitude, the slopes cannot be worked out. You then need to:

1. measure the distance between the points;
2. smooth the altitude, because it jumps from one point to the next;
3. work out the slope of each section;
4. limit the slopes to what the treadmill can do;
5. change the incline at the right moment.

Example: the **20 km of Brussels** is 20.4 km long with 160 m of climbing, and slopes from −6 to +4.8% once the altitude is smoothed.

Trotalink does this from a GPX or TCX file. See [the manual](site:manuel.html#parcours). In our test, each slope was reached to within about twenty metres.

## The treadmill's limits

- **Descents.** Many treadmills do not go below 0%. Descents then stay flat.
- **Steps.** The T900D we measured goes from 0 to 10%, in steps of 0.5%.
- **Slowness.** The deck takes several seconds to move. Small bumps disappear.
- **The total.** After smoothing and limiting the slopes, the climbing done on the treadmill is usually less than on the route.

> [!warn] Incline makes the effort much harder. Go up in small steps, keep the safety key clipped on and do not hang from the rails.

## Frequently asked questions

### Is incline walking useful?

It is a way to work harder without running. The effort rises quickly: start with a gentle slope and watch your [heart rate](art:cardio).

### Is a 10% incline the same as 10 degrees?

No. 10% means 10 m of climbing for every 100 m measured horizontally. That is about 5.7 degrees.

### Why does my watch show a different altitude?

Indoors, the watch does not know the slope. Some use a barometer, which cannot see the slope of a treadmill.

## Sources

- [Jones and Doust, 1996: 1% slope and the energy cost of running](https://pubmed.ncbi.nlm.nih.gov/8887211/)
- [Miller et al., 2019: review of 34 studies, treadmill and overground](https://pubmed.ncbi.nlm.nih.gov/30847825/)
- [Mooses et al., 2015: running on a track and on a treadmill at 1%](https://pmc.ncbi.nlm.nih.gov/articles/PMC4447762)
- [Nole et al., 2024: should a 1% slope be used?](https://ciss-journal.org/article/view/10904)
- [Shahidi et al., 2026: energy cost on a track and on a treadmill at 1%](https://journals.plos.org/plosone/article?id=10.1371%2Fjournal.pone.0355988)
- [Decathlon: T900D treadmill, incline up to 10% (in French)](https://support.decathlon.fr/t900d)
- Profile of the 20 km of Brussels and incline test: Trotalink calculations and measurements, December 2026
