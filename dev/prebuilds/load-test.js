// SPDX-FileCopyrightText: 2026 Pascal Garber
// SPDX-License-Identifier: MIT
//
// Run by load-test.sh under the target's own gjs: importing the namespace makes GI open the typelib
// and g_module_open the library it names, and reading a class forces the type to register.

import Priel from 'gi://Priel?version=0';

if (Priel.SwipeBin.$gtype.name !== 'PrielSwipeBin')
    throw new Error('Priel.SwipeBin did not register');
print(`Priel ${Priel.VERSION_S}`);
