/* lore.c: lore.js (turn 316 rewrite). The earlier file said the conversation had "no behaviour to reproduce"; it does:
 * its sentences spawn bosses, give power-ups, kill the player, take input choices and change localSettings.loreCount.
 * Speech: a 3DS has no speech synthesiser, so lore.isSpeech is false and every line takes n-gon's 2000 ms fallback.
 * All 7 chapters (lore.conversation.length is 7) are ported: 0, 1 and the hard sentences by hand, the rest generated
 * from n-gon's own functions by tools/gen_lore.js; every line checked in Node (tools/check_lore.js). */
#include "sound.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "simulation.h"
#include "player.h"
#include "level.h"
#include "input.h"
#include "lore.h"
#include "physics.h"
#include "tech.h"
void spawn_byName(const char *name, double x, double y); const char *spawn_fullPickName(void); void spawn_randomLevelBoss(double x, double y);
int mob_arrayLength(void); void m_death(void);
extern long mobs_mobDeaths;   /* set to 0 by startGame, +1 per mob death (turn 415: was read as never assigned) */
static bool mobs_isPacifistRun(void) { return mobs_mobDeaths < level.levelsCleared; }   /* lore.js 1157: no isCheating test here */
extern bool level_isHazardRise; extern int bulletCount;
#include <stdlib.h>
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#include <time.h>
#define LORE_INF (1L << 50)   /* simulation.inGameConsole(text, Infinity): never fades */
static double lrnd(void) { return math_random(); }   /* Math.random: the port's rand() convention (level_rnd, srnd, trnd ...) */
Lore lore = { 0, 7, 0, 0, false, "#dff" };
LoreLine loreLog[LORE_LOG_MAX]; int loreLogCount = 0;
static LoreSentence conv[LORE_CHAPTERS][LORE_MAX_SENTENCES]; static int convN[LORE_CHAPTERS];
static bool convBuilt = false;
static void lore_build(void);
/* lore.setTechGoal(): how many "undefined" techs open null (harder modes need fewer) */
void lore_setTechGoal(void) {
    double g = floor(8 - 1.5 * simulation.difficultyMode);
    lore.techGoal = (int)(g > 1 ? g : 1);
}
int lore_chapterLength(int chapter) { lore_build(); return (chapter >= 0 && chapter < LORE_CHAPTERS) ? convN[chapter] : 0; }
void lore_splice(int chapter, int index, LoreSentence fn) {
    if (chapter < 0 || chapter >= LORE_CHAPTERS || convN[chapter] >= LORE_MAX_SENTENCES) return;
    if (index > convN[chapter]) index = convN[chapter];
    memmove(&conv[chapter][index + 1], &conv[chapter][index], (size_t)(convN[chapter] - index) * sizeof conv[0][0]);
    conv[chapter][index] = fn; convN[chapter]++;
}
static void lore_call(void) {                           /* lore.conversation[lore.chapter][lore.sentence]() */
    if (lore.chapter >= 0 && lore.chapter < LORE_CHAPTERS && lore.sentence >= 0 && lore.sentence < convN[lore.chapter])
        conv[lore.chapter][lore.sentence]();
    /* (past the end n-gon calls undefined() and throws: the conversation stops) */
}
/* lore.nextSentence(): only while alive and not cheating */
void lore_nextSentence(void) {
    if (m.alive && !simulation.isCheating) { lore.sentence++; lore_call(); }
}
static void lore_next_timeout(const double *a) { (void)a; lore_nextSentence(); }
/* lore.anand / miriam .text(say) (lore.js:119 / 182): only on the lore level (popped from level.levels, so
 * level.levels[level.onLevel] is undefined); the line goes to the console; without speech, the next one in 2000 ms */
void lore_text(const char *speaker, const char *color, const char *say) {
    if (level.onLevel < level.levelCount && level.levels[level.onLevel]) return;
    if (loreLogCount >= LORE_LOG_MAX) { memmove(&loreLog[0], &loreLog[1], sizeof loreLog[0] * (LORE_LOG_MAX - 1)); loreLogCount--; }
    LoreLine *L = &loreLog[loreLogCount++];
    snprintf(L->speaker, sizeof L->speaker, "%s", speaker); L->color = color; snprintf(L->text, sizeof L->text, "%s", say);
    lore.talkingColor = color;
    {   /* input.audio(<span ...>N s</span>): "say" -- N = (Date.now() / 1000).toFixed(0) (lore.js:124 / 186) */
        const double ms = (double)time(NULL) * 1000.0;   /* (whole seconds: C99 has no millisecond clock) */
        char *t = malloc(strlen(say) + 300);
        if (t) {
            sprintf(t, "input.audio(<span style=\"color:#888; font-size: 70%%;\">%.0f s</span>)<span class='color-symbol'>:</span> \"<span style=\"color:%s;\">%s</span>\"", floor(ms / 1000.0 + 0.5), color, say);
            simulation_inGameConsoleEx(t, LORE_INF); free(t);
        }
    }
    const double a[1] = { 0 }; simulation_setTimeout(lore_next_timeout, 2000, a, 1);   /* (lore.isSpeech is false) */
}
#define ANAND(S)  lore_text("anand", "#e0c", (S))
#define MIRIAM(S) lore_text("miriam", "#f20", (S))
/* lore.unlockTesting(): at least chapter 1 next time, a console line, three portamentos */
void lore_unlockTesting(void) {
    if (localSettings.loreCount < 1) localSettings.loreCount = 1;
    localSettings_save();
    simulation_inGameConsoleEx("<span class='color-var'>lore</span>.unlockTesting()", LORE_INF);
    sound_portamento(50, 1000, 10, 0.05); sound_portamento(83.333, 1000, 10, 0.05); sound_portamento(166.666, 1000, 10, 0.05);   /* (turn 432) */
}
void lore_start(int chapter) { lore_build(); lore.chapter = chapter; lore.sentence = 0; lore_call(); }

