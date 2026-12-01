#ifndef CALENDAR_PAIR_H
#define CALENDAR_PAIR_H
/* Blocking operations: call only from a background worker. */
int calendar_pair_begin(const char *base,char *url,unsigned capacity);
int calendar_pair_status(const char *base);
int calendar_pair_disconnect(const char *base);
#endif
