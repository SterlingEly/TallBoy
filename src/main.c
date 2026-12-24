// ============================================================
// TallBoy — main.c  v3.74
// Design: Sterling Ely. Code: Sterling Ely + Claude. 2026.
//
// Big, tall vector digits that fill the screen, with info lines that slide in on a shake (or stay,
// depending on the info mode). The background can follow today's step pace against a typical day.
// Runs on all seven Pebble platforms: rect (aplite, basalt, diorite, emery, flint) and round
// (chalk, gabbro); aplite is black and white with no Health.
//
// Layouts: FULL (time alone), WIDE (info lines above and below the digits) and two STACKED
// layouts (hours over minutes on one side, a column of info lines on the other).
//
// Map of this file, top to bottom (the capitalized names are banner comments to search for):
//   constants and layout tables   platform geometry, units, slot positions, animation timing
//   color modes                   pace palettes and custom colors
//   state                         settings, health and weather data, the info line pool
//   ICONS                         the small vector icons drawn beside info lines
//   DIGIT DRAWING                 the vector digit glyphs
//   LEADING ZERO                  hiding the 12-hour leading zero and recentering the rest
//   INFO LINE RENDERING           drawing one info line (icon + text, fit to its space)
//   INFO LINE TEXT: FORMS         each info option's text, longest form first
//   DRAW LAYER                    the frame: picks the layout and draws it
//   ANIMATION                     blink, split, merge and minute-change steps, all clock timed
//   EVENT HANDLERS                tick, shake, battery, Bluetooth, phone messages
//   LAUNCH ANIMATION              the intro when the face opens
//
// The full version log (v3.59j to v3.74) is in docs/history.md; CHANGELOG.md and
// PROJECT_CONTEXT.md carry the current story and the design decisions.
// ============================================================

#include <pebble.h>

// Emulator QA fixtures (off by default). tools/qa/tallboy_qa.py writes build/qa_scenario.h with
// fake health, weather and settings for screenshots; normal, CloudPebble and release builds don't
// have that file, so QA_SETUP / QA_HEALTH stay undefined and the hooks below compile to nothing.
#if defined(__has_include)
#if __has_include("qa_scenario.h")
#include "qa_scenario.h"
#endif
#endif

typedef enum {
  SLOT_EMPTY      =  0,
  SLOT_DAY        =  1,
  SLOT_DATE       =  2,
  SLOT_DAY_DATE   =  3,
  SLOT_TEMP       =  4,
  SLOT_WEATHER    =  5,
  SLOT_STEPS      =  6,
  SLOT_DISTANCE   =  7,
  SLOT_EXP_STEPS  =  8,
  SLOT_PACE       =  9,
  SLOT_CALORIES   = 10,
  SLOT_HEART      = 11,
  SLOT_SUNRISE    = 12,
  SLOT_SUNSET     = 13,
  SLOT_DAYLIGHT   = 14,
  SLOT_BATTERY    = 15,
  SLOT_BLUETOOTH  = 16,
  SLOT_SUN_TIMES  = 17,
  SLOT_STEPS_EXP  = 18,
  SLOT_EXP_PACE   = 19,
  SLOT_BAT_BT     = 20,
  SLOT_DEBUG      = 21,
  SLOT_UV         = 22,
  SLOT_LIGHT_REM  = 23,
  SLOT_UV_LIGHT   = 24,
  SLOT_WEATHER_UV = 25,
  SLOT_TYPICAL_DAY = 26,   // typical full-day step total (midnight-to-midnight, same-day-of-week avg)
  SLOT_CALORIES_TOT = 27,  // active + resting calories (wide: both; stacked: total)
  SLOT_SLEEP        = 28,  // sleep duration last night
  SLOT_AQI          = 29,  // air quality index (stacked: "AQI ##"; wide: combined below)
  SLOT_TEMP_UV_AQI  = 30,  // combo: temp · UV index · AQI
  SLOT_STEPS_DIST   = 31,  // combo: steps · distance (was the wide form of SLOT_STEPS before v3.71)
  SLOT_CAL_HEART    = 32,  // combo: active calories · heart rate (was the wide form of SLOT_CALORIES)
  SLOT_CAL_SPLIT    = 33,  // combo: active · resting calories (was the wide form of SLOT_CALORIES_TOT)
  SLOT_DAY_DATE_TEMP = 34, // combo: day & date · temperature (Sterling, 2026-12-10)
  SLOT_STEPS_PACE   = 35,  // combo: steps · pace % (Sterling, 2026-12-10)
  SLOT_ID_COUNT     = 36   // one past the last ID; anything at or above it is treated as empty
} SlotType;

#define LAYOUT_FULL    0
#define LAYOUT_INFO    1
#define LAYOUT_STACK_R 2
#define LAYOUT_STACK_L 3

typedef enum {
  INFO_MODE_DEBUG    = 0,
  INFO_MODE_OFF      = 1,
  INFO_MODE_ALWAYS   = 2,
  INFO_MODE_SHAKE    = 3,
  INFO_MODE_SHAKE1   = 4,
} InfoMode;

typedef enum {
  INFO_LAYOUT_WIDE    = 0,
  INFO_LAYOUT_STACK_L = 1,
  INFO_LAYOUT_STACK_R = 2,
} InfoLayout;

#if defined(PBL_PLATFORM_EMERY)
  #define SCREEN_W           200
  #define SCREEN_H           228
  #define SLOT_W              40
  #define COLON_SLOT_X        80
  #define SLOT_H_TENS         12
  #define SLOT_H_ONES         52
  #define SLOT_M_TENS        108
  #define SLOT_M_ONES        148
  #define SIDE_MARGIN         12
  #define HALF_UNIT            4
  #define INFO_LINE_H         28
  #define INFO_GLYPH_H        18
  #define INFO_TOP_PAD        10
  #define INFO_LINE_STEP      26
  #define INFO_LINE_STEP_WIDE 22
  #define INFO_FONT_KEY    FONT_KEY_GOTHIC_24_BOLD
  #define UNIT                 8
  #define ICON_W              16
  #define ICON_V_ADJUST       -3
#elif defined(PBL_PLATFORM_CHALK)
  // chalk (Pebble Time Round): 180x180 round color.
  // UNIT=6. Digit-to-digit pitch is SLOT_W (30px = 5 UNIT: 4 UNIT glyph + 1 UNIT gap); the
  // digit-slot-to-colon pitch is 21px (3.5 UNIT), same rule as emery/gabbro, so the colon dot
  // (1 UNIT wide) sits 1 UNIT from each neighboring glyph:
  //   H_TENS 24 | H_ONES 54 | colon 75 | M_TENS 96 | M_ONES 126   (glyphs 27..51, 57..81, 99..123, 129..153)
  //   Colon center = 75 + 15 = 90 = exact screen center; glyph span 27..153 is centered too.
  // Per-column heights follow the circular bezel (MARGIN_OUTER inset from edge); the defines
  // below carry the measured values (inner 150px since v3.67, outer 108px).
  // No clipping — digits are sized to fit the circle, not clipped by it.
  // Info layouts (wide, stacked L/R) supported on round since v3.67.
  // NOTE: gabbro (Pebble Round 2) is a DIFFERENT, larger screen -- see its own block below.
  #define SCREEN_W           180
  #define SCREEN_H           180
  #define SLOT_W              30
  #define COLON_SLOT_X        75
  #define SLOT_H_TENS         24
  #define SLOT_H_ONES         54
  #define SLOT_M_TENS         96
  #define SLOT_M_ONES        126
  #define SIDE_MARGIN         24
  #define HALF_UNIT            3
  #define INFO_LINE_H         20
  #define INFO_GLYPH_H        14
  #define INFO_TOP_PAD         6
  #define INFO_LINE_STEP      20
  #define INFO_LINE_STEP_WIDE 17
  #define INFO_FONT_KEY    FONT_KEY_GOTHIC_18_BOLD
  #define UNIT                 6
  #define ICON_W              12
  #define ICON_V_ADJUST        0
  // Per-column max digit heights inscribed in the circular bezel with MARGIN_OUTER inset:
  //   Outer cols (H_TENS, M_ONES): dx=60px from center -> max_h = 108px (UNIT*18)
  //   Inner cols (H_ONES, M_TENS): dx=30px from center -> max_h = 150px (UNIT*25, v3.67)
  // v3.67: inner 144 -> 150. Outer stays 108 (114 would leave only 0.83 UNIT at the glyph corners).
  #define ROUND_OUTER_H       (UNIT * 18)   // 108px
  #define ROUND_INNER_H       (UNIT * 25)   // 150px
  #define ROUND_STACK_OUTER_H ROUND_OUTER_H // chalk: stacked columns sit on the full-view slots
  #define ROUND_STACK_INNER_H ROUND_INNER_H
  #define ROUND_STACK_INFO_H  ROUND_OUTER_H // chalk: info column spans the outer columns' extent
  // Round wide mode: info lines are inset so each fits the bezel chord; short-format text only.
  #define ROUND_INFO_INSET    11            // px from the top/bottom of the unobstructed area
  // Most lines in the stacked info column: as many as fit its 108 px at the wide pitch (17 px), 2026-12-12
  // (Sterling: stacked "should fit as many lines as it can properly").
  #define ROUND_STACK_LINES   6
#elif defined(PBL_PLATFORM_GABBRO)
  // gabbro (Pebble Round 2, Core Devices 2026): 260x260 round color. NO heart-rate sensor.
  // Same glyph scale as emery (UNIT=8) so digits keep their weight on the bigger screen.
  // v3.70: every gap in the time row is 1.5 UNIT (12px): glyph | 12 | glyph | 12 | dot (8) | 12 | glyph | 12 | glyph.
  //   Digit-to-digit pitch SLOT_W = 5.5 UNIT = 44 (4 UNIT glyph + 1.5 UNIT gap); glyph span 38..222.
  //   Glyph left = slot + HALF_SLOT_PAD (4):
  //   H_TENS 34 | H_ONES 78 | colon 108 | M_TENS 142 | M_ONES 186
  //   Colon dot centre = 108 + SLOT_W/2 = 130 = exact screen center (dot 126..134).
  //   History: 1U gaps until v3.67 (SLOT_W 40, slots 42/82/110/138/178), 2U in v3.68-v3.69 (SLOT_W 48).
  // Per-column heights are measured against the bezel (see ROUND_*_H below), not scaled from chalk.
  // Outer glyph edge is dx=92 from centre (inner: dx=48). Info layouts supported on round since v3.67.
  #define SCREEN_W           260
  #define SCREEN_H           260
  #define SLOT_W              44
  #define COLON_SLOT_X       108
  #define SLOT_H_TENS         34
  #define SLOT_H_ONES         78
  #define SLOT_M_TENS        142
  #define SLOT_M_ONES        186
  #define SIDE_MARGIN         26   // unused on gabbro since v3.69 (stacked pair uses the SLOT_* x positions)
  #define HALF_UNIT            4
  #define INFO_LINE_H         28
  #define INFO_GLYPH_H        18
  #define INFO_TOP_PAD        10
  #define INFO_LINE_STEP      26
  #define INFO_LINE_STEP_WIDE 22
  #define INFO_FONT_KEY    FONT_KEY_GOTHIC_24_BOLD
  #define UNIT                 8
  #define ICON_W              16
  #define ICON_V_ADJUST       -3
  // Full-view / wide heights, measured against the bezel with the real glyph shapes (tb/gapscan.py,
  // worst digit 0-9, >=1 UNIT clearance): max 158 outer / 224 inner at 1.5U spacing
  // (1U: 176/226, 2U: 138/220).
  // v3.70: 136/216 -> 158/224 (outer glyph edge dx 100 -> 92).
  #define ROUND_OUTER_H       158           // 19.75 UNIT
  #define ROUND_INNER_H       (UNIT * 28)   // 224px
  // v3.69: stacked layouts sit on the full-view slots (same pitch), so they share the full-view bounds.
  #define ROUND_STACK_OUTER_H ROUND_OUTER_H // 158px
  #define ROUND_STACK_INNER_H ROUND_INNER_H // 224px
  // The stacked info column is independent of the digit columns: it keeps the v3.67 vertical extent.
  #define ROUND_STACK_INFO_H  (UNIT * 22)   // 176px
  #define ROUND_INFO_INSET    13
  #define ROUND_STACK_LINES   8             // all eight slots fit its 176 px at the wide pitch (22 px), 2026-12-12
#else
  #define SCREEN_W           144
  #define SCREEN_H           168
  #define SLOT_W              30
  #define COLON_SLOT_X        57
  #define SLOT_H_TENS          6
  #define SLOT_H_ONES         36
  #define SLOT_M_TENS         78
  #define SLOT_M_ONES        108
  #define SIDE_MARGIN          6
  #define HALF_UNIT            3
  #define INFO_LINE_H         20
  #define INFO_GLYPH_H        14
  #define INFO_TOP_PAD         6
  #define INFO_LINE_STEP      20
  #define INFO_LINE_STEP_WIDE 17
  #define INFO_FONT_KEY    FONT_KEY_GOTHIC_18_BOLD
  #define UNIT                 6
  #define ICON_W              12
  #define ICON_V_ADJUST        0
#endif

// Most info lines the wide layout draws above the digits, and the most below (Sterling, 2026-12-10: "emery can do
// the full 3/3, gabbro gets 2/2, all low res rects get 2/2, and chalk gets 1/1"). Three lines a side crowded the
// digits on the 144x168 rects. The six slots stay in the settings either way: a slot with no data (weather before
// the first fetch, say) gives its place to the next one on its side. src/pkjs/config.js hides the slots past
// the limit (WIDE_LINES there must match).
#if defined(PBL_PLATFORM_EMERY)
  #define WIDE_LINES  3
#elif defined(PBL_PLATFORM_CHALK)
  #define WIDE_LINES  1
#else
  #define WIDE_LINES  2   // gabbro, and aplite, basalt, diorite and flint
#endif

// Large wide lines (Sterling, 2026-12-16 and 12-17): each side of the wide layout shows either its small lines (up
// to WIDE_LINES) or ONE large line, picked per side on the settings page ("you'd pick large and get 1 slot or small
// and get 2"), never automatically; small and large never mix on one side. A large line must fit the widest day &
// date ("Should def fit Wed Dec 13 on all applicable platforms"), and should look like Bar Graph's date and the
// phone widgets: Leco 26 Bold, Bar Graph's own date font, on the Time 2 and Round 2 ("when using leco, all caps"),
// and Gothic 28 Bold on the 144 px watches, where nothing bigger fits "WED MAY 28". Not on aplite (short of memory)
// or the Time Round (one small line a side already fills its space). A large line uses the 16 px icons.
//   LG_PAD      the font's empty space above the capitals in its text box, so caps start at the line's y + 1
//   LG_CAP      capital height        LG_GLYPH_H  the line's height in the layout        LG_BOX_H  text box height
#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_GABBRO)
  #define HAS_LARGE    1
  #define LG_FONT_KEY  FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM
  #define LG_PAD       7
  #define LG_CAP       18
  #define LG_GLYPH_H   20
  #define LG_BOX_H     34
  #define LG_CAPS      1    // Leco draws lower case as small capitals; large lines are written in capitals instead
#elif defined(PBL_PLATFORM_BASALT) || defined(PBL_PLATFORM_DIORITE) || defined(PBL_PLATFORM_FLINT)
  #define HAS_LARGE    1
  #define LG_FONT_KEY  FONT_KEY_GOTHIC_28_BOLD
  #define LG_PAD       9
  #define LG_CAP       18
  #define LG_GLYPH_H   23
  #define LG_BOX_H     36
  #define LG_CAPS      0
#else
  #define HAS_LARGE    0
#endif

#define ICON_LARGE       (ICON_W == 16)
#define MARGIN_CANVAS   UNIT
#define MARGIN_DIGIT    UNIT
#define MARGIN_OUTER    (MARGIN_CANVAS + MARGIN_DIGIT)
#define HALF_SLOT_PAD   (UNIT / 2)
#define GLYPH_W         (UNIT * 4)
#if defined(PBL_PLATFORM_GABBRO)
#define STACK_SLOT_W    SLOT_W       // digit pitch inside the stacked pair = full-view pitch (v3.69)
#else
#define STACK_SLOT_W    (UNIT * 5)   // digit pitch inside the stacked pair (4 UNIT glyph + 1 UNIT gap)
#endif
#define H_MIN           (UNIT * 11)
#define H_ABSOLUTE_MIN  (UNIT * 5)
#define INFO_LINE_BUF   48   // longest single form of an info line, with its terminator
// Fit-to-space info lines (v3.71). Every option writes up to INFO_FORMS_MAX versions of its text,
// longest first, packed back to back in InfoLine.text with a '\0' after each. draw_info_line()
// draws the first form that fits the box it is handed, so one option can read
// "Wednesday, September 30" on emery's wide lines and "Wed 30" in a 144 px stacked column without
// any per-layout special cases. INFO_FIT_TOL is how far a line may run past its box (Sterling
// prefers a slight overflow to "..." or a hard cut).
#define INFO_FORMS_MAX  4
#if defined(PBL_HEALTH)
#define INFO_FORMS_BUF  80   // the longest sets (temp · UV · AQI, steps · typical) are about 71 bytes
#else
#define INFO_FORMS_BUF  72   // no health options: the longest set is temp · UV · AQI, 71 bytes at -40 F, UV 11, AQI 500
#endif
#define INFO_FIT_TOL    2
#define INFO_LINES_MAX  8
// Main plus extra (2026-12-24, Sterling: "I think we should try that picker for real"). Each wide line picks a main
// value and, optionally, an extra from a related category that joins it, "6,234 steps · 115%", only when the pair
// fits. When it doesn't, the extra drops and the main value fits itself as usual. The pair replaces most of the
// combo options on wide lines; the old combo IDs still draw, for saved settings and for Classic (aplite), which is
// short of memory and keeps the combos instead (HAS_EXTRA 0). The extra's forms go in their own small buffer.
#if defined(PBL_PLATFORM_APLITE)
#define HAS_EXTRA       0
#else
#define HAS_EXTRA       1
#define INFO_XFORMS_BUF 40   // an extra's forms; the longest, day & date, is cut to the forms that fit
#endif

#define STACK_INFO_TOP_MARGIN   (UNIT * 2)
#define WIDE_BELOW_EXTRA        HALF_UNIT
#define WIDE_SLOTS         6
#define STACK_SLOTS        8

#define SHADOW_DX  HALF_UNIT
#define SHADOW_DY  HALF_UNIT

// Split and merge (full <-> stacked) run in two parts: vertical (the digits part up and down and the colon
// leaves) then horizontal (the pairs move to their column and the info column slides in). Each part is a set
// number of frames over a set time, so it takes the same time on every watch however far things move. The
// frames are only the smoothness; the time is what the eye sees (see ANIMATION CLOCK below).
// Before the animations ran on the clock, each frame simply drew as fast as the watch could, about 30 a second, so
// on the wrist a split took about 24 + 14 frames of ~33 ms. The Dec 11 times (480 + 280 ms) came from emulator
// previews that drew faster than a watch does, and read as far too quick (Sterling, Dec 12), so the times are
// back at the wrist's old pace: 33 ms a frame (800 + 460 ms). On the wrist (Dec 22) that felt slow next to the
// older builds (v3.70, v3.74), whose 10 ms timer let the watch draw as fast as it could: Sterling asked for "a bit
// faster, closer to old version", so the split took about three quarters of that time (600 + 340 ms). Later the
// same day: "Tallboy stacked switch def could be a lil bit faster", so it is about 15% quicker again, 0.8 s in all
// (510 + 290 ms). Later still (Sterling, 2026-12-22, from the wrist): "Maybe .6 sec? ... .4 & .2 for stacked",
// so 0.6 s in all. Both parts use 20 ms frames, so the timer and the clock agree (see ANIMATION CLOCK).
#define SPLIT_V_FRAMES  20
#define SPLIT_H_FRAMES  10
#define SPLIT_V_MS      400
#define SPLIT_H_MS      200
#define SPLIT_MS        (SPLIT_H_MS / SPLIT_H_FRAMES)   // 20 ms: the timer between split frames, both parts

// The wide info lines slide in over a set time while the digits blink down to the wide size.
#define INFO_SLIDE_FRAMES  12
#define INFO_SLIDE_MS      300    // the same time as one way of a layout move (LAYOUT_MOVE_MS)
#define INFO_SLIDE_DIST    (UNIT * 4)

static int prv_lerp_v(int a, int b, int step) {
  if (step <= 0) return a;
  if (step >= SPLIT_V_FRAMES) return b;
  return a + ((b - a) * step) / SPLIT_V_FRAMES;
}
static int prv_lerp_h(int a, int b, int step) {
  if (step <= 0) return a;
  if (step >= SPLIT_H_FRAMES) return b;
  return a + ((b - a) * step) / SPLIT_H_FRAMES;
}

// Frame timers. Every move wakes once per frame, at its own frame period: a minute change every MINUTE_FRAME_MS
// (round 2 review, 2026-12-13: TB-CDU-02; it woke every 16 ms until then), a layout move every
// LAYOUT_MOVE_MS / LAYOUT_MOVE_STEPS. Until 2026-12-22 layout moves woke every 16 ms while their
// frames were 33 ms apart, and since every wake drew the next frame, a 0.8 s move could finish in about half that
// on a watch (TB-LUM2-06). Now the timer matches the frames and the clock never runs ahead, so the times below are
// what the eye sees.
// Between minutes nothing runs: the face redraws once a minute on the tick, and shake, Quick View, battery and
// Bluetooth redraw on their own events.
#define MINUTE_FRAME_MS   ((MINUTE_CHANGE_MS / 2) / MINUTE_MOVE_STEPS)   // 31 ms
// Every height move (down, then back up) takes a set number of steps however far it goes, so each watch
// and layout takes the same time (Sterling, 2026-12-08). Until then the steps were fixed pixels, so chalk,
// the 144 px rects and the shorter stacked rows all finished well before gabbro's tall full digits.
// The minute change was 1 s, then 0.86 s; on the wrist (Sterling, 2026-12-22): "Tallboy time change should be a bit
// faster. Maybe .5?", so 0.5 s down and back up: 8 frames of 31 ms each way. (The full view adds its small
// overshoot snap, ANIM_SNAP_MS, at the end.)
#define MINUTE_CHANGE_MS  500                                        // a minute change, down and back up
#define MINUTE_MOVE_STEPS 8                                          // frames each way
// A layout change (shake, return, wide): 12 steps each way over 0.3 s, 0.6 s down and back up (Sterling,
// 2026-12-22: "Maybe .6 sec? (So .3 x 2 for wide"; it was 0.4 s each way).
#define LAYOUT_MOVE_STEPS 12
#define LAYOUT_MOVE_MS    300
#define ANIM_SNAP_MS      80
#define ANIM_OVERSHOOT    UNIT
#define ANTICIPATION_PX   HALF_UNIT
#define ANTICIPATION_MS   16
#define BLINK_REPS        2
#define DOT               " \xc2\xb7 "
#define SHAKE1_TIMEOUT_MS 60000
#define WEATHER_MAX_AGE   (3 * 3600)   // hide weather/UV/AQI after 3h without update
#define SOLAR_MAX_AGE     (3 * 86400)  // sun times move a minute or two a day; after 3 days, hide rather than guess

#define COLON_OFFSCREEN  (SCREEN_H)

#define QUICK_LOOK_ACTIVE(ub_h)  ((ub_h) < (SCREEN_H - UNIT))
#define BOTTOM_MARGIN(ub_h)      (QUICK_LOOK_ACTIVE(ub_h) ? MARGIN_DIGIT : MARGIN_OUTER)

// Animation phases. Two older ones were removed on 2026-12-07 because nothing ever started them: a 9-to-0
// countdown intro (PHASE_COUNTDOWN) and a bounce on shake (PHASE_SHAKE_CYCLE); both are in git history (v3.70 and
// earlier). PHASE_LAUNCH is the launch animation added 2026-12-08 (see "LAUNCH ANIMATION").
typedef enum {
  PHASE_BLINK, PHASE_DONE,
  PHASE_ANTICIPATE, PHASE_SQUISH, PHASE_EXPAND,
  PHASE_SPLIT_V, PHASE_SPLIT_H, PHASE_MERGE_H, PHASE_MERGE_V,
  PHASE_LAUNCH
} Phase;

static bool s_expand_no_overshoot = false;
static bool s_blink_single = false;

static int  s_info_slide      = 0;
static int  s_info_slide_dir  = 0;
static int  s_info_slide_step = 0;

#define COLOR_BLACK  0x00
#define COLOR_WHITE  0x3f

#if defined(PBL_COLOR)  // black & white watches use fixed colors
static GColor prv_color_from_idx(uint8_t idx) {
  return GColorFromRGB(((idx >> 4) & 3) * 85, ((idx >> 2) & 3) * 85, (idx & 3) * 85);
}
#endif

// Color modes
// DYNAMIC (0)      — pace-based background, medium palette, auto fg (backward compat)
// STATIC (1)       — fully custom colors from picker
// PACE_DARK (2)    — pace palette using dark colors (#AA max channel); always white fg
// PACE_MEDIUM (3)  — pace palette using saturated mid-brightness; always white fg
// PACE_LIGHT (4)   — pace palette using soft pastels; always black fg
// PACE_VIVID (5)   — pace palette using the boldest colors; always black fg (added after Light, so its value is 5)
#define COLOR_MODE_DYNAMIC    0
#define COLOR_MODE_STATIC     1
#define COLOR_MODE_PACE_DARK  2
#define COLOR_MODE_PACE_MED   3
#define COLOR_MODE_PACE_LIGHT 4
#define COLOR_MODE_PACE_VIVID 5

// Default custom color scheme: dark red background, black shadow, white digits
#define COLOR_DEFAULT_BG     32   // #AA0000 dark red
#define COLOR_DEFAULT_DIG    COLOR_WHITE
#define COLOR_DEFAULT_SHADOW COLOR_BLACK
#define COLOR_DEFAULT_INFO   COLOR_WHITE
#define COLOR_DEFAULT_COLON  COLOR_WHITE

static int     s_cfg_color_mode   = COLOR_MODE_DYNAMIC;
static uint8_t s_cfg_col_bg       = COLOR_DEFAULT_BG;
static uint8_t s_cfg_col_dig_h    = COLOR_DEFAULT_DIG;
static uint8_t s_cfg_col_dig_m    = COLOR_DEFAULT_DIG;
static uint8_t s_cfg_col_shadow   = COLOR_DEFAULT_SHADOW;   // the hour digits' shadow (all of it before 2026-12-11)
static uint8_t s_cfg_col_colon    = COLOR_DEFAULT_COLON;
#if defined(PBL_COLOR)
// Added 2026-12-11 (Sterling: Time, Shadow and Info Lines each split into their parts, as on Radium's page).
// The colon's and the minutes' shadow, and one color per info line slot: the six wide slots (above 1-3, then
// below 1-3), then the eight stacked slots. A color belongs to its slot, so it stays with that line when an
// empty line above it makes room.
#define LINE_COLORS (WIDE_SLOTS + STACK_SLOTS)
static uint8_t s_cfg_col_sh_colon = COLOR_DEFAULT_SHADOW;
static uint8_t s_cfg_col_sh_m     = COLOR_DEFAULT_SHADOW;
static uint8_t s_cfg_col_line[LINE_COLORS] = { [0 ... LINE_COLORS - 1] = COLOR_DEFAULT_INFO };
#define WIDE_LINE_COLS(i)  (&s_cfg_col_line[(i)])
#define STACK_LINE_COLS    (&s_cfg_col_line[WIDE_SLOTS])
#else
#define WIDE_LINE_COLS(i)  NULL   // black & white watches draw every line in the one foreground color
#define STACK_LINE_COLS    NULL
#endif

typedef void (*IconFn)(GContext*,int,int,GColor,bool);
typedef struct {
  char text[INFO_FORMS_BUF];   // n_forms strings packed back to back, longest first (see INFO_FORMS_MAX)
  uint8_t n_forms;
  bool has_icon;
  uint8_t steady_form;         // 1-based form that must fit every date, not just today's (0: none; see draw_info_line)
#if HAS_EXTRA
  char xtext[INFO_XFORMS_BUF]; // the extra's forms, packed like text (wide lines only; see "Main plus extra")
  uint8_t n_xforms;            // 0: no extra, or the extra has nothing to show (no data, or Bluetooth connected)
#endif
  IconFn icon_fn;
  bool is_battery;
  bool is_weather;
  bool is_debug_sq;
  int  icon_extra;
#if defined(PBL_COLOR)
  GColor color;                // the line's text and icon color (set by build_lines)
#endif
} InfoLine;

