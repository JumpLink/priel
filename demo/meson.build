# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

i18n = import('i18n')

m_dep = meson.get_compiler('c').find_library('m', required: false)

demo_c_args = [ '-DGETTEXT_PACKAGE="priel"' ]
demo_inc = include_directories('.', 'data')

# The data set and the message row, shared by all six scenes.
demo_common = static_library('demo-common',
  'demo-message.c',
  'demo-message-list.c',
  'data/demo-data.c',
  c_args: demo_c_args,
  dependencies: [ gtk_dep, adw_dep, libpriel_dep ],
  include_directories: demo_inc,
)

demo_common_dep = declare_dependency(
  link_with: demo_common,
  dependencies: [ gtk_dep, adw_dep, libpriel_dep ],
  include_directories: demo_inc,
)

desktop_file = i18n.merge_file(
  input: 'eu.jumplink.PrielDemo.desktop.in',
  output: 'eu.jumplink.PrielDemo.desktop',
  type: 'desktop',
  po_dir: '../po',
  install: true,
  install_dir: get_option('datadir') / 'applications',
)

metainfo_file = i18n.merge_file(
  input: 'eu.jumplink.PrielDemo.metainfo.xml.in',
  output: 'eu.jumplink.PrielDemo.metainfo.xml',
  po_dir: '../po',
  install: true,
  install_dir: get_option('datadir') / 'metainfo',
)

icon_dir = get_option('datadir') / 'icons' / 'hicolor'
install_data('icons/hicolor/scalable/apps/eu.jumplink.PrielDemo.svg',
  install_dir: icon_dir / 'scalable' / 'apps',
)
install_data('icons/hicolor/symbolic/apps/eu.jumplink.PrielDemo-symbolic.svg',
  install_dir: icon_dir / 'symbolic' / 'apps',
)

gnome = import('gnome')
demo_resources = gnome.compile_resources('priel-demo-resources',
  configure_file(input: 'eu.jumplink.PrielDemo.gresource.xml',
                 output: 'eu.jumplink.PrielDemo.gresource.xml', copy: true),
  source_dir: [ meson.current_source_dir(), meson.current_build_dir() ],
  dependencies: [ metainfo_file ],
)

executable('priel-demo',
  'main.c',
  'priel-demo-window.c',
  'priel-probe.c',
  'scenes/priel-demo-scene.c',
  demo_resources,
  c_args: demo_c_args,
  dependencies: [ demo_common_dep, libpriel_dep, m_dep ],
  include_directories: [ demo_inc, include_directories('scenes') ],
  install: true,
)

subdir('prototypes')
