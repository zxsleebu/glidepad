/* The generated headers come from the patched libinput source under test. */
#define _GNU_SOURCE
#include "features-test.h"
#ifdef TEST_ELAN
#include <linux/hidraw.h>
#include <sys/ioctl.h>
#endif
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define bit(n) (1u << (n))

typedef uint64_t usec_t;
#define usec_from_millis(ms) ((ms) * 1000ULL)
#define usec_add(a, b) ((a) + (b))
#define usec_cmp(a, b) (((a) > (b)) - ((a) < (b)))

struct device_coords { int x, y; };
struct device_float_coords { double x, y; };
struct phys_coords { double x, y; };
struct normalized_coords { double x, y; };

#include "types.h"

#define TOUCHPAD_HISTORY_LENGTH 4
struct tp_touch {
	usec_t initial_time;
	struct {
		struct tp_history_point {
			usec_t time;
			struct device_coords point;
		} samples[TOUCHPAD_HISTORY_LENGTH];
		unsigned index, count;
	} history;
	struct {
		double last_delta_mm;
		bool check_return;
		struct device_coords before_jump;
	} jumps;
	bool dirty;
	bool active;
	enum { TOUCH_BEGIN, TOUCH_UPDATE } state;
	struct device_coords point;
	struct device_coords delta;
	struct {
		struct device_coords initial;
		bool is_thumb;
		enum tp_tap_touch_state state;
	} tap;
	struct { struct phys_coords swipe_velocity; struct device_coords initial; } gesture;
};

struct axis { int resolution; };
struct tp_dispatch {
	double glidepad_mac_scale;
	bool glidepad_mac_steps, glidepad_mac_contact, glidepad_mac_fast;
	struct glidepad_contact contact;
#ifdef TEST_ELAN
	struct glidepad_noise noise;
	bool glidepad_jump_return;
	unsigned suspend_reason;
	struct { bool trackpoint_active; } palm;
	struct { bool keyboard_active; } dwt;
	struct { unsigned state; } buttons;
	struct { struct glidepad_elan_report sample; } elan;
#endif
	struct { bool enabled; } hysteresis;
	bool glidepad_mac_gestures, glidepad_mac_taps;
	bool glidepad, glidepad_gestures, glidepad_clickpad, glidepad_pointer, glidepad_early_motion;
	struct test_device {
		bool is_suspended;
		unsigned model_flags;
		double units_per_mm;
		struct { struct axis *absinfo_x; } abs;
	} *device;
	bool semi_mt;
	struct { bool detection_disabled; } jump;
	unsigned nfingers_down, old_nfingers_down;
	unsigned num_slots;
	struct tp_touch slots[4], *touches;
	struct { bool enabled, both_up, preferred_swipe; } trace;
	struct { bool detect_thumbs, pinch_eligible; } thumb;
	struct { unsigned nfingers; } drag_3fg;
	struct {
		bool enabled, drag_enabled, timer;
		enum tp_tap_state state;
		usec_t saved_press_time, saved_release_time;
		unsigned nfingers_down;
	} tap;
	struct { int method; } scroll;
	struct {
		bool enabled, hold_enabled;
		enum tp_gesture_state state;
		struct glidepad_pair pair;
		struct device_coords pair_a, pair_b;
		usec_t swipe_time;
		usec_t pair_time;
		bool scroll_locked, multifinger_tail;
		double prev_scale, initial_distance, angle;
		struct device_float_coords center;
		struct tp_touch *touches[2];
		unsigned finger_count, finger_count_pending;
		usec_t initial_time, finger_count_switch_timer, hold_timer;
	} gesture;
};

#define CHECK(expr) do { if (!(expr)) { \
	fprintf(stderr, "%s:%d failed: %s\n", __func__, __LINE__, #expr); \
	exit(EXIT_FAILURE); \
} } while (0)

/* Supply raw motion directly, bypassing history and filtering. */
#define tp_for_each_touch(tp, t) \
	for (t = (tp)->touches; t < (tp)->touches + (tp)->num_slots; ++t)
#define tp_touch_active_for_gesture(tp, t) ((t)->active)
#define device_delta(a, b) ((struct device_float_coords){(a).x-(b).x, (a).y-(b).y})
#define to_mm(dev, d) ((struct phys_coords){(d).x / (dev)->units_per_mm, (d).y / (dev)->units_per_mm})
#define tp_phys_delta(tp, d) to_mm((tp)->device, d)
#define EVDEV_MODEL_SYNAPTICS_SERIAL_TOUCHPAD 1
#define EVDEV_MODEL_WACOM_TOUCHPAD 2
#define EVDEV_MODEL_TEST_DEVICE 4
#define EVDEV_MODEL_ALPS_SERIAL_TOUCHPAD 8
#define usec_delta(a, b) ((a) - (b))
#define usec_is_zero(t) ((t) == 0)
#define usec_mul(t, scale) ((usec_t)((t) * (scale)))
#define tp_get_delta(t) ((t)->delta)
#define evdev_device_unit_delta_to_mm(dev, d) to_mm(dev, *(d))
#define tp_normalize_delta(tp, d) ((struct normalized_coords){(d).x, (d).y})
#define normalized_length(d) hypot((d).x, (d).y)
#define rad2deg(r) ((r) * 180.0 / M_PI)
#define device_average(a, b) ((struct device_float_coords){((a).x+(b).x)/2., ((a).y+(b).y)/2.})
#define tp_has_pending_pointer_motion(tp, time) false
#define tp_thumb_suppress(tp, t) ((void)(t), abort())
#define tp_gesture_cancel(tp, time) ((tp)->gesture.state = GESTURE_STATE_NONE)
#define libinput_timer_cancel(timer) (*(timer) = 0)
#define tp_gesture_stop(tp, time) abort()
#define libinput_timer_set(timer, deadline) (*(timer) = (deadline))
#define LIBINPUT_CONFIG_SCROLL_2FG 1
#define tp_get_average_touches_delta(tp) ((struct device_float_coords){0, 1})
#define tp_filter_scroll(tp, raw, time) ((struct normalized_coords){(raw)->x, (raw)->y})
#define normalized_is_zero(d) ((d).x == 0 && (d).y == 0)
#define tp_gesture_init_scroll(tp) ((void)0)
#define tp_gesture_apply_scroll_constraints(tp, raw, delta, time) ((void)0)
#define evdev_post_scroll(dev, time, source, delta) (scrolls++)
#define device_float_is_zero(d) normalized_is_zero(d)
#define tp_filter_motion(tp, raw, time) ((void)(time), (struct normalized_coords){(raw)->x, (raw)->y})
#define tp_filter_motion_unaccelerated(tp, raw, time) tp_filter_motion(tp, raw, time)
enum { LIBINPUT_EVENT_GESTURE_PINCH_BEGIN, LIBINPUT_EVENT_GESTURE_PINCH_UPDATE };
#define gesture_notify_pinch(dev, time, type, count, delta, raw, scale, angle) do { \
	pinch_events[type]++; pinch_delta = *(delta); pinch_scale = (scale); (void)(raw); \
} while (0)

static unsigned scrolls;
static unsigned pinch_events[2];
static struct normalized_coords pinch_delta;
static double pinch_scale;
static int event;
static void
tp_gesture_handle_event(struct tp_dispatch *tp, enum gesture_event e, usec_t time)
{
	(void)tp;
	(void)time;
	CHECK(event == -1);
	event = e;
}