static Window    *s_window;
static Layer     *s_canvas_layer;
static int        s_hour = 0, s_minute = 0;
static int        s_h = 0, s_target_h = 0, s_h_min = 0, s_ease_idx = 0;   // s_ease_idx: steps into the current move
static int        s_move_from = 0;          // s_h when the current move began
// True while a minute change runs (not a layout change). On round it also makes every digit column move in
// step: each column travels between the floor and its own rest height in the same time, so all of them start
// and land together, the tallest moving fastest ("same duration", Sterling, 2026-12-08).
static bool       s_minute_anim = false;
static GColor     s_fg, s_bg, s_fg_hr, s_fg_mn, s_fg_colon;
// The shadow behind the hour digits, the minute digits and the colon (one color each since 2026-12-11).
static GColor     s_shadow_h, s_shadow_m, s_shadow_colon;
static Phase      s_phase = PHASE_DONE;
static int        s_anim_step = 0, s_anim_rep = 0;
static bool       s_going_down = true, s_overshot = false;
static AppTimer  *s_timer = NULL;
static AppTimer  *s_shake1_timer = NULL;
static bool       s_digit_pending = false;
static int        s_pending_hour = 0, s_pending_minute = 0;
static int        s_stk_h_start = 0;  // digit height at start of stacked blink (fold drift)
static int        s_battery_pct = 100;
static bool       s_charging = false, s_bt_connected = true;
#if defined(PBL_HEALTH)
// Today's totals. -1 means Health can't give that number right now (permission off, or no data yet), which the
// info lines show as "--" rather than as a real reading of 0 (TB-LUM-08, 2026-12-09). A measured 0 stays 0.
static int        s_steps = 0, s_distance_m = 0, s_calories = 0, s_calories_resting = 0, s_heart_rate = 0;
static bool       s_heart_rate_valid = false;
static time_t     s_heart_rate_ts = 0;   // when the last good BPM was read (see HR_MAX_AGE)
// Whether this watch has a heart-rate sensor: every Pebble Time 2 (emery) and the HR model of the Pebble 2 (diorite);
// no other Pebble has one. Set in init. Without a sensor the heart line hides instead of reading "-- bpm" forever,
// so the default line list can include heart rate on every watch (2026-12-07). A real reading ever arriving also
// counts as a sensor, in case a future model isn't listed in prv_watch_has_hr.
static bool       s_has_hr = false;
static int        s_steps_expected = -1;    // typical steps at current time of day (same-day-of-week avg)
static int        s_steps_typical_day = -1; // typical full-day step total (same-day-of-week avg)
static int        s_sleep_seconds = -1;     // sleep since 6pm yesterday; -1 = unavailable
#endif
static int        s_weather_temp_f = -999, s_weather_temp_c = -999;
static int        s_weather_code = 0;
static int        s_uv_index = -1;          // -1 = never received; 0+ = valid (0 is real UV 0)
static int        s_aqi = -1;               // -1 = never received; 0+ = valid AQI
// Sun times as Unix seconds (0 = unknown) and when the phone last sent them. They are kept as full times, not
// minutes of the day, so the face knows which day they belong to: after midnight it moves on to the new day's
// times instead of reusing yesterday's, and a set the phone hasn't refreshed for SOLAR_MAX_AGE is hidden.
static time_t     s_sunrise_ts = 0, s_sunset_ts = 0, s_sunrise_tom_ts = 0;
static time_t     s_solar_rx_ts = 0;        // 0 = no age limit (QA fixtures)
static time_t     s_weather_ts = 0;         // unix time of last weather receipt; 0 = never
static time_t     s_uv_ts = 0;              // UV is independently timestamped
static time_t     s_aqi_ts = 0;             // unix time of last AQI receipt; 0 = never
static int        s_layout = LAYOUT_FULL;

// Wide mode draws at most three lines above and three below the digits; the stacked column up to
// INFO_LINES_MAX. A frame draws one layout only, and build_lines() refills the lines it draws every frame, so
// both layouts share one pool of INFO_LINES_MAX lines: the stacked column uses all of it, the wide view its first
// three lines for the block above the digits and the next three for the block below. One pool instead of three
// arrays saves six lines' worth of packed forms (about 0.5 KB), which matters on aplite's small heap.
#define WIDE_BLOCK_LINES 3
_Static_assert(2 * WIDE_BLOCK_LINES <= INFO_LINES_MAX, "the wide blocks must fit in the shared line pool");
static InfoLine s_col_lines[INFO_LINES_MAX];
static InfoLine * const s_above_lines = &s_col_lines[0];
static InfoLine * const s_below_lines = &s_col_lines[WIDE_BLOCK_LINES];

// First-run lines, until the phone sends settings (the phone's DEFAULT_SETTINGS in src/pkjs/index.js must match).
// Sterling set the shipping defaults on 2026-12-11 ("Left stacked view with all 8 info lines"; "Wide view with 1
// above and 1 below on round"): rect watches shake to the stacked column with all eight lines filled, and round
// watches shake to the wide view with one line above the digits and one below.
// Stacked: day & date, steps, distance, pace, active calories, weather, day/night left, battery. Every one of them
// shows on every health watch (heart rate would hide on watches without a sensor and leave seven), and all eight
// fit at full screen on every rect watch, the 144 px ones included.
// Wide, two lines above the digits and two below (Sterling: "Rect wide mode should be 2/2 default with 3/3 possible
// on emery"; "try 2/2 for gabbro default... Just cause you have the lines doesn't mean you need to use them all"):
// day & date, weather / steps · distance, sun times. Chalk fits one each way: day & date / steps · distance. Round
// watches default to the wide view, which reads better around the bezel than the stacked column (6 lines on chalk,
// 8 on gabbro; see ROUND_STACK_LINES).
// Aplite has no Pebble Health, so its own eight (2026-12-10, Sterling: "pick some good aplite defaults... good to
// have a starting point"; filled to eight 2026-12-11): day, date, weather, UV, sunrise, sunset, day/night left,
// battery. Wide: day & date, weather / sun times, battery · Bluetooth.
#if defined(PBL_PLATFORM_APLITE)
static int  s_cfg_wide[WIDE_SLOTS]   = { 3, 5, 0, 17, 20, 0 };
static int  s_cfg_stack[STACK_SLOTS] = { 1, 2, 5, 22, 12, 13, 23, 15 };
#elif defined(PBL_PLATFORM_CHALK)
static int  s_cfg_wide[WIDE_SLOTS]   = { 3, 0, 0, 6, 0, 0 };
static int  s_cfg_stack[STACK_SLOTS] = { 3, 6, 7, 9, 10, 5, 23, 15 };
#else
static int  s_cfg_wide[WIDE_SLOTS]   = { 3, 5, 0, 6, 17, 0 };
static int  s_cfg_stack[STACK_SLOTS] = { 3, 6, 7, 9, 10, 5, 23, 15 };
#endif
#if HAS_EXTRA
// Each wide slot's extra (SLOT_EMPTY: none). The first-run steps line is steps plus distance, as the old
// steps · distance combo was.
static uint8_t s_cfg_wide_x[WIDE_SLOTS] = { 0, 0, 0, 7, 0, 0 };
#endif
static bool s_cfg_temp_f    = true;
static bool s_cfg_dist_mi   = true;
static bool s_cfg_invert    = false;
// 12-hour clock only: drop the hour's leading zero ("8:04" instead of "08:04"); off by default.
// The remaining digits recenter (see LEADING ZERO below). Saved as bit 8 of the flags key, so
// settings saved before this option read it as 0: the zero stays.
static bool s_cfg_no_lead_zero = false;
// Double-buzz when the phone disconnects (on by default; skipped during Quiet Time). Saved inverted, as bit 9
// ("no buzz") of the flags key, so settings saved before this option read it as 0: the buzz is on. The same switch
// as Radium's and Bar Graph's (Sterling, 2026-12-10: "Let's give them all the same double buzz on BT loss. (Maybe
// that should be an option?)").
static bool s_cfg_bt_buzz = true;
// Large wide lines (see HAS_LARGE): bit 0 the line above the digits, bit 1 the line below. Off (small lines) by
// default. Saved as bits 10 and 11 of the flags key, so older settings read as small on both sides.
static uint8_t s_cfg_wide_large = 0;
static InfoMode   s_cfg_info_mode   = INFO_MODE_SHAKE;    // "Shake" until the phone sends settings (2026-12-10; was "1 min")
// Shake shows the stacked column on rect watches and the wide view on round ones (Sterling, 2026-12-11).
static InfoLayout s_cfg_info_layout = PBL_IF_ROUND_ELSE(INFO_LAYOUT_WIDE, INFO_LAYOUT_STACK_L);

static int s_debug_next = 0;
static const int DEBUG_CYCLE_LAYOUTS[] = { LAYOUT_INFO, LAYOUT_STACK_R, LAYOUT_STACK_L };
#define DEBUG_CYCLE_LEN 3

#define PERSIST_CFG_VERSION  0
#define PERSIST_CFG_FLAGS    1
#define PERSIST_CFG_WIDE     2
#define PERSIST_CFG_STACK    3
#define PERSIST_CFG_STACK_HI 4
#define PERSIST_CFG_COLORS   5   // and 6
#define PERSIST_CFG_SLOTS    7   // v3.71: one byte per slot, WIDE_SLOTS then STACK_SLOTS
#define PERSIST_ENV_CACHE    8   // 2026-12-07: last weather, UV, AQI and sun times (see EnvCache)
#define PERSIST_CFG_COLORS2  9   // 2026-12-11, color watches: colon shadow, minute shadow, then LINE_COLORS bytes
#define PERSIST_CFG_WIDE_X   10  // 2026-12-24: each wide slot's extra, one byte each (see "Main plus extra")
#define CFG_VERSION          7   // bumped v3.71: slot IDs above 31 need a byte each, not 5 bits
#define CFG_VERSION_PACKED   6   // v3.62-v3.70: slots packed 5 bits each in keys 2-4 (still read)

static int s_sv_hr_cy_s, s_sv_hr_cy_e;
static int s_sv_mn_cy_s, s_sv_mn_cy_e;
static int s_sv_h_s,     s_sv_h_e;
static int s_sv_cy;
static int s_sv_top_dot_s, s_sv_top_dot_e;
static int s_sv_bot_dot_s, s_sv_bot_dot_e;

static int s_sh_hr_tx_s, s_sh_hr_tx_e;
static int s_sh_mn_tx_s, s_sh_mn_tx_e;
static int s_sh_hr_cy, s_sh_mn_cy;
static int s_sh_h;
static int s_sh_col_s, s_sh_col_e;
static int s_split_target_layout;

// A color mode from the phone or from flash, or the default (medium pace palette) when it is out of range.
// 0 (DYNAMIC, the pre-v3.6 name for medium) stays valid: older settings still send it.
static int prv_valid_color_mode(int mode) {
  return (mode >= COLOR_MODE_DYNAMIC && mode <= COLOR_MODE_PACE_VIVID) ? mode : COLOR_MODE_PACE_MED;
}

// Flash writes only when something changed. The phone resends every saved setting each time the face starts (so
// a watch whose settings an update reset gets them back by itself), and most of those resends change nothing; an
// unchanged value costs a read, not a write (open item 7, round 2 review, 2026-12-13). The SDK has no memcmp.
#define PERSIST_CMP_MAX 32   // the largest blob compared below (the slots and the line colors are smaller)
#if defined(PBL_COLOR)
_Static_assert(2 + LINE_COLORS <= PERSIST_CMP_MAX, "the line colors blob must fit the compare buffer");
#endif
static void prv_persist_int_if_changed(uint32_t key, int32_t v) {
  if (!persist_exists(key) || persist_read_int(key) != v) persist_write_int(key, v);
}
static void prv_persist_data_if_changed(uint32_t key, const void *data, int size) {
  uint8_t stored[PERSIST_CMP_MAX];
  const uint8_t *d = data;
  bool same = size <= PERSIST_CMP_MAX && persist_get_size(key) == size && persist_read_data(key, stored, size) == size;
  for (int i = 0; same && i < size; i++) same = (stored[i] == d[i]);
  if (!same) persist_write_data(key, data, size);
}

static void prv_save_config(void) {
  prv_persist_int_if_changed(PERSIST_CFG_VERSION, CFG_VERSION);
  int32_t flags = (s_cfg_temp_f  ? 1 : 0)
                | (s_cfg_dist_mi ? 2 : 0)
                | ((int)s_cfg_info_mode   << 2)
                | ((int)s_cfg_info_layout << 5)
                | (s_cfg_invert           ? (1 << 7) : 0)
                | (s_cfg_no_lead_zero     ? (1 << 8) : 0)
                | (s_cfg_bt_buzz          ? 0 : (1 << 9))
#if HAS_LARGE
                | ((int32_t)(s_cfg_wide_large & 3) << 10)
#endif
                ;
  prv_persist_int_if_changed(PERSIST_CFG_FLAGS, flags);
  uint8_t slots[WIDE_SLOTS + STACK_SLOTS];
  for (int i = 0; i < WIDE_SLOTS;  i++) slots[i] = (uint8_t)s_cfg_wide[i];
  for (int i = 0; i < STACK_SLOTS; i++) slots[WIDE_SLOTS + i] = (uint8_t)s_cfg_stack[i];
  prv_persist_data_if_changed(PERSIST_CFG_SLOTS, slots, sizeof(slots));
#if HAS_EXTRA
  prv_persist_data_if_changed(PERSIST_CFG_WIDE_X, s_cfg_wide_x, sizeof(s_cfg_wide_x));
#endif
  // The old 5-bit keys are no longer written; drop them, once, so they can't be read back by mistake.
  if (persist_exists(PERSIST_CFG_WIDE))     persist_delete(PERSIST_CFG_WIDE);
  if (persist_exists(PERSIST_CFG_STACK))    persist_delete(PERSIST_CFG_STACK);
  if (persist_exists(PERSIST_CFG_STACK_HI)) persist_delete(PERSIST_CFG_STACK_HI);
  int32_t ca = (s_cfg_color_mode & 0xff)
             | ((int32_t)(s_cfg_col_bg    & 0x3f) << 8)
             | ((int32_t)(s_cfg_col_dig_h & 0x3f) << 16)
             | ((int32_t)(s_cfg_col_dig_m & 0x3f) << 24);
  // The middle byte of cb held the one info color before 2026-12-11. It now holds the first line's color, so
  // the seed below (and an older build) still finds a sensible one there.
  uint8_t info0 = PBL_IF_COLOR_ELSE(s_cfg_col_line[0], COLOR_DEFAULT_INFO);
  int32_t cb = ((int32_t)(s_cfg_col_shadow & 0x3f))
             | ((int32_t)(info0            & 0x3f) << 8)
             | ((int32_t)(s_cfg_col_colon  & 0x3f) << 16);
  prv_persist_int_if_changed(PERSIST_CFG_COLORS, ca);
  prv_persist_int_if_changed(PERSIST_CFG_COLORS + 1, cb);
#if defined(PBL_COLOR)
  uint8_t more[2 + LINE_COLORS];
  more[0] = s_cfg_col_sh_colon; more[1] = s_cfg_col_sh_m;
  memcpy(&more[2], s_cfg_col_line, LINE_COLORS);
  prv_persist_data_if_changed(PERSIST_CFG_COLORS2, more, sizeof(more));
#endif
}
// Before v3.71 three options changed text with the layout: Steps also showed distance on wide
// lines, Active Calories also showed heart rate, Total Calories showed active and resting, and Pace
// also showed typical steps. Each of those wide forms is now its own combo option, so a wide line
// saved by an older version is moved to the combo that draws exactly what it drew before.
static int prv_migrate_wide_slot(int v) {
  switch (v) {
    case SLOT_STEPS:        return SLOT_STEPS_DIST;
    case SLOT_CALORIES:     return SLOT_CAL_HEART;
    case SLOT_CALORIES_TOT: return SLOT_CAL_SPLIT;
    case SLOT_PACE:         return SLOT_EXP_PACE;
    default:                return v;
  }
}
// A slot ID from storage or the phone; anything unknown becomes an empty line.
static int prv_valid_slot(int v) { return (v > 0 && v < SLOT_ID_COUNT) ? v : SLOT_EMPTY; }

static void prv_load_config(void) {
  if (!persist_exists(PERSIST_CFG_VERSION)) return;
  int version = persist_read_int(PERSIST_CFG_VERSION);
  if (version != CFG_VERSION && version != CFG_VERSION_PACKED) return;
  if (persist_exists(PERSIST_CFG_FLAGS)) {
    int32_t flags = persist_read_int(PERSIST_CFG_FLAGS);
    s_cfg_temp_f       = (flags & 1) != 0;
    s_cfg_dist_mi      = (flags & 2) != 0;
    int mode   = (flags >> 2) & 0x7;
    int layout = (flags >> 5) & 0x3;
    s_cfg_invert       = (flags & (1 << 7)) != 0;
    s_cfg_no_lead_zero = (flags & (1 << 8)) != 0;
    s_cfg_bt_buzz      = (flags & (1 << 9)) == 0;
#if HAS_LARGE
    s_cfg_wide_large   = (uint8_t)((flags >> 10) & 3);
#endif
    // A damaged value falls back to the shipping default ("Shake"), never to Debug.
    s_cfg_info_mode   = (mode   < 5) ? (InfoMode)mode     : INFO_MODE_SHAKE;
    s_cfg_info_layout = (layout < 3) ? (InfoLayout)layout : PBL_IF_ROUND_ELSE(INFO_LAYOUT_WIDE, INFO_LAYOUT_STACK_L);
  }
  if (version == CFG_VERSION && persist_exists(PERSIST_CFG_SLOTS)) {
    uint8_t slots[WIDE_SLOTS + STACK_SLOTS];
    if (persist_read_data(PERSIST_CFG_SLOTS, slots, sizeof(slots)) == (int)sizeof(slots)) {
      for (int i = 0; i < WIDE_SLOTS;  i++) s_cfg_wide[i]  = prv_valid_slot(slots[i]);
      for (int i = 0; i < STACK_SLOTS; i++) s_cfg_stack[i] = prv_valid_slot(slots[WIDE_SLOTS + i]);
    }
#if HAS_EXTRA
    // Settings saved before extras existed have none: their lines keep the main value (or the combo) they had.
    uint8_t x[WIDE_SLOTS];
    bool have_x = persist_read_data(PERSIST_CFG_WIDE_X, x, sizeof(x)) == (int)sizeof(x);
    for (int i = 0; i < WIDE_SLOTS; i++) s_cfg_wide_x[i] = have_x ? (uint8_t)prv_valid_slot(x[i]) : SLOT_EMPTY;
#endif
  } else if (version == CFG_VERSION_PACKED) {
    if (persist_exists(PERSIST_CFG_WIDE)) {
      int32_t wp = persist_read_int(PERSIST_CFG_WIDE);
      for (int i = 0; i < WIDE_SLOTS; i++)
        s_cfg_wide[i] = prv_valid_slot(prv_migrate_wide_slot((wp >> (i * 5)) & 0x1f));
    }
    if (persist_exists(PERSIST_CFG_STACK)) {
      int32_t sp_lo = persist_read_int(PERSIST_CFG_STACK);
      int32_t sp_hi = persist_exists(PERSIST_CFG_STACK_HI) ? persist_read_int(PERSIST_CFG_STACK_HI) : 0;
      for (int i = 0; i < 6; i++) s_cfg_stack[i]   = prv_valid_slot((sp_lo >> (i * 5)) & 0x1f);
      for (int i = 0; i < 2; i++) s_cfg_stack[6+i] = prv_valid_slot((sp_hi >> (i * 5)) & 0x1f);
    }
  }
  if (persist_exists(PERSIST_CFG_COLORS)) {
    int32_t ca = persist_read_int(PERSIST_CFG_COLORS);
    int32_t cb = persist_exists(PERSIST_CFG_COLORS + 1) ? persist_read_int(PERSIST_CFG_COLORS + 1) : 0;
    s_cfg_color_mode  = prv_valid_color_mode(ca & 0xff);
    s_cfg_col_bg      = (ca >>  8) & 0x3f;
    s_cfg_col_dig_h   = (ca >> 16) & 0x3f;
    s_cfg_col_dig_m   = (ca >> 24) & 0x3f;
    s_cfg_col_shadow  =  cb        & 0x3f;
    s_cfg_col_colon   = (cb >> 16) & 0x3f;
#if defined(PBL_COLOR)
    // Settings saved before 2026-12-11 had one shadow color and one info color: every shadow part takes the
    // shadow color and every line the info color, so the face looks the same as before.
    uint8_t more[2 + LINE_COLORS];
    if (persist_read_data(PERSIST_CFG_COLORS2, more, sizeof(more)) == (int)sizeof(more)) {
      s_cfg_col_sh_colon = more[0] & 0x3f; s_cfg_col_sh_m = more[1] & 0x3f;
      for (int i = 0; i < LINE_COLORS; i++) s_cfg_col_line[i] = more[2 + i] & 0x3f;
    } else {
      s_cfg_col_sh_colon = s_cfg_col_shadow; s_cfg_col_sh_m = s_cfg_col_shadow;
      memset(s_cfg_col_line, (cb >> 8) & 0x3f, LINE_COLORS);
    }
#endif
  }
}

// The layout Info's Always on setting rests on, or -1 when Info isn't Always on.
static int prv_always_on_layout(void) {
  if (s_cfg_info_mode != INFO_MODE_ALWAYS) return -1;
  switch (s_cfg_info_layout) {
    case INFO_LAYOUT_STACK_L: return LAYOUT_STACK_L;
    case INFO_LAYOUT_STACK_R: return LAYOUT_STACK_R;
    default:                  return LAYOUT_INFO;
  }
}

static int prv_info_layout_for_shake(void) {
  switch (s_cfg_info_mode) {
    case INFO_MODE_DEBUG: {
      int layout = DEBUG_CYCLE_LAYOUTS[s_debug_next];
      s_debug_next = (s_debug_next + 1) % DEBUG_CYCLE_LEN;
      return layout;
    }
    case INFO_MODE_SHAKE:
    case INFO_MODE_SHAKE1:
      switch (s_cfg_info_layout) {
        case INFO_LAYOUT_WIDE:    return LAYOUT_INFO;
        case INFO_LAYOUT_STACK_L: return LAYOUT_STACK_L;
        case INFO_LAYOUT_STACK_R: return LAYOUT_STACK_R;
        default:                  return LAYOUT_INFO;
      }
    default: return LAYOUT_INFO;
  }
}

// Pace needs something real to compare. Just after midnight both today's steps and a typical day's steps so far
// are tiny, and the percentage swings wildly (20 steps against a typical 5 reads as 400%). So pace is hidden (black
// background, no pace line) until EITHER number reaches this floor: puttering after midnight stays neutral, but a
// real walk earlier than usual shows its color straight away (Sterling, 2026-12-06: he likes the face turning blue
// when he's active a bit earlier than usual). Until typical-by-now itself reaches the floor, the floor stands in for
// it as the yardstick, so an early walk reads as a sensible multiple (1,000 steps against a typical 150 is 333%,
// blue) rather than a runaway one (666%, violet, or black above 1000%). Once typical-by-now passes 300 nothing
// changes: the colors are exactly what they always were. Radium uses the same rule and floor.
#define PACE_MIN_EXPECTED 300

// Today's steps as a percentage of typical-by-now, or -1 when there is nothing trustworthy to compare: no history
// (typical 0 or unavailable), or both numbers still under PACE_MIN_EXPECTED. Feeds the pace background and the
// pace info lines, so the color and the number always agree. Health watches only (aplite has no step data).
#if defined(PBL_HEALTH)
static int prv_pace_pct(void) {
  if (s_steps_expected <= 0 || s_steps < 0) return -1;
  if (s_steps_expected < PACE_MIN_EXPECTED && s_steps < PACE_MIN_EXPECTED) return -1;
  int yardstick = (s_steps_expected < PACE_MIN_EXPECTED) ? PACE_MIN_EXPECTED : s_steps_expected;
  return (s_steps * 100) / yardstick;
}
#endif

#if defined(PBL_COLOR)
// Step pace background color palettes.
// Each maps today's steps vs. typical (same-day-of-week avg) to a background color, in the same order of hues
// as Radium's pace ring: red, orange, yellow, green, blue, violet, magenta (thresholds 30/60/90/200/400/700%).
// Above 1000% the face goes black again, in every palette: the spectrum ends where the day started. An easter egg
// almost nobody will reach, kept on purpose (Sterling, 2026-12-07: "black looks great"). Black always takes white
// digits, the Light palette included (see the s_fg choice in draw_layer).
// Palette choice controls the brightness tier; the digits keep one color per tier, never flipping mid-day:
//   DARK   -- deep shades; white digits at 6:1 contrast or more, the safest for e-paper
//   MEDIUM -- the default; the brightest colors that keep white digits at 3:1 or more, except yellow, which
//             can't (#AAAA00 at 2.5:1 is the closest; it was #FFAA00 at 1.9:1 before v3.74)
//   VIVID  -- the boldest colors; black digits on every step (5:1 or more), so bright yellow and green work
//   LIGHT  -- soft pastels; black digits at 8:1 contrast or more
// DYNAMIC mode uses MEDIUM for backward compatibility.
// 2026-12-09 (Sterling's picks from the pace trials): Light became the softer pastels (red, green, violet and
// magenta a step paler), and Vivid joined as a fourth tier. Dark keeps olive #555500 for yellow, the only solid
// yellow-ish color that keeps white digits readable.
// v3.74 (2026-12-04, the shared color rules): the hues now match Radium's ring (violet and magenta were dim
// purples; medium blue is #0055FF), and dark yellow and green are deeper so white reads on them.

// pct is prv_pace_pct(): -1 (no pace yet) and 0 are black, like the start of the day.
static GColor prv_pace_color(int pct, int mode) {
  if (pct <= 0) return GColorBlack;
  if (pct > 1000) return GColorBlack;   // past the end of the spectrum (see above)

  // Palette indices for 7 pace steps (index = r*16 + g*4 + b, each channel 0-3 for 00/55/AA/FF)
  // Dark:   #AA0000 #AA5500 #555500 #005500 #0000AA #5500AA #AA00AA   (white digits 6.4:1 to 13:1)
  // Medium: #FF0000 #FF5500 #AAAA00 #00AA00 #0055FF #AA00FF #FF00FF   (white digits 2.5:1 to 5.6:1)
  // Vivid:  #FF0000 #FF5500 #FFFF00 #55FF00 #00AAFF #AA55FF #FF00FF   (black digits 5.3:1 to 19:1)
  // Light:  #FFAAAA #FFAA55 #FFFF55 #AAFFAA #55AAFF #AAAAFF #FFAAFF   (black digits 8.6:1 to 19:1)
  static const int dark_pal[7]   = { 32, 36, 20,  4,  2, 18, 34 };
  static const int medium_pal[7] = { 48, 52, 40,  8,  7, 35, 51 };
  static const int vivid_pal[7]  = { 48, 52, 60, 28, 11, 39, 51 };
  static const int light_pal[7]  = { 58, 57, 61, 46, 27, 43, 59 };

  const int *pal = (mode == COLOR_MODE_PACE_DARK)  ? dark_pal  :
                   (mode == COLOR_MODE_PACE_VIVID) ? vivid_pal :
                   (mode == COLOR_MODE_PACE_LIGHT) ? light_pal : medium_pal;

  int step = (pct <= 30)   ? 0 :
             (pct <= 60)   ? 1 :
             (pct <= 90)   ? 2 :
             (pct <= 200)  ? 3 :
             (pct <= 400)  ? 4 :
             (pct <= 700)  ? 5 : 6;

  return prv_color_from_idx((uint8_t)pal[step]);   // 6-bit palette index -> GColor
}

static bool prv_pace_mode_needs_dark_fg(int mode) {
  // Light and Vivid always have black digits; Dark and Medium always white
  return (mode == COLOR_MODE_PACE_LIGHT || mode == COLOR_MODE_PACE_VIVID);
}
#endif

#if defined(PBL_HEALTH)
// The local midnight that ends the day starting at local midnight `start`: 24 hours on, or 23 or 25 on the days
// the clocks change. Steps 24 hours on, then to the nearest local midnight by the wall clock there.
// localtime's struct is shared, so nothing here may hold one across this call.
static time_t s_typical_day_start = 0;   // the day s_steps_typical_day was read for
static time_t prv_day_end(time_t start) {
  time_t t = start + SECONDS_PER_DAY;
  struct tm *tm = localtime(&t);
  int into = tm->tm_hour * SECONDS_PER_HOUR + tm->tm_min * 60 + tm->tm_sec;   // seconds past local midnight
  return into < 12 * SECONDS_PER_HOUR ? t - into : t + (SECONDS_PER_DAY - into);
}

// Typical steps use HealthServiceTimeScopeWeekly — the most granular scope.
// Weekly = same day-of-week only (e.g. all past Tuesdays if today is Tuesday),
// up to 4 weeks of history. This gives "typical Tuesday" not "typical day",
// which is more accurate since schedules vary by day of week.
// The SDK handles averaging and zero-day exclusion automatically.
// The watch measures heart rate about every 10 minutes when it is worn, so a BPM older than this means the sensor
// has stopped reporting.
#define HR_MAX_AGE (20 * SECONDS_PER_MINUTE)

