/* File: npc.c
 *
 * StarNET: people who are not enemies.
 *
 * Everybody in the game is a "monster" from r_info.txt. This file gives some of
 * them a role on top of that: citizens, street vendors, friendly fighters and
 * the police. The list is lib/game/npc_info.txt: who they are, where they live,
 * what they say and what they sell. New people only need an entry there.
 *
 * The rest of the game asks these questions:
 *
 *   npc_role(r_idx)		what kind of person is this?
 *   npc_friend(Ind, m_idx)	is he at peace with this player?
 *   npc_peace(Ind, m_idx)	the same, or a member of the player's own gang
 *   npc_spared(Ind, m_idx)	at peace, and the player does not aim at him on purpose
 *
 * and tells it what happens:
 *
 *   npc_act(m_idx)		his turn. FALSE: he acts like any other monster
 *   npc_bump(Ind, m_idx)	a player walks into him
 *   npc_provoke(Ind, m_idx)	a player wants to attack him
 *   npc_hurt(Ind, m_idx, dead)	a player has hurt or killed him
 *   npc_share(m_idx)		how much of a kill is the player's own work, in percent
 *   npc_forgive(Ind, died)	the player has died, or has killed nobody for a day: everything is forgotten
 *   npc_populate(wpos)	fill a town of Tatooine or its surroundings with people
 *
 * Only what is in the status flags and in extra, extra2 and extra3 is saved.
 * Who is angry at whom is forgotten when the server restarts.
 */

#define SERVER

#include "angband.h"
#include "planetgen.h"
#include "npc.h"

#define MAX_NPC_KINDS	400
#define MAX_NPC_LINES	3000
#define MAX_NPC_SETS	80
#define MAX_NPC_WARES	400
#define NPC_SETS	4	/* sets of sentences for each kind */
#define NPC_OFFERS	4	/* things that a vendor has */
#define NPC_STALLS	64	/* vendors whose goods we remember */

#define NPC_SIGHT	8	/* how far they look for trouble, in rows */
#define NPC_WALK_AGAIN	4	/* walk into somebody twice within so many seconds to get past him */

/* m_ptr->extra3 of an NPC */
#define NPC_POSTED	0x01	/* stays where he is */

typedef struct npc_kind npc_kind;
struct npc_kind {
	s16b r_idx;
	byte role;
	byte place[NPC_PLACES];		/* how common, 0 = never */
	u32b dungeons;			/* enemies: also in these dungeons of the planets */
	u32b cast;			/* jobs, bits */
	byte group, group_min, group_max;	/* percentage and size of groups */
	s16b first, lines;		/* own sentences */
	byte sets, set[NPC_SETS];
	byte wares, offers;		/* what a vendor sells, and how many things */
	bool unarmed;			/* children, droids, patients: does not even fight against a murderer */
};

typedef struct npc_set npc_set;
struct npc_set { char name[24]; s16b first, num; };

static npc_kind kinds[MAX_NPC_KINDS];
static int num_kinds = 0;
static s16b kind_of[MAX_R_IDX];			/* r_idx -> index + 1 */
static cptr says[MAX_NPC_LINES];
static int num_says = 0;
static npc_set talk_sets[MAX_NPC_SETS], ware_sets[MAX_NPC_SETS];
static int num_talk_sets = 0, num_ware_sets = 0;
static s16b ware_kind[MAX_NPC_WARES];
static byte ware_num[MAX_NPC_WARES];
static int num_wares = 0;

static cptr place_names[NPC_PLACES] = {
	"homes", "towers", "park", "pads", "night", "industry", "slums",
	"port", "coco", "uscru", "senate", "financial", "works", "1313", "monument", "jedi",
	"anchorhead", "tosche", "eisley", "jawas", "espa", "desert"
};
/* How many percent of the people here are bad: the good, the mixed and the bad
 * parts of Coruscant. In every part about one in ten does not fit in. */
static const byte place_bad[NPC_PLACES] = {
	10, 10, 10, 45, 45, 90, 90,
	45, 45, 45, 10, 10, 90, 90, 10, 45,
	0, 0, 0, 0, 0, 0
};
static cptr role_names[6] = {"none", "enemy", "citizen", "vendor", "fighter", "police"};
static cptr cast_names[NUM_CAST] = {
	"none", "vendor", "musician", "dancer", "police", "gang", "boss", "guest", "worker", "medic", "patient",
	"scholar", "rich", "prisoner", "racer", "fighter", "droid", "cook", "vermin", "pilot", "eopie"
};
/* The dungeons of Coruscant, for enemies who live there, too */
static struct { cptr name; int type; } dungeon_names[] = {
	{"works", DI_WORKS}, {"l1313", DI_L1313}, {"museum", DI_MUSEUM}, {"detention", DI_DETENTION}, {"academy", DI_ACADEMY},
	{"isb", DI_ISB}, {"temple", DI_JEDI_TEMPLE}, {"command", DI_COMMAND}, {"undercity", DI_UNDERCITY}, {"palace", DI_IMPERIAL_PALACE},
	{NULL, 0}
};

/* Who stands where in the towns of Tatooine */
#define MAX_NPC_POSTS	500
static struct { byte place, y, x, job; } posts[MAX_NPC_POSTS];
static int num_posts = 0;

/* People who were asked for the last time, to give each vendor a number of his own */
static s32b last_npc_id = 0;

typedef struct npc_stall npc_stall;
struct npc_stall {
	s32b id;		/* m_ptr->npc_id */
	s32b used;		/* turn */
	object_type goods[NPC_OFFERS];
};
static npc_stall stalls[NPC_STALLS];
static s32b partner[MAX_PLAYERS + 1];		/* the vendor that a player talks to */
static s16b sale_item[MAX_PLAYERS + 1];
static s32b sale_price[MAX_PLAYERS + 1];
static s32b last_bark[MAX_PLAYERS + 1];		/* turn when somebody spoke to him unasked */


/* ------------------------------ Reading the list ------------------------------ */

static int find_name(cptr name, cptr *list, int num) {
	int i;

	for (i = 0; i < num; i++) if (!strcmp(name, list[i])) return(i);
	return(-1);
}
static int find_set(cptr name, npc_set *list, int num) {
	int i;

	for (i = 0; i < num; i++) if (!strcmp(name, list[i].name)) return(i);
	return(-1);
}

/* The item with this name, written without & and ~ */
static int find_item(cptr name) {
	int i;
	char buf[80], *t;
	cptr s;

	for (i = 1; i < max_k_idx; i++) {
		if (!k_info[i].name) continue;
		for (s = k_name + k_info[i].name, t = buf; *s && t < buf + 78; s++) {
			if (*s == '~') continue;
			if (*s == '&') { if (s[1] == ' ') s++; continue; }
			*t++ = *s;
		}
		*t = 0;
		if (!strcmp(buf, name)) return(i);
	}
	return(0);
}

static void npc_error(int line, cptr what, cptr arg) {
	s_printf("NPC_INFO line %d: %s '%s'\n", line, what, arg);
}

/* Read lib/game/npc_info.txt. Called once, before the monster tables are made. */
/* The towns of Tatooine: who stands where. tools/towns/make.py writes this list together with the maps */
static void npc_read_posts(void) {
	char path[1024], buf[1024], town_name[32], job[32];
	FILE *fp;
	int line = 0, y, x, a, b;

	path_build(path, 1024, ANGBAND_DIR_GAME, "npc_posts.txt");
	if (!(fp = my_fopen(path, "r"))) { s_printf("NPC_INFO: cannot open %s\n", path); return; }
	while (0 == my_fgets(fp, buf, 1024, FALSE)) {
		line++;
		if (buf[0] != 'A' || buf[1] != ':') continue;
		if (sscanf(buf + 2, "%30[^:]:%d:%d:%30s", town_name, &y, &x, job) != 4
		    || (a = find_name(town_name, place_names, NPC_PLACES)) < NPC_AT_ANCHORHEAD
		    || (b = find_name(job, cast_names, NUM_CAST)) < 1 || num_posts == MAX_NPC_POSTS
		    || y < 1 || x < 1 || y >= MAX_HGT - 1 || x >= MAX_WID - 1) { npc_error(line, "bad post", buf); continue; }
		posts[num_posts].place = a;
		posts[num_posts].y = y;
		posts[num_posts].x = x;
		posts[num_posts++].job = b;
	}
	my_fclose(fp);
}

