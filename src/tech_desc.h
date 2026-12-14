/* tech_desc.h (turn 308): n-gon's live tech / gun descriptions (see tools/gen_tech_desc.py). */
#ifndef TECH_DESC_H
#define TECH_DESC_H
#include <stdio.h>
#include <string.h>
#include <math.h>
/* (included at the end of tech.c, where tech / b / m / simulation are all in scope) */
#define JS_TD_TECHS 544
#define JS_TD_GUNS 12
typedef struct { char *s; size_t n, k; } TDBuf;
void td_lit(TDBuf *o, const char *t);
void td_num(TDBuf *o, double v);              /* String(v): JavaScript's shortest round-trip form */
void td_fix(TDBuf *o, double v, int digits);  /* v.toFixed(digits) */
double js_round(double v);                    /* Math.round */
double JSFIXNUM(double v, int digits);
static void js_toFixedStr(double v, int digits, char *out, size_t n);        /* Number(v.toFixed(digits)): toFixed binding to one operand */
const char *td_harpoonName(void);
void td_couplingDescription(TDBuf *o, double couple);
void td_casimirDescription(TDBuf *o);
extern char math_initialSeed[32];
const char *td_nameString(int gun, const char *suffix);
#define TD_LIT(T) td_lit(o, (T))
#define TD_NUM(V) td_num(o, (double)(V))
#define TD_FIX(V, D) td_fix(o, (double)(V), (D))
extern const char *const TD_TEMPLATE[JS_TD_TECHS];
extern void (*const TD_TECH_FN[JS_TD_TECHS])(TDBuf *);
extern void (*const TD_GUN_FN[JS_TD_GUNS])(TDBuf *);
/* the description as the card shows it: the plain string, the template, or the live function; NULL when the C
 * has none yet (a hand-ported or UI-only one). Writes into buf. */
const char *td_selSpec(int id);
void td_selSetSelected(int id, int k);
void tech_selectInput(int id, int k, const char *label);                  /* a popup pick: the card's onchange (turn 481) */                                           /* "selected|option|option..." of a <select> card (103, 177, 227, 252, 345; turn 480) */
const char *tech_description(int techIndex, char *buf, size_t n);          /* plain text (td_strip of the markup) */
const char *tech_descriptionMarkup(int techIndex, char *buf, size_t n);    /* n-gon's HTML: strong / em / span kept (turn 474); the live function runs once here */
void td_strip(char *s);
const char *gun_description(int gun, char *buf, size_t n);
const char *gun_descriptionMarkup(int gun, char *buf, size_t n);
#endif