static void prv_update_health(void) {
  HealthServiceAccessibilityMask mask;
  time_t today_start = time_start_of_today();
  time_t now_t = time(NULL);

  mask = health_service_metric_accessible(HealthMetricStepCount, today_start, now_t);
  s_steps = (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_sum_today(HealthMetricStepCount) : -1;

  mask = health_service_metric_accessible(HealthMetricWalkedDistanceMeters, today_start, now_t);
  s_distance_m = (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_sum_today(HealthMetricWalkedDistanceMeters) : -1;

  mask = health_service_metric_accessible(HealthMetricActiveKCalories, today_start, now_t);
  s_calories = (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_sum_today(HealthMetricActiveKCalories) : -1;

  mask = health_service_metric_accessible(HealthMetricRestingKCalories, today_start, now_t);
  s_calories_resting = (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_sum_today(HealthMetricRestingKCalories) : -1;

  // Heart rate. SDK quirk: health_service_metric_accessible() ALWAYS reports
  // HealthMetricHeartRateBPM as unavailable, so the cumulative-metric check used above can never
  // succeed here. aggregate_averaged_accessible with a point-in-time range is the correct check
  // for an instantaneous metric. Only emery and diorite (HR model) have the sensor; elsewhere this
  // stays unavailable and the slot shows "--".
  mask = health_service_metric_aggregate_averaged_accessible(
           HealthMetricHeartRateBPM, now_t, now_t,
           HealthAggregationAvg, HealthServiceTimeScopeOnce);
  if (mask & HealthServiceAccessibilityMaskAvailable) {
    int bpm = (int)health_service_peek_current_value(HealthMetricHeartRateBPM);
    if (bpm > 0) { s_heart_rate = bpm; s_heart_rate_valid = true; s_has_hr = true; s_heart_rate_ts = now_t; }
  }
  // A reading is only shown while it is recent. Without this, one good BPM followed by the sensor going quiet
  // (watch off the wrist, sensor paused) would keep showing that old pulse as current for the rest of the day
  // (TB-LUM-04, 2026-12-09). Past HR_MAX_AGE the line goes back to "-- bpm" until a fresh reading arrives.
  if (s_heart_rate_valid && (now_t - s_heart_rate_ts) > HR_MAX_AGE) { s_heart_rate = 0; s_heart_rate_valid = false; }

  // Typical steps at current time of day (same-day-of-week, up to 4 past weeks)
  mask = health_service_metric_averaged_accessible(HealthMetricStepCount, today_start, now_t,
                                                    HealthServiceTimeScopeWeekly);
  s_steps_expected = (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_sum_averaged(HealthMetricStepCount, today_start, now_t,
                                        HealthServiceTimeScopeWeekly)
    : -1;

  // Typical full-day step total (same-day-of-week, midnight to midnight). It is an average of past weeks, so it
  // holds all day: read once a day (and again until Health has it) instead of every minute (round 2 review,
  // 2026-12-13: TB-LUM2-03). prv_day_end gives the right end on the 23- and 25-hour days when the clocks change
  // (TB-CDU-07).
  if (today_start != s_typical_day_start || s_steps_typical_day < 0) {
    time_t tomorrow_start = prv_day_end(today_start);
    mask = health_service_metric_averaged_accessible(HealthMetricStepCount, today_start, tomorrow_start,
                                                      HealthServiceTimeScopeWeekly);
    s_steps_typical_day = (mask & HealthServiceAccessibilityMaskAvailable)
      ? (int)health_service_sum_averaged(HealthMetricStepCount, today_start, tomorrow_start,
                                          HealthServiceTimeScopeWeekly)
      : -1;
    s_typical_day_start = today_start;
  }

  // Sleep last night: 6pm yesterday to now (wide window catches late sleepers)
  time_t sleep_start = today_start - (6 * SECONDS_PER_HOUR);
  mask = health_service_metric_accessible(HealthMetricSleepSeconds, sleep_start, now_t);
  s_sleep_seconds = (mask & HealthServiceAccessibilityMaskAvailable)
    ? (int)health_service_sum(HealthMetricSleepSeconds, sleep_start, now_t)
    : -1;
#ifdef QA_HEALTH
  QA_HEALTH();
#endif
}
#endif

// ============================================================
// ICONS
// Each icon draws into a fixed box at (ox,oy):
//   large=true  -> 16x16 px box (emery, ICON_W=16 = 2xUNIT)
//   large=false -> 12x12 px box (other platforms, ICON_W=12 = 2xUNIT)
// ============================================================

static void icon_footprint(GContext *ctx, int fx, int fy, GColor col, bool large) {
  graphics_context_set_fill_color(ctx, col);
  if (large) {
    graphics_fill_rect(ctx, GRect(fx,   fy,   5, 8), 2, GCornersAll);
    graphics_fill_rect(ctx, GRect(fx+1, fy+7, 3, 5), 1, GCornersAll);
  } else {
    graphics_fill_rect(ctx, GRect(fx,   fy,   4, 6), 2, GCornersAll);
    graphics_fill_rect(ctx, GRect(fx+1, fy+5, 2, 4), 1, GCornersAll);
  }
}
static void icon_steps(GContext *ctx, int ox, int oy, GColor col, bool large) {
  if (large) {
    icon_footprint(ctx, ox+10, oy+0, col, true);
    icon_footprint(ctx, ox+0,  oy+3, col, true);
  } else {
    icon_footprint(ctx, ox+7, oy+0, col, false);
    icon_footprint(ctx, ox+0, oy+3, col, false);
  }
}
#if defined(PBL_HEALTH)   // pace needs step data, so aplite (no Pebble Health, little memory) leaves the icon out
// Pace: a small gauge with its needle past the middle (Sterling asked for an icon of its own, 2026-12-10; until then
// pace borrowed the steps footprints). Drawn from pixel rows, '#' = ink, so the shape can be read straight off the
// source. Shared with Radium 2, which draws the same rows.
static const char *const s_pace_rows_small[] = {
  "....####....",
  "..##....##..",
  ".#........#.",
  ".#......#.#.",
  "#......#...#",
  "#.....#....#",
  "#...##.....#",
  "#...##.....#",
};
static const char *const s_pace_rows_large[] = {
  "....########....",
  "..##........##..",
  ".#............#.",
  ".#..........#.#.",
  "#..........#...#",
  "#.........#....#",
  "#........#.....#",
  "#.......#......#",
  "#.....###......#",
  "#.....###......#",
  "#.....###......#",
};
// Fills each run of '#' in the rows as one rectangle.
static void prv_draw_rows(GContext *ctx, int ox, int oy, const char *const *rows, int n_rows) {
  for (int y = 0; y < n_rows; y++) {
    const char *r = rows[y];
    for (int x = 0; r[x]; ) {
      if (r[x] != '#') { x++; continue; }
      int x0 = x;
      while (r[x] == '#') x++;
      graphics_fill_rect(ctx, GRect(ox + x0, oy + y, x - x0, 1), 0, GCornerNone);
    }
  }
}
static void icon_pace(GContext *ctx, int ox, int oy, GColor col, bool large) {
  graphics_context_set_fill_color(ctx, col);
  if (large) prv_draw_rows(ctx, ox, oy + 3, s_pace_rows_large, ARRAY_LENGTH(s_pace_rows_large));
  else       prv_draw_rows(ctx, ox, oy + 2, s_pace_rows_small, ARRAY_LENGTH(s_pace_rows_small));
}
#endif
static void icon_battery(GContext *ctx, int ox, int oy, GColor col, int pct, bool large) {
  graphics_context_set_fill_color(ctx, col);
  if (s_charging) {
    if (large) {
      graphics_fill_rect(ctx, GRect(ox+7,oy+0,5,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+6,oy+1,5,1),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+5,oy+2,5,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+4,oy+3,5,1),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+3,oy+4,5,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+1,oy+5,11,2),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+5,oy+7,5,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+4,oy+8,5,1),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+3,oy+9,5,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+2,oy+10,5,1),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+1,oy+11,5,1),0,GCornerNone);
    } else {
      graphics_fill_rect(ctx, GRect(ox+5,oy+0,4,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+4,oy+1,4,1),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+3,oy+2,4,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+1,oy+3,8,2),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+3,oy+5,4,1),0,GCornerNone); graphics_fill_rect(ctx, GRect(ox+2,oy+6,4,1),0,GCornerNone);
      graphics_fill_rect(ctx, GRect(ox+1,oy+7,4,1),0,GCornerNone);
    }
  } else {
    graphics_context_set_stroke_color(ctx, col); graphics_context_set_stroke_width(ctx, 1);
    if (large) {
      graphics_draw_rect(ctx, GRect(ox+1,oy+3,12,10));
      graphics_fill_rect(ctx, GRect(ox+13,oy+6,2,4),0,GCornerNone);
      int fw = (10*pct)/100; if (fw<1&&pct>0) fw=1;
      if (fw>0) graphics_fill_rect(ctx, GRect(ox+2,oy+4,fw,8),0,GCornerNone);
    } else {
      graphics_draw_rect(ctx, GRect(ox+1,oy+2,9,7));
      graphics_fill_rect(ctx, GRect(ox+10,oy+4,2,3),0,GCornerNone);
      int fw = (7*pct)/100; if (fw<1&&pct>0) fw=1;
      if (fw>0) graphics_fill_rect(ctx, GRect(ox+2,oy+3,fw,5),0,GCornerNone);
    }
  }
}
// Small one-color icons stored as pixel rows. Each row is a 16-bit mask, bit x set = a pixel at column x
// (the comment beside each row draws it, leftmost column first), first entry = top row of the icon box. A table is a few dozen bytes where the same icon drawn call by
// call took hundreds of bytes of code, which matters on aplite, where code and heap share 24 KB
// (2026-12-13, round 2 review: TB-LUM2-08 / TB-CDU-01). Plain pixels, so every watch draws the same shape.
static void draw_pixel_rows(GContext *ctx, int ox, int oy, const uint16_t *rows, int n, GColor col) {
  graphics_context_set_stroke_color(ctx, col);
  for (int y = 0; y < n; y++)
    for (int x = 0; rows[y] >> x; x++)
      if ((rows[y] >> x) & 1) graphics_draw_pixel(ctx, GPoint(ox + x, oy + y));
}
// Bluetooth rune: a vertical stem with the two arrow loops on the right and the two short ticks on the left.
static const uint16_t ICON_BT_LARGE[15] = {   // 16 px box
  0x0000,   // ................
  0x0020,   // .....#..........
  0x0060,   // .....##.........
  0x00a4,   // ..#..#.#........
  0x0128,   // ...#.#..#.......
  0x0230,   // ....##...#......
  0x0120,   // .....#..#.......
  0x00a0,   // .....#.#........
  0x0060,   // .....##.........
  0x0060,   // .....##.........
  0x00b0,   // ....##.#........
  0x0128,   // ...#.#..#.......
  0x0224,   // ..#..#...#......
  0x0120,   // .....#..#.......
  0x00a0    // .....#.#........
};
static const uint16_t ICON_BT_SMALL[12] = {   // 12 px box
  0x0008,   // ...#........
  0x0018,   // ...##.......
  0x002a,   // .#.#.#......
  0x004c,   // ..##..#.....
  0x0088,   // ...#...#....
  0x0048,   // ...#..#.....
  0x0028,   // ...#.#......
  0x001c,   // ..###.......
  0x002a,   // .#.#.#......
  0x0048,   // ...#..#.....
  0x0088,   // ...#...#....
  0x0040    // ......#.....
};
static void icon_bt(GContext *ctx, int ox, int oy, GColor col, bool large) {
  if (large) draw_pixel_rows(ctx, ox, oy, ICON_BT_LARGE, ARRAY_LENGTH(ICON_BT_LARGE), col);
  else       draw_pixel_rows(ctx, ox, oy, ICON_BT_SMALL, ARRAY_LENGTH(ICON_BT_SMALL), col);
}
#if defined(PBL_HEALTH)   // heart rate and calories need Pebble Health; aplite has none and needs the memory
static void icon_heart(GContext *ctx, int ox, int oy, GColor col, bool large) {
  graphics_context_set_fill_color(ctx, col);
  if (large) {
    int y = oy + 3;
    graphics_fill_rect(ctx,GRect(ox+1,y+0,4,2),1,GCornersTop); graphics_fill_rect(ctx,GRect(ox+9,y+0,4,2),1,GCornersTop);
    graphics_fill_rect(ctx,GRect(ox+0,y+1,5,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+9,y+1,4,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+0,y+2,6,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+8,y+2,5,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+0,y+3,13,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+1,y+4,11,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+2,y+5,9,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+3,y+6,7,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+4,y+7,5,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+5,y+8,3,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+6,y+9,1,1),0,GCornerNone);
  } else {
    int y = oy + 2;
    graphics_fill_rect(ctx,GRect(ox+1,y+0,3,2),1,GCornersTop); graphics_fill_rect(ctx,GRect(ox+7,y+0,3,2),1,GCornersTop);
    graphics_fill_rect(ctx,GRect(ox+0,y+1,4,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+7,y+1,3,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+0,y+2,10,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+1,y+3,8,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+2,y+4,6,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+3,y+5,4,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+4,y+6,2,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+5,y+7,1,1),0,GCornerNone);
  }
}
static void icon_calories(GContext *ctx, int ox, int oy, GColor col, bool large) {
  graphics_context_set_fill_color(ctx, col);
  if (large) {
    graphics_fill_rect(ctx,GRect(ox+3,oy+10,10,5),2,GCornersBottom);
    graphics_fill_rect(ctx,GRect(ox+4,oy+6,8,5),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+5,oy+3,4,4),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+6,oy+1,2,3),0,GCornerNone);
  } else {
    graphics_fill_rect(ctx,GRect(ox+2,oy+7,8,4),2,GCornersBottom);
    graphics_fill_rect(ctx,GRect(ox+3,oy+4,6,4),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+4,oy+2,3,3),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+5,oy+1,1,2),0,GCornerNone);
  }
}
#endif  // PBL_HEALTH (icon_heart, icon_calories)
static void icon_sun(GContext *ctx, int ox, int oy, GColor col, bool large) {
  int sz  = large ? 16 : 12;
  int icx = ox + sz/2, icy = oy + sz/2;
  int cr  = large ? 3 : 2;
  // Filled disc
  graphics_context_set_fill_color(ctx, col);
  graphics_fill_radial(ctx, GRect(icx-cr, icy-cr, cr*2, cr*2),
                        GOvalScaleModeFitCircle, (uint16_t)cr, 0, DEG_TO_TRIGANGLE(360));
  // Thin rays: stroke_width 1, all pointing directly away from center.
  // Diagonal rays: start near circle edge and extend outward along the true 45 degree diagonal.
  // top-right and bottom-left were previously mirrored -- now corrected.
  graphics_context_set_stroke_color(ctx, col); graphics_context_set_stroke_width(ctx, 1);
  if (large) {
    // Cardinal rays (3px)
    graphics_draw_line(ctx, GPoint(icx, oy+0),   GPoint(icx, oy+2));    // top
    graphics_draw_line(ctx, GPoint(icx, oy+13),  GPoint(icx, oy+15));   // bottom
    graphics_draw_line(ctx, GPoint(ox+0,  icy),  GPoint(ox+2,  icy));   // left
    graphics_draw_line(ctx, GPoint(ox+13, icy),  GPoint(ox+15, icy));   // right
    // Diagonal rays (3px): from near edge outward along each 45 degree axis
    graphics_draw_line(ctx, GPoint(ox+5, oy+5),  GPoint(ox+3, oy+3));   // top-left
    graphics_draw_line(ctx, GPoint(ox+11,oy+5),  GPoint(ox+13,oy+3));   // top-right
    graphics_draw_line(ctx, GPoint(ox+5, oy+11), GPoint(ox+3, oy+13));  // bottom-left
    graphics_draw_line(ctx, GPoint(ox+11,oy+11), GPoint(ox+13,oy+13));  // bottom-right
  } else {
    // Cardinal rays (2px)
    graphics_draw_line(ctx, GPoint(icx, oy+0),  GPoint(icx, oy+1));    // top
    graphics_draw_line(ctx, GPoint(icx, oy+10), GPoint(icx, oy+11));   // bottom
    graphics_draw_line(ctx, GPoint(ox+0, icy),  GPoint(ox+1, icy));    // left
    graphics_draw_line(ctx, GPoint(ox+10,icy),  GPoint(ox+11,icy));    // right
    // Diagonal rays (2px)
    graphics_draw_line(ctx, GPoint(ox+4, oy+4),  GPoint(ox+2, oy+2));  // top-left
    graphics_draw_line(ctx, GPoint(ox+8, oy+4),  GPoint(ox+10,oy+2));  // top-right
    graphics_draw_line(ctx, GPoint(ox+4, oy+8),  GPoint(ox+2, oy+10)); // bottom-left
    graphics_draw_line(ctx, GPoint(ox+8, oy+8),  GPoint(ox+10,oy+10)); // bottom-right
  }
}
static void icon_cloud(GContext *ctx, int ox, int oy, GColor col, bool large) {
  graphics_context_set_fill_color(ctx, col);
  if (large) {
    graphics_fill_rect(ctx,GRect(ox+3,oy+4,5,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+4,oy+2,4,3),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+8,oy+3,5,2),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+1,oy+5,14,7),0,GCornerNone);
  } else {
    graphics_fill_rect(ctx,GRect(ox+2,oy+3,4,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+3,oy+2,3,2),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+6,oy+2,4,2),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+1,oy+4,10,5),0,GCornerNone);
  }
}
static void icon_partly_cloudy(GContext *ctx, int ox, int oy, GColor col, bool large) {
  graphics_context_set_stroke_color(ctx, col); graphics_context_set_stroke_width(ctx, 1);
  if (large) {
    graphics_draw_circle(ctx, GPoint(ox+11,oy+4), 3);
    graphics_draw_pixel(ctx,GPoint(ox+11,oy+0)); graphics_draw_pixel(ctx,GPoint(ox+15,oy+4)); graphics_draw_pixel(ctx,GPoint(ox+11,oy+8));
    graphics_context_set_fill_color(ctx, col);
    graphics_fill_rect(ctx,GRect(ox+2,oy+6,4,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+6,oy+6,3,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+1,oy+7,10,6),0,GCornerNone);
  } else {
    graphics_draw_circle(ctx, GPoint(ox+8,oy+3), 2);
    graphics_draw_pixel(ctx,GPoint(ox+8,oy+0)); graphics_draw_pixel(ctx,GPoint(ox+11,oy+3)); graphics_draw_pixel(ctx,GPoint(ox+8,oy+6));
    graphics_context_set_fill_color(ctx, col);
    graphics_fill_rect(ctx,GRect(ox+1,oy+5,3,1),0,GCornerNone); graphics_fill_rect(ctx,GRect(ox+4,oy+5,2,1),0,GCornerNone);
    graphics_fill_rect(ctx,GRect(ox+0,oy+6,7,4),0,GCornerNone);
  }
}
static void icon_rain(GContext *ctx, int ox, int oy, GColor col, bool large) {
  icon_cloud(ctx,ox,oy,col,large);
  graphics_context_set_stroke_color(ctx,col); graphics_context_set_stroke_width(ctx,1);
  if (large) {
    graphics_draw_pixel(ctx,GPoint(ox+3,oy+13)); graphics_draw_pixel(ctx,GPoint(ox+3,oy+15));
    graphics_draw_pixel(ctx,GPoint(ox+8,oy+13)); graphics_draw_pixel(ctx,GPoint(ox+8,oy+15));
    graphics_draw_pixel(ctx,GPoint(ox+13,oy+13)); graphics_draw_pixel(ctx,GPoint(ox+13,oy+15));
  } else {
    graphics_draw_pixel(ctx,GPoint(ox+2,oy+10)); graphics_draw_pixel(ctx,GPoint(ox+2,oy+12));
    graphics_draw_pixel(ctx,GPoint(ox+6,oy+10)); graphics_draw_pixel(ctx,GPoint(ox+6,oy+12));
    graphics_draw_pixel(ctx,GPoint(ox+10,oy+10)); graphics_draw_pixel(ctx,GPoint(ox+10,oy+12));
  }
}
static void icon_snow(GContext *ctx, int ox, int oy, GColor col, bool large) {
  graphics_context_set_stroke_color(ctx,col); graphics_context_set_stroke_width(ctx,1);
  int sz = large ? 16 : 12, c = sz/2;
  graphics_draw_line(ctx,GPoint(ox+1,oy+c),GPoint(ox+sz-2,oy+c));
  graphics_draw_line(ctx,GPoint(ox+c,oy+1),GPoint(ox+c,oy+sz-2));
  graphics_draw_line(ctx,GPoint(ox+2,oy+2),GPoint(ox+sz-3,oy+sz-3));
  graphics_draw_line(ctx,GPoint(ox+sz-3,oy+2),GPoint(ox+2,oy+sz-3));
}
static void icon_storm(GContext *ctx, int ox, int oy, GColor col, bool large) {
  icon_cloud(ctx,ox,oy,col,large);
  graphics_context_set_stroke_color(ctx,col); graphics_context_set_stroke_width(ctx,1);
  if (large) {
    graphics_draw_pixel(ctx,GPoint(ox+8,oy+12)); graphics_draw_pixel(ctx,GPoint(ox+8,oy+13));
    graphics_draw_pixel(ctx,GPoint(ox+7,oy+13)); graphics_draw_pixel(ctx,GPoint(ox+7,oy+14));
    graphics_draw_pixel(ctx,GPoint(ox+9,oy+14)); graphics_draw_pixel(ctx,GPoint(ox+9,oy+15));
    graphics_draw_pixel(ctx,GPoint(ox+8,oy+15));
  } else {
    graphics_draw_pixel(ctx,GPoint(ox+6,oy+9));  graphics_draw_pixel(ctx,GPoint(ox+6,oy+10));
    graphics_draw_pixel(ctx,GPoint(ox+5,oy+10)); graphics_draw_pixel(ctx,GPoint(ox+5,oy+11));
    graphics_draw_pixel(ctx,GPoint(ox+7,oy+11));
  }
}
// Air quality: three wavy lines of hazy air (pixel rows, see draw_pixel_rows).
static const uint16_t ICON_HAZE_LARGE[13] = {   // 16 px box
  0x0000,   // ................
  0x0000,   // ................
  0x0000,   // ................
  0x0000,   // ................
  0x7e7e,   // .######..######.
  0x0180,   // .......##.......
  0x0000,   // ................
  0x0000,   // ................
  0x7e7e,   // .######..######.
  0x0180,   // .......##.......
  0x0000,   // ................
  0x0180,   // .......##.......
  0x7e7e    // .######..######.
};
static const uint16_t ICON_HAZE_SMALL[10] = {   // 12 px box
  0x0000,   // ............
  0x0000,   // ............
  0x0000,   // ............
  0x079e,   // .####..####.
  0x0060,   // .....##.....
  0x0000,   // ............
  0x079e,   // .####..####.
  0x0060,   // .....##.....
  0x0060,   // .....##.....
  0x079e    // .####..####.
};
static void icon_haze(GContext *ctx, int ox, int oy, GColor col, bool large) {
  if (large) draw_pixel_rows(ctx, ox, oy, ICON_HAZE_LARGE, ARRAY_LENGTH(ICON_HAZE_LARGE), col);
  else       draw_pixel_rows(ctx, ox, oy, ICON_HAZE_SMALL, ARRAY_LENGTH(ICON_HAZE_SMALL), col);
}
static void icon_weather(GContext *ctx, int ox, int oy, GColor col, int code, bool large) {
  if      (code == 0)                                  icon_sun(ctx,ox,oy,col,large);
  else if (code <= 3)                                  icon_partly_cloudy(ctx,ox,oy,col,large);
  else if (code <= 48)                                 icon_cloud(ctx,ox,oy,col,large);
  else if ((code>=51&&code<=69)||(code>=80&&code<=82)) icon_rain(ctx,ox,oy,col,large);
  else if ((code>=71&&code<=77)||(code>=85&&code<=86)) icon_snow(ctx,ox,oy,col,large);
  else if (code >= 95)                                 icon_storm(ctx,ox,oy,col,large);
  else                                                 icon_cloud(ctx,ox,oy,col,large);
}

// ============================================================
// DIGIT DRAWING
// ============================================================
static void fill_arc(GContext *ctx, int cx, int cy, int ro, int ri, int a0, int a1) {
  GRect b = GRect(cx - ro, cy - ro, ro * 2, ro * 2);
  graphics_fill_radial(ctx, b, GOvalScaleModeFitCircle, (uint16_t)(ro - ri),
                       DEG_TO_TRIGANGLE(a0), DEG_TO_TRIGANGLE(a1));
}
// ============================================================
// LEADING ZERO (12-hour clock option)
// With "8:04" chosen, a one-digit hour is drawn without its tens digit and the time recenters:
//   * Four-across row (full and wide): every remaining glyph and the colon move left by half a digit
//     pitch (SLOT_W / 2). The removed digit took one pitch from the left of a centred group, so half
//     a pitch puts the three digits back in the middle.
//   * Stacked: the lone hour digit sits centred over the minute pair (half a stacked pitch left of
//     the ones column); the minutes don't move.
//   * Round: a column's height follows the bezel. A digit moved half a pitch sits exactly halfway
//     between an outer and an inner column, so it gets the height halfway between their bounds.
// s_lz_drop is set once per frame in draw_layer (12-hour clock, option on, hour 1-9); the hidden
// tens digit is passed as DIGIT_NONE, which draw_digit_vec draws as nothing.
// ============================================================
#define DIGIT_NONE (-1)
static bool s_lz_drop = false;
static int prv_lz_row_shift(void)   { return s_lz_drop ? SLOT_W / 2 : 0; }
static int prv_lz_stack_shift(void) { return s_lz_drop ? STACK_SLOT_W / 2 : 0; }
#if defined(PBL_ROUND)
// Round four-across row: the x and the height bound of digit d (0 h_tens, 1 h_ones, 2 m_tens,
// 3 m_ones). The outer columns (h_tens, m_ones) are shorter to clear the bezel. With the zero
// dropped, the hour ones and minute ones each sit halfway between an outer and an inner column.
static void prv_round_full_col(int d, int *x, int *bound) {
  static const int FX[4] = { SLOT_H_TENS, SLOT_H_ONES, SLOT_M_TENS, SLOT_M_ONES };
  *x = FX[d] - prv_lz_row_shift();
  if (s_lz_drop && (d == 1 || d == 3)) *bound = ((ROUND_OUTER_H + ROUND_INNER_H) / 2) & ~1;
  else                                 *bound = (d == 0 || d == 3) ? ROUND_OUTER_H : ROUND_INNER_H;
}
#endif

static void draw_digit_vec(GContext *ctx, int digit, int slot_x, int cy, int h, int dx, int dy) {
  const int ro = UNIT * 2, ri = UNIT, sw = UNIT;
  int gx = slot_x + HALF_SLOT_PAD + dx, gx_r = gx + GLYPH_W - sw, cap_cx = gx + ro;
  int top_y = cy - h / 2 + dy, bot_y = cy + h / 2 + dy;
  int bar = (h - 7 * UNIT) / 2; if (bar < 0) bar = 0;
  int t_bc = cy - (ro - HALF_UNIT) + dy, t_tc = t_bc - bar;
  int b_tc = cy + (ro - HALF_UNIT) + dy, b_bc = b_tc + bar;
  int tail = (h > H_MIN) ? (h - H_MIN) / 4 : 0;
  int _top_cy = cy - (h - ro*2) / 2 + dy;
  int _bot_cy = cy + (h - ro*2) / 2 + dy;
  #define VBAR(x,y0,y1) if((y1)>(y0)) graphics_fill_rect(ctx,GRect((x),(y0),sw,(y1)-(y0)),0,GCornerNone)
  #define HBAR(y) graphics_fill_rect(ctx,GRect(gx,(y),GLYPH_W,sw),0,GCornerNone)
  #define NUB(x,y) graphics_fill_rect(ctx,GRect((x),(y),sw,sw),0,GCornerNone)
  // The diagonal stroke of a 1, 2 or 7: a filled polygon. The GPath itself lives on the stack (it is a plain
  // struct in the SDK) instead of a gpath_create / gpath_destroy pair on every frame, one heap allocation
  // fewer per stroke on aplite's tight heap (2026-12-13, round 2 review: TB-CDU-03). gpath_draw_filled still
  // borrows a few bytes of scratch heap while it fills.
  #define DIAG(pts,n) do { GPath _pa = { .num_points = (n), .points = (pts) }; gpath_draw_filled(ctx, &_pa); } while (0)
  switch (digit) {
    case 0: fill_arc(ctx,cap_cx,_top_cy,ro,ri,270,450); fill_arc(ctx,cap_cx,_bot_cy,ro,ri,90,270); VBAR(gx,_top_cy,_bot_cy); VBAR(gx_r,_top_cy,_bot_cy); break;
    case 1: { HBAR(bot_y-sw); int sx=gx+GLYPH_W/2-sw/2,cr=sx+sw,dh=cr-gx; VBAR(sx,top_y,bot_y-sw); if(dh>0){GPoint p[5]={{cr-1,top_y},{cr-1,top_y+sw-HALF_UNIT},{gx-1,top_y+sw+dh-HALF_UNIT},{gx-1,top_y+dh-sw},{sx-1,top_y}}; DIAG(p,5);} break; }
    case 2: { fill_arc(ctx,cap_cx,_top_cy,ro,ri,270,450); VBAR(gx,_top_cy,_top_cy+tail); VBAR(gx_r,_top_cy,_top_cy+tail); int ddy=(bot_y-sw)-(_top_cy+tail); if(ddy>0){GPoint p[4]={{gx_r-1,_top_cy+tail},{gx_r+sw,_top_cy+tail},{gx-1+sw+1,bot_y-sw},{gx-1,bot_y-sw}}; DIAG(p,4);} HBAR(bot_y-sw); break; }
    case 3: fill_arc(ctx,cap_cx,t_tc,ro,ri,270,450); VBAR(gx,t_tc,t_tc+tail); VBAR(gx_r,t_tc,t_bc); fill_arc(ctx,cap_cx,t_bc,ro,ri,90,180); NUB(gx+sw,t_bc+sw); fill_arc(ctx,cap_cx,b_tc,ro,ri,360,450); VBAR(gx,b_bc-tail,b_bc); VBAR(gx_r,b_tc,b_bc); fill_arc(ctx,cap_cx,b_bc,ro,ri,90,270); break;
    case 4: VBAR(gx,top_y,cy-HALF_UNIT+sw+dy); VBAR(gx_r,top_y,bot_y); graphics_fill_rect(ctx,GRect(gx,cy-HALF_UNIT+dy,GLYPH_W,sw),0,GCornerNone); break;
    case 5: HBAR(top_y); VBAR(gx,top_y+sw,b_tc); fill_arc(ctx,cap_cx,b_tc,ro,ri,270,450); fill_arc(ctx,cap_cx,b_bc,ro,ri,90,270); VBAR(gx_r,b_tc,b_bc); if(tail>0)VBAR(gx,b_bc-tail,b_bc); break;
    case 6: fill_arc(ctx,cap_cx,_top_cy,ro,ri,270,450); VBAR(gx_r,_top_cy,_top_cy+tail); VBAR(gx,_top_cy,b_bc); fill_arc(ctx,cap_cx,b_tc,ro,ri,270,450); fill_arc(ctx,cap_cx,b_bc,ro,ri,90,270); VBAR(gx_r,b_tc,b_bc); break;
    case 7: { HBAR(top_y); GPoint p[4]={{gx_r-1,top_y+sw},{gx_r+sw,top_y+sw},{gx+sw,bot_y-1},{gx-1,bot_y-1}}; DIAG(p,4); break; }
    case 8: fill_arc(ctx,cap_cx,t_tc,ro,ri,270,450); fill_arc(ctx,cap_cx,t_bc,ro,ri,90,270); VBAR(gx,t_tc,t_bc); VBAR(gx_r,t_tc,t_bc); fill_arc(ctx,cap_cx,b_tc,ro,ri,270,450); fill_arc(ctx,cap_cx,b_bc,ro,ri,90,270); VBAR(gx,b_tc,b_bc); VBAR(gx_r,b_tc,b_bc); break;
    case 9: fill_arc(ctx,cap_cx,t_tc,ro,ri,270,450); fill_arc(ctx,cap_cx,t_bc,ro,ri,90,270); VBAR(gx,t_tc,t_bc); VBAR(gx,_bot_cy-tail,_bot_cy); VBAR(gx_r,t_tc,_bot_cy); fill_arc(ctx,cap_cx,_bot_cy,ro,ri,90,270); break;
    default: break;
  }
  #undef VBAR
  #undef HBAR
  #undef NUB
  #undef DIAG
}

