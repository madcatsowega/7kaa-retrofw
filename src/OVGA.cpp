/*
 * Seven Kingdoms: Ancient Adversaries
 * VGA management — SDL 1.2.15 for RetroFW (RS-97 Plus, 480x320).
 *
 * The game still draws to 800x600 8-bit surfaces. flip() nearest-neighbour
 * scales that into a 4:3 view on the 480x320 panel (426x320, pillarboxed).
 * D-pad / analog drive a virtual mouse; face buttons click.
 */

#include <OVGA.h>
#include <OMOUSE.h>
#include <OCOLTBL.h>
#include <OSYS.h>
#include <dbglog.h>
#include <version.h>
#include <FilePath.h>
#include <ConfigAdv.h>
#include <bootlog.h>
#include <string.h>
#include <stdio.h>

DBGLOG_DEFAULT_CHANNEL(Vga);

#ifdef RETROFW
#define SCREEN_W 480
#define SCREEN_H 320
#else
#define SCREEN_W 800
#define SCREEN_H 600
#endif

#define AXIS_DEADZONE 8000

char    Vga::use_back_buf = 0;
char    Vga::opaque_flag  = 0;
VgaBuf* Vga::active_buf   = &vga_front;

static Uint16 rgb_to_screen(SDL_Surface *s, Uint8 r, Uint8 g, Uint8 b)
{
	if (!s || !s->format)
		return (Uint16)(((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3));
	return (Uint16)SDL_MapRGB(s->format, r, g, b);
}

Vga::Vga()
{
	memset(game_pal, 0, sizeof(game_pal));
	memset(pal16, 0, sizeof(pal16));
	custom_pal = NULL;
	vga_color_table = NULL;
	screen = NULL;
	joystick = NULL;
	pad_left = pad_right = 0;
	letter_x = letter_y = 0;
	letter_w = SCREEN_W;
	letter_h = SCREEN_H;
	mouse_hold_left = mouse_hold_right = 0;
	mouse_speed = 5;
	last_axis_x = last_axis_y = 0;
}

Vga::~Vga()
{
	deinit();
}

int Vga::init()
{
	Uint32 flags;

	win_grab_forced = 0;
	win_grab_user_mode = 1;
	mouse_mode = MOUSE_INPUT_ABS;
	boundary_set = 0;

	bootlog("SDL_Init...");
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_TIMER) < 0)
	{
		bootlog("SDL_Init failed: %s", SDL_GetError());
		return 0;
	}
	bootlog("SDL_Init ok");

	SDL_ShowCursor(SDL_DISABLE);
	SDL_WM_SetCaption(WIN_TITLE, WIN_TITLE);
	SDL_EnableUNICODE(1);
	SDL_EnableKeyRepeat(0, 0);

	/* Catacombs of Eldrith video path, verbatim:
	   480x320 16-bit SWSURFACE first, then the same fallbacks. */
	SDL_JoystickEventState(SDL_ENABLE);
	if (SDL_NumJoysticks() > 0)
		joystick = SDL_JoystickOpen(0);

	flags = SDL_SWSURFACE;
	screen = SDL_SetVideoMode(480, 320, 16, flags);
	bootlog("SetVideoMode 480x320 sw: %s", screen ? "ok" : SDL_GetError());
	if (!screen)
		screen = SDL_SetVideoMode(480, 320, 16, flags);
	if (!screen)
	{
		screen = SDL_SetVideoMode(320, 240, 16, flags);
		bootlog("SetVideoMode 320x240 sw: %s", screen ? "ok" : SDL_GetError());
	}
	if (!screen)
	{
		screen = SDL_SetVideoMode(320, 480, 16, flags);
		bootlog("SetVideoMode 320x480 sw: %s", screen ? "ok" : SDL_GetError());
	}
	if (!screen)
	{
		screen = SDL_SetVideoMode(0, 0, 16, flags);
		bootlog("SetVideoMode 0x0 sw: %s", screen ? "ok" : SDL_GetError());
	}
	if (!screen)
		return 0;
	bootlog("video %dx%dx%d pitch=%d flags=0x%x",
	        screen->w, screen->h, screen->format->BitsPerPixel,
	        screen->pitch, screen->flags);

	/* Fill 480x320 full screen by default for larger, clearer fonts on handheld display.
	   Optional SK_ASPECT=4:3 environment variable for strict 4:3 pillarbox. */
	{
		const char *aspect = getenv("SK_ASPECT");
		if (aspect && strcmp(aspect, "4:3") == 0)
		{
			int dw = screen->w;
			int dh = (screen->w * VGA_HEIGHT) / VGA_WIDTH;
			if (dh > screen->h)
			{
				dh = screen->h;
				dw = (screen->h * VGA_WIDTH) / VGA_HEIGHT;
			}
			if (dw < 1) dw = 1;
			if (dh < 1) dh = 1;
			if (dw > screen->w) dw = screen->w;
			if (dh > screen->h) dh = screen->h;
			letter_w = dw;
			letter_h = dh;
			letter_x = (screen->w - dw) / 2;
			letter_y = (screen->h - dh) / 2;
		}
		else
		{
			letter_w = screen->w;
			letter_h = screen->h;
			letter_x = 0;
			letter_y = 0;
		}
	}
	bootlog("view %dx%d @ %d,%d", letter_w, letter_h, letter_x, letter_y);
	SDL_FillRect(screen, NULL, 0);

	return 1;
}

