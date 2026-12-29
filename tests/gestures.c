/* The generated headers come from the patched libinput source under test. */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define bit(n) (1u << (n))
#include "types.h"

typedef uint64_t usec_t;
#define usec_from_millis(ms) ((ms) * 1000ULL)
#define usec_add(a, b) ((a) + (b))
#define usec_cmp(a, b) (((a) > (b)) - ((a) < (b)))

struct device_coords { int x, y; };
struct device_float_coords { double x, y; };
struct phys_coords { double x, y; };
struct normalized_coords { double x, y; };

struct tp_touch {
	bool active;
	enum { TOUCH_BEGIN, TOUCH_UPDATE } state;
	struct device_coords point;
	struct device_coords delta;
	struct { struct device_coords initial; } tap;
	struct { struct device_coords initial; } gesture;
};

struct tp_dispatch {
	bool glidepad, glidepad_pointer, glidepad_early_motion;
	struct test_device { unsigned model_flags; double units_per_mm; } *device;
	bool semi_mt;
	unsigned nfingers_down, old_nfingers_down;
	unsigned num_slots;
	struct tp_touch slots[4], *touches;
	struct { bool enabled, both_up, preferred_swipe; } trace;
	struct { bool detect_thumbs, pinch_eligible; } thumb;
	struct { unsigned nfingers; } drag_3fg;
	struct { bool enabled; enum tp_tap_state state; } tap;
	struct { int method; } scroll;
	struct {
		bool enabled, hold_enabled;
		enum tp_gesture_state state;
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

struct motion_filter { double speed_adjustment; };
struct touchpad_accelerator {
	struct motion_filter base;
	double threshold, speed_factor, last_velocity;
	int dpi;
	usec_t trackers;
};
#define trackers_reset(trackers, time) (*(trackers) = (time))
#define min(a, b) fmin(a, b)
#define v_us2s(v) ((v) * 1000000.0)
#include "gestures.h"

static void
begin(struct tp_dispatch *tp, bool tuned, unsigned count)
{
	static struct test_device device = { .units_per_mm = 1 };
	*tp = (struct tp_dispatch){
		.glidepad = tuned,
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
	test_zoom_with_drift();
	test_scroll_onset();
	test_pointer_acceleration();
	puts("Glidepad gesture tests passed (stock and tuned)");
	return 0;
}
