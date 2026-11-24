# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

# Internal: not installed, not in the GIR, symbols hidden.
libebb = static_library(
  'ebb',
  'ebb.c',
  pic: true,
  gnu_symbol_visibility: 'hidden',
  install: false,
)

ebb_inc = include_directories('.')
