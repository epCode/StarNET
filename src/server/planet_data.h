/* Written by a script (maps, towns, dungeons and monsters of the other worlds) */

#ifndef PLANET_DATA_H
#define PLANET_DATA_H

typedef struct planet_town planet_town;
struct planet_town { byte world, type, x, y, level; };
typedef struct planet_dun planet_dun;
struct planet_dun { byte world, type, x, y, ent, ex, ey; };
typedef struct planet_mon planet_mon;
struct planet_mon { s16b r_idx; u32b places; };
typedef struct planet_boss planet_boss;
struct planet_boss { byte type, level; s16b r_idx; };
typedef struct planet_criminal planet_criminal;
struct planet_criminal { s16b r_idx; s32b reward; byte area; cptr crime; };

extern const char *planet_maps[4][30];
extern planet_town planet_towns[];
extern planet_dun planet_dungeons[];
extern byte planet_town_stores[][12];
extern planet_mon planet_monsters[];
extern planet_boss planet_bosses[];
extern byte planet_kinds[];
extern planet_criminal planet_criminals[];

#endif
