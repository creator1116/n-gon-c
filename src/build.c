/* build.c: index.js's build object, the experiment menu (index.js:595-1122, turn 472). Included at the end of tech.c,
 * where b, powerUps and the tech table are in scope.
 *
 * The grid is n-gon's DOM: one element per field, gun and (non-JUNK unless isJunkExperiment, non-lore) tech, with
 * its classes and its innerHTML as last written. BuildGrid keeps that state; main.c draws it and sends the clicks.
 * The order of descriptionFunction() calls is n-gon's (populateGrid one per card; updateExperimentText one, or two for a
 * disabled card; sortKeyword one for each side of every comparison), since some of them draw Math.random.
 * build.sortTech sorts tech.tech itself, as n-gon does, with V8's sort (jssort.c): the new order lasts the page's life. */
#include "build.h"
#include "jssort.h"
#include "index.h"
#include "field_text.h"

BuildGrid buildGrid;
extern const unsigned char TECH_KW[544][3];
void simulation_startGame(bool isBuildRun, bool isTrainingRun);

static bool bt_allowed(int i) { return techList[i].allowed ? techList[i].allowed() : true; }
static const char *bt_descM(int i, char *buf, size_t n) {   /* tech.tech[i].descriptionFunction ? ...() : .description, as n-gon's HTML (strong / em / span kept) */
    if (!tech_descriptionMarkup(i, buf, n)) snprintf(buf, n, "%s", techList[i].description ? techList[i].description : "");
    return buf;
}
static const char *bt_desc(int i, char *buf, size_t n) { bt_descM(i, buf, n); td_strip(buf); return buf; }   /* the text the sort's includes() reads */
/* build.techText and its kinds: the title (the icon is the kind, drawn by main.c) and the description */
static void bt_card(BuildCard *c, int i) {
    if (techList[i].count > 1) snprintf(c->title, sizeof c->title, "%s (%dx)", techList[i].name, techList[i].count);
    else snprintf(c->title, sizeof c->title, "%s", techList[i].name);
    bt_descM(i, c->desc, sizeof c->desc);
}
static bool bt_inGrid(int i) { return (!techList[i].isJunk || localSettings.isJunkExperiment) && !techList[i].isLore; }

void build_populateGrid(void) {
    memset(&buildGrid.tech, 0, sizeof buildGrid.tech);
    buildGrid.nField = FIELD_TEXT_COUNT;
    for (int i = 0; i < FIELD_TEXT_COUNT; i++) {             /* m.fieldUpgrades[i].description */
        BuildCard *c = &buildGrid.field[i];
        c->exists = c->enabled = true; c->selected = m.fieldMode == i; c->reselectAtMs = 0;
        snprintf(c->title, sizeof c->title, "%s", FIELD_NAME[i]);
        const int mode = (simulation.molecularMode >= 0 && simulation.molecularMode < 4) ? simulation.molecularMode : 3;
        snprintf(c->desc, sizeof c->desc, "%s", FIELD_DESC[i][mode]);
    }
    buildGrid.nGun = b.gunCount;
    for (int i = 0; i < b.gunCount; i++) {                   /* b.guns[i].descriptionFunction() */
        BuildCard *c = &buildGrid.gun[i];
        c->exists = c->enabled = true; c->selected = b.guns[i].have; c->reselectAtMs = 0;
        snprintf(c->title, sizeof c->title, "%s", b.guns[i].name);
        if (!gun_descriptionMarkup(i, c->desc, sizeof c->desc)) c->desc[0] = 0;
    }
    for (int i = 0; i < techCount; i++) {
        if (!bt_inGrid(i)) continue;
        BuildCard *c = &buildGrid.tech[i];
        c->exists = true;
        if ((bt_allowed(i) || techList[i].count > 0) && (!techList[i].isInstant || localSettings.isJunkExperiment)) {
            c->enabled = true; c->selected = techList[i].count != 0;
        } else c->enabled = false;
        bt_card(c, i);
    }
    /* the #sort-input Enter listener; the data-descr tooltips (tech.requires, read by main.c); focus the input next frame */
    buildGrid.sortInputFocused = true;
    buildGrid.serial++;
}

