/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef WEATHER_PROXY_H
#define WEATHER_PROXY_H
void weather_browse_reply(int fd, const char *request);
void weather_browse_tick(void);
void weather_browse_stop(void);
#endif
