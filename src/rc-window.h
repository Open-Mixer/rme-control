// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
#pragma once

#include <adwaita.h>

/* The main window: the cards on the left; the selected card's matrix and
 * masters on the right, read-only, as the driver reports them. */
GtkWidget *rc_window_new(AdwApplication *app, GPtrArray *models);
