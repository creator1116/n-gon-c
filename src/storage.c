/* storage.c: localStorage for the C port (turn 220). n-gon keeps data across
 * sessions in the browser's localStorage (biohazard's genetic boss saves its
 * fittest genomes there). Lines of `key<TAB>value`; values have no newlines. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "storage.h"
#define ST_MAX 32
static struct { char key[64]; char *value; } st[ST_MAX];
static int stN = 0, stLoaded = 0;
static char stPath[512] = "ngon_localStorage.txt";
static int stUsePath = 1;
static void st_load(void) {
    if (stLoaded) return;
    stLoaded = 1;
    if (!stUsePath) return;
    FILE *f = fopen(stPath, "r");
    if (!f) return;
    static char line[65536];
    while (fgets(line, sizeof line, f) && stN < ST_MAX) {
        char *tab = strchr(line, '\t'); if (!tab) continue;
        *tab = 0; char *v = tab + 1; v[strcspn(v, "\n")] = 0;
        snprintf(st[stN].key, sizeof st[stN].key, "%.*s", (int)sizeof st[stN].key - 1, line);   /* (keys are short; explicit bound) */
        st[stN].value = malloc(strlen(v) + 1); strcpy(st[stN].value, v); stN++;
    }
    fclose(f);
}
static void st_save(void) {
    if (!stUsePath) return;
    FILE *f = fopen(stPath, "w");
    if (!f) return;
    for (int i = 0; i < stN; i++) fprintf(f, "%s\t%s\n", st[i].key, st[i].value);
    fclose(f);
}
const char *storage_get(const char *key) {
    st_load();
    for (int i = 0; i < stN; i++) if (!strcmp(st[i].key, key)) return st[i].value;
    return NULL;
}
void storage_set(const char *key, const char *value) {
    st_load();
    int i = 0; for (; i < stN; i++) if (!strcmp(st[i].key, key)) break;
    if (i == stN) { if (stN >= ST_MAX) return; snprintf(st[stN].key, sizeof st[stN].key, "%s", key); st[stN].value = NULL; stN++; }
    free(st[i].value); st[i].value = malloc(strlen(value) + 1); strcpy(st[i].value, value);
    st_save();
}
void storage_setPath(const char *path) {
    if (path) { snprintf(stPath, sizeof stPath, "%s", path); stUsePath = 1; } else stUsePath = 0;
    for (int i = 0; i < stN; i++) free(st[i].value);
    stN = 0; stLoaded = 0;
}
void storage_clear(void) { for (int i = 0; i < stN; i++) free(st[i].value); stN = 0; stLoaded = 1; }
