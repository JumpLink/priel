# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

foreach name : [ 'spring', 'velocity', 'rubber-band' ]
  exe = executable('test-ebb-' + name,
    name + '.c',
    dependencies: [ ebb_dep, gtk_dep ],
  )
  test('ebb ' + name, exe, suite: 'core')
endforeach

# AdwSpringAnimation needs a widget, so this one needs a display.
conformance = executable('test-ebb-spring-conformance',
  'spring-conformance.c',
  dependencies: [ ebb_dep, gtk_dep, adw_dep ],
)
test('ebb spring conformance', conformance, suite: 'display')