#include "mac-state.h"
struct motion_filter { double speed_adjustment; };
struct touchpad_accelerator {
	struct motion_filter base;
	double threshold, speed_factor, last_velocity;
	int dpi;
	usec_t trackers;
	struct glidepad_mac_state mac;
};
#define trackers_feed(trackers, delta, time) (*(trackers) = (time))
#define trackers_velocity(trackers, time) 0.25
#define trackers_reset(trackers, time) (*(trackers) = (time))
#define min(a, b) fmin(a, b)
#define v_us2s(v) ((v) * 1000000.0)
#define ARRAY_LENGTH(a) (sizeof(a) / sizeof((a)[0]))
#define streq(a, b) (strcmp(a, b) == 0)
#define usec_as_uint64_t(time) (time)
#define calculate_acceleration_factor(accel, raw, data, time) (stock_calls++, 2.0)
#define normalize_for_dpi(d, dpi) ((struct normalized_coords){ (d)->x, (d)->y })
static unsigned stock_calls;

static bool
safe_atod(const char *str, double *result)
{
	char *end;
	*result = strtod(str, &end);
	return end != str && *end == 0 && isfinite(*result);
}
static unsigned tap_notifications;
#define tp_tap_notify(tp, time, count, button) (tap_notifications++)
#define tp_tap_set_timer(tp, time) ((tp)->tap.timer = true)
#define tp_tap_set_drag_timer(tp, time, count) ((tp)->tap.timer = true)
#define tp_tap_clear_timer(tp) ((tp)->tap.timer = false)
#define tp_tap_move_to_dead(tp, t) ((tp)->tap.state = TAP_STATE_DEAD)
#define tp_gesture_tap_timeout(tp, time) abort()
#ifdef TEST_ELAN
/* Linux HIDIOCGRDESC leaves the supplied length unchanged and rejects
 * requests for all 4096 bytes. Exercise the real two-ioctl sequence. */
static int descriptor_size, descriptor_requests;
static bool descriptor_valid;
static int
test_hid_ioctl(int fd, unsigned long op, void *arg)
{
	CHECK(fd == 42);
	if (op == HIDIOCGRDESCSIZE) {
		*(int *)arg = descriptor_size;
		return 0;
	}
	CHECK(op == HIDIOCGRDESC);
	struct hidraw_report_descriptor *d = arg;
	descriptor_requests++;
	CHECK(d->size == 356 && d->size < HID_MAX_DESCRIPTOR_SIZE);
	if (descriptor_valid) {
		const uint8_t bytes[] = { 9, 0xc5, 0x75, 8, 0x95, 4, 0x81, 3 };
		memcpy(d->value + 204, bytes, sizeof(bytes));
	}
	return 0;
}
#define ioctl test_hid_ioctl
#endif
#include "gestures.h"
#undef ioctl

static void
begin(struct tp_dispatch *tp, bool tuned, unsigned count)
{
	static struct test_device device = { .units_per_mm = 1 };
	*tp = (struct tp_dispatch){
		.glidepad = tuned,
		.glidepad_gestures = tuned,
		.glidepad_pointer = tuned,
		.glidepad_early_motion = tuned,
		.device = &device,
		.num_slots = 4,
		.gesture.enabled = true,
		.scroll.method = LIBINPUT_CONFIG_SCROLL_2FG,
	};
	tp->touches = tp->slots;
	for (unsigned i = 0; i < count; i++) {
		tp->touches[i].active = true;
		tp->touches[i].state = TOUCH_UPDATE;
		tp->touches[i].point = (struct device_coords){20 + 10*i, 20 + 2*i};
	}
	event = -1;
	scrolls = 0;
	memset(pinch_events, 0, sizeof(pinch_events));
	tp_gesture_update_finger_state(tp, 0);
	CHECK(tp->gesture.finger_count == count);
	tp_gesture_handle_state_none(tp, 0);
	CHECK(event == GESTURE_EVENT_FINGER_DETECTED);
	event = -1;
	tp->gesture.state = GESTURE_STATE_UNKNOWN;
}

static int
classify(bool tuned, unsigned count, int dx, int dy)
{
	struct tp_dispatch tp;
	begin(&tp, tuned, count);
	for (unsigned i = 0; i < count; i++) {
		tp.touches[i].point.x += i == 0 ? -dx : dx;
		tp.touches[i].point.y += dy;
	}
	tp_gesture_detect_motion_gestures(&tp, usec_from_millis(50));
	return event;
}

static void
test_motion(bool tuned)
{
	CHECK(classify(tuned, 3, 0, 0) == -1);
	CHECK(classify(tuned, 3, 0, -4) == GESTURE_EVENT_SWIPE_START);
	CHECK(classify(tuned, 3, 4, -3) ==
	      (tuned ? GESTURE_EVENT_SWIPE_START : GESTURE_EVENT_PINCH_START));
	CHECK(classify(tuned, 3, 4, 3) ==
	      (tuned ? GESTURE_EVENT_SWIPE_START : GESTURE_EVENT_PINCH_START));
	CHECK(classify(tuned, 4, 4, 0) == GESTURE_EVENT_PINCH_START);
	CHECK(classify(tuned, 2, 4, 0) == GESTURE_EVENT_PINCH_START);
	CHECK(classify(tuned, 2, 0, 3) == GESTURE_EVENT_SCROLL_START);
}

static void
test_slow_pinch(bool tuned)
{
	struct tp_dispatch tp;
	begin(&tp, tuned, 2);
	tp.touches[0].point.x -= 2;
	tp.touches[1].point.x += 2;
	tp_gesture_detect_motion_gestures(&tp, usec_from_millis(200));
	CHECK(event == (tuned ? GESTURE_EVENT_PINCH_START : GESTURE_EVENT_SCROLL_START));

	/* Before a scroll is established, correction is still possible. */
	event = -1;
	tp.gesture.state = GESTURE_STATE_SCROLL_START;
	tp_gesture_handle_state_scroll_start(&tp, usec_from_millis(210));
	CHECK(event == GESTURE_EVENT_PINCH_START);
}

static void
test_pointer_acceleration(void)
{
	struct tp_dispatch tp;
	begin(&tp, true, 1);
	struct touchpad_accelerator filter = {
		.threshold = 130, .speed_factor = 1, .dpi = 1000,
	};
	filter.last_velocity = 0.5;
	tp.nfingers_down = 2;
	touchpad_accelerator_restart(&filter.base, &tp, 10);
	CHECK(filter.last_velocity == 0.5);
	tp.nfingers_down = 1;
	touchpad_accelerator_restart(&filter.base, &tp, 20);
	CHECK(filter.last_velocity == 0.0 && filter.trackers == 20);
	double last = 0;
	for (int speed = 0; speed <= 1100; speed++) {
		double v = speed * filter.dpi / 25.4 / 1000000;
		double stock = touchpad_accel_profile_linear(&filter.base, NULL, v, 0);
		tp.gesture.finger_count = 1;
		tp.glidepad_pointer = true;
		double gain = touchpad_accel_profile_linear(&filter.base, &tp, v, 0);
		CHECK(isfinite(gain) && gain > 0);
		CHECK(speed <= 900 ? gain > last : fabs(gain - last) < 1e-12);
		last = gain;
		tp.gesture.finger_count = 2;
		CHECK(touchpad_accel_profile_linear(&filter.base, &tp, v, 0) == stock);
		tp.gesture.finger_count = 1;
		tp.glidepad_pointer = false;
		CHECK(touchpad_accel_profile_linear(&filter.base, &tp, v, 0) == stock);
	}
}

