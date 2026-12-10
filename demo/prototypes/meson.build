# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

# Throwaway spikes (plan P19): not installed. The refresh spike reuses the tracker's seam and the
# bench statistics.
if get_option('tests')
  executable('priel-refresh-spike',
    'refresh-spike.c',
    link_with: [ libebb, bench_stats_lib ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep, m_bench_dep ],
    include_directories: [ priel_inc, ebb_inc, include_directories('../../bench') ],
    c_args: [ '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"' ],
  )
endif

# Plan P07: back swipe versus row swipe, a behaviour prototype for the 6T.
if get_option('examples') and get_option('tests')
  executable('priel-arbitration',
    'arbitration.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep, m_bench_dep ],
    include_directories: [ priel_inc, ebb_inc ],
    c_args: [ '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"' ],
  )

  # P62: selectable bubbles under EbbTextGuard.
  executable('priel-text-guard-demo',
    'text-guard-demo.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep ],
    include_directories: [ priel_inc, ebb_inc, include_directories('../../tests') ],
    c_args: [
      '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"',
      '-DTRACE_DIR="' + meson.project_source_root() / 'bench' / 'traces' + '"',
    ],
  )
endif

# Plan P61: EbbLongPress under a PrielContextBin, on injected touch.
if get_option('examples') and get_option('tests')
  executable('priel-long-press-demo',
    'long-press-demo.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep ],
    include_directories: [ priel_inc, ebb_inc ],
    c_args: [ '-DPRIEL_COMPILATION', '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"' ],
  )
endif

# Plan P63: the refresh view's pointer path, on injected wheel and two-finger scroll.
if get_option('examples') and get_option('tests')
  executable('priel-overscroll-demo',
    'overscroll-demo.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep ],
    include_directories: [ priel_inc, ebb_inc ],
    c_args: [ '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"' ],
  )
endif

# Plan P52: PrielViewPager with its switcher bin, on injected touch and the probe's measurement.
if get_option('examples') and get_option('tests')
  executable('priel-view-pager-demo',
    'view-pager-demo.c',
    '../priel-probe.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep, m_dep ],
    include_directories: [ priel_inc, ebb_inc, include_directories('..'), include_directories('../../tests') ],
    c_args: [
      '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"',
      '-DTRACE_DIR="' + meson.project_source_root() / 'bench' / 'traces' + '"',
    ],
  )
endif

# Plan P58: PrielMediaViewer over five pictures, on injected touch and the probe's measurement.
if get_option('examples') and get_option('tests')
  executable('priel-media-viewer-demo',
    'media-viewer-demo.c',
    '../priel-probe.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep, m_dep ],
    include_directories: [ priel_inc, ebb_inc, include_directories('..'), include_directories('../../tests') ],
    c_args: [
      '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"',
      '-DTRACE_DIR="' + meson.project_source_root() / 'bench' / 'traces' + '"',
    ],
  )
endif

# Plan P54: PrielSelectionGesture and PrielSelectionCheck on a GtkListView and a boxed list.
if get_option('examples') and get_option('tests')
  executable('priel-selection-demo',
    'selection-demo.c',
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep ],
    include_directories: [ priel_inc, ebb_inc ],
  )
endif


# Plan P56: PrielPinnedHeader over 1,000 rows, on injected touch and the probe's measurement.
if get_option('examples') and get_option('tests')
  executable('priel-pinned-header-demo',
    'pinned-header-demo.c',
    '../priel-probe.c',
    link_with: [ libebb ],
    dependencies: [ libpriel_internal_dep, gtk_dep, adw_dep, m_dep ],
    include_directories: [ priel_inc, ebb_inc, include_directories('..'), include_directories('../../tests') ],
    c_args: [
      '-DINJECT_PROGRAM="' + meson.project_source_root() / 'bench' / 'inject' + '"',
      '-DTRACE_DIR="' + meson.project_source_root() / 'bench' / 'traces' + '"',
    ],
  )
endif