void build_updateExperimentText(bool isAllowed) {
    for (int i = 0; i < techCount; i++) {
        BuildCard *c = &buildGrid.tech[i];
        if (!bt_inGrid(i)) continue;
        if (!c->exists) continue;                                 /* (document.getElementById of a missing element: n-gon would throw) */
        if (bt_allowed(i) || isAllowed || techList[i].count > 0) {
            bt_card(c, i);
            if (techList[i].count == 0 && c->selected) c->selected = false;
            if (!c->enabled) c->enabled = true;                   /* the onClick is set again */
        } else {
            char first[BUILD_DESC]; bt_desc(i, first, sizeof first);   /* the plain innerHTML first: its descriptionFunction runs too */
            (void)first;
            if (c->enabled) c->enabled = false;
            if (techList[i].count > 0) tech_removeTech(i, true);   /* removeTech(i): isLost defaults to true */
            if (c->selected) c->selected = false;
            bt_card(c, i);
        }
    }
}

void build_choosePowerUp(int index, const char *type, bool isAllowed, double nowMs) {
    if (!strcmp(type, "gun")) {
        bool isDeselect = false;
        for (int i = 0, len = b.inventoryLen; i < len; i++) {
            if (!strcmp(b.guns[b.inventory[i]].name, b.guns[index].name)) {   /* already chosen: remove the gun */
                isDeselect = true;
                buildGrid.gun[b.inventory[i]].selected = false;
                memmove(&b.inventory[i], &b.inventory[i + 1], sizeof(int) * (size_t)(b.inventoryLen - i - 1)); b.inventoryLen--;
                b.guns[index].have = false;                       /* (b.guns[index].count = 0: the C has no gun count) */
                if (isfinite(b.guns[index].ammo)) b.guns[index].ammo = 0;
                if (b.inventoryLen == 0) { b.activeGun = -1; b.inventoryGun = 0; }
                simulation_makeGunHUD();
                break;
            }
        }
        if (!isDeselect) { buildGrid.gun[index].selected = true; b_giveGuns(index, 22); }   /* b.giveGuns(index): ammoPacks 22 */
    } else if (!strcmp(type, "field")) {
        if (m.fieldMode != index) {
            buildGrid.field[m.fieldMode].selected = false;
            m_setField(index);
            buildGrid.field[index].selected = true;
            buildGrid.sortInputFocused = false;                   /* document.getElementById("tech-150").focus() */
        } else if (m.fieldMode == 4) {
            simulation.molecularMode++;
            if (simulation.molecularMode > 4 - 1) simulation.molecularMode = 0;
            snprintf(buildGrid.field[4].desc, sizeof buildGrid.field[4].desc, "%s", FIELD_DESC[4][simulation.molecularMode]);   /* setDescription() */
        }
    } else if (!strcmp(type, "tech")) {
        BuildCard *c = &buildGrid.tech[index];
        if (techList[index].count < techList[index].maxCount) {
            if (!c->selected) c->selected = true;
            tech_giveTech(index);
        } else if (!techList[index].isInstant) {
            c->selected = false;
            tech_removeTech(index, true);                     /* removeTech(index): isLost defaults to true */
        } else {                                                  /* flashes off, back on after setTimeout(50) */
            c->selected = false; c->reselectAtMs = nowMs + 50;
        }
    }
    build_updateExperimentText(isAllowed);
}
void build_frame(double nowMs) {
    for (int i = 0; i < TECH_COUNT; i++) {
        BuildCard *c = &buildGrid.tech[i];
        if (c->reselectAtMs > 0 && nowMs >= c->reselectAtMs) { c->reselectAtMs = 0; c->selected = true; }
    }
}

/* ---- build.sortTech ---- */
typedef struct { const char *find; int kw; int mode; } SortCtx;   /* mode: 0 allowed, 1 gun, 2 field, 3 heal, 4 bot, 5 keyword */
static double cmpByAllowed(int a, int b2) { const bool aa = bt_allowed(a), ba = bt_allowed(b2); return aa == ba ? 0 : aa ? -1 : 1; }
static bool bt_flag(int i, int mode) {
    return mode == 1 ? techList[i].isGunTech : mode == 2 ? techList[i].isFieldTech : mode == 3 ? techList[i].isHealTech : techList[i].isBotTech;
}
/* `(descriptionFunction ? descriptionFunction() : description).includes(find) || name.includes(find)` on n-gon's raw HTML:
 * the plain text, corrected by the generated TAG / SPLIT tables and the orb icons' class names */
