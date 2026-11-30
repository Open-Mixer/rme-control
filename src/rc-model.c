// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

#include "rc-model.h"

#include <json-glib/json-glib.h>
#include <math.h>
#include <string.h>

G_DEFINE_QUARK(rc-model-error-quark, rc_model_error)

static void row_free(gpointer p)
{
	RcRow *r = p;
	g_free(r->row);
	g_ptr_array_unref(r->sources);
	g_free(r);
}

void rc_model_free(RcModel *m)
{
	if (!m)
		return;
	g_free(m->model);
	g_free(m->title);
	g_free(m->match_driver);
	g_free(m->match_name);
	g_clear_pointer(&m->destinations, g_ptr_array_unref);
	g_clear_pointer(&m->rows, g_ptr_array_unref);
	g_free(m->crosspoint);
	g_free(m->master);
	g_free(m);
}

static gboolean fail(GError **error, const char *field)
{
	g_set_error(error, RC_MODEL_ERROR, RC_MODEL_ERROR_INVALID, "the declaration has no valid %s", field);
	return FALSE;
}

static char *string_member(JsonObject *o, const char *name)
{
	if (!o || !json_object_has_member(o, name))
		return NULL;
	JsonNode *n = json_object_get_member(o, name);
	if (!JSON_NODE_HOLDS_VALUE(n) || json_node_get_value_type(n) != G_TYPE_STRING)
		return NULL;
	const char *s = json_node_get_string(n);
	return s && *s ? g_strdup(s) : NULL;
}

static GPtrArray *string_array(JsonObject *o, const char *name)
{
	if (!o || !json_object_has_member(o, name) || !JSON_NODE_HOLDS_ARRAY(json_object_get_member(o, name)))
		return NULL;
	JsonArray *a = json_object_get_array_member(o, name);
	guint n = json_array_get_length(a);
	if (n == 0)
		return NULL;
	GPtrArray *out = g_ptr_array_new_with_free_func(g_free);
	for (guint i = 0; i < n; i++) {
		JsonNode *e = json_array_get_element(a, i);
		if (!JSON_NODE_HOLDS_VALUE(e) || json_node_get_value_type(e) != G_TYPE_STRING || !*json_node_get_string(e)) {
			g_ptr_array_unref(out);
			return NULL;
		}
		g_ptr_array_add(out, g_strdup(json_node_get_string(e)));
	}
	return out;
}

static gboolean positive_member(JsonObject *o, const char *name, guint *out)
{
	if (!o || !json_object_has_member(o, name))
		return FALSE;
	JsonNode *n = json_object_get_member(o, name);
	if (!JSON_NODE_HOLDS_VALUE(n) || json_node_get_value_type(n) != G_TYPE_INT64)
		return FALSE;
	gint64 v = json_node_get_int(n);
	if (v <= 0 || v > G_MAXUINT)
		return FALSE;
	*out = (guint)v;
	return TRUE;
}

