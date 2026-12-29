/* File: music.c */

/* StarNET: Which music plays where.
 *
 * Every place has its own piece: all towns, landscapes and dungeons of all
 * worlds, the old temples, and most bosses. The numbers are the ones of
 * audio_bgm in lib/scpt/audio.lua, and lib/xtra/music/music.cfg says which file
 * belongs to them. If there is no file for the night, the piece of the day goes on.
 *
 * handle_music() in util.c asks the functions here. The fights are here only.
 */

#define SERVER
#include "angband.h"

#ifdef USE_SOUND_2010

/* The first number of each kind */
#define MUS_TEMPLE		248	/* + 1 = Jedi, + 2 = Sith */
#define MUS_PLANET_TOWN		252	/* two for each: day, night */
#define MUS_PLANET_DUNGEON	282
#define MUS_ENDOR		305
#define MUS_KASHYYYK		310
#define MUS_MUSTAFAR		315
#define MUS_CORUSCANT		321	/* two for each: day, night */

/* Fights */
#define MUS_NAMED	40
#define MUS_MASTER	41
#define MUS_LIEUTENANT	42
#define MUS_FETT	43
#define MUS_GOURD	55
#define MUS_CLAUS	67
#define MUS_TRIAL	338
#define MUS_PIT		364
#define MUS_CRIMINAL	365

/* Victories */
#define MUS_WON_MASTER		90
#define MUS_WON_FETT		91
#define MUS_WON_VADER		92
#define MUS_WON_GREAT		100
#define MUS_WON_LIEUTENANT	101
#define MUS_WON_LIEUTENANTS	102
#define MUS_WON_GOURD		248

/* Which fight is more important? The higher one keeps its music. */
#define FIGHT_NAMED		1
#define FIGHT_GROUP		2
#define FIGHT_LEGEND		3
#define FIGHT_MASTER		4
#define FIGHT_LIEUTENANT	5
#define FIGHT_FESTIVAL		6
#define FIGHT_FETT		7

/* The music for an ordinary enemy with a name ends when you have not seen him for so many seconds */
#define FIGHT_NAMED_TIME	10
/* .. and so long does a victory last */
#define VICTORY_TIME		40

typedef struct fight {
	int r_idx, music, won, rank;
} fight;

static const fight fights[] = {
	{954, 238, 247, FIGHT_LIEUTENANT},	/* Bib Fortuna */
	{953, 237, 246, FIGHT_LIEUTENANT},	/* Rancor */
	{952, 236, 245, FIGHT_LIEUTENANT},	/* Bossk */
	{951, 235, 244, FIGHT_LIEUTENANT},	/* Dengar */
	{949, 233, 242, FIGHT_LIEUTENANT},	/* IG-88 */
	{948, 232, 241, FIGHT_LIEUTENANT},	/* Greedo */
	{947, 231, 240, FIGHT_LIEUTENANT},	/* Zuckuss */
	{946, 230, 239, FIGHT_LIEUTENANT},	/* Salacious Crumb */
	{1166, 335, 0, FIGHT_LEGEND},	/* General Grievous */
	{819, 336, 0, FIGHT_LEGEND},	/* Count Dooku */
	{818, 337, 0, FIGHT_LEGEND},	/* Darth Maul */
	{1074, 201, 225, FIGHT_LEGEND},	/* Mace Windu */
	{873, 182, 206, FIGHT_MASTER},	/* Slug Queen */
	{1006, 187, 211, FIGHT_MASTER},	/* Womp Rat King */
	{177, 192, 216, FIGHT_MASTER},	/* Botched Experiment */
	{1007, 183, 207, FIGHT_MASTER},	/* Vorta */
	{1155, 193, 217, FIGHT_MASTER},	/* Saen */
	{373, 184, 208, FIGHT_MASTER},	/* A'Yark */
	{468, 185, 209, FIGHT_MASTER},	/* Thorwing */
	{990, 186, 210, FIGHT_MASTER},	/* Ulgo the Black */
	{1029, 199, 223, FIGHT_MASTER},	/* Sebulba */
	{872, 190, 214, FIGHT_MASTER},	/* Walker of the Old Mines */
	{735, 197, 221, FIGHT_MASTER},	/* Commander in Yellow */
	{517, 195, 219, FIGHT_MASTER},	/* Dianoga */
	{980, 189, 213, FIGHT_MASTER},	/* Ar-Phaz */
	{730, 198, 222, FIGHT_MASTER},	/* Baff */
	{1034, 188, 212, FIGHT_MASTER},	/* Moff Jerjer */
	{789, 194, 218, FIGHT_MASTER},	/* T'ron */
	{697, 196, 220, FIGHT_MASTER},	/* Golden Krayt */
	{754, 191, 215, FIGHT_MASTER},	/* Heart of the Sarlacc */
	{1272, 339, 0, FIGHT_MASTER},	/* Gorax */
	{1273, 340, 0, FIGHT_MASTER},	/* Colonel Dyer */
	{1274, 341, 0, FIGHT_MASTER},	/* Tempest 1 */
	{839, 342, 0, FIGHT_MASTER},	/* Commander Igar */
	{808, 343, 0, FIGHT_MASTER},	/* Webweaver Queen */
	{1275, 344, 0, FIGHT_MASTER},	/* Ninth Sister */
	{1276, 345, 0, FIGHT_MASTER},	/* Grand Moff Tolruck */
	{1277, 346, 0, FIGHT_MASTER},	/* Garnac */
	{1278, 347, 0, FIGHT_MASTER},	/* Great Lava Eel */
	{1279, 348, 0, FIGHT_MASTER},	/* Ziton Moj */
	{1280, 349, 0, FIGHT_MASTER},	/* Black Bishop */
	{831, 350, 0, FIGHT_MASTER},	/* Grand Inquisitor */
	{857, 351, 0, FIGHT_MASTER},	/* Darth Momin */
	{1281, 352, 0, FIGHT_MASTER},	/* Rogue Foreman Droid */
	{1282, 353, 0, FIGHT_MASTER},	/* Lom Pyke */
	{1283, 354, 0, FIGHT_MASTER},	/* Museum Security Droid */
	{1284, 355, 0, FIGHT_MASTER},	/* Moralo Eval */
	{856, 356, 0, FIGHT_MASTER},	/* General Veers */
	{1285, 357, 0, FIGHT_MASTER},	/* Major Partagaz */
	{1286, 358, 0, FIGHT_MASTER},	/* Fifth Brother */
	{851, 359, 0, FIGHT_MASTER},	/* Grand Admiral Thrawn */
	{1287, 360, 0, FIGHT_MASTER},	/* Cloned Zillo Beast */
	{1288, 361, 0, FIGHT_MASTER},	/* Mas Amedda */
	{1289, 362, 0, FIGHT_MASTER},	/* Sly Moore */
	{1290, 363, 0, FIGHT_MASTER},	/* Emperor Palpatine */
	{0, 0, 0, 0}
};

