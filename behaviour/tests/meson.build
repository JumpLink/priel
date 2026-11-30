# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

foreach name : [ 'spring', 'velocity', 'rubber-band', 'edge-damp', 'decision', 'overscroll' ]
  exe = executable('test-ebb-' + name,
    name + '.c',
    dependencies: [ ebb_dep, gtk_dep ],
  )
  test('ebb ' + name, exe, suite: [ 'core', 'behaviour' ])
endforeach

foreach name : [ 'fling', 'fling-accumulate' ]
  test('ebb ' + name.replace('-', ' '),
    executable('test-ebb-' + name, name + '.c', dependencies: [ ebb_dep, gtk_dep ]),
    suite: [ 'core', 'behaviour' ],
  )
endforeach

# AdwSpringAnimation needs a widget, so this one needs a display.
conformance = executable('test-ebb-spring-conformance',
  'spring-conformance.c',
  dependencies: [ ebb_dep, gtk_dep, adw_dep ],
)
test('ebb spring conformance', conformance, suite: [ 'display', 'behaviour' ])

# EbbTextGuard's seam on a real label (P62).
test('ebb text guard',
  executable('test-ebb-text-guard', 'text-guard.c', dependencies: [ ebb_dep, gtk_dep ]),
  suite: [ 'display', 'behaviour' ],
)

# The haptics tests need the Adwaita map, which lives in src/ (taste is not behaviour). Only its
# one file is compiled in, so behaviour/ stays free of the library.
haptics_preset = files('../../src/priel-adwaita-preset.c')
haptics_inc = include_directories('../../src')

# The tracker through its seam: no widget, so no display. The preset is the Adwaita one from src/.
test('ebb tracker',
  executable('test-ebb-tracker',
    'tracker.c',
    haptics_preset,
    dependencies: [ ebb_dep, gtk_dep ],
    include_directories: haptics_inc,
    c_args: [ '-DTRACE_DIR="' + meson.project_source_root() / 'bench' / 'traces' + '"' ],
  ),
  suite: [ 'core', 'behaviour' ],
)
haptics_fire = executable('haptics-fire',
  'haptics-fire.c',
  haptics_preset,
  dependencies: [ ebb_dep, gio_dep ],
  include_directories: haptics_inc,
)
if haptics_enabled
  test('ebb haptics',
    executable('test-ebb-haptics',
      'haptics.c',
      haptics_preset,
      dependencies: [ ebb_dep, gio_dep ],
      include_directories: haptics_inc,
      c_args: [ '-DHAPTICS_DOC="' + meson.project_source_root() / 'docs' / 'haptics.md' + '"' ],
    ),
    suite: [ 'core', 'behaviour' ],
  )
endif

# EbbLongPress through its seam. The real gesture runs in demo/prototypes/long-press-demo.
test('ebb long press',
  executable('test-ebb-long-press', 'long-press.c', dependencies: [ ebb_dep, gtk_dep ]),
  suite: [ 'core', 'behaviour' ],
)