void Vga::deinit()
{
	vga_back.deinit();
	if (sys.debug_session)
		vga_true_front.deinit();
	vga_front.deinit();

	if (vga_color_table)
		delete vga_color_table;
	vga_color_table = NULL;
	if (custom_pal)
		mem_del(custom_pal);
	custom_pal = NULL;

	if (joystick)
	{
		SDL_JoystickClose(joystick);
		joystick = NULL;
	}

	screen = NULL;
	SDL_Quit();
}

void Vga::rebuild_pal16(const SDL_Color *pal)
{
	int i;
	if (!pal)
		return;
	for (i = 0; i < VGA_PALETTE_SIZE; i++)
		pal16[i] = rgb_to_screen(screen, pal[i].r, pal[i].g, pal[i].b);
}

int Vga::load_pal(const char* fileName)
{
	char palBuf[VGA_PALETTE_SIZE][3];
	File palFile;
	int i;

	palFile.file_open(fileName);
	palFile.file_seek(8);
	palFile.file_read(palBuf, VGA_PALETTE_SIZE * 3);
	palFile.file_close();

	for (i = 0; i < VGA_PALETTE_SIZE; i++)
	{
		game_pal[i].r = palBuf[i][0];
		game_pal[i].g = palBuf[i][1];
		game_pal[i].b = palBuf[i][2];
	}

	PalDesc palDesc((unsigned char *)game_pal, sizeof(SDL_Color),
	                VGA_PALETTE_SIZE, 8);
	vga_color_table = new ColorTable;
	vga_color_table->generate_table(MAX_BRIGHTNESS_ADJUST_DEGREE, palDesc,
	                                ColorTable::bright_func);
	rebuild_pal16(game_pal);
	return 1;
}

void Vga::activate_pal(VgaBuf* vgaBufPtr)
{
	vgaBufPtr->activate_pal(game_pal);
	rebuild_pal16(game_pal);
}

int Vga::set_custom_palette(char *fileName)
{
	char palBuf[VGA_PALETTE_SIZE][3];
	File palFile;
	int i;

	if (!custom_pal)
		custom_pal = (SDL_Color *)mem_add(sizeof(SDL_Color) * VGA_PALETTE_SIZE);

	palFile.file_open(fileName);
	palFile.file_seek(8);
	palFile.file_read(palBuf, VGA_PALETTE_SIZE * 3);
	palFile.file_close();

	for (i = 0; i < VGA_PALETTE_SIZE; i++)
	{
		custom_pal[i].r = palBuf[i][0];
		custom_pal[i].g = palBuf[i][1];
		custom_pal[i].b = palBuf[i][2];
	}

	vga_front.activate_pal(custom_pal);
	rebuild_pal16(custom_pal);
	return 1;
}

