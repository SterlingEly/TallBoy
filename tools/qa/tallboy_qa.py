#!/usr/bin/env python3
"""TallBoy emulator QA: build fake-data scenarios and screenshot them on every platform.

Each scenario becomes build/qa_scenario.h, which src/main.c picks up through __has_include
(QA_SETUP runs after the saved settings load; QA_HEALTH runs at the end of every health update).
Without that file the hooks compile to nothing, so normal and CloudPebble builds are unaffected.
The script deletes the header when it finishes and rebuilds the plain face.

Usage (from the repo root, Pebble SDK and emulators installed; see PROJECT_CONTEXT.md):
    python3 tools/qa/tallboy_qa.py OUT_DIR [--platforms chalk,gabbro] [--scenarios wide_long,stack_l]

Writes OUT_DIR/<scenario>/<platform>.png, an upscaled OUT_DIR/<scenario>/<platform>@2x.png,
and OUT_DIR/contact-<scenario>.png (all platforms side by side, if Pillow is installed).
"""
import argparse
import datetime
import glob
import os
import shutil
import subprocess
import tempfile
import sys
import time
from zoneinfo import ZoneInfo

PLATFORMS = ["aplite", "basalt", "chalk", "diorite", "emery", "flint", "gabbro"]
TZ = ZoneInfo("America/New_York")

# Slot IDs (src/main.c SlotType)
EMPTY, DAY, DATE, DAY_DATE, TEMP, WEATHER, STEPS, DISTANCE, EXP_STEPS, PACE, CALORIES, HEART = range(12)
SUNRISE, SUNSET, DAYLIGHT, BATTERY, BLUETOOTH, SUN_TIMES, STEPS_EXP, EXP_PACE, BAT_BT = range(12, 21)
UV, LIGHT_REM, UV_LIGHT, WEATHER_UV, TYPICAL_DAY, CALORIES_TOT, SLEEP, AQI, TEMP_UV_AQI = range(22, 31)
STEPS_DIST, CAL_HEART, CAL_SPLIT, DAY_DATE_TEMP, STEPS_PACE = range(31, 36)

# Settings enums
INFO_ALWAYS = 2
WIDE, STACK_L, STACK_R = 0, 1, 2
DYNAMIC, STATIC, PACE_DARK, PACE_MED, PACE_LIGHT, PACE_VIVID = range(6)

# A typical mid-morning: on pace, mild weather, moderate UV/AQI.
BASE = dict(
    when=datetime.datetime(2026, 9, 30, 10, 8, tzinfo=TZ),  # Wednesday, September 30
    clock="12h",
    info=None,               # None = full-time view; else WIDE / STACK_L / STACK_R (always on)
    wide=[DAY_DATE, WEATHER, EMPTY, STEPS, SUN_TIMES, BATTERY],
    stack=[DAY, DATE, TEMP, STEPS, HEART, PACE, BATTERY, SLEEP],
    color=PACE_MED,
    temp_f=True, dist_mi=True,
    steps=6234, expected=5400, typical_day=10850, distance_m=4870,
    cal_active=412, cal_resting=1380, hr=72, sleep_s=7 * 3600 + 12 * 60,
    temp_f_val=72, temp_c_val=22, wcode=2, uv=6, aqi=42,
    sunrise=(6, 52), sunset=(18, 41), sunrise_tom=(6, 53),
    battery=60, charging=False, bt=True, peek=False,
    lead_zero=True,          # 12h hour "08:04"; False = the "8:04" option
)

# Longest realistic value of every field, for the worst-case scenarios below.
WORST = dict(
    when=datetime.datetime(2026, 9, 30, 9, 59, tzinfo=TZ),
    steps=99999, expected=99999, typical_day=99999, distance_m=160930,
    cal_active=9999, cal_resting=9999, hr=199, sleep_s=12 * 3600 + 59 * 60,
    temp_f_val=100, temp_c_val=38, wcode=2, uv=11, aqi=500,
    sunrise=(10, 59), sunset=(12, 59), sunrise_tom=(10, 59), battery=100, charging=True, bt=False,
)

