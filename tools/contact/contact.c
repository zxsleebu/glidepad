/* Independent model of isolated gates from MultitouchHID 23G93.
 * A caller must supply preclassified contacts and emitted motion. */
#include <stdbool.h>
#include <math.h>

float
glidepad_mac_thumb_budget(float previous_mm, float dx_mm, float dy_mm)
{
    float distance_mm = sqrtf(dx_mm * dx_mm + dy_mm * dy_mm);
    return fmaxf(0.0f, previous_mm + distance_mm - 0.14f);
}

bool
glidepad_mac_thumb_rest(double age_s, double quiet_s, float budget_mm, bool inhibited)
{
    return !inhibited && age_s > 0.25 && quiet_s > 0.02 && budget_mm == 0;
}

bool
glidepad_mac_thumb_release(float budget_mm, float high_symmetry)
{
    return budget_mm > 8.0f || high_symmetry > 0.87f;
}

bool
glidepad_mac_tap_excess(int emitted_mickeys, unsigned fingers)
{
    return emitted_mickeys >= (fingers >= 2 ? 5 : 10);
}

/* Isolated timing, strength and speed tests, after other chord, identity,
 * gesture and keyboard checks. Durations are relative to the down event.
 * The short-tap guard is a constructor option, not always enabled. */
bool
glidepad_mac_tap_gate(double age_s, double approach_s, double subset_age_s,
                     bool bypass_subset, bool short_guard,
                     float peak_strength, float filtered_speed)
{
    return peak_strength > 0.6f && age_s < 0.25 && approach_s < 0.125 &&
           (bypass_subset || subset_age_s < 0.25) &&
           (!short_guard || age_s > 0.02) && filtered_speed <= 80.0f;
}

/* Input position and velocity must share the same units as surface spans.
 * Caller checks that a finger just left a touching state, was not a resting
 * thumb and another finger is still down before suppressing a chord tap. */
bool
glidepad_mac_lift_near_edge(float x, float y, float vx, float vy,
                            float span_x, float span_y,
                            float width_mm, float height_mm,
                            float speed_mm_s, double dt_s)
{
    float fx = (float)fma(vx, dt_s, x) / span_x;
    float fy = (float)fma(vy, dt_s, y) / span_y;
    float dx = fminf(width_mm * fx, (float)(width_mm * (1.0 - fx)));
    float dy = fminf(height_mm * fy, (float)(height_mm * (1.0 - fy)));
    float margin_mm = (float)fma(3.0f * speed_mm_s, dt_s, 1.2);
    return fminf(dx, dy) < margin_mm;
}

/* Model for the faster of two low-pass filters on maximum finger speed. */
float
glidepad_mac_tap_speed(float previous, float fastest_mm_s, double dt_s)
{
    float keep = (float)exp2(-dt_s / 0.008f);
    return fmaf(keep, previous, (1.0f - keep) * fastest_mm_s);
}

/* Only the palm-based assignment branch for fresh candidates with known
 * hand and contact identity. Missing slots have a zero Y coordinate.
 * Excludes the separate lonely-thumb and previous-candidate paths. */
int
glidepad_mac_palm_rest(bool left_thumb, bool right_thumb,
                        int left_palms, int right_palms,
                        int left_fingers, int right_fingers,
                        float left_y, float right_y)
{
    if (right_thumb && right_palms && !right_fingers &&
        (left_thumb || left_fingers) &&
        (right_palms > left_palms ||
         (right_palms == left_palms && right_y > left_y)))
        return 1;
    if (left_thumb && left_palms && !left_fingers &&
        (right_thumb || right_fingers) &&
        (left_palms > right_palms ||
         (left_palms == right_palms && left_y > right_y)))
        return -1;
    return 0;
}
