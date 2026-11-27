# Device notes, 2026-11-26

Pascal's first free use of the demo on the OnePlus 6T (configuration **C**, Priel on VibeOS), built
from `986dd44` (P22 plus mouse drag-scroll, functionally `f239809`), preset 0. These are
impressions, not a review: P16 and P23 still need their scenes and their sign-off. Each line names
the phase that takes it up.

## Pascal's impressions

| Topic | Impression | Taken up by |
|---|---|---|
| Overall | The demo feels good; everything except scrolling feels smooth | — |
| Scrolling | Not smooth yet, "hakelig, ruckelig" | P31 |
| End of the list | Missing feedback when the end is reached: a stretch as on Android or a spring as on iOS | P31 (as evidence for a go), P32 rule 6 |
| Long List | All 1,000 messages are present | — |
| Row swipe left and right | Feels good; it is clear when an action triggers | P16 |
| Haptics | No vibration felt | P16 haptics retest, see below |
| Pull to refresh | Works; the steps could feel smoother | P23 |
| Fling speed (2026-11-27) | Scrolling could be a little faster, probably was so before too | P31 (as evidence for a go), P32 rule 3 |
| Haptics (2026-11-27) | Still no vibration; the global profile still read `silent` in dconf | P16 haptics retest |
| Haptics, Sound mode "Vibrate" (2026-11-27) | Vibration is felt | P16 haptics retest (the five feels) |
| Fling, again (2026-11-27) | "Zu träge": he wants to wind up a fling, and the list should keep going after release | decision 0007 (go), P32 rule 11 |

## What the device showed

**Haptics.** feedbackd 0.8.11 runs and owns `org.sigxcpu.Feedback`; the demo's calls reach it.
The global profile was `silent` (VibeOS Settings → Sound → Sound mode "Mute"). In feedbackd's
`default.json` the five UI events Priel sends vibrate only in `quiet` and `full`, so `silent`
mutes all of them. Not a Priel defect. The P16 retest runs with Sound mode "Vibrate". Priel does
not set the `important` hint to get past the profile; the missing touch-feedback level is
werkstatt upstream candidate P5.

**GPU clock while scrolling.** A 100 Hz sampler of `/sys/class/devfreq/5000000.gpu/cur_freq`
over about five minutes of use read the lowest step, 257 MHz, in 8,830 of 8,845 samples; the
other 15 read 520 MHz. `input-boost.service` is installed but disabled. That fits "scrolling
stutters, the rest is smooth": the long list is the heaviest frame in the demo. Whether the clock
or GTK's scrolling is the cause is exactly P31's 2×2; these notes decide nothing.

**Fling speed.** With Drag with Mouse off, touch scrolling is stock `GtkScrolledWindow`: kinetic
deceleration with `DECELERATION_FRICTION 4` (`gtkscrolledwindow.c:169`, GTK 4.24), which no public
API changes. Android's `OverScroller` spline starts faster and coasts further. Nothing in Priel
slowed it; a faster fling is P32 rule 3, so this impression waits for P31's measurement.

**Warnings.** `/tmp/priel-demo.log` held no warning or critical line. The negative-height GtkBox
warning seen earlier while the refresh gap closed did not recur, and a headless search through
presets 0–6, five pull traces and the refresh action did not reproduce it either.
