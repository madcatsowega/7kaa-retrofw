#ifndef SDL_AUDIO_H
#define SDL_AUDIO_H

#include <audio_base.h>
#include <SDL_mixer.h>
#include <map>
#include <string>

class SdlAudio : public AudioBase
{
private:
	int wav_volume;
	int cd_volume;
	Mix_Music *cur_music;
	std::string cur_music_path;
	std::map<short, Mix_Chunk*> chunk_cache;
	std::map<std::string, Mix_Chunk*> file_chunk_cache;
	Mix_Chunk *channel_chunks[32];
	bool channel_is_loop[32];

public:
	SdlAudio();
	~SdlAudio();

	int  init();
	void deinit();
	void yield();

	int  play_mid(char *fileName);

	int  play_wav(char *fileName, const DsVolume &vol);
	int  play_wav(short resIdx, const DsVolume &vol);
	int  play_resided_wav(char *buf, const DsVolume &vol);
	int  get_free_wav_ch();
	int  stop_wav(int ch);
	int  is_wav_playing(int ch);

	int  play_long_wav(const char *fileName, const DsVolume &vol);
	int  stop_long_wav(int ch);
	int  is_long_wav_playing(int ch);
	void volume_long_wav(int ch, const DsVolume &vol);

	int  play_loop_wav(const char *fileName, int repeatOffset, const DsVolume &vol);
	void stop_loop_wav(int ch);
	void volume_loop_wav(int ch, const DsVolume &vol);
	void fade_out_loop_wav(int ch, int fadeRate);
	DsVolume get_loop_wav_volume(int ch);
	int  is_loop_wav_fading(int ch);

	int  play_cd(int trackId, int retVolume);

	void stop_mid();
	void stop_wav();
	void stop_cd();

	int  is_mid_playing();
	int  is_wav_playing();
	int  is_cd_playing();

	void toggle_mid(bool v) { mid_flag = v; }
	void toggle_wav(bool v) { wav_flag = v; }
	void toggle_cd(bool v)  { cd_flag = v; if (!cd_flag) stop_cd(); }

	void set_mid_volume(int) {}
	void set_wav_volume(int v);
	void set_cd_volume(int v);

	int  get_wav_volume() const { return wav_volume; }

private:
	int  calc_mix_volume(const DsVolume &vol);
	void apply_panning(int ch, const DsVolume &vol);
};

typedef SdlAudio Audio;

#endif
