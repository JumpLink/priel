# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

# Plan P07: back swipe versus row swipe, a behaviour prototype for the 6T.
if get_option('examples') and get_option('tests')
  executable('priel-arbitration',
    'arbitration.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep, m_bench_dep ],
    include_directories: [ priel_inc, ebb_inc ],
    c_args: [ '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"' ],
  )
endif