SCENARIOS = {
    # Full-time view, on pace (green on medium palette).
    "full": dict(),
    # Full-time view with the Quick View panel up (round: tops pinned, bottoms shortened).
    "full_peek": dict(peek=True),
    # Wide layout, worst-case long strings in every slot.
    "wide_long": dict(info=WIDE, wide=[DAY_DATE, WEATHER, TEMP_UV_AQI, STEPS_EXP, UV_LIGHT, CALORIES_TOT],
                      wcode=2, steps=12345, expected=10500, distance_m=9870),
    # Wide layout, the other combos.
    "wide_mix": dict(info=WIDE, wide=[DATE, WEATHER_UV, EXP_PACE, STEPS, CALORIES, BAT_BT],
                     bt=False, charging=True, battery=85, hr=118),
    # Wide layout with the Quick View panel up (round ignores it).
    "wide_peek": dict(info=WIDE, peek=True),
    # Stacked left, eight slots.
    "stack_l": dict(info=STACK_L),
    # Stacked with only three lines (and empty slots between): the lines sit centered beside the digits at the
    # wide pitch, not spread to the column's ends (2026-12-12).
    "stack_few": dict(info=STACK_L, stack=[DAY_DATE, EMPTY, STEPS, EMPTY, PACE, EMPTY, EMPTY, EMPTY]),
    # Stacked right, other slots incl. 12h solar times and long-ish values.
    "stack_r": dict(info=STACK_R, stack=[DAY_DATE, WEATHER, EXP_STEPS, CALORIES, SUNRISE, SUNSET, DAYLIGHT, AQI],
                    when=datetime.datetime(2026, 9, 30, 12, 59, tzinfo=TZ)),
    # Stacked left, remaining slots and big numbers.
    "stack_big": dict(info=STACK_L, stack=[UV, LIGHT_REM, TYPICAL_DAY, CALORIES_TOT, DISTANCE, BLUETOOTH, SUN_TIMES, AQI],
                      steps=23456, expected=9000, typical_day=12345, distance_m=160930,
                      cal_active=1234, cal_resting=1890, uv=11, aqi=312, bt=False,
                      sunrise=(5, 25), sunset=(20, 31)),
    # Extremes: very far ahead of pace (violet), freezing, 24h clock.
    "extreme": dict(info=WIDE, wide=[DAY_DATE, WEATHER, PACE, STEPS, HEART, SLEEP],
                    clock="24h", steps=98765, expected=4000, temp_f_val=-12, temp_c_val=-24, wcode=75,
                    hr=188, sleep_s=11 * 3600 + 59 * 60, when=datetime.datetime(2026, 12, 23, 23, 58, tzinfo=TZ)),
    # No step data on the Light pace palette: background falls back to black, digits must stay white.
    "nodata_light": dict(color=PACE_LIGHT, steps=0, expected=-1, typical_day=-1, distance_m=0,
                         cal_active=0, cal_resting=0, hr=0, sleep_s=-1),
    # Health can't give numbers (permission off): -1 everywhere. Lines read "--", never a made-up 0 (2026-12-09).
    "nodata_health": dict(info=WIDE, wide=[DAY_DATE, STEPS_DIST, CALORIES, CAL_HEART, CALORIES_TOT, BATTERY],
                          steps=-1, expected=-1, typical_day=-1, distance_m=-1,
                          cal_active=-1, cal_resting=-1, hr=0, sleep_s=-1),
    # Light pace palette with data (light background, black digits), stacked.
    "light_stack": dict(info=STACK_R, color=PACE_LIGHT),
    # Worst-case widths (v3.71 fit-to-space check): the longest value of every option, so each line
    # shows which of its forms fits that box. Wednesday, September 30 is the widest day and date.
    "wide_worst": dict(WORST, info=WIDE, wide=[DAY_DATE, WEATHER, TEMP_UV_AQI, STEPS_EXP, CAL_SPLIT, UV_LIGHT]),
    "wide_worst2": dict(WORST, info=WIDE, wide=[DATE, STEPS_DIST, CAL_HEART, SUN_TIMES, EXP_PACE, BAT_BT]),
    "stack_worst": dict(WORST, info=STACK_L, stack=[DAY, DAY_DATE, EXP_STEPS, TYPICAL_DAY, CALORIES, CALORIES_TOT, SUNRISE, LIGHT_REM]),
    "stack_worst2": dict(WORST, info=STACK_R, stack=[DATE, WEATHER, STEPS, HEART, SLEEP, UV, DAYLIGHT, AQI]),
    # The "8:04" option (no leading zero): the three digits must recenter in every layout.
    "nozero_full": dict(lead_zero=False, when=datetime.datetime(2026, 9, 30, 8, 4, tzinfo=TZ)),
    "nozero_wide": dict(lead_zero=False, info=WIDE, when=datetime.datetime(2026, 9, 30, 8, 4, tzinfo=TZ)),
    "nozero_stack_l": dict(lead_zero=False, info=STACK_L, when=datetime.datetime(2026, 9, 30, 8, 4, tzinfo=TZ)),
    "nozero_stack_r": dict(lead_zero=False, info=STACK_R, when=datetime.datetime(2026, 9, 30, 8, 4, tzinfo=TZ)),
    # 2026-12-07 fixes.
    # Phone lost at rest: since 2026-12-10 nothing should show (no standalone mark); a Bluetooth line says "no bt".
    # Health platforms only (BT can only be faked there).
    "lost_full": dict(bt=False),
    # The first-run lines, stacked: heart rate shows only where the watch has a sensor; the phone is lost.
    "defaults_stack": dict(info=STACK_L, stack=[DAY_DATE, STEPS, PACE, HEART, WEATHER, BATTERY, BLUETOOTH, EMPTY],
                           bt=False),
    # Just after midnight: 120 steps against a typical 40. Under the 300 floor, so black and no pace line.
    "pace_floor": dict(info=STACK_L, stack=[DAY_DATE, STEPS, PACE, EXP_PACE, WEATHER, BATTERY, EMPTY, EMPTY],
                       steps=120, expected=40, when=datetime.datetime(2026, 9, 30, 0, 40, tzinfo=TZ)),
    # An early walk: 900 steps at 6:10 against a typical 40. 300 is the yardstick, so 300%: blue.
    "pace_early": dict(info=STACK_L, stack=[DAY_DATE, STEPS, PACE, EXP_PACE, WEATHER, BATTERY, EMPTY, EMPTY],
                       steps=900, expected=40, when=datetime.datetime(2026, 9, 30, 6, 10, tzinfo=TZ)),
    # Past 1000% the face goes black again, with white digits even on the Light palette.
    "pace_black": dict(color=PACE_LIGHT, steps=45000, expected=4000),
    # 2026-12-10: the two new combos (day & date · temp, steps · pace) and pace's own gauge icon.
    "combos_wide": dict(info=WIDE, wide=[DAY_DATE_TEMP, PACE, EMPTY, STEPS_PACE, EMPTY, EMPTY]),
    "combos_worst": dict(WORST, info=WIDE, wide=[DAY_DATE_TEMP, PACE, EMPTY, STEPS_PACE, EMPTY, EMPTY]),
    # The combos on the inner lines, where a round watch has the most room.
    "combos_inner": dict(info=WIDE, wide=[PACE, DAY_DATE_TEMP, EMPTY, STEPS_PACE, BATTERY, EMPTY]),
    # Phone lost with no bottom lines (wide, lines above only; full view at 10:22). The corner rune once showed here;
    # since 2026-12-10 (dropped) the face should look exactly as with the phone connected.
    "lost_wide_top": dict(info=WIDE, wide=[DAY_DATE, WEATHER, EMPTY, EMPTY, EMPTY, EMPTY], bt=False),
    "lost_flat2": dict(bt=False, when=datetime.datetime(2026, 9, 30, 10, 22, tzinfo=TZ)),
    # Aplite's own default lines (main.c PBL_PLATFORM_APLITE s_cfg_wide / s_cfg_stack).
    "aplite_wide": dict(info=WIDE, wide=[DAY_DATE, WEATHER, EMPTY, SUN_TIMES, BAT_BT, EMPTY]),
    "aplite_stack": dict(info=STACK_L, stack=[DAY, DATE, WEATHER, SUNRISE, SUNSET, BATTERY, BLUETOOTH, EMPTY]),
    # Sun times follow a 24h watch.
    "sun_24h": dict(info=STACK_R, clock="24h", stack=[DAY_DATE, SUN_TIMES, SUNRISE, SUNSET, WEATHER, EMPTY, EMPTY, EMPTY],
                    when=datetime.datetime(2026, 9, 30, 18, 30, tzinfo=TZ)),
    # 2026-12-15 "Always SUN 14": Friday, July 10 is one of the few dates whose "FRI JUL 10" squeezes into a 144 px
    # stacked line. Narrow lines must still read "FRI 10" (the short form is picked by the widest date, so it never
    # changes from day to day); the wide layout and the larger watches keep the month.
    "stack_sun14": dict(info=STACK_L, stack=[DAY_DATE, DAY_DATE_TEMP, STEPS, PACE, EMPTY, EMPTY, EMPTY, EMPTY],
                        when=datetime.datetime(2026, 7, 10, 10, 8, tzinfo=TZ)),
    "wide_sun14": dict(info=WIDE, wide=[DAY_DATE, DAY_DATE_TEMP, EMPTY, STEPS, PACE, EMPTY],
                       when=datetime.datetime(2026, 7, 10, 10, 8, tzinfo=TZ)),
}

