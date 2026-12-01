# `PrielViewPager`, specified

The spec for turning the pages of an `AdwViewStack` with a sideways drag while the view switcher's
indicator follows the finger. P52 builds the widget from it and chooses nothing: no distance, no
transition, no string. A gap here means stop and report.

Written 2026-11-28 by `paid-opus` with Fable (plan phase P51). Values come from
[adwaita-vocabulary.md](adwaita-vocabulary.md), § "Paging and view switchers". Who gets a touch
comes from [touch-arbitration.md](touch-arbitration.md) (P50, signed 2026-11-27), which this file
cites and does not restate. Numbers marked *measured* come from the references below and from
prototypes built on stock widgets, run under `dev/headless-run` at 360 px wide on 2026-11-27 and
2026-11-28 with libadwaita 1.10.0 and GTK 4.24.1. Source lines are libadwaita `42f647ff`. No
widget exists yet, so nothing here was measured on one.

## The widget in one paragraph

There are two widgets. `PrielViewPager` holds the app's `AdwViewStack`. A finger that moves
sideways slides the visible page 1:1 and brings its neighbour in beside it, edge to edge. A
release past the commit distance, or a flick, lets the navigation spring carry the neighbour in.
Any other release springs back. The stack learns of the new page when the movement has ended, not
before. `PrielViewSwitcherBin` goes around a stock `AdwViewSwitcher` or `AdwViewSwitcherBar`. For
as long as a page is moving it draws the selection's background itself, between the two buttons,
at the fraction the pager has reached. At rest both widgets draw nothing, and the picture is
stock to the pixel. The switcher's buttons are untouched, so they stay the pointer and keyboard
path. At its first and last page the pager does not move and leaves the touch to whoever is above
it.

## Wrap, compose or carry

The pager wraps a stock `AdwViewStack` and moves the pages itself. It does not host an
`AdwCarousel`.

| Behaviour | Who does it | Mechanism |
|---|---|---|
| Pages with title, icon, badge, `visible`, and the selection model | stock | the app's `AdwViewStack`, untouched. The pager never adds, removes or reorders a page |
| Which page is visible | stock | `adw_view_stack_set_visible_child` (`adw-view-stack.h:129`), called by the switcher, by the app, or by the pager at the end of a slide |
| The switcher's buttons: click, focus, mnemonic, the `tab` role and the `selected` state | stock | `AdwViewSwitcher` and `AdwViewSwitcherBar`, which read `adw_view_stack_get_pages` (`.h:166`) |
| The selection's background at rest, hovered and pressed | stock | the flat button's `:checked` |
| A page change without a gesture | stock | the stack's own, with its crossfade if the app turned `enable-transitions` on |
| Focus that moves into the new page | stock | `set_visible_child` (`adw-view-stack.c:1022-1031`) |
| The sideways drag: claim, offset, decision | **pager** | an `EbbSwipeTracker` with `priel_adwaita_preset ()` |
| Two pages side by side | **pager** | `gtk_widget_set_child_visible` on the neighbour, `gtk_widget_size_allocate` beside the visible child, `gtk_widget_snapshot_child`, and the stack allocated with a translation, see "Geometry" |
| The settle | **pager** | `AdwSpringAnimation` with the navigation spring |
| The selection's background while a page moves | **bin** | a private node under the switcher, see "The indicator" |
| The page before and the page after by key | **pager** | two widget actions and two bindings, see "Pointer, touchpad and keyboard" |

What hosting an `AdwCarousel` beside the stack cannot reach:

1. **One list of pages.** A carousel holds widgets (`adw_carousel_append`, `adw-carousel.h:33`),
   and a widget has one parent. The page widgets would move into the carousel, and the stack
   would keep page objects around placeholders. The app would then hold two lists that must
   agree on every add, every remove and every change of `visible`, and
   `adw_view_stack_get_visible_child` would hand it a placeholder.
2. **One mapped page.** A carousel never calls `gtk_widget_set_child_visible`, so every page of
   the app stays mapped and allocated the whole time. A stack maps one. An app that fills a page
   when it maps would fill all of them at start.
3. **Priel's release rule.** A carousel settles on the closest snap point, half a page without a
   flick, and its tracker is private. The commit distance and `ebb_settle_direction` cannot be
   put into it, so a row and a page would arm at different distances.
4. **The page's own `visible`.** A carousel skips a child whose widget is hidden
   (`adw-carousel.c:706`, `:813`). `AdwViewStackPage:visible` is a property of the page object,
   which the pager would have to copy onto the widget and keep copied.
5. **Keys.** A carousel binds the plain arrow keys, Page Up, Page Down, Home and End
   (`adw-carousel.c:1167-1188`). A view stack binds none, and a top-level view must not turn on
   an arrow key that a list did not use.

**Finding (re-implementation).** A page that slides in beside another exists in `AdwCarousel`,
and the pager writes it again: two allocations, one translation, one spring. The reason is that
`AdwViewStack` "doesn't provide a way to transition" between its pages (`adw-view-stack.c:30`),
that neither it nor `GtkStack` has a public transition position (`gtkstack.h:161-171`), and that
the one stock widget with a position cannot hold a stack's pages. The stack, the page objects,
the switcher and its buttons are not written again.

