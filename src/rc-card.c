// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

#include "rc-card.h"

#include <alsa/asoundlib.h>

static void card_free(gpointer p)
{
	RcCard *c = p;
	g_free(c->id);
	g_free(c->driver);
	g_free(c->longname);
	g_free(c);
}

GPtrArray *rc_card_list(GPtrArray *models)
{
	GPtrArray *out = g_ptr_array_new_with_free_func(card_free);
	int index = -1;
	while (snd_card_next(&index) == 0 && index >= 0) {
		g_autofree char *hw = g_strdup_printf("hw:%d", index);
		snd_ctl_t *ctl = NULL;
		if (snd_ctl_open(&ctl, hw, 0) < 0)
			continue;
		snd_ctl_card_info_t *info;
		snd_ctl_card_info_alloca(&info);
		if (snd_ctl_card_info(ctl, info) == 0) {
			RcCard *c = g_new0(RcCard, 1);
			c->index = index;
			c->id = g_strdup(snd_ctl_card_info_get_id(info));
			c->driver = g_strdup(snd_ctl_card_info_get_driver(info));
			c->longname = g_strdup(snd_ctl_card_info_get_longname(info));
			for (guint i = 0; models && i < models->len; i++) {
				const RcModel *m = g_ptr_array_index(models, i);
				if (rc_model_matches(m, c->driver, c->longname)) {
					c->model = m;
					break;
				}
			}
			g_ptr_array_add(out, c);
		}
		snd_ctl_close(ctl);
	}
	return out;
}

gboolean rc_card_read_int(const RcCard *card, const char *element, long *value)
{
	g_autofree char *hw = g_strdup_printf("hw:%d", card->index);
	snd_ctl_t *ctl = NULL;
	if (snd_ctl_open(&ctl, hw, 0) < 0)
		return FALSE;
	snd_ctl_elem_value_t *v;
	snd_ctl_elem_value_alloca(&v);
	snd_ctl_elem_value_set_interface(v, SND_CTL_ELEM_IFACE_MIXER);
	snd_ctl_elem_value_set_name(v, element);
	gboolean ok = snd_ctl_elem_read(ctl, v) == 0;
	if (ok)
		*value = snd_ctl_elem_value_get_integer(v, 0);
	snd_ctl_close(ctl);
	return ok;
}

static gint by_id(gconstpointer a, gconstpointer b)
{
	const RcModel *x = *(RcModel *const *)a;
	const RcModel *y = *(RcModel *const *)b;
	return g_strcmp0(x->model, y->model);
}

GPtrArray *rc_models_load_dir(const char *dir)
{
	GPtrArray *out = g_ptr_array_new_with_free_func((GDestroyNotify)rc_model_free);
	g_autoptr(GDir) d = g_dir_open(dir, 0, NULL);
	if (!d)
		return out;
	const char *name;
	while ((name = g_dir_read_name(d))) {
		if (!g_str_has_suffix(name, ".json"))
			continue;
		g_autofree char *path = g_build_filename(dir, name, NULL);
		g_autoptr(GError) err = NULL;
		RcModel *m = rc_model_load_file(path, &err);
		if (m)
			g_ptr_array_add(out, m);
		else
			g_warning("%s: %s", path, err->message);
	}
	g_ptr_array_sort(out, by_id);
	return out;
}
