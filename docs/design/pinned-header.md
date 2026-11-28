# `PrielPinnedHeader`, specified

The spec for a section header that stays at the top of a list while the rows of its section pass
under it, and that the next section's header pushes out. P56 builds the block from it and chooses
nothing: no mechanism, no pixel, no rule of the stylesheet. A gap here means stop and report.

Written 2026-11-28 by `paid-opus` with Fable (plan phase P55). Values come from
[adwaita-vocabulary.md](adwaita-vocabulary.md), § "Section headers (read for P55)". What the header
does at the top of a list and under a finger comes from
[touch-arbitration.md](touch-arbitration.md) (P50, signed 2026-11-27), which this file cites and
does not restate. Numbers marked *measured* come from `tests/reftests/pinned-header/probe.py`, a
prototype of the mechanism on stock widgets, and from the references below, run under
`dev/headless-run` at 360 px wide on 2026-11-28 with libadwaita 1.10.0 and GTK 4.24.1. Source lines
are libadwaita `42f647ff`, GTK `d706775788` (4.23.2-118) and the HIG at `97028ea`. Priel lines are
`4070090`. No widget exists yet, so nothing here was measured on one.

## The block in one paragraph

`PrielPinnedHeader` is a wrapper around the app's `GtkListView`. It sits between the list and its
scrolled window, so it scrolls, pulls and travels with the pane exactly as the list does. When the
header of the section at the top edge has scrolled out, the wrapper shows a copy of it at the top
edge, built by the list's own header factory, and cuts the list off under it. Nothing new is
drawn: the copy is the list's header, the line under it is the stock undershoot. The app keeps its
model and its header factory and adds one widget. The position can be had from public API, so
this is a go, at a price that findings 1 to 4 name.

## What the block is

| Option | What it cannot reach | Verdict |
|---|---|---|
| The list's own header, held in place | the list hides a child that is more than 10 px outside the view and does not allocate it (`gtklistbase.c:48`, `:1549-1550`). *Measured:* 60 px into a section its header is not child-visible and not mapped. A widget that is not allocated draws nothing, and its parent is the list, so nobody else may allocate it | impossible |
| A `GtkWidgetPaintable` of the list's header, drawn at the top | the paintable is empty while the widget is not drawable (`gtkwidgetpaintable.c:278-284`), which is the whole time the header is pinned. While it is drawable its image is taken after the paint (`:372`), one frame late | impossible |
| An overlay above the scrolled window that reads the adjustment and the model | the adjustment says how far the list has scrolled and the model says where sections start in items. Nothing public turns one into the other for rows of unequal height. It is also a sibling of the scrolled window, which P50 forbids: [touch-arbitration.md](touch-arbitration.md), point 4 and finding 6 | rejected twice |
| A header widget of the app's, outside the list, with a title the app sets | the app writes every header twice, and a header with a control needs its handlers twice. Retirement would delete app code and not only a wrapper | rejected |
| Running the list's header factory in Priel | `gtk_list_item_factory_setup` and `gtk_list_header_new` are private (`gtklistitemfactoryprivate.h:60`, `gtklistheaderprivate.h:42`), and so is the factory's class (`gtklistitemfactoryprivate.h:33`) | no public symbol |
| **A wrapper that is the list's parent, with a second stock `GtkListView` as the copy** | start of a section in items for the copy's own `GtkListHeader`, finding 2. A header factory without signals, finding 4 | **chosen** |

**Reason.** The wrapper is the only place that sees both things the block needs. As the list's
parent it allocates the list first and reads the finished layout in the same pass, so the header
is never a frame late. As a descendant of the scrolled window it satisfies P50 without a rule of
its own. `AdwClampScrollable` is the stock precedent for a `GtkScrollable` that hands its
adjustments to a child (`adw-clamp-scrollable.c:72`, `:441-453`). A stock list view is the only
public thing that runs a `GtkListItemFactory`, so the copy is one.

## Where the position comes from

