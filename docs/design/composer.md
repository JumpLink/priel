# `PrielMessageEntry` and `PrielComposerBar`, specified

The field a message is written in and the rounded bar that holds it, a slot on either side and one
action button. P42 builds the two widgets from this file and chooses nothing. A gap here means stop
and report.

Written 2026-12-04 by `paid-opus` with Fable (plan phase P41) from two hand-written versions, both
read as inputs and neither copied: `@gjsify/adwaita-extended`'s `ChatEntry`, `ComposerBar`,
`ChatActionButton` and `chat-entry-rules` (gjsify `origin/main`), and Lotsman's
`packages/widget/src/composer.ts`. Every value comes from
[adwaita-vocabulary.md](adwaita-vocabulary.md), section "Composer (read for P41)" unless another
is named. *Measured* means stock widgets under `dev/headless-run` at 360 px wide with GTK 4.24.2
and libadwaita 1.10.0, font Adwaita Sans 11.

**Kind:** upstream candidate (decision 0009, M1). Neither widget knows what a message, a chat or
an agent is.

## The widgets in one paragraph

`PrielMessageEntry` is a multi-line text field that is one line high when empty, grows with its
text up to five lines and scrolls after that. It draws a hint while it is empty and reports a
submit on Enter. `PrielComposerBar` is a card that holds one message entry, a start slot, an end
slot, one action button and a status line under them. The entry works without the bar; the bar
does not work without its entry.

## Two types

Two types, and the bar creates its own entry. The bar exposes the entry read-only and has no way
to replace it: the focus ring, the action's sensitivity and the status line's relation all depend
on that one entry.

A host that wants a bare growing field (an inline reply, a note under a row) uses the entry alone
and gets no card. One type with optional slots would hand that host a card it has to undo. A bar
with a settable child could not promise the ring or the accessible relations.

`ChatActionButton` does not become a type (decision 0006). The button is a private `GtkButton` of
the bar.

## Geometry

### The entry

`PrielMessageEntry` holds a `GtkScrolledWindow` (horizontal policy `NEVER`, vertical policy
`EXTERNAL`, `propagate-natural-height` TRUE) around a `GtkTextView` (`wrap-mode` `WORD_CHAR`,
class `inline`), and a hint label drawn over both.

**A line is measured, never assumed.** The line height is the y range of the text view's first
line (`gtk_text_view_get_line_yrange` at the start iter), read again whenever the text view's font
or text scale changes. *Measured:* 18 px at 100 % and 35 px at 200 %. A fresh Pango layout of the
same widget reports 36 px at 200 %, one more than the pitch the text view lays out with, so the
layout is not the source.

`chat-entry-rules.ts` has `LINE_HEIGHT` 22 and `ENTRY_PADDING` 12. Both stay behind as that
package's numbers: 22 px is no line of Adwaita Sans at any scale, and at 200 % it would cap the
field at three lines while calling them five.

| Quantity | Rule | 100 % | 200 % |
|---|---|---|---|
| line | measured | 18 | 35 |
| inset above and below the text | `max (6, ceil ((34 − line) / 2))` | 8 | 6 |
| inset at the sides of the text | 6 | 6 | 6 |
| floor (`min-content-height`) | `min-lines × line + 2 × inset` | 34 | 47 |
| cap (`max-content-height`) | `max-lines × line + 2 × inset` | 106 | 187 |

34 px is the minimum height of a `GtkEntry` and of a circular button, so an empty entry is as high
as the entry and the button next to it. The inset centres one line in those 34 px and never falls
under 6 px, the smallest spacing step that still keeps a descender off the edge. The insets are
the text view's four margins, so they scroll with the text and the last line can scroll clear of
the edge.

`min-lines` defaults to 1 and `max-lines` to 5. Both are at least 1, and `max-lines` is raised to
`min-lines` when it is smaller, as `entryHeightRange` does. *Measured* with 1 and 5: the field is
34, 52, 106 and 106 px high with 1, 2, 5 and 9 lines at 100 %, and 47, 82, 187 and 187 px at
200 %.