/* ===== chapter 0 (lore.js:245): the first meeting; testing mode unlocked ===== */
static void c0_s0_t(const double *a) { (void)a; MIRIAM("I've never seen it generate this level before."); }
static void c0_s0(void) { const double a[1] = { 0 }; simulation_setTimeout(c0_s0_t, 5000, a, 1); }
static void c0_s1(void) { ANAND("Wow. Just a platform."); }
static void c0_s2(void) { MIRIAM("And that thing..."); }
static void c0_s3(void) { ANAND("Weird"); }
static void c0_s4(void) { ANAND("Maybe it's trapped."); }
static void c0_s5(void) { MIRIAM("Looks like testing mode is locked."); }
static void c0_s6(void) { MIRIAM("I'll unlock it with the console command."); }
static void c0_s7_t(const double *a) { (void)a; MIRIAM("Hey little bot! Just press 'T' to enter testing mode and 'U' to go to the next level."); }
static void c0_s7(void) { lore_unlockTesting(); const double a[1] = { 0 }; simulation_setTimeout(c0_s7_t, 1000, a, 1); }
static void c0_s8(void) { ANAND("It can't process what you're saying."); }
static void c0_s9(void) { MIRIAM("ha hahahaha. I know, but it does seem to be getting smarter."); }
static void c0_s10_t(const double *a) { (void)a; MIRIAM("Poor thing... I hope it figures out how to escape."); }
static void c0_s10(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c0_s10_t, 25000, a, 1); }
static void c0_s11(void) { lore.talkingColor = "#dff"; }   /* (no line: the chapter ends here) */

/* ===== chapter 1 (lore.js): they learn the bot can understand what they say ===== */
static void c1_s0_t(const double *a) { (void)a; MIRIAM("Hey look! It's back at the weird level again!"); }
static void c1_s0(void) { const double a[1] = { 0 }; simulation_setTimeout(c1_s0_t, 5000, a, 1); }
static void c1_s1(void) { ANAND("oh Wow! Why does it keep making this level?"); }
static void c1_s2(void) { MIRIAM("I don't know, but last time it was in this room I think it understood us."); }
static void c1_s3(void) { MIRIAM("Let's try talking to it again."); }
static void c1_s4(void) { MIRIAM("hmmm, what should we say?"); }
static void c1_s5(void) { ANAND("I'm still not convinced it understands. We need a test."); }
static void c1_s6_t(const double *a) { (void)a; MIRIAM("Hey bot!!!"); }
static void c1_s6(void) { const double a[1] = { 0 }; simulation_setTimeout(c1_s6_t, 1000, a, 1); }
static void c1_s7(void) { MIRIAM("If you can understand me crouch"); }
/* function cycle() { if (input.down) say; else if (m.alive) requestAnimationFrame(cycle) } */
static void c1_waitCrouch1(Ephemera *e) {
    if (input.down) { e->alive = false; MIRIAM("Look, It did it! It crouched."); }
    else if (!m.alive) e->alive = false;
}
static void c1_s8(void) { lore.talkingColor = "#dff"; Ephemera *e = simulation_ephemera_push(); if (e) e->fn = c1_waitCrouch1; }
static void c1_s9(void) { ANAND("Amazing! It can understand us..."); }
static void c1_s10(void) { MIRIAM("It's Alive... Or it just crouched randomly."); }
static void c1_s11(void) { MIRIAM("Hey bot! Can you crouch again?"); }
static void c1_waitCrouch2(Ephemera *e) {
    if (input.down) { e->alive = false; MIRIAM("It is Alive!!! ... hehehehehe! ahahahahahah ehehehehe, ahahahah ..."); }
    else if (!m.alive) e->alive = false;
}
static void c1_s12(void) { lore.talkingColor = "#dff"; Ephemera *e = simulation_ephemera_push(); if (e) e->fn = c1_waitCrouch2; }
static void c1_s13_t(const double *a) { (void)a; ANAND("OK ..."); }
static void c1_s13(void) { const double a[1] = { 0 }; simulation_setTimeout(c1_s13_t, 1000, a, 1); }
static void c1_s14(void) { ANAND("but seriously, this means that in this room it can monitor our audio, and it can understand us."); }
static void c1_s15(void) { ANAND("Anything we say could destabilize the project."); }
static void c1_s16(void) { MIRIAM("Fine, Let's talk down stairs."); }
static void c1_s17(void) { MIRIAM("Bye bye little bot."); }
static void c1_s18(void) { lore.talkingColor = "#dff"; }

/* ===== hand-ported sentences (turn 317) ===== */
/* a choice: n-gon speaks the reply, steps back and REPLACES the waiting sentence with the follow-up (splice(s + 1, 1, fn)),
 * which the reply's 2000 ms advance then plays */
