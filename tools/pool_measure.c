#include <stdio.h>
#include <string.h>
#include "../src/simulation.h"
#include "../src/level.h"
#include "../src/physics.h"
#include "../src/mob.c"
#include "../src/input.h"
#include "../src/matter.h"

void level_HVAC(void);
void level_LaunchSite(void);
void level_ace(void);
void level_aerie(void);
void level_archipelago(void);
void level_basement(void);
void level_buttonbutton(void);
void level_cantilever(void);
void level_clock(void);
void level_coliseum(void);
void level_commandeer(void);
void level_corridor(void);
void level_crimsonTowers(void);
void level_crossfire(void);
void level_crouch(void);
void level_deflect(void);
void level_diamagnetism(void);
void level_dojo(void);
void level_downpour(void);
void level_dripp(void);
void level_dungeon(void);
void level_factory(void);
void level_final(void);
void level_fire(void);
void level_flappyGon(void);
void level_flocculation(void);
void level_fortress(void);
void level_furnace(void);
void level_gauntlet(void);
void level_gravitron(void);
void level_grenades(void);
void level_harpoon(void);
void level_heal(void);
void level_highrise(void);
void level_hold(void);
void level_house(void);
void level_interferometer(void);
void level_islands(void);
void level_jump(void);
void level_labs(void);
void level_lock(void);
void level_map(void);
void level_matterWave(void);
void level_mine(void);
void level_missile(void);
void level_movers(void);
void level_nailGun(void);
void level_ngon(void);
void level_null(void);
void level_office(void);
void level_pavilion(void);
void level_perplex(void);
void level_reactor(void);
void level_reservoir(void);
void level_rings(void);
void level_rooftops(void);
void level_ruins(void);
void level_run(void);
void level_satellite(void);
void level_sewers(void);
void level_shipwreck(void);
void level_shotGun(void);
void level_skyscrapers(void);
void level_stack(void);
void level_staircase(void);
void level_stereoMadness(void);
void level_stronghold(void);
void level_substructure(void);
void level_subway(void);
void level_superBall(void);
void level_superNgonBros(void);
void level_superstructure(void);
void level_testChamber(void);
void level_testing(void);
void level_throw(void);
void level_throwAt(void);
void level_tlinat(void);
void level_towers(void);
void level_trial(void);
void level_tunnel(void);
void level_turbine(void);
void level_unchartedCave(void);
void level_vats(void);
void level_vents(void);
void level_walk(void);
void level_warehouse(void);
void level_yingYang(void);

static void clear_input(void) { input = (Input){ 0 }; }

typedef struct { const char *name; void (*fn)(void); } MapEnt;