void npc_init(void) {
	char path[1024], buf[1024], *s, *t;
	FILE *fp;
	int line = 0, i, n, where = 0; /* 1 = in a set of sentences, 2 = in a set of wares, 3 = in a person */
	npc_kind *n_ptr = NULL;

	path_build(path, 1024, ANGBAND_DIR_GAME, "npc_info.txt");
	fp = my_fopen(path, "r");
	if (!fp) {
		s_printf("NPC_INFO: cannot open %s\n", path);
		return;
	}
	while (0 == my_fgets(fp, buf, 1024, FALSE)) {
		line++;
		if (!buf[0] || buf[0] == '#' || buf[1] != ':') continue;
		s = buf + 2;

		switch (buf[0]) {
		case 'L': /* a set of sentences */
			if (num_talk_sets == MAX_NPC_SETS) { npc_error(line, "too many sets", s); break; }
			strnfmt(talk_sets[num_talk_sets].name, 24, "%s", s);
			talk_sets[num_talk_sets].first = num_says;
			talk_sets[num_talk_sets++].num = 0;
			where = 1;
			break;
		case 'I': /* a set of wares */
			if (num_ware_sets == MAX_NPC_SETS) { npc_error(line, "too many sets", s); break; }
			strnfmt(ware_sets[num_ware_sets].name, 24, "%s", s);
			ware_sets[num_ware_sets].first = num_wares;
			ware_sets[num_ware_sets++].num = 0;
			where = 2;
			break;
		case 'K': /* one thing in it: name, and how many at once */
			if (where != 2 || num_wares == MAX_NPC_WARES) { npc_error(line, "no place for", s); break; }
			n = 1;
			if ((t = strchr(s, ':'))) { *t = 0; n = atoi(t + 1); }
			if (!(i = find_item(s))) { npc_error(line, "unknown item", s); break; }
			ware_kind[num_wares] = i;
			ware_num[num_wares++] = n;
			ware_sets[num_ware_sets - 1].num++;
			break;
		case 'N': /* a person: number in r_info.txt, and his role */
			t = strchr(s, ':');
			if (!t || num_kinds == MAX_NPC_KINDS) { npc_error(line, "bad entry", s); n_ptr = NULL; where = 0; break; }
			*t++ = 0;
			i = atoi(s);
			n = find_name(t, role_names, 6);
			if (i < 1 || i >= MAX_R_IDX || !r_info[i].name || n < 1) { npc_error(line, "unknown person or role", t); n_ptr = NULL; where = 0; break; }
			n_ptr = &kinds[num_kinds++];
			WIPE(n_ptr, npc_kind);
			n_ptr->r_idx = i;
			n_ptr->role = n;
			n_ptr->first = num_says;
			kind_of[i] = num_kinds;
			where = 3;
			break;
		case 'T': /* a sentence */
			if ((where != 1 && where != 3) || num_says == MAX_NPC_LINES) { npc_error(line, "no place for", s); break; }
			says[num_says++] = string_make(s);
			if (where == 1) talk_sets[num_talk_sets - 1].num++;
			else n_ptr->lines++;
			break;
		case 'P': /* places: name=weight name=weight .. */
		case 'D': /* dungeons */
		case 'C': /* jobs */
		case 'S': /* sets of sentences */
			if (!n_ptr) break;
			for (t = strtok(s, " "); t; t = strtok(NULL, " ")) {
				char *e = strchr(t, '=');

				if (e) *e++ = 0;
				switch (buf[0]) {
				case 'P':
					if ((i = find_name(t, place_names, NPC_PLACES)) < 0) npc_error(line, "unknown place", t);
					else n_ptr->place[i] = e ? atoi(e) : 5;
					break;
				case 'D':
					for (i = 0; dungeon_names[i].name; i++) if (!strcmp(t, dungeon_names[i].name)) break;
					if (!dungeon_names[i].name) npc_error(line, "unknown dungeon", t);
					else n_ptr->dungeons |= 1U << (dungeon_names[i].type - DI_PLANET_FIRST);
					break;
				case 'C':
					if ((i = find_name(t, cast_names, NUM_CAST)) < 0) npc_error(line, "unknown job", t);
					else n_ptr->cast |= 1U << i;
					break;
				case 'S':
					if ((i = find_set(t, talk_sets, num_talk_sets)) < 0) npc_error(line, "unknown set", t);
					else if (n_ptr->sets < NPC_SETS) n_ptr->set[n_ptr->sets++] = i;
					break;
				}
			}
			break;
		case 'G': /* groups: percentage, from, to */
			if (n_ptr && sscanf(s, "%d:%d:%d", &i, &n, &where) == 3) {
				n_ptr->group = i; n_ptr->group_min = n; n_ptr->group_max = where;
			} else npc_error(line, "bad group", s);
			where = 3;
			break;
		case 'U': /* unarmed */
			if (n_ptr) n_ptr->unarmed = TRUE;
			break;
		case 'W': /* a vendor's wares: set, how many of them */
			if (!n_ptr) break;
			n = 3;
			if ((t = strchr(s, ':'))) { *t = 0; n = atoi(t + 1); }
			if ((i = find_set(s, ware_sets, num_ware_sets)) < 0) npc_error(line, "unknown wares", s);
			else { n_ptr->wares = i + 1; n_ptr->offers = MIN(n, NPC_OFFERS); }
			break;
		default:
			npc_error(line, "unknown line", buf);
		}
	}
	my_fclose(fp);
	npc_read_posts();

	for (i = 0, n = 0; i < num_kinds; i++) if (kinds[i].role != NPC_ENEMY) n++;
	s_printf("NPC_INFO: %d friendly and %d hostile kinds, %d sentences, %d wares.\n", n, num_kinds - n, num_says, num_wares);
}

static npc_kind *npc_get(int r_idx) {
	return(r_idx > 0 && r_idx < MAX_R_IDX && kind_of[r_idx] ? &kinds[kind_of[r_idx] - 1] : NULL);
}

int npc_role(int r_idx) {
	npc_kind *n_ptr = npc_get(r_idx);

	return(n_ptr ? n_ptr->role : NPC_NONE);
}

/* Somebody who must never turn up in a dungeon, a bounty or a summoning */
bool npc_only_here(int r_idx) {
	return(npc_role(r_idx) > NPC_ENEMY && !(r_idx >= RI_PLANET_FIRST && r_idx <= RI_PLANET_OLD_LAST));
}

/* In which dungeons of the other worlds does this enemy live? */
u32b npc_dungeons(int r_idx) {
	npc_kind *n_ptr = npc_get(r_idx);

	return(n_ptr ? n_ptr->dungeons : 0);
}


/* --------------------------------- Who is where --------------------------------- */

/* Which population lives here? -1 = nobody special */
int npc_place(struct worldpos *wpos) {
	int i, type = -1;

	if (wpos->wz) return(-1);
	if (istown(wpos)) {
		for (i = 0; i < numtowns; i++) if (town[i].x == wpos->wx && town[i].y == wpos->wy) type = town[i].type;
		switch (type) {
		case TOWN_BREE: return(NPC_AT_ANCHORHEAD);
		case TOWN_GONDOLIN: return(NPC_AT_TOSCHE);
		case TOWN_MINAS_ANOR: return(NPC_AT_EISLEY);
		case TOWN_LOTHLORIEN: return(NPC_AT_JAWAS);
		case TOWN_KHAZADDUM: return(NPC_AT_ESPA);
		case TOWN_SPACEPORT: return(NPC_AT_PORT);
		case TOWN_COCO: return(NPC_AT_COCO);
		case TOWN_USCRU: return(NPC_AT_USCRU);
		case TOWN_SENATE: return(NPC_AT_SENATE);
		case TOWN_FINANCIAL: return(NPC_AT_FINANCIAL);
		case TOWN_THE_WORKS: return(NPC_AT_WORKS);
		case TOWN_1313: return(NPC_AT_1313);
		case TOWN_MONUMENT: return(NPC_AT_MONUMENT);
		case TOWN_JEDI: return(NPC_AT_JEDI);
		}
		return(-1);
	}
	switch (wild_info[wpos->wy][wpos->wx].type) {
	case WILD_COR_HOMES: return(NPC_AT_HOMES);
	case WILD_COR_TOWERS: return(NPC_AT_TOWERS);
	case WILD_COR_PARK: return(NPC_AT_PARK);
	case WILD_COR_PADS: return(NPC_AT_PADS);
	case WILD_COR_NIGHT: return(NPC_AT_NIGHT);
	case WILD_COR_INDUSTRY: return(NPC_AT_INDUSTRY);
	case WILD_COR_SLUMS: return(NPC_AT_SLUMS);
	}
	if (world_at(wpos) == WORLD_TATOOINE && istownarea(wpos, 2)) return(NPC_AT_DESERT);
	return(-1);
}

/* How many people are here already? */
static int npc_count(struct worldpos *wpos, bool friendly_only) {
	int i, n = 0;

	for (i = 1; i < m_max; i++) {
		if (!m_list[i].r_idx || !inarea(&m_list[i].wpos, wpos)) continue;
		if (!friendly_only || npc_role(m_list[i].r_idx) > NPC_ENEMY) n++;
	}
	return(n);
}

/* Somebody for this place. job: 0 = anyone */
static byte npc_here[MAX_NPC_KINDS];	/* how many of each kind are there already */
static bool npc_sought[MAX_NPC_KINDS];	/* somebody here hunts them */
static void npc_census(struct worldpos *wpos) {
	int i, k;

	memset(npc_here, 0, sizeof(npc_here));
	memset(npc_sought, 0, sizeof(npc_sought));
	if (world_at(wpos) == WORLD_CORUSCANT)
		for (i = 1; i <= NumPlayers; i++) {
			if (Players[i]->conn == NOT_CONNECTED || !inarea(&Players[i]->wpos, wpos)) continue;
			for (k = 0; k < num_kinds; k++) if (kinds[k].role == NPC_ENEMY && planet_sought(i, kinds[k].r_idx)) npc_sought[k] = TRUE;
		}
	for (i = 1; i < m_max; i++)
		if (m_list[i].r_idx && (k = kind_of[m_list[i].r_idx]) && inarea(&m_list[i].wpos, wpos) && npc_here[k - 1] < 200) npc_here[k - 1]++;
}
static npc_kind *npc_pick(int place, bool bad, int job) {
	int i, w, sum, pass, r;

	/* With a job: first somebody who lives here, then anybody who can do it */
	for (pass = 0; pass < (job ? 2 : 1); pass++) {
		for (r = -1; ; ) {
			for (i = sum = 0; i < num_kinds; i++) {
				npc_kind *n_ptr = &kinds[i];

				if (job) {
					if (!(n_ptr->cast & (1U << job))) continue;
				} else if ((n_ptr->role == NPC_ENEMY) != bad) continue;
				w = n_ptr->place[place];
				if (!w && pass) {
					/* Nobody from Tatooine works on Coruscant, and the other way round */
					int k, a = place < NPC_AT_ANCHORHEAD ? 0 : NPC_AT_ANCHORHEAD, b = place < NPC_AT_ANCHORHEAD ? NPC_AT_ANCHORHEAD : NPC_AT_DESERT;

					for (k = a; k < b; k++) if (n_ptr->place[k]) w = 1;
					/* Some are only there when a scene needs them */
					if (!w && place < NPC_AT_ANCHORHEAD && n_ptr->r_idx >= RI_PLANET_FIRST && n_ptr->r_idx <= RI_PLANET_LAST) {
						for (k = 0, w = 1; k <= NPC_AT_DESERT; k++) if (n_ptr->place[k]) w = 0;
					}
				}
				/* Rather somebody who is not there yet */
				if (w) w = npc_sought[i] && npc_here[i] < 8 ? w * 60 : MAX(1, w * 24 / (2 + 3 * npc_here[i]));
				sum += w;
				if (r >= 0 && r < sum) return(n_ptr);
			}
			if (!sum || r >= 0) break;
			r = rand_int(sum);
		}
	}
	return(NULL);
}