All of it happens in the wrapper's `size_allocate`. A change of the vertical adjustment's value
queues one (`gtk_widget_queue_allocate`, `gtkwidget.h:292`), and so does everything that resizes
the list.

1. Allocate the list at the wrapper's whole size (`gtk_widget_allocate`, `gtkwidget.h:301`). The
   list now has this frame's layout.
2. Walk the list's children from `gtk_widget_get_first_child` (`gtkwidget.h:888`) with
   `gtk_widget_get_next_sibling` (`:892`) to the first child `t` that is child-visible
   (`gtk_widget_get_child_visible`, `:472`) and whose lower edge, from `gtk_widget_compute_bounds`
   (`:489`) against the wrapper, is below 0.
3. From `t`, itself included, walk back with `gtk_widget_get_prev_sibling` (`:894`) to the first
   child `h` that is a header. A child is a header when it is the parent of the child of a live
   `GtkListHeader` (`gtk_list_header_get_child`, `gtklistheader.h:47`). "Live" is below. No `h`:
   nothing is pinned.
4. `h` is child-visible and its upper edge is at 0 or below it: nothing is pinned. The list shows
   that header itself.
5. Otherwise the pinned section is the one of `h`. Its `GtkListHeader` gives `start` and `end`
   (`gtk_list_header_get_start`, `gtk_list_header_get_end`, `gtklistheader.h:37`, `:39`).
6. `n` is the next sibling after `h` that is a header. If `n` exists and is child-visible, the
   copy's offset is `y = MIN (0, top (n) − H)`, else `y = 0`. `H` is the copy's height, below.
7. The strip is `H + y` px high. A strip of 0 pins nothing.

**Live headers.** The wrapper connects to `bind` and `unbind` of the list's header factory
(`gtksignallistitemfactory.c:188`, `:218`) and keeps the set of bound `GtkListHeader` objects.
The copy runs the same factory, so its header is in the set too. It is no child of the list and
the walk never meets it. When the wrapper gets a child, and when the child's `header-factory`
notifies, it connects and then sets the list's header factory to `NULL` and back
(`gtk_list_view_set_header_factory`, `gtklistview.h:61`), ignoring the two notifications it
causes. The list hands a new factory to every header widget it has (`gtklistview.c:1178-1203`), so
headers bound before the wrapper listened are bound again. *Measured:* a list that was on screen
for half a second and was then wrapped pinned in its first frame, because a list that changes its
parent binds its headers anew. A factory changed under a wrapper that is on screen was not
measured, and P56's test asserts it.

**Why the header of a long section is there to be found.** For every range of rows the list
tracks, it creates the header widget of that range's section (`gtk_list_item_manager_ensure_items`,
`gtklistitemmanager.c:1283`, the header at `:1314-1339`). The rows on screen are always tracked.
So the header of the section at the top edge exists as a widget, bound and not allocated, however
far above it lies. *Measured* in a section of 400 rows, 12 000 px in: found, `start 18`,
`end 418`. This is how the list is built and no header says it. Finding 3.

**Which header, on a fling.** *Measured:* 80 frames, among them twelve of 937 px, twenty of
−413 px, forty of 7 px and jumps of 20 000 px across sections of 1 to 400 rows. In every frame the
painted header and its offset were the ones the finished layout asks for, read back after the
paint: 0 late, 0 with the wrong label. The list recycles its rows in step 1, before the walk, so
the walk never meets a row that is about to go.

**When the wrapper allocates.** It queues an allocation of itself on `value-changed` and `changed`
of the vertical adjustment (`gtkadjustment.c:234`, `:219`), on `items-changed` and
`sections-changed` (`gtksectionmodel.c:82`) of the list's model (`gtk_list_view_get_model`,
`gtklistview.h:49`), and on a notification of the list's `model`, `header-factory` or
`css-classes`. It has no tick callback, no timer and no idle. Everything it does, it does inside
an allocation.