static bool bt_hasKeyword(int i, const SortCtx *s) {
    char d[BUILD_DESC]; bt_desc(i, d, sizeof d);
    bool has = false;
    if (s->kw >= 0) {
        const int id = tech_id(i);
        const unsigned char tag = TECH_KW[id][0], split = TECH_KW[id][1];
        char plain[BUILD_DESC]; size_t k = 0;                     /* the text without the {orb:...} markers */
        for (const char *p = d; *p && k + 1 < sizeof plain;) { if (!strncmp(p, "{orb:", 5)) { const char *e = strchr(p, '}'); if (e) { p = e + 1; continue; } } plain[k++] = *p++; }
        plain[k] = 0;
        has = (strstr(plain, s->find) && !(split >> s->kw & 1)) || (tag >> s->kw & 1)
            || (!techList[i].isLost && (TECH_KW[id][2] >> s->kw & 1));   /* a <select> menu (n-gon adds it when !this.isLost) */
        if (!has && !techList[i].isLost && !strcmp(techList[i].name, "zeitgeist"))   /* its menu: the held non-instant techs' names */
            for (int j = 0; j < techCount && !has; j++) if (techList[j].count && !techList[j].isInstant && strstr(techList[j].name, s->find)) has = true;
        if (!has && !strcmp(s->find, "energy"))                    /* <div class="energy-circle">: the Casimir orb, the heal orb as Casimir */
            has = strstr(d, "{orb:Casimir") || (powerUps.healGiveMaxEnergy && strstr(d, "{orb:heal"));
    } else has = strstr(d, s->find) != NULL;
    return has || strstr(techList[i].name, s->find);
}
static double sortCmp(int a, int b2, void *ctx) {
    const SortCtx *s = ctx;
    if (s->mode == 0) return cmpByAllowed(a, b2);
    if (s->mode == 5) {
        const bool aH = bt_hasKeyword(a, s), bH = bt_hasKeyword(b2, s);
        if (aH && !bH) return -1;
        if (!aH && bH) return 1;
        return 0;
    }
    const bool fa = bt_flag(a, s->mode), fb = bt_flag(b2, s->mode);
    if (fa && fb) return cmpByAllowed(a, b2);
    if (fa && !fb) return -1;
    if (!fa && fb) return 1;
    return 0;
}
static void bt_applyOrder(const int *order) {                   /* tech.tech = the sorted array (CopyWorkArrayToReceiver) */
    static TechDef tmp[TECH_COUNT]; static int ids[TECH_COUNT];
    for (int i = 0; i < techCount; i++) { tmp[i] = techList[order[i]]; ids[i] = tech_id(order[i]); }
    for (int i = 0; i < techCount; i++) { techList[i] = tmp[i]; techIdAt[i] = ids[i]; techPos[ids[i]] = i; }
    techPermuted = true;
}
void build_sortTech(const char *find, bool isExperiment) {
    static const char *const KW[6] = { "damage", "damage taken", "defense", "energy", "duplic", "PAUSE" };
    SortCtx s = { find, -1, -1 };
    if (!strcmp(find, "guntech")) s.mode = 1;
    else if (!strcmp(find, "fieldtech")) s.mode = 2;
    else if (!strcmp(find, "allowed") || !strcmp(find, "have")) s.mode = 0;
    else if (!strcmp(find, "heal")) s.mode = 3;
    else if (!strcmp(find, "bot")) s.mode = 4;
    else for (int k = 0; k < 6; k++) if (!strcmp(find, KW[k])) { s.mode = 5; s.kw = k; }
    if (s.mode >= 0) {                                            /* (any other string, "input" included, sorts nothing) */
        if (!techPermuted) for (int i = 0; i < techCount; i++) { techIdAt[i] = i; techPos[i] = i; }
        static int order[TECH_COUNT];
        for (int i = 0; i < techCount; i++) order[i] = i;
        js_sort(order, techCount, sortCmp, &s);
        bt_applyOrder(order);
    }
    if (isExperiment) build_populateGrid();                       /* (then #tech-0 scrolls into view) */
    else build_generatePauseRight();                              /* the right side of the pause menu with the tech */
    if (isExperiment) snprintf(buildGrid.sortInput, sizeof buildGrid.sortInput, "%s", find);
    /* simulation.updateTechHUD(): the HUD reads techList every frame */
}

