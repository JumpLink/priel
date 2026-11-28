Status: decided 2026-11-28 — Pascal, in chat

# 0008 — Specs are signed by the orchestrating session; Pascal tests the result

Date: 2026-11-28 · Written by the orchestrating session · Affects every spec phase from P55 on,
0007, and the "What needs Pascal" tables of v0 and v2

## Question

Every spec phase ended on a `Signed off:` line written by Pascal, so each build waited for him to
read a design document. Pascal, 2026-11-28: "ich möchte die Konzepte gar nicht einzeln immer
unterschreiben, sondern ich möchte die Endergebnisse testen."

## Decision

1. **The orchestrating session signs every spec by delegation,** after it has run the spec's gate
   itself and read its decisions. The line reads
   `Signed off: <date> (orchestrating session, by delegation per 0008: <what was chosen>)`.
   It takes the recommendation unless a finding, a signed decision or Pascal's own words say
   otherwise, and says why in the same line when it does not.
2. **Pascal's verdict comes from the device.** The review phases (P16, P23, P28, P66) stay his,
   with the built result in hand. A delegated choice he dislikes there becomes a defect against
   the spec, and the spec changes; nothing is defended because it was signed.
3. **What still needs Pascal:** the device reviews, `sudo` on the phone, the visibility flip
   (0004), and anything filed upstream. Nothing else blocks on him.
4. **A spec stays the place where a decision is written down,** with its alternative, so that a
   defect found on the device points at one line to change.
5. **The Fable revision of a draft is optional.** It is used where the spec decides a look; a
   spec that only decides motion or API goes from the Opus draft to the gate and the signature.

## Why

Pascal judges by feel, and a document cannot be felt. The sign-offs so far were "alles wie
empfohlen" (P50, P51, P53) and cost a round trip each while the build waited. The device review
is where his judgment lands anyway (P66 batches the eight blocks in one sitting).

The price is that a wrong recommendation is built before anyone objects. A build phase is cheaper
than a stalled pipeline, and every decision keeps its alternative in the spec.
