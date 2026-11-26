# `PrielSwipeBin`, specified

The spec for swipe actions on rows. P14 builds the widget from it and chooses nothing: no distance,
no transition, no string. A gap here means stop and report.

Written 2026-11-26 by `paid-opus` with Fable (plan phase P13). Values come from
[adwaita-vocabulary.md](adwaita-vocabulary.md), the arbitration with the back swipe from
[decision 0001](../decisions/0001-back-swipe-vs-row-swipe.md), which is provisional until the
device review in P16. Numbers marked *measured* come from renders of the references below under
`dev/headless-run` at 360 × 320 on 2026-11-25 and 2026-11-26, and from `AdwSpringAnimation` asked
for its values on the same days. No widget exists yet, so nothing here was measured on one.

## The widget in one paragraph

The bin wraps a row's content and gives the row up to two actions, one per side. A finger that
moves sideways slides the content 1:1. In the strip the content has left lies the action's colour
with its icon, fixed at the row's edge. Past the arm distance the icon goes to full strength, and
a release there commits. Then the content either springs back, or it leaves and the row closes,
and the action runs when that movement has ended. A release before the arm distance springs back
and nothing happens. There is no resting open state and there are no buttons to tap. Every action
a swipe can trigger is also in the row's menu, and the bin hands the app the menu model for it.

## Geometry

| Decision | Value | Reason |
|---|---|---|
| What moves | the content node, allocated with a horizontal translation of `offset`. The bin's own size and place never change while the content slides | Only a transform leaves the child's layout alone, so labels do not re-ellipsize while a finger moves them |
| Offset | whole pixels, from 0 to the bin's width, on the side that opened | `AdwBottomSheet` rounds every position (`adw-bottom-sheet.c:630`). The content follows 1:1, there is no resistance and no rubber band: at the far end it is gone and nothing lies beyond |
| Sides | the start action lies at the start edge and shows when the content moves towards the end. The end action is its mirror | The icon appears where the finger came from, and the same movement that reveals it carries the content away |
| One side per gesture | the side is fixed at the claim. A finger that comes back past where the content rests holds the offset at 0, and the other side stays shut for the rest of the touch | Decision 0001: a reversal cancels and never commits the opposite action. The content is still where the finger is whenever the finger is on the open side |
| Arm distance | `ebb_is_armed (offset, width, preset)`, which is max(72 px, 35 % of the bin's width) of visible offset: 126 px at 360, 203 px at 580, 263 px at 750 | Concept §8.1 and the preset, unchanged. 72 px is the pull-to-refresh distance, so the thumb learns one number for narrow rows |
| Request | the content's, with the content node's padding. During the collapse the height is scaled, see M8 | A row with a bin measures like the same row without one. *Measured:* message rows stay 75 px, tide rows 54 px |
| Clip | `gtk_widget_set_overflow (bin, GTK_OVERFLOW_HIDDEN)`, set once at construction | Sliding content must not draw over the neighbouring rows or the list's edge, and the clip is what rounds the strip, see "Corners" |

## Hosting a bin in a row

`list > row` has 2 px of padding, so a bin inside a stock row leaves a rim the strip cannot reach.
libadwaita solves the same problem for sidebar rows with a context menu: `.navigation-sidebar >
row { padding: 0 }`, and the padding returns on the row's child (`_sidebars.scss`, with the
comment that the edges would otherwise be unclickable). The bin follows that pattern with a style
class on the list.

| Host | Classes on the list | What the stylesheet does |
|---|---|---|
| plain `GtkListBox` | `flush-rows` | row padding 0, content node padding 2 px |
| boxed list | `boxed-list flush-rows`, or `boxed-list-separate flush-rows` | the same. Separator, radius and focus ring stay on the row |
| rich list | `rich-list flush-rows` | row padding 0 and min-height 0. The content node gets `.rich-list`'s `8px 12px` and `min-height: 32px`, the child box its `border-spacing: 12px` |
| `GtkListView` item | the same classes on the list view | the same rules under `listview`. The bin is the list item's child |

The bin is the row's direct child. A swipe row in a `GtkListBox` is a `GtkListBoxRow` whose child
is the bin. `AdwActionRow` is itself the row and cannot be wrapped, so its look comes from the
child: a box with 12 px side margins and 50 px minimum height, as the boxed references build it.

`flush-rows` is one class for every list whose rows hand their padding to a child. It names what
the list does and not the widget inside, so the context menu holder from P17 can use it too.

### Corners

