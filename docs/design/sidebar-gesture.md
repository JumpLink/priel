# The sidebar gesture, specified

A swipe that opens and closes the sidebar of a collapsed `AdwOverlaySplitView`. P60 builds from
this file and chooses nothing. A gap here means stop and report.

Written 2026-12-09 by Fable (plan phase P59). Every value comes from
[adwaita-vocabulary.md](adwaita-vocabulary.md) unless another source is named. *Measured* means a
stock `AdwOverlaySplitView` under `dev/headless-run --size 360x740` with GTK 4.24.2 and libadwaita
1.10.0, touch replayed by `bench/inject`, the open fraction read every frame through
`adw_swipeable_get_progress`. Source lines are libadwaita's tag `1.10.0`; the split view's file
differs from `1.9.0` only in one style class (finding 6).

**Kind:** no Priel type. The phase file asks for `PrielSidebarGesture`. This spec rules that it is
not built, because libadwaita already has the gesture and because nothing outside the split view
can move its sidebar (findings 1 and 2). What Priel adds is one check in the swipe row, one
requirement in its documentation and a host app.

## The gesture in one paragraph

`AdwOverlaySplitView` has had `enable-show-gesture` and `enable-hide-gesture` since 1.4, both TRUE
by default (`adw-overlay-split-view.h:66-76`; `Adw-1.gir:27411-27437`, "Only touchscreen swipes
are supported"). A touch that starts in a 32 px strip along the sidebar's edge and moves inward
drags the sidebar out 1:1, the content dims with the open fraction, and the release settles open
or closed on the split view's own spring. A touch that starts on the open sidebar drags it back. A
tap on the dimmed content closes it. An app sets nothing to get this.

## Why there is no `PrielSidebarGesture`

| Shape | What it would need | Why it fails |
|---|---|---|
| a gesture object the app attaches | to write the open fraction | the only public setter is `show-sidebar`, a boolean (`adw-overlay-split-view.h:54-58`). The fraction is the private `show_progress`. `AdwSwipeable` reads it (`adw-swipeable.h:55-68`) and has no setter. A drag driven from outside would be a jump at the commit distance |
| the same object, feeding the split view's tracker | the tracker | it is created privately (`adw-overlay-split-view.c:1119-1126`) and not exposed. `adw_swipe_tracker_new` (`adw-swipe-tracker.h:26`) on the split view makes a second tracker that calls the same four callbacks only inside libadwaita |
| a wrapper widget that hosts the sidebar itself | a second split view: the overlay layout, the dimming, the focus handling, Escape, the breakpoint behaviour | it replaces the widget the brief says stays libadwaita's, and the app would have to move off `AdwOverlaySplitView` to use it |
| the stock gesture | nothing | it exists, it is public API, and it is on by default |

By the brief's own test, a Priel-driven drag is a no-go: the sidebar cannot be moved a fraction at
a time by anything but the split view. The block is still a go, because the split view moves it a
fraction at a time itself (*measured*, first row of the motion table), and that is the gesture the
brief asks for. Deprecated `AdwFlap` is the reference the brief names: its `swipe-to-open` and
`swipe-to-close` (`adw-flap.h:121-130`) are these two properties under their new names, and its
`adw_flap_get_reveal_progress` (`adw-flap.h:79`) was read-only too.

## Where it may appear

A collapsed overlay sidebar whose content is navigation: folders, accounts, sections. Not a
sidebar that holds an editor, a form or anything a sideways drag means something else on. Such a
sidebar sets `enable-hide-gesture` FALSE, and an app whose content needs the leading edge for
itself sets `enable-show-gesture` FALSE. The swipe row's documentation says this in one sentence
where it describes its edge strip.

**A toggle button is required** (defect D4 of [touch-arbitration.md](touch-arbitration.md)).
`AdwOverlaySplitView` brings none. On VibeOS a quick swipe from the edge is the system's back, so
the button is the only quick path there. The form: a `GtkToggleButton` with the icon
`sidebar-show-symbolic` at the start of the content's header bar, its `active` bound both ways to
`show-sidebar`, tooltip and accessible name "Toggle Sidebar", and F9 for the same action, which is
the key the HIG gives a pane's toggle (`adwaita-vocabulary.md`, "Chip and pane").

## Host app

**Messages** (`demo/apps/demo-messages.c`). It is the app of the suite whose rows carry a start
action and an end action, so it is the only one where the edge swipe, the row swipe and the back
swipe meet in one tree, which is what vectors V26 to V30 need. A sidebar of mail folders is
navigation in the plainest sense. Photos and Clock have no row actions; Settings has no folders.

| Part | Value |
|---|---|
| tree | `DemoMessages` (the `AdwNavigationPage`) › `AdwBreakpointBin` › `AdwOverlaySplitView` › content: the existing `AdwToolbarView`; sidebar: an `AdwToolbarView` with an `AdwHeaderBar` (both title-button properties FALSE, title "Messages") over a `GtkListBox.navigation-sidebar` |
| sidebar rows | "Inbox", "Unread", "Archived", single selection, "Inbox" selected at start. Inbox shows every conversation in the store, Unread those with the unread flag, Archived those archived since the app started. Activating a row filters the list and sets `show-sidebar` FALSE while collapsed |
| collapsed | TRUE by default with `show-sidebar` FALSE. One breakpoint on the bin, `min-width: 600sp`, sets `collapsed` FALSE. The bin gets the 360 × 200 minimum of the window, as `demo/apps/demo-adaptive-pane.c` does it |
| toggle | as "Where it may appear", packed at the start of the Messages header bar, after the back button the shell's navigation view puts there. Hidden while the selection mode's Cancel button shows |
| gesture properties | untouched, both TRUE |
| strings | "Toggle Sidebar" (de "Seitenleiste umschalten") and "Inbox" (de "Posteingang") are new. "Unread", "Archived" and "Messages" are in the catalogue |

The sidebar's rows hold no swipe bin and no context menu, so the list needs no `flush-rows`
(`swipe-bin.md`, "Hosting a bin in a row"); a sidebar row that gets one later follows that
section.

**The tree decides the edge.** The suite's shell pushes every app onto its home page, so the
Messages page can pop and the split view sits inside it. *Measured* with that tree: a touch from
(10,400) to (210,400) opens the sidebar and the page stays; a touch from (60,400) to (300,400)
pops the page. The split view is the deeper tracker, so the leading 32 px are the sidebar's and
the back swipe starts anywhere beyond them, as the stock navigation view allows, or at the back
button. A conversation is pushed onto the same navigation view and has no split view: there the
edge is the back swipe's (V28).

## Geometry

| What | Value | Source |
|---|---|---|
| sidebar width, collapsed | `CLAMP (window width, min, max)` with min 180 sp and max 280 sp: 280 px at 360 px, *measured* | `adw-overlay-split-view.c:442-466` |
| the extent of a drag | the sidebar's width: `adw_swipeable_get_distance` 280 at 360 px, 200 in a 200 px window, both *measured* | `:1207` |
| sidebar wider than the window | cannot happen above 180 sp of window, because the width is clamped to the window first. Below it the sidebar is 180 sp and the split view's minimum width is too (`:612-643`). A Priel app's window is at least 360 px | as above |
| show strip | 32 px along the sidebar's edge, full height: *measured* x 0, 32 × 740; in RTL x 328 | `ADW_SWIPE_BORDER`, `adw-swipe-tracker-private.h:17`; `:1262-1290` |
| hide area | the visible part of the sidebar, never under 32 px: *measured* 280 × 740 when open | `:1279-1282` |
| the sidebar's place at fraction f | shifted out of the window by `width − (int) (width × f)` px | `:657-704` |

## States

Each row has a reference in `tests/reftests/sidebar-gesture/`, written by `gen-ref.py` there from
stock widgets. `closed`, `open` and `docked` are a split view set through its public properties.
`half-open` cannot be, since the fraction has no setter: its reference composes the same picture
from a `GtkOverlay`, the pane and the three shadow nodes with libadwaita's values. *Measured*
against a real split view held by a finger at an offset of 140 px, 360 × 740: 11 pixels differ in
light and 37 in high-contrast dark, each by one level in one channel.

| State | Input | Shows |
|---|---|---|
| `closed` | collapsed, `show-sidebar` FALSE | the content alone. The sidebar is not drawn (`adw-overlay-split-view.c:743-760`) |
| `half-open` | collapsed, a finger holds the sidebar at an offset of 140 px of 280 | the sidebar's trailing 140 px at the leading edge; right of it the content under the dimming at opacity 0.5 and the 56 px edge shadow; a 1 px border at the edge under high contrast |
| `open` | collapsed, `show-sidebar` TRUE | the sidebar at its full 280 px over the content, the dimming at opacity 1, the shadow at its edge |
| `docked` | not collapsed, `show-sidebar` TRUE | the sidebar beside the content with the `sidebar-pane` colours and inner border. No dimming |

P60 renders each at 360 × 740 in light, dark, `hc`, `hc-dark` and RTL. In RTL everything mirrors:
the sidebar is at the right. The test side of `half-open` is a real split view with a touch held
through `bench/inject --hold` from (10,400) to (164.5,400), compared with a tolerance of one level
per channel; the other three compare without tolerance.

## CSS nodes and stylesheet

```
overlay-split-view
├── widget                        content; .content-pane when not collapsed
├── widget.overlay-pane           sidebar, collapsed; .sidebar-pane (and .end) when not
├── widget                        the shield: catches the tap on the dimmed content
├── dimming
├── shadow.left | .right
├── border
└── outline
```

No rule and no value of Priel's. All of it is libadwaita's:

- **The dim** is the node `overlay-split-view > dimming`, `background: var(--shade-color)`
  (`_drawing.scss:125-128`, applied at `widgets/_misc.scss:244-247`), at an opacity equal to the
  open fraction (`adw-overlay-split-view.c:692`, `adw-shadow-helper.c:249`). `--shade-color` is
  `RGB(0 0 6 / 7%)` in light and `/ 25%` in dark (`_colors.scss:79`, `:141`). It is not
  `--dim-opacity`. It covers the content from the sidebar's edge to the window's far edge.
- **The shadow** is `> shadow`, 56 px, two gradients of `--shade-color` (`_drawing.scss:113-123`,
  `:137-144`), fading out over the last 56 px before the sidebar is closed
  (`adw-shadow-helper.c:243-250`).
- **The border** is `> border`, 1 px of `$border_color`, only under `prefers-contrast: more`
  (`_drawing.scss:130-135`).
- **The sidebar** carries `overlay-pane` while collapsed: `--window-bg-color` and
  `--window-fg-color` (`widgets/_sidebars.scss:90-93`). Under libadwaita 1.9 the class is
  `background`, with the same two colours (finding 6). Priel names neither in a selector.

Priel touches none of these nodes and adds no second dim.

## Who takes the touch

Ruled in [touch-arbitration.md](touch-arbitration.md), point 5 and rows C1, C2 and C11 to C14, and
not ruled again here. What this file adds is the measurement and the answer to that file's
decision 15.

| Case | What happens | Held by |
|---|---|---|
| stock GNOME, Phosh | the strip is the split view's 32 px and nothing else | *measured* |
| VibeOS | the compositor owns 30 px at either edge. A quick swipe is its back and the app's touch is cancelled before the 16 px threshold, so the sidebar has not moved. A finger that rests first is handed over and opens the sidebar. The runtime signal is the `wl_touch.cancel`; nothing is detected and nothing is built in | P50, point 5 |
| a cancel after the claim | the tracker ends the swipe at `round (fraction)` with velocity 0 (`adw-overlay-split-view.c:1254-1258`): under half it closes, from half on it opens | source |
| a touch that starts outside the strip, sidebar closed | not the split view's. *Measured:* from (60,400) the sidebar stays closed and the content gets the touch | *measured* |
| a row with a start action under the strip, on a page that can pop | the row already leaves the leading 32 px to navigation (`in_back_strip`, `src/priel-swipe-bin.c:359-379`), and the split view inside the page claims them | V26 in the host |
| the same on a root page | **the split view's show strip is a second strip.** The row leaves the side whose swipe opens the sidebar for a touch that starts inside the strip. This settles decision 15 of P50 under rule 2 of decision 0001 | P60, below |
| sidebar open, touch on the sidebar | the split view drags it. A row in the sidebar with an action on that side is the deeper tracker and wins, as C8 | P50 |
| sidebar open, touch on the dimmed content | the shield takes it in the capture phase and closes the sidebar at the release (`:432-439`, `:1141-1146`). The sidebar does not follow that finger. *Measured:* a drag from (340,400) to (200,400) closes at its release and activates nothing under the dim | *measured*, V30 |

**The second strip, exactly.** When a finger lands on a `PrielSwipeBin`, next to `in_back_strip`:
take the nearest ancestor `AdwOverlaySplitView`. If it is collapsed, `enable-show-gesture` is
TRUE and `adw_swipeable_get_progress` is 0, ask `adw_swipeable_get_swipe_area` with `is_drag`
TRUE (`adw-swipeable.h:68`) and translate the touch into the split view's coordinates. Inside the
rectangle, the bin does not open the start side when `sidebar-position` is `GTK_PACK_START`, and
not the end side when it is `GTK_PACK_END`. The rectangle is already mirrored for RTL. A scroll
has no position and is never inside. Every call is public API of 1.4. The reason is P50's: the
sidebar is navigation, and under rule 2 navigation keeps a strip at the edge and the row keeps
everything else. Without the check the row, as the deeper tracker, takes the edge swipe on every
root page, and a list of rows with a start action leaves the sidebar with no touch path but its
button.

## Motion

Priel animates nothing. Every row is `AdwOverlaySplitView`'s, written down so that P60's tests
have numbers. The fraction is the open fraction, 0 closed and 1 open; the width is 280 px.

| Trigger | Property | From → to | Driver | Clamp | Reduced motion | Animations off |
|---|---|---|---|---|---|---|
| a finger moves, after the claim at 16 px | fraction; the dimming's opacity equals it | follows 1:1, 1/280 a px. *Measured:* 10.8 px a frame give 0.0386 a frame | `AdwSwipeTracker` | 0 below; above 1 the tracker's rubber band, and the sidebar widens with it (`:1121`, `:676-679`) | the finger still moves it | the same |
| release at or past half, slower than a flick | fraction | current → 1. *Measured:* released at 0.534, at 1 after 217 ms | spring (1, 0.5, 500) with the release velocity divided by the width (`:1165`, `:273-292`) | none; the spring is critically damped | the same spring. *Measured:* 0.676 → 1 in 216 ms, as without | jumps. *Measured:* 0.676 → 1 in one step |
| release short of half | fraction | current → 0. *Measured:* released at 0.486, at 0 after 250 ms | the same spring | clamped, because the target is under 0.5 (`:288-289`) | the same | jumps |
| a flick, 0.3 px/ms or faster towards open | fraction | current → 1 from any fraction. *Measured:* 60 px in 56 ms, released at 0.23, opens | the same spring, release velocity | none | the same | jumps |
| closing: a drag on the open sidebar | fraction | follows 1:1 from 1, then as the three rows above, mirrored. *Measured:* (250,400) → (40,400) in 300 ms closes | tracker, then the spring | clamped towards 0 | the same | jumps |
| a reversal | fraction | follows the finger back; the release decides by the velocity of its last 150 ms and by the fraction then. *Measured:* out to 0.81, back to 0.20, closes | tracker, then the spring | as the target's row | the same | jumps |
| the breakpoint uncollapses mid-drag | fraction, width | the drag goes on over the docked width of 180 px and settles open and docked. *Measured:* uncollapsed at 0.31, released at 0.88, `show-sidebar` TRUE | tracker, then the spring | none | the same | jumps |
| the breakpoint collapses mid-drag | fraction, width | the same, over the overlay width | tracker, then the spring | as the target's row | the same | jumps |
| a gesture property goes FALSE mid-drag | fraction | back to the state before the drag. *Measured:* at 0.31, at 0 after 250 ms | the same spring, velocity 0 | clamped towards 0 | the same | jumps |
| a second touch on a running settle | fraction | a finger that rests does nothing; *measured*, the settle ran to 1 under it. One that moves 16 px inside the hide area pauses the settle and drags from where the sidebar is (`:390-401`) | tracker | – | the same | no settle to catch |
| the toggle button, F9, Escape, a tap on the dim | fraction | 0 ↔ 1 | the same spring, velocity 0 (`:295-360`) | clamped towards 0 | the same | jumps |

- **The commit distance is half the sidebar's width,** 140 px of 280, or a flick. It is the
  tracker's rule, nearest snap point below 0.3 px/ms and direction of travel at or above it, with
  the snap points 0 and 1 (`:1215-1243`). The swipe row's max(72 px, 35 %) is not used: the split
  view's tracker is private and takes no other rule, and half the extent is what the back swipe
  and the carousel use.
- **The spring is not the navigation spring.** The brief assumes (1, 1, 1000). The split view uses
  (1, 0.5, 500), the carousel's. A gesture-driven and a button-driven open run the same animation
  object and differ only in the initial velocity, so they end identically.
- **Reduced motion changes nothing** here. libadwaita has no reduced form for this widget, and a
  sidebar that slides in from the edge it lives at is the motion that explains where it went.

## Docked, and the breakpoint

*Measured:* the stock hide gesture also works on a docked sidebar. A touch from (150,400) to
(20,400) on a 180 px docked sidebar closes it, and the 32 px strip opens it again. Only the drag
that would pull a fully open docked sidebar further is refused (`:376-378`). The brief expects
"nothing, asserted". This spec keeps the stock behaviour: every libadwaita app has it, the toggle
button brings the sidebar back, and a Priel app that behaved differently on a tablet would be the
odd one. An app that wants the brief's reading adds two setters to its breakpoint,
`enable-show-gesture` and `enable-hide-gesture` FALSE; the host app does not.

## Haptics

None. The owner of this touch is libadwaita's private tracker, which fires nothing and offers no
signal for a crossing. Priel could watch `adw_swipeable_get_progress` pass 0.5, but point 8 of
[touch-arbitration.md](touch-arbitration.md) lets only the owner fire, and the release decides by
velocity as well as by place, so a tick at half would announce a commit that a flick back undoes.
`PrielViewPager` has none for the same reason, and the stock back swipe has none.

## Pointer, wheel and touchpad

The pointer map of [touch-arbitration.md](touch-arbitration.md) holds; its two cells that waited
for this phase are filled as follows.

| Input | Moves the sidebar |
|---|---|
| two-finger scroll, sideways, anywhere | never. The swipe area for anything but a drag is empty (`:1270-1277`), so it neither opens nor closes |
| primary-button drag | never. *Measured:* a drag from (10,400) to (210,400) leaves it closed and clicks the content; from (250,400) to (40,400) leaves it open. The tracker's `allow-mouse-drag` is FALSE and the tracker is private, so there is no property to give |
| wheel, middle button | never |
| click on the dimmed content | closes, as a tap |

## Keys

| Key | Where | What happens |
|---|---|---|
| F9 | the host's window | toggles `show-sidebar`. The host's shortcut, not the split view's |
| Escape | sidebar open and collapsed | closes it (`:706-716`, `:1148-1154`). Stock |
| Space, Enter | the toggle button | toggles |

## API

Nothing new. An app attaches nothing, because the gesture is on.

| Member | Meaning |
|---|---|
| property `enable-show-gesture` on `AdwOverlaySplitView` | a swipe from the sidebar's edge opens it. Default TRUE, since 1.4 (`adw-overlay-split-view.h:66-70`). `AdwFlap:swipe-to-open` |
| property `enable-hide-gesture` | a swipe on the sidebar closes it. Default TRUE, since 1.4 (`.h:72-76`). `AdwFlap:swipe-to-close` |
| property `show-sidebar` | the state, notified when a gesture commits (`.h:54-58`) |
| functions `adw_swipeable_get_progress`, `_get_swipe_area` | the open fraction and the strip, read-only (`adw-swipeable.h:62`, `:68`). What Priel's row check and tests use |

Both properties exist at the floor, libadwaita 1.9. Nothing here needs a version guard.

## Strings

None in the library. The host's two are in "Host app".

## Accessibility

- **Nothing changes for a person with no touchscreen.** No pointer, touchpad or key path moves
  the sidebar by this gesture (*measured*, above), and the gesture adds no action: opening and
  closing are the toggle button, F9 and Escape, which exist without it.
- **Announcement.** None of Priel's. When the sidebar opens while collapsed and the focus was in
  the content, the split view moves the focus into the sidebar, to the widget that had it last or
  the first one, and back when it closes (`:320-347`); the content cannot take the focus while the
  sidebar covers it (`:330-331`). The focus move is what a screen reader reads, and it is the same
  for a gesture, the button and the key.
- **The toggle button** is required, named "Toggle Sidebar", and its pressed state is the
  sidebar's.
- **The shadow nodes** have the presentation role (`adw-shadow-helper.c:43-50`).
- **Large text.** The sidebar's 180 to 280 are `sp`: at 200 % in a 360 px window the sidebar is
  the window's full 360 px, and the commit distance is 180 px. The strip stays 32 px.
- **RTL.** With the sidebar at the start, the strip is at the right edge and a leftward swipe
  opens it. *Measured:* (350,400) → (150,400) opens; the LTR swipe from the left edge does
  nothing. `sidebar-position` `GTK_PACK_END` mirrors once more. VibeOS's strip is on both edges,
  so the rule of "Who takes the touch" holds unchanged on either.
- **High contrast.** The 1 px border at the sidebar's edge. Stock.
- **Reduced motion.** As the motion table: unchanged.

## Retirement

Already retired, before it was built. Candidate A7 asks libadwaita for `swipe-to-open` and
`swipe-to-close` on `AdwOverlaySplitView`; libadwaita has shipped them since 1.4 under the names
`enable-show-gesture` and `enable-hide-gesture`. The row was withdrawn in werkstatt's log on
2026-11-27 and this file is the measurement behind it. Priel has no type to delete and an app has
no attachment to remove: an app moving off `AdwFlap` renames two properties. What stays is the
swipe row's second strip, which is the row's own rule and uses only `AdwSwipeable`. It would go if
libadwaita arbitrated a descendant's tracker against the split view's strip itself, which is
candidate A3's question for the back swipe, asked of the sidebar.

## Findings

1. **The brief's premise is false.** The gesture exists (`adw-overlay-split-view.h:66-76`). The
   header has twelve setters, not 25, and two of them are the gesture. P50's finding 4 said so;
   this phase measured it.
2. **The open fraction has no public setter.** Only the split view's own tracker moves the
   sidebar by a fraction. A gesture of Priel's would be a jump.
3. **The spring is (1, 0.5, 500),** not the navigation spring, and closing is clamped while
   opening is not.
4. **The gesture is touch only, in both directions,** and no property opens it to a mouse or a
   touchpad. The pointer map's "if P59 gives the gesture the property" has no property to give.
5. **A docked sidebar can be swiped away.** See "Docked, and the breakpoint".
6. **The collapsed sidebar's class changed.** `background` up to 1.9, `overlay-pane` from 1.10
   (`adw-overlay-split-view.c:729` in both tags). Both paint the window colours. The `half-open`
   reference carries both classes, so it renders the same under either.
7. **A drag on the dimmed content closes at the release,** not under the finger: the shield's
   click takes it. Only a drag that starts on the sidebar is followed.
8. **A resting second finger does not stop a settle.** The tracker pauses the animation only when
   it claims, 16 px later.
9. **Inside a page that can pop, the split view outranks the back swipe in its strip.** In the
   suite the leading 32 px of Messages open the sidebar and do not go home. See "Host app".
10. **The fraction 0.5 is not always 140 px.** The offset is `(int) (width × fraction)`, and a
    held finger at exactly half measured 139 px in some runs. The `half-open` test therefore holds
    the finger half a pixel further, at 140.5 of 280.

No value was added: nothing in `src/stylesheet/tokens.css`, no preset field, no row in the
vocabulary's "Additions". The row check reads the strip from the split view and does not use
`edge_strip_px`. The measurements are recorded in `adwaita-vocabulary.md`, "Shell, window and
pages".

## Follow-ups for other phases

- **P60** becomes smaller and has no `src/priel-sidebar-gesture.*`, no private seam, no
  `EbbSwipeTracker` and no prototype. It owes: the second strip in `src/priel-swipe-bin.c` with
  one sentence in `swipe-bin.md`, "Against the back swipe"; the host app as specified, with its
  two strings in both catalogues and the paragraph in `demo.md`; `tests/sidebar-gesture.c`, a
  `display` test that replays V26 to V30 and the measured rows of the motion table against a
  stock split view and reads `adw_swipeable_get_progress`; a unit test of the second strip in
  LTR, RTL and with `sidebar-position` at the end, on a root page; the four reference
  comparisons; an accessibility test that the toggle button has its name and state and that a
  pointer drag and a two-finger scroll leave the sidebar where it is.
- **P50's file** gets its two waiting cells from "Pointer, wheel and touchpad" and decision 15's
  answer, in P60's commit.
- **P66, on the device.** Finding 9, whether the edge of Messages should open the sidebar or go
  home; finding 5 on a tablet; whether the missing haptic is missed.
- **werkstatt's log.** Row A7 keeps "withdrawn" and gains the measurement. No V row.

## Decisions for sign-off

1. **No `PrielSidebarGesture`; the stock gesture is the block.** Recommended, findings 1 and 2.
   The alternative is a wrapper widget that re-implements the overlay sidebar.
2. **The row leaves the split view's show strip,** on the side whose swipe opens the sidebar.
   Recommended: it is rule 2's own reasoning applied to the second navigation gesture. The
   alternative leaves the edge to the row and opens the sidebar only off rows with a start action.
3. **The strip is libadwaita's 32 px, read from the split view.** Recommended. The alternative is
   `edge_strip_px`, the same number today and a second source tomorrow.
4. **The commit distance is half the width, or a flick.** Recommended, because nothing else can
   be had without a private tracker. The alternative is finding 1's wrapper.
5. **Docked, the stock gesture stays on.** Recommended. The alternative is the brief's: two more
   breakpoint setters turn it off while docked.
6. **No haptics.** Recommended. The alternative is a `commit` when `show-sidebar` notifies during
   a touch, which is the only moment that cannot lie, and which a button press would have to be
   told apart from.
7. **No pointer or touchpad path.** Not a choice: finding 4.
8. **A toggle button and F9 are required of every app.** Recommended, defect D4.
9. **Messages hosts it, with the split view inside its page.** Recommended. The alternative is
   Settings with sections, which has no row actions and would leave V26 and V27 without a host.
10. **In the suite the edge of Messages opens the sidebar.** Recommended, as the tree gives it.
    The alternative sets `enable-show-gesture` FALSE while the page can pop, which gives the edge
    back to the back swipe and leaves the sidebar to its button.
11. **The `half-open` reference is composed by hand,** with a tolerance of one level. Recommended.
    The alternative is no picture for that row, as the adaptive pane's dialog rows.

## What libadwaita would have to accept

Nothing for the gesture: it is theirs. Three smaller things would help an app and are not asked
for here: a public open fraction on the split view, so a test or a companion animation can set
it; a way to let a mouse drag the sidebar, as `AdwNavigationView` and `AdwCarousel` allow; and a
documented answer to a descendant's swipe that starts in the show strip.

Signed off: 2026-12-09 (orchestrating session, by delegation per 0008: all eleven as recommended; no Priel type is built, P60 shrinks to the row's second strip, the host app and the tests; the edge of Messages and the docked swipe go to the device review)