void Vga::free_custom_palette()
{
	if (custom_pal)
	{
		mem_del(custom_pal);
		custom_pal = NULL;
	}
	vga_front.activate_pal(game_pal);
	rebuild_pal16(game_pal);
}

void Vga::adjust_brightness(int changeValue)
{
	int i, newRed, newGreen, newBlue;
	SDL_Color palBuf[VGA_PALETTE_SIZE];

	for (i = 0; i < VGA_PALETTE_SIZE; i++)
	{
		newRed   = (int)game_pal[i].r + changeValue;
		newGreen = (int)game_pal[i].g + changeValue;
		newBlue  = (int)game_pal[i].b + changeValue;
		palBuf[i].r = MIN(255, MAX(newRed, 0));
		palBuf[i].g = MIN(255, MAX(newGreen, 0));
		palBuf[i].b = MIN(255, MAX(newBlue, 0));
	}

	vga_front.temp_unlock();
	vga_front.activate_pal(palBuf);
	vga_front.temp_restore_lock();
	rebuild_pal16(palBuf);
}

static int zoom_mode = 0; // 0 = Full Scaled (800x600 -> 480x320), 1 = 1:1 Tactical Zoom
static int zoom_cam_x = 0;
static int zoom_cam_y = 0;
static int btn_start_held = 0;
static int btn_select_held = 0;

static void check_exit_combo()
{
	if (btn_start_held && btn_select_held)
	{
		bootlog("Start+Select exit combo triggered: exiting cleanly");
		sys.signal_exit_flag = 1;
	}
}

static void update_zoom_camera()
{
	int target_x = mouse.cur_x - 240;
	int target_y = mouse.cur_y - 160;
	if (target_x < 0) target_x = 0;
	if (target_y < 0) target_y = 0;
	if (target_x > VGA_WIDTH - 480) target_x = VGA_WIDTH - 480;
	if (target_y > VGA_HEIGHT - 320) target_y = VGA_HEIGHT - 320;
	zoom_cam_x = target_x;
	zoom_cam_y = target_y;
}

void Vga::map_screen_to_logical(int sx, int sy, int *lx, int *ly)
{
	if (zoom_mode)
	{
		update_zoom_camera();
		int x = sx - letter_x;
		int y = sy - letter_y;
		if (x < 0) x = 0;
		if (y < 0) y = 0;
		if (x >= 480) x = 479;
		if (y >= 320) y = 319;
		*lx = x + zoom_cam_x;
		*ly = y + zoom_cam_y;
		if (*lx > VGA_WIDTH - 1) *lx = VGA_WIDTH - 1;
		if (*ly > VGA_HEIGHT - 1) *ly = VGA_HEIGHT - 1;
	}
	else
	{
		int x = sx - letter_x;
		int y = sy - letter_y;
		if (x < 0) x = 0;
		if (y < 0) y = 0;
		if (x >= letter_w) x = letter_w - 1;
		if (y >= letter_h) y = letter_h - 1;
		*lx = x * VGA_WIDTH / letter_w;
		*ly = y * VGA_HEIGHT / letter_h;
	}
}

static int l_shoulder_held = 0;
static int l_shoulder_used_as_modifier = 0;
static int current_speed_level = 0; // 0=1x (3), 1=2x (9), 2=4x (18)

