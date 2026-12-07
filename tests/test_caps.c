// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

/* The capability catalog (data/capabilities/babyface-pro.json, the card's omx.caps
 * document of OpenMixer's node-capabilities spec) held equal to the model declaration
 * (data/models/babyface-pro.json) that already states the same card: one set of
 * channel names, one Main-Out element pattern, one linear codec. The catalog is a
 * second statement of those facts for consumers that read no model file; this test is
 * what stops the two drifting. argv[1] the catalog, argv[2] the model declaration. */

#include <glib.h>
#include <json-glib/json-glib.h>
#include <string.h>

#include "rc-model.h"

static const char *caps_path, *model_path;

static JsonObject *load(void)
{
	g_autoptr(JsonParser) p = json_parser_new();
	g_autoptr(GError) err = NULL;
	json_parser_load_from_file(p, caps_path, &err);
	g_assert_no_error(err);
	return json_object_ref(json_node_get_object(json_parser_get_root(p)));
}

/* the port names of one side at a rate, in group order; "{n}" counted from "first" */
static GPtrArray *names(JsonObject *side, const char *rate, GPtrArray *trims)
{
	GPtrArray *out = g_ptr_array_new_with_free_func(g_free);
	JsonArray *groups = json_object_get_array_member(side, "groups");
	for (guint g = 0; g < json_array_get_length(groups); g++) {
		JsonObject *grp = json_array_get_object_element(groups, g);
		gint64 count;
		if (json_object_get_member(grp, "count") && JSON_NODE_HOLDS_OBJECT(json_object_get_member(grp, "count"))) {
			JsonObject *per = json_object_get_object_member(grp, "count");
			count = json_object_has_member(per, rate) ? json_object_get_int_member(per, rate) : 0;
		} else {
			count = json_object_get_int_member(grp, "count");
		}
		gint64 first = json_object_get_int_member(grp, "first");
		const char *label = json_object_get_string_member(grp, "label");
		for (gint64 i = 0; i < count; i++) {
			g_autofree char *num = g_strdup_printf("%" G_GINT64_FORMAT, first + i);
			g_autoptr(GString) s = g_string_new(label);
			g_string_replace(s, "{n}", num, 0);
			g_ptr_array_add(out, g_strdup(s->str));
			if (trims) {
				JsonObject *c = json_object_has_member(grp, "controls") ? json_object_get_object_member(grp, "controls") : NULL;
				JsonObject *t = c && json_object_has_member(c, "trim") ? json_object_get_object_member(c, "trim") : NULL;
				const char *pat = t ? json_object_get_string_member(json_object_get_object_member(t, "alsa"), "name") : "";
				g_autoptr(GString) n = g_string_new(pat);
				g_string_replace(n, "{n}", num, 0);
				g_ptr_array_add(trims, g_strdup(n->str));
			}
		}
	}
	return out;
}

static void test_equals_model(void)
{
	g_autoptr(GError) err = NULL;
	g_autoptr(RcModel) m = rc_model_load_file(model_path, &err);
	g_assert_no_error(err);
	g_autoptr(JsonObject) doc = load();
	g_assert_cmpint(json_object_get_int_member(doc, "v"), ==, 1);

	/* the outputs are the model's destinations, in order, and each trim is the model's master element */
	g_autoptr(GPtrArray) trims = g_ptr_array_new_with_free_func(g_free);
	g_autoptr(GPtrArray) outs = names(json_object_get_object_member(doc, "outputs"), "48000", trims);
	g_assert_cmpuint(outs->len, ==, m->destinations->len);
	for (guint i = 0; i < outs->len; i++) {
		g_assert_cmpstr(g_ptr_array_index(outs, i), ==, g_ptr_array_index(m->destinations, i));
		g_autofree char *master = rc_model_master_name(m, g_ptr_array_index(m->destinations, i));
		g_assert_cmpstr(g_ptr_array_index(trims, i), ==, master);
	}

	/* the inputs are the Mic row then the Line row's sources */
	g_autoptr(GPtrArray) ins = names(json_object_get_object_member(doc, "inputs"), "48000", NULL);
	guint k = 0;
	for (guint r = 0; r < m->rows->len; r++) {
		RcRow *row = g_ptr_array_index(m->rows, r);
		if (strcmp(row->row, "PCM") == 0)
			continue;
		for (guint s = 0; s < row->sources->len; s++, k++) {
			g_assert_cmpuint(k, <, ins->len);
			g_assert_cmpstr(g_ptr_array_index(ins, k), ==, g_ptr_array_index(row->sources, s));
		}
	}
	g_assert_cmpuint(k, ==, ins->len);

	/* the trim codec is the model's scale */
	JsonObject *g0 = json_array_get_object_element(
		json_object_get_array_member(json_object_get_object_member(doc, "outputs"), "groups"), 0);
	JsonObject *codec = json_object_get_object_member(json_object_get_object_member(
		json_object_get_object_member(json_object_get_object_member(g0, "controls"), "trim"), "alsa"), "codec");
	g_assert_cmpuint(json_object_get_int_member(codec, "unity"), ==, m->unity);
	g_assert_cmpuint(json_object_get_int_member(codec, "max"), ==, m->max);

	/* the match is the model's */
	JsonObject *match = json_object_get_object_member(doc, "match");
	g_assert_cmpstr(json_object_get_string_member(match, "driver"), ==, m->match_driver);
	g_assert_cmpstr(json_object_get_string_member(match, "name"), ==, m->match_name);
}

static void test_adat_per_rate(void)
{
	g_autoptr(JsonObject) doc = load();
	g_autoptr(GPtrArray) at96 = names(json_object_get_object_member(doc, "outputs"), "96000", NULL);
	g_assert_cmpuint(at96->len, ==, 10); /* the ADAT run halves to four ports at 96 kHz */
	g_assert_cmpstr(g_ptr_array_index(at96, 9), ==, "ADAT6");
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	if (argc < 3)
		g_error("usage: test_caps <capabilities.json> <model.json>");
	caps_path = argv[1];
	model_path = argv[2];
	g_test_add_func("/caps/equals-model", test_equals_model);
	g_test_add_func("/caps/adat-per-rate", test_adat_per_rate);
	return g_test_run();
}