static int npc_put(struct worldpos *wpos, int y, int x, int r_idx, bool posted) {
	cave_type **zcave = getcave(wpos);
	int res, m_idx;
	u32b old = summon_override_checks;

	if (!zcave || !cave_empty_bold(zcave, y, x)) return(0);
	summon_override_checks |= SO_SURFACE | SO_FORCE_DEPTH;
	res = place_monster_one(wpos, y, x, r_idx, 0, 0, FALSE, 0, 0);
	summon_override_checks = old;
	if (res) return(0);
	m_idx = zcave[y][x].m_idx;
	if (m_idx > 0 && posted) m_list[m_idx].extra3 |= NPC_POSTED;
	return(MAX(m_idx, 0));
}

/* Put him there, sometimes with friends */
static bool npc_arrive_at(struct worldpos *wpos, int y, int x, npc_kind *n_ptr, bool posted) {
	int n, tries, ny, nx;

	if (!npc_put(wpos, y, x, n_ptr->r_idx, posted)) return(FALSE);
	if (posted || !n_ptr->group || !magik(n_ptr->group)) return(TRUE);
	n = n_ptr->group_min + rand_int(n_ptr->group_max - n_ptr->group_min + 1) - 1;
	for (tries = 0; n > 0 && tries < 40; tries++) {
		scatter(wpos, &ny, &nx, y, x, 2, 0);
		if (npc_put(wpos, ny, nx, n_ptr->r_idx, FALSE)) n--;
	}
	return(TRUE);
}

/* Does anybody who can do this job live here? */
static bool npc_lives(int place, int job) {
	int i;

	for (i = 0; i < num_kinds; i++) if ((kinds[i].cast & (1U << job)) && kinds[i].place[place]) return(TRUE);
	return(FALSE);
}

/* Somebody for a scene that planetgen.c has drawn */
bool npc_cast(struct worldpos *wpos, int y, int x, int job) {
	int place = npc_place(wpos);
	npc_kind *n_ptr;

	if (place < 0 || job == CAST_EOPIE) return(FALSE);
	npc_census(wpos);
	switch (job) {
	case CAST_RICH: case CAST_SCHOLAR: case CAST_PILOT: case CAST_WORKER: case CAST_GUEST:
		/* In the bad parts of the city, bad people sit in the bars */
		if (place < NPC_AT_ANCHORHEAD && magik(place_bad[place] * 2 / 3) && (n_ptr = npc_pick(place, TRUE, 0))) return(npc_arrive_at(wpos, y, x, n_ptr, FALSE));
		/* No senator lives in the slums */
		if (job != CAST_GUEST && !npc_lives(place, job)) job = CAST_GUEST;
		break;
	}
	if (!(n_ptr = npc_pick(place, FALSE, job))) return(FALSE);
	return(npc_arrive_at(wpos, y, x, n_ptr, TRUE));
}

/* One more person, at this spot */
bool npc_add(struct worldpos *wpos, int y, int x) {
	int place = npc_place(wpos);
	npc_kind *n_ptr;

	if (place < 0) return(FALSE);
	npc_census(wpos);
	if (!(n_ptr = npc_pick(place, magik(place_bad[place]), 0))) return(FALSE);
	return(npc_arrive_at(wpos, y, x, n_ptr, FALSE));
}

/* A spot in the open for somebody who walks in. far: out of sight of all players. */
static bool npc_watched(struct worldpos *wpos, int y, int x) {
	int i;

	for (i = 1; i <= NumPlayers; i++)
		if (inarea(&Players[i]->wpos, wpos) && distance(y, x, Players[i]->py, Players[i]->px) < 20 && player_has_los_bold(i, y, x)) return(TRUE);
	return(FALSE);
}
static bool npc_free_spot(struct worldpos *wpos, bool far, int *yp, int *xp) {
	cave_type **zcave = getcave(wpos);
	int tries, y, x;

	if (!zcave) return(FALSE);
	for (tries = 0; tries < 600; tries++) {
		y = rand_int(MAX_HGT - 6) + 3;
		x = rand_int(MAX_WID - 6) + 3;
		if (!cave_naked_bold(zcave, y, x) || feat_is_lava(zcave[y][x].feat) || feat_is_deep_water(zcave[y][x].feat)) continue;
		if (zcave[y][x].info & (CAVE_ICKY | CAVE_PROT | CAVE_NO_MONSTER)) continue;
		if (f_info[zcave[y][x].feat].flags1 & FF1_PROTECTED) continue;
		if (far) {
			if (npc_watched(wpos, y, x)) continue;
		}
		*yp = y; *xp = x;
		return(TRUE);
	}
	return(FALSE);
}

/* The stables: up to five eopies, each on its own post in npc_posts.txt. Nobody can kill
 * one or push it aside, so whichever stands anywhere else in this town has to go. */
static void npc_stables(struct worldpos *wpos) {
	cave_type **zcave = getcave(wpos);
	int i, place = npc_place(wpos);
	u32b old = summon_override_checks;

	if (!zcave || place < 0) return;
	for (i = m_max - 1; i >= 1; i--) {
		monster_type *m_ptr = &m_list[i];

		if (m_ptr->r_idx < RI_EOPIE_FIRST || m_ptr->r_idx > RI_EOPIE_LAST || !inarea(&m_ptr->wpos, wpos)) continue;
		if (m_ptr->owner || m_ptr->pet || m_ptr->questor || m_ptr->special) continue;
		delete_monster_idx(i, TRUE);
	}
	summon_override_checks = SO_ALL;
	for (i = 0; i < num_posts; i++) {
		if (posts[i].place != place || posts[i].job != CAST_EOPIE || !magik(80)) continue;
		if (!cave_empty_bold(zcave, posts[i].y, posts[i].x)) continue;
		place_monster_one(wpos, posts[i].y, posts[i].x, RI_EOPIE_FIRST + rand_int(RI_EOPIE_LAST - RI_EOPIE_FIRST + 1), FALSE, FALSE, FALSE, 0, 0);
	}
	summon_override_checks = old;
}

/* From time to time some are sold and others come, but not while somebody is looking */
void npc_new_eopies(void) {
	struct worldpos wpos;
	int i, k;

	wpos.wz = 0;
	for (i = 0; i < numtowns; i++) {
		wpos.wx = town[i].x; wpos.wy = town[i].y;
		if (!getcave(&wpos)) continue;
		for (k = 0; k < num_posts; k++)
			if (posts[k].job == CAST_EOPIE && posts[k].place == npc_place(&wpos) && npc_watched(&wpos, posts[k].y, posts[k].x)) break;
		if (k == num_posts) npc_stables(&wpos);
	}
}

/* The towns of Tatooine: so many people in the streets */
void npc_populate(struct worldpos *wpos) {
	static const byte crowd[6] = {16, 11, 30, 18, 30, 0};
	int place = npc_place(wpos), n, y, x;

	if (place >= NPC_AT_ANCHORHEAD && place != NPC_AT_DESERT) npc_stables(wpos);
	if (place < NPC_AT_ANCHORHEAD || npc_count(wpos, TRUE) > (place == NPC_AT_DESERT ? 0 : 8)) return;
	/* First those who have something to do. If nobody can do it, or somebody stands there, then not. */
	for (n = 0; n < num_posts; n++) if (posts[n].place == place) npc_cast(wpos, posts[n].y, posts[n].x, posts[n].job);
	n = place == NPC_AT_DESERT ? (magik(35) ? 1 : 0) : crowd[place - NPC_AT_ANCHORHEAD] + rand_int(5);
	/* ..then those who just walk around */
	for (; n > 0; n--)
		if (npc_free_spot(wpos, FALSE, &y, &x)) npc_add(wpos, y, x);
}

/* From time to time somebody new comes along. Returns FALSE if the usual rules apply. */
bool npc_respawn(struct worldpos *wpos) {
	int place = npc_place(wpos), y, x;

	if (place < 0) return(FALSE);
	if (place >= NPC_AT_ANCHORHEAD) {
		/* On Tatooine they only fill the gaps, monsters come as always */
		if (place == NPC_AT_DESERT) return(FALSE);
		if (num_posts && magik(50)) { /* somebody takes over an empty stall */
			int i = rand_int(num_posts);

			if (posts[i].place == place && !npc_watched(wpos, posts[i].y, posts[i].x)) npc_cast(wpos, posts[i].y, posts[i].x, posts[i].job);
		} else if (npc_count(wpos, TRUE) < 24 && npc_free_spot(wpos, TRUE, &y, &x)) npc_add(wpos, y, x);
		return(FALSE);
	}
	if (npc_count(wpos, FALSE) < 46 && npc_free_spot(wpos, TRUE, &y, &x)) npc_add(wpos, y, x);
	return(TRUE);
}

/* When the server starts: the streets are new, so everybody finds a new place.
 * They might stand inside of a wall otherwise. */
