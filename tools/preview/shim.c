// shim.c -- a small stand-in for the Pebble SDK, so TallBoy's own main.c can run in the settings page's preview.
//
// tb.c includes main.c and then this file, so the face's real layout and drawing code runs unchanged and draws
// into an 8-bit framebuffer here (one GColor8 byte a pixel, as on a color Pebble). The settings page reads that
// framebuffer and paints it on a canvas. Nothing in here decides where anything goes: it only answers the calls
// the face makes (draw a rect, measure a string, what time is it, how many steps), so a layout change in main.c
// shows up in the preview the next time it is built, with no second copy of the layout to keep in step.
//
// What is approximate: the rasterizers below are simple ones written for this preview, not PebbleOS's own, so
// round ends and diagonals can differ by a pixel at their edges. Text is exact: it is drawn from the system font
// files themselves (fonts.inc).

#include "fonts.inc"

#define SH_W PBL_DISPLAY_WIDTH
#define SH_H PBL_DISPLAY_HEIGHT

// ---- the framebuffer the page reads ------------------------------------------------------------------------
uint8_t sh_fb[SH_W * SH_H];
__attribute__((export_name("sh_fb_ptr"))) uint8_t *sh_fb_ptr(void) { return sh_fb; }
__attribute__((export_name("sh_width")))  int sh_width(void)  { return SH_W; }
__attribute__((export_name("sh_height"))) int sh_height(void) { return SH_H; }

