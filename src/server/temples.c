/* File: temples.c */

/* StarNET: Old Jedi and Sith temples that lie buried in the dungeons, and other places
 * that somebody who can use the Force looks for:
 *
 *  - Temples. On their altars lie holocrons that can't be carried away. Each one teaches one
 *    person one thing, for free, and is used up then. Most of them hold a technique, few a
 *    passive power, which costs a kyber crystal. Others are about a lightsaber form. Some forms
 *    have to be earned in a fight, and those can be earned by everybody.
 *    What a holocron holds is decided when somebody touches it, so that it is always something
 *    that he can use. (force_altar_pick() in force.c)
 *  - Stasis chambers: tiny sealed rooms with one holocron and no guards.
 *  - Crystal caves, and an Imperial vault with a kyber crystal. (The rest about them is in powers.c)
 */

#define SERVER
#include "angband.h"

/* On how many floors is there one? 1 in .. */
#define TEMPLE_RATE	5
#define TEMPLE_RATE_RUINS	2	/* ..where the Jedi lived */
#define STASIS_RATE	6
#define CAVE_RATE	16
#define VAULT_RATE	5
/* .. and how many altars aren't empty? */
#define TEMPLE_FULL	80
/* 1 in so many holds a passive power instead of a technique */
#define PASSIVE_RATE	8
/* 1 in so many temples has a forge for lightsabers */
#define FORGE_RATE	3
/* How many temples have a champion, in percent? */
#define CHAMPION_CHANCE	30
/* The first floor that is deep enough */
#define TEMPLE_LEVEL	5
#define PASSIVE_LEVEL	16
#define CAVE_LEVEL	28
#define VAULT_LEVEL	45

/* What is it? */
#define PLACE_JEDI	1
#define PLACE_SITH	2
#define PLACE_STASIS	3
#define PLACE_CAVE	4
#define PLACE_VAULT	5

/* The left half of each. The last column is the middle, the right half is its mirror image.
 *  % wall  # inner wall  X wall that nothing breaks  . floor  + door  s secret door  ^ trap  S statue
 *  G or g one of its guards  C a guard, or the champion of the temple  g elsewhere: anybody  T an Imperial soldier  * a thing
 *  H an altar  F something about a lightsaber form  = rubble  Y a kyber crystal in the rock  Z a kyber crystal in a case */
typedef struct temple_map {
	byte kind;
	byte hgt;
	cptr row[24];
} temple_map;