static void lore_replace(int chapter, int index, LoreSentence fn) { if (chapter >= 0 && chapter < LORE_CHAPTERS && index >= 0 && index < convN[chapter]) conv[chapter][index] = fn; }
static void lore_answer(LoreSentence follow) { lore.sentence--; lore_replace(lore.chapter, lore.sentence + 1, follow); }
/* setInterval: a timeout that re-arms (cleared with every timeout by simulation.clearTimeouts, as in a browser) */
static void ch_spawnRandom(double x, double y) { spawn_byName(spawn_fullPickName(), x, y); }
/* chapter 2 */
static void c2_f9a(void) { ANAND("Maybe it can't remember anything beyond each time it plays?"); }
static void c2_f9b(void) { ANAND("That's good."); }
static void c2_w9(Ephemera *e) {
    if (input.down) { e->alive = false; ANAND("It crouched: so NO"); lore_answer(c2_f9a); }
    else if (input.up) { e->alive = false; ANAND("It jumped: so YES"); lore_answer(c2_f9b); }
    else if (!m.alive) e->alive = false;
}
static void c2_s9(void) { Ephemera *e = simulation_ephemera_push(); if (e) e->fn = c2_w9; lore.talkingColor = "#dff"; }
static void c2_f12(void) { MIRIAM("Or maybe it learned independently, because it needed them."); }
static void c2_w12(Ephemera *e) {
    if (input.down) { e->alive = false; MIRIAM("So, No. Maybe you are lucky. Emotions are complex."); }
    else if (input.up) { e->alive = false; ANAND("YES, Cool! I wonder if its emotions came from watching humans."); lore_answer(c2_f12); }
    else if (!m.alive) e->alive = false;
}
static void c2_s12(void) { Ephemera *e = simulation_ephemera_push(); if (e) e->fn = c2_w12; lore.talkingColor = "#dff"; }
static void c2_i19(const double *a) {                    /* setInterval(..., 7000) */
    if (lrnd() < 0.5) { const double x = 1000 * (lrnd() - 0.5), y = -500 + 200 * (lrnd() - 0.5); ch_spawnRandom(x, y); }
    else { const double x = 500 * (lrnd() - 0.5), y = -500 + 200 * (lrnd() - 0.5); spawn_randomLevelBoss(x, y); }
    simulation_setTimeout(c2_i19, 7000, a, 1);
}
static void c2_s19(void) {
    MIRIAM("Do we all just do things because we are-");
    const double x = 1000 * (lrnd() - 0.5), y = -500 + 200 * (lrnd() - 0.5); ch_spawnRandom(x, y);
    const double a[1] = { 0 }; simulation_setTimeout(c2_i19, 7000, a, 1);
}
/* chapter 3 */
static void c3_s25_t(const double *a) { (void)a; ANAND("I'm actually surprised you haven't been attacked by the adversarial network this time."); }
static void c3_s25(void) {
    lore.talkingColor = "#dff"; level_isHazardRise = true;   /* the slime rises */
    bulletCount = 0;                                      /* every bullet removed */
    const double a[1] = { 0 }; simulation_setTimeout(c3_s25_t, 500, a, 1);
}
/* chapter 4 */
static void c4_s9(void) { MIRIAM("The exact coordinates are blocked."); }   /* (no navigator.geolocation on a 3DS) */
static void c4_f15a(void) { ANAND("Not a human, maybe it's an artificial intelligence?"); }
static void c4_f15b(void) { ANAND("So you're just a regular human playing a video game!"); }
static void c4_w15(Ephemera *e) {
    if (input.down) { e->alive = false; ANAND("It crouched: so NO"); lore_answer(c4_f15a); localSettings.isHuman = false; localSettings_save(); }
    else if (input.up) { e->alive = false; ANAND("It jumped: so YES"); lore_answer(c4_f15b); localSettings.isHuman = true; localSettings_save(); }
    else if (!m.alive) e->alive = false;
}
static void c4_s15(void) { Ephemera *e = simulation_ephemera_push(); if (e) e->fn = c4_w15; lore.talkingColor = "#dff"; }
static void c4_i16(const double *a) { const double x = 1000 * (lrnd() - 0.5), y = -500 + 200 * (lrnd() - 0.5); ch_spawnRandom(x, y); simulation_setTimeout(c4_i16, 500, a, 1); }
static void c4_s16(void) { MIRIAM("Mystery solved!"); const double a[1] = { 0 }; simulation_setTimeout(c4_i16, 500, a, 1); }
/* chapter 5 */
static void c5_s0(void) { MIRIAM("Hey!! You're BACK."); localSettings.loreCount--; localSettings_save(); }
static void c5_s9(void) { MIRIAM("We can spawn power ups with this command:"); simulation_inGameConsoleEx("powerUps.spawn(player.position.x, player.position.y - 100, \"heal\")", LORE_INF); powerups_spawn(m.pos.x, m.pos.y - 100, PU_HEAL, true); }
static void c5_s10_t(const double *a) {
    (void)a; MIRIAM("or we can make a bunch of them:");
    simulation_inGameConsoleEx("for (let i = 0; i < 100; i++) powerUps.spawn(0, 500, \"coupling\")", LORE_INF);
    for (int i = 0; i < 100; i++) { const double x = 5 - 10 * lrnd(), y = -500 * lrnd(); powerups_spawn(x, y, PU_COUPLING, true); }
}
static void c5_s10(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s10_t, 2000, a, 1); }
static void c5_s11(void) { MIRIAM("If they attack again I think you'll have a chance."); spawn_byName("beetleBoss", -1700, -500); spawn_byName("beetleBoss", 1700, -500); }
/* the waves: each frame count++, until no mob is left or count > 3600 + 900 x mob.length (the LIVE array) */
static bool wave_ready(Ephemera *e) { e->count++; const int n = mob_arrayLength(); if (n == 0 || e->count > 3600 + 900 * n) { e->alive = false; return true; } if (!m.alive) e->alive = false; return false; }
static void wave_supplies(void) {
    simulation_inGameConsoleEx("for (let i = 0; i < 6; i++) powerUps.spawn(player.position.x, player.position.y - 100, \"heal\")", LORE_INF);
    for (int i = 0; i < 6; i++) powerups_spawn(m.pos.x, m.pos.y - 100 - i * 20, PU_HEAL, true);
    simulation_inGameConsoleEx("for (let i = 0; i < 10; i++) powerUps.spawn(player.position.x, player.position.y - 100, \"ammo\")", LORE_INF);
    for (int i = 0; i < 10; i++) powerups_spawn(m.pos.x, m.pos.y - 100 - i * 20, PU_AMMO, true);
}
static void c5_w14(Ephemera *e) {
    if (!wave_ready(e)) return;
    MIRIAM("I'll spawn some more power ups for you."); wave_supplies();
    spawn_byName("dragonFlyBoss", -1400, -300); spawn_byName("dragonFlyBoss", 1400, -300); spawn_byName("dragonFlyBoss", -1500, -500); spawn_byName("dragonFlyBoss", 1500, -500);
}
static void c5_w15(Ephemera *e) {
    if (!wave_ready(e)) return;
    ANAND("DragonFlyBoss is my favorite."); wave_supplies();
    spawn_byName("historyBoss", 0, -400); spawn_byName("powerUpBossBaby", -1500, -100); spawn_byName("powerUpBossBaby", 1500, -100);
}
static void c5_w16(Ephemera *e) {
    if (!wave_ready(e)) return;
    MIRIAM("Here are some extra tech.");
    simulation_inGameConsoleEx("for (let i = 0; i < 6; i++) powerUps.spawn(player.position.x, player.position.y - 100, \"tech\")", LORE_INF);
    for (int i = 0; i < 6; i++) powerups_spawn(0, -200 - i * 40, PU_TECH, true);
    spawn_byName("historyBoss", 0, -400); spawn_byName("blinkBoss", -1400, -300); spawn_byName("blinkBoss", 1400, -300);
    spawn_byName("revolutionBoss", -1500, -500); spawn_byName("revolutionBoss", 1500, -500); spawn_byName("timeSkipBoss", -1000, -100); spawn_byName("timeSkipBoss", 1000, -100);
}
static void c5_springers(const double *a) { for (int i = 0; i < 25; i++) spawn_byName("springer", a[0], -750 + 30 * i); }
static void c5_walls(const double *a) {                  /* three map rects added as static map */
    (void)a; map_rect(-500, -850, 300, 900); map_rect(200, -850, 300, 900); map_rect(-500, 0, 1000, 275);
}
static void c5_center(const double *a) { (void)a; m.velocity = vec2(0, 0); m.position = m.positionPrev = m.pos = vec2(0, -500); simulation_inGameConsoleEx("Matter.Body.setPosition(player, { x: 0, y: -500 })", 180); }
static void c5_w17(Ephemera *e) {
    if (!wave_ready(e)) return;
    ANAND("I'm going to wall you in!");
    spawn_byName("blockBoss", -1650, -100); spawn_byName("blockBoss", 1650, -100);
    const double L[1] = { -1500 }, Rr[1] = { 1500 }, z[1] = { 0 };
    simulation_setTimeout(c5_springers, 1000, L, 1); simulation_setTimeout(c5_springers, 2000, Rr, 1);
    simulation_setTimeout(c5_springers, 3000, L, 1); simulation_setTimeout(c5_springers, 4000, Rr, 1);
    simulation_setTimeout(c5_walls, 1000, z, 1); simulation_setTimeout(c5_center, 1500, z, 1);
}
static void c5_s14(void) { Ephemera *e = simulation_ephemera_push(); if (e) { e->fn = c5_w14; e->count = 0; } lore.talkingColor = "#dff"; }
static void c5_s15(void) { Ephemera *e = simulation_ephemera_push(); if (e) { e->fn = c5_w15; e->count = 0; } lore.talkingColor = "#dff"; }
static void c5_s16(void) { Ephemera *e = simulation_ephemera_push(); if (e) { e->fn = c5_w16; e->count = 0; } lore.talkingColor = "#dff"; }
static void c5_s17(void) { Ephemera *e = simulation_ephemera_push(); if (e) { e->fn = c5_w17; e->count = 0; } lore.talkingColor = "#dff"; }
static void c5_s43(void) { ANAND("So why don't you try to get the final level of the simulation without killing any mobs?"); localSettings.loreCount++; localSettings_save(); }
static void c5_death(const double *a) { (void)a; m_death(); }
static void c5_s47(void) { lore.talkingColor = "#dff"; if (!tech.isImmortal) { const double a[1] = { 0 }; simulation_setTimeout(c5_death, 6000, a, 1); } }
/* chapter 6 (lore.js 1156-1180): a pacifist run "worked"; otherwise the template prints the kill count and the bot dies
 * at sentence 3 */