static void draw_colon_dot(GContext *ctx, int slot_x, int cy, int dx, int dy,
                            int ub_top, int ub_bot) {
  int r = UNIT / 2;
  int dot_y = cy + dy;
  if (dot_y + r < ub_top || dot_y - r > ub_bot) return;
  int ddx = slot_x + SLOT_W / 2 + dx;
  graphics_fill_radial(ctx, GRect(ddx - r, dot_y - r, r * 2, r * 2),
    GOvalScaleModeFitCircle, (uint16_t)r, 0, DEG_TO_TRIGANGLE(360));
}
// The full-height colon (full and wide views) in col.
static void draw_colon_vec(GContext *ctx, int slot_x, int cy, int h, int dx, int dy,
                            int ub_top, int ub_bot, GColor col) {
  graphics_context_set_fill_color(ctx, col);
  draw_colon_dot(ctx, slot_x, cy - h/4 + 2, dx, dy, ub_top, ub_bot);
  draw_colon_dot(ctx, slot_x, cy + h/4 - 2, dx, dy, ub_top, ub_bot);
}

// LOST PHONE: no mark at rest. A lost phone shows only on a Bluetooth or Battery · Bluetooth line ("no bt"), when
// one is chosen (Sterling, 2026-12-10: "Drop it"). History: 2026-12-07 a Bluetooth rune sat in the colon at rest;
// 2026-12-10 it moved to the bottom-right corner, then was dropped the same day.
static void draw_colon_split(GContext *ctx, int slot_x,
                              int top_cy, int bot_cy, int dx, int dy,
                              int ub_top, int ub_bot) {
  draw_colon_dot(ctx, slot_x, top_cy, dx, dy, ub_top, ub_bot);
  draw_colon_dot(ctx, slot_x, bot_cy, dx, dy, ub_top, ub_bot);
}
#if !defined(PBL_ROUND)  // rect only: stacked pairs and full-mode digits (round has its own below)
static void draw_pair(GContext *ctx, int tens, int ones, int tens_x, int ones_x,
                       int cy, int h, int dx, int dy, GColor col) {
  graphics_context_set_fill_color(ctx, col);
  draw_digit_vec(ctx, tens, tens_x, cy, h, dx, dy);
  draw_digit_vec(ctx, ones, ones_x, cy, h, dx, dy);
}
static void draw_digits_full(GContext *ctx, int h_tens, int h_ones, int m_tens, int m_ones,
                               int h, int cy, int dx, int dy,
                               int ub_top, int ub_bot,
                               GColor col_h, GColor col_m, GColor col_colon) {
  int sh = prv_lz_row_shift();   // 0 unless the hour's leading zero is dropped
  graphics_context_set_fill_color(ctx, col_h);
  draw_digit_vec(ctx, h_tens, SLOT_H_TENS - sh, cy, h, dx, dy);
  draw_digit_vec(ctx, h_ones, SLOT_H_ONES - sh, cy, h, dx, dy);
  draw_colon_vec(ctx, COLON_SLOT_X - sh, cy, h, dx, dy, ub_top, ub_bot, col_colon);
  graphics_context_set_fill_color(ctx, col_m);
  draw_digit_vec(ctx, m_tens, SLOT_M_TENS - sh, cy, h, dx, dy);
  draw_digit_vec(ctx, m_ones, SLOT_M_ONES - sh, cy, h, dx, dy);
}
#endif  // !PBL_ROUND
#if defined(PBL_ROUND)
// Round full-mode digits. obs_bot is the lowest y the digits may reach (the top of the Timeline peek, or
// SCREEN_H when none). The centre stays at the full-screen midpoint so the tops stay pinned; a column
// whose bottom would cross obs_bot is shortened from the bottom only (v3.70).
static void prv_round_fit(int h_col, int cy, int obs_bot, int *h_out, int *cy_out) {
  int top = cy - h_col / 2, bot = top + h_col;
  if (bot > obs_bot) {
    bot = obs_bot;
    int nh = (bot - top) & ~1;
    if (nh < H_MIN) nh = H_MIN;
    *h_out = nh; *cy_out = top + nh / 2;
  } else { *h_out = h_col; *cy_out = cy; }
}
// Round variant: outer digit columns are shorter to follow the circular bezel.
// Each column's height is capped to its circle-inscribed maximum so digits never clip.
// h is the animation height (s_h, driven by s_target_h = ROUND_INNER_H at rest).
// Height of a round digit column whose rest height is `bound`, while the shared animation height is h.
// During a minute change every column moves between the floor (s_h_min) and its own rest height in step
// with h moving between the floor and the tallest rest height (`rest`), so all columns start and land
// together. Columns at least as tall as `rest`, and every layout change, just cap h at the column's bound.
static int prv_round_col_h(int h, int bound, int rest) {
  if (!s_minute_anim || bound >= rest || rest <= s_h_min) return (h < bound) ? h : bound;
  return s_h_min + (h - s_h_min) * (bound - s_h_min) / (rest - s_h_min);
}
// A column's bound is measured for a digit centred on the screen: the column may use the band
// [mid - bound/2, mid + bound/2] and stay inside the bezel. Wide mode centres the digits between its info
// blocks, which is off the middle whenever the two blocks differ (most of all with lines on one side only),
// and a full-bound column then ran past the bezel at the far end (2026-12-09, gabbro 1 above / 0 below: the
// digit bottoms were cut off by the screen edge). Here the column keeps its height up to the band and is
// trimmed only at the end that leaves it, so the near end still lines up with the info block. At the
// screen's middle (full mode) nothing changes.
static void prv_round_bezel_clamp(int bound, int h_col, int cy, int *h_out, int *cy_out) {
  int mid = SCREEN_H / 2;
  int top = cy - h_col / 2, bot = top + h_col;
  int band_top = mid - bound / 2, band_bot = mid + bound / 2;
  if (top < band_top) top = band_top;
  if (bot > band_bot) bot = band_bot;
  int h = (bot - top) & ~1;
  if (h < 2) h = 2;
  *h_out = h; *cy_out = top + h / 2;
}
// Each side of the digits has its own edge (Sterling, 2026-12-17: "the digits don't need to distort
// symmetrically top and bottom. The info lines should push up or down the digits bounds separately").
// A side with something next to it (info lines, or the Quick View peek below) gets one flat edge: the
// inner columns reach the info block, and every column that the bezel lets reach it does. The time always
// grows into the room the lines leave (Sterling, 2026-12-24: "Tallboy time should always expand to fill
// available space: so a single small info line should provide for larger digits"). From 2026-12-17 the edge
// was pulled in to the outer columns' bezel bound instead, so every column met it but the digits stopped at
// that height (158 px on the Round 2) however few lines there were. Now, where the zone is taller than the
// outer columns can go, they stop at the bezel a little short of the edge. A side with nothing next to it
// still follows the curve. Sterling settled this as the rule on 2026-12-24, after a mock where each column sized
// on its own ("kinda cool, but feels chaotic"): "expand to fill the circle and compress evenly as if being pushed
// by a full line “plate”". So the middle columns are as tall as the outer ones or taller, never shorter.
//   flat_top / flat_bot  which sides are pushed
//   h, cy, obs_bot       the shared animation height, the zone centre, the lowest y allowed (peek)
// Out: the flat top and bottom y (each used only when its side is pushed).
static void prv_round_flat_edges(bool flat_top, bool flat_bot, int h, int cy, int obs_bot,
                                 int *ref_top, int *ref_bot) {
  int ih, ic;
  prv_round_bezel_clamp(ROUND_INNER_H, prv_round_col_h(h, ROUND_INNER_H, s_target_h), cy, &ih, &ic);
  int top = ic - ih / 2, bot = top + ih;
  if (flat_bot && bot > obs_bot) bot = obs_bot;
  *ref_top = top; *ref_bot = bot;
}
// Places one column (bezel bound `bound`, wanted height h_col) against the flat edge(s). The column keeps
// its own height where its bezel band allows and gives up height only at the side that is not pushed.
// With neither side pushed it leaves *h_io / *cy_io as prv_round_bezel_clamp set them.
static void prv_round_flat_col(bool flat_top, bool flat_bot, int ref_top, int ref_bot,
                               int bound, int h_col, int *h_io, int *cy_io) {
  if (!flat_top && !flat_bot) return;
  int mid = SCREEN_H / 2;
  int band_top = mid - bound / 2, band_bot = mid + bound / 2;
  int top, bot;
  if (flat_top && flat_bot) { top = ref_top; bot = ref_bot; }
  else if (flat_bot)        { bot = ref_bot; top = bot - h_col; }
  else                      { top = ref_top; bot = top + h_col; }
  if (top < band_top) top = band_top;
  if (bot > band_bot) bot = band_bot;
  int hh = (bot - top) & ~1;            // even, as draw_digit_vec wants; the odd pixel goes to the free side
  if (hh < 2) hh = 2;
  *h_io  = hh;
  *cy_io = flat_bot ? (bot - hh / 2) : (top + hh / 2);
}
static void draw_digits_full_round(GContext *ctx, int h_tens, int h_ones, int m_tens, int m_ones,
                                    int h, int cy, int dx, int dy,
                                    int ub_top, int ub_bot, int obs_bot,
                                    bool flat_top, bool flat_bot,
                                    GColor col_h, GColor col_m, GColor col_colon) {
  const int dv[4] = { h_tens, h_ones, m_tens, m_ones };
  int ref_top, ref_bot;
  prv_round_flat_edges(flat_top, flat_bot, h, cy, obs_bot, &ref_top, &ref_bot);
  for (int d = 0; d < 4; d++) {
    int x, bound, hc, cc;
    prv_round_full_col(d, &x, &bound);
    int hb, cb;
    int h_col = prv_round_col_h(h, bound, s_target_h);
    prv_round_bezel_clamp(bound, h_col, cy, &hb, &cb);
    prv_round_flat_col(flat_top, flat_bot, ref_top, ref_bot, bound, h_col, &hb, &cb);
    prv_round_fit(hb, cb, obs_bot, &hc, &cc);
    graphics_context_set_fill_color(ctx, d < 2 ? col_h : col_m);
    draw_digit_vec(ctx, dv[d], x, cc, hc, dx, dy);
  }
  // The colon takes the inner columns' height and place, as before.
  int hi, ci, hb, cb;
  int h_in = prv_round_col_h(h, ROUND_INNER_H, s_target_h);
  prv_round_bezel_clamp(ROUND_INNER_H, h_in, cy, &hb, &cb);
  prv_round_flat_col(flat_top, flat_bot, ref_top, ref_bot, ROUND_INNER_H, h_in, &hb, &cb);
  prv_round_fit(hb, cb, obs_bot, &hi, &ci);
  draw_colon_vec(ctx, COLON_SLOT_X - prv_lz_row_shift(), ci, hi, dx, dy, ub_top, ub_bot, col_colon);
}
#endif
#if !defined(PBL_ROUND)  // rect only: round draws stacked digits in its own pass
static void draw_stacked_pass(GContext *ctx, int h_tens, int h_ones, int m_tens, int m_ones,
                               int h, int tens_x, int ones_x,
                               int hr_cy, int mn_cy, int dx, int dy,
                               GColor col_h, GColor col_m) {
  int hs = prv_lz_stack_shift();   // a lone hour digit sits centred over the minute pair
  draw_pair(ctx, h_tens, h_ones, tens_x - hs, ones_x - hs, hr_cy, h, dx, dy, col_h);
  draw_pair(ctx, m_tens, m_ones, tens_x, ones_x, mn_cy, h, dx, dy, col_m);
}
#endif  // !PBL_ROUND

// ============================================================
// INFO LINE RENDERING
// An info line is an optional icon plus text. ICW = ICON_W; ICG = HALF_UNIT (4 px on emery and
// gabbro, 3 px elsewhere) is the gap between icon and text.
// ============================================================

// Width in px of one form drawn in the info font. Text width is the sum of glyph advances (no
// kerning), so a box much wider than any line gives the true width.
static int prv_text_w(const char *text, GFont font) {
  return graphics_text_layout_get_content_size(text, font, GRect(0, 0, 400, 40),
                                               GTextOverflowModeFill, GTextAlignmentLeft).w;
}

// Draws one info line inside the box (col_x, col_w) at baseline row y.
// Fitting, in order (v3.71):
//   1. the longest form that fits with its icon (INFO_FIT_TOL px of overflow allowed);
//   2. if none does, the longest form that fits without the icon;
//   3. if none does, the shortest form without the icon, running past the box.
// Text is always drawn in a box exactly as wide as the text, so the alignment is computed here.
// (GTextOverflowModeFill ignores right and center alignment when the text is wider than its box;
// TrailingEllipsis, used before v3.71, cut lines to "Wed, Se..." on 144 px screens.)
// When the first form fits, the result is pixel-identical to the pre-v3.71 layout.
// The width a form is fitted by: its own, except for a line's steady form, which is fitted by the widest date it
// can ever show. Day & date's "SUN AUG 14" fits a 144 px stacked column on only about one day in eight (capitals
// run wider than lower case), so the line used to switch between "SUN AUG 14" and "SUN 14" from day to day.
// Sterling, 2026-12-15: "Always SUN 14" there. A box that can't hold the widest date now always shows the short
// form, and a box that can (wide layouts, the larger watches) always shows the month.
static int prv_date_worst_w(GFont font);
static int prv_fit_w(const InfoLine *line, int f, int w, GFont font) {
  if (f + 1 != line->steady_form) return w;
  int worst = prv_date_worst_w(font);
  return worst > w ? worst : w;
}

#if HAS_EXTRA
// True for text that is only a number ("72", "6,234", "4.2"): no unit or label to say what it counts.
static bool prv_is_bare_number(const char *t) {
  for (; *t; t++) if (!((*t >= '0' && *t <= '9') || *t == ',' || *t == '.' || *t == '-' || *t == ' ')) return false;
  return true;
}
#endif

// large draws a large wide line (see HAS_LARGE): its own font, the 16 px icons, and only the steady day & date form
// ("WED DEC 16", like Bar Graph's date) rather than the longer ones.
static void draw_info_line(GContext *ctx, InfoLine *line, int y,
                            int col_x, int col_w, GTextAlignment align, bool large) {
  if (line->n_forms == 0) return;
#if HAS_LARGE
  GFont font = fonts_get_system_font(large ? LG_FONT_KEY : INFO_FONT_KEY);
  const int ICW = large ? 16 : ICON_W;
  const bool icon_large = large || ICON_LARGE;
#else
  (void)large;
  GFont font = fonts_get_system_font(INFO_FONT_KEY);
  const int ICW = ICON_W;
  const bool icon_large = ICON_LARGE;
#endif
  const int ICG = HALF_UNIT;
  bool has_icon = line->has_icon || line->is_debug_sq;
  int icon_w = has_icon ? ICW + ICG : 0;

  // Walk the packed forms: longest first. A large day & date starts at its steady form.
  const char *form = line->text, *pick = NULL, *last = line->text;
  int pick_w = 0;
  bool show_icon = has_icon;
#if HAS_EXTRA
  // Main plus extra: the pair, with the icon, if any pairing of the two values' forms fits. The extra's forms go in
  // the outer loop, so the main value shortens first ("6,234 steps · 115%", then "6,234 · 115%"), as the combos
  // did; then the extra shortens, and the main value tries each of its forms again. If no pair fits, the extra
  // drops and the main value fits on its own below, exactly as a line without an extra.
  char pair[INFO_LINE_BUF + INFO_XFORMS_BUF];
  if (!large && line->n_xforms > 0) {
    int dot_w = prv_text_w(DOT, font);
    // The extra keeps its own wording, longest first, as it would read on a line of its own ("72 F · UV index 6",
    // "412 cal · 72 bpm"), and shortens only when the main value can't make room. It never shrinks to a bare number
    // ("72"): on a line of its own its icon says what the number is, but as an extra it has no icon, so "412 · 72"
    // would say nothing. Its last form with a unit or a label is as short as it goes.
    const char *xf = line->xtext;
    for (int j = 0; j < line->n_xforms && !pick; j++, xf += strlen(xf) + 1) {
      if (prv_is_bare_number(xf)) continue;
      int xw = prv_text_w(xf, font);
      const char *mf = line->text;
      for (int f = 0; f < line->n_forms; f++, mf += strlen(mf) + 1) {
        int w = prv_text_w(mf, font);
        if (prv_fit_w(line, f, w, font) + dot_w + xw + icon_w <= col_w + INFO_FIT_TOL) {
          snprintf(pair, sizeof(pair), "%s" DOT "%s", mf, xf);
          pick = pair; pick_w = w + dot_w + xw;
          break;
        }
      }
    }
  }
  if (!pick)
#endif
  for (int f = 0; f < line->n_forms; f++) {
    if (large && line->steady_form > 0 && f + 1 < line->steady_form) { last = form; form += strlen(form) + 1; continue; }
    int w = prv_text_w(form, font);
    if (prv_fit_w(line, f, w, font) + icon_w <= col_w + INFO_FIT_TOL) { pick = form; pick_w = w; break; }
    last = form;
    form += strlen(form) + 1;
  }
  if (!pick && has_icon) {
    show_icon = false;
    form = line->text;
    for (int f = 0; f < line->n_forms; f++) {
      if (large && line->steady_form > 0 && f + 1 < line->steady_form) { form += strlen(form) + 1; continue; }
      int w = prv_text_w(form, font);
      if (prv_fit_w(line, f, w, font) <= col_w + INFO_FIT_TOL) { pick = form; pick_w = w; break; }
      form += strlen(form) + 1;
    }
  }
  if (!pick && large) return;   // a large line that doesn't fit isn't drawn (prv_build_wide drops it first)
  if (!pick) { show_icon = false; pick = last; pick_w = prv_text_w(last, font); }

  // Place the icon + text block. Right-aligned lines put the icon on the right (the stacked column
  // sits on the right of the digits), the others put it on the left.
  int block_w = (show_icon ? ICW + ICG : 0) + pick_w;
  int bx = (align == GTextAlignmentRight)  ? col_x + col_w - block_w
         : (align == GTextAlignmentCenter) ? col_x + (col_w - block_w) / 2
         : col_x;
  int text_x = bx, icon_x = bx;
  if (show_icon) {
    if (align == GTextAlignmentRight) icon_x = bx + pick_w + ICG;
    else                              text_x = bx + ICW + ICG;
  }

  GColor info_fg = PBL_IF_COLOR_ELSE(line->color, s_fg);
  int top_pad = INFO_TOP_PAD, box_h = INFO_LINE_H;
  int iy = y - INFO_TOP_PAD + (INFO_LINE_H - ICON_W) / 2 - ICON_V_ADJUST;
#if HAS_LARGE
  if (large) { top_pad = LG_PAD; box_h = LG_BOX_H; iy = y + 1 + (LG_CAP - 16) / 2; }   // icon centred on the caps
#endif
  if (show_icon) {
    graphics_context_set_fill_color(ctx, info_fg);
    if (line->is_debug_sq)      graphics_fill_rect(ctx, GRect(icon_x, iy, ICW, ICW), 0, GCornerNone);
    else if (line->is_battery)  icon_battery(ctx, icon_x, iy, info_fg, line->icon_extra, icon_large);
    else if (line->is_weather)  icon_weather(ctx, icon_x, iy, info_fg, line->icon_extra, icon_large);
    else                        line->icon_fn(ctx, icon_x, iy, info_fg, icon_large);
  }
  graphics_context_set_text_color(ctx, info_fg);
  // A few px of slack on the right so the last glyph is never clipped by its own box.
  graphics_draw_text(ctx, pick, font, GRect(text_x, y - top_pad, pick_w + 4, box_h),
                     GTextOverflowModeFill, GTextAlignmentLeft, NULL);
}

// ============================================================
// INFO LINE TEXT: FORMS
// ============================================================
// FormBuf collects the forms of one line into InfoLine.text. Forms go in longest first; a form
// identical to the one before it, or one that would overflow the buffer, is skipped.
// steady is the 1-based number of a form that must fit its box on every date, not just today's (see draw_info_line).
typedef struct { char *buf; int cap; int used; int n; int steady; } FormBuf;

static void prv_form_add(FormBuf *fb, const char *text) {
  if (fb->n >= INFO_FORMS_MAX) return;
  int len = (int)strlen(text);
  if (len == 0 || fb->used + len + 1 > fb->cap) return;
  if (fb->n > 0) {
    // the previous form starts after the previous terminator
    const char *prev = fb->buf + fb->used - 1;
    while (prev > fb->buf && prev[-1] != '\0') prev--;
    if (strcmp(prev, text) == 0) return;
  }
  memcpy(fb->buf + fb->used, text, len + 1);
  fb->used += len + 1;
  fb->n++;
}
// FORM(fb, "%d cal", n): format one form and add it.
#define FORM(fb, ...) do { char f_[INFO_LINE_BUF]; snprintf(f_, sizeof(f_), __VA_ARGS__); \
                           prv_form_add((fb), f_); } while (0)

#if defined(PBL_HEALTH)
static void prv_fmt_dist(char *buf, int len) {
  if (s_distance_m < 0) { snprintf(buf, len, s_cfg_dist_mi ? "--mi" : "--km"); return; }   // no data
  if (s_cfg_dist_mi) { int mx=(s_distance_m*10)/1609; snprintf(buf,len,"%d.%dmi",mx/10,mx%10); }
  else               { int kx=(s_distance_m*10)/1000; snprintf(buf,len,"%d.%dkm",kx/10,kx%10); }
}
// 12345 -> "12,345"; no data (-1) -> "--"
static void prv_fmt_steps(char *buf, int len, int steps) {
  if (steps < 0) snprintf(buf, len, "--");
  else if (steps>=1000) snprintf(buf,len,"%d,%03d",steps/1000,steps%1000);
  else snprintf(buf,len,"%d",steps);
}
// Compact count for the shortest forms: 950 -> "950", 4210 -> "4.2k", 12345 -> "12k".
static void prv_fmt_k(char *buf, int len, int n) {
  if (n < 1000)       snprintf(buf, len, "%d", n);
  else if (n < 10000) snprintf(buf, len, "%d.%dk", n / 1000, (n % 1000) / 100);
  else                snprintf(buf, len, "%dk", n / 1000);
}
#endif

// Minutes after midnight -> "6:42am", or "6:42a" when short. Follows the watch's own 12/24h setting, like the big
// digits do: on a 24h watch it is "06:42" (and short_ampm changes nothing). Before 2026-12-07 sun times were 12h
// even on a 24h watch.
static void prv_fmt_time_min(char *buf, int len, int m, bool short_ampm) {
  if (m<0) { snprintf(buf,len,"--"); return; }
  if (clock_is_24h_style()) { snprintf(buf, len, "%02d:%02d", (m / 60) % 24, m % 60); return; }
  int h=(m/60)%12; if(!h)h=12;
  const char *ap = (m < 720) ? (short_ampm ? "a" : "am") : (short_ampm ? "p" : "pm");
  snprintf(buf,len,"%d:%02d%s",h,m%60,ap);
}

// The sun times for the day that contains `now`: that day's sunrise and sunset, and the sunrise after its sunset.
// When the phone hasn't sent a newer set (no connection overnight, for example), the last one is rolled forward a
// day at a time; sunrise moves only a minute or two a day. False when no usable set is known (sunset must come
// after sunrise) or the phone last sent one more than SOLAR_MAX_AGE ago.
static bool prv_solar_window(time_t now, time_t *rise, time_t *set, time_t *next_rise) {
  if (s_sunrise_ts <= 0 || s_sunset_ts <= s_sunrise_ts) return false;
  if (s_solar_rx_ts > 0 && now - s_solar_rx_ts > SOLAR_MAX_AGE) return false;
  time_t r = s_sunrise_ts, s = s_sunset_ts;
  time_t nr = (s_sunrise_tom_ts > s) ? s_sunrise_tom_ts : r + 86400;
  // Local midnight that started today. Any set whose sunrise is before it belongs to an earlier day.
  struct tm *lt = localtime(&now);
  if (!lt) return false;
  time_t today = now - (lt->tm_hour * 3600 + lt->tm_min * 60 + lt->tm_sec);
  for (int i = 0; r < today && i < 8; i++) {   // at most a few days, by SOLAR_MAX_AGE
    time_t day_len = s - r;
    r  = nr;
    s  = nr + day_len;
    nr = nr + 86400;
  }
  *rise = r; *set = s; *next_rise = nr;
  return true;
}

// A Unix time as minutes after local midnight, for the clock-time forms.
static int prv_min_of_day(time_t ts) {
  struct tm *lt = localtime(&ts);
  return lt ? lt->tm_hour * 60 + lt->tm_min : -1;
}

// Today's sunrise and sunset as minutes after midnight; false when sun times are unknown or too old.
static bool prv_sun_minutes(int *rise_min, int *set_min) {
  time_t r, s, nr;
  if (!prv_solar_window(time(NULL), &r, &s, &nr)) return false;
  *rise_min = prv_min_of_day(r);
  *set_min  = prv_min_of_day(s);
  return *rise_min >= 0 && *set_min >= 0;
}

// Minutes until the next sunset (by day) or sunrise (by night); false when sun times are unknown.
static bool prv_light_left(int *rem, bool *is_day) {
  time_t now = time(NULL), r, s, nr;
  if (!prv_solar_window(now, &r, &s, &nr)) return false;
  time_t next;
  if (now < r)      { next = r;  *is_day = false; }   // before today's sunrise
  else if (now < s) { next = s;  *is_day = true;  }   // daytime
  else              { next = nr; *is_day = false; }   // after sunset: tomorrow's sunrise
  *rem = (int)((next - now) / 60);
  return *rem >= 0;
}

#ifdef QA_SETUP
// QA fixtures give sun times as minutes after midnight (-1 = unknown); store them as today's times.
static void prv_qa_solar(int rise_min, int set_min, int rise_tom_min) {
  time_t now = time(NULL);
  struct tm *lt = localtime(&now);
  time_t today = now - (lt->tm_hour * 3600 + lt->tm_min * 60 + lt->tm_sec);
  s_sunrise_ts     = (rise_min >= 0)     ? today + rise_min * 60             : 0;
  s_sunset_ts      = (set_min >= 0)      ? today + set_min * 60              : 0;
  s_sunrise_tom_ts = (rise_tom_min >= 0) ? today + 86400 + rise_tom_min * 60 : 0;
  s_solar_rx_ts    = 0;   // fixtures never age out
}
#endif