int Vga::handle_pad_key(SDLKey key, int down)
{
	/* L Shoulder button (Tab / Joy 4) */
	if (key == SDLK_TAB)
	{
		l_shoulder_held = down;
		if (!down)
		{
			if (!l_shoulder_used_as_modifier)
			{
				mouse.add_key_event(SDLK_TAB, misc.get_time()); /* Single tap = cycle unit/town */
			}
			l_shoulder_used_as_modifier = 0;
		}
		return 1;
	}

	/* While L is held, buttons and D-Pad trigger tactical commands */
	if (l_shoulder_held)
	{
		switch (key)
		{
		case SDLK_UP:
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				mouse.add_key_event(SDLK_j, misc.get_time()); /* Jump to Raw Site */
				bootlog("L+Up: Jump to Raw Site");
			}
			return 1;
		case SDLK_DOWN:
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				mouse.add_key_event(SDLK_f, misc.get_time()); /* Jump to Camp */
				bootlog("L+Down: Jump to Camp");
			}
			return 1;
		case SDLK_LEFT:
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				mouse.add_key_event(SDLK_e, misc.get_time()); /* Cycle Map Mode */
				bootlog("L+Left: Cycle Map Mode");
			}
			return 1;
		case SDLK_RIGHT:
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				mouse.add_key_event(SDLK_x, misc.get_time()); /* Clear News */
				bootlog("L+Right: Clear News");
			}
			return 1;
		case SDLK_LCTRL: /* L + A: Cycle Game Speed */
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				current_speed_level = (current_speed_level + 1) % 3;
				int spd = (current_speed_level == 0) ? 3 : ((current_speed_level == 1) ? 9 : 18);
				sys.set_speed(spd);
				bootlog("L+A Speed toggle: level=%d spd=%d", current_speed_level, spd);
			}
			return 1;
		case SDLK_LALT: /* L + B: Toggle Pause */
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				sys.set_speed(0);
				bootlog("L+B Pause toggle");
			}
			return 1;
		case SDLK_SPACE: /* L + X: Jump to King */
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				mouse.add_key_event(SDLK_k, misc.get_time());
				bootlog("L+X Jump to King");
			}
			return 1;
		case SDLK_LSHIFT: /* L + Y: Jump to General */
			l_shoulder_used_as_modifier = 1;
			if (down)
			{
				mouse.add_key_event(SDLK_g, misc.get_time());
				bootlog("L+Y Jump to General");
			}
			return 1;
		default:
			break;
		}
	}

	/* Standard button actions */
	switch (key)
	{
	case SDLK_UP:
	case SDLK_DOWN:
	case SDLK_LEFT:
	case SDLK_RIGHT:
		return 1;
	case SDLK_LCTRL: /* A */
		if (down && !mouse_hold_left)
		{
			mouse.add_event(LEFT_BUTTON);
			mouse_hold_left = 1;
		}
		else if (!down && mouse_hold_left)
		{
			mouse.add_event(LEFT_BUTTON_RELEASE);
			mouse.reset_boundary();
			mouse_hold_left = 0;
		}
		return 1;
	case SDLK_LALT: /* B */
		if (down && !mouse_hold_right)
		{
			mouse.add_event(RIGHT_BUTTON);
			mouse_hold_right = 1;
		}
		else if (!down && mouse_hold_right)
		{
			mouse.add_event(RIGHT_BUTTON_RELEASE);
			mouse_hold_right = 0;
		}
		return 1;
	case SDLK_SPACE: /* X */
		if (down)
			mouse.add_key_event(SDLK_SPACE, misc.get_time());
		return 1;
	case SDLK_LSHIFT: /* Y */
		if (down)
		{
			mouse.update_skey_state();
			mouse.add_key_event(SDLK_LSHIFT, misc.get_time());
		}
		else
			mouse.update_skey_state();
		return 1;
	case SDLK_BACKSPACE: /* R shoulder / Backspace / R key */
	case SDLK_r:
		if (down)
		{
			zoom_mode = !zoom_mode;
			sys.need_redraw_flag = 1;
			bootlog("Zoom mode toggled: %d", zoom_mode);
		}
		return 1;
	case SDLK_ESCAPE: /* Select */
		btn_select_held = down;
		check_exit_combo();
		if (down)
			mouse.add_key_event(SDLK_ESCAPE, misc.get_time());
		return 1;
	case SDLK_RETURN: /* Start */
		btn_start_held = down;
		check_exit_combo();
		if (down)
			mouse.add_key_event(SDLK_RETURN, misc.get_time());
		return 1;
	default:
		return 0;
	}
}

