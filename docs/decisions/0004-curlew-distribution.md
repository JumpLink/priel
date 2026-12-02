# 0004 — Curlew distribution: Priel goes public, v0 is Linux only

Status: decided 2026-11-26 — point 1 and point 2 by Pascal
Date: 2026-11-26 · Written by the coordinating session (Claude Opus) · Affects P26, P27, P29

## The question

P26 puts Priel into Curlew's builds. Two facts block it (see
[p26-curlew-packaging.md](../plan/v0/p26-curlew-packaging.md)):

1. **Priel is private, Curlew is public.** A public Flatpak manifest cannot fetch a private
   module.
2. **Curlew ships for Windows and macOS** (chat only), and its conversation list is the chat
   list Priel's widgets replace.

## Decision

**Point 1: Priel becomes public** (Pascal, 2026-11-26). The integration does not wait on a
branch. Before the visibility changes, the checklist below is done, and Pascal confirms the
moment himself: making a repository public cannot be taken back.

**Point 2: v0 is Linux only** (Pascal, 2026-11-24). Curlew uses Priel only in its Linux build and
is tested only there; Windows and macOS keep their current path until the verdict (P29). If the
verdict is positive, Priel moves to those platforms through gjsify. "v0 done" means done on
Linux.

## Name collision check

Checked 2026-11-26. The research ran on the two names only, never on the repository.

| Name | Debian / Fedora | Flathub | npm | C libraries, GIR namespaces | Verdict |
|---|---|---|---|---|---|
| Priel (`priel-0`, `Priel`, `priel_`) | no package, also no `libpriel*` or `gir1.2-priel*` | none | `priel` and `@priel/*` free | none on GitHub, freedesktop or GNOME GitLab | **free** |
| Ebb (`Ebb`, `ebb_`) | only substrings (`libpaf-ebb0`, `pebble`) | none | `ebb` taken | [`libebb`](https://github.com/taf2/libebb), an HTTP server library in C by Ryan Dahl, owns `ebb.h`, `libebb` and the `ebb_` prefix; last push 2008, not packaged | **collides, but does not block v0** |

Sources: packages.debian.org, packages.fedoraproject.org, flathub.org, npmjs.com, GitHub. A
company "Ebb Software" (a game studio) holds the name as a trademark in games; it is not software
infrastructure.

**Priel keeps its name.**

**Ebb keeps its name for v0, as an internal name.** Ebb is built as a static library
(`behaviour/meson.build`), it is not installed, it has no pkg-config file and no headers on disk,
and `nm -D` of `libpriel-0.so` shows no `ebb_` symbol. Nothing an installed system sees can
clash with `libebb`. **Condition:** if the behaviour layer is ever published as a library of its
own, it gets a new name and prefix first. The MIT licence of the behaviour layer stays either
way.

## Before the visibility changes

- [x] Name collision check (above)
- [x] `README.md` ready for strangers: what Priel is, how to build and try the demo, licences
- [x] Logo: the demo icon itself, shown at the top of `README.md`. One drawing, not a second
      file that could drift. GitHub's social preview needs a PNG upload by hand (optional)
- [x] History sweep, 2026-11-26, all 151 commits on every branch: no credentials, keys or
      tokens, no private addresses or hostnames, no third-party data. Older commits mention the
      private werkstatt hub and once link to it; the link is dead for outsiders, nothing
      private leaks through it
- [x] Commit email (Pascal, 2026-11-26): `pascal@jumplink.eu`. Art+Code Studio is the label
      for shared client work, never for the apps. New commits use it from now on (repository
      config).
- [x] Rewrite the history to `pascal@jumplink.eu` with `git filter-repo --mailmap`, as the last
      step before the flip: all `wip/*` branches merged or deleted, no agent working, then one
      force push of `main`. No file in the tree cites a commit hash (checked 2026-11-26), and
      filter-repo rewrites the hashes in commit messages. werkstatt's older submodule pointers
      then name commits that no longer exist on GitHub; a local `git bundle` of the old history
      keeps them reachable, and werkstatt's pointer moves to the new `main` in the same step
- [x] Pascal confirms the moment (2026-12-02); the repository went public the same day

## Consequences

- P26 step 1 can reference Priel from Curlew's public Flatpak manifest by URL and commit.
- Issues, discussions and outside contributions become possible; `README.md` already invites
  them.
- Ideas proven in Priel can be shown to the GNOME community by link instead of by description.
