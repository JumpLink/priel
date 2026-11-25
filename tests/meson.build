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

executable('touch-receiver',
  'touch-receiver.c',
  dependencies: [ gtk_dep ],
)

# Proof that injected touch arrives as touch (plan P03); display tests of gestures rest on it.
inject = find_program('../bench/inject', required: false)
if inject.found() and find_program('python3').found()
  test('touch injection arrives',
    find_program('python3'),
    args: [ inject, '--self-test', meson.project_source_root() / 'bench/traces/slow-drag.trace' ],
    env: { 'PRIEL_TOUCH_RECEIVER': meson.current_build_dir() / 'touch-receiver' },
    suite: 'display',
    timeout: 120,
  )
endif

# The tracker on real widgets, fed by injected touch (plan P04).
if inject.found() and find_program('python3').found()
  test('tracker display',
    executable('test-tracker-display',
      'tracker-display.c',
      dependencies: test_deps,
      include_directories: test_inc,
      link_with: libebb,
      c_args: [
        '-DTRACE_DIR="' + meson.project_source_root() / 'bench' / 'traces' + '"',
        '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"',
      ],
    ),
    suite: 'display',
    timeout: 180,
    # Fullscreen windows on the one private compositor: it must not overlap another touch test.
    is_parallel: false,
  )
endif

# Ebb's tracker against a real AdwSwipeTracker on the same injected touch (plan P05).
if inject.found() and find_program('python3').found()
  test('conformance tracker',
    executable('test-conformance-tracker',
      [ 'conformance-tracker.c', 'adw-swipeable-fixture.c' ],
      dependencies: test_deps,
      include_directories: test_inc,
      link_with: libebb,
      c_args: [
        '-DTRACE_DIR="' + meson.project_source_root() / 'bench' / 'traces' + '"',
        '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"',
      ],
    ),
    suite: 'display',
    timeout: 900,
    is_parallel: false,
  )
endif

# The demo's message row against a stock .rich-list: zero differing pixels (docs/design/demo.md).
if get_option('examples')
  message_list_dir = meson.current_source_dir() / 'reftests' / 'message-list'
  test('reftest message-list: row equals .rich-list', reftest,
    args: [ message_list_dir / 'message-list.ui', meson.current_build_dir() / 'message-list.diff.png', '800x600' ],
    suite: 'visual',
  )
endif