void build_reset(void) {
    build.isExperimentSelection = true;
    build.isExperimentRun = true;
    simulation_startGame(true, false);                            /* starts the game, then it is paused */
    build.isExperimentSelection = true;
    build.isExperimentRun = true;
    simulation.paused = true;
    powerUps.totalUsed = 0;
    b.inventoryLen = 0;                                           /* removes guns and ammo */
    for (int i = 0; i < b.gunCount; ++i) { b.guns[i].have = false; if (isfinite(b.guns[i].ammo)) b.guns[i].ammo = 0; }
    b.activeGun = -1;
    b.inventoryGun = 0;
    simulation_makeGunHUD();
    tech_resetAllTech();
    build_populateGrid();
    buildGrid.field[0].selected = true;                           /* field-0's classList.add */
    buildGrid.gridShown = true;
}
void build_openExperimentMenu(void) {                             /* the start / training / experiment buttons hide; #info hides */
    buildGrid.gridShown = true;
    build_reset();
}

void build_startExperiment(void) {
    build.isExperimentSelection = false;
    if (b.inventoryLen > 0) { b.activeGun = b.inventory[0]; b.inventoryGun = 0; simulation_makeGunHUD(); }
    bulletCount = 0;                                              /* remove any bullets that might have spawned from tech */
    build.hasExperimentalMode = false;
    if (!simulation.isCheating) {
        for (int i = 0; i < techCount; i++) if (techList[i].count > 0 && !techList[i].isLore) simulation.isCheating = true;
        if (b.inventoryLen != 0 || m.fieldMode != 0) simulation.isCheating = true;
    }
    if (simulation.isCheating) {                                  /* remove any lore you might have gotten */
        lore.techCount = 0;
        for (int i = 0; i < techCount; i++) if (techList[i].isLore) { techList[i].frequency = 0; techList[i].count = 0; }
    } else {                                                      /* no tech: remove the power-ups tech might have spawned */
        while (powerUpCount > 0) powerups_remove(powerUpCount - 1);
    }
    buildGrid.gridShown = false;
    simulation.paused = false;
}

/* encodeURIComponent: UTF-8, everything but A-Z a-z 0-9 - _ . ! ~ * ' ( ) escaped */
static void bt_enc(const char *s, char *out, size_t n) {
    size_t k = 0;
    for (const unsigned char *p = (const unsigned char *)s; *p && k + 4 < n; p++) {
        if (isalnum(*p) || strchr("-_.!~*'()", *p)) out[k++] = (char)*p;
        else k += (size_t)snprintf(out + k, n - k, "%%%02X", *p);
    }
    out[k] = 0;
}
static void bt_trim(const char *s, char *out, size_t n) {          /* String.trim (ASCII whitespace) */
    while (*s && isspace((unsigned char)*s)) s++;
    size_t L = strlen(s); while (L && isspace((unsigned char)s[L - 1])) L--;
    snprintf(out, n, "%.*s", (int)L, s);
}
void build_shareURL(bool isCustom, char *url, size_t n) {
    size_t k = (size_t)snprintf(url, n, "https://landgreen.github.io/n-gon/index.html?&seed=%s", math_initialSeed);
    char t[256], e[768]; int count = 0;
    for (int i = 0; i < b.inventoryLen && k < n; i++) if (b.guns[b.inventory[i]].have) {
        bt_trim(b.guns[b.inventory[i]].name, t, sizeof t); bt_enc(t, e, sizeof e);
        k += (size_t)snprintf(url + k, n - k, "&gun%d=%s", count++, e);
    }
    count = 0;
    for (int i = 0; i < techCount && k < n; i++) for (int j = 0; j < techList[i].count && k < n; j++)
        if (!techList[i].isLore && !techList[i].isJunk && !techList[i].isInstant) {
            bt_trim(techList[i].name, t, sizeof t); bt_enc(t, e, sizeof e);
            k += (size_t)snprintf(url + k, n - k, "&tech%d=%s", count++, e);
        }
    if (k < n) k += (size_t)snprintf(url + k, n - k, "&molMode=%d", simulation.molecularMode);
    bt_trim(FIELD_NAME[m.fieldMode], t, sizeof t); bt_enc(t, e, sizeof e);
    if (k < n) k += (size_t)snprintf(url + k, n - k, "&field=%s", e);
    if (k < n) snprintf(url + k, n - k, "&difficulty=%d", simulation.difficultyMode);
    if (!isCustom) simulation_inGameConsole("n-gon build URL copied to clipboard.<br>Paste into browser address bar.");
    if (sim_clipboardWrite) sim_clipboardWrite(url);
}