# 2026-12-23: large wide lines (one large line a side instead of the small ones; not on aplite or chalk, which keep
# their small lines). "large" is a bitmask: 1 above the digits, 2 below. The worst cases use the widest day & date,
# Wednesday, May 28 (WED MAY 28) and every slot's longest value.
_LG_WHEN = datetime.datetime(2025, 5, 28, 10, 8, tzinfo=TZ)
SCENARIOS.update({
    "large_both": dict(info=WIDE, large=3, wide=[DAY_DATE, WEATHER, EMPTY, STEPS, PACE, EMPTY], when=_LG_WHEN),
    "large_above": dict(info=WIDE, large=1, wide=[DAY_DATE, EMPTY, EMPTY, STEPS, PACE, BATTERY], when=_LG_WHEN),
    "large_below": dict(info=WIDE, large=2, wide=[DAY_DATE, WEATHER, SUN_TIMES, DAY_DATE, EMPTY, EMPTY], when=_LG_WHEN),
    "large_peek": dict(info=WIDE, large=3, wide=[DAY_DATE, EMPTY, EMPTY, STEPS, EMPTY, EMPTY], when=_LG_WHEN, peek=True),
    "large_worst": dict(WORST, info=WIDE, large=3, wide=[DAY_DATE, EMPTY, EMPTY, STEPS_EXP, EMPTY, EMPTY], when=_LG_WHEN),
    "large_worst2": dict(WORST, info=WIDE, large=3, wide=[WEATHER, EMPTY, EMPTY, CALORIES_TOT, EMPTY, EMPTY], when=_LG_WHEN),
    "large_worst3": dict(WORST, info=WIDE, large=3, wide=[SUN_TIMES, EMPTY, EMPTY, BAT_BT, EMPTY, EMPTY], when=_LG_WHEN),
    "large_worst4": dict(WORST, info=WIDE, large=3, wide=[DAY_DATE_TEMP, EMPTY, EMPTY, STEPS_PACE, EMPTY, EMPTY], when=_LG_WHEN),
    # None in Above 1 / Below 1 on a large side shows nothing there, even with more slots set behind it (build 11
    # showed the weather; Sterling, 2026-12-24).
    "large_none": dict(info=WIDE, large=3, wide=[EMPTY, WEATHER, SUN_TIMES, EMPTY, STEPS, BATTERY], when=_LG_WHEN),
})