static void
test_pointer_onset(bool tuned)
{
	struct test_device device = { .units_per_mm = 100 };
	struct tp_dispatch tp = {
		.device = &device, .glidepad = tuned, .glidepad_early_motion = tuned,
		.nfingers_down = 1, .old_nfingers_down = 1,
		.tap.state = TAP_STATE_TOUCH,
	};
	struct tp_touch t = {0};
	/* 0.14 mm every 7 ms, or 20 mm/s. */
	t.delta.x = 14;
	for (int frame = 1; frame <= 10; frame++) {
		t.point.x = frame * t.delta.x;
		CHECK(tp_tap_exceeds_motion_threshold(&tp, &t) ==
		      (frame >= (tuned ? 5 : 10)));
	}

	t.point.x = 90;
	t.delta.x = 90; /* one jump */
	CHECK(!tp_tap_exceeds_motion_threshold(&tp, &t));
	t.delta.x = 1; /* small drift following a jump */
	CHECK(!tp_tap_exceeds_motion_threshold(&tp, &t));
	t.delta.x = -10; /* reversal */
	CHECK(!tp_tap_exceeds_motion_threshold(&tp, &t));
	t.delta.x = 0; /* no history */
	CHECK(!tp_tap_exceeds_motion_threshold(&tp, &t));
	t.delta.x = 10;
	tp.tap.state = TAP_STATE_1FGTAP_DRAGGING_OR_DOUBLETAP;
	CHECK(!tp_tap_exceeds_motion_threshold(&tp, &t));
	tp.tap.state = TAP_STATE_TOUCH;
	tp.nfingers_down = 2;
	CHECK(!tp_tap_exceeds_motion_threshold(&tp, &t));
}

static void
test_asymmetric_zoom(bool tuned)
{
	struct tp_dispatch tp;
	for (int sign = -1; sign <= 1; sign += 2) {
		begin(&tp, tuned, 2);
		tp.gesture.state = GESTURE_STATE_HOLD;
		/* The lower finger crosses the 4 mm one-finger scroll
		 * threshold before the other catches up. */
		tp.touches[1].point.x += sign * 5;
		tp.touches[1].point.y += sign;
		tp_gesture_detect_motion_gestures(&tp, usec_from_millis(95));
		CHECK(event == (tuned ? -1 : GESTURE_EVENT_SCROLL_START));
		if (!tuned)
			continue;

		tp.touches[0].point.x -= sign;
		tp_gesture_detect_motion_gestures(&tp, usec_from_millis(102));
		CHECK(event == GESTURE_EVENT_PINCH_START && scrolls == 0);

		begin(&tp, true, 2);
		tp.touches[0].point.x -= sign * 5;
		tp_gesture_detect_motion_gestures(&tp, usec_from_millis(95));
		CHECK(event == -1);
		tp.touches[1].point.x += sign;
		tp_gesture_detect_motion_gestures(&tp, usec_from_millis(102));
		CHECK(event == GESTURE_EVENT_PINCH_START);
	}
}

static void
test_swipe_dominance(void)
{
	struct phys_coords v = {0};
	CHECK(fabs(glidepad_swipe_weight(&v, 101, 0, 0.008) - 50.5) < 1e-4);
	CHECK(fabs(glidepad_swipe_weight(&v, 0, 0, 0.008) - 25.5) < 1e-4);
	CHECK(glidepad_swipe_weight(&v, 0, 0, 0.026) == 0.5);
	CHECK(glidepad_swipe_weight(&v, 1, 0, 0.008) == 0.5);
	CHECK(glidepad_swipe_weight(&v, 0.5, 0, 0.008) == 0.5);

	struct tp_dispatch tp;
	begin(&tp, true, 3);
	tp.glidepad_mac_gestures = true;
	tp.gesture.state = GESTURE_STATE_SWIPE_START;
	tp_gesture_swipe_delta(&tp, 8000);
	tp.gesture.state = GESTURE_STATE_SWIPE;
	for (int i = 0; i < 3; i++) {
		tp.touches[i].dirty = true;
		tp.touches[i].delta = (struct device_coords){1, -2};
	}
	struct device_float_coords raw = tp_gesture_swipe_delta(&tp, 16000);
	CHECK(raw.x == 1 && raw.y == -2);
	tp.touches[1].dirty = false;
	raw = tp_gesture_swipe_delta(&tp, 24000);
	CHECK(raw.x > 0.8 && raw.x < 1 && raw.y == -2 * raw.x);
	tp.gesture.finger_count_pending = 2;
	tp_gesture_swipe_delta(&tp, 32000);
	CHECK(tp.touches[0].gesture.swipe_velocity.x == 0);
	tp.gesture.finger_count_pending = 0;
	tp_gesture_swipe_delta(&tp, 40000);
	CHECK(tp.touches[0].gesture.swipe_velocity.x > 0);
	tp_gesture_swipe_delta(&tp, 40000);
	CHECK(tp.touches[0].gesture.swipe_velocity.x == 0);
	tp.drag_3fg.nfingers = 3;
	tp_gesture_swipe_delta(&tp, 48000);
	CHECK(tp.gesture.swipe_time == 40000);
	tp.drag_3fg.nfingers = 0;
	tp.glidepad_mac_gestures = false;
	tp_gesture_swipe_delta(&tp, 48000);
	CHECK(tp.gesture.swipe_time == 40000);
}

static void
test_pair_dominance(void)
{
	struct glidepad_pair p = {0};
	float scale, turn;
	glidepad_pair_weights(&p, 35, &scale, &turn);
	CHECK(scale == 0.45f && turn == scale);
	glidepad_pair_weights(&p, 45, &scale, &turn);
	CHECK(scale == 0.95f && turn == scale);
	p.spread = -10;
	p.y = 25;
	glidepad_pair_weights(&p, 60, &scale, &turn);
	CHECK(turn == 1.45f && scale == 0.5f * turn);
	p.x = 35;
	glidepad_pair_weights(&p, 55, &scale, &turn);
	CHECK(turn == 1.45f && scale == turn);

	/* A short reversal leaves translational speed, unlike signed Y. */
	p = (struct glidepad_pair){0};
	CHECK(glidepad_pair_translate(&p, 0.030, 20, 0, 100, 0, 0));
	CHECK(fabs(p.speed - 63.212056) < 1e-5);
	CHECK(glidepad_pair_translate(&p, 0.010, 20, 0, -100, 25, 0));
	CHECK(p.speed > 70 && p.y < 20);
	CHECK(!glidepad_pair_translate(&p, 1, 20, 0, 10, 0, 50));

	/* Identical fan-out and drift produce different decisions depending
	 * on separation. The release classifier always treats this as zoom. */
	for (int mac = 0; mac <= 1; mac++) {
		for (int width = 25; width <= 55; width += 30) {
			struct tp_dispatch tp;
			begin(&tp, true, 2);
			tp.glidepad_mac_gestures = mac;
			struct tp_touch *a = &tp.touches[0], *b = &tp.touches[1];
			b->gesture.initial = b->point =
				(struct device_coords){20 + width, 20};
			tp.gesture.pair_a = a->point;
			tp.gesture.pair_b = b->point;
			a->point.x -= 3;
			b->point.x += 3;
			a->point.y += 4;
			b->point.y += 4;
			tp_gesture_detect_motion_gestures(&tp, usec_from_millis(10));
			CHECK(event == (mac && width == 25 ? GESTURE_EVENT_SCROLL_START
							   : GESTURE_EVENT_PINCH_START));
		}
	}

	struct tp_dispatch tp;
	begin(&tp, true, 2);
	tp.glidepad_mac_gestures = true;
	tp.gesture.pair_a = tp.touches[0].point;
	tp.gesture.pair_b = tp.touches[1].point;
	tp.touches[0].point.x -= 1;
	tp.touches[1].point.x += 1;
	CHECK(!tp_gesture_pair_translate(&tp, 8000));
	CHECK(tp.gesture.pair.spread > 0);
	tp.touches[0].state = TOUCH_BEGIN;
	tp_gesture_update_finger_state(&tp, 9000);
	CHECK(tp.gesture.pair.spread == 0 && tp.gesture.pair_time == 9000);
	CHECK(!tp_gesture_pair_translate(&tp, 9000));
	CHECK(!tp_gesture_pair_translate(&tp, 8000));
}

