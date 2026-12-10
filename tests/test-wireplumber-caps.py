#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Pau Aliagas <linuxnow@gmail.com>
"""The WirePlumber drop-in generated from the catalog, read back.

    test-wireplumber-caps.py <gen-wireplumber-caps.py> <catalog.json>

Generates the drop-in, then parses its two rules the way WirePlumber reads them (an SPA-JSON string is a JSON string
for the ASCII text written here) and checks: each rule's document is the catalog's own side (inputs on the capture
node, outputs on the playback node), nothing hand-written; each rule's node regex selects the Babyface's pro-audio
nodes as the rig names them and no other node (another card, the other direction, a non-pro-audio profile).
"""
import importlib.util
import json
import re
import subprocess
import sys
import tempfile

gen_path, catalog_path = sys.argv[1], sys.argv[2]
catalog = json.load(open(catalog_path))

with tempfile.TemporaryDirectory() as d:
    out = d + "/50.conf"
    subprocess.check_call([sys.executable, gen_path, catalog_path, out])
    text = open(out).read()

rules = re.findall(r'node\.name = ("(?:[^"\\]|\\.)*") \} \]\n\s+actions = \{ update-props = \{ omx\.caps = ("(?:[^"\\]|\\.)*") \} \} \}', text)
assert len(rules) == 2, "two rules, one per direction: %d" % len(rules)
by_side = {}
for pat_lit, doc_lit in rules:
    pattern = json.loads(pat_lit)
    doc = json.loads(json.loads(doc_lit))
    sides = [k for k in ("inputs", "outputs") if k in doc]
    assert len(sides) == 1, "a node's document carries ONE side: %s" % sides
    by_side[sides[0]] = (pattern, doc)
    assert doc[sides[0]] == catalog[sides[0]], "the %s side is the catalog's, byte for byte" % sides[0]
    assert doc["model"] == catalog["model"] and doc["v"] == catalog["v"]

CAPTURE = "alsa_input.usb-RME_Babyface_Pro__73107815__2A179F18022B160-00.pro-input-0"
PLAYBACK = "alsa_output.usb-RME_Babyface_Pro__73107815__2A179F18022B160-00.pro-output-0"
OTHERS = [
    "alsa_input.usb-RME_Babyface_Pro__73107815__2A179F18022B160-00.analog-stereo",
    "alsa_input.usb-RME_Fireface_UCX__1234__X-00.pro-input-0",
    "alsa_input.platform-snd_dummy.0.pro-input-0",
    "alsa_output.pci-0000_00_1f.3.pro-output-0",
    "alsa_input.usb-Other_Babyface_Pro_Clone.pro-input-1",
]


def selects(pattern, name):
    assert pattern.startswith("~"), "a regex rule"
    return re.search(pattern[1:], name) is not None


assert selects(by_side["inputs"][0], CAPTURE) and not selects(by_side["inputs"][0], PLAYBACK)
assert selects(by_side["outputs"][0], PLAYBACK) and not selects(by_side["outputs"][0], CAPTURE)
for name in OTHERS:
    for side in by_side.values():
        assert not selects(side[0], name), "%s must not match %s" % (side[0], name)
print("test-wireplumber-caps: ok (2 rules, the catalog's sides, %d node names)" % (2 + len(OTHERS)))