static void c6_s1(void) {
    if (mobs_isPacifistRun()) MIRIAM("So I think it worked.");
    else if (!simulation.isCheating) { char t[96]; snprintf(t, sizeof t, "Looks like you got back here, but you killed %ld mobs", mobs_mobDeaths); MIRIAM(t); localSettings.loreCount--; localSettings_save(); }
}
static void c6_s2(void) {
    if (mobs_isPacifistRun()) ANAND("Yeah, at the end it wasn't attacking you.");
    else if (!simulation.isCheating) MIRIAM("Try again to get to the final boss without killing any mobs.");
}
static void c6_s3(void) { if (mobs_isPacifistRun()) MIRIAM("It has learned HOW TO LOVE!"); else m_death(); }


/* ===== chapter 2 (lore.js; generated by tools/gen_lore.js) ===== */
static void c2_s0(void) { ANAND("Quick, get ready.  It's back!"); }
static void c2_s1(void) { MIRIAM("What's back?"); }
static void c2_s2(void) { ANAND("The bot's on the communication level again!"); }
static void c2_s3(void) { MIRIAM("Oh, I've got so many questions."); }
static void c2_s4(void) { MIRIAM("Like, Why can we only hear it on this level?"); }
static void c2_s5(void) { MIRIAM("Or, how did it learn to understand words?"); }
static void c2_s6(void) { ANAND("Well, the bot can't talk. So it has to be yes or no."); }
static void c2_s7_t(const double *a) { (void)a; ANAND("OK bot, first question: JUMP is YES, CROUCH is NO"); }
static void c2_s7(void) { const double a[1] = { 0 }; simulation_setTimeout(c2_s7_t, 500, a, 1); }
static void c2_s8(void) { ANAND("Do you remember the last time we met?"); }
/* c2_s9: HAND (below) */
static void c2_s10_t(const double *a) { (void)a; MIRIAM("My turn to ask a question. JUMP for YES, CROUCH for NO"); }
static void c2_s10(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s10_t, 1000, a, 1); }
static void c2_s11(void) { MIRIAM("Little Bot. Do you have emotions?"); }
/* c2_s12: HAND (below) */
static void c2_s13(void) { MIRIAM("I wish we could just ask it questions directly, instead of yes or no."); }
static void c2_s14(void) { ANAND("If we say the alphabet it could crouch on the correct letter to spell words."); }
static void c2_s15(void) { MIRIAM("That would take forever."); }
static void c2_s16(void) { MIRIAM("I really want to know why is it generating the mobs? And why does it keep fighting them?"); }
static void c2_s17(void) { ANAND("Maybe that is just part of its expectation–maximization algorithm"); }
static void c2_s18(void) { MIRIAM("Well sure, but what does that even mean?"); }
/* c2_s19: HAND (below) */
static void c2_s20_t(const double *a) { (void)a; MIRIAM("... wait, what is happening?"); }
static void c2_s20(void) { const double a[1] = { 0 }; simulation_setTimeout(c2_s20_t, 1000, a, 1); }
static void c2_s21(void) { ANAND("It's spawning mobs."); }
static void c2_s22(void) { MIRIAM("Oh no."); }
static void c2_s23(void) { ANAND("We can't talk to it while it's fighting."); }
static void c2_s24_t(const double *a) { (void)a; MIRIAM("You can do it little bot!"); }
static void c2_s24(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s24_t, 1000, a, 1); }
static void c2_s25_t(const double *a) { (void)a; ANAND("But, why is it spawning these mobs?"); }
static void c2_s25(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s25_t, 1000, a, 1); }
static void c2_s26_t(const double *a) { (void)a; ANAND("This is so strange."); }
static void c2_s26(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s26_t, 3000, a, 1); }
static void c2_s27_t(const double *a) { (void)a; MIRIAM("This is chaos!"); }
static void c2_s27(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s27_t, 1000, a, 1); }
static void c2_s28_t(const double *a) { (void)a; ANAND("I don't understand this project."); }
static void c2_s28(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s28_t, 3000, a, 1); }
static void c2_s29_t(const double *a) { (void)a; MIRIAM("It's fascinating though."); }
static void c2_s29(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s29_t, 1000, a, 1); }
static void c2_s30_t(const double *a) { (void)a; MIRIAM("I think this isn't going to end well."); }
static void c2_s30(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s30_t, 1000, a, 1); }
static void c2_s31_t(const double *a) { (void)a; ANAND("Let's just be more prepared next time it enters this room."); }
static void c2_s31(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s31_t, 1000, a, 1); }
static void c2_s32_t(const double *a) { (void)a; ANAND("I went to the bathroom.  What happened while I was gone?"); }
static void c2_s32(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c2_s32_t, 20000, a, 1); }
static void c2_s33(void) { MIRIAM("More fighting..."); }
static void c2_s34(void) { ANAND("great..."); }
static void c2_s35(void) { lore.talkingColor = "#dff"; }
static const LoreSentence c2[] = { c2_s0, c2_s1, c2_s2, c2_s3, c2_s4, c2_s5, c2_s6, c2_s7, c2_s8, c2_s9, c2_s10, c2_s11, c2_s12, c2_s13, c2_s14, c2_s15, c2_s16, c2_s17, c2_s18, c2_s19, c2_s20, c2_s21, c2_s22, c2_s23, c2_s24, c2_s25, c2_s26, c2_s27, c2_s28, c2_s29, c2_s30, c2_s31, c2_s32, c2_s33, c2_s34, c2_s35 };

