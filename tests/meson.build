# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#
# Offline tests: none needs a sound card.

test_model = executable('test_model',
  ['test_model.c'] + model_sources,
  include_directories : include_directories('../src'),
  dependencies : [glib_dep, json_dep, m_dep])
test('model', test_model, args : [meson.project_source_root() / 'data' / 'models' / 'babyface-pro.json'])

# The capability catalog (data/capabilities) is held equal to the model declaration it restates.
test_caps = executable('test_caps',
  ['test_caps.c'] + model_sources,
  include_directories : include_directories('../src'),
  dependencies : [glib_dep, json_dep, m_dep])
test('capabilities', test_caps, args : [
  meson.project_source_root() / 'data' / 'capabilities' / 'babyface-pro.json',
  meson.project_source_root() / 'data' / 'models' / 'babyface-pro.json'])

# A model is a declaration, not code: no source names a model or an element.
test('no-model-literals', find_program('no-model-literals.sh'),
  args : [meson.project_source_root() / 'src'])

# meson.build, the spec and the debian changelog name one version.
test('version-agree', find_program('version-agree.sh'),
  args : [meson.project_source_root(), meson.project_version()])

# The WirePlumber drop-in generated from the catalog: its rules match the card's pro-audio nodes by name and carry the
# catalog's sides as the nodes' omx.caps (tests/test-wireplumber-caps.py reads the generated file back).
test('wireplumber-caps', find_program('python3'), args : [
  meson.project_source_root() / 'tests' / 'test-wireplumber-caps.py',
  meson.project_source_root() / 'tools' / 'gen-wireplumber-caps.py',
  meson.project_source_root() / 'data' / 'capabilities' / 'babyface-pro.json'])
