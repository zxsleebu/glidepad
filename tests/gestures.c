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
	struct { struct device_coords initial; } gesture;
};

struct tp_dispatch {
	bool glidepad;
	void *device;
	unsigned num_slots;
	struct tp_touch slots[4], *touches;
	struct { bool enabled, both_up, preferred_swipe; } trace;
	struct { bool detect_thumbs, pinch_eligible; } thumb;
	struct { unsigned nfingers; } drag_3fg;
	struct { bool enabled; } tap;
	struct { int method; } scroll;
	struct {
		bool enabled;
		enum tp_gesture_state state;
		bool scroll_locked, multifinger_tail;
		double prev_scale, initial_distance, angle;
		struct device_float_coords center;
		struct tp_touch *touches[2];
		unsigned finger_count, finger_count_pending;
		usec_t initial_time, finger_count_switch_timer;
	} gesture;
};

#define CHECK(expr) do { if (!(expr)) { \
	fprintf(stderr, "%s:%d failed: %s\n", __func__, __LINE__, #expr); \
	exit(EXIT_FAILURE); \
} } while (0)

/* One device unit per millimetre. Motion history and filters are outside
 * these tests. Feed the scroll handlers a nonzero vertical frame. */
#define tp_for_each_touch(tp, t) \
	for (t = (tp)->touches; t < (tp)->touches + (tp)->num_slots; ++t)
#define tp_touch_active_for_gesture(tp, t) ((t)->active)
#define device_delta(a, b) ((struct device_float_coords){(a).x-(b).x, (a).y-(b).y})
#define tp_phys_delta(tp, d) ((void)(tp), (struct phys_coords){(d).x, (d).y})
#define evdev_device_unit_delta_to_mm(dev, d) ((void)(dev), (struct phys_coords){(d)->x, (d)->y})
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

static unsigned scrolls;
static int event;
static void
tp_gesture_handle_event(struct tp_dispatch *tp, enum gesture_event e, usec_t time)
{
	(void)tp;
	(void)time;
	CHECK(event == -1);
	event = e;
}

#include "gestures.h"

static void
begin(struct tp_dispatch *tp, bool tuned, unsigned count)
{
	*tp = (struct tp_dispatch){
		.glidepad = tuned,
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
		test_third_finger(tuned);
		test_slow_pinch(tuned);
		test_scroll(tuned);
		test_pinch_dropout(tuned);
		test_dropout(tuned);
	}
	puts("Glidepad gesture tests passed (stock and tuned)");
	return 0;
}
