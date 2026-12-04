/**************************************************************************
 **
 ** sngrep - SIP Messages flow viewer
 **
 ** Copyright (C) 2013-2026 Ivan Alonso (Kaian)
 ** Copyright (C) 2013-2026 Irontec SL. All rights reserved.
 **
 ** This program is free software: you can redistribute it and/or modify
 ** it under the terms of the GNU General Public License as published by
 ** the Free Software Foundation, either version 3 of the License, or
 ** (at your option) any later version.
 **
 ** This program is distributed in the hope that it will be useful,
 ** but WITHOUT ANY WARRANTY; without even the implied warranty of
 ** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 ** GNU General Public License for more details.
 **
 ** You should have received a copy of the GNU General Public License
 ** along with this program.  If not, see <http://www.gnu.org/licenses/>.
 **
 ****************************************************************************/
/**
 * @file test_018.c
 *
 * Unit tests for the default keybindings and for removing keybindings
 * (key_unbind_action), as done by the unbind lines of sngreprc.
 */
#include "config.h"
#include <assert.h>
#include "../src/keybinding.h"
#include "../src/setting.h"
#include "../src/curses/ui_manager.h"

int
main(void)
{
    key_binding_t *bind;

    // Actions with a single key show it in the alternative footer hints
    setting_set_value(SETTING_ALTKEY_HINT, "on");
    assert(key_action_key(ACTION_CLEAR_CALLS_SOFT) == KEY_F(9));
    assert(key_action_key(ACTION_HPPAGE) == KEY_CTRL('U'));
    setting_set_value(SETTING_ALTKEY_HINT, "off");

    // Removing one key keeps the other keys of the action
    key_unbind_action(ACTION_SHOW_HELP, 'h');
    bind = key_binding_data(ACTION_SHOW_HELP);
    assert(bind->bindcnt == 3);
    assert(bind->keys[0] == KEY_F(1));
    assert(bind->keys[1] == 'H');
    assert(bind->keys[2] == '?');
    assert(key_find_action('?', 0) == ACTION_SHOW_HELP);

    // The first remaining key is the one shown in the footer hints
    key_unbind_action(ACTION_PREV_SCREEN, KEY_ESC);
    assert(key_action_key(ACTION_PREV_SCREEN) == 'q');

    // Keys can be bound again after removing one
    key_bind_action(ACTION_SHOW_HELP, 'x');
    assert(key_find_action('x', 0) == ACTION_SHOW_HELP);
    return 0;
}
