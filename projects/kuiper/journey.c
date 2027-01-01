/*-------------------------------------------------------------------------
;  KUIPER BELT: the journey, stage by stage
;  (c) spellbound
--------------------------------------------------------------------------*/

#include "journey.h"

const Stage stages[STAGES] = {
    //                    stones, ices, irons, enemies
    {"Neptune",  30, 8,  {{1, 0, 0, NONE},    {1, 0, 0, NONE},    {1, 0, 0, SAUCERS}}},
    {"Pluto",    39, 8,  {{0, 1, 0, NONE},    {0, 1, 0, SAUCERS}, {1, 1, 0, SAUCERS}}},
    {"Haumea",   43, 10, {{1, 0, 0, SAUCERS}, {1, 1, 0, SAUCERS}, {2, 0, 0, BOTH}}},
    {"Makemake", 45, 10, {{0, 0, 2, SAUCERS}, {1, 0, 2, BOTH},    {1, 1, 2, BOTH}}},
    {"Eris",     68, 12, {{1, 0, 0, HUNTERS}, {1, 0, 2, BOTH},    {1, 1, 3, BOTH}}}
};
