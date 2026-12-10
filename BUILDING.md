# Building rme-control

## Dependencies

| What | Fedora 44 | Debian trixie |
|---|---|---|
| compiler, build | `gcc meson ninja-build gettext python3` | `gcc meson ninja-build gettext python3` |
| GLib (>= 2.76), JSON | `glib2-devel json-glib-devel` | `libglib2.0-dev libjson-glib-dev` |
| ALSA | `alsa-lib-devel` | `libasound2-dev` |
| GTK 4 (>= 4.10), libadwaita (>= 1.4) | `gtk4-devel libadwaita-devel` | `libgtk-4-dev libadwaita-1-dev` |
| test tools (optional) | `desktop-file-utils appstream` | `desktop-file-utils appstream` |

## Build, test, run

```sh
meson setup build
meson compile -C build
meson test -C build --print-errorlogs
RME_CONTROL_MODELS_DIR=data/models build/rme-control
```

No test needs a sound card. `model` checks the declaration and the dB codec with figures written out longhand;
`no-model-literals` refuses a model name or an element name in `src/`; `version-agree` holds `meson.build`, the spec
and `debian/changelog` to one version.

## Packages

`packaging/rme-control.spec` builds the RPM (`rpmbuild -ba` over `git archive` of a tag `v<version>`), and `debian/`
builds the deb (`dpkg-buildpackage -us -uc`).

`.github/workflows/release.yml` builds both through Open-Mixer/.github's shared release workflows in every cell
(Fedora 45 x86_64 and aarch64, Debian trixie amd64 and arm64) and installs each in a clean container
(`tests/package-check.sh`). A dispatched run builds and checks and publishes nothing; a tag `v<version>` publishes.