static const temple_map maps[] = {
	/* The Hall of the Council */
	{ PLACE_JEDI, 15, {
	"         %%%%%%%",
	"     %%%%%......",
	"   %%%...S...S..",
	"  %%............",
	" %%...##########",
	" %...##..*##....",
	"%%.S.#....#..G..",
	"%....#.g..+...CH",
	"%%.S.#....#..G..",
	" %...##..*##....",
	" %%...#########+",
	"  %%.......G....",
	"   %%%...S...S..",
	"     %%%%%......",
	"         %%%%%%%" } },
	/* A shrine */
	{ PLACE_JEDI, 9, {
	"  %%%%%%%%",
	"%%%.......",
	"%..S.#####",
	"%....#....",
	"%.G..+..CH",
	"%....#....",
	"%..S.#####",
	"%%%.......",
	"  %%%%%%%%" } },
	/* The Archive */
	{ PLACE_JEDI, 13, {
	"%%%%%%%%%%%%%%",
	"%.............",
	"%.S.######.S..",
	"%...#*..*#....",
	"%...#....+..G.",
	"%.S.######....",
	"%............S",
	"%...##########",
	"%FS.#...G.....",
	"%...s....S..CH",
	"%...##########",
	"%......G...S..",
	"%%%%%%%%%%%%%%" } },
	/* The Pyramid */
	{ PLACE_SITH, 16, {
	"               %%",
	"             %%%.",
	"           %%%...",
	"         %%%...##",
	"       %%%...###H",
	"     %%%...###..C",
	"   %%%...###..G..",
	" %%%...###..S....",
	"%%...###.........",
	"%..#############+",
	"%.......#..^.....",
	"%.G..S..+....g...",
	"%.......#*..S....",
	"%...############+",
	"%..............G.",
	"%%%%%%%%%%%%%%%%%" } },
	/* A tomb */
	{ PLACE_SITH, 9, {
	"%%%%%%%%%%",
	"%...^.....",
	"%.######s#",
	"%.#..S....",
	"%.+.....CH",
	"%.#..S....",
	"%.########",
	"%....G....",
	"%%%%%%%%%%" } },
	/* The Arena */
	{ PLACE_SITH, 13, {
	"      %%%%%%%%",
	"   %%%%.......",
	" %%%...#######",
	"%%...###F.....",
	"%..###...S....",
	"%..#.^.....G..",
	"%..+..G..^..CH",
	"%..#.^.....G..",
	"%..###...S....",
	"%%...###*.....",
	" %%%...#######",
	"   %%%%.......",
	"      %%%%%%%%" } },
	/* The Great Temple of the Jedi */
	{ PLACE_JEDI, 21, {
	"      %%%%%%%%%%%%%%%%%",
	"  %%%%%................",
	"%%%....S...S...S...S...",
	"%......................",
	"%..###########+####....",
	"%..#H.C#.........*#..S.",
	"%S.#...+....S.....#....",
	"%..#####..........#+###",
	"%.......+..G...........",
	"%S.######.............G",
	"%..#F..+...S...S...S...",
	"%..#...#...............",
	"%S.#####............G..",
	"%......#...S...S...#+##",
	"%..#####...........#...",
	"%S.#.*.s...........#.C.",
	"%..#..g#...G.......#..H",
	"%..##########+######...",
	"%%%....S...S...S...S...",
	"  %%%%%................",
	"      %%%%%%%%%%%%%%%%%" } },
	/* The School of Blades */
	{ PLACE_JEDI, 13, {
	"%%%%%%%%%%%%%%%%",
	"%...............",
	"%.S..S..S..S..S.",
	"%...............",
	"%.####+####.....",
	"%.#F.....g#..G..",
	"%.#..S.S..+.....",
	"%.#.......#....F",
	"%.####+####.....",
	"%............G..",
	"%.S..S..S..S....",
	"%..............H",
	"%%%%%%%%%%%%%%%%" } },
	/* The Great Temple of the Sith */
	{ PLACE_SITH, 21, {
	"                  %%%%",
	"               %%%%...",
	"            %%%%......",
	"         %%%%....#####",
	"      %%%%....####...H",
	"   %%%%....####.....C.",
	"%%%%....####.....S....",
	"%....####...^.........",
	"%..###H#......G...#+##",
	"%..#..C#..S.......#...",
	"%..#...+..........+...",
	"%..#######+########..^",
	"%....................G",
	"%.S...S...S...S...S...",
	"%.....................",
	"%..#######s#########+#",
	"%..#F....#..*#........",
	"%..#..S..+..g#...S...G",
	"%..#.....#...#..^.....",
	"%..###########........",
	"%%%%%%%%%%%%%%%%%%%%%%" } },
	/* The Pit of Blades */
	{ PLACE_SITH, 13, {
	"    %%%%%%%%%%",
	"  %%%.........",
	" %%...#######.",
	"%%..###.....#+",
	"%..##F........",
	"%..#....^...G.",
	"%..+..S.......",
	"%..#....^....F",
	"%..##F........",
	"%%..###.....#s",
	" %%...#######.",
	"  %%%........H",
	"    %%%%%%%%%%" } },
	/* Stasis chambers: a way around, but no door that anybody can see */
	{ PLACE_STASIS, 7, {
	"%%%%%%%",
	"%......",
	"%.#####",
	"%.s...H",
	"%.#####",
	"%......",
	"%%%%%%%" } },
	{ PLACE_STASIS, 9, {
	"    %%%%",
	"  %%%...",
	" %%...##",
	" %...##.",
	"%%..##.H",
	" %...##.",
	" %%...#s",
	"  %%%...",
	"    %%%%" } },
	/* Crystal caves */
	{ PLACE_CAVE, 11, {
	"     %%%%%%%%%",
	"   %%%==......",
	" %%%=...g..###",
	" %=...###...#Y",
	"%%..###.......",
	"%......g...#..",
	"%%..##......g.",
	" %=...##..#...",
	" %%%=.......##",
	"   %%%=.......",
	"     %%%%%%%.%" } },
	{ PLACE_CAVE, 9, {
	"   %%%%%%%%%%",
	" %%%=...#....",
	"%%Y#..g.....#",
	"%...#....##..",
	"%.g....#...g.",
	"%=..#....#...",
	"%%=...g.....=",
	" %%%....#....",
	"   %%%%%%%%%." } },
	/* The Emperor collects kyber */
	{ PLACE_VAULT, 13, {
	"%%%%%%%%%%%%%%",
	"%.............",
	"%.XXXXXXXXXXXX",
	"%.X..T....T..T",
	"%.X...........",
	"%.X..XXXXXXXXX",
	"%.X.TX*.T.X..T",
	"%.X..+....+..Z",
	"%.X..X*.T.X..T",
	"%.X..XXXXXXXXX",
	"%.X...T...T..T",
	"%.XXXXXXXXXXX+",
	"%%%%%%%%%%%%%." } },
};
#define MAPS	((int)(sizeof(maps) / sizeof(maps[0])))

