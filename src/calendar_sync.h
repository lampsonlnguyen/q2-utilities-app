#ifndef Q2_CALENDAR_SYNC_H
#define Q2_CALENDAR_SYNC_H
enum calendar_sync_result { CAL_SYNC_ERROR=-1, CAL_SYNC_IDLE=0, CAL_SYNC_BUSY=1, CAL_SYNC_OK=2, CAL_SYNC_AUTH=3 };
/* Single worker; start/poll/stop are called from the UI thread. */
int calendar_sync_start(const char *base, const char *token, const char *cache);
enum calendar_sync_result calendar_sync_poll(void);
void calendar_sync_stop(void);
#endif