static void
test_zoom_with_drift(void)
{
	/* Both fingers drift down as they spread. Their motions are
	 * perpendicular, even though their separation grows by nearly 4 mm. */
	CHECK(classify(true, 2, 2, 2) == GESTURE_EVENT_PINCH_START);
	struct tp_dispatch tp;
	begin(&tp, true, 2);
	tp.touches[0].point.x -= 2;
	tp.touches[0].point.y += 2;
	tp.touches[1].point.x += 2;
	tp.touches[1].point.y += 3;
	tp_gesture_detect_motion_gestures(&tp, usec_from_millis(200));
	CHECK(event == GESTURE_EVENT_PINCH_START);

	/* A single update carries translation and scale, without scroll. */
	tp_gesture_init_pinch(&tp);
	tp.gesture.state = GESTURE_STATE_PINCH_START;
	tp_gesture_handle_state_pinch_start(&tp, usec_from_millis(200));
	CHECK(pinch_events[0] == 0 && pinch_events[1] == 0);
	tp.touches[0].point.x -= 1;
	tp.touches[1].point.x += 3;
	tp.touches[0].point.y += 2;
	tp.touches[1].point.y += 2;
	tp_gesture_handle_state_pinch_start(&tp, usec_from_millis(207));
	CHECK(tp.gesture.state == GESTURE_STATE_PINCH);
	CHECK(pinch_events[0] == 1 && pinch_events[1] == 1);
	CHECK(pinch_delta.x == 1 && pinch_delta.y == 2 && pinch_scale > 1);
	tp_gesture_handle_state_pinch(&tp, usec_from_millis(214));
	CHECK(pinch_events[1] == 1);
	CHECK(scrolls == 0);
}

static void
test_scroll_onset(void)
{
	struct tp_dispatch tp;
	/* Parallel motion, minor fanning, and uneven speeds still scroll. */
	CHECK(classify(true, 2, 0, 2) == GESTURE_EVENT_SCROLL_START);
	CHECK(classify(true, 2, 1, 2) == GESTURE_EVENT_SCROLL_START);
	begin(&tp, true, 2);
	tp.touches[0].point.x += 1;
	tp.touches[1].point.x += 5;
	tp_gesture_detect_motion_gestures(&tp, usec_from_millis(50));
	CHECK(event == GESTURE_EVENT_SCROLL_START);

	/* A stationary finger must not leave recognition waiting forever. */
	for (int i = 0; i < 2; i++) {
		begin(&tp, true, 2);
		tp.touches[i].point.x += i ? 8 : -8;
		tp_gesture_detect_motion_gestures(&tp, usec_from_millis(90));
		CHECK(event == GESTURE_EVENT_SCROLL_START);
	}
}

static void
test_hold(bool tuned)
{
	struct tp_dispatch tp;
	for (unsigned count = 1; count <= 4; count++) {
		begin(&tp, tuned, count);
		tp_gesture_set_hold_timer(&tp, 0);
		CHECK(tp.gesture.hold_timer == 0);
		tp.gesture.hold_enabled = true;
		tp_gesture_set_hold_timer(&tp, usec_from_millis(10));
		unsigned delay = count > 2 ? 180 : (tuned && count == 2 ? 20 : 40);
		CHECK(tp.gesture.hold_timer == usec_from_millis(10 + delay));
	}
	begin(&tp, tuned, 3);
	tp.gesture.state = GESTURE_STATE_HOLD;
	tp.touches[3].active = true;
	tp_gesture_update_finger_state(&tp, usec_from_millis(210));
	CHECK(tp.gesture.finger_count == (tuned ? 4u : 3u));

	begin(&tp, tuned, 3);
	tp.gesture.state = GESTURE_STATE_SWIPE;
	tp.touches[3].active = true;
	tp_gesture_update_finger_state(&tp, usec_from_millis(210));
	CHECK(tp.gesture.finger_count == 3 && tp.gesture.finger_count_pending == 4);
}

static void
test_scroll(bool tuned)
{
	struct tp_dispatch tp;
	begin(&tp, tuned, 2);
	tp.touches[0].point.y += 3;
	tp.touches[1].point.y += 3;
	tp.gesture.state = GESTURE_STATE_SCROLL_START;
	tp_gesture_handle_state_scroll_start(&tp, usec_from_millis(40));
	CHECK(tp.gesture.state == GESTURE_STATE_SCROLL);
	tp_gesture_handle_state_scroll(&tp, usec_from_millis(50));
	CHECK(scrolls == (tuned ? 2u : 1u) && event == -1);

	/* Diverge inside libinput's original 300 ms correction window. */
	tp.touches[0].point.x -= 6;
	tp.touches[1].point.x += 6;
	CHECK(tp_gesture_is_pinch(&tp));
	tp_gesture_handle_state_scroll(&tp, usec_from_millis(200));
	if (tuned)
		CHECK(scrolls == 3 && event == -1);
	else
		CHECK(scrolls == 1 && event == GESTURE_EVENT_PINCH_START);
}

static void
test_dropout(bool tuned)
{
	struct tp_dispatch tp;
	begin(&tp, tuned, 3);
	tp.gesture.state = GESTURE_STATE_SWIPE;
	tp.touches[2].active = false;
	tp_gesture_update_finger_state(&tp, usec_from_millis(50));
	CHECK(tp.gesture.finger_count == 3 && tp.gesture.finger_count_pending == 2);
	CHECK(tp.gesture.finger_count_switch_timer == usec_from_millis(150));
	tp.touches[2].active = true;
	tp_gesture_update_finger_state(&tp, usec_from_millis(70));
	tp_gesture_finger_count_switch_timeout(tp.gesture.finger_count_switch_timer, &tp);
	CHECK(event == -1 && tp.gesture.finger_count_pending == 0);
	CHECK(tp.gesture.finger_count == 3 && tp.gesture.state == GESTURE_STATE_SWIPE);
}

static void
test_pinch_dropout(bool tuned)
{
	struct tp_dispatch tp;
	begin(&tp, tuned, 2);
	tp.gesture.state = GESTURE_STATE_PINCH;
	tp.gesture.prev_scale = 1.5;
	tp.touches[1].active = false;
	tp_gesture_update_finger_state(&tp, usec_from_millis(50));
	CHECK(tp.gesture.finger_count_pending == 1);
	tp.touches[2] = (struct tp_touch){
		.active = true, .state = TOUCH_BEGIN, .point = {35, 20},
	};
	tp_gesture_update_finger_state(&tp, usec_from_millis(70));
	CHECK(tp.gesture.finger_count_pending == 0 && event == -1);
	CHECK(tp.gesture.touches[1] == &tp.touches[tuned ? 2 : 1]);
	if (tuned)
		CHECK(tp.gesture.initial_distance == 10.0);
}

