/*
 * Seven Kingdoms: Ancient Adversaries
 * VGA management class — SDL 1.2 / RetroFW edition
 */

#ifndef __OVGA_H
#define __OVGA_H

#include <OVGABUF.h>
#include <COLOR.h>
#include <SDL.h>

#define VGA_WIDTH             800
#define VGA_HEIGHT            600
#define VGA_BPP                 8
#define VGA_PALETTE_SIZE      256

#define MAX_BRIGHTNESS_ADJUST_DEGREE 10

#define IF_LIGHT_BORDER_COLOR     V_WHITE
#define IF_DARK_BORDER_COLOR      V_BLACK
#define IF_UP_BRIGHTNESS_ADJUST   5
#define IF_DOWN_BRIGHTNESS_ADJUST 6

/* Byte-wise: MIPS SIGBUS on unaligned *(short*). */
#define get_bitmap_width(bitmapPtr)  ua_bitmap_width(bitmapPtr)
#define get_bitmap_height(bitmapPtr) ua_bitmap_height(bitmapPtr)

enum MouseInputMode
{
	MOUSE_INPUT_ABS,
	MOUSE_INPUT_REL,
	MOUSE_INPUT_REL_WARP,
};

enum WinGrab
{
	WINGRAB_OFF,
	WINGRAB_ON,
	WINGRAB_TOGGLE,
	WINGRAB_FORCE,
	WINGRAB_RESTORE,
};

class ColorTable;

class Vga
{
private:
	SDL_Surface*   screen;
	SDL_Joystick*  joystick;
	SDL_Color      game_pal[VGA_PALETTE_SIZE];
	SDL_Color*     custom_pal;
	Uint16         pal16[VGA_PALETTE_SIZE];

	int win_grab_forced;
	int win_grab_user_mode;
	int bound_x1, bound_y1, bound_x2, bound_y2;
	int boundary_set;

	int pad_left, pad_right;
	int letter_x, letter_y, letter_w, letter_h;
	int mouse_hold_left, mouse_hold_right;
	int mouse_speed;
	int last_axis_x, last_axis_y;

public:
	ColorTable*    vga_color_table;
	unsigned char  gray_remap_table[VGA_PALETTE_SIZE];

	static VgaBuf* active_buf;
	static char    use_back_buf;
	static char    opaque_flag;

	MouseInputMode mouse_mode;

public:
	Vga();
	~Vga();

	int    init();
	void   deinit();

	char   is_inited()  { return screen != NULL; }

	int    load_pal(const char* fileName);
	void   activate_pal(VgaBuf*);

	int    set_custom_palette(char*);
	void   free_custom_palette();
	void   adjust_brightness(int changeValue);

	void use_front() { use_back_buf=0; active_buf = &vga_front; }
	void use_back()  { use_back_buf=1; active_buf = &vga_back;  }

	void   handle_messages();
	void   flag_redraw();
	int    is_full_screen();
	int    is_input_grabbed();
	void   update_boundary();
	void   update_mouse_pos();
	void   set_full_screen_mode(int mode);
	void   set_mouse_mode(MouseInputMode mode);
	void   set_window_grab(WinGrab mode);
	void   flip();
	void   save_status_report();

private:
	void   get_window_scale(float *xscale, float *yscale);
	void   rebuild_pal16(const SDL_Color *pal);
	void   map_screen_to_logical(int sx, int sy, int *lx, int *ly);
	void   poll_virtual_mouse();
	int    handle_pad_key(SDLKey key, int down);
	int    handle_joy_button(int button, int down);
};

extern Vga vga;

#endif
