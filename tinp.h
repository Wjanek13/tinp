#pragma once

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <libevdev/libevdev.h>
#include <linux/input.h>
#include <linux/input-event-codes.h>

#define MAX_DEVICES 32

static int mouse_dx = 0;
static int mouse_dy = 0;

typedef enum {
    TINP_DEVICE_KEYBOARD,
    TINP_DEVICE_MOUSE
} TinpDeviceType;

typedef struct {
    int fd;
    struct libevdev *dev;
    TinpDeviceType type;
} TinpDevice;

typedef struct {
    int held;
    int pressed;
    int released;
} TinpState;

static TinpState keys[KEY_MAX + 1];
static TinpState mouse_buttons[KEY_MAX + 1];

static void update_state(TinpState *state, int value) {
    if (value == 1) {
        if (!state->held)
            state->pressed = 1;

        state->held = 1;
    }
    else if (value == 0) {
        if (state->held)
            state->released = 1;

        state->held = 0;
    }
}

static TinpDevice devices[MAX_DEVICES];
static int device_count = 0;

static int detect_device(struct libevdev *dev) {
    if (!libevdev_has_event_type(dev, EV_KEY))
        return -1;

    // keyboard
    if (libevdev_has_event_code(dev, EV_KEY, KEY_A) &&
        libevdev_has_event_code(dev, EV_KEY, KEY_ENTER)) {
        return TINP_DEVICE_KEYBOARD;
    }

    // mouse
    if (libevdev_has_event_type(dev, EV_REL) &&
        libevdev_has_event_code(dev, EV_REL, REL_X) &&
        libevdev_has_event_code(dev, EV_REL, REL_Y) &&
        libevdev_has_event_code(dev, EV_KEY, BTN_LEFT)) {
        return TINP_DEVICE_MOUSE;
    }

    return -1;
}

int tinp_init(void) {
    DIR *dir = opendir("/dev/input");

    if (!dir)
        return -1;

    struct dirent *entry;

    while ((entry = readdir(dir))) {
        if (strncmp(entry->d_name, "event", 5) != 0)
            continue;

        if (device_count >= MAX_DEVICES)
            break;

        char path[256];

        snprintf(path, sizeof(path),
                 "/dev/input/%s", entry->d_name);

        int fd = open(path, O_RDONLY | O_NONBLOCK);

        if (fd < 0)
            continue;

        struct libevdev *dev = NULL;

        if (libevdev_new_from_fd(fd, &dev) < 0) {
            close(fd);
            continue;
        }

        int type = detect_device(dev);

        if (type == -1) {
            libevdev_free(dev);
            close(fd);
            continue;
        }

        devices[device_count].fd = fd;
        devices[device_count].dev = dev;
        devices[device_count].type = type;

        printf("Name: %s\n", libevdev_get_name(dev));
        printf("Phys: %s\n", libevdev_get_phys(dev));
        printf("Path: %s\n", path);

        device_count++;
    }

    closedir(dir);

    return device_count > 0 ? 0 : -1;
}

void tinp_update(void) {
    mouse_dx = 0;
    mouse_dy = 0;

    for (int i = 0; i <= KEY_MAX; i++) {
        keys[i].pressed = 0;
        keys[i].released = 0;

        mouse_buttons[i].pressed = 0;
        mouse_buttons[i].released = 0;
    }

    struct input_event ev;

    for (int i = 0; i < device_count; i++) {
        TinpDevice *device = &devices[i];

        while (libevdev_next_event(
            device->dev,
            LIBEVDEV_READ_FLAG_NORMAL,
            &ev
        ) == LIBEVDEV_READ_STATUS_SUCCESS) {

            if (ev.type == EV_REL && device->type == TINP_DEVICE_MOUSE) {
                if (ev.code == REL_X)
                mouse_dx += ev.value;

                if (ev.code == REL_Y)
                mouse_dy += ev.value;
            }

            if (ev.type == EV_KEY) {
                if (ev.code > KEY_MAX)
                    continue;

                if (device->type == TINP_DEVICE_KEYBOARD)
                    update_state(&keys[ev.code], ev.value);

                else if (device->type == TINP_DEVICE_MOUSE)
                    update_state(&mouse_buttons[ev.code], ev.value);
            }
        }
    }
}

void tinp_close(void) {
    for (int i = 0; i < device_count; i++) {
        libevdev_free(devices[i].dev);
        close(devices[i].fd);
    }

    device_count = 0;
}

int tinp_is_held(int key) {
    if (key < 0 || key > KEY_MAX)
        return 0;

    return keys[key].held;
}

int tinp_is_pressed(int key) {
    if (key < 0 || key > KEY_MAX)
        return 0;

    return keys[key].pressed;
}

int tinp_is_released(int key) {
    if (key < 0 || key > KEY_MAX)
        return 0;

    return keys[key].released;
}

int tinp_mouse_is_held(int button) {
    if (button < 0 || button > KEY_MAX)
        return 0;

    return mouse_buttons[button].held;
}

int tinp_mouse_is_pressed(int button) {
    if (button < 0 || button > KEY_MAX)
        return 0;

    return mouse_buttons[button].pressed;
}

int tinp_mouse_is_released(int button) {
    if (button < 0 || button > KEY_MAX)
        return 0;

    return mouse_buttons[button].released;
}

int tinp_mouse_dx(void) {
    return mouse_dx;
}

int tinp_mouse_dy(void) {
    return mouse_dy;
}