static const fight *find_fight(int r_idx) {
	int i;

	for (i = 0; fights[i].r_idx; i++) if (fights[i].r_idx == r_idx) return(&fights[i]);
	return(NULL);
}

/* What plays if a boss has no piece of his own */
static int rank_music(int rank) {
	switch (rank) {
	case FIGHT_LIEUTENANT: return(MUS_LIEUTENANT);
	case FIGHT_MASTER: return(MUS_MASTER);
	case FIGHT_GROUP: case FIGHT_LEGEND: return(MUS_NAMED);
	}
	return(-1);
}

/* Which music belongs to a fight against this one? Returns how important it is, 0 = none at all. */
static int fight_music(int Ind, int m_idx, int *music) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	monster_race *r_ptr = race_inf(m_ptr);
	const fight *f;
	int r_idx = m_ptr->r_idx;

	/* These two are not unique */
	if (r_idx == RI_PUMPKIN) { *music = MUS_GOURD; return(FIGHT_FESTIVAL); }
	if (r_idx == RI_SANTA1 || r_idx == RI_SANTA2) { *music = MUS_CLAUS; return(FIGHT_FESTIVAL); }
	/* The trial of a Jedi or a Sith */
	if ((r_idx == RI_DARKLING && p_ptr->pclass == CLASS_JEDI) || (r_idx == RI_CANDLEBEARER && p_ptr->pclass == CLASS_SITH)) {
		if (p_ptr->ptrait || p_ptr->r_killed[r_idx] || p_ptr->max_plv >= 20) return(0);
		*music = MUS_TRIAL;
		return(FIGHT_GROUP);
	}

	if (!(r_ptr->flags1 & RF1_UNIQUE) || npc_peace(Ind, m_idx)) return(0);
	if (r_idx == RI_SAURON) { *music = MUS_FETT; return(FIGHT_FETT); }
	if ((f = find_fight(r_idx))) { *music = f->music; return(f->rank); }
	if (r_ptr->flags7 & RF7_NAZGUL) { *music = MUS_LIEUTENANT; return(FIGHT_LIEUTENANT); }
	if (r_ptr->flags8 & RF8_FINAL_GUARDIAN) { *music = MUS_MASTER; return(FIGHT_MASTER); }
	if (r_idx >= RI_PIT_FIRST && r_idx < RI_PIT_FIRST + NUM_PIT) { *music = MUS_PIT; return(FIGHT_GROUP); }
	if (r_idx >= RI_CRIMINAL_FIRST && r_idx < RI_CRIMINAL_FIRST + NUM_CRIMINALS) { *music = MUS_CRIMINAL; return(FIGHT_GROUP); }
	*music = MUS_NAMED;
	return(FIGHT_NAMED);
}

