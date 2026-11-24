# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

if not introspection
  error('-Ddocumentation=true needs -Dintrospection=enabled')
endif

toml_data = configuration_data()
toml_data.set('VERSION', meson.project_version())

priel_toml = configure_file(
  input: 'priel.toml.in',
  output: 'priel.toml',
  configuration: toml_data,
)

dependency('gi-docgen', version: '>= 2021.1',
           fallback: ['gi-docgen', 'dummy_dep'],
           native: true,
           required: true)

gidocgen = find_program('gi-docgen')

custom_target('priel-doc',
  input: [ priel_toml, priel_gir[0] ],
  output: 'priel-@0@'.format(apiversion),
  command: [
    gidocgen,
    'generate',
    '--quiet',
    '--fatal-warnings',
    '--content-dir=' + meson.current_source_dir(),
    '--config=@INPUT0@',
    '--output-dir=@OUTPUT@',
    '--no-namespace-dir',
    '@INPUT1@',
  ],
  build_by_default: true,
  install: true,
  install_dir: get_option('datadir') / 'doc',
)
