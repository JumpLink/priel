# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

project('priel', 'c',
          version: '0.0.1',
          license: 'LGPL-2.1-or-later',
    meson_version: '>= 1.0.0',
  default_options: [ 'warning_level=2', 'buildtype=debugoptimized', 'c_std=gnu11,c11' ],
)

version_arr = meson.project_version().split('.')
priel_version_major = version_arr[0].to_int()
priel_version_minor = version_arr[1].to_int()
priel_version_micro = version_arr[2].to_int()

# The major API version, as encoded in the library's name: libpriel-0.so.0
apiversion = priel_version_major.to_string()
soversion = 0

gtk_dep = dependency('gtk4', version: '>= 4.24')
adw_dep = dependency('libadwaita-1', version: '>= 1.10')

gi_scanner = find_program('g-ir-scanner', required: get_option('introspection'))
introspection = gi_scanner.found()

add_project_arguments('-DG_LOG_DOMAIN="Priel"', language: 'c')

subdir('behaviour')
subdir('src')

if get_option('tests')
  subdir('bench')
  subdir('tests')
endif

if get_option('examples')
  subdir('demo')
endif

if get_option('documentation')
  subdir('docs')
endif

subdir('po')

summary({
  'introspection': introspection,
  'documentation': get_option('documentation'),
  'tests': get_option('tests'),
  'examples': get_option('examples'),
}, section: 'Build')