# Wide layout with every split of lines above and below the digits, "split_<above>_<below>" (Sterling, 2026-12-09:
# "2/2, 1/3, 3/1, 3/3, 1/1 etc"). Lines fill in reading order: above, day & date, then weather, then sun times;
# below, steps, then pace, then battery. Each watch caps each block (WIDE_LINES in src/main.c: emery 3, chalk 1,
# every other watch 2, Sterling 2026-12-10), so the extra lines drop there. The "_peek" variants raise Quick View,
# which should slide over the bottom lines and squish the digits only once it reaches them.
SPLIT_ABOVE = [DAY_DATE, WEATHER, SUN_TIMES]
SPLIT_BELOW = [STEPS, PACE, BATTERY]
for _a in range(4):
    for _b in range(4):
        if _a or _b:
            SCENARIOS["split_%d_%d" % (_a, _b)] = dict(
                info=WIDE, wide=(SPLIT_ABOVE[:_a] + [EMPTY] * (3 - _a)) + (SPLIT_BELOW[:_b] + [EMPTY] * (3 - _b)))
# Main plus extra (2026-12-24): each old combo beside the pair it became ("combo_*" draws the old combo IDs, which
# still draw; "pair_*" the main value plus its extra). "pair_worst" uses the widest values, so extras drop.
SCENARIOS["combo_a"] = dict(info=WIDE, wide=[DAY_DATE_TEMP, WEATHER_UV, EMPTY, STEPS_PACE, EXP_PACE, EMPTY])
SCENARIOS["pair_a"] = dict(info=WIDE, wide=[DAY_DATE, TEMP, EMPTY, STEPS, PACE, EMPTY], wide_x=[TEMP, UV, 0, PACE, EXP_STEPS, 0])
SCENARIOS["combo_b"] = dict(info=WIDE, wide=[STEPS_DIST, STEPS_EXP, EMPTY, CAL_HEART, BAT_BT, EMPTY], bt=False)
SCENARIOS["pair_b"] = dict(info=WIDE, wide=[STEPS, STEPS, EMPTY, CALORIES, BATTERY, EMPTY], wide_x=[DISTANCE, EXP_STEPS, 0, HEART, BLUETOOTH, 0], bt=False)
SCENARIOS["pair_worst"] = dict(WORST, info=WIDE, wide=[DAY_DATE, TEMP, EMPTY, STEPS, PACE, EMPTY], wide_x=[TEMP, UV, 0, PACE, EXP_STEPS, 0])
SCENARIOS["split_2_2_peek"] = dict(SCENARIOS["split_2_2"], peek=True)
SCENARIOS["split_3_3_peek"] = dict(SCENARIOS["split_3_3"], peek=True)

