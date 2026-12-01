/* SPDX-License-Identifier: GPL-3.0-only */
#include "calendar_sync.h"
#include "calendar_http.h"
#include "calendar_cache.h"
#include "calendar_vault.h"
#include <pthread.h>
#include <curl/curl.h>
#include <stdlib.h>
#include <string.h>

static pthread_t thread;
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
static int active;
static enum calendar_sync_result result;
static char base_url[512], credential[128], cache_path[480];

static void *worker(void *unused)
{
    (void)unused;
    char *body=NULL;
    int saved=calendar_vault_get(credential,sizeof credential);
    int status=saved==1 ? calendar_request(base_url,"/events",credential,0,&body) : 0;
    enum calendar_sync_result next=CAL_SYNC_ERROR;
    if(saved==0 || status==401 || status==403) next=CAL_SYNC_AUTH;
    else if(status==200 && body && !strncmp(body,"{\"events\":[",11) &&
            calendar_cache_write(cache_path,body)) next=CAL_SYNC_OK;
    free(body);
    pthread_mutex_lock(&mutex);
    result=next;
    pthread_mutex_unlock(&mutex);
    return NULL;
}

enum calendar_sync_result calendar_sync_poll(void)
{
    pthread_mutex_lock(&mutex);
    enum calendar_sync_result current=result;
    pthread_mutex_unlock(&mutex);
    if(active && current!=CAL_SYNC_BUSY) {
        pthread_join(thread,NULL);
        active=0;
        memset(credential,0,sizeof credential);
        curl_global_cleanup();
    }
    return current;
}

int calendar_sync_start(const char *base, const char *cache)
{
    calendar_sync_poll();
    if(active || !base || !cache ||
       strlen(base)>=sizeof base_url ||
       strlen(cache)>=sizeof cache_path) return 0;
    if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK) return 0;
    strcpy(base_url,base);
    memset(credential,0,sizeof credential);
    strcpy(cache_path,cache);
    result=CAL_SYNC_BUSY;
    if(pthread_create(&thread,NULL,worker,NULL)) {
        memset(credential,0,sizeof credential);
        curl_global_cleanup();
        result=CAL_SYNC_ERROR;
        return 0;
    }
    active=1;
    return 1;
}

void calendar_sync_stop(void)
{
    if(active) {
        pthread_join(thread,NULL);
        active=0;
        memset(credential,0,sizeof credential);
        curl_global_cleanup();
    }
}
