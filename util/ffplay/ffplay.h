
#ifndef __FFPLAY_H__
#define __FFPLAY_H__

#ifdef __cplusplus
extern "C" {
#endif

int ffplay_main(int argc, char **argv);

int get_screen_width();

void set_screen_width(int width);

int get_screen_height();

void set_screen_height(int height);

int get_pos_x();

int get_pos_y();

void set_pos_x(int x_pos);

void set_pos_y(int y_pos);

#ifdef __cplusplus
}
#endif

#endif