// WMO weather code -> a short word (Radium 2 uses the same table).
// The codes are grouped, not continuous, so each group is named on its own: 80-82 are rain SHOWERS and 85-86 snow
// showers, not storms; only 95-99 are thunderstorms. Codes outside these groups show no word.
static const char *prv_weather_word(int code) {
  if (code == 0)                return "clear";
  if (code == 1 || code == 2)   return "partly cloudy";
  if (code == 3)                return "cloudy";           // overcast
  if (code == 45 || code == 48) return "foggy";
  if (code >= 51 && code <= 67) return "rainy";            // drizzle, rain, freezing rain
  if (code >= 71 && code <= 77) return "snowy";            // snow, snow grains
  if (code >= 80 && code <= 82) return "rainy";            // rain showers
  if (code >= 85 && code <= 86) return "snowy";            // snow showers
  if (code >= 95 && code <= 99) return "stormy";           // thunderstorm, with or without hail
  return NULL;
}

// Date text comes in two styles, like Radium's. Long forms spell the names out in
// title case with the plain day number ("Wednesday, September 30", "Wednesday, Sep 30",
// the month shortened first). Short forms are all caps with a two-digit day
// ("WED SEP 30", "WED 08", "DEC 08"), the same as Radium's. The title-case "Sep" is
// printed as the first three letters of the long name ("%.3s"), so it needs no table.
static const char *s_day_names[]        = {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
static const char *s_day_short[]        = {"SUN","MON","TUE","WED","THU","FRI","SAT"};
static const char *s_month_names[]      = {"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"};
static const char *s_month_names_long[] = {"January","February","March","April","May","June",
                                           "July","August","September","October","November","December"};

// The widest "SUN AUG 14" in the info font: the widest day name plus the widest " AUG 28" (the digits are all the
// same width). Glyph advances simply add up (no kerning), so 19 measurements cover all 84 day and month pairs.
// Measured 2026-12-15: 85 px in Gothic 18 bold ("MON MAY 28"), 92 px in Gothic 24 bold ("MON MAR 28").
// The font never changes on a watch, so this is worked out once.
static int prv_date_worst_w(GFont font) {
  static int s_worst = 0;
#if HAS_LARGE
  static GFont s_worst_font = NULL;   // small and large lines measure in different fonts
  if (s_worst && s_worst_font == font) return s_worst;
  s_worst_font = font;
#else
  if (s_worst) return s_worst;
#endif
  int day = 0, mon = 0;
  for (int d = 0; d < 7; d++) { int w = prv_text_w(s_day_short[d], font); if (w > day) day = w; }
  for (int m = 0; m < 12; m++) {
    char buf[10];
    snprintf(buf, sizeof(buf), " %s 28", s_month_names[m]);
    int w = prv_text_w(buf, font);
    if (w > mon) mon = w;
  }
  s_worst = day + mon;
  return s_worst;
}

// Writes the forms of one option, longest first. Returns false to hide the line.
// Philosophy: hide > mislead. Never show zeros or stale defaults.
// The option list, names and forms are shared with Radium 2 (see docs/info-line-overflow-plan.md).
// Combos end with their first value alone, so a combo in a narrow box still shows something useful.
static bool prv_slot_forms(FormBuf *fb, SlotType slot, struct tm *t) {
  int tu = s_cfg_temp_f ? s_weather_temp_f : s_weather_temp_c;   // temperature in the chosen unit
  char u = s_cfg_temp_f ? 'F' : 'C';
  bool have_temp = s_weather_temp_f > -900;
  switch (slot) {
    case SLOT_EMPTY: return false;

    // ---- Time & date ----
    case SLOT_DAY:
      if (!t) return false;
      FORM(fb, "%s", s_day_names[t->tm_wday]);
      FORM(fb, "%s", s_day_short[t->tm_wday]);
      break;

    case SLOT_DATE:
      if (!t) return false;
      FORM(fb, "%s %d", s_month_names_long[t->tm_mon], t->tm_mday);
      FORM(fb, "%s %02d", s_month_names[t->tm_mon], t->tm_mday);
      break;

    case SLOT_DAY_DATE:
      if (!t) return false;
      FORM(fb, "%s, %s %d", s_day_names[t->tm_wday], s_month_names_long[t->tm_mon], t->tm_mday);
      FORM(fb, "%s, %.3s %d", s_day_names[t->tm_wday], s_month_names_long[t->tm_mon], t->tm_mday);  // "Wednesday, Sep 30"
      fb->steady = fb->n + 1;   // "SUN AUG 14" only where every date fits; elsewhere always "SUN 14"
      FORM(fb, "%s %s %02d", s_day_short[t->tm_wday], s_month_names[t->tm_mon], t->tm_mday);
      FORM(fb, "%s %02d",    s_day_short[t->tm_wday], t->tm_mday);
      break;

#if !defined(PBL_PLATFORM_APLITE)   // aplite is out of memory for it; its settings page doesn't offer it
    case SLOT_DAY_DATE_TEMP:  // day & date · temperature; the day & date alone without a reading
      if (!t) return false;
      if (have_temp) {
        FORM(fb, "%s %s %02d" DOT "%d %c", s_day_short[t->tm_wday], s_month_names[t->tm_mon], t->tm_mday, tu, u);
        FORM(fb, "%s %02d" DOT "%d %c",    s_day_short[t->tm_wday], t->tm_mday, tu, u);
      }
      fb->steady = fb->n + 1;   // as in SLOT_DAY_DATE
      FORM(fb, "%s %s %02d", s_day_short[t->tm_wday], s_month_names[t->tm_mon], t->tm_mday);
      FORM(fb, "%s %02d",    s_day_short[t->tm_wday], t->tm_mday);
      break;
#endif

    // ---- Weather & air ----
    case SLOT_TEMP:
      if (!have_temp) return false;
      FORM(fb, "%d %c", tu, u);
      break;

    case SLOT_WEATHER: {
      if (!have_temp) return false;
      const char *desc = prv_weather_word(s_weather_code);
      if (desc) FORM(fb, "%d %c, %s", tu, u, desc);
      FORM(fb, "%d %c", tu, u);
      break; }

    case SLOT_UV:
      if (s_uv_index < 0) return false;
      FORM(fb, "UV index %d", s_uv_index);
      FORM(fb, "UV %d", s_uv_index);
      break;

    case SLOT_AQI:
      // US EPA scale: 0-50 good, 51-100 moderate, 101-150 unhealthy for sensitive groups, 151+ unhealthy
      if (s_aqi < 0) return false;
      FORM(fb, "AQI %d", s_aqi);
      break;

    // ---- Sun & light ----
    case SLOT_SUNRISE:
    case SLOT_SUNSET: {
      int rise_m, set_m;
      if (!prv_sun_minutes(&rise_m, &set_m)) return false;
      int m = (slot == SLOT_SUNRISE) ? rise_m : set_m;
      char a[12], b[12];
      prv_fmt_time_min(a, sizeof(a), m, false);
      prv_fmt_time_min(b, sizeof(b), m, true);
      FORM(fb, "%s", a); FORM(fb, "%s", b);
      break; }

    case SLOT_DAYLIGHT: {   // day length
      time_t r, s, nr;
      if (!prv_solar_window(time(NULL), &r, &s, &nr)) return false;
      int mins = (int)((s - r) / 60);
      FORM(fb, "%dh %02dm daylight", mins / 60, mins % 60);   // says which of the two sun durations
      FORM(fb, "%dh %02dm", mins / 60, mins % 60);
      FORM(fb, "%dh%02dm",  mins / 60, mins % 60);
      break; }

    case SLOT_LIGHT_REM: {  // time to sunset by day, to sunrise by night (the icon shows which)
      int rem; bool is_day;
      if (!prv_light_left(&rem, &is_day)) return false;
      FORM(fb, is_day ? "%dh %02dm daylight left" : "%dh %02dm til sunrise", rem / 60, rem % 60);
      FORM(fb, "%dh %02dm left", rem / 60, rem % 60);
      FORM(fb, "%dh %02dm",      rem / 60, rem % 60);
      FORM(fb, "%dh%02dm",       rem / 60, rem % 60);
      break; }

    // ---- Device ----
    case SLOT_BATTERY:
      FORM(fb, s_charging ? "%d%% +" : "%d%%", s_battery_pct);
      break;

    case SLOT_BLUETOOTH:
      if (s_bt_connected) return false;   // only worth a line when the phone is lost
      FORM(fb, "no bt");
      break;

    case SLOT_BAT_BT:
      if (!s_bt_connected) FORM(fb, s_charging ? "%d%% +" DOT "no bt" : "%d%%" DOT "no bt", s_battery_pct);
      FORM(fb, s_charging ? "%d%% +" : "%d%%", s_battery_pct);
      break;

    // ---- Combos without health data ----
    case SLOT_SUN_TIMES: {
      int rise_m, set_m;
      if (!prv_sun_minutes(&rise_m, &set_m)) return false;
      char r1[12], s1[12], r2[12], s2[12];
      prv_fmt_time_min(r1, sizeof(r1), rise_m, false);
      prv_fmt_time_min(s1, sizeof(s1), set_m,  false);
      prv_fmt_time_min(r2, sizeof(r2), rise_m, true);
      prv_fmt_time_min(s2, sizeof(s2), set_m,  true);
      FORM(fb, "%s" DOT "%s", r1, s1);
      FORM(fb, "%s" DOT "%s", r2, s2);
      FORM(fb, "%s", r2);
      break; }

    case SLOT_UV_LIGHT: {
      if (s_uv_index < 0) return false;
      int rem; bool is_day;
      if (prv_light_left(&rem, &is_day)) {
        FORM(fb, "UV %d" DOT "%dh %02dm %s", s_uv_index, rem / 60, rem % 60, is_day ? "light" : "dark");
        FORM(fb, "UV %d" DOT "%dh%02dm",     s_uv_index, rem / 60, rem % 60);
      }
      FORM(fb, "UV %d", s_uv_index);
      break; }

    case SLOT_WEATHER_UV:   // temp · UV
      if (!have_temp) return false;
      if (s_uv_index >= 0) FORM(fb, "%d %c" DOT "UV %d", tu, u, s_uv_index);
      FORM(fb, "%d %c", tu, u);
      break;

    case SLOT_TEMP_UV_AQI:  // degrades gracefully when UV or AQI is missing
      if (!have_temp) return false;
      if (s_uv_index >= 0 && s_aqi >= 0) {
        FORM(fb, "%d %c" DOT "UV %d" DOT "AQI %d", tu, u, s_uv_index, s_aqi);
        FORM(fb, "%d" DOT "UV %d" DOT "AQI %d",    tu,    s_uv_index, s_aqi);
      }
      if (s_uv_index >= 0) FORM(fb, "%d %c" DOT "UV %d",  tu, u, s_uv_index);
      else if (s_aqi >= 0) FORM(fb, "%d %c" DOT "AQI %d", tu, u, s_aqi);
      FORM(fb, "%d %c", tu, u);
      break;

#if defined(PBL_HEALTH)
    // ---- Activity ----
    case SLOT_STEPS: {
      char sb[16]; prv_fmt_steps(sb, sizeof(sb), s_steps);
      FORM(fb, "%s steps", sb);
      FORM(fb, "%s", sb);
      break; }

    case SLOT_DISTANCE: {
      char db[16]; prv_fmt_dist(db, sizeof(db));
      FORM(fb, "%s", db);
      break; }

    case SLOT_EXP_STEPS: {  // typical by now: same-weekday average up to this time of day
      if (s_steps_expected <= 0) return false;
      char eb[16], ek[12];
      prv_fmt_steps(eb, sizeof(eb), s_steps_expected); prv_fmt_k(ek, sizeof(ek), s_steps_expected);
      FORM(fb, "typical %s", eb);
      FORM(fb, "typ %s", eb);
      FORM(fb, "typ %s", ek);
      break; }

    case SLOT_TYPICAL_DAY: {  // typical day: same-weekday average full-day total
      if (s_steps_typical_day <= 0) return false;
      char gb[16], gk[12];
      prv_fmt_steps(gb, sizeof(gb), s_steps_typical_day); prv_fmt_k(gk, sizeof(gk), s_steps_typical_day);
      FORM(fb, "typical %s steps", gb);
      FORM(fb, "day %s", gb);
      FORM(fb, "day %s", gk);
      break; }

    case SLOT_PACE: {       // steps so far as a % of typical by now (hidden until there is a pace; see prv_pace_pct)
      int pct = prv_pace_pct();
      if (pct < 0) return false;
      FORM(fb, "%d%%", pct);
      break; }

    case SLOT_CALORIES:     // active calories
      if (s_calories < 0) { FORM(fb, "-- cal"); FORM(fb, "--"); break; }   // no data
      FORM(fb, "%d cal", s_calories);
      FORM(fb, "%d", s_calories);
      break;

    case SLOT_CALORIES_TOT: { // active + resting (resting is usually 4-5x active)
      if (s_calories < 0 || s_calories_resting < 0) return false;   // half a total would mislead
      int total = s_calories + s_calories_resting;
      if (total <= 0) return false;
      FORM(fb, "%d cal", total);
      FORM(fb, "%d", total);
      break; }

    // ---- Body ----
    case SLOT_HEART:
      if (!s_has_hr && !s_heart_rate_valid) return false;   // no sensor on this watch
      if (s_heart_rate_valid || s_heart_rate > 0) {
        FORM(fb, "%d bpm", s_heart_rate); FORM(fb, "%d", s_heart_rate);
      } else {
        FORM(fb, "-- bpm"); FORM(fb, "--");
      }
      break;

    case SLOT_SLEEP: {      // sleep since 6pm yesterday
      if (s_sleep_seconds <= 0) return false;
      int sh = s_sleep_seconds / 3600, sm = (s_sleep_seconds % 3600) / 60;
      FORM(fb, "%dh %02dm sleep", sh, sm);
      FORM(fb, "%dh %02dm", sh, sm);
      FORM(fb, "%dh%02dm",  sh, sm);
      break; }

    // ---- Activity combos ----
    case SLOT_STEPS_DIST: {
      char sb[16], db[16]; prv_fmt_steps(sb, sizeof(sb), s_steps); prv_fmt_dist(db, sizeof(db));
      if (s_distance_m > 0) {
        FORM(fb, "%s steps" DOT "%s", sb, db);
        FORM(fb, "%s" DOT "%s", sb, db);
      }
      FORM(fb, "%s steps", sb);
      FORM(fb, "%s", sb);
      break; }

    case SLOT_STEPS_PACE: { // steps · pace %; the steps alone until there is a pace
      char sb[16]; prv_fmt_steps(sb, sizeof(sb), s_steps);
      int pct = prv_pace_pct();
      if (pct >= 0) {
        FORM(fb, "%s steps" DOT "%d%%", sb, pct);
        FORM(fb, "%s" DOT "%d%%", sb, pct);
      }
      FORM(fb, "%s", sb);
      break; }

    case SLOT_STEPS_EXP: {  // steps · typical by now
      char sb[16]; prv_fmt_steps(sb, sizeof(sb), s_steps);
      if (s_steps_expected > 0) {
        char eb[16], ek[12];
        prv_fmt_steps(eb, sizeof(eb), s_steps_expected); prv_fmt_k(ek, sizeof(ek), s_steps_expected);
        FORM(fb, "%s steps" DOT "typ %s", sb, eb);
        FORM(fb, "%s" DOT "typ %s", sb, eb);
        FORM(fb, "%s" DOT "typ %s", sb, ek);
      }
      FORM(fb, "%s", sb);
      break; }

    case SLOT_EXP_PACE: {   // typical by now · pace %
      if (s_steps_expected <= 0) return false;
      char eb[16], ek[12];
      prv_fmt_steps(eb, sizeof(eb), s_steps_expected); prv_fmt_k(ek, sizeof(ek), s_steps_expected);
      int pct = prv_pace_pct();
      if (pct >= 0) {   // no pace yet: the typical count alone
        FORM(fb, "typ %s" DOT "%d%%", eb, pct);
        FORM(fb, "typ %s" DOT "%d%%", ek, pct);
        FORM(fb, "%d%%", pct);
      } else {
        FORM(fb, "typ %s", eb);
        FORM(fb, "typ %s", ek);
      }
      break; }

    case SLOT_CAL_HEART:    // active calories · heart rate
      if (s_calories < 0) {   // no calorie data: the heart rate alone, or "--" if there is none either
        if (s_heart_rate > 0) { FORM(fb, "%d bpm", s_heart_rate); FORM(fb, "%d", s_heart_rate); }
        else { FORM(fb, "-- cal"); FORM(fb, "--"); }
        break;
      }
      if (s_heart_rate > 0) {
        FORM(fb, "%d cal" DOT "%d bpm", s_calories, s_heart_rate);
        FORM(fb, "%d" DOT "%d bpm",     s_calories, s_heart_rate);
      }
      FORM(fb, "%d cal", s_calories);
      break;

    case SLOT_CAL_SPLIT: {  // active · resting calories
      if (s_calories < 0 || s_calories_resting < 0) return false;   // half a split would mislead
      int total = s_calories + s_calories_resting;
      if (total <= 0) return false;
      if (s_calories_resting > 0) {
        FORM(fb, "%d active" DOT "%d resting", s_calories, s_calories_resting);
        FORM(fb, "%d + %d cal", s_calories, s_calories_resting);
      }
      FORM(fb, "%d cal", total);
      break; }
#endif

    case SLOT_DEBUG:        // developer layout check; not offered in the release pickers
      FORM(fb, "[ Tallboy Debug Text ]");
      FORM(fb, "[ Debug ]");
      break;

    default: return false;   // includes the health options on platforms without health
  }
  return fb->n > 0;
}

// Moon: a filled disc with an offset disc in the background color cut out of it, leaving a
// crescent. Used for sleep and for "light left" between sunset and sunrise.
static void icon_moon(GContext *ctx, int ox, int oy, GColor col, bool large) {
  int sz = large ? 16 : 12;
  int r  = sz / 2 - 1;
  GPoint c = GPoint(ox + sz / 2, oy + sz / 2);
  graphics_context_set_fill_color(ctx, col);
  graphics_fill_circle(ctx, c, r);
  graphics_context_set_fill_color(ctx, s_bg);
  graphics_fill_circle(ctx, GPoint(c.x + r / 2 + 1, c.y - r / 2), r - 1);
}

static IconFn prv_slot_icon(SlotType slot, bool *is_battery, bool *is_weather, bool *is_debug_sq, int *extra) {
  *is_battery=false; *is_weather=false; *is_debug_sq=false; *extra=0;
  switch(slot) {
    case SLOT_STEPS: case SLOT_DISTANCE: case SLOT_EXP_STEPS: case SLOT_STEPS_PACE:
    case SLOT_STEPS_EXP: case SLOT_EXP_PACE: case SLOT_TYPICAL_DAY: case SLOT_STEPS_DIST:
      return icon_steps;   // a combo takes the icon of its first value
#if defined(PBL_HEALTH)
    case SLOT_PACE: return icon_pace;
    case SLOT_CALORIES: case SLOT_CALORIES_TOT: case SLOT_CAL_SPLIT: return icon_calories;
    case SLOT_HEART: case SLOT_CAL_HEART: return icon_heart;
#endif
    case SLOT_SUNRISE: case SLOT_SUNSET: case SLOT_DAYLIGHT: case SLOT_SUN_TIMES: return icon_sun;
    case SLOT_LIGHT_REM: { int rem; bool day = true; prv_light_left(&rem, &day); return day ? icon_sun : icon_moon; }
    case SLOT_SLEEP: return icon_moon;
    case SLOT_BATTERY: case SLOT_BAT_BT: *is_battery=true; *extra=s_battery_pct; return NULL;
    case SLOT_BLUETOOTH: return icon_bt;
    case SLOT_TEMP: case SLOT_WEATHER:
    case SLOT_UV: case SLOT_UV_LIGHT: case SLOT_WEATHER_UV: case SLOT_TEMP_UV_AQI:
      *is_weather=true; *extra=s_weather_code; return NULL;
    case SLOT_AQI: return icon_haze;
    case SLOT_DEBUG: *is_debug_sq=true; return NULL;
    default: return NULL;
  }
}

#if HAS_LARGE || HAS_EXTRA
// Combos (two or three values on one line) never go on a large line: "Combos or anything that doesn't fit can be
// dropped for large. Large should be short & simple" (Sterling, 2026-12-24). Nor are they ever an extra.
static bool prv_slot_is_combo(int slot) {
  switch (slot) {
    case SLOT_SUN_TIMES: case SLOT_STEPS_EXP: case SLOT_EXP_PACE: case SLOT_BAT_BT: case SLOT_UV_LIGHT:
    case SLOT_WEATHER_UV: case SLOT_TEMP_UV_AQI: case SLOT_STEPS_DIST: case SLOT_CAL_HEART: case SLOT_CAL_SPLIT:
    case SLOT_DAY_DATE_TEMP: case SLOT_STEPS_PACE: return true;
    default: return false;
  }
}
#endif

// Fills up to max lines from the configured slots, skipping empty and hidden ones. cols holds each slot's custom
// color (NULL on black & white watches); a line keeps its slot's color even when it moves up into a gap.
// xslots holds each slot's extra (see "Main plus extra"), or is NULL where lines take no extra (the stacked column,
// a large line, Classic). An extra that is a combo, or the main value itself, is ignored.
static int build_lines(InfoLine *lines, int max, int *slots, const uint8_t *cols, int n_slots, struct tm *t,
                       const uint8_t *xslots) {
  int count = 0;
  for (int i = 0; i < n_slots && count < max; i++) {
    SlotType slot = (SlotType)slots[i];
    if (slot == SLOT_EMPTY) continue;
    InfoLine *line = &lines[count];
    FormBuf fb = { line->text, sizeof(line->text), 0, 0, 0 };
    if (!prv_slot_forms(&fb, slot, t)) continue;
    line->n_forms = (uint8_t)fb.n;
    line->steady_form = (uint8_t)fb.steady;
#if HAS_EXTRA
    line->n_xforms = 0;
    SlotType xslot = xslots ? (SlotType)xslots[i] : SLOT_EMPTY;
    if (xslot != SLOT_EMPTY && xslot != slot && !prv_slot_is_combo(xslot)) {
      FormBuf xf = { line->xtext, sizeof(line->xtext), 0, 0, 0 };
      if (prv_slot_forms(&xf, xslot, t)) line->n_xforms = (uint8_t)xf.n;
    }
#else
    (void)xslots;
#endif
    bool ib, iw, id; int ie;
    line->icon_fn    = prv_slot_icon(slot, &ib, &iw, &id, &ie);
    line->is_battery = ib; line->is_weather = iw; line->is_debug_sq = id; line->icon_extra = ie;
    line->has_icon   = (line->icon_fn != NULL || ib || iw);
#if defined(PBL_COLOR)
    // Custom colors: the slot's own color. Pace colors: the one foreground that reads on the pace background.
    line->color = (s_cfg_color_mode == COLOR_MODE_STATIC && cols) ? prv_color_from_idx(cols[i]) : s_fg;
#else
    (void)cols;
#endif
    count++;
  }
  return count;
}

// Large wide lines, per side (0 above the digits, 1 below): whether the side draws its one large line, how many
// lines it can draw, and the height its block takes.
// A large line's block also holds LG_MARGIN above and below the line, so the line has a full UNIT to the screen
// edge and to the digits where small lines have HALF_UNIT (Sterling, 2026-12-24: "the large text needs more
// margin. Maybe a unit? A large line should take less than two lines"). With it a large block is 29 px on the
// 144 px watches (two small lines: 31) and 28 px on the Time 2 and Round 2 (two small lines: 40).
#define LG_MARGIN HALF_UNIT
static bool prv_wide_large(int side) { return HAS_LARGE && (s_cfg_wide_large & (1 << side)); }
static int  prv_wide_glyph_h(int side) {
#if HAS_LARGE
  if (prv_wide_large(side)) return LG_GLYPH_H;
#endif
  return INFO_GLYPH_H;
}
// How far a side's first line sits below the top of its block (LG_MARGIN for a large line).
static int  prv_wide_line_off(int side) { return prv_wide_large(side) ? LG_MARGIN : 0; }
static int  prv_wide_block_h(int side, int n) {
  return n <= 0 ? 0 : prv_wide_glyph_h(side) + (n - 1) * INFO_LINE_STEP_WIDE + 2 * prv_wide_line_off(side);
}

// ------------------------------------------------------------
// Rect wide mode: fitting the digits between the info blocks
// ------------------------------------------------------------
// Wide mode stacks up to three info lines above the digits and three below. At full screen the
// digits simply take whatever height is left between the two blocks. That is normally more than
// H_MIN, but three lines above and three below on a 168 px screen leave only about 9 UNITs, and
// the digits then shrink to fit rather than reach into the info lines (v3.73; before that they
// stayed at H_MIN and touched the third line above).
//
// Quick View (the timeline peek) takes away the bottom of the screen, and with several lines the
// old rule squeezed the digits to H_MIN and then drew them over the info lines. The Quick View
// rule here is "cover, then squish":
//   1. The bottom block stays exactly where it sits at full screen. The peek slides over it, and
//      any line the peek has started to cover is not drawn, so nothing is left half-hidden.
//   2. The digits keep their full-screen size until the peek reaches them. From then on their
//      bottom edge follows the peek and they squish, down to the height stacked digits take under
//      Quick View (a little below H_MIN on most screens).
//   3. Past that floor, up to one UNIT of the digit tops and bottoms is cropped away; the rounded
//      ends and the shadow absorb that much without a numeral losing its shape.
//   4. Only then does the top block give way, one line at a time, innermost first, so the first
//      line (usually the date) is the last to go.
// The top block never moves. Nothing here runs at full screen: the full-screen layout is unchanged.
// Round wide mode follows the same "cover, then squish the digit bottoms" idea in its own branch.

static int prv_compute_stacked_h(int ub_h);

// Extra room between a side's small lines and the digits, on top of the usual HALF_UNIT. It only widens the gap
// next to the digits; the lines keep their own spacing (Sterling, 2026-12-24: "a bit more margin around small
// info lines… but not necessity more between them, just them and time"). A large side gets none: its block
// already carries LG_MARGIN at each end. An empty side gets none either, so the digits still reach the edge.
#define WIDE_SMALL_GAP  HALF_UNIT
static int prv_wide_small_gap(int side, int n) {
  return (n > 0 && !prv_wide_large(side)) ? WIDE_SMALL_GAP : 0;
}
// Space the top block takes, from the top of the view to the top of the digit zone.
static int prv_wide_top_res(int an) {
  return HALF_UNIT + prv_wide_block_h(0, an) + HALF_UNIT + prv_wide_small_gap(0, an);
}
// Space the bottom block takes, from the bottom of the digit zone to the bottom of the view.
static int prv_wide_bot_res(int bn) {
  return HALF_UNIT + WIDE_BELOW_EXTRA + prv_wide_small_gap(1, bn) + prv_wide_block_h(1, bn) + HALF_UNIT;
}

// How many bottom-block lines (counted from the top of the block) are still fully above the peek.
// The block is placed where it sits at full screen, so ub_h (the top of the peek) is all we need.
static int prv_wide_visible_below(int ub_h, int bn) {
  if (!QUICK_LOOK_ACTIVE(ub_h)) return bn;
  int top = SCREEN_H - HALF_UNIT - prv_wide_block_h(1, bn);
  int k = 0;
  while (k < bn && top + prv_wide_line_off(1) + k * INFO_LINE_STEP_WIDE + prv_wide_glyph_h(1) <= ub_h) k++;
  return k;
}

// y (relative to the view top) of the digit zone's bottom edge.
// Full screen: just above the bottom block. Quick View: just above the bottom block while any of
// it is still showing, otherwise just above the peek; whichever is higher.
static int prv_wide_zone_bot(int ub_h, int bn) {
  if (!QUICK_LOOK_ACTIVE(ub_h)) return ub_h - prv_wide_bot_res(bn);
  int peek_edge = ub_h - BOTTOM_MARGIN(ub_h);
  if (prv_wide_visible_below(ub_h, bn) == 0) return peek_edge;   // whole block is behind the peek
  int lines_edge = SCREEN_H - prv_wide_bot_res(bn);
  return lines_edge < peek_edge ? lines_edge : peek_edge;
}

// The smallest height wide-mode digits settle at. At full screen there is no floor beyond
// H_ABSOLUTE_MIN: the digits take the zone between the blocks, however short (see above). Under
// Quick View it is H_MIN, or the stacked-row height for the same view if that is smaller (kept
// even, like every digit height); below it the Quick View rule crops, then drops top lines.
static int prv_wide_floor(int ub_h) {
  if (!QUICK_LOOK_ACTIVE(ub_h)) return H_ABSOLUTE_MIN;
  int st = prv_compute_stacked_h(ub_h) & ~1;
  return st < H_MIN ? st : H_MIN;
}

// Result of fitting wide mode into the view: lines to draw above (an) and below (bn, before the
// peek hides any), and the digit height h. The zone between the blocks can be up to one UNIT
// shorter than h under Quick View; the draw code crops the digits to the zone.
typedef struct { int an, bn, h; } WideFit;

// an/bn come in as the number of lines that have something to show.
static WideFit prv_wide_fit(int ub_h, int an, int bn) {
  WideFit f = { an, bn, 0 };
  int floor_h = prv_wide_floor(ub_h);
  int zone_h  = prv_wide_zone_bot(ub_h, f.bn) - prv_wide_top_res(f.an);
  // Step 4 above: drop top lines (innermost first) while the crop would exceed one UNIT.
  while (QUICK_LOOK_ACTIVE(ub_h) && zone_h < floor_h - UNIT && f.an > 0) {
    f.an--;
    zone_h = prv_wide_zone_bot(ub_h, f.bn) - prv_wide_top_res(f.an);
  }
  f.h = (zone_h < floor_h ? floor_h : zone_h) & ~1;
  return f;
}

#if defined(PBL_ROUND)
// ------------------------------------------------------------
// Round geometry helpers (v3.67)
// Column bound = the max digit height a column can take inside the bezel (outer or inner pair).
// Stacked rows: the top row's top and the bottom row's bottom sit at the column's full-view bound;
// the other ends meet at the middle gap (UNIT total, HALF_UNIT each side of centre). Row heights are
// forced even (draw_digit_vec uses h/2 on both sides), so a column whose bound leaves an odd row
// height starts 1px inside its bound; the middle gap edges stay aligned across columns.
// ------------------------------------------------------------
static int prv_isqrt(int n) {
  if (n <= 0) return 0;
  int x = n, y = (x + 1) / 2;
  while (y < x) { x = y; y = (x + n / x) / 2; }
  return x;
}
// Half-width of the screen chord at the worse (farther from centre) of two y values.
static int prv_round_chord_half(int y0, int y1) {
  int R = SCREEN_W / 2, c = SCREEN_H / 2;
  int d0 = y0 - c; if (d0 < 0) d0 = -d0;
  int d1 = y1 - c; if (d1 < 0) d1 = -d1;
  int d = (d0 > d1) ? d0 : d1;
  return prv_isqrt(R * R - d * d);
}
// (Full-view column bounds: prv_round_full_col, beside the digit glyphs.)
// Stacked column bound (x is the stacked tens or ones column). The outer column is the one nearest
// the bezel: the hour tens slot for STACK_L, the minute ones slot for STACK_R (gabbro, v3.69), else
// SIDE_MARGIN / SCREEN_W - SIDE_MARGIN - STACK_SLOT_W (chalk, where these are the same slots).
static int prv_round_stack_bound(int slot_x) {
#if defined(PBL_PLATFORM_GABBRO)
  return (slot_x == SLOT_H_TENS || slot_x == SLOT_M_ONES) ? ROUND_STACK_OUTER_H : ROUND_STACK_INNER_H;
#else
  return (slot_x == SIDE_MARGIN || slot_x == SCREEN_W - SIDE_MARGIN - STACK_SLOT_W)
         ? ROUND_STACK_OUTER_H : ROUND_STACK_INNER_H;
#endif
}
// Round stacked layouts: the x and the height bound of digit d (see prv_round_full_col) between the
// stacked tens and ones columns. A lone hour digit (zero dropped) is centred over the minute pair,
// halfway between the two columns, so it gets the mean of their bounds.
static void prv_round_stack_col(int d, int tens_x, int ones_x, int *x, int *bound) {
  if (s_lz_drop && d == 1) {
    *x = ones_x - prv_lz_stack_shift();
    *bound = ((prv_round_stack_bound(tens_x) + prv_round_stack_bound(ones_x)) / 2) & ~1;
    return;
  }
  *x = (d & 1) ? ones_x : tens_x;
  *bound = prv_round_stack_bound(*x);
}
static int prv_round_row_h(int bound) { return (bound / 2 - HALF_UNIT) & ~1; }
static int prv_round_row_cy(int bound, bool top_row, int cy_mid) {
  int hr = prv_round_row_h(bound);
  return top_row ? (cy_mid - HALF_UNIT - hr / 2) : (cy_mid + HALF_UNIT + hr / 2);
}
// Height of a wide-mode digit zone on round, from line counts (info blocks inset to fit the chord).
static int prv_round_wide_h(int ub_h, int an, int bn);
#endif
#if defined(PBL_ROUND)
// Round 2: a large line sits where the circle is just wide enough for the widest day & date (Leco 26 "WED MAY 28",
// 158 px) with LG_ROUND_EDGE px to spare at each end of its capitals (Sterling, 2026-12-24: "the one line needs
// to be moved up/down so that the worst case day/date fits within 2px. Then that's essentially our character
// limit"). The top line's capitals start at row 29 (101 px above the center, where the 260 px circle is 163 px
// wide): the block starts 24 px down and the line LG_MARGIN below that. The bottom line mirrors it. A large line
// wider than this chord isn't drawn (prv_build_wide).
#define LG_ROUND_INSET 24
#define LG_ROUND_EDGE  2
static int prv_round_inset(int side) { return prv_wide_large(side) ? LG_ROUND_INSET : ROUND_INFO_INSET; }
#endif

// The width a wide line at row y may use. Rect: the screen less a pixel each side. Round: the bezel chord across the
// line, less a UNIT each end for a small line, or less LG_ROUND_EDGE across a large line's capitals.
#if HAS_LARGE || defined(PBL_ROUND)
static int prv_wide_col_w(int side, int y) {
#if defined(PBL_ROUND)
#if HAS_LARGE
  if (prv_wide_large(side)) return 2 * (prv_round_chord_half(y + 1, y + LG_CAP) - LG_ROUND_EDGE);
#endif
  return 2 * (prv_round_chord_half(y, y + prv_wide_glyph_h(side)) - UNIT);
#else
  (void)side; (void)y;
  return SCREEN_W - 2;
#endif
}
#endif

#if HAS_LARGE
// Leco large lines are written in capitals ("when using leco, all caps", Sterling 2026-12-17). Only a-z change;
// the degree sign and other UTF-8 bytes are left alone. The forms are rebuilt every frame, so this is safe.
static void prv_large_caps(InfoLine *line) {
#if LG_CAPS
  for (char *c = line->text; c < line->text + sizeof(line->text); c++) if (*c >= 'a' && *c <= 'z') *c -= 32;
#else
  (void)line;
#endif
}

// Whether some form of a large line fits col_w. A form that fits only without its icon is drawn without it, as
// draw_info_line does, so the text alone is measured.
static bool prv_large_fits(InfoLine *line, int col_w) {
  GFont font = fonts_get_system_font(LG_FONT_KEY);
  const char *form = line->text;
  for (int f = 0; f < line->n_forms; f++, form += strlen(form) + 1) {
    if (line->steady_form > 0 && f + 1 < line->steady_form) continue;   // a large day & date starts at its steady form
    if (prv_fit_w(line, f, prv_text_w(form, font), font) <= col_w + INFO_FIT_TOL) return true;
  }
  return false;
}
#endif

// How many lines a side's chosen slots ask for, before any data is known (prv_build_wide has the rules).
static int prv_wide_count(int side) {
  const int *slots = &s_cfg_wide[side * 3];
#if HAS_LARGE
  if (prv_wide_large(side)) return (slots[0] != SLOT_EMPTY && !prv_slot_is_combo(slots[0])) ? 1 : 0;
#endif
  int n = 0;
  for (int i = 0; i < 3 && n < WIDE_LINES; i++) if (slots[i] != SLOT_EMPTY) n++;
  return n;
}

// Builds one side's wide lines (0 above the digits, 1 below). A large side shows only its first slot (Above 1 or
// Below 1, the one row the settings page shows for it), and nothing when that slot is None, a combo or too wide for
// the line at row y (round; rect ignores y), so the digits take the room. Its other slots keep their values for
// Small but are never drawn: build 11 fell through to them, so None on a large top line showed the temperature
// (Sterling, 2026-12-24). Returns the number of lines.
static int prv_build_wide(int side, InfoLine *lines, int *slots, const uint8_t *cols, struct tm *t, int y) {
#if HAS_LARGE
  if (prv_wide_large(side)) {
    if (slots[0] == SLOT_EMPTY || prv_slot_is_combo(slots[0])) return 0;
    if (!build_lines(lines, 1, slots, cols, 1, t, NULL)) return 0;   // a large line takes no extra
    prv_large_caps(&lines[0]);
    return prv_large_fits(&lines[0], prv_wide_col_w(side, y)) ? 1 : 0;
  }
#else
  (void)y;
#endif
#if HAS_EXTRA
  return build_lines(lines, WIDE_LINES, slots, cols, 3, t, &s_cfg_wide_x[side * 3]);
#else
  return build_lines(lines, WIDE_LINES, slots, cols, 3, t, NULL);
#endif
}

#if defined(PBL_ROUND)
static int prv_round_wide_h(int ub_h, int an, int bn) {
  int top_res = (an > 0) ? prv_round_inset(0) + prv_wide_block_h(0, an) + HALF_UNIT + prv_wide_small_gap(0, an) : 0;
  int bot_res = (bn > 0) ? prv_round_inset(1) + prv_wide_block_h(1, bn) + HALF_UNIT + WIDE_BELOW_EXTRA
                           + prv_wide_small_gap(1, bn) : 0;
  int h = ub_h - top_res - bot_res;
  if (h > ROUND_INNER_H) h = ROUND_INNER_H;
  return h < H_MIN ? H_MIN : h;
}
#endif

// Bounds used for layout. Round watches ignore the Timeline peek here (wide / stacked / transitions use the
// full screen so nothing moves); only round full mode reacts to it, in draw_layer (v3.70).
static GRect prv_view_bounds(Layer *root) {
#if defined(PBL_ROUND)
  return layer_get_bounds(root);
#else
  return layer_get_unobstructed_bounds(root);
#endif
}

static int prv_compute_target_h(int ub_h, int layout) {
  // For wide layout, uses configured slot count as a conservative estimate.
  // draw_layer refines this live using actual rendered count (slots that hide due
  // to missing data collapse, giving digits more space automatically).
#if defined(PBL_ROUND)
  // On round, target height is the inner column max (inner pair fits the circle at dx=30).
  // Outer columns cap themselves independently in draw_digits_full_round().
  if (layout == LAYOUT_INFO) {
    return prv_round_wide_h(ub_h, prv_wide_count(0), prv_wide_count(1));
  }
  return ROUND_INNER_H;   // stacked layouts use prv_compute_stacked_h
#endif
  if (layout != LAYOUT_INFO) return ub_h - MARGIN_OUTER - BOTTOM_MARGIN(ub_h);
  return prv_wide_fit(ub_h, prv_wide_count(0), prv_wide_count(1)).h;
}

static int prv_compute_stacked_h(int ub_h) {
#if defined(PBL_ROUND)
  (void)ub_h;
  return prv_round_row_h(ROUND_STACK_INNER_H);   // tallest stacked row; outer-column rows are shorter
#endif
  int h = (ub_h - MARGIN_OUTER - BOTTOM_MARGIN(ub_h) - UNIT) / 2;
  return h < H_ABSOLUTE_MIN ? H_ABSOLUTE_MIN : h;
}

static void prv_update_targets(void) {
  Layer *root = window_get_root_layer(s_window);
  GRect ub = prv_view_bounds(root);
  s_target_h = prv_compute_target_h(ub.size.h, s_layout);
}

static void prv_stacked_geom(int layout, int *tens_x, int *ones_x,
                               int *col_x, int *col_w, GTextAlignment *align) {
  if (layout == LAYOUT_STACK_R) {
#if defined(PBL_PLATFORM_GABBRO)
    *tens_x = SLOT_M_TENS;
    *ones_x = SLOT_M_ONES;
#else
    *ones_x = SCREEN_W - SIDE_MARGIN - STACK_SLOT_W;
    *tens_x = *ones_x - STACK_SLOT_W;
#endif
    *col_x  = 1;
    *col_w  = *tens_x - UNIT - 1;
    *align  = GTextAlignmentRight;
  } else {
#if defined(PBL_PLATFORM_GABBRO)
    *tens_x = SLOT_H_TENS;
    *ones_x = SLOT_H_ONES;
#else
    *tens_x = SIDE_MARGIN;
    *ones_x = SIDE_MARGIN + STACK_SLOT_W;
#endif
    *col_x  = *ones_x + UNIT * 5 + UNIT;   // glyph right edge + 1.5U gap, whatever the pair pitch
    *col_w  = SCREEN_W - *col_x - 1;
    *align  = GTextAlignmentLeft;
  }
}

#if defined(PBL_ROUND)
// Round digit drawing for stacked layouts and the split/merge transitions (v3.67).
// Digits are indexed 0 h_tens, 1 h_ones, 2 m_tens, 3 m_ones; each column has its own height and centre.
static void prv_round_draw_digit4(GContext *ctx, const int *dv, const int *x, const int *h, const int *cy,
                                  int dx, int dy, GColor col_h, GColor col_m) {
  for (int d = 0; d < 4; d++) {
    graphics_context_set_fill_color(ctx, d < 2 ? col_h : col_m);
    draw_digit_vec(ctx, dv[d], x[d], cy[d], h[d], dx, dy);
  }
}

static void prv_round_stacked_draw(GContext *ctx, int layout, int cy_mid, int anim_h,
                                   const int *dv, int dx, int dy, GColor col_h, GColor col_m) {
  int tens_x, ones_x, cxf, cw; GTextAlignment al;
  prv_stacked_geom(layout, &tens_x, &ones_x, &cxf, &cw, &al);
  int x[4], h[4], cy[4];
  for (int d = 0; d < 4; d++) {
    bool top = (d < 2);
    int b;
    prv_round_stack_col(d, tens_x, ones_x, &x[d], &b);
    int hr = prv_round_row_h(b);
    // Same duration: every row moves in step with the tallest one (stacked only animates on a minute change)
    h[d]  = (anim_h > 0) ? prv_round_col_h(anim_h, hr, prv_round_row_h(ROUND_STACK_INNER_H)) : hr;
    cy[d] = prv_round_row_cy(b, top, cy_mid);
    // Fold toward the screen centre (both stacked layouts): the row's inner edge stays put, so the
    // centre drifts toward it as the row shrinks
    if (anim_h > 0) {
      int drift = (hr - h[d]) / 2;
      cy[d] += top ? drift : -drift;
    }
  }
  prv_round_draw_digit4(ctx, dv, x, h, cy, dx, dy, col_h, col_m);
}

// Split/merge transitions: vertical phases keep the full-view x and move each digit into its stacked
// row (height/centre computed for its own full-view column); horizontal phases then slide it to the
// stacked column and re-fit the height to that column. Everything is continuous at the phase edges.
static void prv_round_split_draw(GContext *ctx, Phase ph, int step, int tl, int cy_mid,
                                 const int *dv, int dx, int dy, GColor col_h, GColor col_m) {
  int tens_x, ones_x, cxf, cw; GTextAlignment al;
  prv_stacked_geom(tl, &tens_x, &ones_x, &cxf, &cw, &al);
  int x[4], h[4], cy[4];
  for (int d = 0; d < 4; d++) {
    bool top = (d < 2);
    // Each digit travels from its four-across place (fx, bound fb) to its stacked place (sx, sb);
    // both helpers already allow for a dropped leading zero.
    int fx, fb, sx, sb;
    prv_round_full_col(d, &fx, &fb);
    prv_round_stack_col(d, tens_x, ones_x, &sx, &sb);
    // Its row's height and centre at the end of the vertical phase (v_, still in its four-across column) and in
    // the stacked column (st_). (st_, not s_: s_ names the file's globals, and s_h is one.)
    int v_h  = prv_round_row_h(fb),  v_cy  = prv_round_row_cy(fb, top, cy_mid);
    int st_h = prv_round_row_h(sb),  st_cy = prv_round_row_cy(sb, top, cy_mid);
    switch (ph) {
      case PHASE_SPLIT_V:
        x[d] = fx; h[d] = prv_lerp_v(fb, v_h, step); cy[d] = prv_lerp_v(cy_mid, v_cy, step); break;
      case PHASE_MERGE_V:
        x[d] = fx; h[d] = prv_lerp_v(v_h, fb, step); cy[d] = prv_lerp_v(v_cy, cy_mid, step); break;
      case PHASE_SPLIT_H:
        x[d] = prv_lerp_h(fx, sx, step); h[d] = prv_lerp_h(v_h, st_h, step); cy[d] = prv_lerp_h(v_cy, st_cy, step); break;
      default: /* PHASE_MERGE_H */
        x[d] = prv_lerp_h(sx, fx, step); h[d] = prv_lerp_h(st_h, v_h, step); cy[d] = prv_lerp_h(st_cy, v_cy, step); break;
    }
  }
  prv_round_draw_digit4(ctx, dv, x, h, cy, dx, dy, col_h, col_m);
}
#endif

// Where the top of stacked line i of n goes, in a column whose line tops can run from `top` to `top + avail`
// (avail = the column's height less one line). The lines keep the roomy wide-layout pitch (INFO_LINE_STEP) and
// the block is centered in the column, so a column with a few lines (or with lines dropped for missing data)
// stays centered beside the digits instead of spreading to the edges. Only when the lines don't fit at that
// pitch do they spread over the whole column, closer together (Sterling, 2026-12-12: stacked should "handle
// fewer lines well via recentering").
static int prv_stack_line_y(int i, int n, int top, int avail) {
  if (n <= 1 || avail <= 0) return top + (avail > 0 ? avail / 2 : 0);
  int pitch = avail / (n - 1);
  if (pitch > INFO_LINE_STEP) pitch = INFO_LINE_STEP;
  return top + (avail - pitch * (n - 1)) / 2 + i * pitch;
}

// col_x is the column's CURRENT x (it slides during the split); col_x_final is where it ends up.
static void prv_draw_stacked_info(GContext *ctx, struct tm *tm_now,
                                   int col_x, int col_w, GTextAlignment align,
                                   int col_x_final,
                                   int ub_top, int ub_bot, int ub_h) {
  if (!tm_now || col_w <= 20) return;
#if defined(PBL_ROUND)
  {
  (void)ub_top; (void)ub_bot; (void)ub_h;
  int cn = build_lines(s_col_lines, ROUND_STACK_LINES, s_cfg_stack, STACK_LINE_COLS, STACK_SLOTS, tm_now, NULL);
  if (cn <= 0) return;
  // Lines sit inside the outer columns' full-view extent, centered (prv_stack_line_y); each is clamped to the bezel
  // chord (1 UNIT margin).
  int top = SCREEN_H / 2 - ROUND_STACK_INFO_H / 2;
  int avail_h = ROUND_STACK_INFO_H - INFO_GLYPH_H;
  for (int i = 0; i < cn; i++) {
    int y = prv_stack_line_y(i, cn, top, avail_h);
    int half = prv_round_chord_half(y, y + INFO_GLYPH_H) - UNIT;
    int lx, lw;
    if (align == GTextAlignmentRight) {
      int left = SCREEN_W / 2 - half;
      lx = (left > col_x_final) ? left : col_x_final;
      lw = (col_x_final + col_w) - lx;
    } else {
      lx = col_x_final;
      lw = (SCREEN_W / 2 + half) - lx;
      if (lw > col_w) lw = col_w;
    }
    if (lw <= 20) continue;
    draw_info_line(ctx, &s_col_lines[i], y, lx + (col_x - col_x_final), lw, align, false);
  }
  return;
  }
#endif
  int cn = build_lines(s_col_lines, INFO_LINES_MAX, s_cfg_stack, STACK_LINE_COLS, STACK_SLOTS, tm_now, NULL);
  if (cn <= 0) return;
  int draw_top = ub_top + STACK_INFO_TOP_MARGIN;
  int draw_bot = ub_bot - BOTTOM_MARGIN(ub_h);
  int avail_h  = draw_bot - draw_top - INFO_GLYPH_H;
  // Under Quick View the column is shorter, and spreading every line over it would pack them closer
  // than the wide-mode pitch until they overlap. Keep at least that pitch and drop lines from the
  // end of the list instead. (At full screen every configured line already fits.)
  if (QUICK_LOOK_ACTIVE(ub_h)) {
    int max_n = (avail_h > 0 ? avail_h / INFO_LINE_STEP_WIDE : 0) + 1;
    if (cn > max_n) cn = max_n;
  }
  for (int i = 0; i < cn; i++) {
    int y = prv_stack_line_y(i, cn, draw_top, avail_h);
    draw_info_line(ctx, &s_col_lines[i], y, col_x, col_w, align, false);
  }
}

// ============================================================
// DRAW LAYER
// ============================================================
static void draw_layer(Layer *layer, GContext *ctx) {
  Layer *root  = window_get_root_layer(s_window);
  GRect ub     = prv_view_bounds(root);
  GRect ubq    = layer_get_unobstructed_bounds(root);
  int obs_bot  = ubq.origin.y + ubq.size.h;   // round full mode only: where the Timeline peek starts
  (void)obs_bot;
  int ub_top   = ub.origin.y, ub_h = ub.size.h, ub_bot = ub_top + ub_h;
  GRect bounds = layer_get_bounds(layer);

  GColor bg;
#if defined(PBL_COLOR)
  if (s_cfg_color_mode == COLOR_MODE_STATIC) {
    bg           = prv_color_from_idx(s_cfg_col_bg);
    s_fg_hr      = prv_color_from_idx(s_cfg_col_dig_h);
    s_fg         = s_fg_hr;   // unused here: in custom colors each info line carries its own (InfoLine.color)
    s_fg_mn      = prv_color_from_idx(s_cfg_col_dig_m);
    s_fg_colon   = prv_color_from_idx(s_cfg_col_colon);
    s_shadow_h     = prv_color_from_idx(s_cfg_col_shadow);
    s_shadow_m     = prv_color_from_idx(s_cfg_col_sh_m);
    s_shadow_colon = prv_color_from_idx(s_cfg_col_sh_colon);
  } else {
    // Pace-based modes: DYNAMIC (compat), PACE_DARK, PACE_MED, PACE_VIVID, PACE_LIGHT
    int pace_mode = s_cfg_color_mode;  // all non-STATIC modes use pace palette
#if defined(PBL_HEALTH)
    bg = prv_pace_color(prv_pace_pct(), pace_mode);
#else
    bg = GColorBlack;
#endif
    // No pace yet, rounded-to-zero pace and pace above 1000% all use a black background in every palette.
    // The Light and Vivid palettes must keep white digits on black.
    bool dark = prv_pace_mode_needs_dark_fg(pace_mode) && !gcolor_equal(bg, GColorBlack);
    s_fg = dark ? GColorBlack : GColorWhite;
    s_fg_hr = s_fg; s_fg_mn = s_fg; s_fg_colon = s_fg;
    s_shadow_h = dark ? GColorWhite : GColorBlack;
    s_shadow_m = s_shadow_h; s_shadow_colon = s_shadow_h;
  }
#else
  bg = s_cfg_invert ? GColorWhite : GColorBlack;
  s_fg = s_cfg_invert ? GColorBlack : GColorWhite;
  s_fg_hr = s_fg; s_fg_mn = s_fg; s_fg_colon = s_fg;
  s_shadow_h = s_cfg_invert ? GColorWhite : GColorBlack;
  s_shadow_m = s_shadow_h; s_shadow_colon = s_shadow_h;
#endif
  s_bg = bg;   // icons that cut a shape out of a filled one (the moon) paint with the background

  // On rects a colored background is a rounded rect on black; radius UNIT*2 (16px on emery) matches the digit
  // cap stroke weight. On round platforms the OS clips to a circle, and a black background needs no corners, so
  // both take one plain fill: the black base under them would be painted over at once (round 2 review,
  // 2026-12-13: TB-LUM2-04; one full-screen fill fewer per frame).
#if !defined(PBL_ROUND)
  if (!gcolor_equal(bg, GColorBlack)) {
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);
    graphics_context_set_fill_color(ctx, bg);
    graphics_fill_rect(ctx, bounds, UNIT * 2, GCornersAll);
  } else
#endif
  {
    graphics_context_set_fill_color(ctx, bg);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  }

  int hr_disp = s_hour;
  if (!clock_is_24h_style()) { hr_disp = s_hour % 12; if (!hr_disp) hr_disp = 12; }
  int h_tens=hr_disp/10, h_ones=hr_disp%10, m_tens=s_minute/10, m_ones=s_minute%10;
  // "8:04" option: hide the tens digit of a one-digit 12-hour hour; the layouts recenter the rest.
  s_lz_drop = !clock_is_24h_style() && s_cfg_no_lead_zero && hr_disp < 10;
  if (s_lz_drop) h_tens = DIGIT_NONE;
  int lz_row = prv_lz_row_shift(), lz_stk = prv_lz_stack_shift();
  int bot_margin = BOTTOM_MARGIN(ub_h);
  time_t now_t = time(NULL);
  struct tm *tm_now = localtime(&now_t);

  if (s_phase == PHASE_SPLIT_V || s_phase == PHASE_MERGE_V) {
    int step   = s_anim_step;
    int hr_cy  = prv_lerp_v(s_sv_hr_cy_s,   s_sv_hr_cy_e,   step);
    int mn_cy  = prv_lerp_v(s_sv_mn_cy_s,   s_sv_mn_cy_e,   step);
    int dh     = prv_lerp_v(s_sv_h_s,       s_sv_h_e,       step);
    int top_cy = prv_lerp_v(s_sv_top_dot_s, s_sv_top_dot_e, step);
    int bot_cy = prv_lerp_v(s_sv_bot_dot_s, s_sv_bot_dot_e, step);
    graphics_context_set_fill_color(ctx, s_shadow_colon);
    draw_colon_split(ctx, COLON_SLOT_X - lz_row, top_cy, bot_cy, SHADOW_DX, SHADOW_DY, ub_top, ub_bot);
    graphics_context_set_fill_color(ctx, s_fg_colon);
    draw_colon_split(ctx, COLON_SLOT_X - lz_row, top_cy, bot_cy, 0, 0, ub_top, ub_bot);
#if defined(PBL_ROUND)
    { int dv[4] = { h_tens, h_ones, m_tens, m_ones };
      int cy_mid = ub_top + ub_h / 2;
      (void)hr_cy; (void)mn_cy; (void)dh;
      prv_round_split_draw(ctx, s_phase, step, s_split_target_layout, cy_mid, dv, SHADOW_DX, SHADOW_DY, s_shadow_h, s_shadow_m);
      prv_round_split_draw(ctx, s_phase, step, s_split_target_layout, cy_mid, dv, 0, 0, s_fg_hr, s_fg_mn); }
#else
    // Vertical phases keep the four-across x (shifted when the leading zero is dropped).
    draw_pair(ctx, h_tens, h_ones, SLOT_H_TENS - lz_row, SLOT_H_ONES - lz_row, hr_cy, dh, SHADOW_DX, SHADOW_DY, s_shadow_h);
    draw_pair(ctx, m_tens, m_ones, SLOT_M_TENS - lz_row, SLOT_M_ONES - lz_row, mn_cy, dh, SHADOW_DX, SHADOW_DY, s_shadow_m);
    draw_pair(ctx, h_tens, h_ones, SLOT_H_TENS - lz_row, SLOT_H_ONES - lz_row, hr_cy, dh, 0, 0, s_fg_hr);
    draw_pair(ctx, m_tens, m_ones, SLOT_M_TENS - lz_row, SLOT_M_ONES - lz_row, mn_cy, dh, 0, 0, s_fg_mn);
#endif
    return;
  }

  if (s_phase == PHASE_SPLIT_H || s_phase == PHASE_MERGE_H) {
    int step      = s_anim_step;
    int hr_tens_x = prv_lerp_h(s_sh_hr_tx_s, s_sh_hr_tx_e, step);
    int mn_tens_x = prv_lerp_h(s_sh_mn_tx_s, s_sh_mn_tx_e, step);
    // With the leading zero dropped each row also slides between its four-across shift (lz_row) and
    // its stacked shift (lz_stk for the lone hour digit, none for the minutes), in step with the x.
    bool to_stack = (s_phase == PHASE_SPLIT_H);
    hr_tens_x -= to_stack ? prv_lerp_h(lz_row, lz_stk, step) : prv_lerp_h(lz_stk, lz_row, step);
    mn_tens_x -= to_stack ? prv_lerp_h(lz_row, 0, step)      : prv_lerp_h(0, lz_row, step);
    int col_x     = prv_lerp_h(s_sh_col_s,   s_sh_col_e,   step);
    int tl = s_split_target_layout;
    int dummy_tx, dummy_ox, col_x_final, col_w; GTextAlignment info_align;
    prv_stacked_geom(tl, &dummy_tx, &dummy_ox, &col_x_final, &col_w, &info_align);
    prv_draw_stacked_info(ctx, tm_now, col_x, col_w, info_align, col_x_final, ub_top, ub_bot, ub_h);
#if defined(PBL_ROUND)
    { int dv[4] = { h_tens, h_ones, m_tens, m_ones };
      int cy_mid = ub_top + ub_h / 2;
      (void)hr_tens_x; (void)mn_tens_x;
      prv_round_split_draw(ctx, s_phase, step, tl, cy_mid, dv, SHADOW_DX, SHADOW_DY, s_shadow_h, s_shadow_m);
      prv_round_split_draw(ctx, s_phase, step, tl, cy_mid, dv, 0, 0, s_fg_hr, s_fg_mn); }
#else
    draw_pair(ctx, h_tens, h_ones, hr_tens_x, hr_tens_x+STACK_SLOT_W, s_sh_hr_cy, s_sh_h, SHADOW_DX, SHADOW_DY, s_shadow_h);
    draw_pair(ctx, m_tens, m_ones, mn_tens_x, mn_tens_x+STACK_SLOT_W, s_sh_mn_cy, s_sh_h, SHADOW_DX, SHADOW_DY, s_shadow_m);
    draw_pair(ctx, h_tens, h_ones, hr_tens_x, hr_tens_x+STACK_SLOT_W, s_sh_hr_cy, s_sh_h, 0, 0, s_fg_hr);
    draw_pair(ctx, m_tens, m_ones, mn_tens_x, mn_tens_x+STACK_SLOT_W, s_sh_mn_cy, s_sh_h, 0, 0, s_fg_mn);
#endif
    return;
  }

  if (s_layout == LAYOUT_FULL) {
    s_info_slide = 0;
#if defined(PBL_ROUND)
    // On round, center digits at the true midpoint of the unobstructed area.
    // The outer/inner heights differ per column, so MARGIN_OUTER + h/2 would be off-center.
    // v3.70: tops stay pinned to the full-screen layout; a Timeline peek only lifts the digit bottoms
    // (obs_bot minus HALF_UNIT), to one flat line (prv_round_flat_edges). Wide / stacked ignore the
    // peek (prv_view_bounds is the full screen).
    int cy = ub_top + ub_h / 2;
    int lim = obs_bot - HALF_UNIT;
    draw_digits_full_round(ctx, h_tens, h_ones, m_tens, m_ones, s_h, cy, SHADOW_DX, SHADOW_DY, ub_top, ub_bot, lim, false, obs_bot < SCREEN_H, s_shadow_h, s_shadow_m, s_shadow_colon);
    draw_digits_full_round(ctx, h_tens, h_ones, m_tens, m_ones, s_h, cy, 0, 0, ub_top, ub_bot, lim, false, obs_bot < SCREEN_H, s_fg_hr, s_fg_mn, s_fg_colon);
#else
    int cy = ub_top + MARGIN_OUTER + s_target_h / 2;
    draw_digits_full(ctx, h_tens, h_ones, m_tens, m_ones, s_h, cy, SHADOW_DX, SHADOW_DY, ub_top, ub_bot, s_shadow_h, s_shadow_m, s_shadow_colon);
    draw_digits_full(ctx, h_tens, h_ones, m_tens, m_ones, s_h, cy, 0, 0, ub_top, ub_bot, s_fg_hr, s_fg_mn, s_fg_colon);
#endif

  } else if (s_layout == LAYOUT_INFO) {
    int above_s[3], below_s[3];
    for (int i = 0; i < 3; i++) above_s[i] = s_cfg_wide[i];
    for (int i = 0; i < 3; i++) below_s[i] = s_cfg_wide[3+i];
#if defined(PBL_ROUND)
    // Round: short-format lines only (wide=false), capped at WIDE_LINES per side, inset so each
    // line fits the bezel chord. Digits fill the zone between the blocks (columns cap themselves).
    int above_start = ub_top + prv_round_inset(0);
    int below_end   = ub_bot - prv_round_inset(1);
    // A large line's own row, known before the block's height: the top of its block plus LG_MARGIN.
    int an = prv_build_wide(0, s_above_lines, above_s, WIDE_LINE_COLS(0), tm_now, above_start + LG_MARGIN);
    int bn = prv_build_wide(1, s_below_lines, below_s, WIDE_LINE_COLS(3), tm_now,
                            below_end - LG_MARGIN - prv_wide_glyph_h(1));
    int above_end   = above_start + prv_wide_block_h(0, an);
    int below_top   = below_end - prv_wide_block_h(1, bn);
    int zone_top    = (an > 0) ? above_end + HALF_UNIT + prv_wide_small_gap(0, an) : ub_top;
    int zone_bot    = (bn > 0) ? below_top - HALF_UNIT - WIDE_BELOW_EXTRA - prv_wide_small_gap(1, bn) : ub_bot;
    int actual_h    = prv_round_wide_h(ub_h, an, bn);
    int time_cy     = (zone_top + zone_bot) / 2;
    if (s_phase == PHASE_DONE && actual_h != s_target_h) {
      s_target_h = actual_h; s_h = actual_h;
    }
    int draw_h = (s_phase == PHASE_BLINK) ? s_h : actual_h;
    int slide = s_info_slide;
    for (int i = 0; i < an; i++) {
      int y = above_start + prv_wide_line_off(0) + i*INFO_LINE_STEP_WIDE;
      int half = prv_wide_col_w(0, y) / 2;
      if (half > 10) draw_info_line(ctx, &s_above_lines[i], y - slide, SCREEN_W/2 - half, half*2, GTextAlignmentCenter,
                                    prv_wide_large(0));
    }
    // Quick View: the layout stays where it is (prv_view_bounds keeps the full circle), the peek
    // covers the bottom lines, and the digit bottoms are cut off just above the peek, the same
    // rule as round full mode. obs_bot is the top of the peek; at full screen it is the screen edge.
    bool quick_view = obs_bot < SCREEN_H - UNIT;
    int  digit_lim  = quick_view ? obs_bot - HALF_UNIT : ub_bot;
    if (quick_view) bn = 0;
    for (int i = 0; i < bn; i++) {
      int y = below_top + prv_wide_line_off(1) + i*INFO_LINE_STEP_WIDE;
      int half = prv_wide_col_w(1, y) / 2;
      if (half > 10) draw_info_line(ctx, &s_below_lines[i], y + slide, SCREEN_W/2 - half, half*2, GTextAlignmentCenter,
                                    prv_wide_large(1));
    }
    draw_digits_full_round(ctx, h_tens, h_ones, m_tens, m_ones, draw_h, time_cy, SHADOW_DX, SHADOW_DY, ub_top, ub_bot, digit_lim, an > 0, bn > 0 || quick_view, s_shadow_h, s_shadow_m, s_shadow_colon);
    draw_digits_full_round(ctx, h_tens, h_ones, m_tens, m_ones, draw_h, time_cy, 0, 0, ub_top, ub_bot, digit_lim, an > 0, bn > 0 || quick_view, s_fg_hr, s_fg_mn, s_fg_colon);
#else
    int an = prv_build_wide(0, s_above_lines, above_s, WIDE_LINE_COLS(0), tm_now, 0);
    int bn = prv_build_wide(1, s_below_lines, below_s, WIDE_LINE_COLS(3), tm_now, 0);

    // Compute digit height from actual rendered counts, not configured counts.
    // Slots that hide (no data available) collapse to nothing -- digits expand to fill.
    // s_target_h uses configured counts as a conservative init; we refine it here live.
    // prv_wide_fit also applies the Quick View rule (cover, squish, crop, then drop top lines).
    WideFit fit = prv_wide_fit(ub_h, an, bn);
    an = fit.an; bn = fit.bn;
    int actual_h = fit.h;
    // Sync s_h and s_target_h when at rest so blink animation targets the right height
    if (s_phase == PHASE_DONE && actual_h != s_target_h) {
      s_target_h = actual_h; s_h = actual_h;
    }
    int draw_h    = (s_phase == PHASE_BLINK) ? s_h : actual_h;

    int above_start = ub_top + HALF_UNIT;
    int above_end   = above_start + prv_wide_block_h(0, an);
    // The bottom block is anchored to the screen bottom, not the view bottom, so under Quick View
    // it stays put and the peek covers it. (At full screen the two are the same.)
    int below_end   = ub_top + SCREEN_H - HALF_UNIT;
    int below_top   = below_end - prv_wide_block_h(1, bn);
    // Digit zone: between the blocks, or between the top block and the peek once the peek covers
    // the bottom block. The digits are centred in it.
    int zone_top    = above_end + HALF_UNIT + prv_wide_small_gap(0, an);
    int zone_bot    = ub_top + prv_wide_zone_bot(ub_h, bn);
    int time_cy = (zone_top + zone_bot) / 2;
    int col_x = 1, col_w = SCREEN_W - 2;
    int slide = s_info_slide;
    // Digits first, so the crop and the info lines can be painted on top of them.
    draw_digits_full(ctx, h_tens, h_ones, m_tens, m_ones, draw_h, time_cy, SHADOW_DX, SHADOW_DY, ub_top, ub_bot, s_shadow_h, s_shadow_m, s_shadow_colon);
    draw_digits_full(ctx, h_tens, h_ones, m_tens, m_ones, draw_h, time_cy, 0, 0, ub_top, ub_bot, s_fg_hr, s_fg_mn, s_fg_colon);
    if (QUICK_LOOK_ACTIVE(ub_h) && draw_h > zone_bot - zone_top) {
      // Crop (Quick View only, at most one UNIT, see prv_wide_fit): repaint the background over
      // any digit or shadow that pokes out of the zone, so it never touches an info line.
      int x0 = SLOT_H_TENS, x1 = SLOT_M_ONES + SLOT_W + SHADOW_DX;
      int d_top = time_cy - draw_h / 2 - 1, d_bot = time_cy + draw_h / 2 + SHADOW_DY + 1;
      graphics_context_set_fill_color(ctx, bg);
      if (d_top < zone_top) graphics_fill_rect(ctx, GRect(x0, d_top, x1 - x0, zone_top - d_top), 0, GCornerNone);
      if (d_bot > zone_bot) graphics_fill_rect(ctx, GRect(x0, zone_bot, x1 - x0, d_bot - zone_bot), 0, GCornerNone);
    }
    for (int i = 0; i < an; i++)
      draw_info_line(ctx, &s_above_lines[i], above_start + prv_wide_line_off(0) + i*INFO_LINE_STEP_WIDE - slide, col_x, col_w,
                     GTextAlignmentCenter,
                     prv_wide_large(0));
    // Bottom lines the peek has started to cover are skipped (they are drawn top-down, so the
    // visible ones are the first few).
    int bn_visible = prv_wide_visible_below(ub_h, bn);
    for (int i = 0; i < bn_visible; i++) {
      int gy = below_top + prv_wide_line_off(1) + i * INFO_LINE_STEP_WIDE;
      draw_info_line(ctx, &s_below_lines[i], gy + slide, col_x, col_w, GTextAlignmentCenter, prv_wide_large(1));
    }

#endif

  } else {
    // Stacked layouts: digits on one side, info column on the other.
    //
    // s_h is meaningful only during PHASE_BLINK (the stacked minute animation).
    // At rest, s_h may equal the full-screen height (set by prv_update_targets for stacked
    // layouts), so we always use dh for at-rest drawing and s_h only while animating.
    //
    // Stacked minute change (fast-blink timing, no overshoot): both stacked layouts "fold" toward
    // the screen centre, not each pair's own centre (Sterling's call, 2026-12-08; until then STACK_L
    // squished each pair around its own centre):
    //   hours: top folds inward, bottom edge pinned -> center drifts DOWN
    //   minutes: bottom folds inward, top edge pinned -> center drifts UP
    //   drift = (h_start - h_current) / 2
    int dh = prv_compute_stacked_h(ub_h);
    int h_cy = ub_top + MARGIN_OUTER + dh / 2;
    int m_cy = ub_bot - bot_margin - dh / 2;
    int tens_x, ones_x, col_x, col_w; GTextAlignment info_align;
    prv_stacked_geom(s_layout, &tens_x, &ones_x, &col_x, &col_w, &info_align);
    prv_draw_stacked_info(ctx, tm_now, col_x, col_w, info_align, col_x, ub_top, ub_bot, ub_h);

    bool stk_animating = (s_phase == PHASE_BLINK);
    int draw_h   = stk_animating ? s_h : dh;
    int draw_h_cy = h_cy;
    int draw_m_cy = m_cy;
    if (stk_animating && s_stk_h_start > 0) {
      int drift = (s_stk_h_start - s_h) / 2;
      draw_h_cy = h_cy + drift;   // hours: top folds inward, center drifts down
      draw_m_cy = m_cy - drift;   // minutes: bottom folds inward, center drifts up
    }
#if defined(PBL_ROUND)
    { int dv[4] = { h_tens, h_ones, m_tens, m_ones };
      int cy_mid = ub_top + ub_h / 2;
      int anim_h = stk_animating ? s_h : -1;
      (void)draw_h; (void)draw_h_cy; (void)draw_m_cy; (void)tens_x; (void)ones_x; (void)h_cy; (void)m_cy;
      prv_round_stacked_draw(ctx, s_layout, cy_mid, anim_h, dv, SHADOW_DX, SHADOW_DY, s_shadow_h, s_shadow_m);
      prv_round_stacked_draw(ctx, s_layout, cy_mid, anim_h, dv, 0, 0, s_fg_hr, s_fg_mn); }
#else
    draw_stacked_pass(ctx, h_tens, h_ones, m_tens, m_ones, draw_h, tens_x, ones_x, draw_h_cy, draw_m_cy, SHADOW_DX, SHADOW_DY, s_shadow_h, s_shadow_m);
    draw_stacked_pass(ctx, h_tens, h_ones, m_tens, m_ones, draw_h, tens_x, ones_x, draw_h_cy, draw_m_cy, 0, 0, s_fg_hr, s_fg_mn);
#endif
  }
}

