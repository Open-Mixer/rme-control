// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

#include "rc-window.h"

#include <glib/gi18n.h>
#include <math.h>

#include "rc-card.h"

typedef struct {
	GPtrArray *cards;     /* RcCard * */
	AdwNavigationSplitView *split;
} RcWindow;

static void window_free(gpointer p)
{
	RcWindow *w = p;
	g_ptr_array_unref(w->cards);
	g_free(w);
}

/* One cell's text: its dB as the driver reports it, or "missing" for an
 * element the declaration names and the card lacks (never a zero). */
static char *cell_text(const RcCard *card, const char *element)
{
	long v = 0;
	if (!rc_card_read_int(card, element, &v))
		return g_strdup(_("missing"));
	double db = rc_model_value_to_db(card->model, v);
	if (isinf(db))
		return g_strdup("-∞");
	return g_strdup_printf("%+.1f", db);
}

static GtkWidget *matrix_page(const RcCard *card)
{
	const RcModel *m = card->model;
	GtkWidget *grid = gtk_grid_new();
	gtk_grid_set_row_spacing(GTK_GRID(grid), 4);
	gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
	gtk_widget_set_margin_top(grid, 12);
	gtk_widget_set_margin_start(grid, 12);
	gtk_widget_set_margin_end(grid, 12);
	for (guint d = 0; d < m->destinations->len; d++)
		gtk_grid_attach(GTK_GRID(grid), gtk_label_new(g_ptr_array_index(m->destinations, d)), (int)d + 2, 0, 1, 1);
	int y = 1;
	for (guint r = 0; r < m->rows->len; r++) {
		const RcRow *row = g_ptr_array_index(m->rows, r);
		for (guint s = 0; s < row->sources->len; s++, y++) {
			const char *src = g_ptr_array_index(row->sources, s);
			gtk_grid_attach(GTK_GRID(grid), gtk_label_new(row->row), 0, y, 1, 1);
			gtk_grid_attach(GTK_GRID(grid), gtk_label_new(src), 1, y, 1, 1);
			for (guint d = 0; d < m->destinations->len; d++) {
				g_autofree char *el = rc_model_crosspoint_name(m, row->row, src, g_ptr_array_index(m->destinations, d));
				g_autofree char *text = cell_text(card, el);
				gtk_grid_attach(GTK_GRID(grid), gtk_label_new(text), (int)d + 2, y, 1, 1);
			}
		}
	}
	gtk_grid_attach(GTK_GRID(grid), gtk_label_new(_("Master")), 0, y, 2, 1);
	for (guint d = 0; d < m->destinations->len; d++) {
		g_autofree char *el = rc_model_master_name(m, g_ptr_array_index(m->destinations, d));
		g_autofree char *text = cell_text(card, el);
		gtk_grid_attach(GTK_GRID(grid), gtk_label_new(text), (int)d + 2, y, 1, 1);
	}
	GtkWidget *scroll = gtk_scrolled_window_new();
	gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroll), grid);
	gtk_widget_set_vexpand(scroll, TRUE);
	return scroll;
}

static GtkWidget *content_for(const RcCard *card)
{
	if (!card->model) {
		AdwStatusPage *p = ADW_STATUS_PAGE(adw_status_page_new());
		adw_status_page_set_title(p, card->longname);
		adw_status_page_set_description(p, _("This card is not supported: no model declaration matches it, so nothing is read from it."));
		return GTK_WIDGET(p);
	}
	GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
	GtkWidget *note = gtk_label_new(_("Values as the driver reports them (dB). Read only."));
	gtk_widget_add_css_class(note, "dim-label");
	gtk_box_append(GTK_BOX(box), note);
	gtk_box_append(GTK_BOX(box), matrix_page(card));
	return box;
}

static void on_row_selected(GtkListBox *list, GtkListBoxRow *row, gpointer data)
{
	RcWindow *w = data;
	if (!row)
		return;
	const RcCard *card = g_ptr_array_index(w->cards, (guint)gtk_list_box_row_get_index(row));
	AdwToolbarView *tv = ADW_TOOLBAR_VIEW(adw_toolbar_view_new());
	adw_toolbar_view_add_top_bar(tv, adw_header_bar_new());
	adw_toolbar_view_set_content(tv, content_for(card));
	AdwNavigationPage *page = adw_navigation_page_new(GTK_WIDGET(tv), card->model ? card->model->title : card->id);
	adw_navigation_split_view_set_content(w->split, page);
	adw_navigation_split_view_set_show_content(w->split, TRUE);
	(void)list;
}

GtkWidget *rc_window_new(AdwApplication *app, GPtrArray *models)
{
	RcWindow *w = g_new0(RcWindow, 1);
	w->cards = rc_card_list(models);

	GtkWidget *win = adw_application_window_new(GTK_APPLICATION(app));
	gtk_window_set_title(GTK_WINDOW(win), _("RME Control"));
	gtk_window_set_default_size(GTK_WINDOW(win), 1000, 640);
	g_object_set_data_full(G_OBJECT(win), "rc-window", w, window_free);

	GtkWidget *list = gtk_list_box_new();
	gtk_widget_add_css_class(list, "navigation-sidebar");
	for (guint i = 0; i < w->cards->len; i++) {
		const RcCard *c = g_ptr_array_index(w->cards, i);
		AdwActionRow *r = ADW_ACTION_ROW(adw_action_row_new());
		adw_preferences_row_set_title(ADW_PREFERENCES_ROW(r), c->model ? c->model->title : c->id);
		adw_action_row_set_subtitle(r, c->model ? c->longname : _("not supported"));
		gtk_list_box_append(GTK_LIST_BOX(list), GTK_WIDGET(r));
	}
	AdwToolbarView *side = ADW_TOOLBAR_VIEW(adw_toolbar_view_new());
	adw_toolbar_view_add_top_bar(side, adw_header_bar_new());
	if (w->cards->len == 0) {
		AdwStatusPage *empty = ADW_STATUS_PAGE(adw_status_page_new());
		adw_status_page_set_title(empty, _("No sound cards"));
		adw_toolbar_view_set_content(side, GTK_WIDGET(empty));
	} else {
		adw_toolbar_view_set_content(side, list);
	}

	w->split = ADW_NAVIGATION_SPLIT_VIEW(adw_navigation_split_view_new());
	adw_navigation_split_view_set_sidebar(w->split, adw_navigation_page_new(GTK_WIDGET(side), _("Cards")));
	AdwStatusPage *pick = ADW_STATUS_PAGE(adw_status_page_new());
	adw_status_page_set_title(pick, _("Choose a card"));
	adw_navigation_split_view_set_content(w->split, adw_navigation_page_new(GTK_WIDGET(pick), _("RME Control")));
	g_signal_connect(list, "row-selected", G_CALLBACK(on_row_selected), w);

	adw_application_window_set_content(ADW_APPLICATION_WINDOW(win), GTK_WIDGET(w->split));
	return win;
}
