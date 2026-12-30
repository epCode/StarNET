/* File: planetgen.h: what planetgen.c gives to planets.c */

#ifndef PLANETGEN_H
#define PLANETGEN_H

/* What a player has done on the other worlds: p_ptr->pdata[] */
#define PD_JOB	0
#define PD_JOB_STAGE	1
#define PD_JOB_COUNT	2
#define PD_JOB_OFFER	3
#define PD_JOBS_DONE	4
#define PD_GANG	5
#define PD_HEAT	6
#define PD_HEAT_TURN	7
#define PD_PIT	8
#define PD_PIT_PRIZE	9
#define PD_BET	10
#define PD_BET_FIGHT	11
#define PD_RELICS	12
#define PD_RELIC_PRIZE	13
#define PD_CRIMINALS	14
#define PD_CRIM_PRIZE	15
#define PD_TAXI	16
#define PD_HUNT	32	/* 5 x 3 */
#define PD_TOWN_HEAT	48	/* the militia on Tatooine is after you, in seconds */
#define PD_TOWN_TURN	49
#define PD_GANG_OUT	51	/* a gang has thrown you out: the next one wants money first */
#define PD_MURDER	50	/* one bit for each world where you have killed a citizen, until you die or a day is over */
#define PD_MURDER_TURN	52	/* when you killed the last one */

#define PG_MAX_SPOTS	32

/* pg_info[][] */
#define PG_KEEP		0x01	/* paths go around this */
#define PG_LOOT		0x02	/* things may lie here */
#define PG_MON		0x04	/* somebody lives here */
#define PG_IN		0x08	/* inside of a building */
#define PG_REACH	0x10	/* one can walk here */

/* What stands around the way into a dungeon */
#define ENT_CAVE	1
#define ENT_BUNKER	2
#define ENT_YARD	3
#define ENT_TREE	4
#define ENT_LODGE	5
#define ENT_TOWERS	6
#define ENT_HALL	7
#define ENT_SHAFT	8
#define ENT_PALACE	9
#define ENT_RUIN	10

typedef struct pg_spot pg_spot;
struct pg_spot {
	int y, x, y2, x2;
	int what;
};

extern u16b pg_map[MAX_HGT][MAX_WID];
extern byte pg_info[MAX_HGT][MAX_WID];
extern pg_spot pg_shops[PG_MAX_SPOTS], pg_houses[PG_MAX_SPOTS];
extern int pg_num_shops, pg_num_houses;

extern void pg_sector(int w, int lx, int ly, u32b world_seed, int town_type, int ent, int ex, int ey);
extern int pg_flood(int sy, int sx);

#endif
