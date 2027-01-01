/*-------------------------------------------------------------------------
;  The levels: what the rover meets between two stations
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "levels.h"

// A drifter that finds two others in the sky does not come. A hunter is there for 172 dots of the way,
// the others for 340, if they are not shot.
// Free ground in dots, a multiple of 4. The first one counts from the left edge of the screen. The
// station needs 140 at least: then the last obstacle is behind the rover when the station takes over.
#define CRATER(aGap, aWidth)    {(aGap) / 4, EVENT_CRATER | (aWidth)}
#define ROCK(aGap, aWidth)      {(aGap) / 4, EVENT_ROCK | (aWidth)}
#define HARD_ROCK(aGap, aWidth) {(aGap) / 4, EVENT_ROCK | EVENT_HARD | (aWidth)}
#define SAUCER(aGap)            {(aGap) / 4, EVENT_DRIFTER | DRIFTER_SAUCER}
#define CRAB(aGap)              {(aGap) / 4, EVENT_DRIFTER | DRIFTER_CRAB}
#define HUNTER(aGap)            {(aGap) / 4, EVENT_DRIFTER | DRIFTER_HUNTER}
#define MINER(aGap)             {(aGap) / 4, EVENT_DRIFTER | DRIFTER_MINER}
#define STATION(aGap)           {(aGap) / 4, EVENT_STATION}

// Jump: single craters, then groups where the ground between them has to be hit. The last one needs
// the jets.
static const Event craters[] = {
    CRATER(280, 8), CRATER(148, 10), CRATER(132, 15), CRATER(128, 20), CRATER(128, 24),
    CRATER(140, 12), CRATER(52, 12),
    CRATER(140, 20), CRATER(40, 20),
    CRATER(140, 32),
    CRATER(140, 15), CRATER(44, 15), CRATER(44, 15),
    CRATER(180, 56), STATION(140),
};

// Jump or shoot: the same with rocks. Hard cores come in three steps: only a core, which
// has to be jumped, then with a soft part in front to wear down, at last with a long one.
static const Event rocks[] = {
    ROCK(280, 8), ROCK(148, 12), ROCK(132, 16),
    HARD_ROCK(140, 16),
    ROCK(140, 8), ROCK(64, 8),
    ROCK(140, 20),
    ROCK(140, 12), ROCK(60, 12),
    HARD_ROCK(140, 32),
    ROCK(140, 8), ROCK(60, 8), ROCK(60, 16),
    HARD_ROCK(180, 48), STATION(140),
};

// Use the jets: wide craters from the start, then in groups
static const Event canyons[] = {
    CRATER(280, 24), CRATER(140, 40), CRATER(140, 32), CRATER(40, 24),
    CRATER(160, 56),
    CRATER(140, 24), CRATER(36, 24), CRATER(36, 24),
    CRATER(160, 48), CRATER(52, 32),
    CRATER(160, 60),
    CRATER(160, 32), CRATER(32, 32), CRATER(60, 56), STATION(140),
};

// Dodge and shoot up: saucers one by one, at last two at the same time
static const Event saucers[] = {
    SAUCER(280), SAUCER(240), SAUCER(220), CRATER(160, 10), SAUCER(120), SAUCER(200),
    CRATER(160, 12), SAUCER(120), SAUCER(120), STATION(280),
};

// Craters and rocks: land and shoot, at last a crater right in front of a core
static const Event mixed[] = {
    CRATER(280, 15), ROCK(140, 12), CRATER(132, 24),
    HARD_ROCK(140, 16),
    ROCK(140, 8), CRATER(60, 12),
    CRATER(140, 20), ROCK(64, 8),
    CRATER(160, 40),
    HARD_ROCK(160, 40),
    CRATER(140, 15), CRATER(44, 15), ROCK(68, 8),
    CRATER(180, 32), HARD_ROCK(72, 16), STATION(140),
};

// Craters and saucers: the bombs come closer and closer to the take-off
static const Event raid[] = {
    CRATER(280, 15), SAUCER(60), CRATER(232, 20), SAUCER(40), CRATER(200, 24), SAUCER(40),
    CRATER(52, 12), CRATER(180, 32), SAUCER(60), CRATER(120, 15), SAUCER(80), CRATER(40, 20),
    CRATER(160, 15), CRATER(44, 15), SAUCER(60), SAUCER(80), CRATER(160, 48), STATION(280),
};

// Hunters: first alone, then their bombs meet craters and rocks
static const Event hunters[] = {
    HUNTER(240), HUNTER(200), CRATER(220, 20), HUNTER(40), ROCK(180, 12), HUNTER(60), HARD_ROCK(120, 16),
    CRATER(140, 15), CRATER(44, 15), HUNTER(40), SAUCER(60), ROCK(180, 16), HUNTER(60), CRATER(100, 24),
    HUNTER(60), HUNTER(80), HARD_ROCK(160, 32), HUNTER(20), CRATER(160, 48), STATION(200),
};

// Rocks and crabs: first the crabs alone, then the rocks come closer to their bombs
static const Event crabs[] = {
    CRAB(240), CRAB(240), ROCK(240, 12), CRAB(60), ROCK(220, 16), HARD_ROCK(140, 16),
    CRAB(20), ROCK(160, 8), ROCK(64, 8), CRAB(60), HARD_ROCK(180, 32), CRAB(40), SAUCER(60),
    ROCK(200, 12), CRAB(60), CRAB(48), HARD_ROCK(200, 16), STATION(200),
};

// Miners: they blow craters between the rocks, at last two in a row in front of a core
static const Event miners[] = {
    MINER(240), MINER(140), ROCK(200, 12), MINER(20), ROCK(180, 16), ROCK(64, 8), SAUCER(20),
    MINER(60), HARD_ROCK(180, 16), MINER(100), MINER(100), HARD_ROCK(180, 32), SAUCER(40),
    MINER(100), ROCK(180, 12), ROCK(60, 12), MINER(80), MINER(100), HARD_ROCK(180, 40), STATION(200),
};

// Everything so far
static const Event everything[] = {
    CRATER(260, 24), CRAB(40), ROCK(160, 16), MINER(20), HARD_ROCK(180, 32), HUNTER(40),
    CRATER(100, 20), CRATER(40, 20), CRAB(40), CRATER(140, 48), SAUCER(20), ROCK(180, 16),
    ROCK(60, 12), MINER(20), CRATER(180, 32), HUNTER(40), CRAB(100), HARD_ROCK(100, 16),
    MINER(20), CRATER(180, 56), CRAB(20), CRATER(140, 32), HARD_ROCK(72, 16), STATION(200),
};

// A rest: groups of craters with a steady beat
static const Event beat[] = {
    CRATER(260, 20), CRATER(44, 20), CRATER(44, 20),
    CRATER(140, 24), CRATER(40, 24), CRATER(40, 24), CRATER(40, 24), SAUCER(60),
    CRATER(180, 32), CRATER(32, 32), CRATER(32, 32),
    ROCK(140, 8), ROCK(56, 8), ROCK(56, 8), ROCK(56, 8), SAUCER(60),
    CRATER(180, 48),
    CRATER(140, 20), CRATER(44, 32), CRATER(32, 24), CRATER(40, 56), STATION(140),
};

// A hunter overtakes a saucer: two bombs shortly after each other. From here on there are two more
// hurdles: a core right behind a crater, one jump for both, and core, crater, wide rock: the core
// takes the shots, the rock is too wide for a jump, so land, shoot at once and jump.
static const Event pairs[] = {
    SAUCER(220), HUNTER(100), CRATER(180, 20), HARD_ROCK(4, 16), SAUCER(20), HUNTER(88), ROCK(160, 12),
    ROCK(52, 16), CRATER(60, 24), SAUCER(20), HUNTER(88), CRATER(100, 24), HARD_ROCK(52, 16),
    HUNTER(20), HARD_ROCK(120, 16), CRATER(52, 32), ROCK(56, 48), SAUCER(20), HUNTER(100),
    CRATER(80, 32), CRATER(60, 24), HARD_ROCK(140, 16), CRATER(52, 20), HARD_ROCK(4, 16), SAUCER(20),
    HUNTER(88), CRATER(120, 48), STATION(200),
};

// Hard cores in tight groups and next to craters: shoot, jump, land in between
static const Event cores[] = {
    HARD_ROCK(260, 16), HARD_ROCK(52, 16), HARD_ROCK(52, 16), HUNTER(20),
    CRATER(140, 24), HARD_ROCK(4, 16), CRATER(60, 24),
    HARD_ROCK(140, 16), CRATER(52, 32), ROCK(52, 56), HARD_ROCK(100, 16), SAUCER(20),
    HARD_ROCK(120, 40), HARD_ROCK(64, 24), HUNTER(20),
    HARD_ROCK(120, 16), HARD_ROCK(48, 16), HARD_ROCK(48, 16), HARD_ROCK(48, 16),
    CRATER(140, 56), HARD_ROCK(48, 16), HUNTER(20),
    CRATER(120, 32), HARD_ROCK(44, 16), CRATER(48, 20), HARD_ROCK(4, 16), HUNTER(20),
    HARD_ROCK(140, 48), HARD_ROCK(60, 16), CRATER(52, 40), ROCK(52, 56), STATION(140),
};

// Wide craters under bombs, most of them in pairs and for the jets
static const Event jets[] = {
    CRATER(240, 48), SAUCER(20), CRATER(140, 56), CRAB(44), CRATER(16, 48), HUNTER(20), CRATER(140, 56),
    CRAB(20), CRATER(140, 56), CRATER(52, 40), SAUCER(40), CRATER(140, 60), HUNTER(60), CRATER(80, 48),
    CRATER(40, 32), CRAB(40), CRATER(120, 60), SAUCER(60), CRAB(60), HUNTER(40), CRATER(80, 56),
    CRATER(60, 48), HUNTER(20), HUNTER(64), SAUCER(40), HARD_ROCK(16, 16), CRATER(52, 48), ROCK(52, 56),
    CRAB(128), CRATER(12, 60), CRATER(52, 56), STATION(140),
};

// Crabs from behind, miners from ahead, hunters in between
static const Event pincers[] = {
    MINER(220), CRAB(180), CRATER(180, 24), HARD_ROCK(4, 16), CRAB(20), MINER(100), ROCK(200, 16),
    ROCK(56, 16), MINER(20), HUNTER(44), CRAB(56), HARD_ROCK(180, 16), CRATER(52, 32), HUNTER(8),
    ROCK(44, 48), CRAB(20), MINER(100), HUNTER(60), HARD_ROCK(140, 32), MINER(20), HUNTER(52), CRAB(48),
    CRATER(180, 48), CRATER(52, 24), CRAB(20), MINER(100), HARD_ROCK(200, 16), CRATER(52, 24),
    HARD_ROCK(4, 16), STATION(200),
};

// All hell breaks loose: up to three drifters at the same time
static const Event finale[] = {
    CRATER(240, 32), CRATER(32, 32), CRAB(20), HUNTER(60), HARD_ROCK(100, 32), CRATER(60, 24),
    MINER(20), HUNTER(80), CRAB(60), ROCK(100, 16), ROCK(56, 16), SAUCER(20), HUNTER(60),
    CRATER(80, 56), CRATER(60, 32), CRAB(20), HARD_ROCK(100, 16), CRATER(52, 32), ROCK(48, 56),
    HUNTER(20), HUNTER(60), SAUCER(68), CRATER(12, 48), SAUCER(20), CRAB(60), CRATER(80, 56),
    HARD_ROCK(52, 16), MINER(20), HUNTER(100), HUNTER(60), HARD_ROCK(80, 40), CRAB(20), SAUCER(60),
    CRATER(80, 24), HARD_ROCK(4, 16), HUNTER(20), HARD_ROCK(100, 16), CRATER(44, 24), HUNTER(20),
    CRAB(40), SAUCER(96), CRATER(4, 60), HUNTER(20), CRATER(28, 56), HARD_ROCK(52, 16), CRATER(52, 24),
    HARD_ROCK(4, 16), STATION(200),
};

const Level levels[] = {
    {"Mind the gap", craters, FALSE, 2},
    {"Rocky road", rocks, FALSE, 2},
    {"Canyon run", canyons, TRUE, 2},
    {"Not alone", saucers, FALSE, 2},
    {"Mixed ground", mixed, TRUE, 2},
    {"Bombs and craters", raid, FALSE, 2},
    {"Hunting ground", hunters, TRUE, 2},
    {"Crab season", crabs, FALSE, 2},
    {"Minefield", miners, FALSE, 2},
    {"Halfway", everything, TRUE, 2},
    {"Steady beat", beat, FALSE, 2},
    {"Double trouble", pairs, TRUE, 2},
    {"Hard core", cores, FALSE, 2},
    {"Jet stream", jets, TRUE, 3},
    {"Pincers", pincers, FALSE, 3},
    {"The last station", finale, FALSE, 3},
};

const UCHAR levelCount = sizeof levels / sizeof levels[0];