void npc_setup(void) {
	int i, n = 0;
	struct worldpos wpos;

	for (i = 1; i < m_max; i++) {
		monster_type *m_ptr = &m_list[i];

		if (!m_ptr->r_idx || m_ptr->wpos.wz || m_ptr->owner || m_ptr->questor || m_ptr->special) continue;
		if (npc_role(m_ptr->r_idx) <= NPC_ENEMY && npc_place(&m_ptr->wpos) < 0) continue;
		if (npc_place(&m_ptr->wpos) == NPC_AT_DESERT && npc_role(m_ptr->r_idx) <= NPC_ENEMY) continue;
		delete_monster_idx(i, TRUE);
		n++;
	}
	compact_monsters(0, FALSE);

	/* A place where somebody stood when the server stopped was saved with its map, and that
	   map may be from before the last update. It is drawn anew, and gets its people then. */
	wpos.wz = 0;
	for (wpos.wy = 0; wpos.wy < MAX_WILD_Y; wpos.wy++) for (wpos.wx = 0; wpos.wx < MAX_WILD_X; wpos.wx++) {
		if (npc_place(&wpos) < 0 || npc_place(&wpos) == NPC_AT_DESERT || !getcave(&wpos)) continue;
		dealloc_dungeon_level(&wpos);
		if (wpos.wx == cfg.town_x && wpos.wy == cfg.town_y) server_dungeon = FALSE; /* main() makes this one */
	}
	s_printf("NPC: %d people left their old places.\n", n);
}


/* ------------------------------- Friend or enemy ------------------------------- */

#define PD(X)	(p_ptr->pdata[X])

/* The militia on Tatooine looks for you. Goes down by one each second. */
static int town_heat(int Ind) {
	player_type *p_ptr = Players[Ind];
	int n;

	if (!PD(PD_TOWN_HEAT)) return(0);
	if (turn < PD(PD_TOWN_TURN)) PD(PD_TOWN_TURN) = turn;
	n = (turn - PD(PD_TOWN_TURN)) / cfg.fps;
	if (n > 0) {
		PD(PD_TOWN_TURN) = turn;
		PD(PD_TOWN_HEAT) = MAX(0, PD(PD_TOWN_HEAT) - n);
		if (!PD(PD_TOWN_HEAT)) msg_print(Ind, "\377GThe militia has stopped looking for you.");
	}
	return(PD(PD_TOWN_HEAT));
}

/* The Empire hunts the Jedi, no matter what they do */
static bool is_jedi(player_type *p_ptr) {
	return(p_ptr->pclass == CLASS_MAGE || p_ptr->pclass == CLASS_PALADIN);
}

/* Is the police after this player, where he is now? */
/* Has he killed a citizen of this world? Then everybody who owns a weapon attacks him, the
   guards never give up, and nobody talks to him or sells him anything. Until he dies, or
   until he has not killed anybody else for a full day (day and night) of the game. */
bool npc_murderer(int Ind) {
	player_type *p_ptr = Players[Ind];
	int w = world_at(&p_ptr->wpos);

	return(w >= 0 && !p_ptr->ghost && (PD(PD_MURDER) & (1 << w)));
}
bool npc_wanted(int Ind) {
	player_type *p_ptr = Players[Ind];

	if (npc_murderer(Ind)) return(TRUE);
	switch (world_at(&p_ptr->wpos)) {
	case WORLD_CORUSCANT: return(is_jedi(p_ptr) || wanted_level(p_ptr) > 0);
	case WORLD_TATOOINE: return(town_heat(Ind) > 0);
	}
	return(FALSE);
}

bool npc_friend(int Ind, int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	int role = npc_role(m_ptr->r_idx);

	if (role <= NPC_ENEMY) return(FALSE);
	if (m_ptr->wpos.wz || m_ptr->special || m_ptr->questor || m_ptr->pet || m_ptr->owner) return(FALSE);
	if (role == NPC_POLICE) return(!npc_wanted(Ind));
	/* Whoever has a weapon hunts a murderer */
	if (npc_murderer(Ind) && !kinds[kind_of[m_ptr->r_idx] - 1].unarmed) return(FALSE);
	/* Citizens only run away */
	if (role == NPC_FIGHTER) return(m_ptr->npc_angry != Players[Ind]->id);
	return(TRUE);
}

bool npc_peace(int Ind, int m_idx) {
	return(gang_peace(Players[Ind], m_list[m_idx].r_idx) || npc_friend(Ind, m_idx) || temple_peace(Ind, m_idx));
}

/* Friends and your own gang duck when you shoot, unless you really aim at them */
bool npc_spared(int Ind, int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	player_type *p_ptr = Players[Ind];

	if (!npc_peace(Ind, m_idx)) return(FALSE);
	if (m_ptr->npc_mark != p_ptr->id) return(TRUE);
	return(p_ptr->target_who != m_idx && turn - m_ptr->npc_mark_turn > cfg.fps * 2);
}

/* This player means it */
void npc_provoke(int Ind, int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];

	if (!npc_peace(Ind, m_idx)) return;
	m_ptr->npc_mark = Players[Ind]->id;
	m_ptr->npc_mark_turn = turn;
}

/* Everybody around sees what happened */
static void npc_panic(int Ind, int y, int x) {
	int i;
	monster_type *m_ptr;
	player_type *p_ptr = Players[Ind];

	for (i = 1; i < m_max; i++) {
		m_ptr = &m_list[i];
		if (!m_ptr->r_idx || !inarea(&m_ptr->wpos, &p_ptr->wpos)) continue;
		if (npc_role(m_ptr->r_idx) != NPC_CITIZEN && npc_role(m_ptr->r_idx) != NPC_VENDOR) continue;
		if (distance(y, x, m_ptr->fy, m_ptr->fx) > 14 || !los(&m_ptr->wpos, y, x, m_ptr->fy, m_ptr->fx)) continue;
		m_ptr->npc_angry = p_ptr->id;
		m_ptr->npc_fear = 12 + rand_int(15);
	}
}

/* How many hours (of the game) until they forgive him? */
int npc_murder_hours(int Ind) {
	player_type *p_ptr = Players[Ind];
	s32b gone = turn - PD(PD_MURDER_TURN);

	if (!PD(PD_MURDER)) return(0);
	if (!PD(PD_MURDER_TURN) || gone < 0) gone = 0;
	if (gone >= DAY) return(1);
	return((DAY - gone + HOUR - 1) / HOUR);
}

/* He has killed somebody again: The day begins anew */
static void npc_murder_again(int Ind) {
	player_type *p_ptr = Players[Ind];
	bool tell = npc_murder_hours(Ind) < 24;

	PD(PD_MURDER_TURN) = turn;
	if (tell) msg_print(Ind, "\374\377rYou have killed again. Now it takes another full day until the people forgive you.");
}

/* A player has hurt or killed him. Called before he falls over. */
void npc_hurt(int Ind, int m_idx, bool dead) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	bool coruscant = world_at(&p_ptr->wpos) == WORLD_CORUSCANT, first;
	int w = world_at(&p_ptr->wpos);
	char m_name[MNAME_LEN];

	temple_betray(Ind, m_idx);

	/* Enemies remember who shot at them, see npc_damage() */
	if (npc_role(m_ptr->r_idx) <= NPC_ENEMY || m_ptr->wpos.wz) {
		m_ptr->npc_hunter = p_ptr->id;
		return;
	}
	/* Somebody who attacked first: that is self-defence. But a murderer who wants to be forgiven has to stay away from them. */
	if (!npc_friend(Ind, m_idx) && !(m_ptr->npc_angry == p_ptr->id && m_ptr->npc_victim)) {
		if (dead && npc_role(m_ptr->r_idx) != NPC_POLICE && npc_murderer(Ind)) npc_murder_again(Ind);
		return;
	}

	first = m_ptr->npc_angry != p_ptr->id || !m_ptr->npc_victim;
	if (!first && !dead) { m_ptr->npc_fear = MAX(m_ptr->npc_fear, 12); return; }
	m_ptr->npc_angry = p_ptr->id;
	m_ptr->npc_victim = TRUE;
	m_ptr->npc_fear = 25;
	m_ptr->extra3 &= ~NPC_POSTED;
	npc_panic(Ind, m_ptr->fy, m_ptr->fx);

	monster_desc(Ind, m_name, m_idx, 0);
	if (dead) msg_format(Ind, "\377rYou have murdered %s. People scream.", m_name);
	else msg_format(Ind, "\377rPeople scream: \"Guards! Somebody attacks %s!\"", m_name);

	if (dead && npc_role(m_ptr->r_idx) != NPC_POLICE && npc_murderer(Ind)) npc_murder_again(Ind);
	else if (dead && npc_role(m_ptr->r_idx) != NPC_POLICE && w >= 0) {
		PD(PD_MURDER) |= 1 << w;
		PD(PD_MURDER_TURN) = turn;
		msg_format(Ind, "\374\377rWhoever has a weapon on %s hunts you now. They will only forgive you if you kill nobody else for a full day.", coruscant ? "Coruscant" : "Tatooine");
		s_printf("NPC: %s has murdered a %s.\n", p_ptr->name, r_name_get(m_ptr));
	}
	if (coruscant) planet_heat(Ind, dead ? 20 : 12);
	else {
		if (!town_heat(Ind)) msg_print(Ind, "\377rThe militia is looking for you now.");
		PD(PD_TOWN_TURN) = turn;
		PD(PD_TOWN_HEAT) = MIN(900, PD(PD_TOWN_HEAT) + (dead ? 240 : 90));
	}
}

/* He is dead, then they are even. Or he has killed nobody for a day. */
void npc_forgive(int Ind, bool died) {
	player_type *p_ptr = Players[Ind];
	int i;

	for (i = 1; i < m_max; i++) {
		if (m_list[i].npc_angry == p_ptr->id) { m_list[i].npc_angry = 0; m_list[i].npc_victim = FALSE; m_list[i].npc_fear = 0; }
		if (m_list[i].npc_mark == p_ptr->id) m_list[i].npc_mark = 0;
	}
	PD(PD_TOWN_HEAT) = 0;
	if (!PD(PD_MURDER)) return;
	if (PD(PD_MURDER) & (1 << WORLD_CORUSCANT)) PD(PD_HEAT) = 0;
	PD(PD_MURDER) = PD(PD_MURDER_TURN) = 0;
	if (died) msg_print(Ind, "\374\377GYou have paid for the murder with your life. The people are at peace with you again.");
	else msg_print(Ind, "\374\377GYou have killed nobody for a full day. The people have forgiven you.");
}