/* ===== the pause menu (index.js:385-594, turn 473) ===== */
PauseGrid pauseGridUI;
extern int bulletCount, bulletInertParts, powerUpCount;
int mob_arrayLength(void);
const char *spawn_pickListAt(int i);
int spawn_mobTierAt(int i);
bool powerups_pauseEjectTech(int index);
void build_toPrecision4(double v, char *out, size_t n) {       /* Number.prototype.toPrecision(4) */
    if (!isfinite(v)) { snprintf(out, n, isnan(v) ? "NaN" : v > 0 ? "Infinity" : "-Infinity"); return; }
    if (v == 0) { snprintf(out, n, "0.000"); return; }
    char e[48]; snprintf(e, sizeof e, "%.3e", v);                  /* the exponent after rounding to 4 digits */
    const int x = atoi(strchr(e, 'e') + 1);
    if (x < -6 || x >= 4) {                                        /* d.ddde+x */
        char *p = strchr(e, 'e'); *p = 0;
        snprintf(out, n, "%se%c%d", e, x < 0 ? '-' : '+', abs(x));
    } else js_toFixedStr(v, 3 - x, out, n);
}
static void bp_fix(double v, int d, char *out, size_t n) { js_toFixedStr(v, d, out, n); }
static PauseRow *bp_row(void) {
    PauseRow *r = &pauseGridUI.vars[pauseGridUI.nVars < 39 ? pauseGridUI.nVars++ : 39];
    r->left[0] = r->right[0] = r->leftM[0] = r->rightM[0] = 0; r->bold = false; return r;
}
static void bp_m(PauseRow *r, const char *open, size_t n, const char *close) { snprintf(r->leftM, sizeof r->leftM, "%s%.*s%s%s", open, (int)n, r->left, close, r->left + n); }   /* the name in its tag */
void build_generatePauseLeft(void) {
    PauseGrid *g = &pauseGridUI; char a[64], b2[64], c[64];
    g->nVars = 0;
    snprintf(g->pauseKey, sizeof g->pauseKey, "%s", localSettings.key.pause);
    index_cleanText(localSettings.key.fullscreen, g->fullscreenKey, sizeof g->fullscreenKey);
    g->fullscreen = mouseMove.isFullscreen;                         /* document.fullscreenElement */
    g->hideHUD = localSettings.isHideHUD; g->showNum = localSettings.showDmgNumbers;
    PauseRow *r;
    r = bp_row(); build_toPrecision4(tech_damageAdjustments(), a, sizeof a); snprintf(r->left, sizeof r->left, "damage %sx", a); snprintf(r->right, sizeof r->right, "empty"); bp_m(r, "<strong class='color-d'>", 6, "</strong>");
    r = bp_row(); build_toPrecision4(m_defense(), a, sizeof a); snprintf(r->left, sizeof r->left, "damage taken %sx", a); snprintf(r->right, sizeof r->right, "empty"); bp_m(r, "<strong class='color-defense'>", 12, "</strong>");
    r = bp_row(); if (level.isHideHealth) snprintf(a, sizeof a, "null"); else bp_fix(m.health * 100, 0, a, sizeof a); bp_fix(m.maxHealth * 100, 0, b2, sizeof b2);
    snprintf(r->left, sizeof r->left, "health (%s / %s)", a, b2); bp_m(r, "<strong class='color-h'>", 6, "</strong>"); snprintf(r->right, sizeof r->right, "%ld {orb:research:1}", (long)powerUps.researchCount);
    r = bp_row(); bp_fix(m.energy * 100, 0, a, sizeof a); bp_fix(m.maxEnergy * 100, 0, b2, sizeof b2); bp_fix(m.fieldRegen * 6000 * level.isReducedRegen, 0, c, sizeof c);
    snprintf(r->left, sizeof r->left, "energy (%s / %s) + (%s/s)", a, b2, c); bp_m(r, "<strong class='color-f'>", 6, "</strong>"); snprintf(r->right, sizeof r->right, "%d {orb:tech:1}", tech.totalCount);
    r = bp_row(); bp_fix(1 / b.fireCDscale, 2, a, sizeof a); bp_fix(m.mass, 1, b2, sizeof b2);
    snprintf(r->left, sizeof r->left, "fire rate %sx", a); bp_m(r, "<strong><em>", 9, "</em></strong>"); snprintf(r->right, sizeof r->right, "mass %s", b2);
    if (m.coupling) {
        char d[160]; TDBuf o = { d, sizeof d, 0 }; d[0] = 0; td_couplingDescription(&o, m.coupling);
        r = bp_row(); bp_fix(m.coupling, 0, a, sizeof a); snprintf(r->leftM, sizeof r->leftM, "<span style='font-size:90%%;'>%s</span> from %s {orb:coupling:1}", d, a);
        td_strip(d); snprintf(r->left, sizeof r->left, "%s from %s {orb:coupling:1}", d, a);
    }
    r = bp_row(); bp_fix(tech_duplicationChance() * 100, 0, a, sizeof a); bp_fix(100 * (tech.junkChance + level.junkAdded), 0, b2, sizeof b2);
    snprintf(r->left, sizeof r->left, "duplication %s%%", a); snprintf(r->right, sizeof r->right, "JUNK %s%%", b2); bp_m(r, "<strong class='color-dup'>", 11, "</strong>"); snprintf(r->rightM, sizeof r->rightM, "<strong class='color-junk'>JUNK</strong>%s", r->right + 4);
    const struct { int n; const char *name; } BOTS[9] = { { tech.nailBotCount, "nail-bots" }, { tech.orbitBotCount, "orbital-bots" }, { tech.boomBotCount, "boom-bots" },
        { tech.laserBotCount, "laser-bots" }, { tech.foamBotCount, "foam-bots" }, { tech.soundBotCount, "sound-bots" }, { tech.dynamoBotCount, "dynamo-bots" },
        { tech.plasmaBotCount, "plasma-bots" }, { tech.missileBotCount, "missile-bots" } };
    for (int k = 0; k < 9; k++) if (BOTS[k].n) { r = bp_row(); r->bold = true; snprintf(r->left, sizeof r->left, "%s %d", BOTS[k].name, BOTS[k].n); bp_m(r, "<strong class='color-bot no-box'>", strlen(r->left), "</strong>"); }
    bp_row();                                                      /* <br><br> */
    r = bp_row(); bp_fix(m.position.x, 0, a, sizeof a); bp_fix(m.position.y, 0, b2, sizeof b2);
    snprintf(r->left, sizeof r->left, "%s", level_levelAnnounce()); snprintf(r->right, sizeof r->right, "position (%s, %s)", a, b2);
    r = bp_row(); bp_fix(simulation.mouseInGame.x, 0, a, sizeof a); bp_fix(simulation.mouseInGame.y, 0, b2, sizeof b2);
    snprintf(r->left, sizeof r->left, "seed %s", math_initialSeed); snprintf(r->right, sizeof r->right, "mouse (%s, %s)", a, b2);
    r = bp_row(); bp_fix(m.velocity.x, 2, a, sizeof a); bp_fix(m.velocity.y, 2, b2, sizeof b2);
    snprintf(r->left, sizeof r->left, "cycles %ld", (long)m.cycle - 600); snprintf(r->right, sizeof r->right, "velocity (%s, %s)", a, b2);
    r = bp_row(); snprintf(r->left, sizeof r->left, "bullets %d", bulletCount + bulletInertParts); snprintf(r->right, sizeof r->right, "power ups %d", powerUpCount);
    if (level.levelsCleared > 0 && level.levelsCleared < 13) {      /* mobText: `${undefined}` prints "undefined" */
        const char *p0 = spawn_pickListAt(0), *p1 = spawn_pickListAt(1); const int t0 = spawn_mobTierAt(level.levelsCleared - 1), t1 = spawn_mobTierAt(level.levelsCleared);
        char s0[16], s1[16]; if (t0 < 0) snprintf(s0, sizeof s0, "undefined"); else snprintf(s0, sizeof s0, "%d", t0); if (t1 < 0) snprintf(s1, sizeof s1, "undefined"); else snprintf(s1, sizeof s1, "%d", t1);
        r = bp_row(); snprintf(r->left, sizeof r->left, "%s (T%s), %s (T%s)", p0 ? p0 : "undefined", s0, p1 ? p1 : "undefined", s1); snprintf(r->right, sizeof r->right, "mobs %d", mob_arrayLength());
    }
    if (simulation.isCheating) { bp_row(); r = bp_row(); snprintf(r->left, sizeof r->left, "lore disabled"); }
    g->difficultyMode = simulation.difficultyMode;
    g->hasConstraints = simulation.difficultyMode > 4;
    snprintf(g->constraint1, sizeof g->constraint1, "%s", level.constraintDescription1); snprintf(g->constraint2, sizeof g->constraint2, "%s", level.constraintDescription2);
    snprintf(g->log, sizeof g->log, "%s", textLog.html);           /* document.getElementById("text-log").innerHTML */
    snprintf(g->fieldTitle, sizeof g->fieldTitle, "%s", FIELD_NAME[m.fieldMode]);
    { const int mode = (simulation.molecularMode >= 0 && simulation.molecularMode < 4) ? simulation.molecularMode : 3;
      snprintf(g->fieldDesc, sizeof g->fieldDesc, "%s", FIELD_DESC[m.fieldMode][mode]); }
    g->nGun = 0;
    for (int i = 0; i < b.inventoryLen && g->nGun < 16; i++, g->nGun++) {   /* name - ammo, then descriptionFunction() */
        const int gi = b.inventory[i]; char am[48]; TDBuf o = { am, sizeof am, 0 }; am[0] = 0; td_num(&o, b.guns[gi].ammo);
        snprintf(g->gunTitle[g->nGun], sizeof g->gunTitle[0], "%s - %s", b.guns[gi].name, am);
        if (!gun_descriptionMarkup(gi, g->gunDesc[g->nGun], sizeof g->gunDesc[0])) g->gunDesc[g->nGun][0] = 0;
    }
    for (int k = 0; k < 4; k++) g->open[k] = localSettings.pauseMenuDetailsOpen[k];   /* (the next frame's rAF; localSettings.isAllowed) */
    g->shown = true; g->serial++;
}
void build_generatePauseRight(void) {
    PauseGrid *g = &pauseGridUI; g->nRight = 0;
    const bool eject = tech.isPauseEjectTech && !simulation.isChoosing && m.immuneCycle < m.cycle;
    for (int i = 0; i < techCount; i++) {
        const TechDef *t = &techList[i];
        if (t->count > 0) {
            if (t->isInstant) continue;                            /* (its card is commented out) */
            PauseCard *c = &g->right[g->nRight++];
            c->pos = i; c->eject = eject;
            c->kind = t->isFieldTech ? PK_FIELDTECH : t->isGunTech ? PK_GUNTECH : t->isSkin ? PK_SKIN : t->isSkinUpgrade ? PK_SKINUP : t->isJunk ? PK_JUNK : PK_TECH;
            if (t->count > 1) snprintf(c->title, sizeof c->title, "%s (%dx)", t->name, t->count); else snprintf(c->title, sizeof c->title, "%s", t->name);
            bt_descM(i, c->desc, sizeof c->desc);
        } else if (t->isLost) {
            PauseCard *c = &g->right[g->nRight++];
            c->pos = i; c->eject = false; c->kind = PK_LOST;
            snprintf(c->title, sizeof c->title, "%s", t->name);      /* tech.tech[i].link */
            bt_descM(i, c->desc, sizeof c->desc);
        }
    }
    g->shown = true; g->serial++; g->serialRight++;
}
void build_refreshPauseCardDesc(int card) {                     /* an input's handler rewrites its card's label spans in place (tech.inputHTML: #reserveOrbs, .fire-label, ...); the card is not rebuilt (turn 482) */
    if (card >= 0 && card < pauseGridUI.nRight) bt_descM(pauseGridUI.right[card].pos, pauseGridUI.right[card].desc, sizeof pauseGridUI.right[card].desc);
}
void build_pauseGrid(void) {
    build_generatePauseLeft();
    build_generatePauseRight();
    simulation.hudHideRight = simulation.hudHideGuns = simulation.hudHideField = simulation.hudHideBars = true;
    textLog.lastLogTime = m.cycle;                                 /* show in game console */
}
void build_pauseEjectClick(int card) {
    if (card < 0 || card >= pauseGridUI.nRight || pauseGridUI.right[card].kind == PK_LOST) return;   /* (a lost card has no onclick) */
    if (powerups_pauseEjectTech(pauseGridUI.right[card].pos)) { build_generatePauseLeft(); build_generatePauseRight(); }
}