int main(void) {
    static const MapEnt maps[] = {
        { "HVAC", level_HVAC },
        { "LaunchSite", level_LaunchSite },
        { "ace", level_ace },
        { "aerie", level_aerie },
        { "archipelago", level_archipelago },
        { "basement", level_basement },
        { "buttonbutton", level_buttonbutton },
        { "cantilever", level_cantilever },
        { "clock", level_clock },
        { "coliseum", level_coliseum },
        { "commandeer", level_commandeer },
        { "corridor", level_corridor },
        { "crimsonTowers", level_crimsonTowers },
        { "crossfire", level_crossfire },
        { "crouch", level_crouch },
        { "deflect", level_deflect },
        { "diamagnetism", level_diamagnetism },
        { "dojo", level_dojo },
        { "downpour", level_downpour },
        { "dripp", level_dripp },
        { "dungeon", level_dungeon },
        { "factory", level_factory },
        { "final", level_final },
        { "fire", level_fire },
        { "flappyGon", level_flappyGon },
        { "flocculation", level_flocculation },
        { "fortress", level_fortress },
        { "furnace", level_furnace },
        { "gauntlet", level_gauntlet },
        { "gravitron", level_gravitron },
        { "grenades", level_grenades },
        { "harpoon", level_harpoon },
        { "heal", level_heal },
        { "highrise", level_highrise },
        { "hold", level_hold },
        { "house", level_house },
        { "interferometer", level_interferometer },
        { "islands", level_islands },
        { "jump", level_jump },
        { "labs", level_labs },
        { "lock", level_lock },
        { "map", level_map },
        { "matterWave", level_matterWave },
        { "mine", level_mine },
        { "missile", level_missile },
        { "movers", level_movers },
        { "nailGun", level_nailGun },
        { "ngon", level_ngon },
        { "null", level_null },
        { "office", level_office },
        { "pavilion", level_pavilion },
        { "perplex", level_perplex },
        { "reactor", level_reactor },
        { "reservoir", level_reservoir },
        { "rings", level_rings },
        { "rooftops", level_rooftops },
        { "ruins", level_ruins },
        { "run", level_run },
        { "satellite", level_satellite },
        { "sewers", level_sewers },
        { "shipwreck", level_shipwreck },
        { "shotGun", level_shotGun },
        { "skyscrapers", level_skyscrapers },
        { "stack", level_stack },
        { "staircase", level_staircase },
        { "stereoMadness", level_stereoMadness },
        { "stronghold", level_stronghold },
        { "substructure", level_substructure },
        { "subway", level_subway },
        { "superBall", level_superBall },
        { "superNgonBros", level_superNgonBros },
        { "superstructure", level_superstructure },
        { "testChamber", level_testChamber },
        { "testing", level_testing },
        { "throw", level_throw },
        { "throwAt", level_throwAt },
        { "tlinat", level_tlinat },
        { "towers", level_towers },
        { "trial", level_trial },
        { "tunnel", level_tunnel },
        { "turbine", level_turbine },
        { "unchartedCave", level_unchartedCave },
        { "vats", level_vats },
        { "vents", level_vents },
        { "walk", level_walk },
        { "warehouse", level_warehouse },
        { "yingYang", level_yingYang },
    };
    const int n = (int)(sizeof maps / sizeof maps[0]);
    int hiMap = 0, hiBody = 0, hiMob = 0, hiField = 0, hiCons = 0, hiVerts = 0;
    const char *wMap = "", *wBody = "", *wField = "", *wMob = "";

    /* load each map at the HARDEST settings: mob counts and debris scale
     * with difficulty, so measuring at difficulty 1 would understate. */
    for (int d = 0; d < 2; d++) {
        simulation.difficulty = d ? 60 : 5;
        simulation.difficultyMode = 2;
        for (int t = 0; t < 4; t++) {          /* several draws: maps randomise */
            for (int i = 0; i < n; i++) {
                tech_reset(); b_init(); powerups_init();
                world_clear(); mobs_reset(); levelFieldCount = 0;
                m_spawn(); clear_input();
                level.levelsCleared = d ? 25 : 5;
                maps[i].fn();
                if (world.nMap    > hiMap)   { hiMap = world.nMap;     wMap = maps[i].name; }
                if (world.nBodies > hiBody)  { hiBody = world.nBodies; wBody = maps[i].name; }
                if (mobCount      > hiMob)   { hiMob = mobCount;       wMob = maps[i].name; }
                if (levelFieldCount > hiField) { hiField = levelFieldCount; wField = maps[i].name; }
                if (bodyConsCount > hiCons)  { hiCons = bodyConsCount; }
                if (bodyConsCount >= MAX_BODY_CONS)
                    printf("  SATURATED body_cons: %s (%d)\n", maps[i].name, bodyConsCount);
                for (int k = 0; k < world.nMap; k++)
                    if (world.map[k].n > hiVerts) hiVerts = world.map[k].n;
            }
        }
    }
    /* Map loads alone never fill the bullet, power-up or mob-constraint
     * pools — those only grow during PLAY. Run each map for real cycles at
     * high difficulty with the player firing. */
    int hiBullet = 0, hiPowerUp = 0, hiMobCons = 0, hiDrawQ = 0, hiPairs = 0;
    const char *wBullet = "", *wMobCons = "";
    simulation.difficulty = 60;
    simulation.difficultyMode = 2;
    for (int i = 0; i < n; i++) {
        tech_reset(); b_init(); powerups_init();
        world_clear(); mobs_reset(); levelFieldCount = 0;
        m_spawn(); clear_input();
        level.levelsCleared = 25;
        maps[i].fn();
        /* give the player every gun so all bullet kinds get exercised */
        for (int g = 0; g < GUN_COUNT; g++) b_giveGuns(g, 4);
        input.fire = true;
        for (int c = 0; c < 240; c++) {
            m.fireCDcycle = 0;
            simulation.cycle++; m.cycle++;
            simulation_gravity();
            engine_update();
            mobs_loop();
            b_fire(); b_bulletDo(); b_bulletRemove();
            /* powerUps have no per-cycle loop in this port */
            simulation_run_ephemera();
            if (bulletCount   > hiBullet)  { hiBullet = bulletCount; wBullet = maps[i].name; }
            if (powerUpCount  > hiPowerUp) hiPowerUp = powerUpCount;
            if (mobConsCount  > hiMobCons) { hiMobCons = mobConsCount; wMobCons = maps[i].name; }
            if (drawQCount    > hiDrawQ)   hiDrawQ = drawQCount;
            if (matterPairCount > hiPairs) hiPairs = matterPairCount;
            /* sample WITHIN the frame, then clear as the renderer does —
             * otherwise drawQ accumulates forever and its "peak" is fiction. */
            dq_clear();
        }
        input.fire = false;
    }

    printf("maps measured      %d (x8 loads each, plus 240 play cycles)\n", n);
    printf("MAX_MAP_POLYS      peak %5d   (%s)   cap %d\n", hiMap, wMap, MAX_MAP_POLYS);
    printf("MAX_BODIES         peak %5d   (%s)   cap %d\n", hiBody, wBody, MAX_BODIES);
    printf("MAX_MOBS           peak %5d   (%s)   cap %d\n", hiMob, wMob, MAX_MOBS);
    printf("MAX_LEVEL_FIELDS   peak %5d   (%s)   cap %d\n", hiField, wField, MAX_LEVEL_FIELDS);
    printf("MAX_BODY_CONS      peak %5d   cap %d\n", hiCons, MAX_BODY_CONS);
    printf("MAX_POLY_VERTS     peak %5d   cap %d\n", hiVerts, MAX_POLY_VERTS);
    printf("--- play-only pools ---\n");
    printf("MAX_BULLETS        peak %5d   (%s)   cap %d\n", hiBullet, wBullet, MAX_BULLETS);
    printf("MAX_POWERUPS       peak %5d   cap %d\n", hiPowerUp, MAX_POWERUPS);
    printf("MAX_MOB_CONS       peak %5d   (%s)   cap %d\n", hiMobCons, wMobCons, MAX_MOB_CONS);
    printf("MAX_DRAW_QUEUE     peak %5d   cap %d\n", hiDrawQ, MAX_DRAW_QUEUE);
    printf("MATTER_MAX_PAIRS   peak %5d   cap %d\n", hiPairs, MATTER_MAX_PAIRS);
    return 0;
}