/* Once per second or so for each player */
static struct worldpos hated_at[MAX_PLAYERS + 1];
void npc_process_player(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i, n = 0, y, x, place;

	/* Dead people have paid for everything */
	if (p_ptr->ghost) { if (PD(PD_TOWN_HEAT) || PD(PD_MURDER)) npc_forgive(Ind, TRUE); return; }
	/* A full day without another one */
	if (PD(PD_MURDER)) {
		if (!PD(PD_MURDER_TURN) || turn < PD(PD_MURDER_TURN)) PD(PD_MURDER_TURN) = turn;
		else if (turn - PD(PD_MURDER_TURN) >= DAY) npc_forgive(Ind, FALSE);
	}
	if (p_ptr->wpos.wz) return;
	place = npc_place(&p_ptr->wpos);
	if (npc_murderer(Ind) && place >= 0) {
		if (!inarea(&p_ptr->wpos, &hated_at[Ind]) && place != NPC_AT_DESERT) msg_print(Ind, "\377rThe people here know what you have done.");
		wpcopy(&hated_at[Ind], &p_ptr->wpos);
	} else {
		hated_at[Ind].wz = 99;
		if (!PD(PD_TOWN_HEAT) || !town_heat(Ind)) return;
	}
	if (place < NPC_AT_ANCHORHEAD || place == NPC_AT_DESERT || !magik(4)) return;

	/* More guards come running */
	for (i = 1; i < m_max; i++)
		if (m_list[i].r_idx && inarea(&m_list[i].wpos, &p_ptr->wpos) && npc_role(m_list[i].r_idx) == NPC_POLICE) n++;
	if (n > 5 || !npc_free_spot(&p_ptr->wpos, TRUE, &y, &x)) return;
	for (n = 0; n < 30; n++) {
		npc_kind *n_ptr = npc_pick(place, FALSE, CAST_POLICE);

		if (!n_ptr || !n_ptr->place[place]) return;
		if (npc_put(&p_ptr->wpos, y, x, n_ptr->r_idx, FALSE)) break;
	}
	msg_print(Ind, "\377oYou hear boots. Somebody has called more guards.");
}


/* --------------------------------- Movement --------------------------------- */

static bool npc_can_go(cave_type **zcave, int y, int x) {
	int f;

	if (!in_bounds(y, x) || !cave_empty_bold(zcave, y, x)) return(FALSE);
	f = zcave[y][x].feat;
	if (feat_is_lava(f) || feat_is_deep_water(f) || f == FEAT_DARK_PIT || f == FEAT_SHOP || f == FEAT_GLYPH || f == FEAT_RUNE) return(FALSE);
	if (f == FEAT_MORE || f == FEAT_LESS || f == FEAT_WAY_MORE || f == FEAT_WAY_LESS || f == FEAT_JOBSPOT) return(FALSE);
	if (zcave[y][x].info & (CAVE_ICKY | CAVE_PROT | CAVE_NO_MONSTER)) return(FALSE);
	return(!(f_info[f].flags1 & FF1_PROTECTED));
}

static void npc_go(int m_idx, int y, int x) {
	monster_type *m_ptr = &m_list[m_idx];
	cave_type **zcave = getcave(&m_ptr->wpos);
	int oy = m_ptr->fy, ox = m_ptr->fx;

	zcave[oy][ox].m_idx = 0;
	m_ptr->fy = y;
	m_ptr->fx = x;
	zcave[y][x].m_idx = m_idx;
	update_mon(m_idx, TRUE);
	everyone_lite_spot(&m_ptr->wpos, oy, ox);
	everyone_lite_spot(&m_ptr->wpos, y, x);
}

/* One step towards a spot, or away from it. FALSE: blocked */
static bool npc_step(int m_idx, int ty, int tx, bool away) {
	monster_type *m_ptr = &m_list[m_idx];
	cave_type **zcave = getcave(&m_ptr->wpos);
	int d, y, x, k, best = -1, by = 0, bx = 0;

	for (d = 0; d < 8; d++) {
		y = m_ptr->fy + ddy_ddd[d];
		x = m_ptr->fx + ddx_ddd[d];
		if (!npc_can_go(zcave, y, x)) continue;
		k = distance(y, x, ty, tx) * 4 + rand_int(3);
		if (away) k = 1000 - k;
		if (best < 0 || k < best) { best = k; by = y; bx = x; }
	}
	if (best < 0) return(FALSE);
	/* Not worth it */
	if (!away && distance(by, bx, ty, tx) > distance(m_ptr->fy, m_ptr->fx, ty, tx) + 1) return(FALSE);
	npc_go(m_idx, by, bx);
	return(TRUE);
}

/* People have somewhere to go, but they are not in a hurry.
 * extra = direction, extra2 = turns to wait. */
static void npc_stroll(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	cave_type **zcave = getcave(&m_ptr->wpos);
	int d, tries;

	if (m_ptr->extra3 & NPC_POSTED) return;
	if (m_ptr->extra2 > 0) { m_ptr->extra2--; return; }
	if (!rand_int(30)) { m_ptr->extra2 = 4 + rand_int(20); return; }
	if (rand_int(5) < 2) return;

	d = m_ptr->extra;
	if (d < 1 || d > 9 || d == 5 || !rand_int(16) || !npc_can_go(zcave, m_ptr->fy + ddy[d], m_ptr->fx + ddx[d])) {
		for (tries = 0; tries < 6; tries++) {
			/* Rather along the street than up and down */
			d = magik(60) ? (magik(50) ? 4 : 6) : ddd[rand_int(8)];
			if (npc_can_go(zcave, m_ptr->fy + ddy[d], m_ptr->fx + ddx[d])) break;
		}
		if (tries == 6) { m_ptr->extra2 = 3; return; }
		m_ptr->extra = d;
	}
	npc_go(m_idx, m_ptr->fy + ddy[d], m_ptr->fx + ddx[d]);
}


/* --------------------------------- Fighting --------------------------------- */

static bool npc_has_gun(int r_idx) {
	return((r_info[r_idx].flags4 & (RF4_ARROW_1 | RF4_ARROW_2 | RF4_ARROW_3 | RF4_ARROW_4)) != 0);
}

/* m_idx hurts t_idx, who is not a player */
static void npc_damage(int m_idx, int t_idx, int dam) {
	monster_type *t_ptr = &m_list[t_idx];
	monster_race *r_ptr = race_inf(t_ptr);
	int i, mine;
	bool fear = FALSE;
	char m_name[MNAME_LEN], t_name[MNAME_LEN];

	t_ptr->csleep = 0;
	t_ptr->npc_foe = m_idx;
	if (r_ptr->flags7 & RF7_NO_DEATH) return;

	/* Named enemies are a job for players: the others only do the first half of the work */
	if (r_ptr->flags1 & RF1_UNIQUE) dam = MAX(0, MIN(dam, t_ptr->hp - t_ptr->maxhp / 2));

	/* What the players have done so far */
	mine = MAX(0, t_ptr->maxhp - t_ptr->hp - t_ptr->npc_helped);
	/* They count only what they have really done, see npc_share() */
	t_ptr->npc_helped = MIN(t_ptr->maxhp, t_ptr->npc_helped + MIN(dam, t_ptr->hp));

	if (t_ptr->hp - dam >= 0 || (r_ptr->flags1 & RF1_UNIQUE)) {
		t_ptr->hp -= dam;
		update_health(t_idx);
		return;
	}

	/* A player who has done at least a quarter of the work gets the credit */
	if (mine >= t_ptr->maxhp / 4) for (i = 1; i <= NumPlayers; i++) {
		if (Players[i]->conn == NOT_CONNECTED || Players[i]->id != t_ptr->npc_hunter) continue;
		if (!inarea(&Players[i]->wpos, &t_ptr->wpos) || distance(Players[i]->py, Players[i]->px, t_ptr->fy, t_ptr->fx) > MAX_RANGE) continue;
		mon_take_hit(i, t_idx, dam, &fear, " dies");
		return;
	}

	for (i = 1; i <= NumPlayers; i++) {
		if (Players[i]->conn == NOT_CONNECTED || !inarea(&Players[i]->wpos, &t_ptr->wpos)) continue;
		if (!Players[i]->mon_vis[t_idx] || !Players[i]->mon_vis[m_idx]) continue;
		monster_desc(i, m_name, m_idx, 0);
		monster_desc(i, t_name, t_idx, 0);
		msg_format(i, "\377y%^s kills %s.", m_name, t_name);
	}
	/* Nothing to pick up for those who only watch */
	delete_monster_idx(t_idx, TRUE);
}

/* Percentage of the experience that is left for the player if guards and fighters have helped */
int npc_share(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];

	if (m_ptr->npc_helped <= 0 || m_ptr->maxhp <= 0) return(100);
	return(MAX(10, 100 - (int)((s64b)m_ptr->npc_helped * 100 / m_ptr->maxhp)));
}