/* This one is in plain view (called again and again while he is) */
void music_fight(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	int music, rank, now = p_ptr->music_monster >= 0 ? p_ptr->music_rank : 0;

	if (p_ptr->music_monster == -2 || p_ptr->ghost) return;
	if (!(rank = fight_music(Ind, m_idx, &music))) return;
	/* Nobody plays drums while you sneak past somebody who sleeps */
	if (rank == FIGHT_NAMED && m_ptr->csleep) return;

	if (now && p_ptr->music_monster == music) {
		p_ptr->music_level = MAX(p_ptr->music_level, m_ptr->level);
		if (rank == FIGHT_NAMED) p_ptr->music_until = turn + cfg.fps * FIGHT_NAMED_TIME;
		return;
	}
	/* Two at once: only the more important one, or it goes back and forth all the time */
	if (rank < now || (rank == now && m_ptr->level <= p_ptr->music_level)) return;

	p_ptr->music_monster = music;
	p_ptr->music_rank = rank;
	p_ptr->music_level = m_ptr->level;
	p_ptr->music_until = rank == FIGHT_NAMED ? turn + cfg.fps * FIGHT_NAMED_TIME : 0;
	Send_music(Ind, music, rank_music(rank), -1);
}

/* Is a fight going on? Then its music is more important than the one of the place. */
bool music_fighting(int Ind) {
	player_type *p_ptr = Players[Ind];

	if (p_ptr->music_monster < 0 || p_ptr->ghost) return(FALSE);
	Send_music(Ind, p_ptr->music_monster, rank_music(p_ptr->music_rank), -1);
	return(TRUE);
}

/* Somebody was killed: The fight is over, and there may be something to celebrate. */
void music_fight_won(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind], *q_ptr;
	monster_type *m_ptr = &m_list[m_idx];
	const fight *f = find_fight(m_ptr->r_idx);
	int i, k, music, rank, won, won2;

	for (i = 1; i <= NumPlayers; i++) {
		q_ptr = Players[i];
		if (q_ptr->ghost || !inarea(&p_ptr->wpos, &q_ptr->wpos)) continue;
		if (!(rank = fight_music(i, m_idx, &music))) {
			/* The trial counts as passed by now */
			if (q_ptr->music_monster != MUS_TRIAL || (m_ptr->r_idx != RI_DARKLING && m_ptr->r_idx != RI_CANDLEBEARER)) continue;
			music = MUS_TRIAL;
		}
		if (q_ptr->music_monster == music) {
			q_ptr->music_monster = -1;
			q_ptr->music_until = 0;
			handle_music(i);
		}
		/* A worse one is still there, or you are on the floor of Jabba or Vader */
		if (q_ptr->music_monster != -1) continue;
		/* Only for those who had something to do with it */
		if (i != Ind && rank != FIGHT_FETT && rank != FIGHT_FESTIVAL
		    && !los(&p_ptr->wpos, q_ptr->py, q_ptr->px, m_ptr->fy, m_ptr->fx)
		    && (!p_ptr->party || p_ptr->party != q_ptr->party)) continue;

		won = f && f->won ? f->won : -1;
		won2 = -1;
		switch (rank) {
		case FIGHT_FETT: won = MUS_WON_FETT; break;
		case FIGHT_FESTIVAL:
			if (m_ptr->r_idx != RI_PUMPKIN) continue;
			won = MUS_WON_GOURD; break;
		case FIGHT_LIEUTENANT:
			won2 = MUS_WON_LIEUTENANTS;
			for (k = 0; fights[k].r_idx; k++)
				if (fights[k].rank == FIGHT_LIEUTENANT && q_ptr->r_killed[fights[k].r_idx] != 1) won2 = MUS_WON_LIEUTENANT;
			break;
		case FIGHT_MASTER: won2 = MUS_WON_MASTER; break;
		default:
			if (race_inf(m_ptr)->level < 98) continue;
			won2 = MUS_WON_GREAT;
		}
		if (won == -1) { won = won2; won2 = -1; }
		Send_music(i, won, won2, -1);
		q_ptr->music_until = turn + cfg.fps * VICTORY_TIME;
	}
}