**Fail closed.** The wrapper pins nothing, and says so once with `g_warning`, when the list's
model is not a `GtkSectionModel`, when the list has no header factory, when that factory is not a
`GtkSignalListItemFactory`, when the list is horizontal (`gtk_orientable_get_orientation`,
`gtkorientable.h:53`), or when a bound header's child is a grandchild neither of the list nor of
the copy. It pins nothing and says nothing while the header is too tall, see "The copy", and
while the list is wider than the wrapper, which is when the horizontal adjustment's `upper` is
above its `page-size`. In each case the list behaves as it does without the wrapper.

## The copy

| Decision | Value | Reason |
|---|---|---|
| What it is | a second `GtkListView`, child of the wrapper, with the list's header factory and no row factory | The only public way to run the factory. The header it builds is the app's, with the app's handlers |
| Its model | `gtk_no_selection_new` (`gtknoselection.h:32`) over a `GtkSliceListModel` (`gtkslicelistmodel.h:39`) of the list's model, `offset = start`, `size = end − start`, set when the pinned section changes (`:49`, `:54`) | A slice is a `GtkSectionModel` (`gtkslicelistmodel.c:176`), so the copy has exactly one section and one header. The whole section, so that the header's `item` and `n-items` are the list's. Finding 1 is the price, finding 2 the remainder |
| Its style classes | those of the list (`gtk_widget_get_css_classes`, `gtkwidget.h:931`), kept in step on `notify::css-classes`, and `pinned` | The stock rules `listview > header` and `.rich-list > header` then give the copy the list's padding and weight. *Measured:* a header under a `listview` node with the same classes has the box and the colour of the list's, 42 px high |
| Its height `H` | the natural height of its header for the wrapper's width (`gtk_widget_measure`, `gtkwidget.h:310`) | The header grows with the text. *Measured:* 42 px at 100 %, 60 px at 200 % |
| Its place | allocated `width × H` with a translation of `y` px | Whole pixels: the list allocates its children on whole pixels and `H` is one |
| Its own scrolling | after allocating it, if its vertical adjustment (`gtk_scrollable_get_vadjustment`, `gtkscrollable.h:56`) is not 0, set it to 0 (`gtkadjustment.h:84`) and allocate it once more | A list view anchors on a row, which puts its header out of view. *Measured:* without this the copy's header was off its place in 80 of 80 allocations, with it in 0, at 1 to 3 second allocations in 80 frames |
| Too tall | when `H` is more than half the wrapper's height, nothing is pinned | At least half of the view stays list. The block's own number, decision 6 |
| Focus | `gtk_widget_set_can_focus (copy, FALSE)` (`gtkwidget.h:377`) | See "Accessibility" |
| Its rows | it has no row factory, so its rows are empty. They lie below its header and outside its `H` px, and a list clips itself (`gtklistbase.c:2072`) | *Measured:* 13 children after a change of section, none drawn or picked |
| Touch | the copy can be targeted | P50, C21: a tap on the header reaches the header's control or nobody, never the row under it. *Measured:* a pick at (180, 10) returns the copy's header |

## It is not a new surface

The wrapper snapshots the list inside `gtk_snapshot_push_clip` (`gtksnapshot.h:96`) with the
rectangle below the strip, then the copy, then the cue (`gtk_widget_snapshot_child`,
`gtkwidget.h:914`). The rows under the header are not covered. They are not drawn.

