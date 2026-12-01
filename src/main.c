// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

/* rme-control — manage an RME audio interface through ALSA's control
 * interface: its sample rate, clock source, routing and mixer, and levels
 * (docs/design.md). This build is the read half: it lists the cards, matches
 * each to a model declaration and shows what the driver reports. */

#include <adwaita.h>
#include <glib/gi18n.h>
#include <locale.h>

#include "rc-card.h"
#include "rc-window.h"

/* The model declarations: RME_CONTROL_MODELS_DIR (developers, tests), else the
 * installed directory. */
static const char *models_dir(void)
{
	const char *env = g_getenv("RME_CONTROL_MODELS_DIR");
	return env && *env ? env : MODELSDIR;
}

static void on_activate(GApplication *app, gpointer data)
{
	GPtrArray *models = data;
	GtkWindow *win = gtk_application_get_active_window(GTK_APPLICATION(app));
	if (!win)
		win = GTK_WINDOW(rc_window_new(ADW_APPLICATION(app), models));
	gtk_window_present(win);
}

int main(int argc, char **argv)
{
	setlocale(LC_ALL, "");
	bindtextdomain(GETTEXT_PACKAGE, LOCALEDIR);
	bind_textdomain_codeset(GETTEXT_PACKAGE, "UTF-8");
	textdomain(GETTEXT_PACKAGE);

	g_autoptr(GPtrArray) models = rc_models_load_dir(models_dir());
	g_autoptr(AdwApplication) app = adw_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
	g_signal_connect(app, "activate", G_CALLBACK(on_activate), models);
	return g_application_run(G_APPLICATION(app), argc, argv);
}
