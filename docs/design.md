<!-- SPDX-License-Identifier: GPL-3.0-or-later -->
<!-- Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com> -->
# rme-control: design

Status: ruled, 2026-11-30. The owner answered every question in section 8 on 2026-11-30; the write half is built to those answers.
The read half and the scaffold follow this text.

## 1. What it is

A standalone desktop application, GTK4 and libadwaita, written in C, that manages an RME audio interface on Linux:
the sample rate, the clock source, the routing and mixer (TotalMix's matrix), and the levels. It is useful with or
without OpenMixer. It talks to the interface through ALSA's control interface (alsa-lib, `snd_ctl_*`) and nothing else:
no PipeWire, no OpenMixer library, no network.

## 2. What the interface exposes, and what is measured

On Linux an RME interface is driven by an ALSA driver that publishes its controls as ALSA control elements. The
Babyface Pro (USB, `snd-usb-audio` with its RME quirks) is the one model measured on the OpenMixer rig (2026-08-20):

- the crosspoint matrix, one element per cell, named `<row>-<src>-<dst> Playback Volume`, linear, 32768 = unity
  (0 dB), 65536 the ceiling (+6 dB); three input rows: `Mic` (AN1, AN2), `Line` (IN3, IN4, AS1, AS2, ADAT3 to ADAT10 at 48 kHz)
  and `PCM` (the twelve host playback channels, each named by its output); twelve outputs (AN1, AN2, PH3, PH4, AS1, AS2,
  ADAT3 to ADAT10 at 48 kHz);
- the per-output masters, `Main-Out <dst>`, on the same scale;
- the device keeps a TotalMix state in flash and applies it on its own at power-up. Whether the ALSA controls cover all
  of it is not measured;
- reading an element back returns what the driver holds. Whether that is the device's state or the driver's copy of
  the last write is not measured, so the read half shows "as the driver reports" and never "as the device is".

Every other fact (the sample-rate and clock-source elements, other models such as the Fireface UCX II, UFX+, 802 or
the HDSPe cards under `snd-hdspm`) is **not measured** and is not assumed: a model is supported when its declaration
(section 3) is written from a reading of that device's control list.

## 3. A model is a declaration, not code

Each supported model is one JSON file in `data/models/`, installed to `$(datadir)/rme-control/models/`:

| Field | Meaning |
|---|---|
| `model` | an id, e.g. `babyface-pro` |
| `match` | how an ALSA card is recognised: its `driver` and a pattern over its card `id` or `name` |
| `scale` | the cell codec: `{ "kind": "linear", "unity": 32768, "max": 65536 }` |
| `rows`, `destinations` | the matrix: each input row (`Mic`, `Line`, `PCM`) with its sources, and the outputs, in the device's order |
| `crosspoint`, `master` | the element name patterns: `{row}-{src}-{dst} Playback Volume` and `Main-Out {dst}` |
| `clock`, `rate` | the element that names the clock source and the sample rate, when measured; absent means not offered |

Each model also ships its capabilities catalog, `data/capabilities/<model>.json`, installed to
`$(datadir)/rme-control/capabilities/`: the card's `omx.caps` document of OpenMixer's node-capabilities spec
(section 5c; operator ruling 2026-12-07), which OpenMixer and other consumers read from the installed package and
never copy. It restates the model's channel names, `Main-Out` element pattern and codec in the document's form and
adds the ALSA control bindings, travels and defaults; `tests/test_caps.c` holds the two equal.

The same catalog is also installed as a WirePlumber drop-in, `$(datadir)/wireplumber/wireplumber.conf.d/50-rme-control-<model>.conf`,
GENERATED from it at build time by `tools/gen-wireplumber-caps.py` (never hand-written): one rule per direction, matching
the card's `pro-audio` nodes by `node.name` (the catalog's `match.name` with its words joined by `_`, never the unit's
serial), whose `update-props` sets `omx.caps` to the capture node's `inputs` side or the playback node's `outputs` side
(node-capabilities spec section 5b). The console reads the property off the graph and holds no table of the card.
`tests/test-wireplumber-caps.py` reads the generated rules back against the catalog and the rig's node names.

The application has no model-specific code. A second model is a second file. A card that no declaration matches is
listed by name with "not supported" and nothing is read from it or written to it.

## 4. Read first, then write

The console's history with this device (the 2026-08-20 hunt) gives the rule: **query and compare, never blind writing**.

1. **Read half (built first).** List the RME cards, match each to a declaration, read every declared element and show
   the matrix, the masters, the rate and the clock as they are on the device. Values are shown in dB through the one
   codec. An element the declaration names and the card lacks is shown as missing, never as zero.
2. **Write half (after the owner's answers).** A change writes one element, reads it back, and shows a difference
   between what was written and what the device holds as a fault, never as success.

## 5. The cell codec

Linear to dB: `dB = 20 * log10(value / unity)`; 0 is minus infinity. dB to linear: rounded to the nearest integer and
clamped to `[0, max]`. The codec is the one function every view uses (`rc_model_value_to_db`, `rc_model_db_to_value`)
and is tested with figures written out longhand.

## 6. Layout of the window

An `AdwNavigationSplitView`: the cards on the left; for the selected card, pages for the matrix (sources as rows,
destinations as columns), the masters, and the clock and rate. The matrix is drawn from the declaration's order.

## 7. Packaging

Built with meson. Shipped as an RPM (Fedora 44 and 45) and a deb (Debian trixie), from this repository's own release
workflow, like the FreeREAC applications. The catalogues are English and Catalan first.

## 8. Questions for the owner (RULED 2026-11-30)

1. **Scope of models.** Babyface Pro only (the one measured), or a list to measure first (UCX II, UFX+, 802, HDSPe)?
   **RULED (owner, 2026-11-30):** Babyface Pro only. Each other model joins when it is measured, as its own declaration
   file (section 3).
2. **Coexistence with the console.** OpenMixer's console also writes the Babyface's matrix (its TotalMix takeover).
   When both run, does this application refuse to write while the console owns the card, or is it the console's
   replacement for that takeover (the console's issue says its own RME code is planned to retire)?
   **RULED (owner, 2026-11-30):** the application refuses to write while the console owns the card. It still reads.
   It is not the console's replacement for the takeover.
3. **Flash state.** Should the application offer "store to the device" (if the driver exposes it), or only live values?
   **RULED (owner, 2026-11-30):** offer "store to the device" if the driver exposes it, and only after it is measured on
   the device. Until then, live values only.
4. **Snapshots.** Save and load the whole matrix as a file, or leave that to the console's scenes?
   **RULED (owner, 2026-11-30):** the application saves and loads whole-matrix files.