int Vga::handle_joy_button(int button, int down)
{
	/* RetroFW joy button mapping: 
	   0=A (SDLK_LCTRL), 1=B (SDLK_LALT), 2=Y (SDLK_LSHIFT), 3=X (SDLK_SPACE),
	   4=L (SDLK_TAB), 5=R (SDLK_BACKSPACE), 8=Select (SDLK_ESCAPE), 9=Start (SDLK_RETURN) */
	switch (button)
	{
	case 0: return handle_pad_key(SDLK_LCTRL, down);
	case 1: return handle_pad_key(SDLK_LALT, down);
	case 2: return handle_pad_key(SDLK_LSHIFT, down);
	case 3: return handle_pad_key(SDLK_SPACE, down);
	case 4: return handle_pad_key(SDLK_TAB, down);
	case 5: return handle_pad_key(SDLK_BACKSPACE, down);
	case 8: return handle_pad_key(SDLK_ESCAPE, down);
	case 9: return handle_pad_key(SDLK_RETURN, down);
	default: return 0;
	}
}

void Vga::poll_virtual_mouse()
{
	if (l_shoulder_held)
	{
		return;
	}

	/* Time-based mouse polling with adaptive acceleration curve:
	   - Precision tap (0-120ms): 140 px/s (1-2 pixel nudges for fine UI clicks)
	   - Smooth ramp (120-350ms): accelerates smoothly from 140 px/s to 440 px/s
	   - Fast glide (>350ms): 480 px/s for swift map scrolling */
	static Uint32 last_ticks = 0;
	static Uint32 hold_ms = 0;
	static float acc_x = 0.f, acc_y = 0.f;
	Uint8 *keys;
	int dir_x = 0, dir_y = 0;
	float analog_x = 0.f, analog_y = 0.f;
	Uint32 now, dt;
	float speed, step_x, step_y;
	int dx, dy, nx, ny;

	now = SDL_GetTicks();
	dt = last_ticks ? (now - last_ticks) : 16;
	last_ticks = now;
	if (dt < 1)
		return;
	if (dt > 50)
		dt = 50;

	keys = SDL_GetKeyState(NULL);
	if (keys[SDLK_UP])    dir_y -= 1;
	if (keys[SDLK_DOWN])  dir_y += 1;
	if (keys[SDLK_LEFT])  dir_x -= 1;
	if (keys[SDLK_RIGHT]) dir_x += 1;

	if (joystick)
	{
		Sint16 ax = SDL_JoystickGetAxis(joystick, 0);
		Sint16 ay = SDL_JoystickGetAxis(joystick, 1);
		if (ax > AXIS_DEADZONE || ax < -AXIS_DEADZONE)
			analog_x = (float)ax / 32767.f;
		if (ay > AXIS_DEADZONE || ay < -AXIS_DEADZONE)
			analog_y = (float)ay / 32767.f;

		/* Hat is the same D-pad as the arrow keys on RetroFW — only use it
		   if we did not already see key state, or a tap is counted twice. */
		if (!dir_x && !dir_y && SDL_JoystickNumHats(joystick) > 0)
		{
			Uint8 hat = SDL_JoystickGetHat(joystick, 0);
			if (hat & SDL_HAT_UP)    dir_y -= 1;
			if (hat & SDL_HAT_DOWN)  dir_y += 1;
			if (hat & SDL_HAT_LEFT)  dir_x -= 1;
			if (hat & SDL_HAT_RIGHT) dir_x += 1;
		}
	}

	if (!dir_x && !dir_y && analog_x == 0.f && analog_y == 0.f)
	{
		hold_ms = 0;
		acc_x = acc_y = 0.f;
		return;
	}

	hold_ms += dt;

	speed = 140.f;
	if (hold_ms > 350)
		speed = 480.f;
	else if (hold_ms > 120)
		speed = 140.f + (340.f * (float)(hold_ms - 120) / 230.f);

	step_x = (dir_x + analog_x) * speed * (float)dt / 1000.f;
	step_y = (dir_y + analog_y) * speed * (float)dt / 1000.f;
	acc_x += step_x;
	acc_y += step_y;

	dx = (int)acc_x;
	dy = (int)acc_y;
	acc_x -= (float)dx;
	acc_y -= (float)dy;
	if (!dx && !dy)
		return;

	nx = mouse.cur_x + dx;
	ny = mouse.cur_y + dy;
	if (nx < 0) nx = 0;
	if (ny < 0) ny = 0;
	if (nx > VGA_WIDTH - 1) nx = VGA_WIDTH - 1;
	if (ny > VGA_HEIGHT - 1) ny = VGA_HEIGHT - 1;
	mouse.process_mouse_motion(nx, ny);
}

