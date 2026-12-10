# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

# Benchmarks use the `bench` suite and never gate a commit; the corpus check is `core`.
m_bench_dep = meson.get_compiler('c').find_library('m', required: false)

bench_stats = executable('stats',
  'stats.c',
  dependencies: m_bench_dep,
)
test('bench stats self-test', bench_stats, args: [ '--self-test' ], suite: 'core')

bench_stats_lib = static_library('bench-stats',
  'stats.c',
  c_args: [ '-DBENCH_STATS_NO_MAIN' ],
)

bench_replay = executable('replay',
  'replay.c',
  link_with: bench_stats_lib,
  dependencies: m_bench_dep,
)

fs = import('fs')

py = import('python').find_installation('python3')
trace_list = run_command(py, '-c',
  'import glob; print("\\n".join(sorted(p.replace(chr(92), "/") for p in glob.glob("traces/*.trace") + glob.glob("traces/media-viewer/*.trace"))))',
  check: true)
foreach trace : trace_list.stdout().strip().split('\n')
  test('replay ' + fs.stem(trace), bench_replay,
    args: [ files(trace) ],
    suite: 'core',
  )
endforeach