// ============================================================
// ANIMATION
// ============================================================
// ANIMATION CLOCK. Every move counts frames, but the frame it shows comes from the clock: a move of n frames
// meant to take T ms shows frame (time since it started) / (T / n), and never fewer than one more frame than
// last time. A watch that draws fast enough shows every frame; one that is slower, or busy, skips frames and
// still lands on time. So the same move takes the same time on every watch, and how far it goes (pixels) only
// changes how fast it moves, never how long it takes (Sterling, 2026-12-11: "time and percentage based, not
// pixel based"). Each running move keeps its own start, since the wide info slide runs alongside the blink.
typedef struct { time_t sec; uint16_t ms; } AnimClock;
static AnimClock s_move_clock;    // prv_move_step: minute changes and layout moves
static AnimClock s_split_clock;   // split and merge parts
static AnimClock s_slide_clock;   // the wide info slide

static void __attribute__((noinline)) prv_clock_start(AnimClock *c) { time_ms(&c->sec, &c->ms); }

// The frame a move should show now: the frame the clock says is due, rounded to the nearest, so a timer that
// wakes a millisecond early still draws its frame; more than one step if the watch has fallen behind; never ahead
// of the clock (until 2026-12-22 every wake drew at least the next frame, so a timer faster than the frames ran
// the move early: TB-LUM2-06). The first call draws frame 1 at once, so a move starts on its first wake.
// period_ms is the move's time over its frame count. 32-bit safe: a move lasts at most a few seconds.
static int __attribute__((noinline)) prv_clock_frame(const AnimClock *c, int frame, int period_ms) {
  time_t sec; uint16_t ms;
  time_ms(&sec, &ms);
  int elapsed = (int)(sec - c->sec) * 1000 + (int)ms - (int)c->ms;
  int due = (elapsed + period_ms / 2) / period_ms;
  if (due < 1) due = 1;
  return due > frame ? due : frame;
}