/* ===== the build URL (index.js:221-283: window's load listener) ===== */
static int urlHaveSorts;
static void bu_dec(const char *in, char *out, size_t n) {          /* .replace(/%20/g, " ").replace(/%27/g, "'").replace(/%CE%A8/g, "Ψ") */
    size_t k = 0;
    for (const char *p = in; *p && k + 3 < n;) {
        if (!strncmp(p, "%20", 3)) { out[k++] = ' '; p += 3; }
        else if (!strncmp(p, "%27", 3)) { out[k++] = '\''; p += 3; }
        else if (!strncmp(p, "%CE%A8", 6)) { out[k++] = (char)0xCE; out[k++] = (char)0xA8; p += 6; }
        else out[k++] = *p++;
    }
    out[k] = 0;
}
bool build_loadUrl(const char *href) {
    /* getUrlVars: href.replace(/[?&]+([^=&]+)=([^&]*)/gi, ...): an object, so a repeated key keeps its first place and its last value */
    static char key[64][64], val[64][256]; int n = 0;
    for (const char *p = href; *p;) {
        if (*p != '?' && *p != '&') { p++; continue; }
        const char *q = p; while (*q == '?' || *q == '&') q++;
        const char *ks = q; while (*q && *q != '=' && *q != '&') q++;
        if (q == ks || *q != '=') { p = q; continue; }
        const char *vs = q + 1, *ve = vs; while (*ve && *ve != '&') ve++;
        char k[64]; snprintf(k, sizeof k, "%.*s", (int)(q - ks), ks);
        int at = -1; for (int j = 0; j < n; j++) if (!strcmp(key[j], k)) at = j;
        if (at < 0 && n < 64) { at = n++; snprintf(key[at], sizeof key[at], "%s", k); }
        if (at >= 0) snprintf(val[at], sizeof val[at], "%.*s", (int)(ve - vs), vs);
        p = ve;
    }
    if (n == 0) return false;                                      /* if (Object.keys(set).length !== 0) */
    build_openExperimentMenu();
    for (int j = 0; j < n; j++) {
        char v[256]; bu_dec(val[j], v, sizeof v);
        if (!strcmp(key[j], "field")) {
            for (int i = 0; i < FIELD_TEXT_COUNT; i++) if (!strcmp(v, FIELD_NAME[i])) { build_choosePowerUp(i, "field", false, 0); break; }
        }
        if (!strncmp(key[j], "gun", 3)) {
            for (int i = 0; i < b.gunCount; i++) if (!strcmp(v, b.guns[i].name)) { build_choosePowerUp(i, "gun", false, 0); break; }
        }
        if (!strncmp(key[j], "tech", 4)) {
            for (int i = 0; i < techCount; i++) if (!strcmp(v, techList[i].name)) { build_choosePowerUp(i, "tech", true, 0); break; }
        }
        if (!strcmp(key[j], "molMode")) {                         /* the assembler's mode, its description, the grid's text */
            simulation.molecularMode = (int)strtod(v, NULL);      /* Number() (ponytail: non-numeric gives NaN in n-gon, 0 here) */
            const int fi = 4;                                     /* m.fieldUpgrades.findIndex(... "molecular assembler") */
            snprintf(buildGrid.field[fi].desc, sizeof buildGrid.field[fi].desc, "%s", FIELD_DESC[fi][(simulation.molecularMode >= 0 && simulation.molecularMode < 4) ? simulation.molecularMode : 3]);
        }
        urlHaveSorts++;                                           /* requestAnimationFrame(() => { build.sortTech('have', true) }) */
    }
    return true;
}
void build_urlFrame(void) { for (; urlHaveSorts > 0; urlHaveSorts--) build_sortTech("have", true); }