A boxed list rounds the row: the top corners of the first, the bottom corners of the last, all
four in `.boxed-list-separate`. The bin takes that radius with `border-radius: inherit`, and its
`overflow: hidden` clips the strip to it (GTK clips children to the rounded padding box,
`gtkwidget.c:12217`). Both are public. No rule names a corner, so first, middle, last and only
row need no cases.

*Measured* in `boxed-exiting-end`, light: the four outer corner pixels of the list, `(13,25)`,
`(346,25)`, `(13,186)` and `(346,186)`, show window colour and shadow, the strip's centre is
`(224,27,36)`, and the separator at `(180,78)` is intact at `(237,237,238)`. Without the
`inherit` rule all four corners are `(224,27,36)`. `boxed-only-exiting-end` and
`separate-exiting-end` keep clean corners the same way. The focus ring is the row's own outline.
The bin clips its children, never its parent, so the ring is untouched.

## The action strip

| Decision | Value | Reason |
|---|---|---|
| Where the colour lies | only in the strip the content has left: an action node as wide as the offset, at the edge of its side. Nothing lies under the content | `--card-bg-color` is translucent in dark, so a layer under the content would tint every boxed row at rest. *Measured* in dark: the card is `(52,52,55)` at rest and beside a strip alike |
| When the node exists | from the claim until the bin is at rest again. At rest the bin has one child node | A row at rest costs what a row without a bin costs |
| Roles | `PRIEL_SWIPE_ROLE_ACCENT` (default), `_DESTRUCTIVE`, `_SUCCESS`, `_WARNING`. The node carries `.destructive`, `.success` or `.warning`, and no class for accent | The concept's four. Each rule sets `--<role>-bg-color` under `--<role>-fg-color`. `error` is left out: it draws like destructive and names a state, where a swipe names an action |
| Icon | the action's `icon-name`, 16 px symbolic, in the role's foreground colour, centred vertically | The stylesheet's icon size. GTK picks an icon's `-rtl` variant by itself (`gtkicontheme.c:2196`) |
| Icon place | fixed, 14 px from the row's edge on its side. In a rich list 12 px | 14 px is where an `AdwActionRow` prefix starts (2 px row padding and 12 px header margin). In a rich list the avatar starts at 12 px, and the row's neighbours win. The concept's 18 px came from the TypeScript widget and has no source in Adwaita |
| Fixed or travelling | fixed. The content uncovers it | It is the same idea as pull to refresh: the indicator lies still and only content moves. A travelling icon would be a second moving thing, and it would move away from the edge the thumb is at |
| Strip narrower than 14 + 16 px | the strip clips the icon. At offset 20 the half next to the edge shows | Nothing pops in. The icon is uncovered like everything else under the content |
| Text in the strip | none | The strip is 16 px of icon at the arm distance of a narrow row. The title lives in the menu |

### Armed

Before the arm distance the icon is at `--dim-opacity`. Armed, the bin carries `.armed` and the
icon goes to full opacity over 200 ms with `cubic-bezier(0.25, 0.46, 0.45, 0.94)`. That is the
curve of rows, buttons and focus rings, 154 uses in the stylesheet. The concept's "ease-out" is
the backdrop transition and has 18 uses, all for unfocused windows. The value never enters C: the
widget toggles the class.

Under high contrast `--dim-opacity` is 90 %, and a step from 90 to 100 does not read. There the
icon waits at `--disabled-opacity`, 40 %, so the step is 40 to 100. This is the rule of
[refresh-view.md](refresh-view.md), "Armed", word for word, and both specs change together or not
at all. `--disabled-opacity` is Adwaita's cue for "not available yet", which is what an unarmed
action is.

The colour of the strip does not change when armed. A strip that turned red only past the
threshold would hide what the swipe is about to do until it is nearly done.

## States

Every row has a reference built from stock widgets in `tests/reftests/swipe-bin/`. P14 renders
the widget into each state through its seam at 360 × 320 and compares, in light, dark, `hc`,
`hc-dark` and RTL. In RTL start and end swap sides and nothing else changes. The rich-list states
move the second message row, the boxed states move every row.

