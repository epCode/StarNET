/* File: npc.h: people who are not enemies. See npc.c, and lib/game/npc_info.txt
 * for the list of who lives where and what they say.
 */

#ifndef NPC_H
#define NPC_H

/* What kind of person is this? */
#define NPC_NONE	0
#define NPC_ENEMY	1	/* attacks players, like any other monster */
#define NPC_CITIZEN	2	/* minds his own business, talks, runs away from trouble */
#define NPC_VENDOR	3	/* a citizen who also buys and sells */
#define NPC_FIGHTER	4	/* helps against enemies nearby */
#define NPC_POLICE	5	/* the same, but comes after you if you are wanted */

/* Places with a population of their own. The names are in npc.c, in the same order. */
#define NPC_AT_HOMES		0	/* the surface of Coruscant.. */
#define NPC_AT_TOWERS		1
#define NPC_AT_PARK		2
#define NPC_AT_PADS		3
#define NPC_AT_NIGHT		4
#define NPC_AT_INDUSTRY		5
#define NPC_AT_SLUMS		6
#define NPC_AT_PORT		7	/* ..its districts with stores.. */
#define NPC_AT_COCO		8
#define NPC_AT_USCRU		9
#define NPC_AT_SENATE		10
#define NPC_AT_FINANCIAL	11
#define NPC_AT_WORKS		12
#define NPC_AT_1313		13
#define NPC_AT_MONUMENT		14
#define NPC_AT_JEDI		15
#define NPC_AT_ANCHORHEAD	16	/* ..the towns of Tatooine.. */
#define NPC_AT_TOSCHE		17
#define NPC_AT_EISLEY		18
#define NPC_AT_JAWAS		19
#define NPC_AT_ESPA		20
#define NPC_AT_DESERT		21	/* ..and the sand around them */
#define NPC_PLACES		22

/* Jobs: planetgen.c says "a musician stands here", npc.c finds one */
#define CAST_VENDOR	1
#define CAST_MUSICIAN	2
#define CAST_DANCER	3
#define CAST_POLICE	4
#define CAST_GANG	5
#define CAST_BOSS	6	/* a tougher criminal */
#define CAST_GUEST	7	/* somebody in a bar, a waiting room, an audience */
#define CAST_WORKER	8
#define CAST_MEDIC	9
#define CAST_PATIENT	10
#define CAST_SCHOLAR	11
#define CAST_RICH	12
#define CAST_PRISONER	13
#define CAST_RACER	14
#define CAST_FIGHTER	15	/* a contestant in a street fight */
#define CAST_DROID	16
#define CAST_COOK	17
#define CAST_VERMIN	18
#define CAST_PILOT	19
#define CAST_EOPIE	20	/* no person: an animal in a stable */
#define NUM_CAST	21

typedef struct pg_role pg_role;
struct pg_role { byte y, x, who; };
#define PG_MAX_CAST	160
extern pg_role pg_cast[PG_MAX_CAST];
extern int pg_num_cast;

#endif
