#include <sdl_audio.h>
#include <GAMEDEF.h>
#include <OSYS.h>
#include <OMISC.h>
#include <bootlog.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static const char *s_musicFiles[] = {
	"WAR.WAV",
	"NORMAN.WAV",
	"MAYA.WAV",
	"GREEK.WAV",
	"VIKING.WAV",
	"PERSIAN.WAV",
	"CHINESE.WAV",
	"JAPANESE.WAV",
	"WIN.WAV",
	"LOSE.WAV"
};

SdlAudio::SdlAudio()
	: wav_volume(80)
	, cd_volume(80)
	, cur_music(NULL)
{
	init_flag = false;
	mid_init_flag = false;
	wav_init_flag = false;
	cd_init_flag = false;
	mid_flag = true;
	wav_flag = true;
	cd_flag = true;
	for (int i = 0; i < 32; i++)
	{
		channel_chunks[i] = NULL;
		channel_is_loop[i] = false;
	}
}

SdlAudio::~SdlAudio()
{
	deinit();
}

int SdlAudio::init()
{
	if (init_flag)
		return 1;

	bootlog("SdlAudio::init()...");
	if (Mix_OpenAudio(22050, MIX_DEFAULT_FORMAT, 2, 1024) < 0)
	{
		bootlog("Mix_OpenAudio 22050 failed: %s, trying 44100", Mix_GetError());
		if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 1024) < 0)
		{
			bootlog("Mix_OpenAudio 44100 failed: %s", Mix_GetError());
			return 0;
		}
	}

	Mix_AllocateChannels(16);

	wav_res.init(DIR_RES "A_WAVE2.RES", 0, 0);

	wav_init_flag = true;
	mid_init_flag = true;
	cd_init_flag = true;
	init_flag = true;

	bootlog("SdlAudio::init() ok");
	return 1;
}

void SdlAudio::deinit()
{
	if (!init_flag)
		return;

	stop_cd();
	stop_wav();

	for (std::map<short, Mix_Chunk*>::iterator it = chunk_cache.begin(); it != chunk_cache.end(); ++it)
	{
		if (it->second)
			Mix_FreeChunk(it->second);
	}
	chunk_cache.clear();

	for (std::map<std::string, Mix_Chunk*>::iterator it = file_chunk_cache.begin(); it != file_chunk_cache.end(); ++it)
	{
		if (it->second)
			Mix_FreeChunk(it->second);
	}
	file_chunk_cache.clear();

	wav_res.deinit();

	Mix_CloseAudio();

	wav_init_flag = false;
	mid_init_flag = false;
	cd_init_flag = false;
	init_flag = false;
}

void SdlAudio::yield()
{
}

int SdlAudio::calc_mix_volume(const DsVolume &vol)
{
	if (vol.ds_vol <= -10000)
		return 0;

	float ratio = std::pow(10.0f, (float)vol.ds_vol / 2000.0f);
	int v = (int)(128.0f * ratio * ((float)wav_volume / 100.0f));
	if (v < 0) v = 0;
	if (v > 128) v = 128;
	return v;
}

void SdlAudio::apply_panning(int ch, const DsVolume &vol)
{
	if (ch < 0 || ch >= 32)
		return;

	Uint8 left = 255;
	Uint8 right = 255;

	if (vol.ds_pan < 0)
	{
		long pan = -vol.ds_pan;
		if (pan > 10000) pan = 10000;
		right = (Uint8)(255 - (pan * 255 / 10000));
	}
	else if (vol.ds_pan > 0)
	{
		long pan = vol.ds_pan;
		if (pan > 10000) pan = 10000;
		left = (Uint8)(255 - (pan * 255 / 10000));
	}

	Mix_SetPanning(ch, left, right);
}

int SdlAudio::play_wav(char *fileName, const DsVolume &vol)
{
	if (!init_flag || !wav_flag || !fileName || !fileName[0])
		return 0;

	if (misc.is_file_exist(fileName))
	{
		return play_long_wav(fileName, vol);
	}

	int idx = wav_res.get_index(fileName);
	if (idx <= 0)
		return 0;

	return play_wav((short)idx, vol);
}

