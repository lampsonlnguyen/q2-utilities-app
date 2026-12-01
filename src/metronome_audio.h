#ifndef Q2_METRONOME_AUDIO_H
#define Q2_METRONOME_AUDIO_H
#include <stdint.h>
int metro_audio_open(const char *device, const char *volume);
int metro_audio_write(int16_t *samples, unsigned frames);
void metro_audio_close(void);
#endif
