#ifndef Q2_CALENDAR_CACHE_H
#define Q2_CALENDAR_CACHE_H
int calendar_cache_write(const char *path, const char *body);
/* Caller frees result. */
char *calendar_cache_read(const char *path);
#endif
