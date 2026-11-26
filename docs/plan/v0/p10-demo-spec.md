# P10 — Demo: shell, content and screenshots, specified

Status: done 2026-11-25 (written 2026-11-24, signed off 2026-11-25)
Executor: `paid-opus` + Fable · Needs: — · Unblocks: P11, P22

**Goal.** `docs/design/demo.md`: everything P11 and P22 need to build the demo without choosing
a layout, a margin, a sample text or a caption. The demo is the product face and its screenshots
are the library's screenshots, so it is designed, not assembled.

**Read first:** `docs/design/adwaita-vocabulary.md`; concept §3.3 (the six scenes, now presets 1 to 6); libadwaita's
own demo (`demo/adw-demo-window.ui`: 1000×720, a split view that collapses at `max-width: 500sp`)
as the reference for how a GNOME library presents itself; Flathub's quality guidelines.

## Must decide, each with a HIG or libadwaita precedent

- **Shell.** Split view with a scene sidebar, or a navigation view with a scene list. It has a
  consequence: when the shell is collapsed on a phone, every scene is a *pushed* page, and under
  arbitration rule 1 a pushed page loses the leading row action. Scene 2 must be able to show
  both actions on the 6T under any of the three rules of P07 — say how.
- **Window.** Default size (the Flathub ceiling is 1000×700 logical), minimum size, breakpoints,
  and the three exact sizes the plan calls compact, medium and wide.
- **Each scene.** Its title, its row anatomy from stock widgets and the type classes
  (`.heading`, `.caption`, `.dimmed`, `.numeric` — never `.dim-label`), and what it measures.
  Scenes 1, 4 and 5 use no Priel code and must look like the others.
- **Content.** One fictional data set, written out in the file: senders, subjects, previews,
  times. Real-sounding, localisable, no real person and nothing about Pascal. English and German.
- **Scene 2's actions.** Which role each side carries and why (`destructive` for delete; archive
  is not destructive), their titles, icons and mnemonics, and the Undo toast's wording.
- **Scene 3.** What "refresh" changes on screen, so a screenshot shows it happened.
- **The probe switch** and other debug affordances: where they live, and that no screenshot
  shows them.
- **Screenshots.** At most six: scene, state, size, colour scheme, caption in English and
  German (one sentence, no full stop). The first is English, light, default settings, the window
  with its shadow.
- **App identity.** Name within 15 characters, summary of 10 to 25 characters without article,
  full stop or technical term, and a brief for the icon (metaphor, GNOME icon template). The
  icon itself is drawn by a person or commissioned by Pascal; record which.

## Gate

```bash
! grep -inE 'tbd|todo|open question|lorem' docs/design/demo.md
grep -c '^## Scene ' docs/design/demo.md        # 6
grep -c '^Signed off: ' docs/design/demo.md     # 1, written by Pascal
```

Every bullet above is answered with a value and one line of reason. Review rounds go into
`docs/results/ai-log.md`.
