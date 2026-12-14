/* index.h: index.js's page code (index.c) */
#ifndef NGON_INDEX_H
#define NGON_INDEX_H
#include <stdbool.h>
#include <stddef.h>
typedef struct { bool isPointerLocked, isMouseInWindow, isFullscreen; } IndexMouse;   /* mouseMove's state, and document.fullscreenElement */
extern IndexMouse mouseMove;
void input_reset(void);
extern bool (*index_fullscreenToggle)(void);
void index_keydown(const char *code, double nowMs);
void index_keyup(const char *code);
void index_mousedown(int button);
void index_mouseup(int button);
void index_mouseenter(bool enter);
void index_wheel(double deltaY);
#define INDEX_KEY_ROWS 12
extern const char *const INDEX_KEY_IDS[INDEX_KEY_ROWS];
extern const char *inputFocus;
char *index_keyField(const char *id);
void index_cleanText(const char *text, char *out, size_t n);
void input_controlTextUpdate(void);
void input_setDefault(void);
void input_endKeySensing(void);
void input_clickCell(const char *id);
void input_toggleDetails(void);
void input_setKeys(const char *code);
#endif