/* Which temple are you in? 0 = none, 1 = Jedi, 2 = Sith */
static int in_temple(player_type *p_ptr) {
	struct dun_level *l_ptr;
	cave_type **zcave;

	if (!p_ptr->wpos.wz || !(l_ptr = getfloor(&p_ptr->wpos)) || !l_ptr->temple || !(zcave = getcave(&p_ptr->wpos))) return(0);
	if (p_ptr->px < l_ptr->temple_x1 || p_ptr->px > l_ptr->temple_x2 || p_ptr->py < l_ptr->temple_y1 || p_ptr->py > l_ptr->temple_y2) return(0);
	if (!(zcave[p_ptr->py][p_ptr->px].info & CAVE_ICKY)) return(0);
	return((l_ptr->temple & 1) ? 1 : 2);
}

bool music_temple(int Ind) {
	player_type *p_ptr = Players[Ind];

	if (!(p_ptr->music_temple = in_temple(p_ptr))) return(FALSE);
	Send_music(Ind, MUS_TEMPLE + p_ptr->music_temple, -1, -1);
	return(TRUE);
}

/* Called each turn: Did something begin or end that nobody else notices? */
void music_turn(int Ind) {
	player_type *p_ptr = Players[Ind];
	bool change = FALSE;

	if (p_ptr->music_start) return;
	if (p_ptr->music_until && turn >= p_ptr->music_until) {
		p_ptr->music_until = 0;
		if (p_ptr->music_monster >= 0) p_ptr->music_monster = -1;
		change = TRUE;
	}
	if (in_temple(p_ptr) != p_ptr->music_temple) {
		p_ptr->music_temple = 0;
		change = TRUE;
	}
	if (change) handle_music(Ind);
}

/* The towns of the other worlds. Returns the piece of the day, the one for the night comes next. */
int music_planet_town(int town_type) {
	if (town_type < TOWN_PLANET_FIRST || town_type > TOWN_PLANET_LAST) return(-1);
	return(MUS_PLANET_TOWN + (town_type - TOWN_PLANET_FIRST) * 2);
}

/* .. their dungeons .. */
int music_planet_dungeon(int type) {
	if (!planet_dungeon(type)) return(-1);
	return(MUS_PLANET_DUNGEON + type - DI_PLANET_FIRST);
}

/* .. and what lies between them */
bool music_planet_wild(int Ind) {
	player_type *p_ptr = Players[Ind];
	int world = world_at(&p_ptr->wpos), day, land = -1;

	switch (wild_info[p_ptr->wpos.wy][p_ptr->wpos.wx].type) {
	case WILD_END_MEADOW: land = MUS_ENDOR + 2; break;
	case WILD_END_RIVER: case WILD_END_LAKE: land = MUS_ENDOR + 3; break;
	case WILD_END_HILLS: land = MUS_ENDOR + 4; break;
	case WILD_KAS_SHADOW: land = MUS_KASHYYYK + 2; break;
	case WILD_KAS_BEACH: case WILD_KAS_SEA: land = MUS_KASHYYYK + 3; break;
	case WILD_KAS_MARSH: land = MUS_KASHYYYK + 4; break;
	case WILD_MUS_LAVA: land = MUS_MUSTAFAR + 2; break;
	case WILD_MUS_VOLCANO: land = MUS_MUSTAFAR + 3; break;
	case WILD_MUS_CANYON: land = MUS_MUSTAFAR + 4; break;
	case WILD_MUS_RIVER: land = MUS_MUSTAFAR + 5; break;
	}
	switch (world) {
	case WORLD_ENDOR: day = MUS_ENDOR; break;
	case WORLD_KASHYYYK: day = MUS_KASHYYYK; break;
	case WORLD_MUSTAFAR: day = MUS_MUSTAFAR; break;
	case WORLD_CORUSCANT:
		land = wild_info[p_ptr->wpos.wy][p_ptr->wpos.wx].type;
		day = MUS_CORUSCANT + (land >= WILD_COR_HOMES && land <= WILD_COR_NIGHT ? (land - WILD_COR_HOMES) * 2 : 0);
		land = -1;
		break;
	default: return(FALSE);
	}
	if (land != -1) Send_music(Ind, land, night_surface ? day + 1 : day, night_surface ? day : day + 1);
	else Send_music(Ind, night_surface ? day + 1 : day, night_surface ? day : day + 1, -1);
	return(TRUE);
}

/* Bars and clinics have music of their own. Returns -1 for any other store. */
int music_store(int store) {
	switch (store) {
	case STORE_TEMPLE: case STORE_TEMPLE_DUN: return(86);
	case STORE_OUTLANDER: return(366);
	case STORE_79S: return(367);
	case STORE_SABACC: return(368);
	case STORE_DAWN: return(369);
	case STORE_DEX: return(370);
	case STORE_BLACK_SUN_DEN: return(371);
	case STORE_PYKE: return(372);
	}
	return(-1);
}

#endif
