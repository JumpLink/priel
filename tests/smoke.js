// SPDX-FileCopyrightText: 2026 Pascal Garber
// SPDX-License-Identifier: MIT

import Gtk from "gi://Gtk?version=4.0";
import Priel from "gi://Priel?version=0";

print(`Priel ${Priel.VERSION_S}`);

Gtk.init();
const entry = new Priel.MessageEntry();
const bar = new Priel.ComposerBar();
if (!entry || !bar || !(bar.entry instanceof Priel.MessageEntry))
    throw new Error("Priel.MessageEntry or Priel.ComposerBar did not construct");
print("MessageEntry and ComposerBar construct");

const chip = new Priel.FilterChip({ label: "Unread" });
const pane = new Priel.AdaptivePane();
if (!chip || !pane || chip.label !== "Unread" || pane.presentation !== Priel.AdaptivePanePresentation.SHEET)
    throw new Error("Priel.FilterChip or Priel.AdaptivePane did not construct");
print("FilterChip and AdaptivePane construct");

const inset = new Priel.KeyboardInset({ window: new Gtk.Window() });
if (!inset || inset.inset !== 0 || !(inset.window instanceof Gtk.Window))
    throw new Error("Priel.KeyboardInset did not construct");
print("KeyboardInset constructs");
