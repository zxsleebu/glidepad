#include "contact.c"
#include <assert.h>

int main(void)
{
    float mm = 0;
    for (int i = 0; i < 1000; i++)
        mm = glidepad_mac_thumb_budget(mm, 0.08f, -0.1f);
    assert(mm == 0);
    assert(!glidepad_mac_thumb_rest(0.25, 0.1, mm, false));
    assert(!glidepad_mac_thumb_rest(0.26, 0.02, mm, false));
    assert(glidepad_mac_thumb_rest(0.26, 0.03, mm, false));
    assert(!glidepad_mac_thumb_rest(0.26, 0.03, mm, true));
    mm = glidepad_mac_thumb_budget(mm, 3, 4);
    assert(mm == 4.86f);
    assert(!glidepad_mac_thumb_rest(0.26, 0.03, mm, false));
    assert(!glidepad_mac_thumb_release(mm, 0.87f));
    assert(glidepad_mac_thumb_release(mm, 0.88f));
    assert(!glidepad_mac_thumb_release(8.0f, 0.0f));
    assert(glidepad_mac_thumb_release(glidepad_mac_thumb_budget(mm,-3,-4), 0.0f));
    for (int i = 0; i < 35; i++)
        mm = glidepad_mac_thumb_budget(mm, 0, 0);
    assert(mm == 0);
    assert(!glidepad_mac_tap_excess(9, 1));
    assert(glidepad_mac_tap_excess(10, 1));
    assert(!glidepad_mac_tap_excess(4, 2));
    assert(glidepad_mac_tap_excess(5, 2));
    assert(glidepad_mac_tap_gate(.2, .12, .24, false, false, .61f, 80));
    assert(!glidepad_mac_tap_gate(.25, .12, .24, false, false, .61f, 80));
    assert(!glidepad_mac_tap_gate(.2, .125, .24, false, false, .61f, 80));
    assert(!glidepad_mac_tap_gate(.2, .12, .25, false, false, .61f, 80));
    assert(glidepad_mac_tap_gate(.2, .12, .25, true, false, .61f, 80));
    assert(!glidepad_mac_tap_gate(.02, .12, .24, false, true, .61f, 80));
    assert(!glidepad_mac_tap_gate(.2, .12, .24, false, false, .60f, 80));
    assert(!glidepad_mac_tap_gate(.2, .12, .24, false, false, .61f, 81));
    assert(!glidepad_mac_lift_near_edge(1280,800,0,0,2560,1600,128,80,0,.008));
    assert(glidepad_mac_lift_near_edge(16,800,0,0,2560,1600,128,80,0,.008));
    assert(!glidepad_mac_lift_near_edge(96,800,4000,0,2560,1600,128,80,200,.008));
    assert(glidepad_mac_lift_near_edge(96,800,-4000,0,2560,1600,128,80,200,.008));
    assert(glidepad_mac_lift_near_edge(1280,1599,0,0,2560,1600,128,80,0,.008));
    assert(glidepad_mac_tap_speed(0,160,.008f)==80);
    assert(glidepad_mac_tap_speed(160,0,.008f)==80);
    assert(glidepad_mac_tap_speed(160,0,.016f)==40);
    assert(glidepad_mac_palm_rest(true,false,1,0,0,1,3,0)==-1);
    assert(glidepad_mac_palm_rest(true,false,1,0,1,1,3,0)==0);
    assert(glidepad_mac_palm_rest(true,true,1,1,0,0,3,5)==1);
    assert(glidepad_mac_palm_rest(true,true,1,1,0,0,3,3)==0);
    assert(glidepad_mac_palm_rest(true,true,2,1,0,0,3,5)==-1);
}