void Vga::handle_messages()
{
	SDL_Event event;

	if (joystick)
		SDL_JoystickUpdate();

	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
		case SDL_QUIT:
			sys.signal_exit_flag = 1;
			break;

		case SDL_ACTIVEEVENT:
			if (event.active.gain)
			{
				sys.need_redraw_flag = 1;
				if (!sys.is_mp_game && config_adv.vga_pause_on_focus_loss)
					sys.unpause();
				mouse.update_skey_state();
				SDL_ShowCursor(SDL_DISABLE);
			}
			else if (event.active.state & (SDL_APPINPUTFOCUS | SDL_APPACTIVE))
			{
				if (!sys.is_mp_game && config_adv.vga_pause_on_focus_loss)
					sys.pause();
			}
			break;

		case SDL_MOUSEMOTION:
		{
			int lx, ly;
			map_screen_to_logical(event.motion.x, event.motion.y, &lx, &ly);
			mouse.process_mouse_motion(lx, ly);
			break;
		}

		case SDL_MOUSEBUTTONDOWN:
			if (event.button.button == SDL_BUTTON_LEFT)
				mouse.add_event(LEFT_BUTTON);
			else if (event.button.button == SDL_BUTTON_RIGHT)
				mouse.add_event(RIGHT_BUTTON);
			else if (event.button.button == SDL_BUTTON_WHEELUP)
				mouse.process_scroll(0, -1);
			else if (event.button.button == SDL_BUTTON_WHEELDOWN)
				mouse.process_scroll(0, 1);
			break;

		case SDL_MOUSEBUTTONUP:
			if (event.button.button == SDL_BUTTON_LEFT)
			{
				mouse.add_event(LEFT_BUTTON_RELEASE);
				mouse.reset_boundary();
			}
			else if (event.button.button == SDL_BUTTON_RIGHT)
				mouse.add_event(RIGHT_BUTTON_RELEASE);
			break;

		case SDL_KEYDOWN:
			if (handle_pad_key(event.key.keysym.sym, 1))
				break;
			if ((event.key.keysym.mod & (KMOD_LALT | KMOD_RALT)) &&
			    event.key.keysym.sym == SDLK_F4)
			{
				sys.signal_exit_flag = 1;
				break;
			}
			mouse.update_skey_state();
			mouse.add_key_event(event.key.keysym.sym, misc.get_time());
			if (event.key.keysym.unicode >= 32 && event.key.keysym.unicode < 127)
			{
				char tmp[2] = { (char)event.key.keysym.unicode, 0 };
				mouse.add_typing_event(tmp, misc.get_time());
			}
			break;

		case SDL_KEYUP:
			if (handle_pad_key(event.key.keysym.sym, 0))
				break;
			mouse.update_skey_state();
			break;

		case SDL_JOYBUTTONDOWN:
			handle_joy_button(event.jbutton.button, 1);
			break;
		case SDL_JOYBUTTONUP:
			handle_joy_button(event.jbutton.button, 0);
			break;

		default:
			break;
		}
	}

	poll_virtual_mouse();
}

void Vga::flag_redraw()
{
}

int Vga::is_full_screen()
{
#ifdef RETROFW
	return 1;
#else
	return screen && (screen->flags & SDL_FULLSCREEN) != 0;
#endif
}

int Vga::is_input_grabbed()
{
	return 1;
}

