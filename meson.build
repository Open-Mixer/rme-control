# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# rme-control — a GTK4/libadwaita application that manages an RME audio
# interface through ALSA's control interface (docs/design.md). It links
# alsa-lib and nothing of PipeWire or OpenMixer; a model is a declaration in
# data/models/, never code.

project('rme-control', 'c',
  version : '0.1.0',
  license : 'GPL-3.0-or-later',
  meson_version : '>= 0.60',
  default_options : ['c_std=c11', 'warning_level=2', 'buildtype=debugoptimized'])

app_id = 'org.openmixer.RmeControl'
gettext_package = meson.project_name()

prefix     = get_option('prefix')
localedir  = prefix / get_option('localedir')
modelsdir  = prefix / get_option('datadir') / meson.project_name() / 'models'

capsdir    = prefix / get_option('datadir') / meson.project_name() / 'capabilities'
wpconfdir  = prefix / get_option('datadir') / 'wireplumber' / 'wireplumber.conf.d'

config_args = [
  '-DAPP_ID="@0@"'.format(app_id),
  '-DGETTEXT_PACKAGE="@0@"'.format(gettext_package),
  '-DLOCALEDIR="@0@"'.format(localedir),
  '-DMODELSDIR="@0@"'.format(modelsdir),
]

cc = meson.get_compiler('c')
m_dep        = cc.find_library('m', required : false)
glib_dep     = dependency('glib-2.0', version : '>= 2.76')  # g_string_replace, G_DEFINE_AUTOPTR
json_dep     = dependency('json-glib-1.0')
alsa_dep     = dependency('alsa')
gtk_dep      = dependency('gtk4', version : '>= 4.10')
adw_dep      = dependency('libadwaita-1', version : '>= 1.4')  # AdwNavigationSplitView, AdwToolbarView

# The pure layer, shared by the app and the tests: no ALSA, no GTK.
model_sources = files('src/rc-model.c')

executable('rme-control',
  model_sources + files('src/rc-card.c', 'src/rc-window.c', 'src/main.c'),
  c_args : config_args,
  include_directories : include_directories('src'),
  dependencies : [gtk_dep, adw_dep, glib_dep, json_dep, alsa_dep, m_dep],
  install : true)

subdir('data')
subdir('po')
subdir('tests')
