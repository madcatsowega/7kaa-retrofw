#include <null_audio.h>
#include <GAMEDEF.h>

int NullAudio::init()
{
	/* Leave wav_init_flag false so SECtrl does not load A_WAVE1.RES
	   (1.1 MB) into RAM. Sound is stubbed anyway. */
	wav_flag = false;
	mid_flag = false;
	cd_flag = false;
	wav_init_flag = false;
	mid_init_flag = false;
	cd_init_flag = false;
	init_flag = true;
	return 1;
}

void NullAudio::deinit()
{
	init_flag = false;
	wav_init_flag = false;
}

DsVolume NullAudio::get_loop_wav_volume(int)
{
	return DsVolume(0, 0);
}
