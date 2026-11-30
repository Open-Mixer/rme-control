# rme-control

Manage an RME audio interface on Linux: its sample rate, clock source, routing and mixer (TotalMix's matrix), and
levels. A GTK4 and libadwaita desktop application, written in C, that talks to the interface through ALSA's control
interface and nothing else. It is useful with or without OpenMixer.

**State: the read half.** It lists the sound cards, matches each to a model declaration, and shows a supported card's
matrix and output masters in dB, as the driver reports them. Writing comes next, after the questions in
[`docs/design.md`](docs/design.md) section 8 are answered.

## Supported models

| Model | Declaration | Measured |
|---|---|---|
| RME Babyface Pro (USB) | `data/models/babyface-pro.json` | the matrix and the masters, on a rig, 2026-08-20 |

A model is a declaration, not code: a second model is a second JSON file in `data/models/`, written from a reading of
that device's ALSA control list (`amixer -c <card> controls`). A card no declaration matches is listed as not supported
and nothing is read from it.

## Building

See [`BUILDING.md`](BUILDING.md).

## Licence

GPL-3.0-or-later. See [`LICENSE`](LICENSE).