static void
test_third_finger(bool tuned)
{
	struct tp_dispatch tp;
	begin(&tp, tuned, 2);
	tp.gesture.state = GESTURE_STATE_HOLD;
	tp.touches[2].active = true;
	tp_gesture_update_finger_state(&tp, usec_from_millis(60));
	CHECK(tp.gesture.finger_count == (tuned ? 3u : 2u));
	CHECK(tp.gesture.finger_count_pending == (tuned ? 0u : 3u));
	CHECK(tp.gesture.state == (tuned ? GESTURE_STATE_NONE : GESTURE_STATE_HOLD));

	begin(&tp, tuned, 2);
	tp.gesture.state = GESTURE_STATE_SCROLL;
	tp.touches[2].active = true;
	tp_gesture_update_finger_state(&tp, usec_from_millis(60));
	CHECK(tp.gesture.finger_count_pending == 3);
	CHECK(tp.gesture.finger_count_switch_timer == usec_from_millis(tuned ? 100 : 160));
}

static void
test_mac_events(void)
{
	/* Independent apple_event reference, MacBookPro18,3. Units are
	 * counts, microseconds, tracking speed and logical points. */
	static const struct {
		double dx, dy, dt, index, x, y;
	} cases[] = {
		{ .01, -.02, 8000, .875, .002256011993408256, -.004512023986816512 },
		{ 3, 4, 0, .875, 1.281505966949727, 1.708674622599636 },
		{ -3, 4, 2000, .875, -1.281505966949727, 1.708674622599636 },
		{ 3, 4, 10000, .875, 1.180485236380019, 1.5739803151733585 },
		{ 41, 0, 8000, .875, 78.39190132939521, 0 },
		{ 42, 0, 8000, .875, 82.0696307459949, 0 },
		{ 101, 0, 8000, .875, 300.64433779138665, 0 },
		{ 102, 0, 8000, .875, 304.3431874518106, 0 },
		{ 120, -160, 8000, .875, 335.2767237398421, -447.03563165312283 },
		{ 12, 5, 500000, .875, 2.811739831754186, 1.171558263230911 },
		{ 20, 0, 16666, .875, 12.59778254447155, 0 },
		{ 60, 0, 8000, 0, 14.4, 0 },
		{ 60, 0, 8000, .125, 48.33508640655306, 0 },
		{ 60, 0, 8000, .5, 73.25309459305093, 0 },
		{ 60, 0, 8000, .75, 119.99573010734387, 0 },
		{ 60, 0, 8000, 1, 193.62273551078124, 0 },
		{ 60, 0, 8000, 1.5, 245.36971952493636, 0 },
		{ 60, 0, 8000, 2, 304.3082767699815, 0 },
		{ 60, 0, 8000, 2.5, 398.90527709737444, 0 },
		{ 60, 0, 8000, 3, 531.6932445825768, 0 },
	};
	for (size_t i = 0; i < ARRAY_LENGTH(cases); i++) {
		const typeof(cases[0]) *v = &cases[i];
		struct normalized_coords out =
			glidepad_mac_event(v->dx, v->dy, v->dt, v->index);
		CHECK(fabs(out.x - v->x) < 1e-10 && fabs(out.y - v->y) < 1e-10);
	}
	for (int i = 0; i <= 300; i++) {
		double last = 0;
		for (int j = 1; j <= 1000; j++) {
			double y = glidepad_mac_curve(j / 10.0, i / 100.0);
			CHECK(isfinite(y) && y > last);
			last = y;
		}
	}
}

static void
test_mac_pointer(void)
{
	const char *modes[] = { NULL, "1", "early", "0", "unknown", "mac", "mac-steps", "mac-contact", "mac-fast" };
	unsetenv("GLIDEPAD_MAC_PPI");
	for (int tuned = 0; tuned <= 1; tuned++) {
		for (size_t i = 0; i < ARRAY_LENGTH(modes); i++) {
			struct tp_dispatch t = { .glidepad = tuned };
			tp_glidepad_pointer_init(&t, modes[i]);
			CHECK(t.glidepad_pointer == (tuned && i < 2));
			CHECK(t.glidepad_early_motion == (tuned && (i < 3 || i >= 5)));
			CHECK(t.glidepad_mac_scale == (tuned && i >= 5));
			CHECK(t.glidepad_mac_steps == (tuned && i == 6));
			CHECK(t.glidepad_mac_contact == (tuned && i >= 7));
			CHECK(t.glidepad_mac_fast == (tuned && i == 8));
		}
	}

	struct axis axis = { .resolution = 31 };
	struct test_device device = { .abs.absinfo_x = &axis };
	struct tp_dispatch tp = {
		.device = &device, .glidepad = true, .nfingers_down = 1,
		.gesture = { .finger_count = 1, .state = GESTURE_STATE_POINTER_MOTION },
	};
	struct touchpad_accelerator f = { .base.speed_adjustment = .15 };
	setenv("GLIDEPAD_MAC_PPI", "not-a-number", 1);
	tp_glidepad_pointer_init(&tp, "mac");
	CHECK(tp.glidepad_mac_scale == 1);
	setenv("GLIDEPAD_MAC_PPI", "96", 1);
	tp_glidepad_pointer_init(&tp, "mac");
	unsetenv("GLIDEPAD_MAC_PPI");
	double scale = (96.0 / 25.4) / (1512.0 / 301.21);
	CHECK(fabs(tp.glidepad_mac_scale - scale) < 1e-12);
	double units = axis.resolution * 25.4 / 400;
	struct device_float_coords raw = { 3 * units, 4 * units };
#define FILTER(t) accelerator_filter_touchpad(&f.base, &raw, &tp, (t))
	struct normalized_coords start = FILTER(0);
	CHECK(start.x > 0 && start.x < scale);
	struct normalized_coords next = FILTER(8104);
	CHECK(fabs(next.x - 1.281505966949727 * scale) < 1e-10);
	CHECK(fabs(next.y - 1.708674622599636 * scale) < 1e-10);
	tp.gesture.state = GESTURE_STATE_HOLD_AND_MOTION;
	raw.x *= -1;
	CHECK(FILTER(16208).x == -next.x);
	CHECK(FILTER(16208).x == -next.x);
	CHECK(fabs(FILTER(516208).x) < next.x);
	CHECK(FILTER(7).x == -start.x);
	CHECK(stock_calls == 0 && f.trackers == 7);

	/* Gesture center motion must never use the Mac gain, even during
	 * a pending finger-count switch. */
	for (int state = GESTURE_STATE_SCROLL_START; state <= GESTURE_STATE_3FG_DRAG; state++) {
		tp.gesture.state = state;
		CHECK(FILTER(8000).x == raw.x * 2 && !f.mac.has_time);
	}
	tp.gesture.state = GESTURE_STATE_POINTER_MOTION;
	tp.nfingers_down = 2;
	CHECK(FILTER(9000).x == raw.x * 2);
	tp.nfingers_down = 1;
	tp.gesture.finger_count = 2;
	CHECK(FILTER(10000).x == raw.x * 2);
	tp.gesture.finger_count = 1;
	CHECK(FILTER(11000).x == -start.x);
	touchpad_accelerator_restart(&f.base, &tp, 12000);
	CHECK(FILTER(13000).x == -start.x);

	axis.resolution *= 2;
	raw.x *= 2;
	raw.y *= 2;
	CHECK(FILTER(21000).x == -next.x);
	tp_glidepad_pointer_init(&tp, "mac-steps");
	touchpad_accelerator_restart(&f.base, &tp, 22000);
	raw = (struct device_float_coords){ units / 2, 0 };
	for (int i = 0; i < 3; i++)
		CHECK(FILTER(23000 + i).x == 0);
	CHECK(FILTER(23003).x > 0);
	CHECK(FILTER(24000).x == 0 && f.mac.time == 23003);
	touchpad_accelerator_restart(&f.base, &tp, 25000);
	CHECK(f.mac.remainder.x == 0 && f.mac.lag.x == 0 && !f.mac.has_time);
	raw.x = 2.1 * units;
	CHECK(FILTER(26000).x > 0);
	CHECK(FILTER(34000).x == 0 && f.mac.lag.x == 1);
	tp.hysteresis.enabled = true;
	raw.y = raw.x;
	raw.x = 0;
	struct normalized_coords switched = FILTER(42000);
	CHECK(switched.x == 0 && switched.y > 0 && f.mac.lag.x == 0);
	CHECK(FILTER(50000).y > 0);
#undef FILTER
}

