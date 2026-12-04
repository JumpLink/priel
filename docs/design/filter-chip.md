# `PrielFilterChip`, specified

A pill that is on or off and may carry a button that takes it away. P88 builds the widget from
this file and chooses nothing. A gap here means stop and report.

Written 2026-12-04 by `paid-opus` with Fable (plan phase P87) from one hand-written version, read
as an input and not copied: `@gjsify/adwaita-extended`'s `FilterChip` with its stylesheet and
story (gjsify `origin/main`), and its one host, Reminder's board. Curlew uses no chip. Every value
comes from [adwaita-vocabulary.md](adwaita-vocabulary.md), section "Chip and pane (read for P87)"
unless another is named. *Measured* means stock widgets under `dev/headless-run` at 360 px wide
with GTK 4.24.2 and libadwaita 1.10.0, font Adwaita Sans 11.

**Kind:** upstream candidate (decision 0009, M2). The chip does not know what a filter is.

## The widget in one paragraph

`PrielFilterChip` is a toggle button in pill shape with a one-line label. Off, it is a raised
button; on, it is filled with the accent colour. A removable chip has a round remove button in its
end cap. The chip reports being switched and being asked to go; it never removes itself, and it
does not lay out its neighbours.

## What it is in HIG terms

The HIG has no chip and no tag pattern. Its nearest pattern is the toggle button: a binary mode
where space is short (`patterns/controls/buttons.rst:22-35`). The chip is that toggle button with
two changes: the pill radius, and an optional second button inside its outline. The precedent for
a small close button inside a focusable item is `AdwTab` (`adw-tab.ui:71-81`).

The TS widget is not a toggle. It is an accent-filled box that can only be removed, and Reminder
shows one for every active filter. This spec makes the chip a toggle as the phase asks. Reminder's
case is a chip that is selected and removable, see decision 2.

## Geometry

All sizes are *measured* on a `GtkToggleButton` with the stylesheet below, and they are what P88's
measuring test holds the widget to.

| What | 100 % text | 200 % text | Where it comes from |
|---|---|---|---|
| chip height | 34 px | 46 px | the stock button: `min-height` 24 px plus 5 px above and below; the label line is 36 px at 200 % |
| side padding | 12 px | 12 px | spacing step 12 |
| end padding when removable | 37 px | 37 px | the 34 px remove button plus step 3 |
| remove button | 34 × 34 px | 34 × 34 px, 6 px from top and bottom | the stock circular button |
| minimum width, plain | 40 px | 54 px | the padding and an ellipsis |
| minimum width, removable | 65 px | 79 px | the same with the end padding |
| "Unread" | 77 px wide | 129 px | label 53 px, 105 px |
| "Assigned to me", removable | 160 px wide | 271 px | label 111 px, 222 px; the button's left edge at 126 px, 237 px |
| radius | 9999 px | 9999 px | the pill family (`.pill`, `.circular`) |

- **The label** is the button label: bold, one line, `ellipsize` end, no markup. It has no
  maximum width of its own. A chip that gets less than its natural width ellipsizes down to the
  minimum in the table; *measured*, a 540 px label in a 336 px line gives a 336 px chip.
- **The remove button** is allocated at the end edge of the chip, centred vertically, at its
  natural size. At 100 % it fills the end cap exactly; the 3 px of the end padding lie between
  it and the label. It does not grow with the text, because a stock circular button does not.
- **RTL** mirrors: the remove button is at the left edge and the 37 px are on the left
  (*measured:* button at x 0, label from x 37).

## The remove button's target

34 × 34 px, the whole height of the chip at 100 % and the full end cap. A press there asks for
removal; a press anywhere else on the chip toggles. The vocabulary has no minimum size for a touch
target (finding 3). The TS widget's 20 px button is dropped: it is a value Adwaita does not have
and a third the area.

## States

Every row has a reference built from stock widgets in `tests/reftests/filter-chip/`, written by
`gen-ref.py` there. P88 renders each state at 360 × 120 and compares, in light, dark, `hc`,
`hc-dark` and RTL. The references are at 100 % text; large text is a measuring test against the
geometry table, not a picture.

