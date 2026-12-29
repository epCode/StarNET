/* File: temples.c */

/* StarNET: Old Jedi and Sith temples that lie buried in the dungeons.
 *
 * On the altar of most of them lies a holocron with one of the better
 * techniques of the Force (force_altar() in force.c decides which).
 */

#define SERVER
#include "angband.h"

/* On how many floors is there one? 1 in .. */
#define TEMPLE_RATE	8
/* .. and how many altars aren't empty? */
#define TEMPLE_FULL	80
/* The first floor that is deep enough */
#define TEMPLE_LEVEL	5

/* The left half of each. The last column is the middle, the right half is its mirror image.
 *  % wall  # inner wall  . floor  + door  s secret door  ^ trap  S statue
 *  G one of its guards  g somebody else  * a thing  H the altar */
typedef struct temple_map {
	bool sith;
	byte hgt;
	cptr row[18];
} temple_map;

static const temple_map maps[] = {
	/* The Hall of the Council */
	{ FALSE, 15, {
	"         %%%%%%%",
	"     %%%%%......",
	"   %%%...S...S..",
	"  %%............",
	" %%...##########",
	" %...##..*##....",
	"%%.S.#....#..G..",
	"%....#.g..+....H",
	"%%.S.#....#..G..",
	" %...##..*##....",
	" %%...#########+",
	"  %%.......G....",
	"   %%%...S...S..",
	"     %%%%%......",
	"         %%%%%%%" } },
	/* A shrine */
	{ FALSE, 9, {
	"  %%%%%%%%",
	"%%%.......",
	"%..S.#####",
	"%....#....",
	"%.G..+..GH",
	"%....#....",
	"%..S.#####",
	"%%%.......",
	"  %%%%%%%%" } },
	/* The Archive */
	{ FALSE, 13, {
	"%%%%%%%%%%%%%%",
	"%.............",
	"%.S.######.S..",
	"%...#*..*#....",
	"%...#....+..G.",
	"%.S.######....",
	"%............S",
	"%...##########",
	"%.S.#...G.....",
	"%...s....S...H",
	"%...##########",
	"%......G...S..",
	"%%%%%%%%%%%%%%" } },
	/* The Pyramid */
	{ TRUE, 16, {
	"               %%",
	"             %%%.",
	"           %%%...",
	"         %%%...##",
	"       %%%...###H",
	"     %%%...###...",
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
	{ TRUE, 9, {
	"%%%%%%%%%%",
	"%...^.....",
	"%.######s#",
	"%.#..S....",
	"%.+.....GH",
	"%.#..S....",
	"%.########",
	"%....G....",
	"%%%%%%%%%%" } },
	/* The Arena */
	{ TRUE, 13, {
	"      %%%%%%%%",
	"   %%%%.......",
	" %%%...#######",
	"%%...###*.....",
	"%..###...S....",
	"%..#.^.....G..",
	"%..+..G..^...H",
	"%..#.^.....G..",
	"%..###...S....",
	"%%...###*.....",
	" %%%...#######",
	"   %%%%.......",
	"      %%%%%%%%" } },
};
#define MAPS	((int)(sizeof(maps) / sizeof(maps[0])))

/* Who guards them? From weak to strong */
static const int jedi_guards[] = { 1104, 417, 456, 511, 699, 605, 661, 0 };
static const int sith_guards[] = { 1105, 497, 597, 647, 652, 731, 0 };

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
	int lev = getlevel(wpos), i, n = 0, pick = 0, old = monster_level;

	for (i = 0; g[i]; i++) {
		if (r_info[g[i]].level > lev + 8) break;
		/* mostly the strongest */
		n++;
		if (!pick || rand_int(3)) pick = g[i];
	}
	/* Deep down they need help */
	if (!n || (lev > r_info[pick].level + 25 && magik(60))) {
		monster_level = lev + 8;
		place_monster(wpos, y, x, TRUE, FALSE);
		monster_level = old;
		return;
	}
	summon_override_checks = SO_ALL & ~SO_SURFACE;
	(void)place_monster_one(wpos, y, x, pick, 0, 0, TRUE, 0, 0);
	summon_override_checks = SO_NONE;
}

static bool temple_build(struct worldpos *wpos, const temple_map *m, int by, int bx) {
	cave_type **zcave = getcave(wpos), *c_ptr;
	struct dun_level *l_ptr = getfloor(wpos);
	int half = strlen(m->row[0]), wid = half * 2 - 1, x, y, mx, my, x0, y0, xc, yc, lev = getlevel(wpos);
	bool flip = magik(50);
	char c;

	if (!zcave || !l_ptr) return(FALSE);
	if (!room_alloc(wpos, wid + 2, m->hgt + 2, FALSE, by, bx, &xc, &yc)) return(FALSE);
	x0 = xc - wid / 2;
	y0 = yc - m->hgt / 2;
	if (x0 < 1 || y0 < 1 || x0 + wid >= l_ptr->wid - 1 || y0 + m->hgt >= l_ptr->hgt - 1) return(FALSE);

	/* The walls first */
	for (y = 0; y < m->hgt; y++) for (x = 0; x < wid; x++) {
		my = flip ? m->hgt - 1 - y : y;
		mx = x < half ? x : wid - 1 - x;
		if ((c = m->row[my][mx]) == ' ') continue;
		c_ptr = &zcave[y0 + y][x0 + x];
		delete_monster(wpos, y0 + y, x0 + x, TRUE);
		c_ptr->info |= (CAVE_ROOM | CAVE_ICKY);
		switch (c) {
		case '%': c_ptr->feat = FEAT_WALL_OUTER; break;
		case '#': c_ptr->feat = FEAT_WALL_INNER; break;
		case 'S': c_ptr->feat = FEAT_STATUE; break;
		case '+': c_ptr->feat = FEAT_DOOR_HEAD; break;
		case 's': c_ptr->feat = FEAT_DOOR_HEAD; vault_secret_door(wpos, y0 + y, x0 + x); break;
		default: c_ptr->feat = c == 'H' ? FEAT_CARPET : (m->sith ? FEAT_VOLCANIC : FEAT_TILE);
		}
	}
	/* Then what lives and lies in there */
	for (y = 0; y < m->hgt; y++) for (x = 0; x < wid; x++) {
		my = flip ? m->hgt - 1 - y : y;
		mx = x < half ? x : wid - 1 - x;
		switch (m->row[my][mx]) {
		case '^': place_trap(wpos, y0 + y, x0 + x, 0); break;
		case 'G': place_guard(wpos, y0 + y, x0 + x, m->sith); break;
		case 'g':
			monster_level = lev + 5;
			place_monster(wpos, y0 + y, x0 + x, TRUE, TRUE);
			monster_level = lev;
			break;
		case '*':
			if (magik(60)) place_object(0, wpos, y0 + y, x0 + x, FALSE, FALSE, FALSE, RESF_LOW, default_obj_theme, 0, ITEM_REMOVAL_NEVER, FALSE);
			break;
		case 'H':
			if (magik(TEMPLE_FULL)) force_altar(wpos, y0 + y, x0 + x, m->sith);
			break;
		}
	}
	l_ptr->flags2 |= LF2_VAULT;
	l_ptr->temple |= m->sith ? 2 : 1;
	l_ptr->temple_x1 = x0;
	l_ptr->temple_x2 = x0 + wid - 1;
	l_ptr->temple_y1 = y0;
	l_ptr->temple_y2 = y0 + m->hgt - 1;
	return(TRUE);
}

/* Called when a floor is made, before its other rooms. (rows, cols: how many blocks for rooms there are) */
void temple_place(struct worldpos *wpos, int rows, int cols) {
	struct dungeon_type *d_ptr = getdungeon(wpos);
	int kind, i, k;

	if (!d_ptr || getlevel(wpos) < TEMPLE_LEVEL || !(kind = temples_in(d_ptr->type))) return;
	/* There is more to find where the Jedi lived */
	if (rand_int(d_ptr->type == DI_JEDI_TEMPLE ? 3 : TEMPLE_RATE)) return;
	if (kind == 3) kind = 1 + rand_int(2);
	for (i = 0; i < 60; i++) {
		k = rand_int(MAPS);
		if (maps[k].sith != (kind == 2)) continue;
		if (temple_build(wpos, &maps[k], rand_int(rows), rand_int(cols))) return;
	}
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
	p_ptr->temple_seen = l_ptr->id;
}