static void
test_mac_steps(void)
{
	CHECK(glidepad_mac_axis(2, 0, 0, 2) == 0);
	CHECK(glidepad_mac_axis(2.1, 0, 0, 2) == 1);
	CHECK(glidepad_mac_axis(-2.1, 0, 0, 2) == -1);
	CHECK(glidepad_mac_axis(18.5, 12, 11, 2) == 16);
	CHECK(glidepad_mac_axis(6.5, 12, 11, 2) == 8);
	double rem = 0, lag = 0;
	for (int i = 0; i < 100; i++) {
		CHECK(glidepad_mac_step(1, &rem, &lag, 2) == 0);
		CHECK(glidepad_mac_step(-1, &rem, &lag, 2) == 0);
	}
	double total = 0, travel = 0;
	for (int i = 0; i < 1000; i++) {
		double dx = i < 500 ? .375 : -.375;
		total += dx;
		travel += glidepad_mac_step(dx, &rem, &lag, 2);
		CHECK(fabs(rem) < 1 && fabs(lag) <= 2);
		CHECK(total == travel + rem + lag);
	}
}

#ifdef TEST_ELAN
static void
test_elan(void)
{
	descriptor_size = HID_MAX_DESCRIPTOR_SIZE;
	CHECK(!glidepad_elan_descriptor(42) && descriptor_requests == 0);
	descriptor_size = 356;
	CHECK(!glidepad_elan_descriptor(42) && descriptor_requests == 1);
	descriptor_valid = true;
	CHECK(glidepad_elan_descriptor(42) && descriptor_requests == 2);

	/* Only the fixed noise signature is device-specific. */
	uint8_t bytes[] = {4, 0x13, 0x80, 0x0c, 0x96, 8, 0xf0, 0xff, 1, 0, 64, 0x65, 0, 0};
	struct glidepad_elan_report s = glidepad_elan_decode(bytes, sizeof(bytes));
	CHECK(s.id == 1 && s.x == 3200 && s.y == 2198 && s.scan == 65520);
	CHECK(s.valid && !s.power_noise);
	CHECK(!glidepad_elan_decode(bytes, sizeof(bytes) - 1).valid);
	int invalid[][2] = {{0, 1}, {1, 2}, {1, 1}, {8, 0}, {8, 2}, {9, 1}};
	for (size_t i = 0; i < ARRAY_LENGTH(invalid); i++) {
		uint8_t saved = bytes[invalid[i][0]];
		bytes[invalid[i][0]] = invalid[i][1];
		CHECK(!glidepad_elan_decode(bytes, sizeof(bytes)).valid);
		bytes[invalid[i][0]] = saved;
	}
}
#endif

static void
test_contact(void)
{
	CHECK(glidepad_mac_debounce(0) == 1);
	CHECK(glidepad_mac_debounce(.024) == .5f);
	CHECK(fabs(glidepad_mac_debounce(.156) - .1) < 1e-7);
	CHECK(glidepad_mac_debounce(.312) == 0);
	CHECK(glidepad_mac_pull(2, 1, .5) == 2);
	CHECK(glidepad_mac_pull(-20, 0, .5) < -6);

	struct axis axis = { .resolution = 32 };
	struct test_device dev = { .abs.absinfo_x = &axis, .units_per_mm = 32 };
	struct tp_dispatch tp = {
		.device = &dev, .glidepad = true, .nfingers_down = 1,
		.gesture = { .finger_count = 1, .state = GESTURE_STATE_POINTER_MOTION },
	};
	tp_glidepad_pointer_init(&tp, "mac-contact");
	struct touchpad_accelerator f = { .base.speed_adjustment = .15 };
	struct tp_touch t = { .state = TOUCH_UPDATE, .history.count = 2 };
	struct device_coords d = { 13, -13 };
	struct device_float_coords raw = { d.x, d.y };

	/* Slow landing drift is absorbed once, and never catches up. */
	for (int i = 1; i <= 5; i++) {
		glidepad_mac_sample(&tp, &t, d, i * 8000);
		struct normalized_coords out =
			accelerator_filter_touchpad(&f.base, &raw, &tp, i * 8000);
		CHECK(tp.contact.sliding == (i == 5));
		CHECK(f.mac.has_time == (i == 5));
		CHECK(out.x == -out.y && (i < 5 ? out.x == 0 : out.x > 0));
	}
	glidepad_mac_sample(&tp, &t, d, 48000);
	CHECK(tp.contact.motion.x >= 6 && tp.contact.motion.x <= 7);
	CHECK(tp.contact.motion.y == -tp.contact.motion.x);
	tp.hysteresis.enabled = true;
	glidepad_mac_sample(&tp, &t, d, 56000);
	CHECK(tp.contact.lag.x == 0 && tp.contact.motion.x > 6);
	tp.hysteresis.enabled = false;
	d = (struct device_coords){ 1, 0 };
	glidepad_mac_sample(&tp, &t, d, 64000);
	CHECK(tp.contact.lag.x > 0);
	glidepad_mac_sample(&tp, &t, d, 500000);
	CHECK(tp.contact.lag.x < .5 && !tp.contact.sliding);
	for (int i = 1; i <= 5; i++)
		glidepad_mac_sample(&tp, &t, d, 500000 + i * 8000);
	CHECK(tp.contact.motion.x == 1 && tp.contact.sliding);
	t.initial_time = 550000;
	t.state = TOUCH_BEGIN;
	t.history.count = 1;
	glidepad_mac_sample(&tp, &t, (struct device_coords){ 0 }, 550000);
	CHECK(!tp.contact.sliding && tp.contact.lag.x == 0);
	t.state = TOUCH_UPDATE;
	t.history.count = 2;
	glidepad_mac_sample(&tp, &t, (struct device_coords){ 48, 0 }, 558000);
	CHECK(tp.contact.sliding && tp.contact.motion.x > 9);
	struct tp_touch other = t;
	glidepad_mac_sample(&tp, &other, d, 566000);
	CHECK(!tp.contact.sliding && tp.contact.motion.x == 0);

	/* After tap release only the current frame should reach the fast
	 * path, with no second landing delay and no stored drift. */
	tp_glidepad_pointer_init(&tp, "mac-fast");
	other.delta = (struct device_coords){ 13, -13 };
	glidepad_mac_sample(&tp, &other, other.delta, 574000);
	CHECK(!tp.contact.sliding);
	tp_tap_touch_handle_event(&tp, &other, TAP_EVENT_MOTION, 574000);
	CHECK(tp.contact.sliding && tp.contact.lag.x == 0);
	CHECK(tp.contact.motion.x > 6 && tp.contact.motion.x < 7);
	CHECK(tp.contact.motion.x == -tp.contact.motion.y);
}