// ---- the bits of libc the face uses (there is no libc in the page) ----------------------------------------
void *memcpy(void *d, const void *s, size_t n) { uint8_t *a = d; const uint8_t *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n) {
  uint8_t *a = d; const uint8_t *b = s;
  if (a < b) { while (n--) *a++ = *b++; } else { a += n; b += n; while (n--) *--a = *--b; }
  return d;
}
void *memset(void *d, int c, size_t n) { uint8_t *a = d; while (n--) *a++ = (uint8_t)c; return d; }
int memcmp(const void *x, const void *y, size_t n) {
  const uint8_t *a = x, *b = y; for (; n; n--, a++, b++) if (*a != *b) return *a - *b; return 0;
}
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (uint8_t)*a - (uint8_t)*b; }
char *strncpy(char *d, const char *s, size_t n) { size_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
int abs(int x) { return x < 0 ? -x : x; }

// snprintf with the conversions the face uses: %d %i %u %ld %x %c %s, with width, zero fill and '-'.
static void sh_put(char **p, char *end, char c) { if (*p < end) **p = c; (*p)++; }
#undef vsnprintf
#undef snprintf
static int sh_vsnprintf(char *buf, size_t size, const char *fmt, va_list ap) {
  char *p = buf, *end = size ? buf + size - 1 : buf;
  for (; *fmt; fmt++) {
    if (*fmt != '%') { sh_put(&p, end, *fmt); continue; }
    fmt++;
    bool left = false, zero = false; int width = 0, prec = -1;
    for (;; fmt++) { if (*fmt == '-') left = true; else if (*fmt == '0') zero = true; else break; }
    if (*fmt == '*') { width = va_arg(ap, int); fmt++; } else while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
    if (*fmt == '.') { fmt++; prec = 0; if (*fmt == '*') { prec = va_arg(ap, int); fmt++; } else while (*fmt >= '0' && *fmt <= '9') prec = prec * 10 + (*fmt++ - '0'); }
    while (*fmt == 'l' || *fmt == 'h') fmt++;
    char tmp[24]; const char *s = tmp; int len = 0;
    switch (*fmt) {
      case 'd': case 'i': case 'u': case 'x': {
        long v = (*fmt == 'u' || *fmt == 'x') ? (long)va_arg(ap, unsigned) : (long)va_arg(ap, int);
        bool neg = v < 0; unsigned long u = neg ? -(unsigned long)v : (unsigned long)v;
        int base = *fmt == 'x' ? 16 : 10; char r[24]; int n = 0;
        do { r[n++] = "0123456789abcdef"[u % base]; u /= base; } while (u);
        if (neg) tmp[len++] = '-';
        int pad = (zero && !left) ? width - n - (neg ? 1 : 0) : 0;
        while (pad-- > 0) tmp[len++] = '0';
        while (n) tmp[len++] = r[--n];
        break; }
      case 'c': tmp[0] = (char)va_arg(ap, int); len = 1; break;
      case 's': s = va_arg(ap, const char *); if (!s) s = "(null)"; len = (int)strlen(s); if (prec >= 0 && prec < len) len = prec; break;
      case '%': tmp[0] = '%'; len = 1; break;
      default: tmp[0] = '?'; len = 1; break;
    }
    int pad = width - len;
    if (!left) while (pad-- > 0) sh_put(&p, end, ' ');
    for (int i = 0; i < len; i++) sh_put(&p, end, s[i]);
    if (left) while (pad-- > 0) sh_put(&p, end, ' ');
  }
  if (size) *(p < end ? p : end) = 0;
  return (int)(p - buf);
}
int snprintf(char *buf, size_t size, const char *fmt, ...) {
  va_list ap; va_start(ap, fmt); int n = sh_vsnprintf(buf, size, fmt, ap); va_end(ap); return n;
}
void app_log(uint8_t lvl, const char *file, int line, const char *fmt, ...) {}

// ---- time: a simulated clock the page sets -----------------------------------------------------------------
static int64_t sh_now_ms = 0;          // simulated milliseconds since the epoch, local time (no time zones here)
__attribute__((export_name("sh_set_time"))) void sh_set_time(double epoch_s) { sh_now_ms = (int64_t)epoch_s * 1000; }
time_t time(time_t *t) { time_t s = (time_t)(sh_now_ms / 1000); if (t) *t = s; return s; }
uint16_t time_ms(time_t *t, uint16_t *ms) { if (t) *t = (time_t)(sh_now_ms / 1000); uint16_t m = (uint16_t)(sh_now_ms % 1000); if (ms) *ms = m; return m; }
static struct tm sh_tm;
struct tm *localtime(const time_t *tp) {
  long t = (long)*tp, days = t / 86400, rem = t % 86400;
  if (rem < 0) { rem += 86400; days--; }
  sh_tm.tm_hour = rem / 3600; sh_tm.tm_min = (rem % 3600) / 60; sh_tm.tm_sec = rem % 60;
  sh_tm.tm_wday = (int)((days + 4) % 7); if (sh_tm.tm_wday < 0) sh_tm.tm_wday += 7;
  // days to civil date (Howard Hinnant's algorithm)
  long z = days + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
  long doe = z - era * 146097, yoe = (doe - doe/1460 + doe/36524 - doe/146096) / 365;
  long y = yoe + era * 400, doy = doe - (365*yoe + yoe/4 - yoe/100), mp = (5*doy + 2)/153;
  long d = doy - (153*mp + 2)/5 + 1, m = mp < 10 ? mp + 3 : mp - 9; y += (m <= 2);
  sh_tm.tm_mday = (int)d; sh_tm.tm_mon = (int)m - 1; sh_tm.tm_year = (int)y - 1900;
  static const int cum[12] = {0,31,59,90,120,151,181,212,243,273,304,334};
  bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  sh_tm.tm_yday = cum[m - 1] + (int)d - 1 + (leap && m > 2);
  sh_tm.tm_isdst = 0;
  return &sh_tm;
}
time_t time_start_of_today(void) { time_t t = time(NULL); return t - (t % 86400); }
bool clock_is_24h_style(void) { return false; }    // previews use 12-hour time (Sterling, 2026-12-23)

// ---- timers: fired by the page, in simulated time ----------------------------------------------------------
typedef struct { bool used; int64_t due; AppTimerCallback cb; void *data; } ShTimer;
static ShTimer sh_timers[16];
AppTimer *app_timer_register(uint32_t ms, AppTimerCallback cb, void *data) {
  for (int i = 0; i < 16; i++) if (!sh_timers[i].used) {
    sh_timers[i] = (ShTimer){ true, sh_now_ms + ms, cb, data }; return (AppTimer *)&sh_timers[i];
  }
  return NULL;
}
void app_timer_cancel(AppTimer *h) { if (h) ((ShTimer *)h)->used = false; }
bool app_timer_reschedule(AppTimer *h, uint32_t ms) { if (!h) return false; ((ShTimer *)h)->due = sh_now_ms + ms; return true; }
// Advances the clock by ms, firing each timer when its time comes. Returns how many timers are still waiting.
__attribute__((export_name("sh_advance"))) int sh_advance(int ms) {
  int64_t end = sh_now_ms + ms;
  for (;;) {
    int best = -1;
    for (int i = 0; i < 16; i++) if (sh_timers[i].used && sh_timers[i].due <= end && (best < 0 || sh_timers[i].due < sh_timers[best].due)) best = i;
    if (best < 0) break;
    if (sh_timers[best].due > sh_now_ms) sh_now_ms = sh_timers[best].due;
    ShTimer t = sh_timers[best]; sh_timers[best].used = false;
    t.cb(t.data);
  }
  sh_now_ms = end;
  int n = 0; for (int i = 0; i < 16; i++) n += sh_timers[i].used; return n;
}

// ---- persistent storage: in memory, empty at each boot --------------------------------------------------------
typedef struct { bool used; uint32_t key; int size; uint8_t data[256]; } ShPersist;
static ShPersist sh_persist[48];
static ShPersist *sh_pfind(uint32_t key) { for (int i = 0; i < 48; i++) if (sh_persist[i].used && sh_persist[i].key == key) return &sh_persist[i]; return NULL; }
bool persist_exists(const uint32_t key) { return sh_pfind(key) != NULL; }
int persist_get_size(const uint32_t key) { ShPersist *p = sh_pfind(key); return p ? p->size : E_DOES_NOT_EXIST; }
int persist_read_data(const uint32_t key, void *buf, const size_t n) {
  ShPersist *p = sh_pfind(key); if (!p) return E_DOES_NOT_EXIST;
  int m = p->size < (int)n ? p->size : (int)n; memcpy(buf, p->data, m); return m;
}
int persist_write_data(const uint32_t key, const void *data, const size_t n) {
  ShPersist *p = sh_pfind(key);
  if (!p) for (int i = 0; i < 48 && !p; i++) if (!sh_persist[i].used) { p = &sh_persist[i]; p->used = true; p->key = key; }
  if (!p) return E_OUT_OF_STORAGE;
  int m = n > 256 ? 256 : (int)n; memcpy(p->data, data, m); p->size = m; return m;
}
int32_t persist_read_int(const uint32_t key) { int32_t v = 0; persist_read_data(key, &v, sizeof v); return v; }
status_t persist_write_int(const uint32_t key, const int32_t v) { return persist_write_data(key, &v, sizeof v); }
status_t persist_delete(const uint32_t key) { ShPersist *p = sh_pfind(key); if (p) p->used = false; return S_SUCCESS; }

// ---- health, battery, Bluetooth, watch model: values the page sets ------------------------------------------
static int32_t sh_health[16] = {0};    // indexed by HealthMetric
static int32_t sh_health_avg = 0, sh_health_avg_day = 0;
__attribute__((export_name("sh_set_health"))) void sh_set_health(int metric, int value) { if (metric >= 0 && metric < 16) sh_health[metric] = value; }
__attribute__((export_name("sh_set_typical"))) void sh_set_typical(int by_now, int whole_day) { sh_health_avg = by_now; sh_health_avg_day = whole_day; }
// Classic (aplite) has no Pebble Health: its SDK makes these calls macros, so they are left to it there.
#if defined(PBL_HEALTH)
HealthServiceAccessibilityMask health_service_metric_accessible(HealthMetric m, time_t a, time_t b) { return HealthServiceAccessibilityMaskAvailable; }
HealthServiceAccessibilityMask health_service_metric_averaged_accessible(HealthMetric m, time_t a, time_t b, HealthServiceTimeScope s) { return HealthServiceAccessibilityMaskAvailable; }
// Heart rate only where the watch has a sensor (Time 2, and the Pebble 2 HR, which the preview can't tell apart).
HealthServiceAccessibilityMask health_service_metric_aggregate_averaged_accessible(HealthMetric m, time_t a, time_t b, HealthAggregation g, HealthServiceTimeScope s) {
#if defined(PBL_PLATFORM_EMERY) || defined(PBL_PLATFORM_DIORITE)
  return HealthServiceAccessibilityMaskAvailable;
#else
  return HealthServiceAccessibilityMaskNotSupported;
#endif
}
HealthValue health_service_sum_today(HealthMetric m) { return (m >= 0 && m < 16) ? sh_health[m] : 0; }
HealthValue health_service_sum(HealthMetric m, time_t a, time_t b) { return health_service_sum_today(m); }
HealthValue health_service_peek_current_value(HealthMetric m) { return health_service_sum_today(m); }
HealthValue health_service_sum_averaged(HealthMetric m, time_t a, time_t b, HealthServiceTimeScope s) {
  return (b - time_start_of_today() >= 86400) ? sh_health_avg_day : sh_health_avg;
}
#endif
static uint8_t sh_batt = 60;
__attribute__((export_name("sh_set_battery"))) void sh_set_battery(int pct) { sh_batt = (uint8_t)pct; }
BatteryChargeState battery_state_service_peek(void) { return (BatteryChargeState){ .charge_percent = sh_batt, .is_charging = false, .is_plugged = false }; }
void battery_state_service_subscribe(BatteryStateHandler h) {}
void battery_state_service_unsubscribe(void) {}
bool bluetooth_connection_service_peek(void) { return true; }
void bluetooth_connection_service_subscribe(ConnectionHandler h) {}
void bluetooth_connection_service_unsubscribe(void) {}
WatchInfoModel watch_info_get_model(void) { return WATCH_INFO_MODEL_UNKNOWN; }
void vibes_double_pulse(void) {}
void tick_timer_service_subscribe(TimeUnits u, TickHandler h) {}
void tick_timer_service_unsubscribe(void) {}
static AccelTapHandler sh_tap;
void accel_tap_service_subscribe(AccelTapHandler h) { sh_tap = h; }
void accel_tap_service_unsubscribe(void) { sh_tap = NULL; }
// A flick of the wrist, as the accelerometer would report it.
__attribute__((export_name("sh_tap"))) void sh_tap_now(void) { if (sh_tap) sh_tap(ACCEL_AXIS_Y, 1); }
#if !defined(PBL_PLATFORM_APLITE)   // aplite's SDK makes these macros
void unobstructed_area_service_subscribe(UnobstructedAreaHandlers h, void *c) {}
void unobstructed_area_service_unsubscribe(void) {}
#endif

// ---- settings and weather: a dictionary the page fills, handed to the face's own inbox handler ---------------
static AppMessageInboxReceived sh_inbox;
AppMessageInboxReceived app_message_register_inbox_received(AppMessageInboxReceived cb) { AppMessageInboxReceived o = sh_inbox; sh_inbox = cb; return o; }
AppMessageResult app_message_open(const uint32_t a, const uint32_t b) { return APP_MSG_OK; }
AppMessageResult app_message_outbox_begin(DictionaryIterator **it) { return APP_MSG_BUSY; }
AppMessageResult app_message_outbox_send(void) { return APP_MSG_BUSY; }
DictionaryResult dict_write_int(DictionaryIterator *it, const uint32_t key, const void *v, const uint8_t w, const bool s) { return DICT_OK; }
static uint8_t sh_tuples[64][sizeof(Tuple) + 20];
static int sh_ntuples = 0;
__attribute__((export_name("sh_dict_clear"))) void sh_dict_clear(void) { sh_ntuples = 0; }
__attribute__((export_name("sh_dict_int"))) void sh_dict_int(uint32_t key, int32_t v) {
  if (sh_ntuples >= 64) return;
  Tuple *t = (Tuple *)sh_tuples[sh_ntuples++];
  t->key = key; t->type = TUPLE_INT; t->length = 4; t->value->int32 = v;
}
__attribute__((export_name("sh_dict_bytes"))) void sh_dict_bytes(uint32_t key, const uint8_t *d, int n) {
  if (sh_ntuples >= 64 || n > 16) return;
  Tuple *t = (Tuple *)sh_tuples[sh_ntuples++];
  t->key = key; t->type = TUPLE_BYTE_ARRAY; t->length = (uint16_t)n; memcpy(t->value->data, d, n);
}
static uint8_t sh_bytes_in[16];
__attribute__((export_name("sh_bytes_ptr"))) uint8_t *sh_bytes_ptr(void) { return sh_bytes_in; }
Tuple *dict_find(const DictionaryIterator *it, const uint32_t key) {
  for (int i = 0; i < sh_ntuples; i++) { Tuple *t = (Tuple *)sh_tuples[i]; if (t->key == key) return t; }
  return NULL;
}
__attribute__((export_name("sh_dict_send"))) void sh_dict_send(void) { DictionaryIterator it; if (sh_inbox) sh_inbox(&it, NULL); }

// ---- windows and layers --------------------------------------------------------------------------------------
struct Layer { GRect frame; LayerUpdateProc proc; struct Layer *child; };
struct Window { struct Layer root; WindowHandlers h; GColor bg; };
static struct Window sh_win; static struct Layer sh_layers[4]; static int sh_nlayers = 0;
static struct Window *sh_top;
Window *window_create(void) { memset(&sh_win, 0, sizeof sh_win); sh_win.root.frame = GRect(0, 0, SH_W, SH_H); return &sh_win; }
void window_destroy(Window *w) {}
void window_set_window_handlers(Window *w, WindowHandlers h) { w->h = h; }
void window_set_background_color(Window *w, GColor c) { w->bg = c; }
void window_stack_push(Window *w, bool animated) { sh_top = w; if (w->h.load) w->h.load(w); }
Layer *window_get_root_layer(const Window *w) { return (Layer *)&w->root; }
Layer *layer_create(GRect f) { if (sh_nlayers >= 4) return NULL; struct Layer *l = &sh_layers[sh_nlayers++]; memset(l, 0, sizeof *l); l->frame = f; return l; }
void layer_destroy(Layer *l) {}
void layer_add_child(Layer *p, Layer *c) { p->child = c; }
void layer_set_update_proc(Layer *l, LayerUpdateProc p) { l->proc = p; }
void layer_mark_dirty(Layer *l) {}
GRect layer_get_bounds(const Layer *l) { return GRect(0, 0, l->frame.size.w, l->frame.size.h); }
#if !defined(PBL_PLATFORM_APLITE)
GRect layer_get_unobstructed_bounds(const Layer *l) { return layer_get_bounds(l); }
#endif
void app_event_loop(void) {}

// ---- drawing -------------------------------------------------------------------------------------------------
struct GContext { GColor fill, stroke, text; uint8_t sw; };
static struct GContext sh_ctx;
void graphics_context_set_fill_color(GContext *c, GColor k) { c->fill = k; }
void graphics_context_set_stroke_color(GContext *c, GColor k) { c->stroke = k; }
void graphics_context_set_text_color(GContext *c, GColor k) { c->text = k; }
void graphics_context_set_stroke_width(GContext *c, uint8_t w) { c->sw = w ? w : 1; }
void graphics_context_set_antialiased(GContext *c, bool on) {}
static inline void sh_px(int x, int y, GColor k) {
  if ((unsigned)x < SH_W && (unsigned)y < SH_H && (k.argb & 0xC0)) sh_fb[y * SH_W + x] = k.argb;
}
static void sh_span(int x0, int x1, int y, GColor k) { for (int x = x0; x < x1; x++) sh_px(x, y, k); }

// Filled rect; a corner radius rounds the corners named by `corners`, a quarter circle each.
void graphics_fill_rect(GContext *c, GRect r, uint16_t radius, GCornerMask corners) {
  int x0 = r.origin.x, y0 = r.origin.y, w = r.size.w, h = r.size.h;
  if (w < 0) { x0 += w; w = -w; } if (h < 0) { y0 += h; h = -h; }
  int rad = radius; if (rad * 2 > w) rad = w / 2; if (rad * 2 > h) rad = h / 2;
  for (int y = 0; y < h; y++) {
    int il = 0, ir = 0;
    if (rad > 0) {
      int dy = -1;
      if (y < rad) dy = rad - y; else if (y >= h - rad) dy = y - (h - rad) + 1;
      if (dy > 0) {
        // inset: how far the quarter circle of radius rad sits in from the side on this row
        int in = 0; while (in < rad) { int dx = rad - in; if ((dx - 0.5) * (dx - 0.5) + (dy - 0.5) * (dy - 0.5) <= rad * rad) break; in++; }
        bool top = y < rad;
        if (top ? (corners & GCornerTopLeft) : (corners & GCornerBottomLeft)) il = in;
        if (top ? (corners & GCornerTopRight) : (corners & GCornerBottomRight)) ir = in;
      }
    }
    sh_span(x0 + il, x0 + w - ir, y0 + y, c->fill);
  }
}
void graphics_draw_pixel(GContext *c, GPoint p) { sh_px(p.x, p.y, c->stroke); }
void graphics_draw_line(GContext *c, GPoint a, GPoint b) {
  int x0 = a.x, y0 = a.y, x1 = b.x, y1 = b.y, dx = abs(x1 - x0), dy = -abs(y1 - y0);
  int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) {
    sh_px(x0, y0, c->stroke);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; }
  }
}
void graphics_draw_rect(GContext *c, GRect r) {
  int x0 = r.origin.x, y0 = r.origin.y, x1 = x0 + r.size.w - 1, y1 = y0 + r.size.h - 1;
  for (int x = x0; x <= x1; x++) { sh_px(x, y0, c->stroke); sh_px(x, y1, c->stroke); }
  for (int y = y0; y <= y1; y++) { sh_px(x0, y, c->stroke); sh_px(x1, y, c->stroke); }
}
void graphics_fill_circle(GContext *c, GPoint p, uint16_t r) {
  for (int dy = -(int)r; dy <= (int)r; dy++) for (int dx = -(int)r; dx <= (int)r; dx++)
    if (dx * dx + dy * dy <= r * r + r) sh_px(p.x + dx, p.y + dy, c->fill);
}
void graphics_draw_circle(GContext *c, GPoint p, uint16_t r) {
  for (int dy = -(int)r; dy <= (int)r; dy++) for (int dx = -(int)r; dx <= (int)r; dx++) {
    int d = dx * dx + dy * dy; if (d <= r * r + r && d > (r - 1) * (r - 1) + (r - 1)) sh_px(p.x + dx, p.y + dy, c->stroke);
  }
}
// Filled ring or disc inside rect, between two angles (TRIG_MAX_ANGLE is a full turn, 0 at 12 o'clock).
void graphics_fill_radial(GContext *c, GRect r, GOvalScaleMode mode, uint16_t inset, int32_t a0, int32_t a1) {
  double cx = r.origin.x + r.size.w / 2.0, cy = r.origin.y + r.size.h / 2.0;
  double ro = (r.size.w < r.size.h ? r.size.w : r.size.h) / 2.0, ri = ro - inset;
  bool full = a1 - a0 >= TRIG_MAX_ANGLE;
  for (int y = r.origin.y; y < r.origin.y + r.size.h; y++) for (int x = r.origin.x; x < r.origin.x + r.size.w; x++) {
    double dx = x + 0.5 - cx, dy = y + 0.5 - cy, d2 = dx * dx + dy * dy;
    if (d2 > ro * ro || (ri > 0 && d2 < ri * ri)) continue;
    if (!full) {
      int32_t ang = atan2_lookup((int16_t)(dx * 64), (int16_t)(-dy * 64));   // clockwise from 12 o'clock
      if (ang < 0) ang += TRIG_MAX_ANGLE;
      int32_t s = a0 % TRIG_MAX_ANGLE; if (s < 0) s += TRIG_MAX_ANGLE;
      int32_t e = s + (a1 - a0);
      if (!((ang >= s && ang <= e) || (ang + TRIG_MAX_ANGLE >= s && ang + TRIG_MAX_ANGLE <= e))) continue;
    }
    sh_px(x, y, c->fill);
  }
}
// Filled polygon, scanned at pixel centres.
void gpath_draw_filled(GContext *c, GPath *path) {
  int n = (int)path->num_points; if (n < 3) return;
  int ymin = 9999, ymax = -9999;
  for (int i = 0; i < n; i++) { int y = path->points[i].y + path->offset.y; if (y < ymin) ymin = y; if (y > ymax) ymax = y; }
  for (int y = ymin; y <= ymax; y++) {
    double xs[16]; int k = 0; double sy = y + 0.5;
    for (int i = 0; i < n && k < 16; i++) {
      GPoint a = path->points[i], b = path->points[(i + 1) % n];
      double ay = a.y + path->offset.y, by = b.y + path->offset.y, ax = a.x + path->offset.x, bx = b.x + path->offset.x;
      if ((ay <= sy && by > sy) || (by <= sy && ay > sy)) xs[k++] = ax + (sy - ay) * (bx - ax) / (by - ay);
    }
    for (int i = 1; i < k; i++) for (int j = i; j > 0 && xs[j - 1] > xs[j]; j--) { double t = xs[j]; xs[j] = xs[j - 1]; xs[j - 1] = t; }
    for (int i = 0; i + 1 < k; i += 2) {
      int x0 = (int)(xs[i] + 0.5), x1 = (int)(xs[i + 1] + 0.5);
      sh_span(x0, x1, y, c->fill);
    }
  }
}
// ---- the frame buffer as the face sees it (Radium copies rows of it) ------------------------------------------
// One GBitmap over sh_fb. On a round watch each row reports the columns inside the circle, as the watch's does;
// the data pointer still indexes by x, so data[x] is pixel x for min_x <= x <= max_x.
struct GBitmap { int unused; };
static struct GBitmap sh_fb_bitmap;
GBitmap *graphics_capture_frame_buffer(GContext *c) { return &sh_fb_bitmap; }
bool graphics_release_frame_buffer(GContext *c, GBitmap *b) { return true; }
GRect gbitmap_get_bounds(const GBitmap *b) { return GRect(0, 0, SH_W, SH_H); }
GBitmapFormat gbitmap_get_format(const GBitmap *b) {
#if defined(PBL_ROUND)
  return GBitmapFormat8BitCircular;
#else
  return GBitmapFormat8Bit;
#endif
}
GBitmapDataRowInfo gbitmap_get_data_row_info(const GBitmap *b, uint16_t y) {
  int min_x = 0, max_x = SH_W - 1;
#if defined(PBL_ROUND)
  // The span of pixels whose centres fall inside the circle on this row (Newton's square root: no libm here).
  double r = SH_W / 2.0, dy = y + 0.5 - SH_H / 2.0, q = r * r - dy * dy;
  if (q > 0) { double h = r; for (int i = 0; i < 20; i++) h = (h + q / h) / 2;
    min_x = (int)(r - h + 0.5); max_x = (int)(r + h - 0.5); } else { min_x = SH_W / 2; max_x = SH_W / 2 - 1; }
#endif
  return (GBitmapDataRowInfo){ .data = sh_fb + y * SH_W, .min_x = (int16_t)min_x, .max_x = (int16_t)max_x };
}

