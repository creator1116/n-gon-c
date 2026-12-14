const char *td_harpoonName(void) { return tech.isMaul ? "<strong>maul</strong>" : (tech.isRebar ? "<strong>rebar</strong>" : "<strong>harpoon</strong>"); }   /* b.guns[9].harpoonName() */
const char *td_nameString(int gun, const char *suffix) {   /* b.guns[6 / 10].nameString(suffix) (bullet.js:7153, :7854) */
    static char t[160];
    if (gun == 6) {
        if (tech.isSporeFlea) snprintf(t, sizeof t, "<strong class='color-p' style='letter-spacing: -0.8px;'>flea%s</strong>", suffix);
        else if (tech.isSporeWorm) snprintf(t, sizeof t, "<strong class='color-p' style='letter-spacing: -0.8px;'>worm%s</strong>", suffix);
        else snprintf(t, sizeof t, "<strong class='color-p' style='letter-spacing: 2px;'>spore%s</strong>", suffix);
    } else if (tech.isFoamMine) snprintf(t, sizeof t, "<strong>foam</strong>");            /* (no suffix, as n-gon) */
    else snprintf(t, sizeof t, "<strong>%s%s</strong>", tech.isSuperMine ? "super ball" : "nail", suffix);
    return t;
}
void td_lit(TDBuf *o, const char *t) {
    const size_t l = strlen(t);
    if (o->k + l + 1 > o->n) return;
    memcpy(o->s + o->k, t, l); o->k += l; o->s[o->k] = 0;
}
void td_num(TDBuf *o, double v) {                         /* JavaScript's Number -> String: the shortest round-trip */
    char t[40];
    if (isnan(v)) snprintf(t, sizeof t, "NaN");
    else if (isinf(v)) snprintf(t, sizeof t, v > 0 ? "Infinity" : "-Infinity");
    else if (v == 0) snprintf(t, sizeof t, "0");
    else { for (int p = 1; p <= 17; p++) { snprintf(t, sizeof t, "%.*g", p, v); if (strtod(t, NULL) == v) break; }
           /* JS writes plain decimals for 1e-7 <= |v| < 1e21 */
           if (strchr(t, 'e') && fabs(v) >= 1e-7 && fabs(v) < 1e21) { snprintf(t, sizeof t, "%.17f", v); char *e = t + strlen(t) - 1;
               while (e > t && *e == '0') *e-- = 0; if (*e == '.') *e = 0;
               for (int p = 0; p < 18; p++) { char u[40]; snprintf(u, sizeof u, "%.*f", p, v); if (strtod(u, NULL) == v) { strcpy(t, u); break; } } } }
    td_lit(o, t);
}
/* Number.prototype.toFixed: from the double's EXACT decimal expansion, a tie picks the larger n (spec step 10.a), so
 * 2.5 -> "3" and negatives mirror (ties away from zero); C's printf rounds ties to even ("2"). (turn 308) */
static void js_toFixedStr(double v, int digits, char *out, size_t n) {
    if (isnan(v)) { snprintf(out, n, "NaN"); return; }
    if (fabs(v) >= 1e21 || isinf(v)) { snprintf(out, n, isinf(v) ? (v > 0 ? "Infinity" : "-Infinity") : "%.0f", v); return; }
    const bool neg = v < 0; const double a = fabs(v);
    char ex[512]; snprintf(ex, sizeof ex, "%.400f", a);    /* exact: a double has at most 1074 binary places, ~ fine here */
    char *dot = strchr(ex, '.'); const size_t ip = (size_t)(dot - ex);
    char d[512]; memcpy(d, ex, ip); memcpy(d + ip, dot + 1, (size_t)digits); d[ip + digits] = 0;   /* the kept digits */
    const char *rest = dot + 1 + digits; bool up = rest[0] >= '5';   /* >= .5: a tie rounds up, as the larger n */
    if (up) { int k = (int)strlen(d) - 1; while (k >= 0) { if (d[k] == '9') { d[k] = '0'; k--; } else { d[k]++; break; } }
              if (k < 0) { memmove(d + 1, d, strlen(d) + 1); d[0] = '1'; } }
    const size_t L = strlen(d), il = L - (size_t)digits;
    char r[600]; size_t q = 0; if (neg) r[q++] = '-';                    /* x < 0: "-" even when the digits round to 0 ("-0"), as JS */
    memcpy(r + q, d, il); q += il; if (digits > 0) { r[q++] = '.'; memcpy(r + q, d + il, (size_t)digits); q += (size_t)digits; } r[q] = 0;
    snprintf(out, n, "%s", r);
}
void td_fix(TDBuf *o, double v, int digits) { char t[640]; js_toFixedStr(v, digits, t, sizeof t); td_lit(o, t); }
double JSFIXNUM(double v, int digits) { char t[640]; js_toFixedStr(v, digits, t, sizeof t); return strtod(t, NULL); }   /* Number(v.toFixed(n)) */
double js_round(double v) { return floor(v + 0.5); }      /* Math.round: halves toward +Infinity */
void td_couplingDescription(TDBuf *o, double couple) {   /* m.couplingDescription (player.js:4625) */
    switch (m.fieldMode) {
        case 0: TD_LIT("<strong>all</strong> applicable effects"); break;
        case 1: TD_LIT("+"); TD_FIX(couple * 5, 0); TD_LIT(" maximum <strong class='color-f'>energy</strong>"); break;
        case 2: TD_LIT("<span style = 'font-size:95%;'><strong>deflecting</strong> condenses "); TD_FIX(0.1 * couple, 2); TD_LIT(" <strong class='color-s'>ice IX</strong></span>"); break;
        case 3: TD_LIT("<strong>"); TD_FIX(pow(0.977, couple), 3); TD_LIT("x</strong> <strong class='color-defense'>damage taken</strong>"); break;
        case 4: TD_LIT("<strong>+"); TD_FIX(1 * couple, 1); TD_LIT("</strong> <strong class='color-f'>energy</strong> per second"); break;
        case 5: TD_LIT("<strong>"); TD_FIX(1 + 0.02 * couple, 2); TD_LIT("x</strong> <strong class='color-d'>damage</strong>"); break;
        case 6: TD_LIT("<strong>+"); TD_FIX(1 + 0.05 * couple, 2); TD_LIT("x</strong> longer <strong style='letter-spacing: 2px;'>stopped time</strong>"); break;
        case 7: TD_LIT("<strong>"); TD_FIX(1 + 0.06 * couple, 3); TD_LIT("x</strong> ambush <strong class='color-d'>damage</strong>"); break;
        case 8: TD_LIT("<strong>"); TD_FIX(1 + 0.05 * couple, 2); TD_LIT("x</strong> <strong class='color-block'>block</strong> collision <strong class='color-d'>damage</strong>"); break;
        case 9: TD_LIT("<span style = 'font-size:89%;'>after eating <strong class='color-block'>blocks</strong> <strong>+"); TD_FIX(3 * couple, 0); TD_LIT("</strong> <strong class='color-f'>energy</strong></span>"); break;
        case 10: TD_LIT("<span style=\"opacity: 1;\">{orb:ammo:1}</span> give "); TD_FIX(5 * couple, 0); TD_LIT("% more ammo"); break;
        default: TD_LIT("undefined"); break;       /* (a switch with no case returns undefined: "${undefined}") */
    }
}
void td_casimirDescription(TDBuf *o) {                    /* powerUps.Casimir.descriptionFunction (powerup.js) */
    const double amount = 0.1 * tech.largerHeals * (tech.isHalfHeals ? 0.5 : 1);   /* this.amount() */
    TD_LIT("{orb:Casimir:1} give <strong>"); TD_FIX(amount * 100, 0); TD_LIT("</strong> maximum <strong class='color-f'>energy</strong>");
    if (tech.isCasimirHealth) TD_LIT(" and <strong class='color-h'>health</strong>");
}
/* the plain text of a description's markup: tags gone, the three entities decoded, spaces at a line break dropped
 * (what the browser shows, and what the sort's includes() and the old checks see) */
