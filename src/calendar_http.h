#ifndef Q2_CALENDAR_HTTP_H
#define Q2_CALENDAR_HTTP_H
/* Call from worker thread; initialize libcurl globally before use. */
int calendar_request(const char *base, const char *endpoint, const char *token, int post, char **body);
#endif