// ---- paths -----------------------------------------------------------------------------------------------------
static GPath sh_paths[8]; static int sh_npaths = 0;
GPath *gpath_create(const GPathInfo *info) {
  if (sh_npaths >= 8) return NULL;
  GPath *p = &sh_paths[sh_npaths++]; memset(p, 0, sizeof *p);
  p->num_points = info->num_points; p->points = info->points;
  return p;
}
void gpath_destroy(GPath *p) {}
void gpath_move_to(GPath *p, GPoint o) { p->offset = o; }

// ---- memory: a simple bump allocator (the preview runs one face once; nothing needs to be handed back) ---------
static uint8_t sh_heap[256 * 1024]; static size_t sh_heap_used = 0;
void *malloc(size_t n) { n = (n + 7) & ~(size_t)7; if (sh_heap_used + n > sizeof sh_heap) return NULL;
  void *p = sh_heap + sh_heap_used; sh_heap_used += n; return p; }
void *calloc(size_t a, size_t b) { void *p = malloc(a * b); if (p) memset(p, 0, a * b); return p; }
void free(void *p) {}
size_t heap_bytes_free(void) { return sizeof sh_heap - sh_heap_used; }

// ---- services the preview has no use for ---------------------------------------------------------------------
const char *i18n_get_system_locale(void) { return "en_US"; }
#if !defined(PBL_PLATFORM_APLITE)   // a macro on aplite
bool quiet_time_is_active(void) { return false; }
#endif
void app_focus_service_subscribe_handlers(AppFocusHandlers h) {}
void app_focus_service_unsubscribe(void) {}
bool connection_service_peek_pebble_app_connection(void) { return true; }
void connection_service_subscribe(ConnectionHandlers h) {}
void connection_service_unsubscribe(void) {}
AppMessageInboxDropped app_message_register_inbox_dropped(AppMessageInboxDropped cb) { return NULL; }

