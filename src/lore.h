#ifndef LORE_H
#define LORE_H
/* lore.js's gameplay (turn 316): the counters, the conversation's runtime and its chapters. */
#include <stdbool.h>
typedef struct {
    int techCount;    /* lore.techCount (the "undefined" tech; read by the final boss) */
    int techGoal;     /* lore.techGoal, set by lore_setTechGoal() */
    int chapter;      /* lore.chapter   */
    int sentence;     /* lore.sentence  */
    bool isSpeech;    /* lore.isSpeech: no speech synthesiser on a 3DS, so false (the 2000 ms fallback) */
    const char *talkingColor;   /* lore.talkingColor (level.null's graphic) */
} Lore;
extern Lore lore;
void lore_setTechGoal(void);
void lore_nextSentence(void);
void lore_unlockTesting(void);
void lore_text(const char *speaker, const char *color, const char *say);   /* lore.anand / miriam .text */
void lore_start(int chapter);                         /* level.null: the chapter's sentence 0 */
/* the conversation: chapters of sentences, spliceable as n-gon's arrays */
typedef void (*LoreSentence)(void);
#define LORE_CHAPTERS 7   /* lore.conversation.length (turn 317: was 5, from a broken extraction) */
#define LORE_MAX_SENTENCES 128
int  lore_chapterLength(int chapter);
void lore_splice(int chapter, int index, LoreSentence fn);   /* conversation[chapter].splice(index, 0, fn) */
/* what was said, for the renderer's in-game console */
typedef struct { char speaker[12]; const char *color; char text[200]; } LoreLine;
#define LORE_LOG_MAX 64
extern LoreLine loreLog[LORE_LOG_MAX]; extern int loreLogCount;
#endif