static void
test_mac_tap(void)
{
	setenv("GLIDEPAD_GESTURES", "mac", 1);
	setenv("GLIDEPAD_TAPS", "mac", 1);
	for (int tuned = 0; tuned < 2; tuned++) {
		for (int dt = 19999; dt <= 20001; dt++) {
			struct tp_dispatch tp = { .glidepad = tuned };
			tp_glidepad_pointer_init(&tp, NULL);
			CHECK(tp.glidepad_mac_gestures == tuned && tp.glidepad_mac_taps == tuned);
			tp.tap.saved_press_time = 100000;
			tp.tap.timer = true;
			tp.tap.state = TAP_STATE_TOUCH;
			tp.tap.drag_enabled = true;
			tap_notifications = 0;
			tp_tap_touch_handle_event(&tp, tp.slots, TAP_EVENT_RELEASE, 100000 + dt);
			bool accept = !tuned || dt > 20000;
			CHECK(tap_notifications == accept && tp.tap.timer == accept);
			CHECK(tp.tap.state == (accept ? TAP_STATE_1FGTAP_TAPPED : TAP_STATE_IDLE));
		}
	}
	unsetenv("GLIDEPAD_TAPS");
	unsetenv("GLIDEPAD_GESTURES");
}

static void
test_profiles(void)
{
	struct tp_dispatch tp = { .glidepad = true };
	setenv("GLIDEPAD_GESTURES", "0", 1);
	tp_glidepad_pointer_init(&tp, "mac-fast");
	CHECK(!tp.glidepad_gestures && !tp.glidepad_clickpad && tp.glidepad_mac_fast);
	unsetenv("GLIDEPAD_GESTURES");
	setenv("GLIDEPAD_CLICKPAD", "0", 1);
	tp_glidepad_pointer_init(&tp, "0");
	CHECK(tp.glidepad_gestures && !tp.glidepad_clickpad && !tp.glidepad_pointer);
	unsetenv("GLIDEPAD_CLICKPAD");
	tp_glidepad_pointer_init(&tp, NULL);
	CHECK(tp.glidepad_gestures && tp.glidepad_clickpad && tp.glidepad_pointer);
}

#ifdef TEST_ELAN
/* Feed post-driver coordinates through libinput's own jump detector,
 * history reset and delta calculation. No hardware or compositor required. */
static struct device_coords
jump_frame(struct tp_dispatch *tp, bool enabled, int x, int y, usec_t time)
{
	struct tp_touch *t = &tp->slots[0];
	t->point = (struct device_coords){ x, y };
	bool jump = tp_detect_jumps(tp, t, time);
	bool back = enabled && glidepad_jump_return(tp, t, time, jump);
	if (jump || back)
		tp_motion_history_reset(t);
	tp_motion_history_push(t, time);
	return history_delta(t);
}

static void
test_jump_return(void)
{
	struct test_device dev = { .units_per_mm = 32 };
	for (int enabled = 0; enabled <= 1; enabled++) {
		struct tp_dispatch tp = { .device = &dev, .nfingers_down = 1,
					  .old_nfingers_down = 1 };
		struct tp_touch *t = &tp.slots[0];
		t->state = TOUCH_UPDATE;
		jump_frame(&tp, enabled, 500, 100, 1000);
		/* A 3-4-5 mm spike at 7 ms is above the relative threshold.
		 * Its immediate return passes libinput's absolute threshold. */
		for (int i = 0; i < 5; i++) {
			usec_t time = 8000 + i * 14000;
			struct device_coords out = jump_frame(&tp, enabled, 596, 228, time);
			struct device_coords back = jump_frame(&tp, enabled, 500, 100, time + 7000);
			if (!i || enabled)
				CHECK(!out.x && !out.y);
			CHECK(back.x == (enabled ? 0 : -96) && back.y == (enabled ? 0 : -128));
		}
		/* The very next fine motion and a quick reversal pass immediately. */
		CHECK(jump_frame(&tp, enabled, 501, 100, 78000).x == 1);
		CHECK(jump_frame(&tp, enabled, 600, 100, 85000).x == 99);
		CHECK(jump_frame(&tp, enabled, 500, 100, 92000).x == -100);
	}

	for (int i = 0; i < 10; i++) {
		struct tp_dispatch tp = { .device = &dev, .nfingers_down = 1,
					  .old_nfingers_down = 1 };
		struct tp_touch *t = &tp.slots[0];
		t->state = TOUCH_UPDATE;
		jump_frame(&tp, true, 100, 100, 1000);
		CHECK(jump_frame(&tp, true, 260, 100, 8000).x == 0);
		CHECK(t->jumps.check_return);
		int x = 100;
		usec_t now = 15000;
		switch (i) {
		case 0: x += 24; break; /* exactly 0.75 mm */
		case 1: x += 25; break;
		case 2: now = 24001; break;
		case 3: now = 8000; break;
		case 4: now = 7999; break;
		case 5: tp.nfingers_down = 2; break;
		case 6: tp.old_nfingers_down = 2; break;
		case 7: t->state = TOUCH_BEGIN; break;
		case 8: tp_motion_history_push(t, 9000); break;
		case 9: x = 300; break; /* sustained travel */
		}
		CHECK(jump_frame(&tp, true, x, 100, now).x == (i == 0 ? 0 : x - 260));
		CHECK(!t->jumps.check_return);
	}
}