/* Shoot or hit. Returns FALSE if he can do neither from here. */
bool npc_attack(int m_idx, int t_idx) {
	monster_type *m_ptr = &m_list[m_idx], *t_ptr = &m_list[t_idx];
	int d = distance(m_ptr->fy, m_ptr->fx, t_ptr->fy, t_ptr->fx), i, dam = 0, lev = race_inf(m_ptr)->level;

	if (d <= 1) {
		for (i = 0; i < 4; i++) {
			if (!m_ptr->blow[i].method || !m_ptr->blow[i].d_dice || !magik(70)) continue;
			dam += damroll(m_ptr->blow[i].d_dice, m_ptr->blow[i].d_side);
		}
#ifdef USE_SOUND_2010
		sound_near_monster(m_idx, "hit", NULL, SFX_TYPE_MON_ATTACK);
#endif
		if (dam) npc_damage(m_idx, t_idx, dam);
		return(TRUE);
	}
	if (!npc_has_gun(m_ptr->r_idx) || !projectable(&m_ptr->wpos, m_ptr->fy, m_ptr->fx, t_ptr->fy, t_ptr->fx, MAX_RANGE)) return(FALSE);

	/* The bolt is only for show: it neither stops at nor hurts anybody on its way */
	(void)project(m_idx, 0, &m_ptr->wpos, t_ptr->fy, t_ptr->fx, 0, GF_BOLT, PROJECT_KILL | PROJECT_NORF | PROJECT_NODF, "");
#ifdef USE_SOUND_2010
	sound_near_monster(m_idx, monster_gun_sound(m_idx, SFX_BOLT_ARROW), monster_gun_kind(m_idx, SFX_BOLT_ARROW), SFX_TYPE_MON_SPELL);
#endif
	if (magik(65)) {
		int base = lev + lev * lev / 90 + 2;

		npc_damage(m_idx, t_idx, base + randint(base));
	}
	return(TRUE);
}

/* Is this somebody whom a decent person would fight? */
static bool npc_is_foe(int m_idx, int t_idx) {
	monster_type *t_ptr = &m_list[t_idx];
	monster_race *r_ptr = race_inf(t_ptr);

	if (t_ptr->owner || t_ptr->pet || t_ptr->questor || t_ptr->special || (t_ptr->status & M_STATUS_FRIENDLY)) return(FALSE);
	if (npc_role(t_ptr->r_idx) > NPC_ENEMY) return(t_ptr->npc_foe == m_idx);
	if (npc_role(t_ptr->r_idx) == NPC_ENEMY) return(TRUE);
	/* Stray cats and drunks are not worth a power pack */
	return(r_ptr->level > 1 && !(r_ptr->flags7 & (RF7_NO_DEATH | RF7_NO_TARGET)));
}

/* The nearest enemy, if a player is around to see the fight */
static int npc_find_foe(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	cave_type **zcave = getcave(&m_ptr->wpos);
	int y, x, i, d, best = 99, foe = 0;
	bool seen = FALSE;

	for (i = 1; i <= NumPlayers && !seen; i++)
		if (inarea(&Players[i]->wpos, &m_ptr->wpos) && distance(Players[i]->py, Players[i]->px, m_ptr->fy, m_ptr->fx) <= 24) seen = TRUE;
	if (!seen) return(0);

	for (y = MAX(1, m_ptr->fy - NPC_SIGHT); y <= MIN(MAX_HGT - 2, m_ptr->fy + NPC_SIGHT); y++)
	for (x = MAX(1, m_ptr->fx - NPC_SIGHT * 2); x <= MIN(MAX_WID - 2, m_ptr->fx + NPC_SIGHT * 2); x++) {
		i = zcave[y][x].m_idx;
		if (i <= 0 || i == m_idx) continue;
		d = distance(y, x, m_ptr->fy, m_ptr->fx);
		if (d >= best || !npc_is_foe(m_idx, i) || !los(&m_ptr->wpos, m_ptr->fy, m_ptr->fx, y, x)) continue;
		best = d; foe = i;
	}
	return(foe);
}

/* An enemy who was attacked by one of us: he may turn against him instead of the player */
static bool npc_strike_back(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx], *t_ptr;
	int t_idx = m_ptr->npc_foe, i;

	if (!t_idx) return(FALSE);
	t_ptr = &m_list[t_idx];
	if (t_idx >= m_max || !t_ptr->r_idx || !inarea(&t_ptr->wpos, &m_ptr->wpos) || distance(t_ptr->fy, t_ptr->fx, m_ptr->fy, m_ptr->fx) > 12 ||
	    npc_role(t_ptr->r_idx) <= NPC_ENEMY || !rand_int(20)) {
		m_ptr->npc_foe = 0;
		return(FALSE);
	}
	/* Players next to him are more important */
	for (i = 1; i <= NumPlayers; i++)
		if (inarea(&Players[i]->wpos, &m_ptr->wpos) && distance(Players[i]->py, Players[i]->px, m_ptr->fy, m_ptr->fx) <= 2 && magik(70)) return(FALSE);
	if (m_ptr->confused || m_ptr->stunned > 100 || m_ptr->monfear) return(FALSE);
	if (npc_attack(m_idx, t_idx)) return(TRUE);
	return(npc_step(m_idx, t_ptr->fy, t_ptr->fx, FALSE));
}


/* ---------------------------------- Talking ---------------------------------- */

static cptr npc_direction(int dx, int dy) {
	if (ABS(dx) > 2 * ABS(dy)) return(dx > 0 ? "east" : "west");
	if (ABS(dy) > 2 * ABS(dx)) return(dy > 0 ? "north" : "south");
	return(dy > 0 ? (dx > 0 ? "north-east" : "north-west") : (dx > 0 ? "south-east" : "south-west"));
}

/* Some dungeon nearby, and the way to it */
static bool npc_dungeon_hint(struct worldpos *wpos, char *buf, int len) {
	int w = world_at(wpos), x, y, n = 0, d, i;
	int fx = 0, fy = 0;
	struct dungeon_type *d_ptr;
	bool tower = FALSE;

	for (y = MAX(world_y0(w), wpos->wy - 12); y <= MIN(world_y0(w) + world_hgt(w) - 1, wpos->wy + 12); y++)
	for (x = MAX(world_x0(w), wpos->wx - 12); x <= MIN(world_x0(w) + world_wid(w) - 1, wpos->wx + 12); x++)
	for (i = 0; i < 2; i++) {
		d_ptr = i ? wild_info[y][x].tower : wild_info[y][x].dungeon;
		if (!d_ptr || !d_ptr->type || d_ptr->type == DI_NETHER_REALM || (d_ptr->flags2 & DF2_DELETED)) continue;
		d = MAX(1, 14 - MAX(ABS(x - wpos->wx), ABS(y - wpos->wy)));
		n += d;
		if (rand_int(n) < d) { fx = x; fy = y; tower = i; }
	}
	if (!n) return(FALSE);
	d_ptr = tower ? wild_info[fy][fx].tower : wild_info[fy][fx].dungeon;
	if (fx == wpos->wx && fy == wpos->wy) strnfmt(buf, len, "%s, right here", get_dun_name(fx, fy, tower, d_ptr, 0, FALSE));
	else strnfmt(buf, len, "%s, %s of here", get_dun_name(fx, fy, tower, d_ptr, 0, FALSE), npc_direction(fx - wpos->wx, fy - wpos->wy));
	return(TRUE);
}

/* Some town on this world, and the way to it */
static bool npc_town_hint(struct worldpos *wpos, char *buf, int len) {
	int i, n = 0, pick = -1;

	for (i = 0; i < numtowns; i++) {
		if (world_of(town[i].x, town[i].y) != world_at(wpos) || (town[i].x == wpos->wx && town[i].y == wpos->wy)) continue;
		if (!rand_int(++n)) pick = i;
	}
	if (pick < 0) return(FALSE);
	strnfmt(buf, len, "%s is %s of here", town_profile[town[pick].type].name, npc_direction(town[pick].x - wpos->wx, town[pick].y - wpos->wy));
	return(TRUE);
}

/* One of his sentences. $n = the player's name, $r = his species, $d = a dungeon, $t = a town */
static cptr npc_sentence(int Ind, int m_idx) {
	static char buf[400];
	player_type *p_ptr = Players[Ind];
	npc_kind *n_ptr = npc_get(m_list[m_idx].r_idx);
	char hint[120], *t;
	cptr s;
	int i, n, tries, len;
	bool ok;

	if (!n_ptr) return(NULL);
	for (tries = 0; tries < 12; tries++) {
		/* His own sentences twice as often as those that many people say */
		n = n_ptr->lines * 2;
		for (i = 0; i < n_ptr->sets; i++) n += talk_sets[n_ptr->set[i]].num;
		if (!n) return(NULL);
		n = rand_int(n);
		if (n < n_ptr->lines * 2) s = says[n_ptr->first + n / 2];
		else {
			n -= n_ptr->lines * 2;
			for (i = 0; n >= talk_sets[n_ptr->set[i]].num; i++) n -= talk_sets[n_ptr->set[i]].num;
			s = says[talk_sets[n_ptr->set[i]].first + n];
		}

		ok = TRUE;
		for (t = buf; *s && t < buf + 250; s++) {
			if (*s != '$') { *t++ = *s; continue; }
			switch (*++s) {
			case 'n': strnfmt(hint, sizeof(hint), "%s", p_ptr->name); break;
			case 'r': strnfmt(hint, sizeof(hint), "%s", race_info[p_ptr->prace].title); break;
			case 'd': ok = npc_dungeon_hint(&p_ptr->wpos, hint, sizeof(hint)); break;
			case 't': ok = npc_town_hint(&p_ptr->wpos, hint, sizeof(hint)); break;
			default: ok = FALSE;
			}
			if (!ok) break;
			len = strlen(hint);
			memcpy(t, hint, len);
			t += len;
		}
		if (!ok) continue;
		*t = 0;
		if (buf[0]) return(buf);
	}
	return(NULL);
}

/* Droids beep and animals growl: a sentence that begins with * is no speech */
static void npc_say(int Ind, int m_idx, cptr what) {
	char m_name[MNAME_LEN];

	if (!what) return;
	monster_desc(Ind, m_name, m_idx, 0);
	if (*what == '*') msg_format(Ind, "\377U%^s %s", m_name, what + 1);
	else msg_format(Ind, "\377U%^s: \377w\"%s\"", m_name, what);
}

