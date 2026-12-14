#ifndef STORAGE_H
#define STORAGE_H
/* localStorage (turn 220): a small persistent key-value store. In memory, loaded
 * from and saved to a file (storage_setPath; NULL keeps it in memory only). */
const char *storage_get(const char *key);              /* NULL if absent */
void storage_set(const char *key, const char *value);
void storage_setPath(const char *path);
void storage_clear(void);                              /* in memory only */
#endif
