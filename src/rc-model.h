// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

/* rc-model — a supported RME model, read from its declaration (docs/design.md
 * section 3), and the one cell codec every view uses (section 5). No ALSA and
 * no GTK here: the tests drive it offline. */
#pragma once

#include <glib.h>

typedef struct {
	char *row;            /* "Mic", "Line", "PCM" */
	GPtrArray *sources;   /* char *, in the device's order */
} RcRow;

typedef struct {
	char *model;          /* the declaration's id, e.g. "babyface-pro" */
	char *title;
	char *match_driver;   /* an ALSA card's driver, e.g. "USB-Audio" */
	char *match_name;     /* a substring of the card's long name */
	guint unity;          /* the linear value of 0 dB */
	guint max;            /* the ceiling */
	GPtrArray *destinations; /* char * */
	GPtrArray *rows;      /* RcRow * */
	char *crosspoint;     /* the crosspoint element pattern, with {row}, {src}, {dst} */
	char *master;         /* the master element pattern, with {dst} */
} RcModel;

#define RC_MODEL_ERROR (rc_model_error_quark())
GQuark rc_model_error_quark(void);
typedef enum { RC_MODEL_ERROR_INVALID } RcModelError;

/* Parse a declaration; NULL with a GError naming the field on any fault. */
RcModel *rc_model_parse(const char *json, gssize length, GError **error);
RcModel *rc_model_load_file(const char *path, GError **error);
void rc_model_free(RcModel *m);
G_DEFINE_AUTOPTR_CLEANUP_FUNC(RcModel, rc_model_free)

/* Whether an ALSA card (its driver and long name) is this model. */
gboolean rc_model_matches(const RcModel *m, const char *driver, const char *longname);

/* The element names: the pattern with its placeholders filled. */
char *rc_model_crosspoint_name(const RcModel *m, const char *row, const char *src, const char *dst);
char *rc_model_master_name(const RcModel *m, const char *dst);

/* The codec: dB = 20 log10(value / unity), 0 is -INFINITY; the inverse rounds
 * and clamps to [0, max], and -INFINITY is 0. */
double rc_model_value_to_db(const RcModel *m, long value);
long rc_model_db_to_value(const RcModel *m, double db);