/* Who guards them? From weak to strong */
static const int jedi_guards[] = { 1104, 417, 456, 511, 699, 605, 661, 1563, 1259, 0 };
static const int sith_guards[] = { 1105, 497, 597, 647, 652, 731, 1221, 1219, 0 };
/* Other Sith who have a name. (The Jedi of this time don't.) */
static const int sith_named[] = { 818, 819, 831, 1097, 1275, 1286, 1290, 0 };
/* If all of them are much too weak for this floor: how many levels are they below it, and how much faster at most? */
#define GUARD_BELOW	15
#define GUARD_FASTER	15

/* What can lie in this dungeon? 0 = nothing, 1 = Jedi, 2 = Sith, 3 = both */
static int temples_in(int type) {
	switch (type) {
	case DI_JEDI_TEMPLE: return(1);
	case DI_FORTRESS_VADER: case DI_CORVAX: case DI_IMPERIAL_PALACE: return(2);
	/* buildings, ships and a stomach */
	case 2: case 3: case 6: case 9: case 16: case 17: case 18: case 25:
	case 33: case 34: case 35: case 38: case 44: case 45: case 46: case 47: case 48: case 49: case 51: case 54:
		return(0);
	}
	return(3);
}

/* One of the guards, if there is one for this depth */
static void place_guard(struct worldpos *wpos, int y, int x, bool sith) {
	const int *g = sith ? sith_guards : jedi_guards;
	int lev = getlevel(wpos), i, pick = 0;
	monster_type *m_ptr;
	cave_type **zcave = getcave(wpos);

	for (i = 0; g[i]; i++) {
		if (r_info[g[i]].level > lev + 8) break;
		/* mostly the strongest */
		if (!pick || rand_int(3)) pick = g[i];
	}
	if (!pick) pick = g[0];
	summon_override_checks = SO_ALL & ~SO_SURFACE;
	(void)place_monster_one(wpos, y, x, pick, 0, 0, TRUE, 0, 0);
	summon_override_checks = SO_NONE;

	/* Deep down only the best are left */
	if (zcave[y][x].m_idx <= 0 || lev <= r_info[pick].level + 25) return;
	m_ptr = &m_list[zcave[y][x].m_idx];
	if (m_ptr->r_idx != pick || m_ptr->level >= lev - GUARD_BELOW) return;
	m_ptr->exp = MONSTER_EXP(lev - GUARD_BELOW);
	monster_check_experience(zcave[y][x].m_idx, TRUE);
	m_ptr->mspeed = MIN(m_ptr->mspeed, r_info[pick].speed + GUARD_FASTER);
	m_ptr->speed = MIN(m_ptr->speed, m_ptr->mspeed);
}

/* Who guards the Emperor's things? */
static bool vault_soldier(int r_idx) {
	return((r_info[r_idx].flags3 & RF3_DEMON) && (r_info[r_idx].d_char == 'u' || r_info[r_idx].d_char == 'U') && !(r_info[r_idx].flags1 & RF1_UNIQUE));
}

/* The strongest of all */
static void place_champion(struct worldpos *wpos, int y, int x, bool sith) {
	int lev = getlevel(wpos), i;

	i = lev < 32 ? 0 : (lev < 58 ? 1 : 2);
	summon_override_checks = SO_ALL & ~SO_SURFACE;
	(void)place_monster_one(wpos, y, x, RI_CHAMPION_FIRST + i + (sith ? TEMPLE_CHAMPIONS : 0), 0, 0, TRUE, 0, 0);
	summon_override_checks = SO_NONE;
}

/* A thing that waits for somebody. It stays where it is.
 * pval = ALTAR_.., bpval = what it holds + 1 (0 = nobody has touched it yet), xtra1 = 1 if the Sith made it, xtra2 = the floor */
static void place_altar(struct worldpos *wpos, int y, int x, int what, bool sith) {
	object_type forge;

	invcopy(&forge, lookup_kind(TV_SPECIAL, what >= ALTAR_FORM ? SV_ALTAR_FORM : SV_ALTAR));
	forge.number = 1;
	forge.pval = what;
	forge.bpval = 0;
	forge.xtra1 = sith ? 1 : 0;
	forge.xtra2 = getlevel(wpos);
	forge.marked2 = ITEM_REMOVAL_NEVER;
	object_known(&forge);
	drop_near(TRUE, 0, &forge, -1, wpos, y, x);
}

/* An old forge, where somebody can build his own lightsaber (see ownsaber.c). It stands in the open, so that it is
 * never in anybody's way: all grids around it are free. */