// atan2_lookup / sin / cos: the face may call these; float stand-ins scaled as the SDK's are.
static double sh_atan2(double y, double x) {
  // a small atan2 with no libm: range-reduced polynomial (good to a fraction of a degree, plenty for a preview)
  double ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
  if (ax == 0 && ay == 0) return 0;
  double a = ax > ay ? ay / ax : ax / ay, s = a * a;
  double r = ((-0.0464964749 * s + 0.15931422) * s - 0.327622764) * s * a + a;
  if (ay > ax) r = 1.57079637 - r; if (x < 0) r = 3.14159274 - r; if (y < 0) r = -r;
  return r;
}
int32_t atan2_lookup(int16_t y, int16_t x) {
  double r = sh_atan2(y, x); if (r < 0) r += 6.28318531;
  return (int32_t)(r / 6.28318531 * TRIG_MAX_ANGLE);
}
static double sh_sin(double a) {   // a in radians, reduced to [-pi, pi]
  while (a > 3.14159265) a -= 6.28318531; while (a < -3.14159265) a += 6.28318531;
  double s = a * a; return a * (1 - s / 6 * (1 - s / 20 * (1 - s / 42 * (1 - s / 72))));
}
int32_t sin_lookup(int32_t angle) { return (int32_t)(sh_sin(angle * 6.28318531 / TRIG_MAX_ANGLE) * TRIG_MAX_RATIO); }
int32_t cos_lookup(int32_t angle) { return sin_lookup(angle + TRIG_MAX_ANGLE / 4); }