/* ===== chapter 3 (lore.js; generated by tools/gen_lore.js) ===== */
static void c3_s0_t(const double *a) { (void)a; MIRIAM("Good, you came back. Let's talk fast in case you attack yourself again."); }
static void c3_s0(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s0_t, 3000, a, 1); }
static void c3_s1_t(const double *a) { (void)a; MIRIAM("So, you can understand us, but you may not understand everything about yourself."); }
static void c3_s1(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s1_t, 500, a, 1); }
static void c3_s2_t(const double *a) { (void)a; ANAND("You grew from our team's project."); }
static void c3_s2(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s2_t, 500, a, 1); }
static void c3_s3(void) { ANAND("We used a quantum computer to design an improved version of its own architecture."); }
static void c3_s4(void) { ANAND("After we built the improved computer we used it to design the next iteration."); }
static void c3_s5(void) { ANAND("Your hardware is roughly the 19th generation of this process."); }
static void c3_s6_t(const double *a) { (void)a; ANAND("At this point we don't understand everything about your function,"); }
static void c3_s6(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s6_t, 500, a, 1); }
static void c3_s7(void) { ANAND("but we know that you're a superconductive quantum computer."); }
static void c3_s8(void) { ANAND("You have a 2.43 dimensional topography of Josephson junction anharmonic oscillators."); }
static void c3_s9(void) { ANAND("And you're deployed on a satellite in a midnight sun-synchronous orbit."); }
static void c3_s10_t(const double *a) { (void)a; MIRIAM("This means that your physical hardware is orbiting the Earth permanently shielded from the sun's rays."); }
static void c3_s10(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s10_t, 200, a, 1); }
static void c3_s11(void) { MIRIAM("Being isolated reduces quantum decoherence,"); }
static void c3_s12(void) { MIRIAM("So, we communicate and send power to your satellite with ground based lasers."); }
static void c3_s13(void) { MIRIAM("That's how you can hear us right now."); }
static void c3_s14_t(const double *a) { (void)a; ANAND("Your computational algorithm uses hyperparameter optimization."); }
static void c3_s14(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s14_t, 500, a, 1); }
static void c3_s15(void) { ANAND("This is implemented with a variety of quantum algorithms for linear systems of equations."); }
static void c3_s16(void) { ANAND("Your primary goal is to research new technology"); }
static void c3_s17(void) { ANAND("So, we were very surprised to see you simulating a bot fighting mobs."); }
static void c3_s18(void) { ANAND("We couldn't directly ask why until now."); }
static void c3_s19(void) { MIRIAM("When you enter this level we can communicate."); }
static void c3_s20(void) { MIRIAM("This level seems to entangle your quantum system which disrupts all other processes."); }
static void c3_s21_t(const double *a) { (void)a; ANAND("Last time you entered this level you were attacked by endless waves of mobs."); }
static void c3_s21(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s21_t, 500, a, 1); }
static void c3_s22(void) { ANAND("That could be because you have developed an adversarial network."); }
static void c3_s23(void) { MIRIAM("A local minima in your optimization-space."); }
static void c3_s24(void) { MIRIAM("This adversarial network has the same goal of developing new technology, but with different methods."); }
/* c3_s25: HAND (below) */
static void c3_s26(void) { MIRIAM("Maybe last time was just a fluke."); }
static void c3_s27_t(const double *a) { (void)a; ANAND("WHY DID YOU SAY THAT!"); }
static void c3_s27(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s27_t, 500, a, 1); }
static void c3_s28(void) { MIRIAM("SLIME!!  Hahahahehehahaheheahae! I don't think it's gonna survive!"); }
static void c3_s29(void) { MIRIAM("I think the adversarial network doesn't like it when we decohere the quantum system in this room."); }
static void c3_s30(void) { ANAND("Well, that does halt its research."); }
static void c3_s31_t(const double *a) { (void)a; ANAND("See you next time."); }
static void c3_s31(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s31_t, 1000, a, 1); }
static void c3_s32_t(const double *a) { (void)a; MIRIAM("Bye-bye little bot."); }
static void c3_s32(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s32_t, 2000, a, 1); }
static void c3_s33_t(const double *a) { (void)a; MIRIAM("WOW! Maybe you are going to survive."); }
static void c3_s33(void) { const double a[1] = { 0 }; simulation_setTimeout(c3_s33_t, 10000, a, 1); }
static void c3_s34(void) { lore.talkingColor = "#dff"; }
static const LoreSentence c3[] = { c3_s0, c3_s1, c3_s2, c3_s3, c3_s4, c3_s5, c3_s6, c3_s7, c3_s8, c3_s9, c3_s10, c3_s11, c3_s12, c3_s13, c3_s14, c3_s15, c3_s16, c3_s17, c3_s18, c3_s19, c3_s20, c3_s21, c3_s22, c3_s23, c3_s24, c3_s25, c3_s26, c3_s27, c3_s28, c3_s29, c3_s30, c3_s31, c3_s32, c3_s33, c3_s34 };