static bool place_forge(struct worldpos *wpos, int y0, int x0, int hgt, int wid) {
	cave_type **zcave = getcave(wpos), *c_ptr;
	struct c_special *cs_ptr;
	int tries, y, x, i;

	for (tries = 0; tries < 2000; tries++) {
		y = y0 + 1 + rand_int(hgt - 2);
		x = x0 + 1 + rand_int(wid - 2);
		if (!in_bounds(y, x)) continue;
		for (i = 0; i < 9; i++) {
			/* If it is too narrow in here, the corners may be walls */
			if (tries > 1500 && i >= 4 && i < 8) continue;
			c_ptr = &zcave[y + ddy_ddd[i]][x + ddx_ddd[i]];
			if (!(c_ptr->info & CAVE_ICKY) || (c_ptr->feat != FEAT_TILE && c_ptr->feat != FEAT_VOLCANIC)) break;
		}
		c_ptr = &zcave[y][x];
		if (i < 9 || c_ptr->m_idx || c_ptr->o_idx || c_ptr->special) continue;
		if (!(cs_ptr = AddCS(c_ptr, CS_SHOP))) return(FALSE);
		c_ptr->feat = FEAT_SHOP;
		c_ptr->info |= CAVE_NOPK;
		cs_ptr->sc.omni = STORE_FORGE;
		s_printf("TEMPLES: forge at %d,%d.\n", x, y);
		return(TRUE);
	}
	return(FALSE);
}

static bool temple_build(struct worldpos *wpos, const temple_map *m, int by, int bx) {
	cave_type **zcave = getcave(wpos), *c_ptr;
	struct dun_level *l_ptr = getfloor(wpos);
	int half = strlen(m->row[0]), wid, x, y, mx, my, x0, y0, xc, yc, lev = getlevel(wpos);
	bool flip = magik(50), sith = m->kind == PLACE_SITH, champion = magik(CHAMPION_CHANCE);
	bool temple = m->kind == PLACE_JEDI || m->kind == PLACE_SITH;
	char c;

	/* (rows may be shorter than the longest one: nothing is there) */
	for (y = 0; y < m->hgt; y++) half = MAX(half, (int)strlen(m->row[y]));
	wid = half * 2 - 1;

	if (!zcave || !l_ptr) return(FALSE);
	if (!room_alloc(wpos, wid + 2, m->hgt + 2, FALSE, by, bx, &xc, &yc)) return(FALSE);
	x0 = xc - wid / 2;
	y0 = yc - m->hgt / 2;
	if (x0 < 1 || y0 < 1 || x0 + wid >= l_ptr->wid - 1 || y0 + m->hgt >= l_ptr->hgt - 1) return(FALSE);

#define MAP_AT(Y, X) ((X) < (int)strlen(m->row[Y]) ? m->row[Y][X] : ' ')
	/* The walls first */
	for (y = 0; y < m->hgt; y++) for (x = 0; x < wid; x++) {
		my = flip ? m->hgt - 1 - y : y;
		mx = x < half ? x : wid - 1 - x;
		if ((c = MAP_AT(my, mx)) == ' ') continue;
		/* Only one crystal */
		if (c == 'Y' && mx != half - 1 && x >= half) c = '#';
		c_ptr = &zcave[y0 + y][x0 + x];
		delete_monster(wpos, y0 + y, x0 + x, TRUE);
		c_ptr->info |= CAVE_ROOM;
		if (m->kind != PLACE_CAVE) c_ptr->info |= CAVE_ICKY;
		if (m->kind == PLACE_STASIS) c_ptr->info |= CAVE_GLOW;
		switch (c) {
		case '%': c_ptr->feat = m->kind == PLACE_CAVE ? FEAT_WALL_EXTRA : FEAT_WALL_OUTER; break;
		case '#': c_ptr->feat = m->kind == PLACE_CAVE ? FEAT_WALL_EXTRA : FEAT_WALL_INNER; break;
		case 'X': c_ptr->feat = FEAT_PERM_INNER; break;
		case 'S': c_ptr->feat = FEAT_STATUE; break;
		case '=': c_ptr->feat = FEAT_RUBBLE; break;
		case 'Y': c_ptr->feat = FEAT_KYBER; break;
		case '+': c_ptr->feat = FEAT_DOOR_HEAD + (m->kind == PLACE_VAULT ? 5 : 0); break;
		case 's': c_ptr->feat = FEAT_DOOR_HEAD; vault_secret_door(wpos, y0 + y, x0 + x); break;
		default:
			if (m->kind == PLACE_CAVE || m->kind == PLACE_VAULT) c_ptr->feat = FEAT_FLOOR;
			else c_ptr->feat = c == 'H' || c == 'F' ? FEAT_CARPET : (sith ? FEAT_VOLCANIC : FEAT_TILE);
		}
	}
	/* Then what lives and lies in there */
	if (m->kind == PLACE_VAULT) {
		get_mon_num_hook = vault_soldier;
		get_mon_num2_hook = NULL;
		get_mon_num_prep(getdungeon(wpos)->type, NULL);
	}
	for (y = 0; y < m->hgt; y++) for (x = 0; x < wid; x++) {
		my = flip ? m->hgt - 1 - y : y;
		mx = x < half ? x : wid - 1 - x;
		c = MAP_AT(my, mx);
		switch (c) {
		case '^': place_trap(wpos, y0 + y, x0 + x, 0); break;
		case 'C':
			/* Only one of them */
			if (champion) {
				place_champion(wpos, y0 + y, x0 + x, sith);
				champion = FALSE;
				break;
			}
			/* Fall through */
		case 'G': place_guard(wpos, y0 + y, x0 + x, sith); break;
		case 'g': case 'T':
			/* In a temple there are only its own people */
			if (temple) {
				place_guard(wpos, y0 + y, x0 + x, sith);
				break;
			}
			monster_level = lev + (c == 'T' ? 10 : 5);
			place_monster(wpos, y0 + y, x0 + x, c != 'T', c != 'T');
			monster_level = lev;
			break;
		case '*':
			if (magik(60)) place_object(0, wpos, y0 + y, x0 + x, FALSE, FALSE, FALSE, m->kind == PLACE_VAULT ? RESF_MID : RESF_LOW, default_obj_theme, 0, ITEM_REMOVAL_NEVER, FALSE);
			break;
		case 'H':
			if (temple && !magik(TEMPLE_FULL)) break;
			if (m->kind == PLACE_STASIS) sith = magik(50);
			place_altar(wpos, y0 + y, x0 + x, lev >= PASSIVE_LEVEL && !rand_int(PASSIVE_RATE) ? ALTAR_PASSIVE : ALTAR_TECH, sith);
			break;
		case 'F':
			if (magik(65)) place_altar(wpos, y0 + y, x0 + x, magik(50) ? ALTAR_DUEL : ALTAR_FORM, sith);
			break;
		case 'Z': kyber_place(wpos, y0 + y, x0 + x); break;
		}
	}
	if (m->kind == PLACE_VAULT) {
		get_mon_num_hook = dungeon_aux;
		get_mon_num_prep(getdungeon(wpos)->type, NULL);
	}
	l_ptr->flags2 |= LF2_VAULT;
	if (temple) {
		l_ptr->temple |= sith ? 2 : 1;
		l_ptr->temple_x1 = x0;
		l_ptr->temple_x2 = x0 + wid - 1;
		l_ptr->temple_y1 = y0;
		l_ptr->temple_y2 = y0 + m->hgt - 1;
		if (!rand_int(FORGE_RATE) && place_forge(wpos, y0, x0, m->hgt, wid)) l_ptr->temple |= 4;
	}
	s_printf("TEMPLES: place %d on %d,%d,%d (level %d) at %d,%d.\n", m->kind, wpos->wx, wpos->wy, wpos->wz, lev, x0 + wid / 2, y0 + m->hgt / 2);
	return(TRUE);
}

