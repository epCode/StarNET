/* Silent stand-ins for the sound functions of snd-sdl.c, used when the client
   is built on a system without SDL2 and SDL2_mixer. */
#include "angband.h"

#ifndef SOUND_SDL

errr init_sound_sdl(int argc, char **argv) { (void)argc; (void)argv; return(1); }
errr re_init_sound_sdl(void) { return(1); }
void close_audio_sdl(void) { }
void mixer_fadeall(void) { }
void ambient_handle_fading(void) { }
void update_jukebox_timepos(void) { }
bool sound_bell(void) { return(FALSE); }
bool sound_page(void) { return(FALSE); }
bool sound_warning(void) { return(FALSE); }
void do_cmd_options_sfx_sdl(void) { }
void do_cmd_options_mus_sdl(void) { }

#endif
