// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>

/* rc-card — the ALSA cards on this machine and the one read this application
 * makes of a control element. ALSA's control interface only (docs/design.md
 * section 1). The write half is not here yet (section 4). */
#pragma once

#include <glib.h>

#include "rc-model.h"

typedef struct {
	int index;            /* the ALSA card number */
	char *id;             /* e.g. "Pro73107815" */
	char *driver;         /* e.g. "USB-Audio" */
	char *longname;
	const RcModel *model; /* the declaration it matches, or NULL: listed, never read */
} RcCard;

/* Every card ALSA lists, each matched against `models` (RcModel *). */
GPtrArray *rc_card_list(GPtrArray *models);

/* Read one integer element by name, as the driver reports it. FALSE when the
 * card has no such element: the caller shows it as missing, never as zero. */
gboolean rc_card_read_int(const RcCard *card, const char *element, long *value);

/* The declarations installed in `dir` (one *.json per model), sorted by id. */
GPtrArray *rc_models_load_dir(const char *dir);
