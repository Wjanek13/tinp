#ifndef TINP_H
#define TINP_H

int tinp_init(void);
void tinp_update(void);
void tinp_close(void);

int tinp_is_held(int key);
int tinp_is_pressed(int key);
int tinp_is_released(int key);

int tinp_mouse_is_held(int button);
int tinp_mouse_is_pressed(int button);
int tinp_mouse_is_released(int button);

int tinp_mouse_dx(void);
int tinp_mouse_dy(void);

#endif