# Standard colors (named Theme at first; 2026-12-11; color watches): every part in its own color, to check each lands where it should.
# 6-bit colors 0bRRGGBB: 1 navy, 3 blue, 12 green, 15 cyan, 48 red, 51 magenta, 52 orange, 60 yellow, 63 white.
# Time: hours yellow, colon white, minutes cyan. Shadow: hours red, colon green, minutes blue. Wide lines: above
# 1-3 white, orange, magenta; below 1-3 green, cyan, yellow. Stacked lines 1-8: white, orange, magenta, green,
# cyan, yellow, red, blue. stack slot 2 is empty in the stacked scenario, so the line from slot 3 moves up a row
# and must keep slot 3's color (magenta).
THEME_COLORS = ("s_cfg_col_bg = 1; s_cfg_col_dig_h = 60; s_cfg_col_colon = 63; s_cfg_col_dig_m = 15; "
                "s_cfg_col_shadow = 48; s_cfg_col_sh_colon = 12; s_cfg_col_sh_m = 3; "
                + " ".join("s_cfg_col_line[%d] = %d;" % (i, c) for i, c in
                           enumerate([63, 52, 51, 12, 15, 60, 63, 52, 51, 12, 15, 60, 48, 3])))
SCENARIOS["theme_full"] = dict(color=STATIC, extra=THEME_COLORS)
SCENARIOS["theme_wide"] = dict(color=STATIC, extra=THEME_COLORS, info=WIDE,
                               wide=[DAY_DATE, WEATHER, SUN_TIMES, STEPS, PACE, BATTERY])
SCENARIOS["theme_stack"] = dict(color=STATIC, extra=THEME_COLORS, info=STACK_L,
                                stack=[DAY, EMPTY, TEMP, STEPS, HEART, PACE, BATTERY, SLEEP])