| Decision | Value | Reason |
|---|---|---|
| Behind the header | nothing of the block's. The copy paints what its `listview` node paints with the list's classes, and behind that is whatever is behind the list | A plain list paints `--view-bg-color` (`_lists.scss:5-8`) and so does the copy. A `.navigation-sidebar` list paints nothing (`_sidebars.scss:113-116`) and neither does the copy, so the pane shows through both. A cover would need a colour, and `--card-bg-color` is not opaque in dark |
| The copy's box | no padding, margin, border, radius or shadow of its own | `.navigation-sidebar` puts 6 px above and 4 px below its list (`_sidebars.scss:149-150`). On the copy that would move the header 6 px at the moment it is pinned |
| Separation cue | the stock undershoot: a 1 px line and a 4 px gradient of `--shade-color` at 75 %, directly under the strip, for as long as a header is pinned | The declarations of `@mixin undershoot (top)` (`_drawing.scss:61-70`), which a scrolled window draws at its upper edge when content has passed it (`gtkscrolledwindow.c:2104-2110`). Rows are cut at the header's lower edge in the middle of a glyph, and without an edge that reads as a fault |
| Who draws the cue | the wrapper, on a node of its own with the stock declarations | The stock node is drawn at the scrolled window's inner edge. `GtkScrollable.get_border` would move that edge under the header (`gtkscrolledwindow.c:2901-2917`), as `GtkColumnView` does (`gtkcolumnview.c:279-291`), but the scrollbar is placed from the same border only when the scrolled window is allocated (`:3238`), and the strip changes without that. The wrapper therefore reports no border |
| Sidebar | nothing extra | `.sidebar-pane` sets `--shade-color` to `--sidebar-shade-color` (`_sidebars.scss:10`), and the cue inherits it |
| Elevation, colour | none | Brief |

The references `plain`, `sidebar` and `boxed-middle` show the three backgrounds.

## The handover

The incoming header pushes the outgoing one up and takes its place.

| Decision | Value | Reason |
|---|---|---|
| Kind | a push, 1:1 with the content | It is no animation. The incoming header is the list's own and moves with the finger, and the copy moves by the same pixels. A crossfade runs on a clock while the finger holds the list, and a swap covers the incoming header's text for `H` px and then changes it under the eye. The HIG has no page on section headers. Its principle is not to distract (`principles.rst:45`), and a header that does anything the finger did not ask for distracts |
| The push starts | when the incoming header's upper edge is `H − 1` px below the top edge. The copy is then at `y = −1` | At `H` the two touch and nothing has moved |
| The swap completes | when the incoming header's upper edge is at 0. The copy is at `y = −H`, the strip is 0, nothing is pinned, and the list shows the header itself | Step 4 above |
| One pixel further | the incoming header is the pinned one, at `y = 0` | Its own widget is 1 px out and the copy covers it |
| The cue | stays on the strip's lower edge and leaves with it | It marks where rows are cut. During the push that is the outgoing header's lower edge, which is also the incoming one's upper edge |
| Headers of unequal height | `H` is the outgoing copy's height for the whole push | The copy is the one that moves |
| Going back | the same positions in reverse. The outgoing section's copy comes down from `y = −H` | One rule, read from the layout |

## States

`tests/reftests/pinned-header/gen-ref.py` writes one reference per row, from stock widgets only:
boxes with the CSS names `listview`, `header` and `row`, so that the stock rules apply unchanged,
and a stock `undershoot-top` for the cue. P56 renders each at 360 × 294 and compares, in light,
dark, `hc`, `hc-dark` and RTL. The gate of the P55 brief renders them at the default size of
`tests/render`, 320 × 120 (`tests/render.c:15`), which shows that they load and nothing more. The
sizes in this file are those of 360 × 294. The list is `.rich-list` unless the row says otherwise:
a header is 42 px high, a row 48 px.

| State | The list | What is seen |
|---|---|---|
| `rest` | at its start | Nothing is pinned. The header of A is the list's own, at 0 |
| `pinned` | 202 px in, inside B | The copy of B at `y = 0`, the cue under it, the rows of B from 42 px down |
| `handover` | 400 px in, the header of C 20 px below the top edge | The copy of B at `y = −22`, a strip of 20 px, the cue at 20 px, the list's header of C from there |
| `plain` | no style class, 150 px in | As `pinned`, on `--view-bg-color`, rows of 22 px |
| `sidebar` | `.navigation-sidebar` on a `.sidebar-pane`, 150 px in | As `pinned`. The pane's colour shows through header and rows alike |
| `refresh-gap` | at its start, the refresh view's 48 px gap open | Nothing is pinned. The header of A lies 48 px lower, with the list |
| `displaced-top` | at its start, displaced 46 px past it | Nothing is pinned. The header of A lies 46 px lower |
| `displaced-end` | at its end, displaced 46 px past it | The copy of D and the cue have left the view with the pane. The header of E is 14 px below the top edge |
| `boxed-first` | look only: a boxed page, 40 px in | The first group's title in a 30 px strip. The card's upper edge is under it and the card is cut straight |
| `boxed-middle` | look only: 120 px in | Rows of the first card pass under its title |
| `boxed-last` | look only: 190 px in | The first card's last row, both lower corners intact, and the next title below |
| `boxed-separate` | look only: `.boxed-list-separate`, 120 px in | Every row is its own card and is cut straight |

