# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

m_dep = meson.get_compiler('c').find_library('m', required: false)

# Internal: not installed, not in the GIR, symbols hidden.
libebb = static_library(
  'ebb',
  'ebb.c',
  'ebb-spring.c',
  'ebb-velocity.c',
  'ebb-rubber-band.c',
  pic: true,
  gnu_symbol_visibility: 'hidden',
  dependencies: m_dep,
  install: false,
)

ebb_inc = include_directories('.')

ebb_dep = declare_dependency(
  link_with: libebb,
  include_directories: ebb_inc,
  dependencies: m_dep,
)

if get_option('tests')
  subdir('tests')
endif
