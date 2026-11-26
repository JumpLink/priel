# The Adwaita vocabulary, measured

The authority for every spec in `docs/design/` and every review. Read on 2026-11-24 from
libadwaita's source (`1.10.alpha.1`, commit `42f647ff`), the stylesheet inside the installed
`libadwaita-1.so.0` (1.10.0), GTK's source (4.23.2) and the installed GTK 4.24.1 headers. A value
that is not in this file is not in the vocabulary: add it here with its source line before a spec
uses it, never in the spec alone.

## Springs (`adw_spring_params_new (damping_ratio, mass, stiffness)`)

| Use | Params | Notes |
|---|---|---|
| Navigation (`adw-navigation-view.c`) | 1, 1, 1000 | critically damped. `clamp` is TRUE when popping and on a cancelled push: libadwaita clamps wherever an overshoot would show something that is not there |
| Carousel, overlay split view | 1, 0.5, 500 | same dynamics; carousel clamps |
| Bottom sheet (`adw-bottom-sheet.c`) | 0.8, 1, 400 | damping 1.0 under reduced motion, epsilon 0.0001 |
| Floating sheet (dialogs) | 0.62, 1, 500 | private to dialogs, not for Priel |

The initial velocity is the release velocity. `adw_spring_animation_get_velocity` and
`_calculate_value` / `_calculate_velocity` are public, so a running settle can be caught and tested.

*Measured* for P13 (1, 1, 1000, clamp TRUE, default epsilon 0.001,
`adw_spring_animation_get_estimated_duration`): a settle over 0..1 progress of a 360 px row takes
189 ms from 20 px to rest, 268 ms from 180 px and 292 ms from 359 px. The same settles in pixels
report 426 to 494 ms, because the epsilon is then a thousandth of a pixel, while the rounded value
is at its target after 209 to 281 ms. Animate progress when something waits for `done`, as
`AdwNavigationView` does (`adw-navigation-view.c:2151`).

## Timed transitions

- `cubic-bezier(0.25, 0.46, 0.45, 0.94)` over 200 ms — the stylesheet's `$ease-out-quad`,
  `ADW_EASE_OUT_QUAD` in C. **155 uses** in the installed stylesheet: rows (`$row_transition`),
  buttons, focus rings. This is "the 200 ms state change".
- `200ms ease-out` — 18 uses, the backdrop (unfocused window) transition only.
- 200 ms `ADW_EASE` — a tab opening, closing or resizing in `adw-tab-box.c`: the precedent for an
  item entering or leaving a strip while its neighbours close the gap. Reorder is 250 ms.
