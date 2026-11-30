# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

m_dep = meson.get_compiler('c').find_library('m', required: false)
gio_dep = dependency('gio-2.0')

# The haptics client talks to feedbackd; -Dhaptics=disabled and non-Linux builds get a no-op.
haptics_enabled = get_option('haptics').allowed() and host_machine.system() == 'linux'
ebb_haptics_source = haptics_enabled ? 'ebb-haptics.c' : 'ebb-haptics-noop.c'

# Internal: not installed, not in the GIR, symbols hidden.
libebb = static_library(
  'ebb',
  'ebb.c',
  'ebb-spring.c',
  'ebb-velocity.c',
  'ebb-rubber-band.c',
  'ebb-edge-damp.c',
  'ebb-fling.c',
  'ebb-decision.c',
  'ebb-swipe-tracker.c',
  'ebb-long-press.c',
  'ebb-text-guard.c',
  'ebb-overscroll.c',
  ebb_haptics_source,
  pic: true,
  gnu_symbol_visibility: 'hidden',
  dependencies: [ m_dep, gio_dep, gtk_dep ],
  install: false,
)

ebb_inc = include_directories('.')

ebb_dep = declare_dependency(
  link_with: libebb,
  include_directories: ebb_inc,
  dependencies: [ m_dep, gio_dep, gtk_dep ],
)

if get_option('tests')
  subdir('tests')
endif