/* Find some room for it */
static bool place_somewhere(struct worldpos *wpos, int kind, int rows, int cols) {
	int i, k;

	for (i = 0; i < 90; i++) {
		k = rand_int(MAPS);
		if (maps[k].kind != kind) continue;
		if (temple_build(wpos, &maps[k], rand_int(rows), rand_int(cols))) return(TRUE);
	}
	return(FALSE);
}

/* For dungeon masters: what the next floor that is made will have ('/temple <number>') */
int temple_wanted = 0;

/* Called when a floor is made, before its other rooms. (rows, cols: how many blocks for rooms there are) */
void temple_place(struct worldpos *wpos, int rows, int cols) {
	struct dungeon_type *d_ptr = getdungeon(wpos);
	int kind, lev = getlevel(wpos);

	if (!d_ptr || lev < TEMPLE_LEVEL) return;
	if (temple_wanted) {
		(void)place_somewhere(wpos, temple_wanted, rows, cols);
		temple_wanted = 0;
		return;
	}
	kind = temples_in(d_ptr->type);

	/* There is more to find where the Jedi lived */
	if (kind && !rand_int(d_ptr->type == DI_JEDI_TEMPLE ? TEMPLE_RATE_RUINS : TEMPLE_RATE))
		(void)place_somewhere(wpos, kind == 3 ? PLACE_JEDI + rand_int(2) : kind, rows, cols);

	/* Jabba has collected some of these, too */
	if ((kind || d_ptr->type == 3) && !rand_int(STASIS_RATE)) (void)place_somewhere(wpos, PLACE_STASIS, rows, cols);

	/* Only where there is real rock around */
	if (kind == 3 && lev >= CAVE_LEVEL && !rand_int(CAVE_RATE)) (void)place_somewhere(wpos, PLACE_CAVE, rows, cols);
	if (d_ptr->type == 2 && lev >= VAULT_LEVEL && !rand_int(VAULT_RATE)) (void)place_somewhere(wpos, PLACE_VAULT, rows, cols);
}