| State | Seam input | Shows |
|---|---|---|
| `rest` | offset 0 | the child alone. No action node |
| `peek-start` | start side, offset 20 | a 20 px accent strip at the start edge. The icon's first 8 px show, the content covers the rest |
| `below-start` | start side, offset 48 | the whole icon at `--dim-opacity`, 12 px from the edge, not armed |
| `armed-start` | start side, offset 180 | half the width. `.armed`, the icon at full opacity |
| `exiting-start` | start side, offset 360 | the content has left. The strip fills the row |
| `peek-end` | end side, offset 20 | the mirror of `peek-start` in the destructive colour, strip at x 340 to 359 |
| `below-end` | end side, offset 48 | the mirror of `below-start`, icon at x 332 to 347 |
| `armed-end` | end side, offset 180 | the mirror of `armed-start` |
| `exiting-end` | end side, offset 360 | the mirror of `exiting-start` |
| `collapsing` | end side, exited, collapse at 0.6 | the row is 30 px high, 0.4 of its 75 px. The strip fills it, the icon stays centred |
| `boxed-rest` | boxed list of three, offset 0 | a stock boxed list. Nothing tells that the rows hold bins |
| `boxed-below-start` | boxed list, every row start side, offset 48 | first, middle and last corner on the start side, icon 14 px from the edge |
| `boxed-below-end` | boxed list, every row end side, offset 48 | the same on the end side |
| `boxed-exiting-end` | boxed list, every row end side, offset 336 | all four outer corners rounded, both separators visible |
| `boxed-only-exiting-end` | boxed list of one, end side, offset 336 | one row with four rounded corners |
| `separate-exiting-end` | `.boxed-list-separate`, every row end side, offset 336 | every row rounded on all corners |
| `plain-below-end` | plain list, every row end side, offset 48 | the strip reaches the row's edge, no rim |
| `roles` | boxed list of four, start side, offset 48, one role each | accent, destructive, success and warning, each with its foreground on the icon |

Notes on the references:

- The bin is a `GtkOverlay` with `overflow: hidden` and the class `bin`. The content box is its
  child and carries `content`, so in a reference the content node and the child are one widget.
  The strip is an overlay child with the class `action`, as wide as the offset.
- A reference cannot transform a widget. It shifts the content with a negative margin on one side
  and the same positive margin on the other, per direction of text. The pixels are the same.
- The reference CSS holds the stylesheet below under those class names, the `list` half of each
  selector only, and the margins of its state.
- P14's test files keep each reference's child subtree and replace the overlays by the widget.

## CSS nodes and stylesheet

```
swipe-bin[.armed]
├── widget.action[.destructive|.success|.warning]   only while the bin is not at rest
│   └── image                                       GtkImage, the action's icon-name
└── widget.content
    └── <child>
```

The action node is a private widget with `overflow: hidden` and no minimum width. The bin
allocates it the vacated strip. It places its image at the image's natural size against the row's
edge, so the image is never allocated less than it asks for, and the node's clip cuts what does
not fit. The content node is a private widget too: it holds the padding, and it is what the bin
translates.

```css
list.flush-rows > row,
listview.flush-rows > row { padding: 0; }

list.flush-rows > row > swipe-bin,
listview.flush-rows > row > swipe-bin { border-radius: inherit; }

list.flush-rows > row > swipe-bin > .content,
listview.flush-rows > row > swipe-bin > .content { padding: 2px; }

list.flush-rows.rich-list > row,
listview.flush-rows.rich-list > row { min-height: 0; }

list.flush-rows.rich-list > row > swipe-bin > .content,
listview.flush-rows.rich-list > row > swipe-bin > .content {
  padding: 8px 12px;
  min-height: 32px;
}

list.flush-rows.rich-list > row > swipe-bin > .content > box,
listview.flush-rows.rich-list > row > swipe-bin > .content > box { border-spacing: 12px; }

swipe-bin > .action {
  background-color: var(--accent-bg-color);
  color: var(--accent-fg-color);
}

swipe-bin > .action.destructive {
  background-color: var(--destructive-bg-color);
  color: var(--destructive-fg-color);
}

swipe-bin > .action.success {
  background-color: var(--success-bg-color);
  color: var(--success-fg-color);
}

swipe-bin > .action.warning {
  background-color: var(--warning-bg-color);
  color: var(--warning-fg-color);
}

swipe-bin > .action > image {
  margin: 0 14px;
  opacity: var(--dim-opacity);
  transition: opacity 200ms cubic-bezier(0.25, 0.46, 0.45, 0.94);
}

list.flush-rows.rich-list > row > swipe-bin > .action > image,
listview.flush-rows.rich-list > row > swipe-bin > .action > image { margin: 0 12px; }

@media (prefers-contrast: more) {
  swipe-bin > .action > image { opacity: var(--disabled-opacity); }
}

swipe-bin.armed > .action > image { opacity: 1; }
```

