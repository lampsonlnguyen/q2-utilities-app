#ifndef CALENDAR_VAULT_H
#define CALENDAR_VAULT_H
/* 1 success, 0 no saved credential, -1 unavailable or refused. */
int calendar_vault_get(char *token, unsigned capacity);
int calendar_vault_put(const char *token);
int calendar_vault_delete(void);
#endif
