// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

/* The model declaration and the cell codec (docs/design.md sections 3 and 5),
 * offline. The figures are written out longhand: a codec that drifts would
 * show a level the device does not have. argv[1] is the Babyface declaration
 * the package installs. */

#include <glib.h>
#include <math.h>
#include <string.h>

#include "rc-model.h"

static const char *babyface_path;

static void test_babyface(void)
{
	g_autoptr(GError) err = NULL;
	g_autoptr(RcModel) m = rc_model_load_file(babyface_path, &err);
	g_assert_no_error(err);
	g_assert_cmpstr(m->model, ==, "babyface-pro");
	g_assert_cmpuint(m->unity, ==, 32768);
	g_assert_cmpuint(m->max, ==, 65536);
	g_assert_cmpuint(m->destinations->len, ==, 12);
	g_assert_cmpuint(m->rows->len, ==, 3);
	guint cells = 0;
	for (guint r = 0; r < m->rows->len; r++)
		cells += ((RcRow *)g_ptr_array_index(m->rows, r))->sources->len;
	g_assert_cmpuint(cells, ==, 2 + 10 + 12);

	g_autofree char *xp = rc_model_crosspoint_name(m, "PCM", "PH3", "PH3");
	g_assert_cmpstr(xp, ==, "PCM-PH3-PH3 Playback Volume");
	g_autofree char *mic = rc_model_crosspoint_name(m, "Mic", "AN1", "AN2");
	g_assert_cmpstr(mic, ==, "Mic-AN1-AN2 Playback Volume");
	g_autofree char *master = rc_model_master_name(m, "AN1");
	g_assert_cmpstr(master, ==, "Main-Out AN1");

	/* the card line /proc/asound/cards printed on the rig, 2026-08-20 */
	g_assert_true(rc_model_matches(m, "USB-Audio", "RME Babyface Pro (73107815) at usb-0000:80:14.0-6, high speed"));
	g_assert_false(rc_model_matches(m, "HDA-Intel", "RME Babyface Pro (73107815)"));
	g_assert_false(rc_model_matches(m, "USB-Audio", "Focusrite Scarlett 2i2"));
}

static void test_codec(void)
{
	g_autoptr(RcModel) m = rc_model_load_file(babyface_path, NULL);
	g_assert_cmpfloat_with_epsilon(rc_model_value_to_db(m, 32768), 0.0, 1e-9);
	g_assert_cmpfloat_with_epsilon(rc_model_value_to_db(m, 65536), 6.0206, 1e-4);
	g_assert_cmpfloat_with_epsilon(rc_model_value_to_db(m, 16384), -6.0206, 1e-4);
	g_assert_cmpfloat_with_epsilon(rc_model_value_to_db(m, 3277), -20.0, 1e-3);
	g_assert_true(isinf(rc_model_value_to_db(m, 0)) && rc_model_value_to_db(m, 0) < 0);

	g_assert_cmpint(rc_model_db_to_value(m, 0.0), ==, 32768);
	g_assert_cmpint(rc_model_db_to_value(m, -6.0206), ==, 16384);
	g_assert_cmpint(rc_model_db_to_value(m, -20.0), ==, 3277);
	g_assert_cmpint(rc_model_db_to_value(m, 6.0206), ==, 65536);
	g_assert_cmpint(rc_model_db_to_value(m, 20.0), ==, 65536);   /* clamped at the ceiling */
	g_assert_cmpint(rc_model_db_to_value(m, -INFINITY), ==, 0);
	g_assert_cmpint(rc_model_db_to_value(m, NAN), ==, 0);
}

static void refused(const char *json, const char *field)
{
	g_autoptr(GError) err = NULL;
	g_autoptr(RcModel) m = rc_model_parse(json, -1, &err);
	g_assert_null(m);
	g_assert_nonnull(err);
	if (!strstr(err->message, field))
		g_error("refusal '%s' does not name %s", err->message, field);
}

#define GOOD_HEAD "{\"model\":\"x\",\"match\":{\"driver\":\"D\",\"name\":\"N\"},"
#define GOOD_ROWS "\"destinations\":[\"A\"],\"rows\":[{\"row\":\"R\",\"sources\":[\"S\"]}],"

static void test_refusals(void)
{
	g_autoptr(RcModel) ok = rc_model_parse(GOOD_HEAD "\"scale\":{\"kind\":\"linear\",\"unity\":4,\"max\":8}," GOOD_ROWS
		"\"crosspoint\":\"{row}-{src}-{dst}\",\"master\":\"M {dst}\"}", -1, NULL);
	g_assert_nonnull(ok);
	refused(GOOD_HEAD "\"scale\":{\"kind\":\"linear\",\"unity\":8,\"max\":4}," GOOD_ROWS
		"\"crosspoint\":\"{row}-{src}-{dst}\",\"master\":\"M {dst}\"}", "scale.max");
	refused(GOOD_HEAD "\"scale\":{\"kind\":\"log\",\"unity\":4,\"max\":8}," GOOD_ROWS
		"\"crosspoint\":\"{row}-{src}-{dst}\",\"master\":\"M {dst}\"}", "scale.kind");
	refused(GOOD_HEAD "\"scale\":{\"kind\":\"linear\",\"unity\":4,\"max\":8}," GOOD_ROWS
		"\"crosspoint\":\"{row}-{dst}\",\"master\":\"M {dst}\"}", "crosspoint");
	refused(GOOD_HEAD "\"scale\":{\"kind\":\"linear\",\"unity\":4,\"max\":8}," GOOD_ROWS
		"\"crosspoint\":\"{row}-{src}-{dst}\"}", "master");
	refused(GOOD_HEAD "\"scale\":{\"kind\":\"linear\",\"unity\":4,\"max\":8},\"destinations\":[],"
		"\"rows\":[{\"row\":\"R\",\"sources\":[\"S\"]}],\"crosspoint\":\"{row}-{src}-{dst}\",\"master\":\"M {dst}\"}", "destinations");
	refused("{\"model\":\"x\"}", "match.driver");
}

int main(int argc, char **argv)
{
	g_test_init(&argc, &argv, NULL);
	if (argc < 2)
		g_error("usage: test_model <babyface-pro.json>");
	babyface_path = argv[1];
	g_test_add_func("/model/babyface", test_babyface);
	g_test_add_func("/model/codec", test_codec);
	g_test_add_func("/model/refusals", test_refusals);
	return g_test_run();
}