def header(s):
    def mins(hm):
        return hm[0] * 60 + hm[1] if hm else -1
    setup = [
        "s_cfg_color_mode = %d;" % s["color"],
        "s_cfg_temp_f = %s;" % ("true" if s["temp_f"] else "false"),
        "s_cfg_dist_mi = %s;" % ("true" if s["dist_mi"] else "false"),
        "s_cfg_no_lead_zero = %s;" % ("false" if s["lead_zero"] else "true"),
        "s_cfg_wide_large = %d;" % s.get("large", 0),   # large wide lines: 1 above, 2 below, 3 both
        "s_weather_temp_f = %d; s_weather_temp_c = %d; s_weather_code = %d;" % (s["temp_f_val"], s["temp_c_val"], s["wcode"]),
        "s_uv_index = %d; s_aqi = %d;" % (s["uv"], s["aqi"]),
        "prv_qa_solar(%d, %d, %d);" % (mins(s["sunrise"]), mins(s["sunset"]), mins(s["sunrise_tom"])),
    ]
    for i, v in enumerate(s["wide"]):
        setup.append("s_cfg_wide[%d] = %d;" % (i, v))
    for i, v in enumerate(s["stack"]):
        setup.append("s_cfg_stack[%d] = %d;" % (i, v))
    setup.append("QA_WIDE_X();")  # each wide slot's extra (main plus extra; watches with HAS_EXTRA only)
    setup.append("QA_EXTRA();")   # a scenario's own C (the theme colors), color watches only; see below
    if s["info"] is not None:
        setup.append("s_cfg_info_mode = (InfoMode)%d; s_cfg_info_layout = (InfoLayout)%d;" % (INFO_ALWAYS, s["info"]))
    else:
        setup.append("s_cfg_info_mode = (InfoMode)3;")  # shake: starts in the full-time view
    health = [
        "s_steps = %d; s_steps_expected = %d; s_steps_typical_day = %d;" % (s["steps"], s["expected"], s["typical_day"]),
        "s_distance_m = %d; s_calories = %d; s_calories_resting = %d;" % (s["distance_m"], s["cal_active"], s["cal_resting"]),
        # Heart rate only where the watch has a sensor (s_has_hr), as on a real watch.
        "if (s_has_hr) { s_heart_rate = %d; s_heart_rate_valid = %s; }" % (s["hr"], "true" if s["hr"] > 0 else "false"),
        "s_sleep_seconds = %d;" % s["sleep_s"],
        # The emulator can't take a screenshot with BT off, so "no bt" is faked here (health platforms only).
        "s_bt_connected = %s;" % ("true" if s["bt"] else "false"),
    ]
    return ("// Generated by tools/qa/tallboy_qa.py -- QA fixture, never commit.\n#pragma once\n"
            "#if defined(PBL_COLOR)\n#define QA_EXTRA() do { %s } while (0)\n#else\n#define QA_EXTRA() do { } while (0)\n#endif\n"
            "#if !defined(PBL_PLATFORM_APLITE)  // HAS_EXTRA (main.c defines it after this file is included)\n#define QA_WIDE_X() do { %s } while (0)\n#else\n#define QA_WIDE_X() do { } while (0)\n#endif\n"
            "#define QA_SETUP() do { %s } while (0)\n#define QA_HEALTH() do { %s } while (0)\n"
            % (s.get("extra", ""),
               " ".join("s_cfg_wide_x[%d] = %d;" % (i, v) for i, v in enumerate(s.get("wide_x", [0] * 6))),
               " ".join(setup), " ".join(health)))


def _drop_objects():
    for root, _, files in os.walk("build"):
        for f in files:
            if f.startswith("main.c.") and f.endswith(".o"):
                os.remove(os.path.join(root, f))


