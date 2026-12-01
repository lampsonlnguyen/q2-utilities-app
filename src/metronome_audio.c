/* SPDX-License-Identifier: GPL-3.0-only
 * Q2 ALSA handover conventions adapted from DiamondBond/q2-groovebox.
 */
#include <alsa/asoundlib.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "extra_tools.h"

static snd_pcm_t *pcm;
static int jack;
static int gain = 100;

static void dac_set(unsigned long request, int value)
{
    int fd = open("/dev/shanling_dac", O_RDWR | O_CLOEXEC);
    if (fd >= 0) {
        ioctl(fd, request, &value);
        close(fd);
    }
}

int metro_audio_open(const char *device, const char *volume)
{
    char usb[32], line[256];
    if (!device || !*device || pcm) return 0;
    if (!strcmp(device, "usb")) {
        FILE *f = fopen("/proc/asound/cards", "r");
        int card = -1;
        if (f) {
            while (fgets(line, sizeof line, f))
                if (strstr(line, ": USB-Audio - ") && sscanf(line, "%d", &card) == 1)
                    break;
            fclose(f);
        }
        if (card < 0) return 0;
        snprintf(usb, sizeof usb, "plughw:%d,0", card);
        device = usb;
    }
    jack = !strcmp(device, "plughw:0,0");
    gain = volume && *volume && *volume != 'h' ? atoi(volume) : 100;
    if (gain < 0) gain = 0;
    if (gain > 100) gain = 100;
    setenv("LIBASOUND_THREAD_SAFE", "0", 1);
    int err = -EBUSY;
    for (int i = 0; i < (jack ? 20 : 50); ++i) {
        err = snd_pcm_open(&pcm, device, SND_PCM_STREAM_PLAYBACK, 0);
        if (!err) break;
        pcm = NULL;
        usleep(100000);
    }
    if (err) return 0;
    for (int i = 0; i < (jack ? 1 : 50); ++i) {
        err = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE,
            SND_PCM_ACCESS_RW_INTERLEAVED, 2, 48000, 1, 24000);
        if (err != -EBUSY) break;
        usleep(100000);
    }
    if (err) {
        snd_pcm_close(pcm);
        pcm = NULL;
        return 0;
    }
    if (jack) {
        dac_set(0xc0044d1bu, 0);
        dac_set(0xc0044d1fu, 0);
    }
    return 1;
}

/* Called by the future audio worker, never the framebuffer thread.
 * Accepts interleaved stereo frames; handles short writes and underruns.
 */
int metro_audio_write(int16_t *samples, unsigned frames)
{
    if (!pcm) return 0;
    for (unsigned i = 0; i < frames * 2; ++i)
        samples[i] = (int16_t)((int)samples[i] * gain / 100);
    while (frames) {
        snd_pcm_sframes_t n = snd_pcm_writei(pcm, samples, frames);
        if (n < 0) {
            if (snd_pcm_recover(pcm, (int)n, 1) < 0) return 0;
            continue;
        }
        if (!n) return 0;
        frames -= (unsigned)n;
        samples += 2 * n;
    }
    return 1;
}

void metro_audio_close(void)
{
    if (!pcm) return;
    snd_pcm_drop(pcm);
    snd_pcm_close(pcm);
    pcm = NULL;
    if (jack) dac_set(0xc0044d1fu, 1);
}