The floor is the entry's minimum height and the cap its natural maximum. A host that has less
than the natural height gives less and the field scrolls sooner. It never overflows its host.

### Why the hint is drawn

`GtkTextView` has no `placeholder-text` property. *Measured:*
`g_object_class_find_property` finds none on `GtkTextView` and one on `GtkEntry`, on GTK 4.24.2 as
Lotsman found on 4.22.5. The hint is therefore a `GtkLabel` in the entry's overlay:

- class `dimmed`, the class `GtkEntry`'s own placeholder extends;
- `can-target` FALSE, so a press on it reaches the text view under it;
- `xalign` 0, aligned to the top, one line, ellipsized at the end;
- top margin equal to the inset, start and end margin 6. *Measured:* its first glyph lies on the
  first glyph of typed text, at both scales.

The hint shows while the buffer has no character **and** no preedit is in progress, which is
`GtkText`'s own rule. Whitespace counts as a character: a field holding a space shows no hint.
Both inputs looked only at the buffer, so a hint stayed under the first composed syllable of an
input method. The entry listens to `GtkTextView::preedit-changed` for the second half.

The default hint is "Message". A host sets its own or sets none.

### The bar

```
┌ card, padding 6 ─────────────────────────────────────────┐
│ [start slot] 6 [ message entry, expands ] 6 [end slot] 6 (●) │   row
│                         6                                │
│ ┄6┄ status line, .caption, wraps ┄6┄                     │   only when set
└──────────────────────────────────────────────────────────┘
```

- **Surface.** The bar carries the style class `card` itself, with the card's 12 px radius and
  shadow and nothing of its own on top. No second radius: Lotsman's frame widened it, and that
  goes.
- **Padding 6, spacing 6** in the row and between the row and the status line, as `.toolbar` has.
  The inputs used 2, 4 and 8 px, none of them a spacing step.
- **The text starts 12 px inside the card:** 6 of padding and 6 of text margin. 12 is the card's
  radius, so the first glyph clears the corner. The status line has 6 px at its sides and starts
  on the same vertical line.
- **Height.** *Measured:* 46 px with an empty entry at 100 %, the height of Adwaita's bottom bar,
  and 59 px at 200 %. With a one-line status it is 69 px at 100 %.
- **Width.** The entry expands; the slots and the button take their natural width. *Measured:*
  the bar's minimum width without slot children is 64 px.
- **No margin of its own.** The host places the bar. Hosted as the bottom bar of an
  `AdwToolbarView` it gets 12 px at the sides and below and 6 px above, and every reference draws
  it so. An `AdwClamp` around it is the host's choice too.

A press on the card that hits no child moves the keyboard focus to the text, as a press on a
`GtkEntry`'s padding does. The bar's own `grab_focus` does the same.

## Slots

The bar has a start slot before the entry and an end slot between the entry and the action
button. Each is a horizontal box with 6 px spacing that the host appends widgets to. The intended
children are flat circular buttons, 34 px, like the action button.

Both slots and the action button are aligned to the **bottom** of the row. The entry grows
upwards from a bar that is anchored below, so everything a thumb has learned the place of stays
where it was while the text grows. Lotsman put its controls on a second line under the entry. That
costs a line of height in every state to solve the same problem, and it goes.

An empty slot takes no room and adds no spacing.

## The action button

One `GtkButton`, class `circular`, 34 × 34 px at every text scale (*measured*), at the end of the
row on the bottom line. The host describes an action; the bar changes the button's content. It
never holds two buttons and shows one, because a swap must not move the keyboard focus or the
pointer's target.

An action is four things that are always set together:

| Part | Goes to |
|---|---|
| icon name | the button's icon |
| label | the tooltip **and** the accessible name. Never empty |
| role: suggested, destructive or plain | the class `suggested-action`, `destructive-action` or neither |
| enabled | the button's sensitivity |