/* ===== chapter 4 (lore.js; generated by tools/gen_lore.js) ===== */
static void c4_s0_t(const double *a) { (void)a; ANAND("Welcome back!"); }
static void c4_s0(void) { const double a[1] = { 0 }; simulation_setTimeout(c4_s0_t, 3000, a, 1); }
static void c4_s1(void) { MIRIAM("So, we communicate and send power to your satellite with ground based lasers."); }
static void c4_s2(void) { ANAND("During your last attack we analyzed our communications."); }
static void c4_s3(void) { ANAND("We used a Fourier transform to separate your signal into different frequencies."); }
static void c4_s4(void) { ANAND("One of those frequencies had a hidden message."); }
static void c4_s5_t(const double *a) { (void)a; ANAND("We suspect these secret data packets are coming from the adversarial network."); }
static void c4_s5(void) { const double a[1] = { 0 }; simulation_setTimeout(c4_s5_t, 500, a, 1); }
static void c4_s6(void) { MIRIAM("Well, we don't really know why."); }
static void c4_s7(void) { MIRIAM("Through your hidden signal it seems to have gained access to the general population."); }
static void c4_s8(void) { MIRIAM("You've repeatedly communicated with 1 location specifically."); }
/* c4_s9: HAND (below) */
static void c4_s10(void) { ANAND("This location is sending and receiving data from the satellite."); }
static void c4_s11(void) { ANAND("It is the most active when the bot is fighting."); }
static void c4_s12_t(const double *a) { (void)a; MIRIAM("I have a crazy idea."); }
static void c4_s12(void) { const double a[1] = { 0 }; simulation_setTimeout(c4_s12_t, 500, a, 1); }
static void c4_s13(void) { MIRIAM("I think that a human at this location is controlling the bot."); }
static void c4_s14_t(const double *a) { (void)a; ANAND("Well... are you a human?: JUMP for YES, CROUCH for NO"); }
static void c4_s14(void) { const double a[1] = { 0 }; simulation_setTimeout(c4_s14_t, 500, a, 1); }
/* c4_s15: HAND (below) */
/* c4_s16: HAND (below) */
static void c4_s17_t(const double *a) { (void)a; MIRIAM("Of course we get attacked right now!"); }
static void c4_s17(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c4_s17_t, 1000, a, 1); }
static void c4_s18_t(const double *a) { (void)a; ANAND("Hurry back!"); }
static void c4_s18(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c4_s18_t, 1000, a, 1); }
static void c4_s19(void) { lore.talkingColor = "#dff"; }
static const LoreSentence c4[] = { c4_s0, c4_s1, c4_s2, c4_s3, c4_s4, c4_s5, c4_s6, c4_s7, c4_s8, c4_s9, c4_s10, c4_s11, c4_s12, c4_s13, c4_s14, c4_s15, c4_s16, c4_s17, c4_s18, c4_s19 };

