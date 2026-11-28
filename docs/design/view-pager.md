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
| `skipping` | as `dragging`, the second page hidden | the third page in the 120 px at the end. Two buttons, at x 79 and 182, and the indicator at x 113 |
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