void td_strip(char *s) {
    char *w = s;
    for (const char *r = s; *r;) {
        if (*r == '<' && (isalpha((unsigned char)r[1]) || r[1] == '/')) { const char *e = strchr(r, '>'); if (e) { r = e + 1; continue; } }
        if (!strncmp(r, "{sel:", 5)) { const char *e = strchr(r, '}'); if (e) { r = e + 1; continue; } }   /* a <select>: its text is not the card's (turn 480) */
        if (!strncmp(r, "{rng:", 5)) { const char *e = strchr(r, '}'); if (e) { r = e + 1; if (*r == '\n') r++; continue; } }   /* a range input: no text, and its block makes no line of text (turn 482) */
        if (!strncmp(r, "{btn:", 5)) { const char *e = strchr(r, '}'), *l = e ? e - 1 : NULL; while (l && l > r && *l != ':') l--; if (e && l) { for (const char *q = l + 1; q < e; q++) *w++ = *q; r = e + 1; continue; } }   /* a <button>: its label */
        if (*r == '&') {
            if (!strncmp(r, "&lt;", 4)) { *w++ = '<'; r += 4; continue; }
            if (!strncmp(r, "&gt;", 4)) { *w++ = '>'; r += 4; continue; }
            if (!strncmp(r, "&amp;", 5)) { *w++ = '&'; r += 5; continue; }
        }
        *w++ = *r++;
    }
    *w = 0;
    w = s; for (const char *r = s; *r; r++) { if (*r == ' ') { const char *q = r; while (*q == ' ') q++; if (*q == '\n' || (w > s && w[-1] == '\n')) { r = q - 1; continue; } } *w++ = *r; }
    *w = 0;
}
const char *tech_descriptionMarkup(int i, char *buf, size_t n) {
    if (i < 0 || i >= JS_TD_TECHS || !buf || n == 0) return NULL;
    i = tech_id(i);                                       /* the tables are by tech.js index (turn 472) */
    buf[0] = 0;
    { TDBuf o = { buf, n, 0 }; if (td_hand(i, &o)) return buf; }
    if (TD_TECH_FN[i]) { TDBuf o = { buf, n, 0 }; TD_TECH_FN[i](&o); return buf; }
    if (TD_TEMPLATE[i]) { snprintf(buf, n, "%s", TD_TEMPLATE[i]); return buf; }
    if (TECHN(i).description && TECHN(i).description[0]) { snprintf(buf, n, "%s", TECHN(i).description); return buf; }
    return NULL;
}
const char *tech_description(int i, char *buf, size_t n) { if (!tech_descriptionMarkup(i, buf, n)) return NULL; td_strip(buf); return buf; }
const char *gun_descriptionMarkup(int g, char *buf, size_t n) {
    if (g < 0 || g >= JS_TD_GUNS || !TD_GUN_FN[g] || !buf || n == 0) return NULL;
    buf[0] = 0; TDBuf o = { buf, n, 0 }; TD_GUN_FN[g](&o); return buf;
}
const char *gun_description(int g, char *buf, size_t n) { if (!gun_descriptionMarkup(g, buf, n)) return NULL; td_strip(buf); return buf; }
