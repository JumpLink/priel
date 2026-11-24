# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

test_inc = [ priel_inc, ebb_inc ]

# Tests link the static library, so they reach *-private.h and hidden symbols.
test_deps = [ libpriel_internal_dep, gtk_dep, adw_dep ]

test_version = executable('test-version',
  'test-version.c',
  dependencies: test_deps,
  include_directories: test_inc,
  link_with: libebb,
)
test('version', test_version, suite: 'core')

render_lib = static_library('render-lib',
  'render-lib.c',
  dependencies: test_deps,
  include_directories: test_inc,
)

executable('render',
  'render.c',
  link_with: render_lib,
  dependencies: test_deps,
)

reftest = executable('reftest',
  'reftest.c',
  link_with: render_lib,
  dependencies: test_deps,
)

# The runner is itself tested: one pair that must match, one that must not.
selftest_dir = meson.current_source_dir() / 'reftests' / 'selftest'
test('reftest selftest: pair passes', reftest,
  args: [ selftest_dir / 'row.ui', meson.current_build_dir() / 'row.diff.png' ],
  suite: 'visual',
)
test('reftest selftest: mismatch is detected', reftest,
  args: [ selftest_dir / 'mismatch.ui', meson.current_build_dir() / 'mismatch.diff.png' ],
  suite: 'visual',
  should_fail: true,
)