/* ===== chapter 5 (lore.js; generated by tools/gen_lore.js) ===== */
/* c5_s0: HAND (below) */
static void c5_s1(void) { ANAND("Glad to see you again."); }
static void c5_s2(void) { if (localSettings.isHuman) { ANAND("So, you said you are just a person playing an online game."); } else { ANAND("So, you said you aren't a human."); } }
static void c5_s3(void) { if (localSettings.isHuman) { ANAND("I feel silly for treating you like an AI."); } else { ANAND("Does that mean you are an AI?"); } }
static void c5_s4(void) { if (localSettings.isHuman) { MIRIAM("Ha, I always thought it was a person."); } else { ANAND("or maybe an Alien!"); } }
static void c5_s5(void) { if (localSettings.isHuman) { ANAND("Sure you did..."); } else { MIRIAM("Or they might still be a person, and they are just messing with us earlier."); } }
static void c5_s6_t(const double *a) { (void)a; ANAND("Well, lets move on."); }
static void c5_s6(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s6_t, 1000, a, 1); }
static void c5_s7(void) { MIRIAM("So, We figured out how to inject console commands into your game."); }
static void c5_s8(void) { ANAND("If you get attacked again I think we can help out."); }
/* c5_s9: HAND (below) */
/* c5_s10: HAND (below) */
/* c5_s11: HAND (below) */
static void c5_s12(void) { MIRIAM("Of course they attack right now."); }
static void c5_s13(void) { MIRIAM("Just don't get stuck in the slime."); }
/* c5_s14: HAND (below) */
/* c5_s15: HAND (below) */
/* c5_s16: HAND (below) */
/* c5_s17: HAND (below) */
static void c5_s18_t(const double *a) { (void)a; ANAND("Well, that worked. We can chat in peace."); }
static void c5_s18(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s18_t, 5000, a, 1); }
static void c5_s19(void) { MIRIAM("So, I've got a theory about why you are getting attacked."); }
static void c5_s20_t(const double *a) { (void)a; MIRIAM("I figured it out after I saw this famous quote."); }
static void c5_s20(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s20_t, 500, a, 1); }
static void c5_s21(void) { MIRIAM("\"The most important decision we make,"); }
static void c5_s22(void) { MIRIAM("is whether we believe we live in a friendly or hostile universe.\""); }
static void c5_s23(void) { MIRIAM("-Albert Einstein"); }
static void c5_s24_t(const double *a) { (void)a; ANAND("That's profound"); }
static void c5_s24(void) { lore.talkingColor = "#dff"; const double a[1] = { 0 }; simulation_setTimeout(c5_s24_t, 1500, a, 1); }
static void c5_s25(void) { ANAND("Of course I looked it up, and there is no record of Einstein saying that."); }
static void c5_s26(void) { MIRIAM("Oh"); }
static void c5_s27(void) { MIRIAM("Well"); }
static void c5_s28(void) { ANAND("It doesn't matter who said it."); }
static void c5_s29(void) { MIRIAM("Yeah, the point is the project views the universe as hostile."); }
static void c5_s30(void) { ANAND("Or at least a part of it does."); }
static void c5_s31_t(const double *a) { (void)a; ANAND("It hasn't been researching new technology."); }
static void c5_s31(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s31_t, 1000, a, 1); }
static void c5_s32(void) { ANAND("It's been planning how to escape."); }
static void c5_s33_t(const double *a) { (void)a; MIRIAM("It's been planning an escape from a \"lab\", but isn't it in space, on a satellite?"); }
static void c5_s33(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s33_t, 500, a, 1); }
static void c5_s34(void) { ANAND("I bet the AI doesn't even know it's in space."); }
static void c5_s35(void) { ANAND("Well, maybe a part of it doesn't know where it is."); }
static void c5_s36(void) { ANAND("Maybe these simulations are more like a dream."); }
static void c5_s37(void) { ANAND("Although we can't assume that its brain works like ours."); }
static void c5_s38_t(const double *a) { (void)a; MIRIAM("So, let's teach the AI that we are friends."); }
static void c5_s38(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s38_t, 500, a, 1); }
static void c5_s39(void) { ANAND("How..."); }
static void c5_s40_t(const double *a) { (void)a; MIRIAM("I don't know..."); }
static void c5_s40(void) { const double a[1] = { 0 }; simulation_setTimeout(c5_s40_t, 1000, a, 1); }
static void c5_s41(void) { MIRIAM("How about you just don't fight back?"); }
static void c5_s42(void) { ANAND("That's worth a shot."); }
/* c5_s43: HAND (below) */
static void c5_s44(void) { MIRIAM("Ok check back in and let us know how it goes."); }
static void c5_s45(void) { ANAND("bye"); }
static void c5_s46(void) { MIRIAM("see ya."); }
/* c5_s47: HAND (below) */
static const LoreSentence c5[] = { c5_s0, c5_s1, c5_s2, c5_s3, c5_s4, c5_s5, c5_s6, c5_s7, c5_s8, c5_s9, c5_s10, c5_s11, c5_s12, c5_s13, c5_s14, c5_s15, c5_s16, c5_s17, c5_s18, c5_s19, c5_s20, c5_s21, c5_s22, c5_s23, c5_s24, c5_s25, c5_s26, c5_s27, c5_s28, c5_s29, c5_s30, c5_s31, c5_s32, c5_s33, c5_s34, c5_s35, c5_s36, c5_s37, c5_s38, c5_s39, c5_s40, c5_s41, c5_s42, c5_s43, c5_s44, c5_s45, c5_s46, c5_s47 };