void Vga::update_boundary()
{
	boundary_set = 1;
}

void Vga::update_mouse_pos()
{
}

void Vga::set_full_screen_mode(int)
{
	sys.need_redraw_flag = 1;
}

void Vga::set_mouse_mode(MouseInputMode mode)
{
	mouse_mode = mode;
}

void Vga::set_window_grab(WinGrab mode)
{
	switch (mode)
	{
	case WINGRAB_OFF:
		win_grab_user_mode = 0;
		break;
	case WINGRAB_ON:
	case WINGRAB_TOGGLE:
		win_grab_user_mode = 1;
		break;
	case WINGRAB_FORCE:
		win_grab_forced = 1;
		break;
	case WINGRAB_RESTORE:
		win_grab_forced = 0;
		break;
	default:
		break;
	}
}

void Vga::flip()
{
	static Uint32 ticks = 0;
	Uint32 cur_ticks;
	SDL_Surface *src;
	int x, y;

	if (!is_inited() || !vga_front.surface)
		return;

	cur_ticks = SDL_GetTicks();
	if (!(cur_ticks > ticks + 17 || cur_ticks < ticks))
		return;
	ticks = cur_ticks;

	src = vga_front.surface;

#ifdef RETROFW
	if (zoom_mode)
	{
		update_zoom_camera();

		if (SDL_MUSTLOCK(screen))
			SDL_LockSurface(screen);
		if (SDL_MUSTLOCK(src))
			SDL_LockSurface(src);

		int dw = 480;
		int dh = 320;
		int ox = (screen->w > 480) ? (screen->w - 480) / 2 : 0;
		int oy = (screen->h > 320) ? (screen->h - 320) / 2 : 0;

		if (screen->format->BytesPerPixel == 2)
		{
			for (y = 0; y < dh; y++)
			{
				const Uint8 *src_row = (const Uint8 *)src->pixels + (zoom_cam_y + y) * src->pitch + zoom_cam_x;
				Uint16 *dst_row = (Uint16 *)((Uint8 *)screen->pixels + (oy + y) * screen->pitch + ox * 2);
				for (x = 0; x < dw; x++)
					dst_row[x] = pal16[src_row[x]];
			}
		}
		else
		{
			for (y = 0; y < dh; y++)
			{
				const Uint8 *src_row = (const Uint8 *)src->pixels + (zoom_cam_y + y) * src->pitch + zoom_cam_x;
				Uint8 *dst_row = (Uint8 *)screen->pixels + (oy + y) * screen->pitch + ox * screen->format->BytesPerPixel;
				for (x = 0; x < dw; x++)
				{
					int idx = src_row[x];
					Uint32 c = SDL_MapRGB(screen->format, game_pal[idx].r, game_pal[idx].g, game_pal[idx].b);
					if (screen->format->BytesPerPixel == 4)
						((Uint32 *)dst_row)[x] = c;
				}
			}
		}

		if (SDL_MUSTLOCK(src))
			SDL_UnlockSurface(src);
		if (SDL_MUSTLOCK(screen))
			SDL_UnlockSurface(screen);
	}
	else
	/* Overview mode: fast area box-sampling to preserve thin font strokes and details. */
	{
		static int x_src0[1024];
		static int x_src1[1024];
		static Uint8 x_blend[1024];
		static int y_map[1024];
		static int last_dw = -1, last_dh = -1;
		int dw = letter_w, dh = letter_h, ox = letter_x, oy = letter_y;

		if (dw != last_dw || dh != last_dh)
		{
			int max_x = dw < 1024 ? dw : 1024;
			int max_y = dh < 1024 ? dh : 1024;
			for (x = 0; x < max_x; x++)
			{
				int s0 = (x * VGA_WIDTH) / dw;
				int s1 = ((x + 1) * VGA_WIDTH) / dw;
				if (s0 >= VGA_WIDTH) s0 = VGA_WIDTH - 1;
				if (s1 > VGA_WIDTH) s1 = VGA_WIDTH;
				x_src0[x] = s0;
				if (s1 > s0 + 1)
				{
					x_src1[x] = s0 + 1;
					x_blend[x] = 1;
				}
				else
				{
					x_src1[x] = s0;
					x_blend[x] = 0;
				}
			}
			for (y = 0; y < max_y; y++)
			{
				int syi = (y * VGA_HEIGHT) / dh;
				if (syi >= VGA_HEIGHT) syi = VGA_HEIGHT - 1;
				y_map[y] = syi;
			}
			last_dw = dw;
			last_dh = dh;
		}

		if (SDL_MUSTLOCK(screen))
			SDL_LockSurface(screen);
		if (SDL_MUSTLOCK(src))
			SDL_LockSurface(src);

		if (screen->format->BytesPerPixel == 2)
		{
			for (y = 0; y < dh; y++)
			{
				const Uint8 *src_row = (const Uint8 *)src->pixels + y_map[y] * src->pitch;
				Uint16 *dst_row = (Uint16 *)((Uint8 *)screen->pixels + (oy + y) * screen->pitch + ox * 2);
				for (x = 0; x < dw; x++)
				{
					Uint16 c1 = pal16[src_row[x_src0[x]]];
					if (x_blend[x])
					{
						Uint16 c2 = pal16[src_row[x_src1[x]]];
						dst_row[x] = ((c1 & 0xF7DE) >> 1) + ((c2 & 0xF7DE) >> 1);
					}
					else
					{
						dst_row[x] = c1;
					}
				}
			}
		}
		else
		{
			for (y = 0; y < dh; y++)
			{
				const Uint8 *src_row = (const Uint8 *)src->pixels + y_map[y] * src->pitch;
				Uint8 *dst_row = (Uint8 *)screen->pixels + (oy + y) * screen->pitch + ox * screen->format->BytesPerPixel;
				for (x = 0; x < dw; x++)
				{
					int idx = src_row[x_src0[x]];
					Uint32 c = SDL_MapRGB(screen->format, game_pal[idx].r, game_pal[idx].g, game_pal[idx].b);
					if (screen->format->BytesPerPixel == 4)
						((Uint32 *)dst_row)[x] = c;
				}
			}
		}

		if (SDL_MUSTLOCK(src))
			SDL_UnlockSurface(src);
		if (SDL_MUSTLOCK(screen))
			SDL_UnlockSurface(screen);
	}

	SDL_Flip(screen);
#else
	/* Host: 1:1 blit with palette convert via SDL. */
	if (src->format->BitsPerPixel == 8)
		SDL_SetColors(src, custom_pal ? custom_pal : game_pal, 0, 256);
	SDL_BlitSurface(src, NULL, screen, NULL);
	SDL_Flip(screen);
#endif
}

