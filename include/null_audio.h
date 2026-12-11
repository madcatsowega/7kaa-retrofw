#ifndef NULL_AUDIO_H
#define NULL_AUDIO_H

#include <audio_base.h>

class NullAudio : public AudioBase
{
	int wav_volume;

public:
	NullAudio() : wav_volume(80)
	{
		init_flag = false;
		mid_init_flag = false;
		wav_init_flag = false;
		cd_init_flag = false;
		mid_flag = false;
		wav_flag = false;
		cd_flag = false;
	}
	~NullAudio() { deinit(); }

	int init();
	void deinit();
	void yield() {}

	int play_mid(char *) { return 0; }

	int play_wav(char *, const DsVolume &) { return 0; }
	int play_wav(short, const DsVolume &) { return 0; }
	int play_resided_wav(char *, const DsVolume &) { return 0; }
	int get_free_wav_ch() { return 1; }
	int stop_wav(int) { return 1; }
	int is_wav_playing(int) { return 0; }

	int play_long_wav(const char *, const DsVolume &) { return 0; }
	int stop_long_wav(int) { return 1; }
	int is_long_wav_playing(int) { return 0; }
	void volume_long_wav(int, const DsVolume &) {}

	int play_loop_wav(const char *, int, const DsVolume &) { return 0; }
	void stop_loop_wav(int) {}
	void volume_loop_wav(int, const DsVolume &) {}
	void fade_out_loop_wav(int, int) {}
	DsVolume get_loop_wav_volume(int);
	int is_loop_wav_fading(int) { return 0; }

	int play_cd(int, int) { return 0; }

	void stop_mid() {}
	void stop_wav() {}
	void stop_cd() {}

	int is_mid_playing() { return 0; }
	int is_wav_playing() { return 0; }
	int is_cd_playing() { return 0; }

	void toggle_mid(bool v) { mid_flag = v; }
	void toggle_wav(bool v) { wav_flag = v; }
	void toggle_cd(bool v) { cd_flag = v; }

	void set_mid_volume(int) {}
	void set_wav_volume(int v) { wav_volume = v; }
	void set_cd_volume(int) {}

	int get_wav_volume() const { return wav_volume; }
};

typedef NullAudio Audio;

#endif