int SdlAudio::play_wav(short resIdx, const DsVolume &vol)
{
	if (!init_flag || !wav_flag || resIdx <= 0)
		return 0;

	Mix_Chunk *chunk = NULL;
	std::map<short, Mix_Chunk*>::iterator it = chunk_cache.find(resIdx);
	if (it != chunk_cache.end())
	{
		chunk = it->second;
	}
	else
	{
		int size = 0;
		if (wav_res.get_file(resIdx, size) == NULL || size <= 0)
			return 0;

		char *data = (char *)malloc(size);
		if (!data)
			return 0;

		wav_res.set_user_buf(data, size);
		if (wav_res.get_data(resIdx) == NULL)
		{
			wav_res.reset_user_buf();
			free(data);
			return 0;
		}
		wav_res.reset_user_buf();

		SDL_RWops *rw = SDL_RWFromMem(data, size);
		if (rw)
		{
			chunk = Mix_LoadWAV_RW(rw, 1); // 1 = frees rw
		}
		free(data);

		if (chunk)
		{
			chunk_cache[resIdx] = chunk;
		}
	}

	if (!chunk)
		return 0;

	int ch = Mix_PlayChannel(-1, chunk, 0);
	if (ch >= 0)
	{
		Mix_Volume(ch, calc_mix_volume(vol));
		apply_panning(ch, vol);
		channel_is_loop[ch] = false;
		return ch + 1;
	}
	return 0;
}

int SdlAudio::play_resided_wav(char *buf, const DsVolume &vol)
{
	if (!init_flag || !wav_flag || !buf)
		return 0;

	uint32_t size = 0;
	if (memcmp(buf, "RIFF", 4) == 0)
	{
		size = (uint32_t)(unsigned char)buf[4] |
		       ((uint32_t)(unsigned char)buf[5] << 8) |
		       ((uint32_t)(unsigned char)buf[6] << 16) |
		       ((uint32_t)(unsigned char)buf[7] << 24);
		size += 8;
	}
	if (size < 44)
		return 0;

	SDL_RWops *rw = SDL_RWFromMem(buf, size);
	if (!rw)
		return 0;

	Mix_Chunk *chunk = Mix_LoadWAV_RW(rw, 1);
	if (!chunk)
		return 0;

	int ch = Mix_PlayChannel(-1, chunk, 0);
	if (ch >= 0)
	{
		Mix_Volume(ch, calc_mix_volume(vol));
		apply_panning(ch, vol);
		channel_is_loop[ch] = false;
		return ch + 1;
	}
	Mix_FreeChunk(chunk);
	return 0;
}

int SdlAudio::get_free_wav_ch()
{
	for (int i = 0; i < 16; i++)
	{
		if (!Mix_Playing(i))
			return i + 1;
	}
	return 1;
}

int SdlAudio::stop_wav(int ch)
{
	if (ch > 0 && ch <= 32)
	{
		Mix_HaltChannel(ch - 1);
		channel_is_loop[ch - 1] = false;
		return 1;
	}
	return 0;
}

int SdlAudio::is_wav_playing(int ch)
{
	if (ch > 0 && ch <= 32)
		return Mix_Playing(ch - 1) != 0;
	return 0;
}

int SdlAudio::play_long_wav(const char *fileName, const DsVolume &vol)
{
	if (!init_flag || !wav_flag || !fileName || !fileName[0])
		return 0;

	Mix_Chunk *chunk = NULL;
	std::string key(fileName);
	std::map<std::string, Mix_Chunk*>::iterator it = file_chunk_cache.find(key);
	if (it != file_chunk_cache.end())
	{
		chunk = it->second;
	}
	else
	{
		chunk = Mix_LoadWAV(fileName);
		if (chunk)
			file_chunk_cache[key] = chunk;
	}

	if (!chunk)
		return 0;

	int ch = Mix_PlayChannel(-1, chunk, 0);
	if (ch >= 0)
	{
		Mix_Volume(ch, calc_mix_volume(vol));
		apply_panning(ch, vol);
		channel_is_loop[ch] = false;
		return ch + 1;
	}
	return 0;
}

int SdlAudio::stop_long_wav(int ch)
{
	return stop_wav(ch);
}

int SdlAudio::is_long_wav_playing(int ch)
{
	return is_wav_playing(ch);
}

void SdlAudio::volume_long_wav(int ch, const DsVolume &vol)
{
	if (ch > 0 && ch <= 32)
	{
		Mix_Volume(ch - 1, calc_mix_volume(vol));
		apply_panning(ch - 1, vol);
	}
}