void Vga::save_status_report()
{
	FilePath path(sys.dir_config);
	FILE *file;
	const SDL_version *ver;

	path += "sdl.txt";
	if (path.error_flag)
		return;

	file = fopen(path, "w");
	if (!file)
		return;

	fprintf(file, "=== Seven Kingdoms " SKVERSION " RetroFW ===\n");
	{
		char drv[32];
		if (SDL_VideoDriverName(drv, sizeof(drv)))
			fprintf(file, "SDL video driver: %s\n", drv);
	}
	ver = SDL_Linked_Version();
	fprintf(file, "SDL version: %d.%d.%d\n", ver->major, ver->minor, ver->patch);
	if (screen)
		fprintf(file, "Screen: %dx%dx%d flags=0x%x\n",
		        screen->w, screen->h, screen->format->BitsPerPixel, screen->flags);
	fprintf(file, "Logical: %dx%d  view: %dx%d @ %d,%d\n",
	        VGA_WIDTH, VGA_HEIGHT, letter_w, letter_h, letter_x, letter_y);
	fclose(file);
}

void Vga::get_window_scale(float *xscale, float *yscale)
{
	*xscale = (float)letter_w / (float)VGA_WIDTH;
	*yscale = (float)letter_h / (float)VGA_HEIGHT;
}