/* ------------------------------ Among your own ------------------------------ */

/* Jedi and Jedi Temple Guards are safe in a temple of the Jedi, and Sith in one of the Sith: nobody of their own side
 * attacks them there, and they know the traps. Outside of a temple all of them are enemies as usual.
 * A fight for a lightsaber form is something else, and the champion can be challenged, too: then only he fights.
 * And whoever attacks his own people has all of them against him,
 * as long as this floor exists. */

/* Is there a temple? 0 = no, 1 = of the Jedi, 2 = of the Sith */
int temple_at(struct worldpos *wpos, int y, int x) {
	struct dun_level *l_ptr;
	cave_type **zcave;

	if (!wpos->wz || !(l_ptr = getfloor(wpos)) || !(l_ptr->temple & 3) || !(zcave = getcave(wpos))) return(0);
	if (x < l_ptr->temple_x1 || x > l_ptr->temple_x2 || y < l_ptr->temple_y1 || y > l_ptr->temple_y2) return(0);
	if (!(zcave[y][x].info & CAVE_ICKY)) return(0);
	return((l_ptr->temple & 1) ? 1 : 2);
}

static int side_of_player(player_type *p_ptr) {
	switch (p_ptr->pclass) {
	case CLASS_JEDI: case CLASS_TEMPLE_GUARD: return(1);
	case CLASS_SITH: return(2);
	}
	return(0);
}

static bool is_champion(int r_idx) {
	return(r_idx >= RI_CHAMPION_FIRST && r_idx <= RI_CHAMPION_LAST);
}

static int side_of_monster(int r_idx) {
	int i;

	if (is_champion(r_idx)) return(r_idx < RI_CHAMPION_FIRST + TEMPLE_CHAMPIONS ? 1 : 2);
	for (i = 0; jedi_guards[i]; i++) if (jedi_guards[i] == r_idx) return(1);
	for (i = 0; sith_guards[i]; i++) if (sith_guards[i] == r_idx) return(2);
	for (i = 0; sith_named[i]; i++) if (sith_named[i] == r_idx) return(2);
	return(0);
}

/* Is he in a temple of his own side, and welcome there? */
bool temple_home(int Ind) {
	player_type *p_ptr = Players[Ind];
	int side = side_of_player(p_ptr);

	return(side && temple_at(&p_ptr->wpos, p_ptr->py, p_ptr->px) == side && p_ptr->temple_foe != getfloor(&p_ptr->wpos)->id);
}

/* Does this one leave him alone, because one of them stands in the temple that belongs to both?
   (called often, so what is quick to find out comes first) */
bool temple_peace(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	struct dun_level *l_ptr;
	int side;

	if (!m_ptr->wpos.wz || !(side = side_of_player(p_ptr)) || !inarea(&m_ptr->wpos, &p_ptr->wpos)) return(FALSE);
	if (!(l_ptr = getfloor(&m_ptr->wpos)) || (l_ptr->temple & 3) != side) return(FALSE);
	if (p_ptr->temple_foe == l_ptr->id || m_ptr->npc_angry == p_ptr->id) return(FALSE);
	if (m_ptr->special || m_ptr->questor || m_ptr->pet || m_ptr->owner) return(FALSE);

	/* He fights only against the one who asked for it */
	if (m_ptr->fs_duel ? m_ptr->fs_duel == p_ptr->id : side_of_monster(m_ptr->r_idx) != side) return(FALSE);
	return(temple_at(&m_ptr->wpos, m_ptr->fy, m_ptr->fx) || temple_at(&p_ptr->wpos, p_ptr->py, p_ptr->px));
}

/* Is this a champion of his own side who can be challenged? */
bool temple_champion(int Ind, int m_idx) {
	return(is_champion(m_list[m_idx].r_idx) && !m_list[m_idx].fs_duel && temple_peace(Ind, m_idx));
}

/* From now on these two fight, and nobody else */
static void temple_challenge(int Ind, int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];

	m_ptr->fs_duel = Players[Ind]->id;
	m_ptr->fs_duel_form = 0;
	m_ptr->csleep = 0;
	update_health(m_idx);
	msg_print(Ind, "\377yThe champion ignites a blade. This is only between the two of you.");
	s_printf("TEMPLES: %s (%d) has challenged %s.\n", Players[Ind]->name, Players[Ind]->lev, r_name_get(m_ptr));
}