static cptr police_talk(int Ind) {
	static cptr calm[6] = {
		"Move along.", "Papers in order? Good. Keep it that way.", "Keep your weapon in its holster and we will get along.",
		"Report anything that looks suspicious.", "Nothing to see here.", "Stay in the lit streets, citizen."};
	static cptr militia[5] = {
		"We don't want any trouble in this town.", "I am watching you, stranger.", "Tuskens were seen again. Stay close to the houses at night.",
		"Hurt somebody here and you deal with me.", "Long shift. Two suns. No shade."};

	if (world_at(&Players[Ind]->wpos) == WORLD_CORUSCANT) {
		if (Players[Ind]->pdata[PD_HEAT] > 0) return("I have seen your face somewhere. Behave yourself.");
		return(calm[rand_int(6)]);
	}
	return(militia[rand_int(5)]);
}


/* ----------------------------------- Trade ----------------------------------- */

static int npc_by_id(int Ind, s32b id) {
	int y, x, i;
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);

	if (!zcave || !id) return(0);
	for (y = p_ptr->py - 3; y <= p_ptr->py + 3; y++) for (x = p_ptr->px - 3; x <= p_ptr->px + 3; x++) {
		if (!in_bounds(y, x)) continue;
		i = zcave[y][x].m_idx;
		if (i > 0 && m_list[i].npc_id == id) return(i);
	}
	return(0);
}

static s32b npc_price(object_type *o_ptr) {
	s64b v = object_value(0, o_ptr) * o_ptr->number;

	v = v + v / 4 + 1;
	return(v > 9000000 ? 9000000 : (s32b)v);
}

/* What does he have today? */
static npc_stall *npc_get_stall(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	npc_kind *n_ptr = npc_get(m_ptr->r_idx);
	npc_set *w_ptr;
	npc_stall *s_ptr = NULL;
	int i, k, tries, n;

	if (!n_ptr || !n_ptr->wares) return(NULL);
	if (!m_ptr->npc_id) m_ptr->npc_id = ++last_npc_id;
	for (i = 0; i < NPC_STALLS; i++) {
		if (stalls[i].id == m_ptr->npc_id) { stalls[i].used = turn; return(&stalls[i]); }
		if (!s_ptr || stalls[i].used < s_ptr->used) s_ptr = &stalls[i];
	}

	WIPE(s_ptr, npc_stall);
	s_ptr->id = m_ptr->npc_id;
	s_ptr->used = turn;
	w_ptr = &ware_sets[n_ptr->wares - 1];
	for (n = 0, tries = 0; n < n_ptr->offers && tries < 50 && w_ptr->num; tries++) {
		k = w_ptr->first + rand_int(w_ptr->num);
		for (i = 0; i < n; i++) if (s_ptr->goods[i].k_idx == ware_kind[k]) break;
		if (i < n) continue;
		invcopy(&s_ptr->goods[n], ware_kind[k]);
		s_ptr->goods[n].number = ware_num[k] > 1 ? (ware_num[k] + 1) / 2 + rand_int(ware_num[k] / 2 + 1) : 1;
		apply_magic(&m_ptr->wpos, &s_ptr->goods[n], 5, FALSE, FALSE, FALSE, FALSE, RESF_LOW);
		s_ptr->goods[n].ident |= ID_KNOWN;
		n++;
	}
	return(s_ptr);
}

static void npc_offer(int Ind, int m_idx) {
	npc_stall *s_ptr = npc_get_stall(m_idx);
	object_type *o_ptr;
	char o_name[ONAME_LEN];
	int i, n = 0;

	if (!s_ptr) return;
	partner[Ind] = m_list[m_idx].npc_id;
	for (i = 0; i < NPC_OFFERS; i++) {
		o_ptr = &s_ptr->goods[i];
		if (!o_ptr->k_idx) continue;
		object_aware(Ind, o_ptr);
		object_desc(Ind, o_name, o_ptr, TRUE, 3);
		msg_format(Ind, "\377w  %d) %s for \377y%d\377w credits", i + 1, o_name, npc_price(o_ptr));
		n++;
	}
	if (!n) msg_print(Ind, "\377w  He has nothing left to sell.");
	msg_format(Ind, "\377w  %d) Sell something to him", NPC_OFFERS + 1);
	if (!Players[Ind]->request_id) Send_request_num(Ind, RID_NPC_TRADE, format("Buy (1-%d), sell (%d), or leave (0)? ", NPC_OFFERS, NPC_OFFERS + 1), 0, 0, NPC_OFFERS + 1);
}

/* The answer to that */
void npc_trade(int Ind, int num) {
	player_type *p_ptr = Players[Ind];
	int m_idx = npc_by_id(Ind, partner[Ind]), slot;
	npc_stall *s_ptr;
	object_type *o_ptr;
	s32b price;
	char o_name[ONAME_LEN];

	if (num < 1 || p_ptr->ghost) return;
	if (!m_idx || !(s_ptr = npc_get_stall(m_idx))) { msg_print(Ind, "Nobody is there any more."); return; }
	if (num > NPC_OFFERS) {
		clear_current(Ind);
		p_ptr->current_npc = TRUE;
		msg_print(Ind, "\377wShow him something from your pack.");
		get_item(Ind, ITH_NONE);
		return;
	}
	o_ptr = &s_ptr->goods[num - 1];
	if (!o_ptr->k_idx) { npc_say(Ind, m_idx, "Already sold."); return; }
	price = npc_price(o_ptr);
	if (p_ptr->au < price) { npc_say(Ind, m_idx, "No credits, no goods."); return; }
	if (!inven_carry_okay(Ind, o_ptr, 0x0)) { npc_say(Ind, m_idx, "And where do you want to put it? Your pack is full."); return; }
	p_ptr->au -= price;
	p_ptr->redraw |= PR_GOLD;
	object_desc(Ind, o_name, o_ptr, TRUE, 3);
	msg_format(Ind, "\377GYou buy %s for %d credits.", o_name, price);
	o_ptr->level = 1;
	slot = inven_carry(Ind, o_ptr);
	if (slot >= 0) inven_item_describe(Ind, slot);
	p_ptr->window |= PW_INVEN;
	WIPE(o_ptr, object_type);
}

/* One piece of a stack, with only its own part of the charges */
static void npc_one_of(object_type *one_ptr, object_type *o_ptr) {
	*one_ptr = *o_ptr;
	if (is_magic_device(o_ptr->tval) || o_ptr->tval == TV_SHOT) divide_charged_item(one_ptr, o_ptr, 1);
	one_ptr->number = 1;
}

/* He looks at something that the player wants to sell */
void npc_look_at(int Ind, int item) {
	player_type *p_ptr = Players[Ind];
	int m_idx = npc_by_id(Ind, partner[Ind]);
	object_type *o_ptr, forge, rest;
	s64b v;
	char o_name[ONAME_LEN];

	p_ptr->current_npc = FALSE;
	if (!m_idx || item < 0 || item >= INVEN_PACK) return;
	o_ptr = &p_ptr->inventory[item];
	if (!o_ptr->k_idx) return;
	if (o_ptr->name1 || o_ptr->questor || o_ptr->quest || (o_ptr->owner && o_ptr->owner != p_ptr->id) || o_ptr->tval == TV_KEY || o_ptr->tval == TV_SPECIAL) {
		npc_say(Ind, m_idx, "That is nothing for the street. Keep it.");
		return;
	}
	/* The stores do not take what new characters get for free either */
	if (o_ptr->mode & MODE_STARTER_ITEM) { npc_say(Ind, m_idx, "Beginner's gear? Worthless. Next!"); return; }
	rest = *o_ptr;
	npc_one_of(&forge, &rest);
	v = object_value(Ind, &forge) * 2 / 5;
	/* They carry only so much money */
	v = MIN(v, world_at(&p_ptr->wpos) == WORLD_TATOOINE ? 400 : 12000);
	if (v < 1) { npc_say(Ind, m_idx, "Worthless. Next!"); return; }
	sale_item[Ind] = item;
	sale_price[Ind] = (s32b)v;
	object_desc(Ind, o_name, &forge, TRUE, 3);
	Send_request_cfr(Ind, RID_NPC_SELL, format("He gives you %d credits for %s. Sell it?", (int)v, o_name), 0);
}

void npc_sell(int Ind, bool yes) {
	player_type *p_ptr = Players[Ind];
	int m_idx = npc_by_id(Ind, partner[Ind]), item = sale_item[Ind];
	object_type *o_ptr, forge, rest;

	if (!yes || !m_idx || item < 0 || item >= INVEN_PACK || !sale_price[Ind]) return;
	o_ptr = &p_ptr->inventory[item];
	/* Is it still the same thing? */
	if (!o_ptr->k_idx || (o_ptr->mode & MODE_STARTER_ITEM)) return;
	rest = *o_ptr;
	npc_one_of(&forge, &rest);
	if (MIN(object_value(Ind, &forge) * 2 / 5, world_at(&p_ptr->wpos) == WORLD_TATOOINE ? 400 : 12000) != sale_price[Ind]) return;
	/* The charges of the others stay here */
	*o_ptr = rest;
	inven_item_increase(Ind, item, -1);
	inven_item_describe(Ind, item);
	inven_item_optimize(Ind, item);
	gain_au(Ind, sale_price[Ind], FALSE, FALSE);
	sale_price[Ind] = 0;
	p_ptr->redraw |= PR_GOLD;
	p_ptr->window |= PW_INVEN;
	npc_say(Ind, m_idx, "A pleasure.");
}


/* -------------------------------- Meeting people -------------------------------- */