| State | Input | Shows |
|---|---|---|
| `unselected` | "Unread", off | a raised pill: 10 % of `currentColor` |
| `selected` | "Unread", on | the accent fill, the label in `--accent-fg-color` |
| `removable` | "Assigned to me", off, removable | the raised pill with the remove button in the end cap |
| `selected-removable` | the same, on | the accent fill, the remove icon in `--accent-fg-color` |
| `selected-focused` | "Unread", on, keyboard focus | the focus ring 1 px outside the fill |
| `insensitive` | one off, one on and removable, both insensitive | both at `--disabled-opacity`, the remove button with them |
| `long` | a label of 71 characters, on, removable, in a plain box | a 336 px chip, the label ending in an ellipsis before the button |
| `row` | four chips in a wrap box | two lines, 6 px between chips and between lines |

Hover and press have no picture. They are the stock rules named in the stylesheet section and a
pointer cannot be put into a reference. The focus ring of an unselected chip is the stock button's
and has no picture for the same reason: the reference could only be the same button.

## CSS nodes and stylesheet

```
filter-chip[.removable]
├── button.toggle.text-button[:checked]
│   └── label
└── button.flat.circular.remove          only when removable
    └── image
```

```css
filter-chip > button.toggle { padding: 5px 12px; border-radius: 9999px; }
filter-chip.removable > button.toggle:dir(ltr) { padding-right: 37px; }
filter-chip.removable > button.toggle:dir(rtl) { padding-left: 37px; }

filter-chip > button.toggle:checked {
  background-color: var(--accent-bg-color);
  color: var(--accent-fg-color);
  box-shadow: none;
  outline-offset: 5px;
}
filter-chip > button.toggle:checked:hover {
  background-image: image(color-mix(in srgb, currentColor 10%, transparent));
}
filter-chip > button.toggle:checked:active { background-image: image(RGB(0 0 6 / 20%)); }
filter-chip > button.toggle:checked:focus:focus-visible { outline-offset: 1px; }
filter-chip > button.toggle:checked + button { color: var(--accent-fg-color); }
```

- **Off** is the stock raised button and gets no colour rule: 10 % of `currentColor`, 15 %
  hovered, 30 % pressed, the inner focus ring, the 1 px inset border under high contrast.
- **On** is what `button.suggested-action` is: the accent role on the background, the overlay of
  an opaque button for hover and press, no shadow, and the opaque button's outer ring, which rests
  at 5 px and sits at 1 px when focused. Colour and width of the ring stay the stock button's.
  The stock `:checked` tint of 30 % is replaced by the fill, not added to it.
- **The remove button** is a stock flat circular button and gets one rule: on a selected chip
  it takes the accent foreground, so its 7 % hover and 16 % press tint the fill in that colour.
- **Insensitive** needs no rule. Both buttons carry the stock disabled filter.
- **High contrast** needs no rule: the unselected chip has the stock border, the selected one is
  an opaque fill as a suggested button is.
- **Physical sides.** GTK CSS has no logical padding, so the end padding is written per direction.
  The TS stylesheet set `padding-left` only and was wrong in RTL.

## Keys

| Key | On | What happens |
|---|---|---|
| Space, Enter, keypad Enter | the chip | toggles `selected`, the stock button activation (`gtkbutton.c:333-336`) |
| Delete, keypad Delete, BackSpace | a removable chip | emits `removed`. The key is consumed |
| Delete, keypad Delete, BackSpace | a chip that is not removable | passes |
| Tab, arrows | the chip | the stock focus movement; the wrap box or box around it decides the order |

The toggle is the chip's one focus stop. The remove button has `can-focus` FALSE, as `AdwTab`'s
close button does, so Tab walks a row chip by chip and not chip, cross, chip, cross. A keyboard
reaches removal by the Delete keys.

**Removal.** `removed` is a request. The chip stays where it is, selected or not, until its host
takes it out; a host may refuse. The chip moves no focus. A host that removes the chip that has the
focus gives the focus to the next chip in the row, to the previous one when it was the last, and to
the control that owns the row when it was the only one.

## A row of chips

The host decides, and the chip has no row type. Two recipes, both *measured* at 360 px with 12 px
margins:

- **Wrap, the default.** An `AdwWrapBox` with `child-spacing` 6 and `line-spacing` 6. Nothing is
  hidden and nothing scrolls sideways. Five chips took three lines and 114 px at 100 %, four lines
  and 202 px at 200 %. In RTL the lines fill from the right.
- **Scroll, where the row may only be one line high.** A horizontal `GtkBox` with spacing 6 in a
  `GtkViewport` whose `hscroll-policy` is `NATURAL`, in a `GtkScrolledWindow` with the policies
  `EXTERNAL` and `NEVER`. Without `NATURAL` the chips are squeezed to their minimum widths and
  nothing scrolls (*measured:* five chips of 62 px, adjustment upper 360; with it 87 to 200 px,
  upper 704).

Wrap is the default because a filter that is on and out of sight is a wrong result the person
cannot explain. Reminder's board scrolls today; P97 decides for it. A wrap box has one fault with
long labels in RTL, finding 5.

## Motion

Priel animates nothing in the chip. Every row is a stock CSS transition or a jump.

| Trigger | Property | From → to | Driver | Clamp | Reduced motion | Animations off |
|---|---|---|---|---|---|---|
| pointer enters, leaves, presses | background | rest ↔ hover ↔ pressed | CSS, 200 ms `$ease-out-quad` (`$button_transition`) | – | runs | jumps |
| `selected` changes | background and colour | raised ↔ accent | the same transition for the background; the colour jumps | – | runs | jumps |
| keyboard focus arrives or leaves | outline | none ↔ ring | CSS, 200 ms `$ease-out-quad` (`$focus_transition`) | – | runs | jumps |
| `removable` changes | end padding, remove button | absent ↔ present | none, the next layout | – | same | same |
| the host removes the chip | the row's layout | n chips → n − 1 | none, the next layout | – | same | same |

A chip leaving does not shrink or fade. The row is the host's, and in a wrap box a shrinking chip
would move every chip after it across lines for the length of the animation.

## API shape

Not an API promise: no `PRIEL_AVAILABLE_IN_*` before v1's API gate. P88 needs these and no more.

| Member | Meaning |
|---|---|
| `label` | the chip's text, plain |
| `selected` | on or off, default off, read and write, notified on every change |
| `removable` | whether the remove button exists and the Delete keys act, default FALSE |
| signal `removed` | the person asked for removal by the button or a key. Never emitted by the chip's own doing |

## Strings

Gettext domain `priel`, English msgid, the German entry in P88's commit. One string:

```
#. Accessible name and tooltip of a chip's remove button; %s is the chip's label
#, c-format
msgid "Remove “%s”"
```

German: `„%s“ entfernen`. The quotes follow the catalogue's `Forget “%s”?`. The TS string "Remove
filter %s" names a filter, which the chip does not know. The label is the host's string.

## Accessibility

- **Role.** The toggle keeps `GTK_ACCESSIBLE_ROLE_TOGGLE_BUTTON` and its `pressed` state, both
  GTK's (`gtktogglebutton.c:334`, `:273`, `:447`). The chip around it is
  `GTK_ACCESSIBLE_ROLE_GENERIC`, not a group: a group would be announced once more for every
  chip. The remove button keeps `GTK_ACCESSIBLE_ROLE_BUTTON`.
- **Names.** The toggle is `labelled-by` its label, so its name is the full text also when the
  label is ellipsized. The remove button's name and tooltip are the string above with the label
  filled in, and follow the label when it changes.
- **Removal without the pointer.** A removable chip's toggle carries
  `GTK_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS` "Delete", which is how assistive technology learns of
  the key. The remove button stays in the accessible tree though it takes no focus.
- **Large text.** The geometry table's 200 % column: 46 px high, the remove button still 34 px
  and centred. The row grows by lines, or scrolls further.
- **RTL.** The chip mirrors as measured above; `window-close-symbolic` has no direction.
- **Reduced motion and animations off.** As the motion table says: nothing of Priel's to reduce.
- **High contrast.** Stock, see the stylesheet section.
- **Keyboard only.** Tab reaches every chip, Space or Enter toggles, the Delete keys remove.

## Findings

1. **No chip in the HIG.** Neither a chip nor a tag is a HIG pattern. The spec builds on the
   toggle button and on `AdwTab`'s close button.