static void timer_cb(void *data);
static void schedule(uint32_t ms) {
  if (s_timer) app_timer_cancel(s_timer);
  s_timer = app_timer_register(ms, timer_cb, NULL);
}
// Share of a move done after step k of n, in thousandths, eased in and out (smoothstep: 3t^2 - 2t^3).
// 32-bit safe: t <= 1000, so t*t/1000*(3000 - 2t) stays well under 2^31.
static int prv_ease_share(int k, int n) {
  int t = k * 1000 / n;
  return t * t / 1000 * (3000 - 2 * t) / 1000;
}
// How long until a move's next frame: one frame period of the move that is running.
static uint32_t prv_move_wait(void) { return s_minute_anim ? MINUTE_FRAME_MS : LAYOUT_MOVE_MS / LAYOUT_MOVE_STEPS; }
// One step of a move of s_h toward `to`. A move starts when s_ease_idx is 0 and always takes the same
// time on the animation clock (a minute change: MINUTE_MOVE_STEPS frames of MINUTE_FRAME_MS; a layout change:
// LAYOUT_MOVE_STEPS frames over LAYOUT_MOVE_MS), so a short move is simply slower. True on the last step.
static bool prv_move_step(int to) {
  int n      = s_minute_anim ? MINUTE_MOVE_STEPS : LAYOUT_MOVE_STEPS;
  int period = s_minute_anim ? MINUTE_FRAME_MS : LAYOUT_MOVE_MS / LAYOUT_MOVE_STEPS;
  if (s_ease_idx == 0) { s_move_from = s_h; prv_clock_start(&s_move_clock); }
  s_ease_idx = prv_clock_frame(&s_move_clock, s_ease_idx, period);
  if (s_ease_idx >= n) { s_h = to; return true; }
  s_h = s_move_from + (to - s_move_from) * prv_ease_share(s_ease_idx, n) / 1000;
  return false;
}
// Up to the target with a small overshoot, then a snap back after ANIM_SNAP_MS (full layout).
static bool prv_ease_expand_step(void) {
  if (s_overshot) { s_h = s_target_h; s_overshot = false; return true; }
  if (prv_move_step(s_target_h + ANIM_OVERSHOOT)) { s_overshot = true; schedule(ANIM_SNAP_MS); return false; }
  schedule(prv_move_wait()); return false;
}
// Up to the target, no overshoot (wide, stacked and layout changes).
static bool prv_ease_expand_step_clean(void) {
  if (prv_move_step(s_target_h)) return true;
  schedule(prv_move_wait()); return false;
}
// Down to the floor (s_h_min).
static bool prv_ease_shrink_step(void) {
  return prv_move_step(s_h_min);
}
static bool prv_info_slide_step_fn(void) {
  if (s_info_slide_dir == 0) return true;
  s_info_slide_step = prv_clock_frame(&s_slide_clock, s_info_slide_step, INFO_SLIDE_MS / INFO_SLIDE_FRAMES);
  int t = s_info_slide_step;
  int f = INFO_SLIDE_FRAMES;
  if (s_info_slide_dir < 0) s_info_slide = INFO_SLIDE_DIST - (INFO_SLIDE_DIST * t) / f;
  else                       s_info_slide = (INFO_SLIDE_DIST * t) / f;
  if (t >= f) {
    s_info_slide = (s_info_slide_dir < 0) ? 0 : INFO_SLIDE_DIST;
    s_info_slide_dir = 0; s_info_slide_step = 0;
    return true;
  }
  return false;
}
static void prv_info_slide_in(void) {
  s_info_slide = INFO_SLIDE_DIST; s_info_slide_dir = -1; s_info_slide_step = 0;
  prv_clock_start(&s_slide_clock);
}
// Blink down to s_h_min and back up to s_target_h: a minute change (from tick_handler) or a layout move.
static void prv_start_fast_blink(bool minute) {
  s_minute_anim = minute;
  s_going_down = true; s_anim_rep = 0; s_overshot = false; s_ease_idx = 0;
  s_blink_single = true; s_expand_no_overshoot = true;
  s_phase = PHASE_BLINK; schedule(prv_move_wait());
}

static void prv_start_split_v(int target_layout) {
  if (s_h > s_target_h) s_h = s_target_h;
  Layer *root = window_get_root_layer(s_window);
  GRect ub = prv_view_bounds(root);
  int ub_top = ub.origin.y, ub_h = ub.size.h, ub_bot = ub_top + ub_h;
  int bot_margin = BOTTOM_MARGIN(ub_h);
#if defined(PBL_ROUND)
  s_sv_cy = ub_top + ub_h / 2;
#else
  s_sv_cy = ub_top + MARGIN_OUTER + s_target_h / 2;
#endif
  int dh_final   = prv_compute_stacked_h(ub_h);
  int h_cy_final = ub_top + MARGIN_OUTER + dh_final / 2;
  int m_cy_final = ub_bot - bot_margin - dh_final / 2;
  s_sv_hr_cy_s = s_sv_cy;  s_sv_hr_cy_e = h_cy_final;
  s_sv_mn_cy_s = s_sv_cy;  s_sv_mn_cy_e = m_cy_final;
  s_sv_h_s     = s_h;      s_sv_h_e     = dh_final;
  int colon_start_top = s_sv_cy - s_h/4 + 2;
  int colon_start_bot = s_sv_cy + s_h/4 - 2;
  s_sv_top_dot_s = colon_start_top;  s_sv_top_dot_e = ub_top - COLON_OFFSCREEN;
  s_sv_bot_dot_s = colon_start_bot;  s_sv_bot_dot_e = ub_bot + COLON_OFFSCREEN;
  s_split_target_layout = target_layout;
  s_minute_anim = false; s_anim_step = 0; prv_clock_start(&s_split_clock); s_phase = PHASE_SPLIT_V; schedule(SPLIT_MS);
}
static void prv_start_split_h(void) {
  Layer *root = window_get_root_layer(s_window);
  GRect ub = prv_view_bounds(root);
  int ub_h = ub.size.h, ub_top = ub.origin.y, ub_bot = ub_top + ub_h;
  int bot_margin = BOTTOM_MARGIN(ub_h);
  int tl = s_split_target_layout;
  int stk_tens_x, stk_ones_x, col_x_final, col_w; GTextAlignment align;
  prv_stacked_geom(tl, &stk_tens_x, &stk_ones_x, &col_x_final, &col_w, &align);
  int dh_final   = prv_compute_stacked_h(ub_h);
  int h_cy_final = ub_top + MARGIN_OUTER + dh_final / 2;
  int m_cy_final = ub_bot - bot_margin - dh_final / 2;
  s_sh_hr_cy = h_cy_final; s_sh_mn_cy = m_cy_final; s_sh_h = dh_final;
  s_sh_hr_tx_s = SLOT_H_TENS;  s_sh_hr_tx_e = stk_tens_x;
  s_sh_mn_tx_s = SLOT_M_TENS;  s_sh_mn_tx_e = stk_tens_x;
  int info_start = (tl == LAYOUT_STACK_L) ? SCREEN_W : (0 - col_w - UNIT);
  s_sh_col_s = info_start;  s_sh_col_e = col_x_final;
  s_minute_anim = false; s_anim_step = 0; prv_clock_start(&s_split_clock); s_phase = PHASE_SPLIT_H; schedule(SPLIT_MS);
}
static void prv_start_merge_h(void) {
  Layer *root = window_get_root_layer(s_window);
  GRect ub = prv_view_bounds(root);
  int ub_h = ub.size.h, ub_top = ub.origin.y, ub_bot = ub_top + ub_h;
  int bot_margin = BOTTOM_MARGIN(ub_h);
  int tl = s_layout;
  int stk_tens_x, stk_ones_x, col_x_final, col_w; GTextAlignment align;
  prv_stacked_geom(tl, &stk_tens_x, &stk_ones_x, &col_x_final, &col_w, &align);
  int dh_final   = prv_compute_stacked_h(ub_h);
  int h_cy_final = ub_top + MARGIN_OUTER + dh_final / 2;
  int m_cy_final = ub_bot - bot_margin - dh_final / 2;
  s_sh_hr_cy = h_cy_final; s_sh_mn_cy = m_cy_final; s_sh_h = dh_final;
  s_sh_hr_tx_s = stk_tens_x;  s_sh_hr_tx_e = SLOT_H_TENS;
  s_sh_mn_tx_s = stk_tens_x;  s_sh_mn_tx_e = SLOT_M_TENS;
  int info_end = (tl == LAYOUT_STACK_L) ? SCREEN_W : (0 - col_w - UNIT);
  s_sh_col_s = col_x_final;  s_sh_col_e = info_end;
  s_split_target_layout = tl;
  s_minute_anim = false; s_anim_step = 0; prv_clock_start(&s_split_clock); s_phase = PHASE_MERGE_H; schedule(SPLIT_MS);
}
static void prv_start_merge_v(void) {
  Layer *root = window_get_root_layer(s_window);
  GRect ub = prv_view_bounds(root);
  int ub_h = ub.size.h, ub_top = ub.origin.y, ub_bot = ub_top + ub_h;
  int bot_margin = BOTTOM_MARGIN(ub_h);
#if defined(PBL_ROUND)
  s_sv_cy = ub_top + ub_h / 2;
#else
  s_sv_cy = ub_top + MARGIN_OUTER + s_target_h / 2;
#endif
  int dh_final   = prv_compute_stacked_h(ub_h);
  int h_cy_final = ub_top + MARGIN_OUTER + dh_final / 2;
  int m_cy_final = ub_bot - bot_margin - dh_final / 2;
  s_sv_hr_cy_s = h_cy_final;  s_sv_hr_cy_e = s_sv_cy;
  s_sv_mn_cy_s = m_cy_final;  s_sv_mn_cy_e = s_sv_cy;
  s_sv_h_s     = dh_final;    s_sv_h_e     = s_target_h;
  int colon_end_top = s_sv_cy - s_target_h/4 + 2;
  int colon_end_bot = s_sv_cy + s_target_h/4 - 2;
  s_sv_top_dot_s = ub_top - COLON_OFFSCREEN;  s_sv_top_dot_e = colon_end_top;
  s_sv_bot_dot_s = ub_bot + COLON_OFFSCREEN;  s_sv_bot_dot_e = colon_end_bot;
  s_minute_anim = false; s_anim_step = 0; prv_clock_start(&s_split_clock); s_phase = PHASE_MERGE_V; schedule(SPLIT_MS);
}

static void prv_return_to_full(void);
// How long the 1 min return waits before trying again when it lands mid-animation (see shake1_timer_cb).
#define SHAKE1_RETRY_MS 250

// The 1 min timer is up: go back to the full-time view. If an animation is still running (most often the minute
// blink, which can start at the very moment the minute runs out), starting the return now would fight it, so
// try again shortly rather than dropping the return and leaving the info layout up until the next shake
// (TB-LUM-01, fixed 2026-12-09). A shake or a settings change in between cancels the retry like any 1 min timer.
static void shake1_timer_cb(void *data) {
  s_shake1_timer = NULL;
  if (s_layout == LAYOUT_FULL) return;           // already back (or on the way back)
  if (s_phase == PHASE_DONE) prv_return_to_full();
  else s_shake1_timer = app_timer_register(SHAKE1_RETRY_MS, shake1_timer_cb, NULL);
}
static void prv_schedule_shake1(void) {
  if (s_shake1_timer) app_timer_cancel(s_shake1_timer);
  s_shake1_timer = app_timer_register(SHAKE1_TIMEOUT_MS, shake1_timer_cb, NULL);
}
static void prv_cancel_shake1(void) {
  if (s_shake1_timer) { app_timer_cancel(s_shake1_timer); s_shake1_timer = NULL; }
}
static void prv_return_to_full(void) {
  prv_cancel_shake1();
  if (s_layout == LAYOUT_STACK_L || s_layout == LAYOUT_STACK_R) {
    prv_start_merge_h();
  } else {
    // The full view draws no info lines, so there is nothing to slide out: stop any slide still running.
    s_info_slide = 0; s_info_slide_dir = 0; s_info_slide_step = 0;
    s_layout = LAYOUT_FULL;
    prv_update_targets();
    s_h_min = H_MIN;
    prv_start_fast_blink(false);
  }
  layer_mark_dirty(s_canvas_layer);
}
static void timer_cb(void *data) {
  s_timer = NULL;
  if (s_info_slide_dir != 0) { prv_info_slide_step_fn(); layer_mark_dirty(s_canvas_layer); }
  switch (s_phase) {
    case PHASE_ANTICIPATE:
      s_h += ANTICIPATION_PX; layer_mark_dirty(s_canvas_layer);
      s_phase = PHASE_SQUISH; s_ease_idx = 0; s_h_min = H_MIN; schedule(prv_move_wait()); break;
    case PHASE_BLINK:
      if (s_going_down) {
        bool at_floor = prv_move_step(s_h_min); layer_mark_dirty(s_canvas_layer);
        if (at_floor) { s_going_down=false; s_overshot=false; s_ease_idx=0;
          // Digit swap at minimum -- applies to LAYOUT_INFO and both stacked layouts.
          if(s_digit_pending){s_hour=s_pending_hour;s_minute=s_pending_minute;s_digit_pending=false;} }
        schedule(prv_move_wait());
      } else {
        bool d = s_expand_no_overshoot ? prv_ease_expand_step_clean() : prv_ease_expand_step();
        layer_mark_dirty(s_canvas_layer);
        if(d) {
          int max_reps = s_blink_single ? 1 : BLINK_REPS;
          if (++s_anim_rep < max_reps) {
            s_going_down=true; s_overshot=false; s_ease_idx=0; schedule(prv_move_wait());
          } else {
            s_blink_single=false; s_expand_no_overshoot=false; s_minute_anim=false;
            s_phase=PHASE_DONE; layer_mark_dirty(s_canvas_layer);
          }
        }
      } break;
    case PHASE_SQUISH: {
      bool d=prv_ease_shrink_step(); layer_mark_dirty(s_canvas_layer);
      if(d) {
        if(s_digit_pending){s_hour=s_pending_hour;s_minute=s_pending_minute;s_digit_pending=false;}
        s_phase=PHASE_EXPAND; s_ease_idx=0; s_overshot=false; schedule(prv_move_wait());
      } else { schedule(prv_move_wait()); } break; }
    case PHASE_EXPAND: {
      bool d = s_expand_no_overshoot ? prv_ease_expand_step_clean() : prv_ease_expand_step();
      layer_mark_dirty(s_canvas_layer);
      if(d){ s_expand_no_overshoot=false; s_minute_anim=false; s_phase=PHASE_DONE; layer_mark_dirty(s_canvas_layer); }
      break; }
    case PHASE_SPLIT_V:
      if ((s_anim_step = prv_clock_frame(&s_split_clock, s_anim_step, SPLIT_V_MS / SPLIT_V_FRAMES)) < SPLIT_V_FRAMES) { layer_mark_dirty(s_canvas_layer); schedule(SPLIT_MS); }
      else { layer_mark_dirty(s_canvas_layer); prv_start_split_h(); } break;
    case PHASE_SPLIT_H:
      if ((s_anim_step = prv_clock_frame(&s_split_clock, s_anim_step, SPLIT_H_MS / SPLIT_H_FRAMES)) < SPLIT_H_FRAMES) { layer_mark_dirty(s_canvas_layer); schedule(SPLIT_MS); }
      else { s_layout = s_split_target_layout; prv_update_targets(); s_phase = PHASE_DONE; layer_mark_dirty(s_canvas_layer); } break;
    case PHASE_MERGE_H:
      if ((s_anim_step = prv_clock_frame(&s_split_clock, s_anim_step, SPLIT_H_MS / SPLIT_H_FRAMES)) < SPLIT_H_FRAMES) { layer_mark_dirty(s_canvas_layer); schedule(SPLIT_MS); }
      else { s_layout = LAYOUT_FULL; prv_update_targets(); prv_start_merge_v(); } break;
    case PHASE_MERGE_V:
      if ((s_anim_step = prv_clock_frame(&s_split_clock, s_anim_step, SPLIT_V_MS / SPLIT_V_FRAMES)) < SPLIT_V_FRAMES) { layer_mark_dirty(s_canvas_layer); schedule(SPLIT_MS); }
      else { s_h = s_target_h; s_phase = PHASE_DONE; layer_mark_dirty(s_canvas_layer); } break;
    case PHASE_LAUNCH:   // the launch runs on its own timer (prv_launch_step), never this one
    case PHASE_DONE:
      if (s_info_slide_dir != 0) schedule(INFO_SLIDE_MS / INFO_SLIDE_FRAMES);
      break;
  }
}