/* A player walks into somebody. TRUE: nothing else happens. */
/* One sentence of a certain set */
static cptr npc_from_set(cptr name) {
	int i = find_set(name, talk_sets, num_talk_sets);

	if (i < 0 || !talk_sets[i].num) return(NULL);
	return(says[talk_sets[i].first + rand_int(talk_sets[i].num)]);
}
bool npc_bump(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	npc_kind *n_ptr = npc_get(m_ptr->r_idx);
	cave_type **zcave;
	bool again, gang = gang_peace(p_ptr, m_ptr->r_idx) || temple_peace(Ind, m_idx);
	int oy, ox;

	if (!gang && (!n_ptr || !npc_friend(Ind, m_idx))) return(FALSE);
	if (temple_bump(Ind, m_idx)) return(TRUE);

	/* The people of your own gang do not talk, they step aside. So do your own people in a temple. */
	again = gang || (m_ptr->npc_talker == p_ptr->id && turn - m_ptr->npc_talk < cfg.fps * NPC_WALK_AGAIN && turn >= m_ptr->npc_talk);

	/* Squeeze past, right away if in a hurry */
	if ((p_ptr->running || (again && (gang || n_ptr->role != NPC_VENDOR))) && !(m_ptr->extra3 & NPC_POSTED) && (zcave = getcave(&p_ptr->wpos)) && !p_ptr->confused) {
		oy = p_ptr->py; ox = p_ptr->px;
		store_exit(Ind);
		p_ptr->py = m_ptr->fy; p_ptr->px = m_ptr->fx;
		m_ptr->fy = oy; m_ptr->fx = ox;
		zcave[oy][ox].m_idx = m_idx;
		zcave[p_ptr->py][p_ptr->px].m_idx = -Ind;
		update_mon(m_idx, TRUE);
		everyone_lite_spot(&p_ptr->wpos, oy, ox);
		everyone_lite_spot(&p_ptr->wpos, p_ptr->py, p_ptr->px);
		verify_panel(Ind);
		p_ptr->update |= PU_VIEW | PU_LITE | PU_FLOW | PU_DISTANCE;
		p_ptr->window |= PW_OVERHEAD;
		p_ptr->energy -= level_speed(&p_ptr->wpos);
		handle_stuff(Ind);
		return(TRUE);
	}
	if (gang) return(TRUE);
	disturb(Ind, 1, 0);
	if (again && turn - m_ptr->npc_talk < cfg.fps) return(TRUE); /* the key is held down */

	m_ptr->npc_talk = turn;
	m_ptr->npc_talker = p_ptr->id;
	if (npc_murderer(Ind)) { npc_say(Ind, m_idx, npc_from_set(n_ptr->role == NPC_VENDOR || (r_info[m_ptr->r_idx].flags3 & RF3_NONLIVING) ? "murderdroid" : "murderflee")); return(TRUE); }
	if (m_ptr->npc_fear) { npc_say(Ind, m_idx, "Please, don't hurt me!"); return(TRUE); }
	m_ptr->extra2 = 6; /* he stands still for a moment */

	if (n_ptr->role == NPC_POLICE && magik(n_ptr->lines ? 40 : 100)) npc_say(Ind, m_idx, police_talk(Ind));
	else npc_say(Ind, m_idx, npc_sentence(Ind, m_idx));
	if (n_ptr->role == NPC_VENDOR) npc_offer(Ind, m_idx);
	return(TRUE);
}

/* For the look command: one word about him, or NULL */
cptr npc_mood(int Ind, int m_idx) {
	int role = npc_role(m_list[m_idx].r_idx);

	if (temple_champion(Ind, m_idx)) return("friendly, can be challenged");
	if (gang_peace(Players[Ind], m_list[m_idx].r_idx) || temple_peace(Ind, m_idx)) return("friendly");
	if (role <= NPC_ENEMY || m_list[m_idx].wpos.wz) return(NULL);
	if (!npc_friend(Ind, m_idx)) return(NULL);
	if (m_list[m_idx].npc_fear) return("frightened");
	switch (role) {
	case NPC_VENDOR: return("friendly, sells things");
	case NPC_POLICE: return("peaceful");
	}
	return("friendly");
}

/* His turn. FALSE: he acts like any other monster. */
bool npc_act(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	npc_kind *n_ptr = npc_get(m_ptr->r_idx);
	int i, foe, near = 0, best = 99, d;
	player_type *p_ptr;

	if (m_ptr->wpos.wz || m_ptr->special || m_ptr->questor || m_ptr->owner) return(FALSE);
	/* Nobody is there to see him: the map of this place may even be gone */
	if (!getcave(&m_ptr->wpos) || !players_on_depth(&m_ptr->wpos)) return(n_ptr && n_ptr->role != NPC_ENEMY);
	if (!n_ptr || n_ptr->role == NPC_ENEMY) return(npc_strike_back(m_idx));

	/* Is there somebody whom he wants to fight? Then he does that like all monsters.
	   Who the nearest player is does not matter, see npc_peace() in process_monsters(). */
	for (i = 1; i <= NumPlayers; i++) {
		p_ptr = Players[i];
		if (p_ptr->conn == NOT_CONNECTED || !inarea(&p_ptr->wpos, &m_ptr->wpos) || p_ptr->ghost) continue;
		d = distance(p_ptr->py, p_ptr->px, m_ptr->fy, m_ptr->fx);
		if (!npc_friend(i, m_idx) && !p_ptr->admin_dm && d <= 30) {
			m_ptr->csleep = 0;
			if (npc_murderer(i) && n_ptr->role != NPC_POLICE && d <= 12 && p_ptr->mon_vis[m_idx] && turn - last_bark[i] > cfg.fps * 8 && !rand_int(6)) {
				last_bark[i] = turn;
				npc_say(i, m_idx, npc_from_set("murderer"));
			}
			return(FALSE);
		}
		if (d < best) { best = d; near = i; }
	}

	m_ptr->csleep = 0;
	if (m_ptr->confused) m_ptr->confused--;
	if (m_ptr->stunned) m_ptr->stunned--;
	if (m_ptr->monfear) m_ptr->monfear--;
	if (m_ptr->stunned > 100 || m_ptr->confused) return(TRUE);
	/* Bruises heal */
	if (m_ptr->hp < m_ptr->maxhp && !rand_int(8)) { m_ptr->hp = MIN(m_ptr->maxhp, m_ptr->hp + m_ptr->maxhp / 50 + 1); update_health(m_idx); }

	foe = near ? npc_find_foe(m_idx) : 0;

	/* Frightened people run: from the player who did it, or from the criminals */
	if (n_ptr->role == NPC_CITIZEN || n_ptr->role == NPC_VENDOR) {
		/* Those without a weapon run when they see a murderer */
		if (near && best <= 9 && npc_murderer(near) && Players[near]->mon_los[m_idx]) { m_ptr->npc_angry = Players[near]->id; m_ptr->npc_fear = MAX(m_ptr->npc_fear, 5); }
		if (m_ptr->npc_fear) {
			m_ptr->npc_fear--;
			if (near && m_ptr->npc_angry == Players[near]->id) npc_step(m_idx, Players[near]->py, Players[near]->px, TRUE);
			else if (foe) npc_step(m_idx, m_list[foe].fy, m_list[foe].fx, TRUE);
			return(TRUE);
		}
		/* Someone draws a weapon in this street */
		if (foe && (m_ptr->npc_foe == foe || (distance(m_ptr->fy, m_ptr->fx, m_list[foe].fy, m_list[foe].fx) <= 3 && !m_list[foe].csleep && !rand_int(4)))) { m_ptr->npc_fear = 8; return(TRUE); }
	} else if (foe) {
		if (npc_attack(m_idx, foe)) return(TRUE);
		if (npc_step(m_idx, m_list[foe].fy, m_list[foe].fx, FALSE)) return(TRUE);
	}

	/* Small talk */
	if (near && best <= 6 && turn - last_bark[near] > cfg.fps * 25 && !rand_int(40) && Players[near]->mon_vis[m_idx] && Players[near]->store_num == -1 && n_ptr->role != NPC_POLICE) {
		last_bark[near] = turn;
		npc_say(near, m_idx, npc_sentence(near, m_idx));
	}
	if (turn < last_bark[MAX(near, 0)]) last_bark[near] = 0;

	npc_stroll(m_idx);
	return(TRUE);
}

/* The town was drawn anew. Things that lie on the ground must not end up inside of a wall. */
void npc_rescue_items(struct worldpos *wpos) {
	cave_type **zcave = getcave(wpos);
	int i, y, x, d, n = 0;
	object_type *o_ptr;

	if (!zcave) return;
	for (i = 1; i < o_max; i++) {
		o_ptr = &o_list[i];
		if (!o_ptr->k_idx || o_ptr->held_m_idx || o_ptr->embed || !inarea(&o_ptr->wpos, wpos)) continue;
		if (!in_bounds(o_ptr->iy, o_ptr->ix) || cave_floor_bold(zcave, o_ptr->iy, o_ptr->ix) || (zcave[o_ptr->iy][o_ptr->ix].info & CAVE_ICKY)) continue;
		zcave[o_ptr->iy][o_ptr->ix].o_idx = 0;
		for (d = 1; d < 40; d++) {
			for (y = o_ptr->iy - d; y <= o_ptr->iy + d; y++) for (x = o_ptr->ix - d * 2; x <= o_ptr->ix + d * 2; x++) {
				if (!in_bounds(y, x) || !cave_naked_bold(zcave, y, x) || (zcave[y][x].info & CAVE_ICKY)) continue;
				/* each thing gets a spot of its own, so stacks fall apart */
				o_ptr->iy = y; o_ptr->ix = x;
				o_ptr->next_o_idx = 0; o_ptr->stack_pos = 0;
				zcave[y][x].o_idx = i;
				n++;
				d = 99; y = MAX_HGT;
				break;
			}
		}
	}
	if (n) s_printf("NPC: moved %d things out of the walls at %d,%d.\n", n, wpos->wx, wpos->wy);
}