// ---- text, from the real font files --------------------------------------------------------------------------
// A GFont here points at a ShFont: the PBF bytes plus the parsed header.
typedef struct { const uint8_t *pbf; int max_h, num, table_size, cp_bytes, features, hdr; } ShFont;
static ShFont sh_font_objs[8]; static int sh_nfonts = 0;
GFont fonts_get_system_font(const char *key) {
  for (int i = 0; sh_fonts[i].key; i++) if (strcmp(sh_fonts[i].key, key) == 0) {
    for (int j = 0; j < sh_nfonts; j++) if (sh_font_objs[j].pbf == sh_fonts[i].pbf) return (GFont)&sh_font_objs[j];
    ShFont *f = &sh_font_objs[sh_nfonts++]; const uint8_t *b = sh_fonts[i].pbf;
    f->pbf = b; f->max_h = b[1]; f->num = b[2] | (b[3] << 8); f->table_size = b[6]; f->cp_bytes = b[7]; f->features = b[9]; f->hdr = 10;
    return (GFont)f;
  }
  return fonts_get_system_font("RESOURCE_ID_GOTHIC_18_BOLD");
}
// The glyph record for codepoint cp (NULL if the font has none): 5 bytes of metrics, then the bitmap.
static const uint8_t *sh_glyph(const ShFont *f, uint32_t cp) {
  const uint8_t *b = f->pbf;
  int off_size = (f->features & 1) ? 2 : 4, entry = f->cp_bytes + off_size;
  const uint8_t *hash = b + f->hdr + 4 * (cp % f->table_size);
  int count = hash[1], off = hash[2] | (hash[3] << 8);
  const uint8_t *otab = b + f->hdr + 4 * f->table_size + off;
  const uint8_t *glyphs = b + f->hdr + 4 * f->table_size + entry * f->num;
  for (int i = 0; i < count; i++) {
    const uint8_t *e = otab + i * entry;
    uint32_t c = f->cp_bytes == 4 ? (e[0] | e[1] << 8 | e[2] << 16 | (uint32_t)e[3] << 24) : (uint32_t)(e[0] | e[1] << 8);
    if (c == cp) {
      const uint8_t *o = e + f->cp_bytes;
      uint32_t go = off_size == 2 ? (uint32_t)(o[0] | o[1] << 8) : (o[0] | o[1] << 8 | o[2] << 16 | (uint32_t)o[3] << 24);
      return glyphs + go;
    }
  }
  return NULL;
}
// Next codepoint from UTF-8 text.
static uint32_t sh_utf8(const char **s) {
  const uint8_t *p = (const uint8_t *)*s; uint32_t c = *p++;
  if (c >= 0xF0) { c = (c & 7) << 18 | (p[0] & 63) << 12 | (p[1] & 63) << 6 | (p[2] & 63); p += 3; }
  else if (c >= 0xE0) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; }
  else if (c >= 0xC0) { c = (c & 31) << 6 | (p[0] & 63); p += 1; }
  *s = (const char *)p; return c;
}
static int sh_advance_of(const ShFont *f, uint32_t cp) { const uint8_t *g = sh_glyph(f, cp); if (!g) g = sh_glyph(f, 0x25AF); return g ? (int8_t)g[4] : 0; }
static int sh_text_w(const ShFont *f, const char *s) { int w = 0; while (*s) w += sh_advance_of(f, sh_utf8(&s)); return w; }
static void sh_draw_glyph(const ShFont *f, const uint8_t *g, int x, int y, GColor k) {
  int w = g[0], h = g[1], left = (int8_t)g[2], top = (int8_t)g[3];
  const uint8_t *bits = g + 5;
  if (f->features & 2) {   // RLE4: h is the number of units; runs of 0s and 1s, low nibble first
    int i = 0, n = h;
    for (int byte = 0; n > 0; byte++) for (int half = 0; half < 2 && n > 0; half++, n--) {
      int u = (bits[byte] >> (half * 4)) & 15, len = (u & 7) + 1, sym = (u >> 3) & 1;
      for (int j = 0; j < len; j++, i++) if (sym) sh_px(x + left + i % w, y + top + i / w, k);
    }
  } else {
    for (int i = 0; i < w * h; i++) if (bits[i >> 3] & (1 << (i & 7))) sh_px(x + left + i % w, y + top + i / w, k);
  }
}
GSize graphics_text_layout_get_content_size(const char *text, GFont const font, const GRect box,
                                            const GTextOverflowMode mode, const GTextAlignment align) {
  const ShFont *f = (const ShFont *)font; int w = sh_text_w(f, text);
  return GSize(w < box.size.w ? w : box.size.w, f->max_h);
}
// Every string drawn since the last sh_draw, one after another, each ending in a newline: tests read it to see
// which form of each info line the face chose (sh_text_log).
static char sh_tlog[4096]; static int sh_tlog_n = 0;
__attribute__((export_name("sh_text_log"))) const char *sh_text_log(void) { sh_tlog[sh_tlog_n] = 0; return sh_tlog; }
void graphics_draw_text(GContext *c, const char *text, GFont const font, const GRect box,
                        const GTextOverflowMode mode, const GTextAlignment align, GTextAttributes *attr) {
  for (const char *t = text; *t && sh_tlog_n < (int)sizeof sh_tlog - 2; t++) sh_tlog[sh_tlog_n++] = *t;
  if (sh_tlog_n < (int)sizeof sh_tlog - 1) sh_tlog[sh_tlog_n++] = '\n';
  const ShFont *f = (const ShFont *)font; int w = sh_text_w(f, text);
  int x = box.origin.x;
  if (align == GTextAlignmentCenter) x += (box.size.w - w) / 2; else if (align == GTextAlignmentRight) x += box.size.w - w;
  const char *s = text;
  while (*s) {
    uint32_t cp = sh_utf8(&s); const uint8_t *g = sh_glyph(f, cp); if (!g) g = sh_glyph(f, 0x25AF);
    if (!g) continue;
    sh_draw_glyph(f, g, x, box.origin.y, c->text);
    x += (int8_t)g[4];
  }
}

// ---- driving the face ----------------------------------------------------------------------------------------
__attribute__((export_name("sh_boot"))) void sh_boot(void) { init(); }
// Redraws the whole face into sh_fb, as the watch would on its next frame.
__attribute__((export_name("sh_draw"))) void sh_draw(void) {
  struct Window *w = sh_top; if (!w) return;
  for (int i = 0; i < SH_W * SH_H; i++) sh_fb[i] = w->bg.argb;
  sh_tlog_n = 0;
  sh_ctx = (struct GContext){ GColorWhite, GColorWhite, GColorWhite, 1 };
  struct Layer *l = w->root.child ? w->root.child : &w->root;
  if (l->proc) l->proc((Layer *)l, &sh_ctx);
}
// The SDK's color comparison: two fully transparent colors are equal whatever their other bits.
bool gcolor_equal(GColor8 a, GColor8 b) { return a.argb == b.argb || ((a.argb & 0xC0) == 0 && (b.argb & 0xC0) == 0); }