// ============================================================
// EVENT HANDLERS
// ============================================================
#if !defined(PBL_PLATFORM_APLITE)  // Quick View exists everywhere but aplite
static void unobstructed_change(AnimationProgress progress, void *ctx) {
  prv_update_targets();
  if (s_phase == PHASE_DONE) {
    if (s_layout == LAYOUT_STACK_L || s_layout == LAYOUT_STACK_R) {
      // For stacked, s_target_h is full-screen height; reset s_h to per-pair dh instead
      GRect ub2 = prv_view_bounds(window_get_root_layer(s_window));
      s_h = prv_compute_stacked_h(ub2.size.h);
      s_target_h = s_h;
    } else {
      s_h = s_target_h;
    }
    layer_mark_dirty(s_canvas_layer);
  }
}
#endif
// Moves the full-time view into an info layout: stacked layouts split the digits apart and slide the info
// column in; wide slides its lines in while the digits blink down to the wide size. Used by a shake, and once at
// the end of the launch when Info is set to Always on.
static void prv_enter_info_layout(int target) {
  if (target == LAYOUT_STACK_L || target == LAYOUT_STACK_R) {
    prv_start_split_v(target);
  } else {
    s_layout = target;
    prv_update_targets();
    s_h_min = H_MIN;
    prv_info_slide_in();
    prv_start_fast_blink(false);
  }
}

// ============================================================
// LAUNCH ANIMATION (added 2026-12-08, Sterling's design)
// ============================================================
// Every launch is the same: the full-time digits grow in from small, overshoot a little, dip under and settle.
// That is the whole launch for Off, Shake, 1 min and Debug, which all rest on the full-time view. With Info set to
// Always on, the face holds the landed digits for a short beat, then makes the same move a shake makes into the
// chosen info layout (wide, stacked left or stacked right). The beat makes the move read as intentional rather
// than as one animation doubled up. Radium follows the same rule: it lands on its time art, pauses, then grows
// its info circle in.
//
// The launch has its own timer, redrawn every LAUNCH_FRAME_MS. Each frame is placed by the real time since launch,
// not by a frame count, so a slow draw drops a frame instead of stretching the animation. Shakes are ignored until
// it is over (accel_tap_handler wants PHASE_DONE), and a minute tick just updates the digits without animating.
#define LAUNCH_FRAME_MS    33          // ~30 frames a second
#define LAUNCH_T_MOVE      600         // grow, dip and settle
#define LAUNCH_T_BEAT      300         // Always on: the landed full time alone, before the move into the info layout
#define LAUNCH_START_H     (UNIT * 7)  // digit height on the first frame
#define LAUNCH_OVERSHOOT   (UNIT * 3)  // how far past the resting height the digits grow

static AppTimer *s_launch_timer  = NULL;
static time_t    s_launch_sec0   = 0;      // when the launch started (seconds and ms)
static uint16_t  s_launch_ms0    = 0;
static int       s_launch_target = -1;     // Always on: the info layout to move into after the beat; -1 = none

// Digit height at t ms into the launch, landing on tgt. Three parts over LAUNCH_T_MOVE: grow from LAUNCH_START_H to
// tgt + LAUNCH_OVERSHOOT (55%, ease-out cubic, so it starts fast and arrives gently), dip to a third of the
// overshoot under tgt (to 80%), then settle back up onto tgt. All 32-bit integer maths, in 1/1000 steps.
static int prv_launch_h(int t, int tgt) {
  const int a = LAUNCH_T_MOVE * 55 / 100, b = LAUNCH_T_MOVE * 80 / 100, ov = LAUNCH_OVERSHOOT;
  if (t <= 0) return LAUNCH_START_H;
  if (t < a) {
    int u = 1000 - t * 1000 / a;                                   // 1000 -> 0 over the grow
    return LAUNCH_START_H + (tgt + ov - LAUNCH_START_H) * (1000 - (u * u / 1000) * u / 1000) / 1000;
  }
  if (t < b) return tgt + ov - (ov + ov / 3) * ((t - a) * 1000 / (b - a)) / 1000;
  if (t < LAUNCH_T_MOVE) return tgt - ov / 3 + (ov / 3) * ((t - b) * 1000 / (LAUNCH_T_MOVE - b)) / 1000;
  return tgt;
}

// One launch frame: sets the digit height for the time since launch, and ends the launch when it is over.
static void prv_launch_step(void *unused) {
  (void)unused;
  s_launch_timer = NULL;
  time_t sec; uint16_t ms;
  time_ms(&sec, &ms);
  int t = (int)(sec - s_launch_sec0) * 1000 + (int)ms - (int)s_launch_ms0;
  s_h = prv_launch_h(t, s_target_h);
  layer_mark_dirty(s_canvas_layer);
  int end = LAUNCH_T_MOVE + (s_launch_target >= 0 ? LAUNCH_T_BEAT : 0);
  if (t < end) { s_launch_timer = app_timer_register(LAUNCH_FRAME_MS, prv_launch_step, NULL); return; }
  s_phase = PHASE_DONE;                          // landed: from here on the face behaves as usual
  if (s_launch_target >= 0) { prv_enter_info_layout(s_launch_target); s_launch_target = -1; }
}

// Starts the launch on the full-time view. info_target is the Always on layout to move into after the beat, or -1.
static void prv_launch_start(int info_target) {
  s_layout = LAYOUT_FULL;
  prv_update_targets();
  s_launch_target = info_target;
  s_h = LAUNCH_START_H;
  s_phase = PHASE_LAUNCH;
  time_ms(&s_launch_sec0, &s_launch_ms0);
  s_launch_timer = app_timer_register(LAUNCH_FRAME_MS, prv_launch_step, NULL);
}

static void prv_launch_stop(void) {
  if (s_launch_timer) { app_timer_cancel(s_launch_timer); s_launch_timer = NULL; }
}

// Settings changed which view the face rests on (Info's Show or Layout): replay the launch so the new choice
// shows at once, exactly as it would after reopening the face, rather than only at the next launch (TB-LUM-03,
// fixed 2026-12-09). Whatever was running stops first: any animation, the 1 min timer and an earlier launch.
// The digits are read fresh, since a minute change cut short may not have swapped them yet.
static void prv_relaunch(void) {
  prv_launch_stop();
  prv_cancel_shake1();
  if (s_timer) { app_timer_cancel(s_timer); s_timer = NULL; }
  s_info_slide_dir = 0; s_info_slide_step = 0;
  s_minute_anim = false; s_overshot = false; s_ease_idx = 0; s_anim_step = 0;
  s_digit_pending = false;
  time_t now = time(NULL);
  struct tm *lt = localtime(&now);
  s_hour = lt->tm_hour; s_minute = lt->tm_min;
  s_h_min = H_MIN;
  prv_launch_start(prv_always_on_layout());
}

static void accel_tap_handler(AccelAxisType axis, int32_t direction) {
  if (s_phase != PHASE_DONE) return;
  if (s_cfg_info_mode == INFO_MODE_OFF || s_cfg_info_mode == INFO_MODE_ALWAYS) return;
  if (s_layout == LAYOUT_FULL) {
    prv_enter_info_layout(prv_info_layout_for_shake());
    if (s_cfg_info_mode == INFO_MODE_SHAKE1) prv_schedule_shake1();
  } else {
    prv_return_to_full();
  }
  layer_mark_dirty(s_canvas_layer);
}
// ---- Environment cache ----
// Weather, UV and AQI are dropped once they are WEATHER_MAX_AGE old ("hide > mislead": "--" beats an old reading
// passed off as current). Sunrise and sunset have their own, longer limit (SOLAR_MAX_AGE, in prv_solar_window).
static void prv_age_out_env(time_t now) {
  if (s_weather_ts > 0 && (now - s_weather_ts) > WEATHER_MAX_AGE) {
    s_weather_temp_f = -999; s_weather_temp_c = -999; s_weather_ts = 0;
  }
  if (s_uv_ts > 0 && (now - s_uv_ts) > WEATHER_MAX_AGE)   { s_uv_index = -1; s_uv_ts = 0; }
  if (s_aqi_ts > 0 && (now - s_aqi_ts) > WEATHER_MAX_AGE) { s_aqi = -1;      s_aqi_ts = 0; }
}

// The last phone data, kept in flash so a relaunch (leaving the face for an app, a notification on some watches,
// a reinstall) shows it at once instead of blank lines until the phone's next update, which can be 30 minutes
// away. Each reading keeps the time it arrived, so a cached one still ages out exactly as a live one would.
// Added 2026-12-07; a watch without the key simply starts empty, as before.
typedef struct {
  int16_t temp_f, temp_c, code, uv, aqi;
  time_t  weather_ts, uv_ts, aqi_ts;
  time_t  sunrise, sunset, sunrise_tom, solar_rx;
} EnvCache;
#define ENV_RESAVE_S (2 * SECONDS_PER_HOUR)   // rewrite an unchanged cache once its stored times are this old

static void prv_save_env(void) {
  EnvCache c = {
    .temp_f = (int16_t)s_weather_temp_f, .temp_c = (int16_t)s_weather_temp_c, .code = (int16_t)s_weather_code,
    .uv = (int16_t)s_uv_index, .aqi = (int16_t)s_aqi,
    .weather_ts = s_weather_ts, .uv_ts = s_uv_ts, .aqi_ts = s_aqi_ts,
    .sunrise = s_sunrise_ts, .sunset = s_sunset_ts, .sunrise_tom = s_sunrise_tom_ts, .solar_rx = s_solar_rx_ts,
  };
  // Each delivery brings new receive times, so writing every one cost a flash write every 30 minutes and at every
  // start. Now the blob is written only when a shown value changed or a stored time is ENV_RESAVE_S old: about a
  // dozen writes a day (round 2 review, 2026-12-13: TB-CDU-06). Skipped writes leave the older times in flash, so
  // after a relaunch a cached reading ages out a little early, never late.
  EnvCache old;
  if (persist_read_data(PERSIST_ENV_CACHE, &old, sizeof(old)) == (int)sizeof(old)
      && old.temp_f == c.temp_f && old.temp_c == c.temp_c && old.code == c.code && old.uv == c.uv && old.aqi == c.aqi
      && old.sunrise == c.sunrise && old.sunset == c.sunset && old.sunrise_tom == c.sunrise_tom
      && c.weather_ts - old.weather_ts < ENV_RESAVE_S && c.uv_ts - old.uv_ts < ENV_RESAVE_S
      && c.aqi_ts - old.aqi_ts < ENV_RESAVE_S && c.solar_rx - old.solar_rx < ENV_RESAVE_S) return;
  persist_write_data(PERSIST_ENV_CACHE, &c, sizeof(c));
}

static void prv_load_env(void) {
  EnvCache c;
  if (persist_read_data(PERSIST_ENV_CACHE, &c, sizeof(c)) != (int)sizeof(c)) return;   // none yet, or another shape
  if (c.weather_ts > 0) { s_weather_temp_f = c.temp_f; s_weather_temp_c = c.temp_c; s_weather_code = c.code;
                          s_weather_ts = c.weather_ts; }
  if (c.uv_ts > 0)      { s_uv_index = c.uv;  s_uv_ts = c.uv_ts; }
  if (c.aqi_ts > 0)     { s_aqi = c.aqi;      s_aqi_ts = c.aqi_ts; }
  if (c.solar_rx > 0)   { s_sunrise_ts = c.sunrise; s_sunset_ts = c.sunset; s_sunrise_tom_ts = c.sunrise_tom;
                          s_solar_rx_ts = c.solar_rx; }
  prv_age_out_env(time(NULL));   // a cache older than the limits shows nothing, like a live reading would
}

static void tick_handler(struct tm *t, TimeUnits units) {
  // All layouts now animate on minute change
  bool animated = (s_layout == LAYOUT_FULL || s_layout == LAYOUT_INFO
                   || s_layout == LAYOUT_STACK_L || s_layout == LAYOUT_STACK_R);
  if (s_phase == PHASE_DONE && animated) {
    s_pending_hour=t->tm_hour; s_pending_minute=t->tm_min; s_digit_pending=true;
    s_h_min=H_MIN;
    if (s_layout == LAYOUT_INFO) {
      // When the wide digits already sit at (or under Quick View, below) H_MIN, a blink down to
      // H_MIN would barely move. Let it squish to H_ABSOLUTE_MIN so the minute change still shows.
      if (s_target_h <= H_MIN) s_h_min = H_ABSOLUTE_MIN;
      prv_start_fast_blink(true);
    } else if (s_layout == LAYOUT_STACK_L || s_layout == LAYOUT_STACK_R) {
      // Stacked blink: set s_h and s_target_h to per-pair height dh so the blink
      // animates dh -> H_ABSOLUTE_MIN -> dh (not full-screen height -> H_ABSOLUTE_MIN).
      // H_ABSOLUTE_MIN gives enough travel for a visible animation on small stacked digits.
      Layer *_root = window_get_root_layer(s_window);
      GRect _ub = prv_view_bounds(_root);
      int _dh = prv_compute_stacked_h(_ub.size.h);
      s_stk_h_start = _dh;
      s_h = _dh;
      s_target_h = _dh;
      s_h_min = H_ABSOLUTE_MIN;  // deeper floor -> more visible animation on small digits
      prv_start_fast_blink(true);
    } else {
      s_minute_anim = true; s_phase = PHASE_ANTICIPATE; schedule(ANTICIPATION_MS);
    }
  } else if (s_phase == PHASE_SQUISH) {
    s_pending_hour=t->tm_hour; s_pending_minute=t->tm_min; s_digit_pending=true;
  } else { s_hour=t->tm_hour; s_minute=t->tm_min; layer_mark_dirty(s_canvas_layer); }
#if defined(PBL_HEALTH)
  prv_update_health();
#endif
  prv_age_out_env(time(NULL));
}
static void battery_handler(BatteryChargeState state) {
  s_battery_pct=state.charge_percent; s_charging=state.is_charging; layer_mark_dirty(s_canvas_layer);
}
// Phone connection changes. On a disconnect the watch double-buzzes, unless "Buzz on Bluetooth loss" is off or Quiet
// Time (the watch's do-not-disturb) is on, as the system's own alerts do: a phone that drops off overnight shouldn't
// wake anyone. A Bluetooth info line, if one is chosen, shows "no bt" either way. Not called at launch: init only
// peeks at the connection, so opening the face never buzzes.
static void bt_handler(bool connected) {
  s_bt_connected = connected;
  if (!connected && s_cfg_bt_buzz && !quiet_time_is_active()) vibes_double_pulse();
  layer_mark_dirty(s_canvas_layer);
}
// CLOCK STYLE FOR THE SETTINGS PAGE. The phone can't see the watch's 12/24-hour setting, and the page's leading-zero
// choice ("08:04" or "8:04") only matters on a 12-hour clock, so the watch tells the phone once per launch and the
// page hides the choice on a 24-hour watch (Sterling, 2026-12-11: "Hide it"). Sent after the first message from the
// phone, when its JS is surely running (a message sent before that is refused). Changing the watch's setting closes
// the face, so the next launch reports the new value. If the send fails, the phone keeps the last value it heard,
// and with none it shows the choice, as before. (Left off aplite at first for memory; on since 2026-12-11, once
// leaving the health icons off aplite freed about a kilobyte.)
static bool s_clock_reported = false;
static void prv_report_clock_style(void) {
  if (s_clock_reported) return;
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) != APP_MSG_OK) return;
  dict_write_uint8(out, MESSAGE_KEY_Clock24h, clock_is_24h_style() ? 1 : 0);
  if (app_message_outbox_send() == APP_MSG_OK) s_clock_reported = true;
}

static void inbox_received(DictionaryIterator *iter, void *context) {
#ifdef QA_SETUP
  return;  // QA fixture build: ignore phone settings and weather so the scenario stays fixed
#endif
  prv_report_clock_style();
  Tuple *t;
  t = dict_find(iter, MESSAGE_KEY_WeatherTempF); if(t) { s_weather_temp_f=(int)t->value->int32; s_weather_ts = time(NULL); }
  t = dict_find(iter, MESSAGE_KEY_WeatherTempC); if(t) s_weather_temp_c=(int)t->value->int32;
  t = dict_find(iter, MESSAGE_KEY_WeatherCode);  if(t) s_weather_code=(int)t->value->int32;
  // Sun times arrive as Unix seconds. Each is kept as a full time (see prv_solar_window); a set that arrives is
  // stamped so it can age out if the phone goes quiet for days.
  t = dict_find(iter, MESSAGE_KEY_SunriseTime);
  if(t) { s_sunrise_ts = (time_t)(uint32_t)t->value->uint32; s_solar_rx_ts = time(NULL); }
  t = dict_find(iter, MESSAGE_KEY_SunsetTime);
  if(t) { s_sunset_ts = (time_t)(uint32_t)t->value->uint32; s_solar_rx_ts = time(NULL); }
  t = dict_find(iter, MESSAGE_KEY_UvIndex);
  if(t) { s_uv_index = (int)t->value->int32; s_uv_ts = time(NULL); }
  t = dict_find(iter, MESSAGE_KEY_AqiIndex);
  if(t) { s_aqi = (int)t->value->int32; s_aqi_ts = time(NULL); }
  t = dict_find(iter, MESSAGE_KEY_SunriseTomorrow);
  if(t) { s_sunrise_tom_ts = (time_t)(uint32_t)t->value->uint32; s_solar_rx_ts = time(NULL); }
  // Anything above that arrived goes to the cache (each update carries the whole set, so one write covers it).
  if (dict_find(iter, MESSAGE_KEY_WeatherTempF) || dict_find(iter, MESSAGE_KEY_SunriseTime) ||
      dict_find(iter, MESSAGE_KEY_UvIndex) || dict_find(iter, MESSAGE_KEY_AqiIndex)) prv_save_env();

  // Settings from the config page. Each value is checked before use: a mode out of range falls back to the
  // shipping default rather than Debug, and the config is written to flash only when a settings key arrived,
  // never on the half-hourly weather update.
  bool cfg_changed = false;
  // Show and Layout decide which view the face rests on, so a real change to either replays the launch below.
  // The page sends every key on each save, so compare against the old values rather than reacting to arrival.
  const InfoMode   old_mode   = s_cfg_info_mode;
  const InfoLayout old_layout = s_cfg_info_layout;
  t = dict_find(iter, MESSAGE_KEY_CfgInfoMode);
  if(t) { int m = (int)t->value->int32;
          s_cfg_info_mode = (m >= INFO_MODE_DEBUG && m <= INFO_MODE_SHAKE1) ? (InfoMode)m : INFO_MODE_SHAKE;
          cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgInfoLayout);
  if(t) { int l = (int)t->value->int32;
          s_cfg_info_layout = (l >= INFO_LAYOUT_WIDE && l <= INFO_LAYOUT_STACK_R) ? (InfoLayout)l : PBL_IF_ROUND_ELSE(INFO_LAYOUT_WIDE, INFO_LAYOUT_STACK_L);
          cfg_changed = true; }
  const bool view_changed = (s_cfg_info_mode != old_mode || s_cfg_info_layout != old_layout);
  t = dict_find(iter, MESSAGE_KEY_CfgTempUnit);
  if(t) { s_cfg_temp_f = (t->value->int32 == 0); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgDistUnit);
  if(t) { s_cfg_dist_mi = (t->value->int32 == 0); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgInvert);
  if(t) { s_cfg_invert = (t->value->int32 != 0); cfg_changed = true; }
  // CfgLeadingZero: 1 keeps "08:04" (the default), 0 shows "8:04".
  t = dict_find(iter, MESSAGE_KEY_CfgLeadingZero);
  if(t) { s_cfg_no_lead_zero = (t->value->int32 == 0); cfg_changed = true; }
  // CfgBtBuzz: 1 double-buzzes when the phone disconnects (the default), 0 stays quiet.
  t = dict_find(iter, MESSAGE_KEY_CfgBtBuzz);
  if(t) { s_cfg_bt_buzz = (t->value->int32 != 0); cfg_changed = true; }
#if HAS_LARGE
  // CfgWideLarge: bit 0 a large line above the digits, bit 1 below (see HAS_LARGE; other watches ignore it).
  t = dict_find(iter, MESSAGE_KEY_CfgWideLarge);
  if(t) { s_cfg_wide_large = (uint8_t)(t->value->int32 & 3); cfg_changed = true; }
#endif
  t = dict_find(iter, MESSAGE_KEY_CfgColorMode);
  if(t) { s_cfg_color_mode = prv_valid_color_mode((int)t->value->int32); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgColorBg);
  if(t) { s_cfg_col_bg = (uint8_t)(t->value->int32 & 0x3f); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgColorDigH);
  if(t) { s_cfg_col_dig_h = (uint8_t)(t->value->int32 & 0x3f); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgColorDigM);
  if(t) { s_cfg_col_dig_m = (uint8_t)(t->value->int32 & 0x3f); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgColorShadow);
  if(t) { s_cfg_col_shadow = (uint8_t)(t->value->int32 & 0x3f); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgColorColon);
  if(t) { s_cfg_col_colon = (uint8_t)(t->value->int32 & 0x3f); cfg_changed = true; }
#if defined(PBL_COLOR)
  // 2026-12-11: the colon's and minutes' shadow, and the info line colors as one byte array (wide 1-6, then
  // stacked 1-8), which keeps the settings message well inside the 512-byte inbox. CfgColorInfo, the one info
  // color before this, is no longer sent.
  t = dict_find(iter, MESSAGE_KEY_CfgColorShColon);
  if(t) { s_cfg_col_sh_colon = (uint8_t)(t->value->int32 & 0x3f); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgColorShM);
  if(t) { s_cfg_col_sh_m = (uint8_t)(t->value->int32 & 0x3f); cfg_changed = true; }
  t = dict_find(iter, MESSAGE_KEY_CfgColorLines);
  if(t && t->type == TUPLE_BYTE_ARRAY) {
    const uint8_t *d = t->value->data;   // a pointer: data is declared as a zero-length array
    for (int i = 0; i < LINE_COLORS && i < t->length; i++) s_cfg_col_line[i] = d[i] & 0x3f;
    cfg_changed = true;
  }
#endif
  for (int i = 0; i < WIDE_SLOTS; i++) {
    t = dict_find(iter, MESSAGE_KEY_CfgWide1 + i);
    if(t) { s_cfg_wide[i] = prv_valid_slot((int)t->value->int32); cfg_changed = true; }
  }
#if HAS_EXTRA
  // Each wide slot's extra, one byte each (a byte array, like the line colors).
  t = dict_find(iter, MESSAGE_KEY_CfgWideExtra);
  if(t && t->type == TUPLE_BYTE_ARRAY) {
    const uint8_t *d = t->value->data;
    for (int i = 0; i < WIDE_SLOTS; i++) s_cfg_wide_x[i] = (uint8_t)prv_valid_slot(i < t->length ? d[i] : 0);
    cfg_changed = true;
  }
#endif
  for (int i = 0; i < STACK_SLOTS; i++) {
    t = dict_find(iter, MESSAGE_KEY_CfgStack1 + i);
    if(t) { s_cfg_stack[i] = prv_valid_slot((int)t->value->int32); cfg_changed = true; }
  }
  if (cfg_changed) prv_save_config();
  if (view_changed) prv_relaunch();
  else prv_update_targets();
  layer_mark_dirty(s_canvas_layer);
}
static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  // The face draws on its own canvas layer. If aplite's heap is too short for it, draw on the window's root
  // layer instead: the face still shows the time. Until 2026-12-13 a failed layer_create went unchecked and
  // the app faulted at launch on the release SDK (round 2 review: TB-LUM2-08).
  s_canvas_layer = layer_create(layer_get_bounds(root));
  if (s_canvas_layer) {
    layer_add_child(root, s_canvas_layer);
  } else {
    APP_LOG(APP_LOG_LEVEL_WARNING, "no canvas layer, drawing on the window");
    s_canvas_layer = root;
  }
  layer_set_update_proc(s_canvas_layer, draw_layer);
  GRect ub = prv_view_bounds(root);
  s_target_h = prv_compute_target_h(ub.size.h, s_layout); s_h = s_target_h;
#if !defined(PBL_PLATFORM_APLITE)  // aplite has no Quick View (the SDK compiles the call to nothing)
  unobstructed_area_service_subscribe((UnobstructedAreaHandlers){ .change = unobstructed_change }, NULL);
#endif
  accel_tap_service_subscribe(accel_tap_handler);
  s_phase = PHASE_DONE; s_overshot = false; s_ease_idx = 0; s_minute_anim = false;
  prv_launch_start(prv_always_on_layout());   // the face builds itself (see "LAUNCH ANIMATION")
  layer_mark_dirty(s_canvas_layer);
}
static void window_unload(Window *window) {
  prv_launch_stop();
  unobstructed_area_service_unsubscribe();
  accel_tap_service_unsubscribe();
  if (s_timer) { app_timer_cancel(s_timer); s_timer = NULL; }
  prv_cancel_shake1();
  if (s_canvas_layer != window_get_root_layer(window)) layer_destroy(s_canvas_layer);   // the window owns its root
}
#if defined(PBL_HEALTH)
// See s_has_hr.
static bool prv_watch_has_hr(void) {
#if defined(PBL_PLATFORM_EMERY)
  return true;                                    // Pebble Time 2, old and new: all have the sensor
#elif defined(PBL_PLATFORM_DIORITE)
  return watch_info_get_model() == WATCH_INFO_MODEL_PEBBLE_2_HR;   // the SE and Pebble 2 Duo don't
#else
  return false;                                   // basalt, chalk, gabbro, flint
#endif
}
#endif

static void init(void) {
#if defined(PBL_HEALTH)
  s_has_hr = prv_watch_has_hr();
#endif
  s_fg = GColorWhite; s_fg_hr = GColorWhite; s_fg_mn = GColorWhite; s_fg_colon = GColorWhite;
  s_bg = GColorBlack; s_shadow_h = GColorBlack; s_shadow_m = GColorBlack; s_shadow_colon = GColorBlack;
  prv_load_config();
  prv_load_env();
#ifdef QA_SETUP
  QA_SETUP();
#endif
  // Always on starts on full time too: the launch lands there, then moves into the info layout (window_load).
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers){ .load=window_load, .unload=window_unload });
  window_stack_push(s_window, true);
  time_t now = time(NULL); struct tm *t = localtime(&now);
  s_hour = t->tm_hour; s_minute = t->tm_min;
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  battery_handler(battery_state_service_peek());
  bluetooth_connection_service_subscribe(bt_handler);
  s_bt_connected = bluetooth_connection_service_peek();
#if defined(PBL_HEALTH)
  prv_update_health();
#endif
  app_message_register_inbox_received(inbox_received);
  // The outbox only carries the clock style (prv_report_clock_style). If the heap can't spare the buffers, the
  // face runs on its saved settings and cached weather; the phone resends both on the next launch.
  if (app_message_open(512, 64) != APP_MSG_OK) APP_LOG(APP_LOG_LEVEL_WARNING, "inbox open failed");
}
static void deinit(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  bluetooth_connection_service_unsubscribe();
  prv_cancel_shake1();
  window_destroy(s_window);
}
int main(void) { init(); app_event_loop(); deinit(); }
