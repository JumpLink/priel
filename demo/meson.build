# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT

demo_c_args = [ '-DGETTEXT_PACKAGE="priel"' ]
demo_inc = include_directories('.', 'data')

# The data set and the message row, shared by all six scenes.
demo_common = static_library('demo-common',
  'demo-message.c',
  'demo-message-list.c',
  'data/demo-data.c',
  c_args: demo_c_args,
  dependencies: [ gtk_dep, adw_dep ],
  include_directories: demo_inc,
)

demo_common_dep = declare_dependency(
  link_with: demo_common,
  dependencies: [ gtk_dep, adw_dep ],
  include_directories: demo_inc,
)