2. **The input's values are not Adwaita's.** Spacing 4, padding 2 and 10, a 20 px button, a 12 %
   hover, `@accent_bg_color` by its old name, `caption-heading` for the label, radius `99px`. The
   chip uses steps 3, 6 and 12, the stock button's 5 px and 34 px, the stock tints and `9999px`.
3. **No touch target in the vocabulary.** As composer finding 6. The remove button is the 34 px
   circular button; whether that is enough inside a chip is for the device review.
4. **No pill metrics in the vocabulary.** `.pill` is `padding: 10px 32px`, a 44 px button made to
   stand alone, and too large for a row of filters. The chip takes the radius from the family and
   the padding from the steps. The raised button's tints (10, 15, 30 %) were missing from the
   vocabulary too and are recorded now.
5. **`AdwWrapBox` in RTL.** *Measured:* with the default `wrap-policy`, a child whose natural
   width is larger than the line is placed at x 348 in a 360 px window in RTL, outside the window.
   LTR is right (x 12), and `ADW_WRAP_MINIMUM` is right in both directions. A host whose labels
   can be longer than a line sets `ADW_WRAP_MINIMUM` or scrolls.
6. **A scrolling row needs `NATURAL`.** See "A row of chips".
7. **The TS chip is not a toggle,** and has no keys and no RTL padding.

No value was added: nothing in `src/stylesheet/tokens.css`, no preset field.

## Follow-ups for other phases

- **P88.** The widget, the stylesheet rules above, the string with its German entry, the
  references' test-side `.ui` files, a measuring test for the geometry table at 100 % and 200 %
  and in RTL, a key test for the table, and a demo page with a wrapping and a scrolling row.
- **P97.** Reminder's board: chips for active filters are selected and removable, and the board
  treats `selected` going off as it treats `removed`. Wrap or scroll is decided there.
- **By hand, upstream.** Finding 5 goes into an issue in our repository for Pascal to file.
- **Device review.** Finding 3.

## Decisions for sign-off

1. **A toggle button in pill shape, built on `GtkToggleButton`.** Recommended. The alternative is
   the TS widget, a box that is always on and can only be removed.
2. **No third mode for a chip that can only be removed.** Recommended: such a chip is selected and
   removable, and switching it off is the host's cue as much as `removed` is. The alternative is a
   property that makes the chip's body inert, which gives a focus stop that does nothing.
3. **Stock button height, 34 px, with 12 px at the sides.** Recommended. The alternative is the
   TS chip's small pill of about 24 px, which no thumb hits and no stock button matches.
4. **On is the accent fill with the suggested button's hover, press and ring.** Recommended. The
   alternative is the stock `:checked` tint of 30 %, which reads as pressed, not as chosen.
5. **The remove button is the 34 px flat circular button in the end cap.** Recommended. The
   alternative is the 20 px button of the input.
6. **The remove button takes no keyboard focus; the Delete keys and BackSpace remove.**
   Recommended, as `AdwTab`. The alternative is a second focus stop in every removable chip.
7. **`removed` is a request; the host removes and moves the focus.** Recommended. The alternative
   is a chip that unparents itself, which a host cannot refuse.
8. **The host lays the row out; wrapping is the default recipe.** Recommended. The alternative is
   a row widget of Priel's own with a wrap-or-scroll property.
9. **Nothing animates beyond the stock transitions.** Recommended. The alternative is the tab
   strip's 200 ms `ADW_EASE` for a chip leaving.
10. **The string is "Remove “%s”".** Recommended. The alternative is "Remove filter %s".
11. **The chip is `GENERIC`, the toggle a toggle button.** Recommended. The alternative is a group
    per chip.

## What libadwaita would have to accept

A new widget for a pattern the HIG does not have, so the HIG would have to gain a chip or tag
page first. The stylesheet would gain a button variant with the pill radius at the stock button
height, between today's `.pill` and `.circular`, and a `:checked` state drawn in the accent role,
which libadwaita so far keeps for `.suggested-action`. The remove button reuses `AdwTab`'s
arrangement and adds nothing. Finding 5 is a fix libadwaita needs with or without the chip.

Signed off: 2026-12-04 (orchestrating session, by delegation per 0008: all eleven as recommended; the 34 px remove button goes to the device review)