`refresh-gap`, `displaced-top` and `displaced-end` are the three rows of
[touch-arbitration.md](touch-arbitration.md), point 4, in the order of its table. The wrapper does
nothing for them: it is inside the pane, and the pane is what moves. `displaced-end` is the only
one in which a held header is seen to travel, and it travels out. The four `boxed-` rows are
signed here for their look and are not built by P56. See "Boxed lists".

## Boxed lists

`.boxed-list` is a rule on `list`, the node of `GtkListBox` (`_lists.scss:520`, `:556`). A
`GtkListView` cannot carry it. A boxed page with sections is a column of list boxes, each under a
title in `.heading`, 6 px apart (`_preferences.scss:6-9`): there is no model with sections, no
header factory and no list that recycles. The mechanism above has nothing to hold on to there, and
P56 does not build it. The HIG names the boxed list for "a short list" (`boxed-lists.rst:9`), which
is the opposite of where a pinned header helps.

The look is decided all the same, so that a later phase chooses nothing about it.

| Decision | Value | Reason |
|---|---|---|
| The corners | the pinned title has none and rounds none. It is a strip of the page across the whole width, and a card is cut straight at its lower edge | What a top bar does to a boxed list that scrolls under it. The card's own 12 px corners are the first and the last row's, and they pass under the strip untouched |
| First section | the card's upper corners go under the strip with the first row | `boxed-first` |
| Last row of a section | keeps both lower corners until it has passed | `boxed-last` |
| `.boxed-list-separate` | the same. Every row is a card, and every card is cut straight | `boxed-separate` |
| The strip | the title in `.heading`, 6 px above and below, 12 px at the sides | 6 px is the group's distance between title and card, and 12 px the page's side margin, so the title does not move when it is pinned |
| Behind it | the page. The content is clipped as above | The same rule as for a list |

## CSS nodes and stylesheet

```
pinned-header                    PrielPinnedHeader
├── listview[.…]                 the app's list
├── listview.pinned[.…]          the copy, with the list's classes
│   ╰── header                   built by the list's header factory
╰── undershoot.top               the cue
```

`src/stylesheet/pinned-header.css`, in whole:

```css
pinned-header > listview.pinned {
  padding: 0;
  margin: 0;
  border: none;
  border-radius: 0;
  box-shadow: none;
}

pinned-header > undershoot.top {
  min-height: 4px;
  box-shadow: inset 0 1px color-mix(in srgb, var(--shade-color) 75%, transparent);
  background: linear-gradient(to bottom,
                              color-mix(in srgb, var(--shade-color) 75%, transparent),
                              transparent 4px);
}

@media (prefers-contrast: more) {
  pinned-header > undershoot.top {
    box-shadow: inset 0 1px color-mix(in srgb, currentColor var(--border-opacity), transparent);
  }
}
```

The cue is a widget of 4 px height across the wrapper's width at `y = strip`, child-visible while
the strip is above 0, and it cannot be targeted. The stock node is 40 px high
(`gtkscrolledwindow.c:199`) and paints in its first 4 px only. The high-contrast line is the
mixin's `$border_color` (`_drawing.scss:67-69`, `_colors.scss:263`). The wrapper sets
`GTK_OVERFLOW_HIDDEN` on itself (`gtkwidget.h:531`), so that a copy on its way out paints nothing
above the list. The provider is bound to the settings as the others are, see `refresh-view.md`.