RcModel *rc_model_parse(const char *json, gssize length, GError **error)
{
	g_autoptr(JsonParser) parser = json_parser_new();
	if (!json_parser_load_from_data(parser, json, length, error))
		return NULL;
	JsonNode *root = json_parser_get_root(parser);
	if (!root || !JSON_NODE_HOLDS_OBJECT(root)) {
		fail(error, "object");
		return NULL;
	}
	JsonObject *o = json_node_get_object(root);
	g_autoptr(RcModel) m = g_new0(RcModel, 1);

	if (!(m->model = string_member(o, "model")) && !fail(error, "model"))
		return NULL;
	m->title = string_member(o, "title");
	if (!m->title)
		m->title = g_strdup(m->model);

	JsonObject *match = json_object_has_member(o, "match") && JSON_NODE_HOLDS_OBJECT(json_object_get_member(o, "match"))
		? json_object_get_object_member(o, "match") : NULL;
	if (!(m->match_driver = string_member(match, "driver")) && !fail(error, "match.driver"))
		return NULL;
	if (!(m->match_name = string_member(match, "name")) && !fail(error, "match.name"))
		return NULL;

	JsonObject *scale = json_object_has_member(o, "scale") && JSON_NODE_HOLDS_OBJECT(json_object_get_member(o, "scale"))
		? json_object_get_object_member(o, "scale") : NULL;
	g_autofree char *kind = string_member(scale, "kind");
	if (g_strcmp0(kind, "linear") != 0 && !fail(error, "scale.kind (linear)"))
		return NULL;
	if (!positive_member(scale, "unity", &m->unity) && !fail(error, "scale.unity"))
		return NULL;
	if ((!positive_member(scale, "max", &m->max) || m->max < m->unity) && !fail(error, "scale.max (at or above unity)"))
		return NULL;

	if (!(m->destinations = string_array(o, "destinations")) && !fail(error, "destinations"))
		return NULL;

	if (!json_object_has_member(o, "rows") || !JSON_NODE_HOLDS_ARRAY(json_object_get_member(o, "rows"))) {
		fail(error, "rows");
		return NULL;
	}
	JsonArray *rows = json_object_get_array_member(o, "rows");
	if (json_array_get_length(rows) == 0) {
		fail(error, "rows");
		return NULL;
	}
	m->rows = g_ptr_array_new_with_free_func(row_free);
	for (guint i = 0; i < json_array_get_length(rows); i++) {
		JsonNode *e = json_array_get_element(rows, i);
		JsonObject *ro = JSON_NODE_HOLDS_OBJECT(e) ? json_node_get_object(e) : NULL;
		RcRow *r = g_new0(RcRow, 1);
		r->row = string_member(ro, "row");
		r->sources = string_array(ro, "sources");
		if (!r->row || !r->sources) {
			g_free(r->row);
			if (r->sources)
				g_ptr_array_unref(r->sources);
			g_free(r);
			fail(error, "rows[].row and rows[].sources");
			return NULL;
		}
		g_ptr_array_add(m->rows, r);
	}

	m->crosspoint = string_member(o, "crosspoint");
	if ((!m->crosspoint || !strstr(m->crosspoint, "{row}") || !strstr(m->crosspoint, "{src}") || !strstr(m->crosspoint, "{dst}"))
	    && !fail(error, "crosspoint (with {row}, {src} and {dst})"))
		return NULL;
	m->master = string_member(o, "master");
	if ((!m->master || !strstr(m->master, "{dst}")) && !fail(error, "master (with {dst})"))
		return NULL;

	return g_steal_pointer(&m);
}

RcModel *rc_model_load_file(const char *path, GError **error)
{
	g_autofree char *text = NULL;
	gsize len = 0;
	if (!g_file_get_contents(path, &text, &len, error))
		return NULL;
	return rc_model_parse(text, (gssize)len, error);
}

gboolean rc_model_matches(const RcModel *m, const char *driver, const char *longname)
{
	return m && driver && longname && g_strcmp0(m->match_driver, driver) == 0 && strstr(longname, m->match_name) != NULL;
}

static char *fill(const char *pattern, const char *row, const char *src, const char *dst)
{
	GString *s = g_string_new(pattern);
	if (row)
		g_string_replace(s, "{row}", row, 0);
	if (src)
		g_string_replace(s, "{src}", src, 0);
	if (dst)
		g_string_replace(s, "{dst}", dst, 0);
	return g_string_free(s, FALSE);
}

char *rc_model_crosspoint_name(const RcModel *m, const char *row, const char *src, const char *dst)
{
	return fill(m->crosspoint, row, src, dst);
}

char *rc_model_master_name(const RcModel *m, const char *dst)
{
	return fill(m->master, NULL, NULL, dst);
}

double rc_model_value_to_db(const RcModel *m, long value)
{
	if (value <= 0)
		return -INFINITY;
	return 20.0 * log10((double)value / (double)m->unity);
}

long rc_model_db_to_value(const RcModel *m, double db)
{
	if (isnan(db) || (isinf(db) && db < 0))
		return 0;
	double v = (double)m->unity * pow(10.0, db / 20.0);
	if (v >= (double)m->max)
		return (long)m->max;
	return lround(v);
}
