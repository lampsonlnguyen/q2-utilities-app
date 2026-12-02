/* SPDX-License-Identifier: MIT */
#include "art.h"

#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <fcntl.h>
#include "../build/weather_icons.inc"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define ART_PATH "/tmp/q2-utilities-app.art"


const char *weather_art_icon(int wmo) {
    if (wmo == 0) return "sunny";
    if (wmo == 1 || wmo == 2) return "partly";
    if (wmo == 3) return "overcast";
    if (wmo == 45 || wmo == 48) return "fog";
    if (wmo >= 51 && wmo <= 57) return "drizzle";
    if (wmo >= 61 && wmo <= 67) return "rain";
    if (wmo >= 71 && wmo <= 77) return "snow";
    if (wmo >= 80 && wmo <= 82) return "showers";
    if (wmo >= 85 && wmo <= 86) return "snowshowers";
    if (wmo >= 95 && wmo <= 99) return "thunder";
    return "cloudy";
}

/* The condition in words, as the rows show it (Open-Meteo's WMO codes). */
const char *weather_condition(int wmo) {
    if (wmo == 0) return "Clear";
    if (wmo == 1) return "Mostly clear";
    if (wmo == 2) return "Partly cloudy";
    if (wmo == 3) return "Overcast";
    if (wmo == 45 || wmo == 48) return "Fog";
    if (wmo >= 51 && wmo <= 57) return "Drizzle";
    if (wmo >= 61 && wmo <= 67) return "Rain";
    if (wmo >= 71 && wmo <= 77) return "Snow";
    if (wmo >= 80 && wmo <= 82) return "Showers";
    if (wmo >= 85 && wmo <= 86) return "Snow showers";
    if (wmo >= 95) return "Thunderstorms";
    return "Cloudy";
}

/* Same FNV-1a 32 hash as Q2 Pod patch/addon.c art_url:
 * key = FNV(uri + "\t" + context). */
unsigned weather_art_key(const char *uri, const char *context) {
    uint32_t hash = 2166136261u;
    for (const char *s = uri; *s; ++s) {
        hash ^= (unsigned char)*s;
        hash *= 16777619u;
    }
    hash ^= (unsigned char)'\t';
    hash *= 16777619u;
    for (const char *s = context; *s; ++s) {
        hash ^= (unsigned char)*s;
        hash *= 16777619u;
    }
    return hash;
}

/* Use the same copying and hashing path in integration tests, under a scratch root. */
static int art_path(char *out, size_t cap, const char *path) {
#ifdef HOST
    const char *root = getenv("WEATHER_ROOT");
    if (!root || !*root) return 0;
#else
    const char *root = "";
#endif
    int n = snprintf(out, cap, "%s%s", root, path);
    return n >= 0 && (size_t)n < cap;
}

/* Log failures on the SD card; never require the card to read icon bytes. */
static void art_note(const char *event, const char *detail, int error) {
    char path[512];
    if (!art_path(path, sizeof path, "/mnt/mmc/.utilities-app/weather/weather.log")) return;
    FILE *f = fopen(path, "a");
    if (!f) return;
    fprintf(f, "Art: %s %s (%d)\n", event, detail, error);
    fclose(f);
}

void weather_art_init(void) {
    char dir[512];
    if (!art_path(dir, sizeof dir, ART_PATH)) return;
    if (mkdir(dir, 0755) && errno != EEXIST)
        art_note("mkdir failed", dir, errno);
    else if (chmod(dir, 0755))
        art_note("directory chmod failed", dir, errno);
}

/* Publish the embedded JPEG atomically at the exact firmware FNV key.
 * Use a fresh key per condition and replace stale or incomplete files. */
void weather_art_row(const char *uri, const char *context, int wmo) {
    char target[512], temp[544], relative[160];
    const char *name = weather_art_icon(wmo);
    const struct embedded_icon *icon = NULL;
    for (size_t i = 0; i < sizeof embedded_icons / sizeof embedded_icons[0]; ++i)
        if (!strcmp(name, embedded_icons[i].name)) { icon = &embedded_icons[i]; break; }
    if (!icon) return;
    snprintf(relative, sizeof relative, ART_PATH "/%08x.jpg", weather_art_key(uri, context));
    if (!art_path(target, sizeof target, relative)) return;
    /* Validate cached bytes, not just file existence. */
    FILE *old = fopen(target, "rb");
    if (old) {
        unsigned char buffer[1024];
        size_t offset = 0, n;
        int same = 1;
        while ((n = fread(buffer, 1, sizeof buffer, old)) > 0) {
            if (n > icon->size - offset || memcmp(buffer, icon->bytes + offset, n)) {
                same = 0; break;
            }
            offset += n;
        }
        if (ferror(old)) same = 0;
        fclose(old);
        if (same && offset == icon->size) return;
    }
    snprintf(temp, sizeof temp, "%s.XXXXXX", target);
    int fd = mkstemp(temp);
    if (fd < 0) { art_note("create failed", relative, errno); return; }
    FILE *out = fdopen(fd, "wb");
    if (!out) { close(fd); unlink(temp); art_note("fdopen failed", relative, errno); return; }
    int ok = fwrite(icon->bytes, 1, icon->size, out) == icon->size;
    if (fflush(out)) ok = 0;
    if (fchmod(fd, 0644)) ok = 0;
    if (fclose(out)) ok = 0;
    if (!ok || rename(temp, target)) {
        art_note("publish failed", relative, errno);
        unlink(temp);
    } else {
        art_note("published", relative, 0);
    }
}

void weather_art_cleanup(void) {
    /* Q2 Pod unloads the covers when the level closes. The small /tmp files
     * are reused across opens and cleared on reboot. */
}
