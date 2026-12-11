/* SDL 2.0 APIs used by 7kaa, implemented on SDL 1.2.15. */
#ifndef SDL12_COMPAT_H
#define SDL12_COMPAT_H

#include <SDL.h>
#include <SDL_endian.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* SDL2 float endian helpers. JZ4760 is little-endian. */
static inline float SDL_SwapFloat(float x)
{
	union { float f; Uint32 u; } v;
	v.f = x;
	v.u = SDL_Swap32(v.u);
	return v.f;
}
#if SDL_BYTEORDER == SDL_LIL_ENDIAN
#define SDL_SwapFloatLE(x) (x)
#define SDL_SwapFloatBE(x) SDL_SwapFloat(x)
#else
#define SDL_SwapFloatLE(x) SDL_SwapFloat(x)
#define SDL_SwapFloatBE(x) (x)
#endif

#ifndef SDL_MESSAGEBOX_ERROR
#define SDL_MESSAGEBOX_ERROR 0x00000010u
#endif

typedef SDLKey SDL_Keycode;

/* SDL2 renamed keypad digits and GUI keys. */
#ifndef SDLK_KP_0
#define SDLK_KP_0 SDLK_KP0
#define SDLK_KP_1 SDLK_KP1
#define SDLK_KP_2 SDLK_KP2
#define SDLK_KP_3 SDLK_KP3
#define SDLK_KP_4 SDLK_KP4
#define SDLK_KP_5 SDLK_KP5
#define SDLK_KP_6 SDLK_KP6
#define SDLK_KP_7 SDLK_KP7
#define SDLK_KP_8 SDLK_KP8
#define SDLK_KP_9 SDLK_KP9
#endif
#ifndef SDLK_LGUI
#define SDLK_LGUI SDLK_LSUPER
#define SDLK_RGUI SDLK_RSUPER
#endif
#ifndef SDLK_NUMPADCOMMA
#define SDLK_NUMPADCOMMA SDLK_COMMA
#endif
#ifndef KMOD_GUI
#define KMOD_GUI KMOD_META
#endif

static inline void SDL_StartTextInput(void) {}
static inline void SDL_StopTextInput(void) {}
static inline SDL_bool SDL_IsTextInputActive(void) { return SDL_FALSE; }

static inline char *SDL_GetPrefPath(const char *org, const char *app)
{
	const char *home = getenv("HOME");
	size_t n;
	char *path;

	if (!home || !home[0])
		home = "/tmp";
	if (!org)
		org = "7kfans.com";
	if (!app)
		app = "7kaa";

	n = strlen(home) + strlen(org) + strlen(app) + 8;
	path = (char *)malloc(n);
	if (!path)
		return NULL;
	snprintf(path, n, "%s/.%s/%s/", home, org, app);
	return path;
}

static inline int SDL_ShowSimpleMessageBox(Uint32 /*flags*/, const char *title,
                                           const char *message, void * /*window*/)
{
	fprintf(stderr, "%s: %s\n", title ? title : "7kaa",
	        message ? message : "");
	return 0;
}

static inline int SDL_SetPaletteColors(SDL_Palette *palette,
                                       const SDL_Color *colors,
                                       int firstcolor, int ncolors)
{
	if (!palette || !colors || !palette->colors)
		return -1;
	if (firstcolor < 0 || firstcolor >= palette->ncolors)
		return -1;
	if (firstcolor + ncolors > palette->ncolors)
		ncolors = palette->ncolors - firstcolor;
	memcpy(palette->colors + firstcolor, colors,
	       (size_t)ncolors * sizeof(SDL_Color));
	return 0;
}

static inline int sdl12_name_eq(const char *a, const char *b)
{
	while (*a && *b)
	{
		if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
			return 0;
		++a;
		++b;
	}
	return *a == 0 && *b == 0;
}

static inline SDL_Keycode SDL_GetKeyFromName(const char *name)
{
	static const struct { const char *n; SDLKey k; } named[] = {
		{"up", SDLK_UP}, {"down", SDLK_DOWN},
		{"left", SDLK_LEFT}, {"right", SDLK_RIGHT},
		{"return", SDLK_RETURN}, {"enter", SDLK_RETURN},
		{"escape", SDLK_ESCAPE}, {"esc", SDLK_ESCAPE},
		{"space", SDLK_SPACE}, {"tab", SDLK_TAB},
		{"backspace", SDLK_BACKSPACE},
		{"delete", SDLK_DELETE}, {"insert", SDLK_INSERT},
		{"home", SDLK_HOME}, {"end", SDLK_END},
		{"pageup", SDLK_PAGEUP}, {"pagedown", SDLK_PAGEDOWN},
		{"plus", SDLK_PLUS}, {"minus", SDLK_MINUS},
		{"equals", SDLK_EQUALS}, {"equal", SDLK_EQUALS},
		{"f1", SDLK_F1}, {"f2", SDLK_F2}, {"f3", SDLK_F3},
		{"f4", SDLK_F4}, {"f5", SDLK_F5}, {"f6", SDLK_F6},
		{"f7", SDLK_F7}, {"f8", SDLK_F8}, {"f9", SDLK_F9},
		{"f10", SDLK_F10}, {"f11", SDLK_F11}, {"f12", SDLK_F12},
		{"lshift", SDLK_LSHIFT}, {"rshift", SDLK_RSHIFT},
		{"lctrl", SDLK_LCTRL}, {"rctrl", SDLK_RCTRL},
		{"lalt", SDLK_LALT}, {"ralt", SDLK_RALT},
		{NULL, SDLK_UNKNOWN}
	};
	int i;

	if (!name || !name[0])
		return SDLK_UNKNOWN;

	if (!name[1])
	{
		unsigned char c = (unsigned char)name[0];
		if (c >= 'A' && c <= 'Z')
			return (SDLKey)(SDLK_a + (c - 'A'));
		if (c >= 'a' && c <= 'z')
			return (SDLKey)(SDLK_a + (c - 'a'));
		if (c >= '0' && c <= '9')
			return (SDLKey)(SDLK_0 + (c - '0'));
		switch (c)
		{
		case ',': return SDLK_COMMA;
		case '.': return SDLK_PERIOD;
		case '-': return SDLK_MINUS;
		case '=': return SDLK_EQUALS;
		case ' ': return SDLK_SPACE;
		case '+': return SDLK_PLUS;
		case '/': return SDLK_SLASH;
		case ';': return SDLK_SEMICOLON;
		case '\'': return SDLK_QUOTE;
		default: return SDLK_UNKNOWN;
		}
	}

	for (i = 0; named[i].n; ++i)
	{
		if (sdl12_name_eq(name, named[i].n))
			return named[i].k;
	}
	return SDLK_UNKNOWN;
}

#endif