/* He walks into one of his own people. FALSE: they only change places. */
bool temple_bump(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	bool asked;

	if (!temple_peace(Ind, m_idx)) return(FALSE);
	if (m_ptr->fs_duel) {
		msg_print(Ind, "This is not your fight.");
		return(TRUE);
	}
	if (p_ptr->running || !temple_champion(Ind, m_idx)) return(FALSE);

	/* While he thinks about it, nothing happens. If he said no and walks on, he gets past. */
	asked = m_ptr->npc_talker == p_ptr->id && turn >= m_ptr->npc_talk && turn - m_ptr->npc_talk < cfg.fps * 5;
	if (asked) return(p_ptr->altar_ask < 0);
	disturb(Ind, 1, 0);
	m_ptr->npc_talker = p_ptr->id;
	m_ptr->npc_talk = turn;
	p_ptr->altar_ask = -m_idx;
	msg_print(Ind, "\377yThis is the champion of the temple.");
	Send_request_cfr(Ind, RID_ALTAR, "Challenge the champion to a duel?", 2);
	return(TRUE);
}

static void temple_answer(int Ind, bool yes) {
	int i;

	/* (his number may have changed in the meantime) */
	for (i = 1; i < m_max; i++) {
		if (!m_list[i].r_idx || m_list[i].npc_talker != Players[Ind]->id || !temple_champion(Ind, i)) continue;
		if (yes) temple_challenge(Ind, i);
		else m_list[i].npc_talk = turn;
		return;
	}
}

/* He attacks one of them */
void temple_betray(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr;
	int i, side = side_of_player(p_ptr);

	if (!temple_peace(Ind, m_idx)) return;
	/* That is a challenge, and the others only watch */
	if (temple_champion(Ind, m_idx)) {
		temple_challenge(Ind, m_idx);
		return;
	}
	p_ptr->temple_foe = getfloor(&p_ptr->wpos)->id;
	for (i = 1; i < m_max; i++) {
		m_ptr = &m_list[i];
		if (!m_ptr->r_idx || !inarea(&m_ptr->wpos, &p_ptr->wpos)) continue;
		if (!m_ptr->fs_duel && side_of_monster(m_ptr->r_idx) != side) continue;
		m_ptr->npc_angry = p_ptr->id;
		m_ptr->csleep = 0;
	}
	msg_print(Ind, "\377rYou have attacked your own people. Now everybody in this temple is your enemy.");
	s_printf("TEMPLES: %s has attacked his own people.\n", p_ptr->name);
}


/* ------------------------------ At the altar ------------------------------ */

bool is_altar(object_type *o_ptr) {
	return(o_ptr->tval == TV_SPECIAL && (o_ptr->sval == SV_ALTAR || o_ptr->sval == SV_ALTAR_FORM));
}

/* A player steps on it, or wants to take it */
void altar_touch(int Ind, int o_idx) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr = &o_list[o_idx];
	int s;
	cptr why;
	char name[80], desc[200];

	if (p_ptr->ghost) return;
	disturb(Ind, 0, 0);

	/* A lightsaber form */
	if (o_ptr->pval >= ALTAR_FORM) {
		if (!get_skill(p_ptr, SKILL_SABER)) {
			msg_print(Ind, "You see drawings of a lightsaber fight. They mean nothing to somebody who never trained with one.");
			return;
		}
		if (!o_ptr->bpval || form_knows(p_ptr, o_ptr->bpval - 1)) {
			s = form_pick(p_ptr);
			if (!s) {
				msg_print(Ind, "You see drawings of a lightsaber fight. You know all of these moves.");
				return;
			}
			o_ptr->bpval = s + 1;
		}
		s = o_ptr->bpval - 1;
		strcpy(name, string_exec_lua(0, format("return form_name(%d)", s)));
		strcpy(desc, string_exec_lua(0, format("return form_desc(%d)", s)));
		p_ptr->altar_ask = o_idx;
		if (o_ptr->pval == ALTAR_DUEL) {
			msg_format(Ind, "\377yThe drawings show %s. Somebody still guards them, and teaches only those who win.", name);
			msg_format(Ind, "\377s%s", desc);
			Send_request_cfr(Ind, RID_ALTAR, format("Fight for %s?", name), 1);
		} else {
			msg_format(Ind, "\377yThe drawings show %s.", name);
			msg_format(Ind, "\377s%s", desc);
			Send_request_cfr(Ind, RID_ALTAR, format("Learn %s?", name), 2);
		}
		return;
	}

	/* A holocron */
	if (!force_user(p_ptr)) {
		msg_print(Ind, "A holocron floats above the altar. It stays dark, and you can't take it with you.");
		return;
	}
	s = o_ptr->bpval - 1;
	if (s < 0 || force_altar_reason(Ind, s)[0]) {
		s = force_altar_pick(Ind, o_ptr->xtra2, o_ptr->xtra1 != 0, o_ptr->pval == ALTAR_PASSIVE);
		if (s < 0) {
			msg_print(Ind, "The holocron shows you nothing that you don't know already.");
			return;
		}
		o_ptr->bpval = s + 1;
	}
	why = force_altar_reason(Ind, s);
	if (why[0]) {
		msg_format(Ind, "\377yThe holocron holds %s. \377w%s", school_spells[s].name, why);
		return;
	}
	if (o_ptr->pval == ALTAR_PASSIVE && !kyber_count(Ind)) {
		msg_print(Ind, "\377yYou need a kyber crystal to open this holocron.");
		return;
	}
	strcpy(desc, string_exec_lua(0, format("return power_line(%d)", s)));
	p_ptr->altar_ask = o_idx;
	if (o_ptr->pval == ALTAR_PASSIVE) {
		msg_format(Ind, "\377yThe holocron holds a passive power: \377G%s\377y. It will be a part of you forever.", school_spells[s].name);
		msg_format(Ind, "\377s%s", desc);
		Send_request_cfr(Ind, RID_ALTAR, format("Give a kyber crystal for %s?", school_spells[s].name), 2);
	} else {
		msg_format(Ind, "\377yThe holocron holds \377G%s\377y.", school_spells[s].name);
		msg_format(Ind, "\377s%s", desc);
		Send_request_cfr(Ind, RID_ALTAR, format("Learn %s? It costs nothing.", school_spells[s].name), 1);
	}
}

