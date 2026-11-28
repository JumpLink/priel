# P73 — The demo becomes a suite of phone apps

Status: active
Executor: three `paid-sonnet` agents (A shell + Messages, B Photos, C Clock + Settings) · Needs: P71, P72

**Goal.** Pascal, 2026-11-28: the demo shows the whole concept. Apps written with Priel are a full
replacement for the Material apps of VibeOS and bring the GNOME flow back into the phone. It
shows how smart, modern and smooth Adwaita can be. Every block Priel has, and the libadwaita 1.10
widgets a phone app needs, are there to try in a real app.

**How it is judged.** On the 6T, by Pascal. No spec phase, no design doc: this brief is the
design, decided by the orchestrating session (0008). A gap is filled by asking "what would the
GNOME app do" (Contacts, Chatty, Loupe, Clocks, Settings), never by a Material shape or colour.
Behaviour may follow Android; code from libspongy may be copied with its copyright line
(Pascal, 2026-11-28).

## The shell (agent A, first, pushed before Messages)

- The demo opens on a **home page**: the title "Priel", an `AdwPreferencesGroup`-style boxed list
  of the apps (icon, name, one-line description). A tap pushes the app's root page into the window's
  `AdwNavigationView`; the back swipe returns home. The catalogue stays in the preferences.
- `demo/demo-apps.c` holds one table row per app: id, name, description, icon, constructor and
  `set_engine`. An app is a final type derived from `AdwNavigationPage`, following `DemoContacts`
  (`demo_<id>_new`, `demo_<id>_set_engine`). Adding an app is one row in that table plus its files
  under `demo/apps/`.
- `--app=<id>` opens one app directly (for screenshots and the self-test).
- Contacts moves under the shell unchanged.

## The apps

| App | Agent | What it shows |
|---|---|---|
| **Messages** | A | conversation list (swipe to archive with undo, context menu, pinned day headers, pull to refresh, selection); a conversation with bubbles in Adwaita colours, an entry pinned above the keyboard, long press on a bubble for its menu, scroll to the newest on send, older messages loaded at the top |
| **Photos** | B | a grid of generated photos (cairo gradients and shapes, no files) with sections by month and selection mode; a viewer as in Loupe: swipe between photos, pinch and double tap to zoom, pan when zoomed, swipe down to close, the header bar fades on tap |
| **Clock** | C | alarms (`AdwSwitchRow`, swipe to delete with undo, add one from an `AdwBottomSheet` with a time picker), world clocks, a timer and a stopwatch with large numerals (`.numeric`), pages through `PrielViewPager` |
| **Settings** | C | the phone's settings as GNOME Settings shows them on a narrow screen: Wi-Fi list with refresh, toggles, `AdwToggleGroup`, `AdwSpinRow`, `AdwEntryRow`, a dialog, a subpage per section |

## Fixed by rule

- `src/` and `behaviour/` change only for a defect found in a block, fixed in its own commit with
  a test. A widget an app needs that Priel lacks is built in the app first, under `demo/apps/`.
- Every string in `po/de.po` in the same commit. Generated content is German and Frisian.
- One `--self-test` case per gesture an app adds, on all three engines.
- One screenshot per app in `docs/screenshots/`, captions in the metainfo.
- No new tests beyond the self-test unless a block changes. One full `./dev/gates.sh` before the
  final push, never two at once on this workstation (`pgrep -f gates.sh` first).