static void
test_power_noise(void)
{
	struct tp_dispatch tp = { .glidepad = true, .nfingers_down = 1, .num_slots = 1 };
	tp.gesture.finger_count = 1;
	tp.touches = tp.slots;
	struct tp_touch *t = &tp.slots[0];
	t->state = TOUCH_UPDATE;
	t->history.count = 2;
	t->dirty = true;
	t->point = (struct device_coords){500, 200};
	setenv("GLIDEPAD_ELAN_FILTER", "noise", 1);
	tp_glidepad_pointer_init(&tp, NULL);
	CHECK(tp.noise.enabled);
	struct tp_dispatch mac = { .glidepad = true };
	tp_glidepad_pointer_init(&mac, "mac-fast");
	CHECK(!mac.noise.enabled);
	unsetenv("GLIDEPAD_ELAN_FILTER");

	uint8_t data[] = {4, 3, 244, 1, 200, 0, 0, 0, 1, 0, 50, 0x44, 0, 0};
	struct normalized_coords d = {1, -1};
	for (int i = 0; i < 2; i++) {
		data[9] = i ? 0x40 : 0;
		data[10] = i ? 37 : 50;
		tp.elan.sample = glidepad_elan_decode(data, sizeof(data));
		CHECK(!tp.elan.sample.power_noise);
		glidepad_noise_frame(&tp, 1000);
		struct normalized_coords out = glidepad_noise_motion(&tp, d, 1000);
		CHECK(out.x == 1 && out.y == -1 && !tp.noise.touch);
	}
	data[10] = 50;
	data[11] = 0; /* no usable contact geometry */
	struct glidepad_elan_report flagged = glidepad_elan_decode(data, sizeof(data));
	CHECK(flagged.valid && flagged.power_noise);
	for (int byte = 0; byte <= 255; byte++) {
		data[11] = byte;
		CHECK(glidepad_elan_decode(data, sizeof(data)).power_noise);
	}
	data[8] = 2;
	CHECK(!glidepad_elan_decode(data, sizeof(data)).power_noise);
	data[8] = 1;
	data[9] |= 1;
	CHECK(!glidepad_elan_decode(data, sizeof(data)).power_noise);

	double sum = 0, emitted = 0, jitter = 0;
	for (int i = 0; i < 200; i++) {
		uint64_t now = 10000 + i * 7000;
		tp.elan.sample = flagged;
		tp.elan.sample.scan = (uint16_t)(65500 + 70 * i);
		glidepad_noise_frame(&tp, now);
		CHECK(tp.noise.touch == t);
		d = (struct normalized_coords){i < 100 ? (i % 2 ? -1 : 1) : 7, 0};
		struct normalized_coords out = glidepad_noise_motion(&tp, d, now);
		if (i < 100)
			jitter += fabs(out.x);
		sum += d.x;
		emitted += out.x;
		CHECK(fabs(sum - emitted) <= 0.800001 && out.y == 0);
	}
	CHECK(jitter < 40 && tp.noise.seen_effect && tp.noise.seen_noise);
	for (int i = 0; i < 7; i++) {
		struct tp_dispatch test = tp;
		test.elan.sample = flagged;
		switch (i) {
		case 0: test.elan.sample = (struct glidepad_elan_report){ 0 }; break;
		case 1: test.elan.sample.x++; break;
		case 2: test.nfingers_down = 2; break;
		case 3: test.suspend_reason = 1; break;
		case 4: test.elan.sample.power_noise = false; break;
		case 5: test.gesture.finger_count = 2; break;
		case 6: break; /* callback with a different timestamp */
		}
		glidepad_noise_frame(&test, 1410000);
		struct normalized_coords out = glidepad_noise_motion(&test, d, 1410000 + (i == 6));
		CHECK(out.x == d.x && out.y == d.y && !test.noise.carry.x);
	}
}

static void
test_noise_cadence(void)
{
	struct tp_dispatch tp;
	begin(&tp, true, 1);
	setenv("GLIDEPAD_ELAN_FILTER", "noise-v2", 1);
	tp_glidepad_pointer_init(&tp, "mac-fast");
	CHECK(!tp.noise.enabled && !tp.noise.cadence);
	tp_glidepad_pointer_init(&tp, NULL);
	unsetenv("GLIDEPAD_ELAN_FILTER");
	CHECK(tp.noise.enabled && tp.noise.cadence);
	tp.nfingers_down = 1;
	tp.gesture.state = GESTURE_STATE_POINTER_MOTION;
	struct tp_touch *t = tp.touches;
	t->dirty = true;
	t->history.count = 3;
	struct normalized_coords d = { 4, -3 };
	double x = 0, y = 0;
	unsigned steps = 0;
	for (unsigned i = 0; i < 100; i++) {
		usec_t now = 1000000 + 14000 * i;
		t->point = (struct device_coords){100 + 4*i, 500 - 3*i};
		tp.elan.sample = (struct glidepad_elan_report){
			.valid = true, .power_noise = true, .id = 3, .x = t->point.x, .y = t->point.y,
			.scan = (uint16_t)(65365 + i*140),
		};
		glidepad_noise_frame(&tp, now);
		struct normalized_coords out = glidepad_noise_motion(&tp, d, now);
		tp.elan.sample.scan += 70;
		if (i == 99) {
			for (int j = 0; j < 18; j++) {
				struct tp_dispatch test = tp;
				usec_t at = now + 7000;
				switch (j) {
				case 0: test.elan.sample.power_noise = false; break;
				case 1: test.elan.sample.id++; break;
				case 2: test.elan.sample.y++; break;
				case 3: test.elan.sample.scan += 100; break;
				case 4: test.elan.sample.scan -= 70; break;
				case 5: test.gesture.state = GESTURE_STATE_PINCH; break;
				case 6: test.gesture.finger_count_pending = 2; break;
				case 7: test.buttons.state = 1; break;
				case 8: test.nfingers_down = 0; break;
				case 9: test.nfingers_down = 2; break;
				case 10: test.tap.state = TAP_STATE_1FGTAP_DRAGGING; break;
				case 11: test.palm.trackpoint_active = true; break;
				case 12: test.dwt.keyboard_active = true; break;
				case 13: test.suspend_reason = 1; break;
				case 14: at = now + 15000; break;
				case 15: at = now - 1; break;
				case 16: test.noise.cadence = false; break;
				case 17: test.elan.sample = (struct glidepad_elan_report){0}; break;
				}
				struct normalized_coords blocked = glidepad_noise_repeat(&test, at);
				CHECK(normalized_is_zero(blocked) && !test.noise.touch);
			}
		}
		struct normalized_coords step = glidepad_noise_repeat(&tp, now + 7000);
		if (!normalized_is_zero(step))
			steps++;
		if (i > 1) {
			CHECK(out.x == 2 && step.x == 2 && out.y == -1.5 && step.y == -1.5);
		}
		x += out.x + step.x;
		y += out.y + step.y;
	}
	CHECK(steps == 99 && fabs(x - 400) < 0.00001 && fabs(y + 300) < 0.00001);
	/* A reversal is not predicted, even after a long steady stroke. */
	tp.elan.sample.scan += 70;
	tp.elan.sample.x = --t->point.x;
	glidepad_noise_frame(&tp, 2400000);
	d = (struct normalized_coords){ -4, 3 };
	CHECK(glidepad_noise_motion(&tp, d, 2400000).x < 0);
	tp.elan.sample.scan += 70;
	struct normalized_coords stop = glidepad_noise_repeat(&tp, 2407000);
	CHECK(normalized_is_zero(stop));
	tp.elan.sample.scan += 70;
	stop = glidepad_noise_repeat(&tp, 2414000);
	CHECK(normalized_is_zero(stop) && !tp.noise.touch && normalized_is_zero(tp.noise.carry));
}

#endif

int main(void)
{
	for (int tuned = 0; tuned <= 1; tuned++) {
		test_motion(tuned);
		test_pointer_onset(tuned);
		test_hold(tuned);
		test_third_finger(tuned);
		test_slow_pinch(tuned);
		test_asymmetric_zoom(tuned);
		test_scroll(tuned);
		test_pinch_dropout(tuned);
		test_dropout(tuned);
	}
	test_swipe_dominance();
	test_pair_dominance();
	test_zoom_with_drift();
	test_scroll_onset();
	test_pointer_acceleration();
	test_mac_events();
	test_mac_pointer();
	test_mac_steps();
	test_profiles();
	test_contact();
	test_mac_tap();
#ifdef TEST_ELAN
	test_elan();
	test_jump_return();
	test_power_noise();
	test_noise_cadence();
	puts("ELAN 309f tests passed");
#endif
	puts("Glidepad gesture and pointer tests passed (stock, tuned, mac, mac-steps, mac-contact, mac-fast, gestures, taps)");
	return 0;
}
