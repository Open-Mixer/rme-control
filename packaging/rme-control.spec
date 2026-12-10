# SPDX-License-Identifier: GPL-3.0-or-later
# rme-control: manage an RME audio interface through ALSA's control interface.
Name:           rme-control
# meson.build's project version is the same number (tests/version-agree.sh); a release tag is v<Version>.
Version:        0.1.0
Release:        %{?omx_build}%{!?omx_build:1}%{?dist}
Summary:        Manage an RME audio interface: sample rate, clock, routing and levels

License:        GPL-3.0-or-later
URL:            https://github.com/Open-Mixer/rme-control
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  meson >= 0.60
BuildRequires:  ninja-build
BuildRequires:  gcc
BuildRequires:  python3
BuildRequires:  gettext
BuildRequires:  desktop-file-utils
BuildRequires:  appstream
BuildRequires:  pkgconfig(glib-2.0) >= 2.76
BuildRequires:  pkgconfig(json-glib-1.0)
BuildRequires:  pkgconfig(alsa)
BuildRequires:  pkgconfig(gtk4) >= 4.10
BuildRequires:  pkgconfig(libadwaita-1) >= 1.4

%description
A GTK4 and libadwaita application that shows an RME audio interface's internal
mixer, its output masters, its sample rate and its clock source through ALSA's
control interface. Each supported model is a declaration file; a card no
declaration matches is listed and left alone.

%prep
%autosetup

%build
%meson
%meson_build

%install
%meson_install
%find_lang %{name}

%check
%meson_test

%files -f %{name}.lang
%license LICENSE
%doc README.md
%{_bindir}/rme-control
%{_datadir}/applications/org.openmixer.RmeControl.desktop
%{_datadir}/metainfo/org.openmixer.RmeControl.metainfo.xml
%{_datadir}/rme-control/
%{_datadir}/wireplumber/wireplumber.conf.d/50-rme-control-babyface-pro.conf
%{_mandir}/man1/rme-control.1*

%changelog
* Mon Nov 30 2026 Pau Aliagas <linuxnow@gmail.com> - 0.1.0-1
- First version: the read half (cards, model declarations, matrix and masters as the driver reports them).