These are all the rules. They live in `src/stylesheet/swipe-bin.css`. The library has one loader
for the stylesheets of all its widgets: one provider per display at
`GTK_STYLE_PROVIDER_PRIORITY_THEME`, where libadwaita adds its own, so an app's and a user's CSS
still win. The loader binds the provider's `prefers-contrast`, `prefers-color-scheme` and
`prefers-reduced-motion` to the settings, or the media query above never matches. Whichever of
P14 and P21 comes first builds the loader, and the other adds its file. The wording is the same
in [refresh-view.md](refresh-view.md).

Every selector that takes padding from a row is more specific than libadwaita's (`list > row`,
`.rich-list > row`), so the order of the providers does not matter. The role rules set both
colours themselves. libadwaita's `.success` and `.warning` remap `--accent-*` for their subtree
and the stylesheet has no `.destructive` of that kind, so a rule per role is the one form that
covers all four.

## The gesture

| Decision | Value | Reason |
|---|---|---|
| Devices | touchscreen and touchpad. A mouse drag moves nothing: `ebb_swipe_tracker_set_mouse_enabled (tracker, FALSE)`, and no property turns it on | `AdwSwipeTracker:allow-mouse-drag` defaults to FALSE (`adw-swipe-tracker.c:1243`). A mouse drag on a row selects text or drags the row, and the pointer has the menu |
| Tracker | one `EbbSwipeTracker` on the bin, horizontal, with `priel_adwaita_preset ()` exactly as it is, extent the bin's width, reversed when the bin's direction is RTL | Decision 0001. `AdwNavigationView` reverses its own tracker the same way, so a swipe towards the end means the same thing to both |
| When the directions are set | when a finger lands and when a touchpad scroll begins: at `drag-begin` of a touch-only probe gesture and at `scroll-begin` of a probe scroll controller. The bin adds both before it creates the tracker | The prototype's `probe_begin_cb`. The answer has to be there before the tracker can claim, and it can differ from one touch to the next |
| A side opens when | its action is set, the action's `enabled` is TRUE and its `action-name` is set. Otherwise the direction is disabled for the tracker, nothing moves, and the sequence is denied | A side without an action is never claimed, so a back swipe or a carousel above the list still gets the touch |
| Against the back swipe | rule 1 of decision 0001, automatic: if an ancestor `AdwNavigationPage` has `can-pop` and `adw_navigation_view_get_previous_page` returns a page for it, the start side does not open for this touch | Provisional until P16. On a root page both sides work. The check is public API on both ends |
| Claim | the tracker's own. Touch: 16 px of travel, at least as much sideways as up or down, in an enabled direction. Touchpad: the first scroll event that is at least 1.2 times as horizontal as vertical | `AdwSwipeTracker`'s numbers, from the preset. A sequence the tracker rejects scrolls the list as stock |
| Claim travel | swallowed. The offset counts from where the finger was at the claim: the first `update` after `begin` sets the origin. A touchpad has nothing to swallow, its offset starts at 0 | `AdwSwipeTracker` does it (`adw-swipe-tracker.c:743`). Ebb counts from touch-down, so without this the content would jump 16 px at the claim |
| Side | the direction of the claim decides it, and it stays until the bin is at rest | See "One side per gesture" |
| Offset | `CLAMP (travel since the origin towards the open side, 0, width)`, rounded to whole pixels | The prototype's `r->offset = MAX (offset, 0)` |
| Reversal | never opens the other side. The bin never calls `ebb_settle_direction`, so the preset's `flick_reverses` stays TRUE for the widgets that page, and the bin does not read it | Decision 0001 without touching Ebb's Adwaita preset. A carousel wants a flick to turn the page back. A row wants it to cancel |
| Decision at release | `ebb_decide (offset, velocity towards the open side, width, device, preset)`. At 300 px/s or more (touchpad 600 units/s) a flick towards the open side commits and a flick back cancels, at any offset above 0. Slower than that, armed commits and anything else cancels | Concept §8.1: armed, or earlier on a flick in the same direction. The vectors are Reminder's and are tested in `behaviour/` |
| Touchpad release | the tracker's `end` at `scroll-end`, decided the same way | One decision for both devices |
| Haptics | `armed` once per gesture, at the first crossing of the arm distance. `commit` at a committing release. Nothing on a cancel. At P06's default strengths | The prototype: the flag resets at `begin`, so going back and forth across the threshold changes the icon each time and ticks once |
