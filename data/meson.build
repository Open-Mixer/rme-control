# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

i18n = import('i18n')

desktop_file = i18n.merge_file(
  input : 'org.openmixer.RmeControl.desktop.in',
  output : 'org.openmixer.RmeControl.desktop',
  type : 'desktop',
  po_dir : '../po',
  install : true,
  install_dir : get_option('datadir') / 'applications')

desktop_utils = find_program('desktop-file-validate', required : false)
if desktop_utils.found()
  test('desktop-file', desktop_utils, args : [desktop_file])
endif

metainfo_file = files('org.openmixer.RmeControl.metainfo.xml')
install_data(metainfo_file, install_dir : get_option('datadir') / 'metainfo')
appstream_util = find_program('appstreamcli', required : false)
if appstream_util.found()
  test('metainfo-validate', appstream_util, args : ['validate', '--no-net', metainfo_file])
endif

# The model declarations (docs/design.md section 3): one file per supported model.
install_data(files('models/babyface-pro.json'), install_dir : modelsdir)

# The capability catalog (OpenMixer's node-capabilities spec, section 5c): the card's declared capabilities as an
# omx.caps document, read by consumers from this installed path.
install_data(files('capabilities/babyface-pro.json'), install_dir : capsdir)

# The same catalog as a WirePlumber drop-in, GENERATED from it (tools/gen-wireplumber-caps.py): WirePlumber applies
# the document to the card's nodes as `omx.caps` (the node-capabilities spec, section 5b), so the console reads it
# off the graph and holds no table of the card. The system-level directory a data package installs into.
python = find_program('python3')
wp_caps = custom_target('wireplumber-caps-babyface-pro',
  input : 'capabilities/babyface-pro.json',
  output : '50-rme-control-babyface-pro.conf',
  command : [python, meson.project_source_root() / 'tools' / 'gen-wireplumber-caps.py', '@INPUT@', '@OUTPUT@'],
  depend_files : files('../tools/gen-wireplumber-caps.py'),
  install : true,
  install_dir : wpconfdir)

install_man('rme-control.1')
