#include <stdio.h>
#include <unistd.h>
#include <linux/input-event-codes.h>

#include "tinp.h"

int main(void) {
    if (tinp_init() < 0) {
        printf("Failed to initialize tinp!\n");
        return 1;
    }

    printf("\n=== TINP INPUT TEST ===\n");
    printf("Press keys or move your mouse.\n");
    printf("Press ESC to exit.\n\n");

    while (1) {
        tinp_update();

        if (tinp_is_pressed(KEY_W))
            printf("[KEY] W pressed\n");

        if (tinp_is_held(KEY_W))
            printf("[KEY] W held\n");

        if (tinp_is_released(KEY_W))
            printf("[KEY] W released\n");

        if (tinp_is_pressed(KEY_SPACE))
            printf("[KEY] SPACE pressed\n");

        if (tinp_is_pressed(KEY_ESC)) {
            printf("[KEY] ESC pressed - exiting\n");
            break;
        }

        if (tinp_mouse_is_pressed(BTN_LEFT))
            printf("[MOUSE] Left button pressed\n");

        if (tinp_mouse_is_held(BTN_LEFT))
            printf("[MOUSE] Left button held\n");

        if (tinp_mouse_is_released(BTN_LEFT))
            printf("[MOUSE] Left button released\n");

        if (tinp_mouse_is_pressed(BTN_RIGHT))
            printf("[MOUSE] Right button pressed\n");

        int dx = tinp_mouse_dx();
        int dy = tinp_mouse_dy();

        if (dx != 0 || dy != 0)
            printf("[MOUSE] Movement: X=%d Y=%d\n", dx, dy);

        usleep(10000);
    }

    tinp_close();
    printf("TINP closed.\n");

    return 0;
}