**Finding (another widget's child).** The neighbour is a child of the stack, and the pager shows,
allocates and draws it. Every call is public: `gtk_widget_set_child_visible`
(`gtkwidget.h:469`), `gtk_widget_size_allocate`, and `gtk_widget_snapshot_child (stack,
neighbour, snapshot)` (`gtkwidget.h:914`) from the pager's own snapshot. *Measured:* no warning,
the page maps, picking hits the right page, and the stack is consistent afterwards. The stack
promises none of it. P52's tests are the guard, and its report for A8 asks for the public
transition position that would make it unnecessary.

## The pages

| Decision | Value | Reason |
|---|---|---|
| A page counts | when `adw_view_stack_page_get_visible` (`adw-view-stack.h:70`) is TRUE and its child widget is visible | The stack's own rule (`adw-view-stack.c:1067`). One rule for the stack, the switcher and the pager |
| Neighbours | the nearest counting page before and after the visible one, in the order of `adw_view_stack_get_pages`. The last page has no page after it, there is no wrap | The switcher shows that order. A carousel does not wrap either |
| A hidden page | skipped. The drag brings in the next counting page behind it, state `skipping` | The switcher has no button for a hidden page, so to the person it is not there. A dead end would cut off every page behind it |
| Pages mapped | at rest one, the stack's visible child. During a swipe or a settle two, that page and one neighbour. Never three: when the offset changes sign, the pager hides one neighbour and shows the other, M3 | A stack maps one page and apps rely on it. Two is all a drag can show |
| When the neighbour maps | at the claim, M1. A touch that scrolls the page or taps a row maps nothing | A page that loads when it maps must not load for a touch that was never a swipe |
| A page added during a swipe | nothing changes for this touch. The stack only appends (`adw_view_stack_add*`, `.h:96-108`), so the new page is never between the two that show. It can be the neighbour from the next change of sign on | No insert and no reorder exist |
| The neighbour hidden or removed during a swipe or a settle | the cancel, M10. The strip it filled is empty on the way back | `touch-arbitration.md` § 7: a page half turned travels back. Nothing else is left to show there |
| The visible page hidden or removed, or changed by anyone but the pager, during a swipe or a settle | the drop, M12 | The page the touch began with is gone, so there is no way back to travel |
| Any other page hidden, shown or removed | nothing | It is not on screen. The pager looks for a neighbour when it needs one |
| Fewer than two counting pages, or no visible child | no direction is enabled and the pager claims nothing | Removing the visible page leaves the stack with none (`stack_remove`, `adw-view-stack.c:1184-1225`) |

## The indicator

`AdwViewSwitcher`'s whole API is `new`, `policy` and `stack` (`adw-view-switcher.h:33-44`). It has
no fraction, no indicator and no accessor for its buttons. It draws the selection as the
`:checked` background of a private flat toggle button, and nothing in it slides, in C or in CSS.
So no public call can put the stock selection between two buttons.

Priel ships no switcher of its own. A second switcher would copy the buttons, the badges,
`needs-attention`, the narrow and wide policies, the mnemonics and the roles, and would then
trail every change libadwaita makes to them. `PrielViewSwitcherBin` goes around the stock one
instead and draws one rectangle under it.

1. **Finding the switcher.** The bin's child is an `AdwViewSwitcher`, an `AdwViewSwitcherBar`, or
   any widget that holds one. When a slide begins, the bin takes the first `AdwViewSwitcher`
   among its child and the child's descendants, depth first. It uses that switcher only if it is
   mapped and `adw_view_switcher_get_stack` (`adw-view-switcher.h:42`) returns the pager's stack.
2. **Buttons and pages.** The switcher's children are its buttons, one per page in the model's
   order (`adw-view-switcher.c:231`). The bin pairs the visible buttons with the counting pages,
   in order. A counting page without a title and an icon has no visible button (`:178`). If the
   two counts differ, the bin stays out of this slide and the switcher behaves as stock: the
   selection changes when the stack turns.
3. **Where a button is.** `gtk_widget_compute_bounds (button, bin, &bounds)`
   (`gtkwidget.h:489`), read each time the bin allocates the indicator, so a resize during a
   slide is followed.
4. **Where the indicator is.** Between the bounds of the start page's button and those of the
   neighbour's button: x, y, width and height each interpolated linearly by the pager's fraction
   and rounded to whole pixels. *Measured* at 360 in an `AdwViewSwitcherBar`: buttons of 100 × 40
   at x 27, 130 and 233, so at a third of the way from the first page to the second the
   indicator is at x 61.
5. **Drawing it.** While the bin has the class `sliding`, the stylesheet takes the stock
   `:checked` background and its high-contrast ring off the buttons and sets `transition: none`
   on them. The bin allocates a private node at the indicator's bounds and draws it before its
   child, so the buttons' icons and labels lie on top of it. *Measured:* with the node at a
   button's bounds the picture is the stock one pixel for pixel, in light, dark, high contrast
   and RTL.

When each class goes on and off, for a commit and a cancel alike:

| Moment | The bin | Why |
|---|---|---|
| a swipe is claimed, M1, or a settle is caught, M9 | adds `sliding`, and removes `landed` if it is still there | The offset is 0 at a claim, so the indicator is on the start page's button and no pixel changes |
| the pager comes to rest: M7, M8, M11, M12 | in the handler that ends the slide, after the pager has turned the stack: removes `sliding`, adds `landed`, and stops drawing the indicator | `landed` keeps `transition: none` and nothing else. The stock background of the selected button is then at full strength in the next painted frame. Without it the background fades in over 200 ms, *measured* about 12 frames |
| the first `after-paint` of the bin's frame clock after that | removes `landed` | From the next frame on, hover and press animate as stock |

For a spring the handler that ends the slide is the animation's `done`, which runs in the update
phase of a frame (`adw-animation.c:180-198`). The swap is made there and never from an idle,
which was *measured* one frame late. On a cancel the selected button is the start page's, which
the model never stopped selecting, and the two steps are the same.

The bin hands the selection back because it cannot draw the resting states. The stock selected
button is 13 % of `currentColor` under a pointer and 19 % pressed. A 10 % rectangle under a 7 %
hover is neither.

Notes:

- The bin adds no controller and takes no focus. A click on a button during a slide works as
  stock: the stack turns, and the pager drops the slide, M12. A click on the start page's own
  button changes nothing in the model, so the settle goes on.
- While `sliding`, the selected button has no background of its own, so a pointer over it shows
  no hover and no press until the slide has ended. The other buttons show theirs without the
  200 ms transition.
- Any number of bins may name one pager. A window that shows a bar at the bottom when narrow and
  a switcher in its header bar when wide wraps both. A bin whose switcher is not mapped does
  nothing.
- A bin without a pager, or whose pager has no stack, is a plain bin.
- The pager works without any bin. A stock switcher that reads the same stack then changes its
  selection at M7, and so do `AdwInlineViewSwitcher` and `AdwViewSwitcherSidebar`, in which the
  bin finds no `AdwViewSwitcher`.

**Finding (the switcher's children).** The bin walks a stock widget's children to find the
switcher inside a bar and the buttons inside the switcher. The walk is public API, the tree it
reads is not a promise. P52 asserts the pairing in a test, and rule 2 above is the fallback when
it fails: stock behaviour, never a wrong rectangle.

## Geometry

| Decision | Value | Reason |
|---|---|---|
| What moves | the stack, which the pager allocates with a horizontal translation (`gtk_widget_allocate`, `gtkwidget.h:301`), and one neighbour, allocated one page width beside the visible child in the stack's coordinates. The pager's own size and place never change | Only a transform leaves the pages' layout alone, so nothing in a page is measured again while a finger moves it |
| Offset | whole pixels, positive towards the page after. From minus the pager's width to plus the pager's width, and held at 0 on a side that has no counting page | The content follows 1:1 with no resistance. One page to either side is as far as a stock tracker without long swipes goes (`get_bounds`, `adw-swipe-tracker.c:250-269`) |
| Where the pages are | the visible child at `−offset` from the pager's start edge, the page after at `width − offset`, the page before at `−width − offset` | In RTL the start edge is the right one and everything mirrors |
| Page size | every page is allocated the pager's full size | As the stack allocates its visible child (`adw-view-stack.c:1255-1287`) |
| Gap between pages | 0. The pages touch edge to edge | `AdwCarousel:spacing` defaults to 0 (`adw-carousel.c:1062`) |
| Dimming, shadow | none | A carousel draws neither. `AdwNavigationView` draws a shadow (`adw-navigation-view.c:1730`) because its pages overlap, and these do not |
| Background | none of the pager's own | Each page brings its own, or the window's shows through both |
| Fraction | the offset's absolute value divided by the pager's width, 0 to 1 | What the bin reads for the indicator |
| Request | the stack's, on both axes | A pager measures like the stack it holds. The stack is homogeneous by default (`adw-view-stack.c:1651-1652`), so a neighbour does not change it |
| Clip | `gtk_widget_set_overflow (pager, GTK_OVERFLOW_HIDDEN)` (`gtkwidget.h:531`), set once at construction | The neighbour and the departing page must not draw over what is beside the pager |
| Tracker extent | the pager's width, set at every allocation | It turns touchpad scroll units into pixels |

## States

Every row has a reference built from stock widgets in `tests/reftests/view-pager/`, written by
`gen-ref.py` in that directory. P52 puts the two widgets into each state through the seam, renders
at 360 × 240 and compares, in light, dark, `hc`, `hc-dark` and RTL. The pages are Recents,
Contacts and Keypad, each a `title-2` label at the start edge, 12 px in. Unless a row says
otherwise the switcher is an `AdwViewSwitcherBar`, the bottom bar of an `AdwToolbarView`. An
offset is in pixels, positive towards the page after.

| State | Seam input | Shows |
|---|---|---|
| `rest` | first page, offset 0 | the first page above a stock bar with the first button selected. Neither widget draws anything |
| `dragging` | first page, offset 120 | the first page 120 px out over the start edge, the second page in the 120 px at the end. The indicator at x 61, a third of the way from the first button at 27 to the second at 130 |
| `dragging-previous` | second page, offset −120 | the second page 120 px out over the end edge, the first page in the 120 px at the start. The indicator at x 96, a third of the way from 130 back to 27 |
| `landed` | first page, a settle to the second run to its end, the frame M7 leaves | the second page at rest above a stock bar with the second button selected at full strength. The bin has `landed` and draws nothing |
| `skipping` | as `dragging`, the second page hidden | the third page in the 120 px at the end. Two buttons, at x 79 and 182, and the indicator at x 113. The x values are for LTR. The stock bar is not an exact mirror at 360 px, so in RTL the indicator follows the bar's own button positions, and the reference's margin is 112 px, not the mirror of 113 |
| `header-dragging` | as `dragging`, the switcher a wide `AdwViewSwitcher` in the header bar's title, no bar | the pages as in `dragging` below the header bar. The indicator is 114 × 34 at x 39 in the bin, a third of the way from the first button at 0 to the second at 117 |
| `bare-dragging` | as `dragging`, no switcher anywhere | the two pages and nothing else |

Notes on the references:

- The pager is a `GtkBox` with the class `pager` and `overflow: hidden`. It holds a homogeneous
  box `pages` with one label for each page that shows. A reference cannot transform a widget, so
  it shifts that box with negative margins, per direction of text. The pixels are the same.
- The bin is a `GtkOverlay` with the class `bin`. Its child is a box that holds the `indicator`
  box. The stock switcher or bar is the overlay child, with `measure` set, so the overlay takes
  the bar's size and the indicator lies under the buttons.
- The reference CSS holds the stylesheet below with `.bin` in place of
  `view-switcher-bin.sliding`, and the place of the indicator and the margins of the pages for
  its state.
- A second `AdwViewStack`, `model`, with three empty pages feeds the switcher its titles and
  icons. In the widget one stack does both jobs.
- `rest` and `landed` are stock and have no bin, because a bin that is not `sliding` draws
  nothing. No pixel tells `landed` from a rest on the second page. P52 reaches it by letting a
  settle run to its end and comparing the first frame painted after M7, which is the frame a
  fading background would spoil.
- P52's test files keep each reference's page labels and replace the boxes by the two widgets.

## CSS nodes and stylesheet

```
view-pager
╰── stack                            the app's AdwViewStack
    ├── <page>                       the visible child
    ╰── <page>                       the neighbour, child-visible from M1 to M7 or M8

view-switcher-bin[.sliding|.landed]
├── widget.indicator                 child-visible only while .sliding
╰── <child>                          the app's widget, a viewswitcher or one that holds it
```

The indicator node is a private widget without a minimum size. The bin allocates it the bounds
from "The indicator" and draws it first. No rule names `view-pager`: the pager has no look.

`src/stylesheet/view-pager.css`:

```css
view-switcher-bin.sliding viewswitcher > button.toggle,
view-switcher-bin.landed viewswitcher > button.toggle { transition: none; }

view-switcher-bin.sliding viewswitcher > button.toggle:checked {
  background: transparent;
  box-shadow: none;
}

view-switcher-bin > .indicator {
  background: color-mix(in srgb, currentColor 10%, transparent);
  border-radius: 9px;
}

@media (prefers-contrast: more) {
  view-switcher-bin > .indicator {
    box-shadow: inset 0 0 0 1px color-mix(in srgb, currentColor var(--border-opacity), transparent);
  }
}
```

| Value | Source |
|---|---|
| 10 % of `currentColor` | the flat button's `:checked`, `$selected_color` (`_colors.scss:268-272`, `_buttons.scss:250-262`) |
| 9 px | `$button_radius` (`_common.scss:8`) |
| the 1 px ring at `--border-opacity` | `$border_color` on `:checked` under `prefers-contrast: more` (`_buttons.scss:241-247`, `_colors.scss:263`) |
| `currentColor` | the node inherits `color` through the bin from the header bar or action bar, as the buttons do |
| no transition | the indicator's place is set by the finger or the spring. The buttons' 200 ms `$button_transition` would otherwise fade the background that the bin takes off and hands back |

The first three are SCSS values and not CSS variables, so the stylesheet has to repeat them. P52
compares a bin that is `sliding` at offset 0 against `rest`. If libadwaita changes one of them,
that test fails.

Both widgets load the file with `priel_stylesheet_add (display, "view-pager")`, as
`PrielSwipeBin` loads its own (`src/priel-swipe-bin.c:1037`), and `src/priel.gresource.xml` lists
it.

## The gesture

Who gets a touch is P50's. This table says what the pager does with the touches it gets. The
offset and the velocity in it are the pager's, positive towards the page after, which is the
tracker's value with the sign turned.

| Decision | Value | Reason |
|---|---|---|
| Devices | touchscreen and touchpad. By default a mouse drag moves nothing: `ebb_swipe_tracker_set_mouse_enabled (tracker, allow_mouse_drag)` with `allow-mouse-drag` FALSE | The property and the default of `PrielSwipeBin`, which mirror `AdwSwipeTracker:allow-mouse-drag` (`adw-swipe-tracker.c:1243`). A mouse drag on a page selects text or drags a row |
| Tracker | one `EbbSwipeTracker` on the pager, horizontal, in the bubble phase, with `priel_adwaita_preset ()` exactly as it is. Extent the pager's width, reversed when the pager's direction is RTL | The tracker of the swipe row, so one horizontal drag means one thing. The rank is `touch-arbitration.md` § "The rule", place 6 |
| When the directions are set | when a finger lands and when a touchpad scroll begins, by the two capture-phase probes `PrielSwipeBin` adds before its tracker (`src/priel-swipe-bin.c:1042-1052`) | The answer must be there before the tracker can claim, and it differs from one touch to the next |
| A direction is enabled when | `enabled` is TRUE, the pager is mapped, and a counting page lies that way from the page the pager would return to: `EBB_SWIPE_NEGATIVE` for the page after, `EBB_SWIPE_POSITIVE` for the page before. While a settle runs, the direction that leads back to that page is enabled as well, M9 | `touch-arbitration.md` § 2: the pager claims only where it has a page. A disabled direction denies the sequence, and the back swipe or a sidebar above gets it (C11) |
| Claim | the tracker's own. Touch: 16 px of travel, at least as much sideways as up or down, in an enabled direction. Touchpad: the first scroll event at least 1.2 times as horizontal as vertical | `touch-arbitration.md` § 1. The pager never revises a claim |
| Claim travel | swallowed. The offset counts from where the finger was at the claim: the first `update` after `begin` sets the origin. A touchpad has nothing to swallow | As `PrielSwipeBin` (`src/priel-swipe-bin.c:802-804`) and `AdwSwipeTracker` (`adw-swipe-tracker.c:743`). Without it the page would jump 16 px at the claim |
| Offset | the travel since the origin, added to the offset the pager had at the claim, clamped as "Geometry" says and rounded to whole pixels | The offset at the claim is 0, or where a caught settle stood, M9 |
| Both sides in one touch | yes. A finger that comes back past the origin brings in the other neighbour, M3 | A stock tracker lets a carousel do it. A row holds one side per touch because its other side is another action. A page's other side is only the page before |
| Ends | no overshoot and no rubber band. Towards a side without a counting page the offset stays 0 | Decision 16 of `touch-arbitration.md`. A stock carousel has none either: the tracker's overshoot is off by default (`adw-swipe-tracker.c:1268-1269`, `:1280-1281`) |
| Decision at release | `ebb_settle_direction (offset, velocity, width, device, preset)`: 1 is the page after, −1 the page before, 0 the page the touch began with. An answer that names a side without a counting page counts as 0 | The paging variant of the decision, see "The commit distance" |
| Touchpad release | the tracker's `end` at `scroll-end`, decided the same way with the velocity in scroll units | One decision for both devices |
| Haptics | none | Nothing in the pager shows an armed state for a tick to confirm, and no stock page change has one. `touch-arbitration.md` § 8 lists the events by crossing and gives the pager none of its own |

## Motion

The animated value of every settle is the progress, `offset / width`, from −1 to 1, as
`PrielSwipeBin` animates its own (`swipe-bin.md` § "Motion"). Every settle is an
`AdwSpringAnimation` with the navigation spring (damping 1, mass 1, stiffness 1000), epsilon at
its default, **clamp TRUE**: past the page it lands on there is no third page to show, and past
rest an overshoot would bring in the wrong neighbour for a few frames. The initial velocity is the
release velocity towards the page after, divided by the width for a touch and by the preset's
touchpad base distance for a touchpad.

*Measured*, `adw_spring_animation_get_estimated_duration`, clamped, width 360. Back to the start
page: 189 ms from 20 px, 255 ms from 126 px, 268 ms from 180 px, 292 ms from 359 px. On to the
neighbour: 290 ms from 20 px at 300 px/s, 277 ms from 126 px at rest, 273 ms from 126 px at
1000 px/s, 284 ms from 20 px at 2000 px/s, 189 ms from 340 px at rest. Through rest to the page on
the other side: 294 ms from 20 px at −300 px/s, 304 ms from 200 px at −2000 px/s. No page change
takes longer than a third of a second.

"Reduced" is `gtk-interface-reduced-motion`, which the pager reads from `GtkSettings` itself. "Off"
is `gtk-enable-animations` FALSE. The start page is the stack's visible child, which does not
change before M7.

| # | Trigger | Changes | Indicator | From, to | Driver | Reduced | Off |
|---|---|---|---|---|---|---|---|
| M1 | a touch or a touchpad scroll is claimed at rest | the neighbour on the side of the claim becomes child-visible, is measured and is allocated beside the start page. The offset is 0 | the bin adds `sliding` and draws the indicator at the bounds of the start page's button. No pixel changes | | none | same | same |
| M2 | the finger moves during a claimed swipe | the offset | its bounds follow the fraction, every event | to the clamped travel, see "The gesture" | the finger | same | same |
| M3 | the offset changes sign, under the finger or during M6 | at offset 0 and within one frame the neighbour that showed becomes child-visible FALSE and the one on the other side child-visible TRUE. With no counting page on the other side nothing changes and the offset holds at 0 | passes over the start page's button and goes on towards the other neighbour's | | none | same | same |
| M4 | release, and `ebb_settle_direction` names the neighbour that shows | the progress runs to that neighbour | follows to the neighbour's button | current to 1 or −1 | spring, release velocity | same | jumps |
| M5 | release, and the answer is 0 | the progress runs back | follows back to the start page's button | current to 0 | spring, release velocity | same | jumps |
| M6 | release, and the answer names the page on the other side | the progress runs through 0 to the other end. M3 happens on the way | follows back over the start page's button and on to the other neighbour's | current to −1 or 1 | one spring, release velocity | same | jumps |
| M7 | M4 or M6 has ended | the landing, see below: the pager turns the stack to the neighbour, sets the offset to 0 and announces the page | the bin removes `sliding`, adds `landed` and stops drawing. At the first `after-paint` it removes `landed` | | none | same | same |
| M8 | M5 or M10 has ended | the neighbour becomes child-visible FALSE. The pager is at rest. The stack never changed, and nothing is announced | as M7 | | none | same | same |
| M9 | a second touch or scroll claims while M4, M5, M6 or M10 runs | the spring stops where it is and is dropped. The swipe goes on from the current offset, towards either side. The start page is still the one the first touch began with | stays where it is and follows the finger | | the finger | same | cannot happen, a settle takes no time |
| M10 | the cancel. During a claimed swipe: a touch cancel, `enabled` set to FALSE, the pager's direction of text changed. During a swipe or a settle: the neighbour hidden or removed | as M5 with velocity 0. A settle that was on its way to the neighbour turns round. No announcement | follows back to the start page's button | current to 0 | spring, velocity 0 | same | jumps |
| M11 | the pager is unmapped | a claimed swipe, M5 and M10 end at rest on the start page at once. M4 and M6 jump to their end and M7 follows at once: the stack is turned | as M7 or M8 | | none | same | same |
| M12 | the drop. During a swipe or a settle the stack's visible child changes and the pager did not change it, or the visible page is hidden or removed, or `stack` is set | everything stops at once: the spring is dropped, the offset is 0, the neighbour becomes child-visible FALSE unless it is now the stack's visible child, and the rest of the touch is ignored. The stack shows its own change as stock. No announcement | as M7. The stock selection is on whichever button the model selects now | | none | same | same |
| M13 | at rest, a touch or scroll towards a side without a counting page | nothing. The sequence is denied and goes to whoever wants it | none, the bin stays as it is | | | same | same |
| M14 | at rest, the page changes without a swipe: a switcher button, `pager.previous` or `pager.next`, their keys, or the app's own call | the stack changes at once, as stock, with its crossfade if the app turned `enable-transitions` on. The pager moves nothing. After one of its two actions it announces the page | stock: the `:checked` background leaves one button and appears on the other on the buttons' own 200 ms transition. The bin draws nothing | | stock | stock | stock |

The landing, M7, in this order and in one handler, the spring's `done`:

1. The pager reads `adw_view_stack_get_enable_transitions`, sets it to FALSE
   (`adw-view-stack.h:153`) and calls `adw_view_stack_set_visible_child` with the neighbour. The
   stack notifies `visible-child` and the model's selection, and the switcher checks the new
   button.
2. It sets the offset to 0, stops drawing the page it left and no longer allocates it. The stack
   hides that page itself one frame later (`transition_done_cb`, `adw-view-stack.c:933-943`).
3. It tells every bin that the slide has ended, and the bins swap their classes.
4. It announces the page, see "Accessibility".
5. When the stack notifies `transition-running` FALSE (`.h:163`), it sets `enable-transitions`
   back to what it read. *Measured:* set back right after the call, the new page fades in over
   about 11 frames instead of standing there.

With animations off `adw_animation_play` emits `done` before it returns
(`adw-animation.c:229-231`), so the same five steps run inside the tracker's `end` handler.

### Reasons, by row

- **M1.** The neighbour maps at the claim and not at touch-down, so that a tap and a vertical
  scroll never map a second page. The bin takes the selection over at offset 0, where its
  rectangle and the stock background are the same picture.
- **M2.** 1:1 inside the page width, no resistance. The brief asks for it, and a stock carousel
  does the same.
- **M3.** Two mapped pages at most. The swap happens at offset 0, where neither neighbour has a
  pixel on screen.
- **M4 to M6.** One spring for all three, the one `AdwNavigationView` uses for a page that slides
  under a finger. The carousel's own spring (1, 0.5, 500) is not used: it belongs to a widget
  whose pages are content, and the pager stands where a navigation transition would. M6 is the
  paging half of the preset's `flick_reverses`: a flick back hard enough to pass the start page
  lands on the page before it, as `AdwSwipeTracker`'s projection does
  (`adw-swipe-tracker.c:441-470`).
- **M7.** The stack is turned when the movement has ended and not at the release. *Measured:* a
  stack turned in the middle of a slide hides the page it left one frame later, and showing that
  page again needs a repair from `notify::transition-running`. Turned at the end, the stack has
  nothing to repair. It also means that M9 can catch any settle, because until M7 nothing has
  been committed. The app hears `notify::visible-child` about 280 ms after the release, which is
  when `AdwCarousel` emits `page-changed` (`adw-carousel.c:375`).
- **M8.** A swipe that came back changed nothing, so nobody is told anything.
- **M9.** `AdwCarousel` pauses its running animation when a swipe begins
  (`adw-carousel.c:412-416`). The catch happens at the claim and not at touch-down, as in
  `PrielSwipeBin`. A touch that does not claim, a tap or a vertical drag, leaves the settle
  running and goes to the page under the finger. The row's M11, a commit that cannot be caught,
  has no counterpart here: a row's commit runs an action, a page's commit has run nothing yet.
- **M10.** The row `touch-arbitration.md` § 7 asks this spec to name: back to the page the touch
  began with, on the navigation spring with its clamp, velocity 0, no haptic and no announcement.
  `enabled` going FALSE during a settle changes nothing, because the person has lifted already and
  the page finishes its way.
- **M11.** An `AdwAnimation` skips to its end when its widget is unmapped
  (`adw-animation.c:243-245`), so `done` and M7 follow without any code of the pager's. A finger
  that was still down has not decided anything, so a swipe ends where it began.
- **M12.** There is no way back to travel, because the page the touch began with is no longer
  the stack's. A spring towards a page that has gone would show the person something the app has
  already left. The stack's own change is the truth, so the pager gets out of its way within the
  frame.
- **M13.** Decision 16 of `touch-arbitration.md`. V24 and V25 test it.
- **M14.** The stack has turned before the pager hears of it, so there is no old page left to
  slide out. A switcher button therefore behaves in a pager exactly as without one, and the
  crossfade stays the app's choice. Under reduced motion and with animations off the stack does
  what it does anywhere.

Reduced motion changes no row. libadwaita crossfades a navigation transition only when no gesture
drives it, and a finger still slides the page. Every motion of the pager is driven by a gesture
or finishes one.

## The commit distance

It is the swipe row's: `ebb_is_armed`, max(72 px, 35 % of the pager's width), 126 px at 360. The
pager does not ask for it by name. `ebb_settle_direction` asks `ebb_decide`, which is the function
the row calls. The offset it is given is the visible one, counted from the start page.

A stock tracker would take the nearest snap point, half the width. Priel does not, because one
horizontal drag must mean one thing on one screen. A page of rows with swipe actions sits in the
pager, and the thumb that has learned how far a row goes before it commits meets the page 16 px
later, on a side where the row has no action. Two distances for the same movement in the same
place would be the kind of difference people feel and cannot name.

The flick is the preset's as well: 300 px/s for a touch and 600 scroll units per second for a
touchpad. At or above it a swipe of any length above 0 commits in the flick's direction. The
dialer's 400 px/s shows that the hand-written pagers needed a flick. The number is not taken over.

Where the page differs from the row, and why it may: the row never reverses, and a flick back
cancels it, because its other side is another action. The pager reads `flick_reverses`, because
its other side is only the page before.

*Measured*, `ebb_settle_direction` at width 360 for a touch, as (offset px, velocity px/s):

| Release | Answer | Row |
|---|---|---|
| (126, 0) | 1 | M4 |
| (125, 0) | 0 | M5 |
| (20, 300) | 1 | M4 |
| (20, 299) | 0 | M5 |
| (200, −300) | 1 | M4, a weak flick back from far out still lands |
| (200, −1000) | 0 | M5 |
| (20, −300) | −1 | M6, or M5 on the first page |
| (200, −2000) | −1 | M6, or M5 on the first page |

A negative offset mirrors every row. For a touchpad: (20, 600) is 1, (20, 599) is 0 and
(20, −600) is −1.

## Pointer, touchpad and keyboard

| Input | What it does | Reason |
|---|---|---|
| Two-finger sideways scroll on a touchpad | pages as a touch, through the same tracker and the same decision. The offset grows by the scroll distance over the base distance of 400, times the pager's width | `touch-arbitration.md` § "Pointer, wheel and touchpad". `AdwSwipeTracker`'s base distance, from the preset |
| The kinetic tail of that scroll | nothing | The same table of P50 |
| Mouse wheel | never pages. The pager has no `allow-scroll-wheel` | P50 leaves the wheel to this spec. A top-level view is mostly a vertical list, which takes the wheel first. A wheel has no begin and no end, so paging by it needs a pause length that the vocabulary does not hold. And `EbbSwipeTracker` passes every scroll event that is not a touchpad's on |
| Primary-button drag | nothing by default. With `allow-mouse-drag` TRUE it pages as a touch, without the announcement being any different | The property and the default of the v0 widgets and of `AdwSwipeTracker` |
| Click on a switcher button | stock, M14 | The buttons are not the pager's |
| Tab, arrow keys, Space, Enter and the mnemonic on the switcher | stock. The stack and the switchers bind no key. Focus moves between the buttons by GTK's own focus movement (`gtkwindow.c:1349-1352`) | Nothing to add |
| Ctrl+Page Up, Ctrl+Page Down | `pager.previous` and `pager.next`, M14, bound on the pager's class with `gtk_widget_class_add_binding_action` (`gtkwidget.h:350`) | See below |

**The two keys.** The brief says to add nothing that duplicates what `AdwViewStack` answers. It
answers no key at all, so with the focus inside a page the way to the next view is Tab, as many
times as the page has stops, up to the switcher. The stock keys for "the page before, the page
after" are these two, in `GtkNotebook`, in `AdwTabView` and in the HIG's tab pattern, and
`touch-arbitration.md` names "the switcher and the keys" as paging's other path. A pager without
a visible switcher has no other key path at all.

They are a class binding, so they sit in the bubble phase with local scope. They answer when the
focus is inside the pager and no descendant used the key. A `GtkScrolledWindow` that scrolls
sideways and a `GtkTextView` keep the keys for themselves, which is row C7 of
`touch-arbitration.md` said for keys: the inner one that can act wins. A vertical list lets them
pass. With the focus on the switcher the keys do nothing, and the arrow keys are there.

Both actions take no parameter. Each is enabled while a counting page lies that way, whatever
`enabled` says, and each skips hidden pages as a swipe does. `pager.previous` is the page before
in the model's order in both directions of text.

## Where it may appear

| Place | A pager | Reason |
|---|---|---|
| The top-level views of a window or of a page: three to five views that stand side by side, each with a button in a view switcher | yes | The HIG's view switcher pattern (`view-switchers.rst:14`, `:18`). It is what the five hand-written pagers of VibeOS do |
| Pages that are pushed and popped | no, `AdwNavigationView` | Those pages have a depth and not an order, and the view has its own back swipe |
| A row of pictures, cards or onboarding steps | no, `AdwCarousel`, or the media viewer of P57 | Content has no switcher and no titles, and a carousel keeps every page mapped on purpose |
| Documents that people open and close | no, `AdwTabView` | Tabs are reordered and closed, and a stack's pages are neither |
| A page that is one sideways scroller from edge to edge, such as a map | not with the gesture. `enabled` FALSE keeps the keys and the switcher | The inner scroller wins every sideways drag (C7 of `touch-arbitration.md`), so the swipe could never start |
| A pager on a pushed page | yes | `touch-arbitration.md` rows C10, C11 and R4 decide between it and the back swipe |

The API cannot enforce any of this. A pager takes whatever `AdwViewStack` it is given, so the
class description says it.

### Documentation paragraph

The class description of `PrielViewPager`, as it goes into the header:

> A container that turns the pages of an [class@Adw.ViewStack] by a sideways swipe.
>
> Put the stack that holds a window's top-level views into a `PrielViewPager`. The stack stays
> the app's: add pages to it, read and set its visible page and connect to its signals as without
> a pager. To have a view switcher's selection follow the finger, put the switcher into a
> [class@Priel.ViewSwitcherBin].
>
> Use a pager only for the views of a view switcher: three to five views that stand side by side
> and that people change between all the time. Pages that are pushed and popped belong in an
> [class@Adw.NavigationView], a row of pictures or cards in an [class@Adw.Carousel], and
> documents that people open and close in an [class@Adw.TabView].
>
> A swipe is a shortcut for touchscreens and never the only way to reach a page. Always show a
> view switcher for the stack. The pager adds Ctrl+Page Up and Ctrl+Page Down and the actions
> `pager.previous` and `pager.next`, which work whatever [property@Priel.ViewPager:enabled] says.
>
> Inside a page, whatever can use a sideways drag itself gets it first: a view that scrolls
> sideways, and a [class@Priel.SwipeBin] row on a side where it has an action. A row with actions
> on both sides cannot be paged by a drag on it, only by a drag beside it, by the switcher and by
> the keys.
>
> At its first and last page the pager does not move, so the swipe is free for whatever is above
> it, such as going back.
>
> The stack's visible page changes when a swipe has come to rest, not when the finger lifts. A
> page is mapped as soon as a swipe towards it begins, and unmapped again if the swipe returns.

The class description of `PrielViewSwitcherBin`:

> A bin around a view switcher that moves the switcher's selection along with a
> [class@Priel.ViewPager].
>
> Put an [class@Adw.ViewSwitcher] or an [class@Adw.ViewSwitcherBar] into the bin and set
> [property@Priel.ViewSwitcherBin:pager]. While a page slides, the background of the selected
> button moves between the two buttons with it. At rest the bin draws nothing, and the switcher
> looks and works as without it. A window that shows a switcher in its header bar when wide and a
> bar at the bottom when narrow wraps both.

## Accessibility

| Decision | Value | Reason |
|---|---|---|
| Role of the pager | `GTK_ACCESSIBLE_ROLE_GROUP`, no name | libadwaita's role for a container that adds no meaning, and the stack's own role. The pages are the stack's `tab-panel`s and carry their titles |
| Role of the bin | `GTK_ACCESSIBLE_ROLE_GROUP`, no name | The same. The switcher's buttons keep the `tab` role and the `selected` state, both stock |
| Indicator | `GTK_ACCESSIBLE_ROLE_PRESENTATION` | It repeats where the finger is. The `selected` state says which page is current |
| The selected tab during a slide | the start page's, until M7 | The model's selection does not change before the stack turns |
| The neighbour during a slide | mapped, so assistive technology can reach it while it shows, as it reaches every page of a carousel. From M8 on it is gone again | The pager does not write an accessible state on a page object that the stack owns |
| Announcement | the title of the new page, without the underscore of its mnemonic if the page has `use-underline`, through `priel_announce ()` on the pager at `GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM`. At M7, and after `pager.previous` and `pager.next` | Medium is polite, and `AdwToastOverlay` uses it. The focus is inside a page and not on a tab, so the tab's new state alone may never be spoken |
| With or without a visible switcher | the same announcement | The pager cannot know what is on screen. A stock switcher without a bin, a sidebar and a hidden bar all read the same stack |
| A page without a title | "Page %u" with the page's place among the counting pages, from 1 | `GtkNotebook`'s name for a tab without a label |
| Not announced | a click on a switcher button, the app's own call, a cancel, a drop | The person chose the page by its name. The app knows what it did. A cancel changed nothing |
| Accessible actions | `pager.previous` and `pager.next`. GTK exports a widget's own actions as accessible actions (`add_muxer_actions`, `gtk/a11y/gtkatspiaction.c:844`) | They are widget actions without a parameter. Each is exported while it is enabled, so while a page lies that way |
| Every page by key | Ctrl+Page Up and Ctrl+Page Down from anywhere inside the pager, by construction. On a switcher: Tab, the arrow keys, Space or Enter and the mnemonics, stock | See "Pointer, touchpad and keyboard" |
| Every page by pointer | the switcher's buttons, stock. The pager cannot make one appear, so the class description requires it | A pager with no switcher at all has the keys and the two actions, and no pointer path |
| With `enabled` FALSE or without a touchscreen | all of the above, unchanged | `enabled` turns off the tracker's directions and nothing else |
| Focus at M7, after a key | stock. The stack moves the focus into the new page if the old one held it (`adw-view-stack.c:1022-1031`) | A keyboard user keeps GTK's behaviour: the last input was a key, or a pointer event older than `pointer_focus_window_ms` |
| Focus at M7, after touch or pointer | the stack's move stands, except that a text input (`GtkEditable`, `GtkTextView`) inside the new page does not keep the focus: it is cleared (`gtk_root_set_focus (root, NULL)`) | Android and iOS never raise the keyboard by themselves. Cleared, not moved: the first non-text widget is an arbitrary pick and a ring would be new. Touch or pointer = a swipe landing, or a button or touch press or release on the root within `pointer_focus_window_ms` (500 ms, Adwaita preset) whose device source is not `GDK_SOURCE_KEYBOARD`; the pager watches the root with a capture controller. No public API |
| Focus at M8 | stays where it was. If it had moved into the neighbour during the slide, hiding the neighbour takes it away (`gtkwidget.c:7070`), as when a stack hides a focused page | |
| The pager and the bin | take no focus and are no tab stop | The pages and the buttons are |
| Touch targets | none of the pager's or the bin's | The buttons are stock |
| Reduced motion, animations off | the two columns of the motion table | |
| High contrast, RTL, large text | see "Variants" | |

Strings, gettext domain `priel`:

| msgid | German | Translator comment |
|---|---|---|
| Page %u | Seite %u | Read by screen readers when a swipe or a key changes to a view that has no title. %u is the view's position, starting at 1 |

Everything else the pager says is the app's page title, so the app's translation covers it.

P52's a11y tests assert the two roles, the two accessible actions and their enabled state on the
first, a middle and the last page, the text and priority of the announcement at M7 and after each
action, the string above for a page without a title, the absence of an announcement for M8, M10,
M12 and a click on a switcher button, and that every page is reached by the keys and by the
switcher with `enabled` FALSE.

## Variants

| Variant | What changes | Reason |
|---|---|---|
| Dark | nothing of the pager's or the bin's. The indicator is a share of `currentColor` | *Measured:* the bin's rectangle and the stock background are the same pixels in dark |
| High contrast | while `sliding`, the indicator has the 1 px inset ring at `--border-opacity`, which is 50 % here. At rest the stock button has the same ring | A 10 % tint is not enough to say "this page is current". The ring is what stock adds to `:checked` under `prefers-contrast: more`, so the outline travels with the indicator and never disappears on the way. Without sight of it, the `selected` state says it |
| RTL | the first page is the rightmost. The tracker is reversed, so the offset is still positive towards the page after, which now comes in from the left. The switcher mirrors by itself, and the indicator follows the buttons' bounds. *Measured* in the reference for `dragging`: the indicator at x 199 | `AdwNavigationView` reverses its tracker in RTL. The pager reads its own direction of text and sets `ebb_swipe_tracker_set_reversed` when it changes |
| Large text, 200 % | the bar is 55 px high, its buttons 104 × 49 at x 21, 128 and 235. The indicator takes those bounds, so in `dragging` it is 104 × 49 at x 57. Its radius stays 9 px. The pages grow as the app's content does | The bin reads bounds and holds no size. The stock radius is in pixels too |
| Large text, the commit distance | unchanged, 126 px at 360 | A distance for the thumb does not depend on the font |
| Narrow and wide | a bar at the bottom or a switcher in the header bar, each in its own bin. Only the one that is mapped draws | `header-dragging` is the wide case |
| Reduced motion | nothing | See "Motion" |
| Animations off | every settle jumps, and the bin goes from `sliding` to `landed` in the handler of the release | |

The gate renders `dragging` in every variant with `dev/variants.sh all`.

## Meeting the others

Who gets a touch is decided in [touch-arbitration.md](touch-arbitration.md). This table says
where, and adds no rule.

| Touch | Result | Decided in |
|---|---|---|
| Sideways on a row, towards a side where the row has an enabled action | the row. The pager has not moved | C8 and point 2, "Nesting depth against gesture kind". V22 |
| Sideways on a row without an action that way, or beside any row | the pager | C10. V21 |
| A row with actions on both sides | the row, in both directions. No drag on it pages | decision 12. The class description says it |
| On a pushed page, a row with a start action, towards the end, and the pager has a page that way | the pager. The row and the navigation view have not moved | C10 and R4. V23 |
| Towards a side where the pager has no page | the back swipe on a pushed page, the sidebar gesture from its strip, else nobody. The pager does not overshoot | C11 and decision 16. V24, V25, and M13 here |
| Sideways on a view that scrolls sideways inside a page | the inner view, also at the end of its range, where its band stretches | C7. V15 |
| A diagonal drag | the pager claims only with at least as much sideways as up or down, at the tracker threshold, and never revises a claim. A scroll view that claimed the vertical part first keeps the touch | point 1, "The axis lock, once" |
| The pager claims over a pressed row or button | the row does not stay pressed and is not activated at the lift | point 7, the gesture that had not claimed |
| A touch cancel while the pager owns the touch | M10 | point 7, the owner's cancel row, which it leaves to this spec |
| Wheel, touchpad, mouse | see "Pointer, touchpad and keyboard" | "Pointer, wheel and touchpad" |
| Haptics | none | point 8 |

The pager needs nothing from the other widgets and reads none of their state. It is a tracker in
the bubble phase that enables a direction only where it has a page, and the rest follows from
P50's rule.

P52 tests these rows of P50's vector table as display tests: **V15, V21, V22, V23, V24 and V25**.
V62, the wheel over a pager, is P63's, and passes here because the pager never sees a wheel. The
vector table has no row for a two-finger scroll that pages and none for the pager's
`allow-mouse-drag`. P52 adds both as display tests of its own: a sideways two-finger scroll of
more than the commit distance turns the page, and the trace of V21 as a primary-button drag
moves nothing with the property FALSE and turns the page with it TRUE.

## API

Two public classes. Both are final `GtkWidget`s and buildable, and no version macro is added
before decision 0001. libadwaita's types are named in the headers, which Priel's public headers
may do: libadwaita is a public dependency of the library already.

`PrielViewPager`, CSS name `view-pager`. An `AdwViewStack` as its `<child>` is the `stack`
property.

| Member | Type | Default | Meaning |
|---|---|---|---|
| property **stack** | `AdwViewStack`, nullable | none | the stack whose pages the pager turns, and the pager's only child. The app builds and fills it as without a pager |
| property **enabled** | `gboolean` | TRUE | whether a swipe is claimed. FALSE leaves every touch to the page and to whatever is above the pager. The keys, the two actions and the switcher work either way |
| property **allow-mouse-drag** | `gboolean` | FALSE | whether a drag with the primary mouse button pages, as `AdwSwipeTracker:allow-mouse-drag`. Applies from the next press. A touch pages either way |
| action **pager.previous** | no parameter | | changes to the counting page before the visible one. Disabled on the first |
| action **pager.next** | no parameter | | changes to the counting page after the visible one. Disabled on the last |

```c
#define PRIEL_TYPE_VIEW_PAGER (priel_view_pager_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielViewPager, priel_view_pager, PRIEL, VIEW_PAGER, GtkWidget)

PRIEL_API GtkWidget    *priel_view_pager_new                  (void);
PRIEL_API AdwViewStack *priel_view_pager_get_stack            (PrielViewPager *self);
PRIEL_API void          priel_view_pager_set_stack            (PrielViewPager *self, AdwViewStack *stack);
PRIEL_API gboolean      priel_view_pager_get_enabled          (PrielViewPager *self);
PRIEL_API void          priel_view_pager_set_enabled          (PrielViewPager *self, gboolean enabled);
PRIEL_API gboolean      priel_view_pager_get_allow_mouse_drag (PrielViewPager *self);
PRIEL_API void          priel_view_pager_set_allow_mouse_drag (PrielViewPager *self, gboolean allow_mouse_drag);
```

`PrielViewSwitcherBin`, CSS name `view-switcher-bin`. Its `<child>` is the `child` property.

| Member | Type | Default | Meaning |
|---|---|---|---|
| property **child** | `GtkWidget`, nullable | none | an `AdwViewSwitcher`, an `AdwViewSwitcherBar`, or a widget that holds one |
| property **pager** | `PrielViewPager`, nullable | none | the pager whose slide the bin follows. The switcher inside must show that pager's stack |

```c
#define PRIEL_TYPE_VIEW_SWITCHER_BIN (priel_view_switcher_bin_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielViewSwitcherBin, priel_view_switcher_bin, PRIEL, VIEW_SWITCHER_BIN, GtkWidget)

PRIEL_API GtkWidget      *priel_view_switcher_bin_new       (void);
PRIEL_API GtkWidget      *priel_view_switcher_bin_get_child (PrielViewSwitcherBin *self);
PRIEL_API void            priel_view_switcher_bin_set_child (PrielViewSwitcherBin *self, GtkWidget *child);
PRIEL_API PrielViewPager *priel_view_switcher_bin_get_pager (PrielViewSwitcherBin *self);
PRIEL_API void            priel_view_switcher_bin_set_pager (PrielViewSwitcherBin *self, PrielViewPager *pager);
```

In a `.ui` file:

```xml
<object class="AdwToolbarView">
  <property name="content">
    <object class="PrielViewPager" id="pager">
      <property name="stack">
        <object class="AdwViewStack" id="stack">
          <child>
            <object class="AdwViewStackPage">
              <property name="title" translatable="yes">Recents</property>
              <property name="icon-name">document-open-recent-symbolic</property>
              <property name="child">…</property>
            </object>
          </child>
        </object>
      </property>
    </object>
  </property>
  <child type="bottom">
    <object class="PrielViewSwitcherBin">
      <property name="pager">pager</property>
      <property name="child">
        <object class="AdwViewSwitcherBar">
          <property name="stack">stack</property>
          <property name="reveal">True</property>
        </object>
      </property>
    </object>
  </child>
</object>
```

Notes for the cases a table row cannot hold:

- **The type an app passes a stack through is `AdwViewStack` itself.** The pager has no page
  type, no page list and no `add`. `GtkBuildable` builds the pages inline exactly as
  `AdwViewStack` does, because the element that holds them is an `AdwViewStack`. A `<child>` of
  the pager that is not one is the builder's usual warning for a wrong child type.
- **The page accessor is the stack's.** `adw_view_stack_get_visible_child`, its `visible-child`
  and `visible-child-name` properties, and the selection model of `adw_view_stack_get_pages`. The
  pager has none of its own, because a second one would have to say which of the two is right
  during a slide. The answer is the stack's: the start page until M7.
- **No signal.** A page change is the stack's `notify::visible-child`, at M7 for a swipe and at
  once for everything else.
- **No position.** The pager's fraction and the two pages of a slide are read by the bin through
  a private header. A public position would be a second thing libadwaita has to match on the day
  the pager retires, and no app needs it while the bin exists.
- **What the pager does to the stack.** It parents it, allocates it and draws it. It calls
  `adw_view_stack_set_visible_child` at M7 and for its two actions. For the landing it sets
  `enable-transitions` to FALSE and back, so an app that listens for
  `notify::enable-transitions` hears two changes per swipe that it did not make. It changes
  nothing else, and no page object.
- **What the app may do to the stack at any time:** everything. "The pages" says what each
  change does to a swipe that is under way.
- **`stack` set during a swipe or a settle** is M12 for the old stack. A stack that already has
  a parent is refused with the warning `gtk_widget_set_parent` gives.
- **`enabled` and sensitivity.** `enabled` going FALSE during a claimed swipe is M10, and during
  a settle nothing. An insensitive pager loses its touch by GTK's own cancel, which is M10 too.
- **`allow-mouse-drag`** reaches the tracker as `ebb_swipe_tracker_set_mouse_enabled`. A mouse
  drag that pages is reported as a touch and decided as one.
- **Bins.** A bin holds a reference to its pager, and the pager knows its bins by weak pointers.
  Setting `pager` or `child` during a slide ends the bin's part in that slide: it removes
  `sliding` at once, and the stock selection shows.
- **No `Ebb*` type, no distance and no velocity is public.**

The seam. `src/priel-view-pager-private.h` puts a pager into any row of the state table without a
touch: an offset in pixels from the visible page, as a claimed swipe would leave it, and a release
with a velocity and a device. It reports the offset, the start page, the neighbour, whether each
direction would be enabled for a touch now, and the running animation with its parameters.
`src/priel-view-switcher-bin-private.h` reports whether the bin is `sliding` or `landed`, the
fraction it read from the pager and the indicator's bounds. Tests read the announcement through
the hook of `priel_announce ()`. How a test file reaches the seam is P52's code.

## Retirement

A8 asks libadwaita for this block. If libadwaita ships an `AdwViewStack` that pages under a
finger and switchers that follow it:

**What Priel deletes.** `src/priel-view-pager.{c,h}`, `src/priel-view-switcher-bin.{c,h}`, their
two private headers, `src/stylesheet/view-pager.css` and its line in `src/priel.gresource.xml`,
the string "Page %u", the three test files, `tests/reftests/view-pager/` and this spec.
`ebb_settle_direction` stays in `behaviour/` for as long as another widget calls it. The preset
is not touched.

**What an app changes.** It takes the `PrielViewPager` element away from around its
`AdwViewStack` and the `PrielViewSwitcherBin` from around each switcher, and sets libadwaita's
property on the stack where it had `enabled`. Nothing else. Its pages were `AdwViewStackPage`s in
an `AdwViewStack` all along, so every handler on the stack, every page property, every switcher
and every `.ui` element inside the two wrappers stays as it is. That is less than a change of a
type name: two elements go, and no page handling is rewritten.

**Alias or deprecation cycle.** A type alias cannot carry an app across. The pager is the
stack's parent and not a stack, so no `typedef` and no `G_DEFINE` makes one name mean the other,
and a `.ui` file names the class. A deprecation cycle does it, for one release:

1. Built against the libadwaita that pages, `PrielViewPager` keeps its three properties and adds
   no tracker. It forwards `enabled` and `allow-mouse-drag` to libadwaita's properties on its
   stack and is otherwise a plain bin. `PrielViewSwitcherBin` draws nothing and is a plain bin.
2. Both classes and their functions are marked deprecated in that release, with the sentence
   above as the replacement. Priel has no deprecation macro today (`src/priel-macros.h` holds
   `PRIEL_API` only), so this is the release that adds one.
3. The release after removes them.

An app therefore compiles and runs unchanged on the day libadwaita ships it, and loses two
wrapper elements when it gets to it.

**If libadwaita ships less.**

| libadwaita ships | Priel keeps | An app changes |
|---|---|---|
| a public transition position on `AdwViewStack` and nothing else | both classes. The pager stops allocating and drawing the stack's child itself, the first two findings of "Wrap, compose or carry" are gone | nothing |
| a stack that pages, with stock switchers that do not follow | the bin, with a `stack` property beside `pager`, reading libadwaita's position. The pager goes through the cycle above | the pager element goes, and the bin's `pager` becomes `stack` |
| a switcher that draws its selection at a fraction, and no paging | the pager. The bin goes through the cycle above | the bin elements go |

What in this API keeps the answer that small, and must stay so in P52: the pager owns no page and
has no page type, no accessor and no signal of its own. It has no public position. Its two
properties carry the names stock uses for the same thing, or Priel's own `enabled`. And the bin
is a wrapper around the stock switcher and not a switcher.

## Follow-ups for other phases

These are outside this file and are in the P51 report:

- **P52, the files.** The switcher type is `PrielViewSwitcherBin`:
  `src/priel-view-switcher-bin.{c,h}` and `src/priel-view-switcher-bin-private.h`, beside the
  pager's three. P52's gate greps `src/priel-view-pager*.c` for literals and
  `src/priel-view-pager.h` for `Ebb`. Both greps take the bin's files as well.
- **P52, the gate's wording.** Its display line says "a drag at the first page rubber-bands and
  returns". By decision 16 of `touch-arbitration.md` and "The gesture" here it reads: a drag at
  the first page towards the side without a page is not claimed and moves nothing.
- **P52, the tracker.** The pager sets the origin at the first `update` after `begin`. It never
  marks the tracker as settling and connects no `interrupt` handler, because M9 catches at the
  claim: its `begin` handler pauses and drops the spring and goes on from the current offset, as
  `tracker_begin_cb` of `PrielSwipeBin` does. The two probes set the directions at touch-down and
  at scroll-begin. A touchpad's release velocity is in scroll units and is divided by the
  preset's base distance.
- **P52, the preset.** `priel_adwaita_preset ()` is not changed. The pager is the first widget
  that calls `ebb_settle_direction`.
- **P52, a hidden page.** The gate's "a page hidden mid-drag behaves as the spec says" is two
  tests: the neighbour hidden is M10, the visible page hidden is M12.
- **P52, haptics.** Its rule "at the moments the spec names" names none.
- **P52, the reftests.** The test files `tests/reftests/view-pager/<state>.ui` sit beside the
  references and are wired as the swipe bin's are (`tests/meson.build:289-303`), per state, `ltr`
  and `rtl`, at 360 × 240. A change to a reference is a change to `gen-ref.py`.
- **P52, the strings.** `src/priel-view-pager.c` goes into `po/POTFILES.in` and "Seite %u" into
  `po/de.po`. `src/priel.gresource.xml` lists `stylesheet/view-pager.css`.
- **P52, the vectors.** V15 and V21 to V25, and the two display tests "Meeting the others" adds
  for the touchpad and for `allow-mouse-drag`.
- **P52, the report for A8.** Two things would make both findings of "Wrap, compose or carry"
  and the one of "The indicator" unnecessary: a public call on `AdwViewStack` that shows two
  pages at a position between them, and a switcher that draws its selection at that position.
- **P63.** The pager gives the wheel no property, so the "Pages" column of P50's pointer table is
  "never" for a wheel. V62 holds without any code in the pager. `allow-mouse-drag` exists, so
  that row of the table applies.
- **P64, P65.** `demo.md` has no pager scene. Preset 7 can take the three pages of the
  references, Recents, Contacts and Keypad, with an `AdwViewSwitcherBar` in a bin.
- **P66, on the device.** The commit distance on a whole page, the third of a second between the
  lift and the stack's notification, the flick back through to the page before (M6), and a page
  change with no haptic.
- **The brief of P51.** Point 4 names `ebb_rubber_band` for the ends, which decision 16 has
  ruled out since. Point 8 expects keys from `AdwViewStack`, which binds none. The gate renders
  at `tests/render`'s default of 320 × 120, and the references are measured at 360 × 240. The
  deliverables say `<state>.ref.ui (+ .css)`, and the file beside it is `<state>.ref.css`.
- **Concept §8.2, row 1.** It needs no correction. Its "the switcher's indicator follows the
  drag, its buttons stay the pointer and keyboard path" is what the bin does.

## Findings

1. A page that slides in beside another is written again, because no stock widget that has a
   position can hold a stack's pages ("Wrap, compose or carry").
2. The pager shows, allocates and draws a child of the stack, with public calls and without the
   stack's promise ("Wrap, compose or carry").
3. The bin walks the children of a stock switcher to find its buttons. If the walk fails, the
   switcher behaves as stock ("The indicator").
4. Three values of the indicator are SCSS values and not CSS variables: 10 %, 9 px and the ring.
   The stylesheet repeats them and a reftest watches them ("CSS nodes and stylesheet"). No
   radius, opacity, colour, duration or spring is new.
5. While a page slides, the selected button shows no hover and no press ("The indicator").
6. The stack's visible page changes when the slide has ended, about 280 ms after the lift, and
   not at the lift ("Motion", M7).
7. `enable-transitions` on the app's stack changes twice per swipe, by the pager's hand ("API").
8. The pager does not rubber-band at its ends, against the brief's point 4 and with decision 16
   ("The gesture").
9. The pager adds two keys, against the wording of the brief's point 8 and with P50's
   accessibility table ("Pointer, touchpad and keyboard").
10. A pager without any switcher has keys and actions and no pointer path. The API cannot
    require a switcher, so the class description does ("Accessibility").
11. The page commits at 126 px of 360 and not at stock's half page of 180 ("The commit
    distance").

## Decisions for sign-off

1. **Wrap a stock `AdwViewStack`, write the slide again.** No `AdwCarousel`, no page type of
   Priel's. Findings 1 and 2 are the price.
2. **Two widgets, no switcher of Priel's.** `PrielViewPager` for the pages and
   `PrielViewSwitcherBin` around a stock switcher or bar. The bin draws the selection only while
   a page moves and hands it back to stock at rest.
3. **The stack turns when the slide has ended**, not at the lift. Until then any settle can be
   caught by a second touch, and nothing has to be repaired in the stack.
4. **The commit distance is the row's:** max(72 px, 35 % of the width), 126 px at 360, and the
   preset's flick of 300 px/s. A flick back through the start page lands on the page before it.
5. **No overshoot and no rubber band at the first and last page.** The pager steps out, as
   decision 16 says, and the brief's `ebb_rubber_band` is not used.
6. **The navigation spring with its clamp for every settle,** and reduced motion changes
   nothing, because a finger drives or began every motion.
7. **Pages touch edge to edge.** No gap, no dimming, no shadow, no haptic.
8. **A hidden page is skipped.** The neighbour hidden during a swipe is the cancel, M10. The
   visible page changed by anyone else is the drop, M12.
9. **Ctrl+Page Up and Ctrl+Page Down,** with the actions `pager.previous` and `pager.next`, in
   the bubble phase with local scope. They work with `enabled` FALSE.
10. **The wheel never pages** and gets no property. `allow-mouse-drag` exists, default FALSE.
11. **The announcement is the page's title** at medium priority, after a swipe and after the two
    actions, with or without a visible switcher. "Page %u", "Seite %u", for a page without a
    title.
12. **The API:** `stack`, `enabled` and `allow-mouse-drag` on the pager, `child` and `pager` on
    the bin. No signal, no position and no page accessor, because the stack has them.
13. **Retirement by a deprecation cycle of one release,** in which both classes become plain
    bins. An app then removes two wrapper elements and changes nothing else.

The device review of P66 checks 3, 4 and 7 by feel on the 6T. The commit distance is the preset's
and the row's as well, so a distance for pages alone is a second preset for the pager's tracker.
A change of 3 is the repair from `notify::transition-running` that the vocabulary records as
*measured*.

Signed off: 2026-11-28 Pascal, in chat: "P51 und P53 unterschrieben, alles wie empfohlen" (decisions 1 to 13 as recommended)