def run(cmd, log, check=True, timeout=180):
    with open(log, "a") as f:
        f.write("$ %s\n" % " ".join(cmd))
        f.flush()
        # The emulator occasionally stops answering (seen with emu-bt-connection), and a command then
        # waits forever. A time limit turns that into an ordinary failure the caller can retry.
        try:
            r = subprocess.run(cmd, stdout=f, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, timeout=timeout)
        except subprocess.TimeoutExpired:
            f.write("timed out after %d s\n" % timeout)
            r = subprocess.CompletedProcess(cmd, 124)
    if check and r.returncode:
        sys.exit("failed (%d): %s -- see %s" % (r.returncode, " ".join(cmd), log))
    return r.returncode


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--platforms", default=",".join(PLATFORMS))
    ap.add_argument("--scenarios", default=",".join(SCENARIOS))
    ap.add_argument("--reuse", action="store_true", help="reuse OUT_DIR/<scenario>.pbw files from an earlier run")
    a = ap.parse_args()
    platforms = a.platforms.split(",")
    names = a.scenarios.split(",")
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    # Log locally (appending to a network-mounted file can fail with EIO); copied to OUT at the end.
    log = os.path.join(tempfile.gettempdir(), "tallboy-qa.log")
    open(log, "w").close()
    hdr = os.path.join("build", "qa_scenario.h")
    pbws = {}
    try:
        for name in names:
            s = dict(BASE, **SCENARIOS[name])
            pbws[name] = os.path.join(out, name + ".pbw")
            if a.reuse and os.path.exists(pbws[name]):
                continue
            os.makedirs("build", exist_ok=True)
            with open(hdr, "w") as f:
                f.write(header(s))
            _drop_objects()  # Waf doesn't track __has_include headers or mtimes; force a recompile
            run(["pebble", "build"], log)
            # The SDK names the .pbw after the project folder (TallBoy.pbw in a default clone,
            # tallboy.pbw elsewhere), so take whichever single .pbw the build produced.
            built = glob.glob(os.path.join("build", "*.pbw"))
            if len(built) != 1:
                sys.exit("expected one .pbw in build/, found %d: %s" % (len(built), built))
            shutil.copy(built[0], pbws[name])
    finally:
        if os.path.exists(hdr):
            os.remove(hdr)
        _drop_objects()
        run(["pebble", "build"], log, check=False)
    for p in platforms:
        e = ["--emulator", p]
        for name in names:
            s = dict(BASE, **SCENARIOS[name])
            run(["pebble", "emu-bt-connection", "--connected", "yes"] + e, log, check=False)  # install needs BT
            run(["pebble", "emu-set-timeline-quick-view", "off"] + e, log, check=False)
            run(["pebble", "emu-time-format", "--format", s["clock"]] + e, log, check=False)
            run(["pebble", "emu-set-time", str(int(s["when"].timestamp()))] + e, log, check=False)
            run(["pebble", "install", pbws[name]] + e, log)
            run(["pebble", "emu-battery", "--percent", str(s["battery"])] + (["--charging"] if s["charging"] else []) + e, log, check=False)
            if s["peek"]:
                run(["pebble", "emu-set-timeline-quick-view", "on"] + e, log, check=False)
            time.sleep(4)  # let the launch / peek animation settle
            d = os.path.join(out, name)
            os.makedirs(d, exist_ok=True)
            png = os.path.join(d, p + ".png")
            run(["pebble", "screenshot", "--no-open", png] + e, log)
            try:
                from PIL import Image
                im = Image.open(png)
                im.resize((im.width * 2, im.height * 2), Image.NEAREST).save(os.path.join(d, p + "@2x.png"))
            except ImportError:
                pass
        run(["pebble", "emu-set-timeline-quick-view", "off"] + e, log, check=False)
        run(["pebble", "kill"], log, check=False)
    contact_sheets(out, names, platforms)
    shutil.copy(log, os.path.join(out, "qa.log"))


def contact_sheets(out, names, platforms):
    try:
        from PIL import Image, ImageDraw
    except ImportError:
        return
    for name in names:
        ims = [(p, Image.open(os.path.join(out, name, p + ".png")).convert("RGB")) for p in platforms
               if os.path.exists(os.path.join(out, name, p + ".png"))]
        if not ims:
            continue
        pad, label = 12, 16
        w = sum(im.width * 2 for _, im in ims) + pad * (len(ims) + 1)
        h = max(im.height * 2 for _, im in ims) + pad * 2 + label
        sheet = Image.new("RGB", (w, h), (128, 128, 128))
        draw = ImageDraw.Draw(sheet)
        x = pad
        for p, im in ims:
            sheet.paste(im.resize((im.width * 2, im.height * 2), Image.NEAREST), (x, pad + label))
            draw.text((x, pad), "%s  %s" % (name, p), fill=(255, 255, 255))
            x += im.width * 2 + pad
        sheet.save(os.path.join(out, "contact-%s.png" % name))


if __name__ == "__main__":
    main()