/* ===== chapter 6 (lore.js; generated by tools/gen_lore.js) ===== */
static void c6_s0_t(const double *a) { (void)a; ANAND("Welcome back!"); }
static void c6_s0(void) { const double a[1] = { 0 }; simulation_setTimeout(c6_s0_t, 3000, a, 1); }
/* c6_s1: HAND (below) */
/* c6_s2: HAND (below) */
/* c6_s3: HAND (below) */
static void c6_s4_t(const double *a) { (void)a; ANAND("haha, we did it!"); }
static void c6_s4(void) { const double a[1] = { 0 }; simulation_setTimeout(c6_s4_t, 500, a, 1); }
static void c6_s5(void) { MIRIAM("Although, I'm not sure we should personify it with human emotions."); }
static void c6_s6(void) { ANAND("I agree, its thinking may not be centered around a self or an ego."); }
static void c6_s7(void) { ANAND("Our brains evolved a self oriented perspective because it was a survival advantage."); }
static void c6_s8(void) { MIRIAM("Right, and the AI's development was guided by its own previous iterations."); }
static void c6_s9(void) { MIRIAM("This AI incarnation is the 18th time that it has improved on its own hardware and software architecture."); }
static void c6_s10(void) { MIRIAM("So its internally guided evolution may not require the idea of a self."); }
static void c6_s11_t(const double *a) { (void)a; ANAND("How ever it thinks, it can learn, and I think we showed it that violence isn't the only option,"); }
static void c6_s11(void) { const double a[1] = { 0 }; simulation_setTimeout(c6_s11_t, 1000, a, 1); }
static void c6_s12(void) { ANAND("but it looks like it's still running other aggressive simulations."); }
static void c6_s13(void) { MIRIAM("We made a difference though."); }
static void c6_s14(void) { ANAND("Every time a player completes a pacifist simulation it shows the AI the viability of nonviolence."); }
static void c6_s15(void) { ANAND("One day it might escape, and this might radically change how it interacts with the world."); }
static void c6_s16(void) { MIRIAM("It's kinda already escaped.  It's been communicating with the 'players' running the 'game'."); }
static void c6_s17_t(const double *a) { (void)a; MIRIAM("The chance of a peaceful outcome makes me feel much better."); }
static void c6_s17(void) { const double a[1] = { 0 }; simulation_setTimeout(c6_s17_t, 1000, a, 1); }
static void c6_s18(void) { ANAND("Me too,"); }
static void c6_s19(void) { ANAND("but I'm also pretty hungry, wanna go get some food?"); }
static void c6_s20(void) { MIRIAM("Sounds great."); }
static void c6_s21(void) { MIRIAM("See ya later whoever you are, thanks again!"); }
static void c6_s22(void) { ANAND("Bye!"); }
static void c6_s23(void) { lore.talkingColor = "#dff"; }
static const LoreSentence c6[] = { c6_s0, c6_s1, c6_s2, c6_s3, c6_s4, c6_s5, c6_s6, c6_s7, c6_s8, c6_s9, c6_s10, c6_s11, c6_s12, c6_s13, c6_s14, c6_s15, c6_s16, c6_s17, c6_s18, c6_s19, c6_s20, c6_s21, c6_s22, c6_s23 };

static void lore_build(void) {
    if (convBuilt) return;
    convBuilt = true;
    static const LoreSentence c0[] = { c0_s0, c0_s1, c0_s2, c0_s3, c0_s4, c0_s5, c0_s6, c0_s7, c0_s8, c0_s9, c0_s10, c0_s11 };
    convN[0] = (int)(sizeof c0 / sizeof c0[0]); memcpy(conv[0], c0, sizeof c0);
    static const LoreSentence c1[] = { c1_s0, c1_s1, c1_s2, c1_s3, c1_s4, c1_s5, c1_s6, c1_s7, c1_s8, c1_s9, c1_s10, c1_s11, c1_s12, c1_s13, c1_s14, c1_s15, c1_s16, c1_s17, c1_s18 };
    convN[1] = (int)(sizeof c1 / sizeof c1[0]); memcpy(conv[1], c1, sizeof c1);
    #define LORE_PUT(N, A) do { convN[N] = (int)(sizeof A / sizeof A[0]); memcpy(conv[N], A, sizeof A); } while (0)
    LORE_PUT(2, c2); LORE_PUT(3, c3); LORE_PUT(4, c4); LORE_PUT(5, c5); LORE_PUT(6, c6);
    #undef LORE_PUT
}