int SdlAudio::play_loop_wav(const char *fileName, int repeatOffset, const DsVolume &vol)
{
	(void)repeatOffset;
	if (!init_flag || !wav_flag || !fileName || !fileName[0])
		return 0;

	Mix_Chunk *chunk = NULL;
	std::string key(fileName);
	std::map<std::string, Mix_Chunk*>::iterator it = file_chunk_cache.find(key);
	if (it != file_chunk_cache.end())
	{
		chunk = it->second;
	}
	else
	{
		chunk = Mix_LoadWAV(fileName);
		if (chunk)
			file_chunk_cache[key] = chunk;
	}

	if (!chunk)
		return 0;

	int ch = Mix_PlayChannel(-1, chunk, -1); // loop infinitely
	if (ch >= 0)
	{
		Mix_Volume(ch, calc_mix_volume(vol));
		apply_panning(ch, vol);
		channel_is_loop[ch] = true;
		return ch + 1;
	}
	return 0;
}

void SdlAudio::stop_loop_wav(int ch)
{
	stop_wav(ch);
}

void SdlAudio::volume_loop_wav(int ch, const DsVolume &vol)
{
	volume_long_wav(ch, vol);
}

void SdlAudio::fade_out_loop_wav(int ch, int fadeRate)
{
	if (ch > 0 && ch <= 32)
	{
		int ms = fadeRate * 20;
		if (ms < 100) ms = 100;
		Mix_FadeOutChannel(ch - 1, ms);
	}
}

DsVolume SdlAudio::get_loop_wav_volume(int ch)
{
	(void)ch;
	return DsVolume(0, 0);
}

int SdlAudio::is_loop_wav_fading(int ch)
{
	if (ch > 0 && ch <= 32)
		return Mix_FadingChannel(ch - 1) == MIX_FADING_OUT;
	return 0;
}

int SdlAudio::play_mid(char *fileName)
{
	(void)fileName;
	return 0;
}

int SdlAudio::play_cd(int trackId, int retVolume)
{
	if (!init_flag || !cd_flag)
		return 0;

	// In 7KAA, trackId is 1-based (trackId=1 is WAR.WAV, etc.)
	int idx = trackId - 1;
	if (idx < 0 || idx >= (int)(sizeof(s_musicFiles) / sizeof(s_musicFiles[0])))
		return 0;

	const char *name = s_musicFiles[idx];
	char candidate[512];

	std::snprintf(candidate, sizeof(candidate), "MUSIC/%s", name);
	if (!misc.is_file_exist(candidate))
		std::snprintf(candidate, sizeof(candidate), "data/MUSIC/%s", name);
	if (!misc.is_file_exist(candidate))
		std::snprintf(candidate, sizeof(candidate), "%s/%s", DIR_MUSIC, name);

	if (!misc.is_file_exist(candidate))
	{
		bootlog("play_cd: track %s not found", name);
		return 0;
	}

	if (cur_music && cur_music_path == candidate)
	{
		if (Mix_PlayingMusic())
			return 1;
	}

	stop_cd();

	cur_music = Mix_LoadMUS(candidate);
	if (!cur_music)
	{
		bootlog("Mix_LoadMUS(%s) failed: %s", candidate, Mix_GetError());
		return 0;
	}

	cur_music_path = candidate;
	cd_volume = retVolume;
	int vol = (retVolume * 128) / 100;
	if (vol < 0) vol = 0;
	if (vol > 128) vol = 128;
	Mix_VolumeMusic(vol);
	Mix_PlayMusic(cur_music, -1); // loop music

	return 1;
}

void SdlAudio::stop_mid()
{
}

void SdlAudio::stop_wav()
{
	Mix_HaltChannel(-1);
}

void SdlAudio::stop_cd()
{
	Mix_HaltMusic();
	if (cur_music)
	{
		Mix_FreeMusic(cur_music);
		cur_music = NULL;
		cur_music_path.clear();
	}
}

int SdlAudio::is_mid_playing()
{
	return 0;
}

int SdlAudio::is_wav_playing()
{
	return Mix_Playing(-1) != 0;
}

int SdlAudio::is_cd_playing()
{
	return Mix_PlayingMusic() != 0;
}

void SdlAudio::set_wav_volume(int v)
{
	wav_volume = v;
	if (wav_volume < 0) wav_volume = 0;
	if (wav_volume > 100) wav_volume = 100;
}

void SdlAudio::set_cd_volume(int v)
{
	cd_volume = v;
	if (cd_volume < 0) cd_volume = 0;
	if (cd_volume > 100) cd_volume = 100;
	Mix_VolumeMusic((cd_volume * 128) / 100);
}