The classes are Adwaita's and take their colours from the accent and destructive roles. A
suggested button is filled with `--accent-bg-color`. A destructive button is `--destructive-color`
on a 15 % tint of itself, not a filled red. The bar has no colour of its own.

**The default action is Send:** icon `go-up-symbolic`, label "Send", suggested. It is sensitive
exactly while the entry has submittable text, and activating it submits as Enter does. A host that
swaps in another action (stop a running reply) gets that action's activation instead, and Enter in
the entry still submits. The text is untouched by a swap.

### Press and hold

*Added 2026-12-09, owner-directed (Lotsman's voice button: tap switches the voice mode, hold talks).*
A host's action is a tap, or with `action-hold` a **press and hold**. The button, its size, its
place and its classes are the same; only what a pointer or a touch does on it differs:

| Input on a press-and-hold action | Result |
|---|---|
| pointer or touch goes down on the sensitive button | `action-pressed`, at once; the button shows as pressed (`:active`) |
| it comes up, on the button or anywhere else | `action-released (held_ms)`, the time between the two in milliseconds |
| the press is taken away (another gesture, the windowing system) | `action-cancelled`, no release |
| Space or Enter on the focused button | `action-activated`, as for a tap action |
| the action stops being press-and-hold while pressed | the press under way still ends with its release or cancellation |

**The bar has no timer and no threshold.** It reports the press the moment it happens, because a
host that records while the button is held must start on the press; whether `held_ms` was a tap
is the host's decision on release. A pointer press on a press-and-hold action never emits
`action-activated`: while the action holds, the button's own click gesture is switched off and
the bar's gesture is the only one on it. Leaving both on does not work — the button's gesture
claims the press too, which denies the bar's, so the press is reported and cancelled at once
(measured with a real pointer on 2026-12-09). The default Send is never press-and-hold, whatever
`action-hold` says.

`go-up-symbolic` because it exists and has no direction. *Measured:* `send-symbolic`,
`arrow-up-symbolic` and `paper-plane-symbolic` are not in the icon theme. `mail-send-symbolic` is,
but it says mail in an app that may not be one, and it points to the end without an `-rtl`
variant. `ChatActionButton` took the suggested class off for Stop and had no destructive form;
Lotsman's destructive Stop is kept.

## The status line

A `GtkLabel` under the row: class `caption`, `xalign` 0, wrapping, plain text (never markup),
hidden while its text is empty. It is the one place for what the bar has to say: why the action is
disabled, that a reply is running, that a send failed. Lotsman's single merged line is kept over
a separate reason in the button's name.

## States

Every row has a reference built from stock widgets in `tests/reftests/composer/`, written by
`gen-ref.py` there. P42 renders each state at 360 × 240 and compares, in light, dark, `hc`,
`hc-dark` and RTL. In RTL start and end swap sides and nothing else changes. The references are at
100 % text; large text is a measuring test against the geometry table, not a picture.

| State | Input | Shows |
|---|---|---|
| `empty` | no text | the hint, Send insensitive. The bar is 46 px high |
| `one-line` | "On my way" | no hint, Send sensitive. Same height |
| `grown` | three lines | the bar is 36 px higher, the button on the bottom line |
| `capped` | eight lines, scrolled to the first | five lines, the bottom edge shaded by the undershoot |
| `focused` | one line, the text has the keyboard focus | the focus ring on the card |
| `other-action` | one line, a destructive action swapped in | the same button place, destructive colours, the text kept |
| `status` | no text, a status text | the status line under the row |
| `slots` | three lines, one child in each slot | both children and the button on the bottom line |
| `insensitive` | one line, the bar insensitive | text and button at `--disabled-opacity` |
| `entry-empty` | an entry alone, no text | the hint and no card |
| `entry-grown` | an entry alone, three lines | three lines and no card |

## CSS nodes and stylesheet

```
composer-bar.card[.focused]
├── box.row
│   ├── box.start                 the host's children
│   ├── message-entry
│   ├── box.end                   the host's children
│   └── button.circular.image-button[.suggested-action|.destructive-action]
└── label.status.caption

message-entry
├── scrolledwindow.undershoot-top.undershoot-bottom
│   └── textview.inline
└── label.hint.dimmed
```

```css
composer-bar { padding: 6px; }
composer-bar > box.row,
composer-bar > box.row > box { border-spacing: 6px; }

composer-bar.focused {
  outline: 2px solid color-mix(in srgb, var(--accent-color) 50%, transparent);
  outline-offset: -1px;
}

message-entry:disabled { filter: opacity(var(--disabled-opacity)); }

@media (prefers-contrast: more) {
  composer-bar.focused { outline-color: color-mix(in srgb, var(--accent-color) 80%, transparent); }
}
```

- **The ring.** A card has Adwaita's focus ring at offset −1 px, but only for a focus on the card
  itself. The text has the focus, not the card, so the bar sets `focused` on itself while its text
  view has the keyboard focus, as `AdwEntryRow` does on its row. Width, offset, colour and the
  high-contrast colour are the stock ring's. The outline's 200 ms transition comes with the card
  rule. The button and slot children keep their own rings, and the bar is not `focused` for them.
- **`inline`** makes the text view transparent and lets it inherit the card's colour, so the
  card shows through in light and in dark, where `--card-bg-color` is translucent.
- **Insensitive.** `inline` also takes the stock disabled colour away, so the entry dims itself
  with the filter a `GtkEntry` uses. An insensitive entry is not editable and shows no caret.
- **The undershoot classes** are always set. They draw only at an edge that has text scrolled
  past it, which happens only at the cap.
- **High contrast** needs nothing more: the card draws its own 1 px border ring.

## Scrolling policy

Vertical policy `EXTERNAL`, verified. *Measured* on GTK 4.24.2, an empty text view in a scrolled
window with `propagate-natural-height`:

| Policy | Minimum height | Natural height |
|---|---|---|
| `AUTOMATIC` | 58 | 58 |
| `ALWAYS` | 58 | 58 |
| `AUTOMATIC`, `overlay-scrolling` FALSE | 58 | 58 |
| `NEVER` | 18 | 18 |
| `EXTERNAL` | 0 | 18 |

The TS widget's recorded 58 px still holds. `GtkScrolledWindow` adds the scrollbar's minimum
length to its own request for every policy that may show a bar (`gtkscrolledwindow.c:933-936`,
`:1947-1955`), whether or not the bar is an overlay. A one-line field cannot exist under
`AUTOMATIC`; Lotsman left the default and got a two-line floor for it. `NEVER` cannot scroll at
all. `EXTERNAL` keeps the adjustment and the kinetic scrolling and requests nothing for a bar.

No scrollbar is drawn. At the cap the undershoot shades the edge that hides text, and the caret is
kept in view by the text view itself. A phone-sized field of five lines has no room for a bar
that a thumb could use.

## Keys

The table is `entryKeyAction`'s, row for row. Enter is `GDK_KEY_Return`, `GDK_KEY_KP_Enter` or
`GDK_KEY_ISO_Enter`. Alt is `GDK_ALT_MASK`; Super is `GDK_SUPER_MASK` or `GDK_META_MASK`, the
function's `meta`. The rows are tested in this order, so Alt+Shift+Enter passes.

| Key | Modifiers | Action | What happens |
|---|---|---|---|
| not Enter | any | pass | the text view handles it |
| Enter | Alt or Super, with or without others | pass | not handled: the window and the input method get it |
| Enter | Shift, Ctrl or both, no Alt or Super | newline | the selection is deleted and one `\n` inserted, as one user action |
| Enter | none | submit | see below. The key is consumed and inserts nothing |

Two guards stand before the table and are not in the function, because it has no access to them:

- **The input method first.** The entry offers every key press to the text view's input method
  (`gtk_text_view_im_context_filter_keypress`) and reads the table only when the method did not
  take it. An Enter that confirms a composed word submits nothing.
- **Not editable, no action.** An entry that is insensitive or not editable passes every key.

**Submit** follows `submittableText`. Text that is empty or only whitespace submits nothing: the
key is consumed and nothing else happens. Otherwise the entry emits `submit` with the text
**untrimmed**. The entry does not clear itself. The host clears it once it has taken the message,
so a send the host refuses (no connection) loses nothing.

**Tab.** `accepts-tab` is FALSE by default: Tab leaves the field for the action button, and a
keyboard user is never caught in it. `ChatEntry` did this; Lotsman left it TRUE so that Tab
inserts a tab into a prompt. The entry forwards the property, and Lotsman sets it in P43.

Lotsman breaks the line on Shift+Enter only and handles no Alt or Super. The table above is the
one P42 is held to.

Ctrl+Page Up and Ctrl+Page Down stay the text view's.

## Motion

Nothing in the composer is animated by Priel with a value of its own. Every row is a jump at
layout, a transition that a stock CSS rule already has, or a stock `GtkStack` crossfade.

| Trigger | Property | From → to | Driver | Clamp | Reduced motion | Animations off |
|---|---|---|---|---|---|---|
| text gains or loses a line under the cap | entry height | n lines → n ± 1 | none, the next layout | – | same | same |
| text grows past the cap | scroll position | caret out of view → in view | the text view's own scroll to the insert mark | the adjustment's range | same | same |
| a drag or fling in a capped field | scroll position | – | `GtkScrolledWindow`'s kinetic scrolling, stock | the adjustment's range, no overshoot drawn | same | same |
| first character or preedit, last character removed | hint visibility | shown ↔ hidden | none | – | same | same |
| status text set or emptied | status line visibility | hidden ↔ shown | none, the next layout | – | same | same |
| text view gains or loses the focus | card outline | none ↔ ring | CSS, 200 ms `$ease-out-quad` (`$focus_transition`) | – | runs | jumps |
| action swapped or its sensitivity changed | button background and shadow | old role → new role | CSS, 200 ms `$ease-out-quad` (`$button_transition`) | – | runs | jumps |
| action swapped to another icon | icon opacity | old → new | `GtkStack` crossfade, stock 200 ms | – | runs | jumps |

The height jumps because it changes while the person types. An animated height would move the
line under the caret for 200 ms after every wrap and lay the list above out on every frame. Both
inputs jump. The status line jumps for the same reason and because a `GtkRevealer` would be the
only moving part of the bar.

The icon row was "none" until 2026-12-09 (owner-directed): one button that is a voice control
while the field is empty and Send once it has text changes its meaning under the finger, and a
jump reads as a second button appearing. The button's child is a `GtkStack` of two `GtkImage`s
instead of the single image `gtk_button_set_icon_name ()` builds; the class `image-button` is
added by hand, so the states stay pixel-identical with the stock references. The same icon set
again does not run it. The stack's duration is GTK's default, so there is no new token.

The two CSS rows follow the vocabulary: a CSS transition keeps running under reduced motion, as
libadwaita's do, and does not run with animations off.

## API shape

Not an API promise: no `PRIEL_AVAILABLE_IN_*` before v1's API gate. P42 needs these and no more.

| On | Member | Meaning |
|---|---|---|
| entry | `text` | the buffer's text, read and write |
| entry | `hint` | the drawn hint, default "Message", may be empty |
| entry | `min-lines`, `max-lines` | 1 and 5 |
| entry | `accepts-tab` | FALSE |
| entry | `editable` | TRUE; FALSE keeps text and colours and Enter does not submit (added for P43) |
| entry | `buffer` | its `GtkTextBuffer`, read-only, for the cursor and inserting at it (added for P43) |
| entry | signal `submit (text)` | Enter with submittable text, or the bar's default action |
| entry | signal `changed` | the text changed |
| bar | `entry` | its message entry, read-only |
| bar | start and end slot | append and remove a child |
| bar | the action | icon name, label, role, enabled; unset means the default Send |
| bar | signal for the action | the host's action was activated. Not emitted for the default Send, which submits |
| bar | `action-hold` | FALSE; TRUE makes the host's action a press and hold (added 2026-12-09) |
| bar | signals `action-pressed`, `action-released (held_ms)`, `action-cancelled` | a press-and-hold action went down, came up after `held_ms`, or was taken away |
| bar | `status` | the status line's text, empty hides it |

## Strings

Gettext domain `priel`, English msgids, the German entry in P42's commit: "Message" (the default
hint and the fallback accessible name, one string) and "Send" (the default action's label). The
bar has no other string. A host's action labels and status texts are the host's.

## Accessibility

- **Role.** The text view keeps `GTK_ACCESSIBLE_ROLE_TEXT_BOX` with `multi-line` TRUE, both set by
  GTK. The entry and the bar add no role of their own, and the bar is not a toolbar: Tab walks
  start slot, text, end slot, button.
- **Name.** The text view's accessible name is the label the host gives the entry, and "Message"
  when it gives none. The hint is never the name: "Ask the agent…" is an instruction. The hint is
  exposed as the text view's `GTK_ACCESSIBLE_PROPERTY_PLACEHOLDER` when it differs from the name
  (*measured:* a `GtkTextView` accepts the property). The hint label itself carries the accessible
  state `hidden`, so it is not read a second time. `ChatEntry` fell back to the placeholder for
  the name; that goes.
- **The button.** Its accessible name is the action's label and changes with the action. Because
  it is one widget, a swap while it has the focus keeps the focus.
- **The status line.** It is the text view's `described-by` relation while it has text. A change
  to a non-empty text is announced at `GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM`.
- **Large text.** The cap is a count of measured lines, so 200 % shows five real lines, 187 px.
  *Measured* at the HIG's minimum window, 360 × 294, with the bar as a toolbar view's bottom bar:
  the empty bar is 59 px and the content keeps 169 px; with five lines the field gets 158 of its
  187 px and the content is down to its own 58 px minimum. Nothing overflows and the field stays
  usable, because the floor is the entry's minimum and the host takes the rest back. At 100 % the
  same window leaves the content 112 px beside a five-line field. The button stays 34 px, the hint
  stays one ellipsized line, and the status line wraps.
- **RTL.** The row mirrors: start slot at the right, button at the left. The hint and the status
  line follow `xalign` 0, which a label resolves against its direction. The text view's side
  margins are equal, so nothing needs mirroring there. `go-up-symbolic` has no direction and no
  `-rtl` variant is looked for in vain. Each paragraph of typed text keeps its own direction, as
  in any text view.
- **Press and hold.** Holding is a pointer and touch gesture, so the keyboard keeps a path of its
  own: Space or Enter on the button emits `action-activated`, and the host must give every
  outcome of tap and hold a keyboard way. The label names what the button does now, and the host
  changes it with the action.
- **Reduced motion and animations off.** As the motion table says: nothing of Priel's to reduce.
- **Keyboard only.** Everything is reachable with Tab, the action with Space or Enter on the
  button, and submit with Enter in the text.

## Findings

1. **Not spacing steps.** The inputs space with 2, 4 and 8 px. The vocabulary's steps are 3, 6,
   12, 18, 24 and 36; the composer uses 6 and 12.
2. **One derived value.** The 8 px inset at 100 % is not a step. It is half the difference between
   `GtkEntry`'s 34 px and the measured line, written as a rule and not as a number, and it is 6 px
   from a line of 22 px upwards.
3. **A widened radius.** Lotsman's `.lotsman-composer-frame` widens the card radius. The bar is a
   card at 12 px.
4. **A font assumption.** `LINE_HEIGHT` 22 fits no measured line. `chat-entry-rules.ts` is not
   changed by this phase; its height functions stop being the composer's when P43 moves Lotsman
   over, and `entryKeyAction` and `submittableText` stay the reference.
5. **58 px confirmed.** The `AUTOMATIC` minimum holds on GTK 4.24.2, see "Scrolling policy".
6. **No touch target in the vocabulary.** It has no minimum size for a thing a thumb presses. The
   action button is Adwaita's 34 px circular button, as the selection check is. Whether 34 px is
   enough at the bottom edge of a phone is for the device review, not for this file.
7. **No send icon.** Adwaita's icon theme has no neutral send icon; `go-up-symbolic` stands in.
8. **The hint under a preedit.** Both inputs keep the hint while an input method composes the
   first character. Fixed here by `GtkText`'s rule.
9. **Short windows at large text.** At 360 × 294 and 200 % a five-line draft leaves the content
   58 px. The spec accepts it: the draft is what the person is working on, and the field gives
   way before anything overflows.

No value was added: nothing in `src/stylesheet/tokens.css`, no preset field.

## Follow-ups for other phases

- **P42.** The test-side `.ui` files next to the references, the stylesheet rules above, the two
  strings with their German entries, a C test that walks the key table and `chat-entry-rules`'s
  vectors, and a measuring test for the geometry table at 100 % and 200 %.
- **P43.** Lotsman sets `min-lines` 2 if it still wants its two-line floor, `accepts-tab` TRUE,
  its own hint, and moves its second-line controls into the slots.
- **Device review.** Finding 6, and whether five lines is the right cap under a thumb keyboard.

## Decisions for sign-off

1. **Two types, the bar owns its entry.** Recommended. The alternative is one widget with
   optional slots, which gives a card to every host that wanted a field.
2. **Lines are measured from the text view, the floor is `GtkEntry`'s 34 px.** Recommended: one
   line 34 px, five lines 106 px at 100 %, and real lines at every scale. The alternative keeps
   22 px and 12 px, which is right for no font Adwaita ships.
3. **One line at rest, five at most, both settable.** Recommended, as `ChatEntry`. The alternative
   is Lotsman's two-line floor for every host, 18 px more of every screen that has a composer.
4. **The hint hides under a preedit and is never the accessible name.** Recommended. The
   alternative is the inputs' behaviour, findings 8 and "Accessibility".
5. **Card radius, padding 6, spacing 6, text 12 px inside.** Recommended. The alternative is
   Lotsman's wider frame with 8 px text margins: a second radius and a non-step.
6. **Everything on one row, controls on the bottom line.** Recommended, as `ComposerBar`. The
   alternative is Lotsman's second line of controls under the entry.
7. **The focus ring is the card's, set by a `focused` class.** Recommended, as `AdwEntryRow`.
   The alternative is no ring at all, which both inputs have, and a keyboard user cannot see
   where the caret's field is.
8. **Send is `go-up-symbolic`, suggested; another action may be destructive.** Recommended. The
   alternative is `mail-send-symbolic`, or `ChatActionButton`'s plain Stop.
9. **`entryKeyAction`'s table with the input method asked first.** Recommended. The alternative
   is Lotsman's Shift-only newline, which takes Ctrl+Enter away from people who learned it
   elsewhere.
10. **Tab leaves the field by default.** Recommended, with the property for Lotsman. The
    alternative is a field that swallows Tab for every host.
11. **`EXTERNAL`, no scrollbar, undershoot at the cap.** Recommended. The alternative is
    `AUTOMATIC` and a 58 px floor.
12. **Nothing animates.** Recommended: height, hint and status line jump. The alternative is a
    200 ms height change or a revealer for the status line.
13. **The entry does not clear itself, and blank text submits nothing, silently.** Recommended, as
    both inputs. The alternative is clearing on submit, which loses the draft of a refused send.
14. **The bar has no margin and no clamp.** Recommended: the host places it, 12 / 12 / 6 as a
    bottom bar. The alternative is a margin in the widget's own rule, as Lotsman's frame has.

Signed off: 2026-12-04 (orchestrating session, by delegation per 0008: all fourteen as recommended; findings 6 and the five-line cap go to the device review)
