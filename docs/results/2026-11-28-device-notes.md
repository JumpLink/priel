# Device notes, 2026-11-28

Pascal's free use of the five programs on the OnePlus 6T (configuration **C**, Priel on VibeOS),
built from `b90e546`: the demo (preset 0, Scroll View on) and the prototypes of P52, P61, P62 and
P63, each started from the app grid. Impressions, not a review. Each line names the phase that
takes it up.

## Pascal's impressions

| Topic | Impression | Taken up by |
|---|---|---|
| Overall | The things he was asked to test feel good | — |
| Scrolling | Still "etwas hakelig", which Material apps on Android are not | P31 (stutter), P67 |
| Rows while scrolling | A row is shown as selected even when it was touched only to scroll | P67 |
| Refresh pull against the end's spring | The two behave too differently. Priel should set one best practice and not allow very different behaviour, so that there is one way to operate | P68, P69 |

## What the device and the source showed

**Three lists scroll with stock GTK.** Only the demo's message list and the text guard
prototype put their content in `PrielScrollView`. The pager prototype
(`demo/prototypes/view-pager-demo.c:63`) and the overscroll prototype
(`demo/prototypes/overscroll-demo.c:52`) use `GtkScrolledWindow`, and the demo's message page
(`demo/priel-demo-window.c:599`) an `AdwPreferencesPage`. The long press prototype does not scroll
(corrected by P67). Stock GTK marks the touched row and all its ancestors `:active`
at touch-down and keeps them so until the finger lifts (GTK `gtkmain.c:1447-1451`, `bc066de998`),
so a row lights up for the whole scroll. That is the "selected" row, and it is what
`scroll-view.md` § "Press feedback" already removes inside `PrielScrollView`. In the scroll view a
row still lights up when the finger rests 100 ms before it moves, as on Android (`TAP_TIMEOUT`).
Stock GTK also coasts with its own friction, so part of the "hakelig" impression may come from
these lists and not from the scroll view.

**GPU clock.** `simple_ondemand` on `/sys/class/devfreq/5000000.gpu`, steps 257 to 710 MHz, and
`input-boost.service` is still disabled. During a 6 s sample with the demo open the clock read
257 MHz in 593 of 600 samples. The finding of 2026-11-26 stands, and the stutter stays P31's 2×2.

**The two ends of one list differ.** At the top of a refreshable list the pull follows the finger
1:1 up to 72 px and then stops within a few pixels (`refresh-view.md:44`, overshoot multiplier
0.1). At the bottom the same list resists from the first pixel with the iOS band
(`scroll-view.md:67`, coefficient 0.55). Both return on the same navigation spring
(`refresh-view.md:266`, `scroll-view.md:282`), so the difference is the curve under the finger:
the top feels free and then hits a wall, the bottom feels elastic all the way.

**A replay on the device does not work.** `--replay` needs `bench/inject`, and the injector needs
the RemoteDesktop portal, which the phone's session does not offer ("no RemoteDesktop on this
display"). Measurements on the device need a finger, as `dev/device.md` already says.

**Corrected in P72.** It does work, under `dev/headless-run` on the phone: the private compositor
offers RemoteDesktop even though the person's own session does not. What blocked it was
`headless-run` finding no usable compositor there — the gnome-mobile `mutter` exits on a missing
plugin path, and `gnome-shell --headless` does the same job. The procedure is `dev/device.md`
§ 4a; the numbers it produced are in `docs/plan/v2/p72-scroll-stutter.md`. A finger is still the
verdict, but it is no longer the only instrument.