- Toast: show and hide 300 ms, replace 500 ms, default timeout 5 s (`adw-toast-overlay.c`).
- `GtkRevealer` defaults to 250 ms (GTK's value; `AdwExpanderRow` uses it for slide-up).

## Swipe tracker (`adw-swipe-tracker.c`)

- Drag threshold 16 px, Euclidean. Axis: the first movement's dominant axis decides; there is no
  angle parameter. Scroll events need `|delta| ≥ 1.2 × |cross delta|`.
- Velocity is the **mean** over a 150 ms history (sum of the deltas after the first sample over
  the time span). It is not a least-squares fit.
- Flick threshold `0.3` touch, `0.6` touchpad. The source computes px/ms; the `end-swipe`
  documentation says px/s. Measure before relying on either.
- Decision: at or above the flick threshold the velocity's direction picks the next snap point;
  below it, the nearest snap point wins (the midpoint).
- Beyond its range: `(1 − 1/(1 + a·d)) / d` with `d = 0.1 × distance`, which never exceeds 10 px.
  This is libadwaita's only rubber band.
- `MIN_ANIMATION_DURATION` and `MAX_ANIMATION_DURATION` (100, 400) are defined and unused.
- Touch drags are handled in the bubble phase, so a descendant's gesture that claims at the same
  threshold wins. Mouse drag is off by default (`allow-mouse-drag`, `:1243`). Touchpad base
  distance 400 px (h), 300 px (v).
- `AdwNavigationView` reverses its tracker in RTL. `adw_navigation_view_get_previous_page` and
  `AdwNavigationPage:can-pop` are public.

## Reduced motion, animations off

- `adw_get_reduce_motion` is **private**. It reads `GtkSettings:gtk-interface-reduced-motion ==
  GTK_REDUCED_MOTION_REDUCE` (GTK ≥ 4.22); Priel reads the same property.
- What libadwaita changes: the sheet spring loses its overshoot; `AdwNavigationView` crossfades
  **only when the transition is not gesture-driven** — a finger still moves the page.
- `gtk-enable-animations = FALSE` is a separate switch: an `AdwAnimation` jumps to its end value.
  `AdwSpinner` ignores it and keeps spinning, because it conveys progress.
- CSS: `@media (prefers-reduced-motion: reduce)` and `@media (prefers-contrast: more)` both work,
  in a provider that is bound to the settings (see "Pulling, uncovering, progress").

## Colour, opacity, radius

- Roles: accent, destructive, success, warning, error. Each has `--<role>-bg-color` with
  `--<role>-fg-color` (a filled surface and what sits on it) and `--<role>-color` (text or an icon
  on a neutral surface). Never a palette colour, never an `@define-color` name.
- Surfaces: window, view, headerbar, sidebar, card, dialog, popover. `--card-bg-color` is
  **translucent in dark** (`rgb(255 255 255 / 8%)`): nothing can count on a card being opaque.
- `--dim-opacity` 55 % (high contrast 90 %), `--disabled-opacity` 50 % (40 %), `--border-opacity`
  15 % (50 %). `.dimmed` is `opacity: var(--dim-opacity)`; `.dim-label` is its deprecated name.
- Radii: 6; 9 (buttons, menus); 12 (cards, boxed lists); 15 (popovers, dialogs, windows); pill.

## Rows and lists (`_lists.scss`, `_sidebars.scss`)

- `list > row { padding: 2px }`. `AdwActionRow`'s `box.header` has `margin: 0 12px`,
  `border-spacing: 6px`, `min-height: 50px` — so a prefix starts **14 px** from the row's edge.
- `.rich-list > row { padding: 8px 12px; min-height: 32px }`.
- `.navigation-sidebar > row { padding: 0 }` and the padding returns on the child (`3px 14px`,
  min-height 36 px), with the comment *"We have a context menu on these rows … Otherwise the edges
  would be unclickable, and the menu would be positioned wrong"*. This is libadwaita's own pattern
  for a wrapper inside a row.
- A boxed list puts its radii on the **row**: top corners on `:first-child`, bottom corners on
  `:last-child`, 12 px; `.boxed-list-separate` rounds every row. Rows carry a 1 px bottom
  separator (`--card-shade-color`) and a focus ring at offset −1 px.
- States live on `row.activatable`: `:hover`, `:active`, and `.has-open-popup` (drawn like hover)
  for the row whose menu is open. In a boxed list: 3 % and 8 % of `currentColor`.
- Icons are 16 px (`-gtk-icon-size`), large icons 32 px. Header bar min-height 47 px. Spacing
  steps are 3, 6, 12, 18, 24, 36.
- A widget with `overflow: hidden` clips its children to its **rounded** padding box and draws its
  outline after the clip (`gtkwidget.c:12217`). With `border-radius: inherit` a row's child
  therefore takes the row's corners without a rule on the row, and the focus ring stays whole.
- A symbolic icon with a direction is looked up with the `-rtl` suffix first in RTL
  (`gtkicontheme.c:2196`). The widget does not mirror anything itself.

## Context menus

- libadwaita's own (`adw-tab-box.c`, `adw-sidebar.c`): `gtk_popover_menu_new_from_model`, position
  bottom, **no arrow**, `halign: start`, pointing at a 0×0 rectangle at the press point; from the
  keyboard at the item's bottom start corner. A `setup-menu` signal runs first. Long press is
  touch-only with delay factor 2, because those items can also be dragged.
- **`GtkPopoverBin`** (GTK ≥ 4.22, `gtkpopoverbin.h`): `child`, `menu-model`, `popover`,
  `handle-input`. It opens on a secondary click, a touch-only long press (factor 1,
  `gtk-long-press-time` 500 ms), and the menu shortcut (`gtk_shortcut_trigger_create_for_menu`:
  Menu key, Shift+F10); it installs `menu.popup` and puts `.has-open-popup` on its **child**. The
  popover it builds from a model keeps its arrow and is not start-aligned; a keyboard popup points
  at the whole bin. An app can hand it a configured popover instead.
- A long press gives up once the finger has moved past the drag threshold
  (`gtkgesturelongpress.c:167`, 8 px by default), so it never competes with a swipe that claims at
  16 px.
- `gtk_popover_set_pointing_to` stores a rectangle of at least 1 × 1 (`gtkpopover.c:2263`), so a
  menu "at the press point" starts 1 px below it. *Measured:* press at 481,178, menu at 481,179.
- A popover opens and closes without a transition: `_popovers.scss` has none and `gtkpopover.c`
  animates nothing. While it is open it holds a grab (`gtkpopover.c:1247`), so no key reaches the
  widgets below it. `AdwNavigationView` binds Back, Forward, Alt+Left, Alt+Right and Escape on
  itself (`adw-navigation-view.c:2120` to `:2128`), and with a menu open none of them arrives
  (*measured*).
- Row state colours, as a share of `currentColor`: hover and `.has-open-popup` 4 %, active 8 % in
  a list (`$view_hover_color`, `$view_active_color`, `_colors.scss:274`); 7 % and 16 % in a
  `.navigation-sidebar` and on `.osd` (`_colors.scss:268`). They change on `$row_transition`,
  `background-color 200ms $ease-out-quad` (`_lists.scss:1`). High contrast adds an inset 1 px ring
  to a sidebar row with `.has-open-popup` (`_sidebars.scss:179`). A plain list row gets none
  (*measured*: no pixel differs outside the popover).
- `GTK_ACCESSIBLE_PROPERTY_HAS_POPUP` becomes `ATSPI_STATE_HAS_POPUP`
  (`gtk/a11y/gtkatspicontext.c:314`). Orca 51.1 says "opens popup" after the name at verbose
  speech and nothing at brief (`speech_generator.py:1730`). libadwaita sets the property on a
  sidebar row that has a menu (`adw-sidebar.c:1085`).
- A widget action without a parameter is exported as an accessible action while it is enabled
  (`gtk/a11y/gtkatspiaction.c:844`). A disabled widget action still ends the lookup, and an action
  of the same name further up is not tried (`gtkactionmuxer.c:848`).
- A menu item's label takes its mnemonic from an underscore (`gtkmodelbutton.c:716`).

## Progress, type, accessibility

- `AdwSpinner`: natural size 16 px, 16 to 64 px by allocation, sized with `width-request` and
  `height-request`. No determinate mode and no way to pause it.
- Type: `.title-1` to `.title-4`, `.heading`, `.body`, `.caption-heading`, `.caption`, `.numeric`,
  `.dimmed`. A subtitle is `font-size: smaller` plus `.dimmed`. No font size of its own, ever.
- GTK 4.24 has no API for custom accessible actions, but it exports a widget's own `GAction`s as
  accessible actions (`add_muxer_actions`, `gtk/a11y/gtkatspiaction.c:844`, and through AccessKit
  since 4.24, MR !10245). Only enabled actions without a parameter count (`is_valid_action`,
  `:824`), and only while the widget is sensitive. Name and localized name are the action's name,
  the description is empty. So an action installed with `gtk_widget_class_install_action` reaches
  Orca without a workaround, but without a label.
- No public call tells a widget whether a named action is enabled: `gtk_widget_class_query_action`
  (`gtkwidget.h:968`) lists a class's own actions only, and the action muxer is private.
- A container that adds no meaning has `GTK_ACCESSIBLE_ROLE_GROUP` (`adw-banner.c:498`,
  `adw-button-content.c:278`). A `GtkImage` is `GTK_ACCESSIBLE_ROLE_IMG` by default
  (`gtkimage.c:284`) and is set to presentation when it only repeats its surroundings.
- `gtk_accessible_announce` exists, but
  `GtkTestATContext` does not record announcements, so a test observes them through an internal
  seam, not through GTK.

## Shell, window and pages

- `AdwApplicationWindow` requests 360×200 (`adw-application-window.c:296`). The HIG's phone
  minimum is 360×294 and its smallest desktop 1024×600 (`guidelines/adaptive.rst`).
- Split views: `min-sidebar-width` 180, `max-sidebar-width` 280, `sidebar-width-fraction` 0.25,
  `sidebar-width-unit` `sp` (`adw-overlay-split-view.c`). Collapsed, the overlay is
  `CLAMP (width, min, max)`. libadwaita's demo sets the minimum to 220 and collapses at
  `max-width: 500sp`; Files collapses at 682sp and switches the unit to `px` there.
- `ADW_SWIPE_BORDER` 32 px: the edge strip of `AdwOverlaySplitView`'s show gesture, touch only.
  With `enable-show-gesture` FALSE and the sidebar closed the split view reports one snap point
  and the tracker denies the sequence.
- `AdwViewSwitcherSidebar` (1.9) drives an `AdwViewStack`; sections come from
  `AdwViewStackPage:starts-section` and `:section-title`, and `::activated` is the hook for
  closing a collapsed sidebar.
- A header bar inside a toolbar view is 46 px (`_header-bar.scss:96`); `.toolbar` has
  `padding: 6px; border-spacing: 6px`, and libadwaita's demo gives a bottom bar 46 px.
- `.rich-list > row > box { border-spacing: 12px }` (`_lists.scss:109`).
- Page margins: `preferencespage` content `margin: 24px 12px; border-spacing: 24px`
  (`_preferences.scss:1`). `AdwClamp`: maximum 600, tightening threshold 400.
- `AdwStatusPage`: icon 128 px at `--dim-opacity`, title `.title-1`, spacing 12 px;
  `.compact` 96 px and `.title-2` (`_misc.scss:126`).
- An `AdwToast` title is Pango markup by default (`use-markup` TRUE): escape user text.

## Pulling, uncovering, progress (read for P20, same sources)

- Beyond a range the tracker multiplies the swipeable's distance by
  `OVERSHOOT_DISTANCE_MULTIPLIER` 0.1 (`adw-swipe-tracker.c:31`, `:275`). In pixels the distance
  cancels out: `e` px past the range show as `10 × e / (10 + e)` px, whatever the range is.
- At a bound without overshoot the tracker pins the value and moves its reference with it
  (`progress = self->progress = lower`, `:427`): the sequence stays claimed, nothing is handed
  back, and the first movement the other way tracks at once. At the claim it sets
  `prev_offset = offset` (`:743`), so the threshold travel is swallowed and nothing jumps.
- A cancelled drag ends the swipe like a release that cancels (`gesture_cancel`, `:530`).
- `GtkSettings:gtk-dnd-drag-threshold` defaults to 8 px (`gtksettings.c:428`).
  `GtkScrolledWindow` claims a touch when one axis has moved **more than** that
  (`gtkscrolledwindow.c:992`, `gtk_drag_check_threshold_double`, `gtkdragsource.c:845`).
- `AdwBottomSheet` pauses its running animation when a swipe begins (`adw-bottom-sheet.c:1067`)
  and rounds every position to whole pixels (`:630`).
- An `AdwAnimation` jumps to its end when its widget is not mapped (`adw-animation.c:229`).
- `GtkStack`: transition duration 200 ms (`gtkstack.c:2953`). Under reduced motion a homogeneous
  stack turns every transition into a crossfade (`:1333`); with animations off, or unmapped, it
  switches without one (`:1397`). The page that is not visible is hidden from assistive
  technology (`:1501`).
- `GtkRevealer` does not animate under reduced motion (`gtkrevealer.c:296`). `AdwBanner` is a
  revealer (`adw-banner.ui:9`): a strip that opens above the content at any scroll position, and
  the precedent for one that opens without a finger.
- CSS transitions do not run with animations off (`gtkcsswidgetnode.c:127`). libadwaita's
  stylesheet has no `prefers-reduced-motion` rule at all, so a 200 ms opacity change is not motion
  in its sense.
- `gtk_widget_set_opacity` multiplies with the CSS `opacity` (`gtkwidget.c:12157`) and is stored
  in steps of 1/255 (`:10913`).
- `AdwSpinner` has the role `progress-bar` and is always busy (`adw-spinner.c:124`, `:140`). An
  `AdwSpinnerPaintable` without a widget draws one still frame (`adw-spinner-paintable.c:376`),
  which is what a reference can compare against.
- `view-refresh-symbolic` is in the Adwaita icon theme (`symbolic/actions/`), with no RTL variant.
- A flat top bar of an `AdwToolbarView` draws its shadow on the scrolled window below, and only
  while that is scrolled (`_toolbars.scss:342`).
- Containers that add no meaning use the role `group` (`adw-clamp.c:244`,
  `adw-toolbar-view.c:723`, `adw-navigation-view.c:2132`).
- `gtk_accessible_announce`: low and medium priority are polite, high is assertive
  (`gtkatspicontext.c:1669`). `AdwToastOverlay` announces at medium (`adw-toast-overlay.c:306`).
- libadwaita adds its stylesheet at `GTK_STYLE_PROVIDER_PRIORITY_THEME`
  (`adw-style-manager.c:462`).
- A `GtkCssProvider`'s media features start at "no preference" (`gtkcssprovider.c:656`). GTK binds
  only its own providers to the settings (`gtksettings.c:1123`) and libadwaita sets its own
  (`adw-style-manager.c:279`). A provider of an app or a library has to bind
  `gtk-interface-contrast` to `prefers-contrast` itself (and the two others likewise), or its
  `@media` rules never match. *Measured* 2026-11-25 under `hc`: unbound, the rule is ignored;
  bound, it applies.
- `.osd` on anything but a button or a progress bar: colour `RGB(255 255 255 / 90%)` on
  `RGB(0 0 0 / 70%)`, `border: none`, `background-clip: padding-box` (`_common.scss:43`,
  `_colors.scss:291`). No shadow, no radius, no high-contrast rule. It is the surface libadwaita
  puts under controls that lie over content.
- `button.osd` is 32 px at least on `RGB(0 0 0 / 65%)`, and under `prefers-contrast: more` it gets
  `box-shadow: 0 0 0 1px currentColor` (`_buttons.scss:112`, `:121`). That ring is the only
  high-contrast treatment an OSD surface has.
- `.circular` styles buttons only (`_buttons.scss:313`). A round OSD surface that is not a button
  exists once: `GtkVideo`'s overlay icon, a `GtkImage` with `osd` (`gtkvideo.ui:14`), rounded by a
  rule of its own (`video image.osd`, `_misc.scss:75`). A widget that wants one writes its own
  radius rule, with the pill radius.
- `GtkRevealer`, beyond the above: 250 ms by default (`gtkrevealer.c:770`), eased out cubic
  (`:261`). A crossfade draws the child at the position as its opacity (`:654`). A change of
  direction starts from the current position (`:305`). At position 0 the child is not
  child-visible (`:226`). It animates only when mapped, with animations on and motion not reduced
  (`:293`). `child-revealed` notifies when a transition has ended (`:247`). Its role is `group`
  (`:755`). `GtkVideo` brings its controls in over the picture with a crossfade revealer
  (`gtkvideo.ui:38`).
- A widget with `can-target` FALSE is not picked, so events reach what lies under it
  (`gtkwidget.c:10508`).

## Variants and how to produce them

| Variant | Mechanism |
|---|---|
| dark | `./dev/headless-run --dark` (`ADW_DEBUG_COLOR_SCHEME=prefer-dark`) |
| high contrast | `ADW_DEBUG_HIGH_CONTRAST=1` — `--dark` is **not** high contrast |
| RTL | tests: `gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL)`; screenshots: `GTK_DEBUG=invert-text-dir`. There is no `GTK_TEXT_DIR` environment variable |
| large text, 200 % | `GtkSettings:gtk-xft-dpi = 2 × 96 × 1024`. There is no `GDK_DPI_SCALE` in GTK 4 |
| reduced motion | `GtkSettings:gtk-interface-reduced-motion = GTK_REDUCED_MOTION_REDUCE` |
| animations off | `GtkSettings:gtk-enable-animations = FALSE` |

`dev/headless-run` uses the in-memory GSettings backend, so a variant is set by environment or by
the process itself, never through `gsettings`.