/* The answer */
void altar_confirm(int Ind, bool yes) {
	player_type *p_ptr = Players[Ind];
	int o_idx = p_ptr->altar_ask, s, what;
	object_type *o_ptr;
	cave_type **zcave = getcave(&p_ptr->wpos);

	p_ptr->altar_ask = 0;
	if (o_idx < 0) {
		if (!p_ptr->ghost && !p_ptr->death) temple_answer(Ind, yes);
		return;
	}
	if (!yes || !zcave || p_ptr->ghost || p_ptr->death) return;

	/* Is it still there, and he, too? */
	if (o_idx <= 0 || zcave[p_ptr->py][p_ptr->px].o_idx != o_idx) return;
	o_ptr = &o_list[o_idx];
	if (!is_altar(o_ptr) || !o_ptr->bpval) return;
	s = o_ptr->bpval - 1;
	what = o_ptr->pval;

	if (what >= ALTAR_FORM) {
		if (form_knows(p_ptr, s) || !get_skill(p_ptr, SKILL_SABER)) return;
		p_ptr->energy -= level_speed(&p_ptr->wpos);
		if (what == ALTAR_DUEL) {
			/* It stays: others can fight, too */
			if (!forms_duel_start(Ind, s, p_ptr->py, p_ptr->px, o_ptr->xtra2, magik(50))) msg_print(Ind, "Nothing happens.");
			return;
		}
		form_learn(Ind, s);
		msg_print(Ind, "The old drawings crumble under your fingers.");
		delete_object_idx(o_idx, TRUE);
		return;
	}

	if (force_altar_reason(Ind, s)[0]) return;
	if (what == ALTAR_PASSIVE && !kyber_pay(Ind)) return;
	p_ptr->energy -= level_speed(&p_ptr->wpos);
	msg_print(Ind, what == ALTAR_PASSIVE ? "The crystal burns up in the holocron, and the light goes into you." : "The holocron opens. Then it goes dark and falls to dust.");
	delete_object_idx(o_idx, TRUE);
	force_altar_learn(Ind, s);
}

/* You notice where you are */
void temple_enter(int Ind) {
	player_type *p_ptr = Players[Ind];
	struct dun_level *l_ptr;
	cave_type **zcave;
	int f;

	if (!p_ptr->wpos.wz || !(l_ptr = getfloor(&p_ptr->wpos)) || !l_ptr->temple || p_ptr->temple_seen == l_ptr->id) return;
	if (!(zcave = getcave(&p_ptr->wpos)) || !(zcave[p_ptr->py][p_ptr->px].info & CAVE_ICKY)) return;
	f = zcave[p_ptr->py][p_ptr->px].feat;
	if (f == FEAT_TILE && (l_ptr->temple & 1)) msg_print(Ind, "\377BStatues with hoods and sabers. This was a temple of the Jedi.");
	else if (f == FEAT_VOLCANIC && (l_ptr->temple & 2)) msg_print(Ind, "\377RBlack stone, and red runes on the walls. This was a temple of the Sith.");
	else return;
	if (temple_home(Ind)) msg_print(Ind, "\377GYou are among your own people here. They will not attack you.");
	if (l_ptr->temple & 4) msg_print(Ind, "\377oThere is a smell of hot metal. An old forge must be somewhere in here.");
	p_ptr->temple_seen = l_ptr->id;
}
