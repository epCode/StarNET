/* File: planetgen.c
 *
 * StarNET: draws the land and the towns of the other worlds.
 *
 * Every world has a generator of its own. The natural ones work with noise that
 * runs across the borders of the sectors, so that rivers, lava and forests
 * simply go on in the next sector. Coruscant is built from streets and houses.
 *
 * Everything here is drawn into pg_map[][] with a random generator of its own,
 * and looks the same whenever somebody comes back. planets.c turns the map into
 * a real level.
 */

#ifndef PLANETGEN_TEST
#define SERVER
#include "angband.h"
#endif
#include "planetgen.h"
#include "planet_data.h"
#include "npc.h"
#include <math.h>

u16b pg_map[MAX_HGT][MAX_WID];
byte pg_info[MAX_HGT][MAX_WID];
pg_spot pg_shops[PG_MAX_SPOTS], pg_houses[PG_MAX_SPOTS];
int pg_num_shops, pg_num_houses;

#define G(Y,X)	pg_map[Y][X]
#define IN(Y,X)	((Y) > 0 && (X) > 0 && (Y) < MAX_HGT - 1 && (X) < MAX_WID - 1)
#define CX	99
#define CY	33

/* ------------------------------ Random numbers ------------------------------ */

static u32b rs;
static u32b base_seed;

static u32b mix(u32b h) {
	h ^= h >> 16; h *= 0x45d9f3b; h ^= h >> 16; h *= 0x45d9f3b; h ^= h >> 16;
	return(h);
}
static u32b rnd32(void) {
	rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5;
	return(rs);
}
/* 0..n-1 */
static int rn(int n) { return(n > 0 ? (int)((rnd32() >> 4) % (u32b)n) : 0); }
/* a..b */
static int rr(int a, int b) { return(b > a ? a + rn(b - a + 1) : a); }
static bool pc(int p) { return(rn(100) < p); }
static void seed(int w, int lx, int ly, int salt) {
	rs = mix(base_seed + w * 7919 + lx * 104729 + ly * 1299709 + salt * 15485863);
	if (!rs) rs = 4711;
}
static double hash2(int salt, int x, int y) {
	return((mix(base_seed + salt * 374761393u + (u32b)x * 668265263u + (u32b)y * 2246822519u) & 0xFFFFFF) / 16777216.0);
}

/* Smooth noise, 0..1 */
static double noise(int salt, double x, double y) {
	int i = (int)floor(x), j = (int)floor(y);
	double u = x - i, v = y - j, a, b;

	u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
	a = hash2(salt, i, j) * (1 - u) + hash2(salt, i + 1, j) * u;
	b = hash2(salt, i, j + 1) * (1 - u) + hash2(salt, i + 1, j + 1) * u;
	return(a * (1 - v) + b * v);
}
static double fbm(int salt, double x, double y, double scale) {
	x /= scale; y /= scale;
	return((noise(salt, x, y) * 4 + noise(salt + 1, x * 2, y * 2) * 2 + noise(salt + 2, x * 4, y * 4)) / 7);
}

/* ------------------------------ Drawing tools ------------------------------ */

static void put(int y, int x, int f) { if (IN(y, x)) G(y, x) = f; }

static void rect(int y1, int x1, int y2, int x2, int f) {
	int y, x;

	for (y = y1; y <= y2; y++) for (x = x1; x <= x2; x++) put(y, x, f);
}
static void frame(int y1, int x1, int y2, int x2, int f) {
	int y, x;

	for (y = y1; y <= y2; y++) { put(y, x1, f); put(y, x2, f); }
	for (x = x1; x <= x2; x++) { put(y1, x, f); put(y2, x, f); }
}
/* Letters are twice as high as wide, so circles are twice as wide as high */
static void ring(int cy, int cx, double r1, double r2, int f) {
	int y, x;
	double d;

	for (y = cy - (int)r2 - 1; y <= cy + (int)r2 + 1; y++)
	for (x = cx - 2 * (int)r2 - 2; x <= cx + 2 * (int)r2 + 2; x++) {
		d = hypot((x - cx) / 2.0, y - cy);
		if (d >= r1 && d <= r2) put(y, x, f);
	}
}
static void disc(int cy, int cx, double r, int f) { ring(cy, cx, 0, r, f); }

static void line(int y1, int x1, int y2, int x2, int w, int f) {
	int n = MAX(ABS(y2 - y1), ABS(x2 - x1)), i, x, y, k;

	for (i = 0; i <= n; i++) {
		y = n ? y1 + (y2 - y1) * i / n : y1;
		x = n ? x1 + (x2 - x1) * i / n : x1;
		for (k = 0; k < w; k++) {
			if (ABS(y2 - y1) * 2 > ABS(x2 - x1)) put(y, x + k, f);
			else put(y + k, x, f);
			if (i < n) put(y, x + (x2 > x1 ? 1 : -1) * (x1 != x2), f);
		}
	}
}
/* Throw n things onto the ground of a certain kind */
static void strew(int y1, int x1, int y2, int x2, int n, int f, int on) {
	int y, x;

	while (n--) {
		y = rr(y1, y2); x = rr(x1, x2);
		if (IN(y, x) && (on < 0 || G(y, x) == on)) G(y, x) = f;
	}
}

/* The same for things that block the way: only where there is room around them */
static void strew_open(int n, int f, int on) {
	int y, x, i, j;

	while (n--) {
		y = rr(2, MAX_HGT - 3); x = rr(2, MAX_WID - 3);
		for (i = -1; i < 2; i++) for (j = -1; j < 2; j++) if (G(y + i, x + j) != on) i = 9;
		if (i < 9) G(y, x) = f;
	}
}

static bool blocked(int f) {
	return((f_info[f].flags1 & (FF1_WALL | FF1_NO_WALK)) != 0);
}

/* A shop: a small house with an entrance in the middle of one side (2, 4, 6, 8) */
static void shop(int y1, int x1, int y2, int x2, int wall, int roof, int store, int side) {
	int y = (y1 + y2) / 2, x = (x1 + x2) / 2;

	rect(y1, x1, y2, x2, wall);
	if (y2 - y1 > 1 && x2 - x1 > 1) rect(y1 + 1, x1 + 1, y2 - 1, x2 - 1, roof);
	if (side == 2) y = y2; else if (side == 8) y = y1; else if (side == 4) x = x1; else x = x2;
	put(y, x, FEAT_SHOP);
	if (pg_num_shops < PG_MAX_SPOTS) {
		pg_shops[pg_num_shops].y = y; pg_shops[pg_num_shops].x = x;
		pg_shops[pg_num_shops++].what = store;
	}
}

/* A house that players can buy, with its door on one side */
static void house(int y1, int x1, int y2, int x2, int side) {
	pg_spot *h_ptr;

	rect(y1, x1, y2, x2, FEAT_WALL_HOUSE);
	rect(y1 + 1, x1 + 1, y2 - 1, x2 - 1, FEAT_FLOOR);
	if (pg_num_houses >= PG_MAX_SPOTS) return;
	h_ptr = &pg_houses[pg_num_houses++];
	h_ptr->y = y1; h_ptr->x = x1; h_ptr->y2 = y2; h_ptr->x2 = x2;
	h_ptr->what = side;
}

/* A house that can be entered: floor, wall, a door. Returns the door. */
static void hut(int y1, int x1, int y2, int x2, int wall, int floor, int side, int door) {
	int y = rr(y1 + 1, y2 - 1), x = rr(x1 + 1, x2 - 1);

	rect(y1, x1, y2, x2, floor);
	frame(y1, x1, y2, x2, wall);
	if (side == 2) y = y2; else if (side == 8) y = y1; else if (side == 4) x = x1; else x = x2;
	put(y, x, door);
}

static void mark(int y1, int x1, int y2, int x2, int bit) {
	int y, x;

	for (y = y1; y <= y2; y++) for (x = x1; x <= x2; x++) if (IN(y, x)) pg_info[y][x] |= bit;
}

/* Where a way crosses the border between two sectors. Both sides agree. */
static int gate(int w, int lx, int ly, int side) {
	if (side == 8) ly++, side = 2;
	if (side == 6) lx++, side = 4;
	if (side == 2) return(30 + (int)(hash2(900 + w, lx, ly) * 138));
	return(12 + (int)(hash2(950 + w, lx, ly) * 42));
}

/* A path winds from here to there. Walls become floor, deep things a crossing. */
static int path_floor, path_cross;
static void trail(int y1, int x1, int y2, int x2, int w) {
	double y = y1, x = x1;
	int i = 0, k, f, yy, xx;

	while ((ABS(y - y2) > 1 || ABS(x - x2) > 1) && i++ < 900) {
		double dy = y2 - y, dx = x2 - x, d = MAX(1.0, hypot(dx, dy * 2));

		x += dx / d + (rn(200) - 100) / 130.0;
		y += dy / d + (rn(200) - 100) / 260.0;
		if (x < 1) x = 1;
		if (x > MAX_WID - 2) x = MAX_WID - 2;
		if (y < 1) y = 1;
		if (y > MAX_HGT - 2) y = MAX_HGT - 2;
		for (k = 0; k < w * 2; k++) {
			yy = (int)y + k / 2; xx = (int)x + k % 2;
			if (!IN(yy, xx)) continue;
			f = G(yy, xx);
			if (f == FEAT_SHOP || f == FEAT_MORE || (pg_info[yy][xx] & PG_KEEP)) continue;
			if (feat_is_deep_water(f) || feat_is_deep_lava(f) || feat_is_shal_lava(f) || f == FEAT_DARK_PIT) G(yy, xx) = path_cross;
			else if (blocked(f) || pc(75)) G(yy, xx) = path_floor;
		}
	}
	/* The last step */
	line((int)y, (int)x, y2, x2, 1, path_floor);
}
/* Paths from the middle to all neighbors on the same world */
static void trails(int w, int lx, int ly, int width) {
	if (ly < PLANET_SIZE - 1) trail(CY, CX, 1, gate(w, lx, ly, 8), width);
	if (ly > 0) trail(CY, CX, MAX_HGT - 2, gate(w, lx, ly, 2), width);
	if (lx > 0) trail(CY, CX, gate(w, lx, ly, 4), 1, width);
	if (lx < PLANET_SIZE - 1) trail(CY, CX, gate(w, lx, ly, 6), MAX_WID - 2, width);
}

/* How much does this spot belong to a kind of land? Fades over the borders. */
static char land(int w, int lx, int ly) {
	if (lx < 0) lx = 0;
	if (ly < 0) ly = 0;
	if (lx >= PLANET_SIZE) lx = PLANET_SIZE - 1;
	if (ly >= PLANET_SIZE) ly = PLANET_SIZE - 1;
	return(planet_maps[w - 1][ly][lx]);
}
static double share(int w, int lx, int ly, int y, int x, char c) {
	double fx = lx + (x + .5) / MAX_WID - .5, fy = ly + 1 - (y + .5) / MAX_HGT - .5;
	int i = (int)floor(fx), j = (int)floor(fy);
	double u = fx - i, v = fy - j;

	return((land(w, i, j) == c ? (1 - u) * (1 - v) : 0) + (land(w, i + 1, j) == c ? u * (1 - v) : 0) +
	    (land(w, i, j + 1) == c ? (1 - u) * v : 0) + (land(w, i + 1, j + 1) == c ? u * v : 0));
}

/* ---------------------------------- Endor ---------------------------------- */

/* Conifers, ferns, winding streams, hills in terraces, fallen trees, clearings */
static void gen_endor(int lx, int ly) {
	int y, x, i, n, l, k, cy, cx;
	double gx, gy, wl, wr, wh, wm, wf, e, rd, h, td;

	for (y = 1; y < MAX_HGT - 1; y++)
	for (x = 1; x < MAX_WID - 1; x++) {
		gx = (lx * MAX_WID + x) / 2.0; gy = (PLANET_SIZE - 1 - ly) * MAX_HGT + y;
		wl = share(WORLD_ENDOR, lx, ly, y, x, 'l'); wr = share(WORLD_ENDOR, lx, ly, y, x, 'r');
		wh = share(WORLD_ENDOR, lx, ly, y, x, 'h'); wm = share(WORLD_ENDOR, lx, ly, y, x, 'm');
		wf = share(WORLD_ENDOR, lx, ly, y, x, 'f');

		/* Water */
		e = wl * 1.2 + (fbm(10, gx, gy, 22) - .5) * .8;
		rd = fabs(fbm(20, gx, gy, 42) - .5);
		if (e > .72 || rd < .022 * wr) { G(y, x) = FEAT_DEEP_WATER; continue; }
		if (e > .60 || rd < .012 + .04 * wr) { G(y, x) = FEAT_SHAL_WATER; continue; }
		if (e > .55 || rd < .018 + .045 * wr) { G(y, x) = pc(60) ? FEAT_MUD : FEAT_GRASS; continue; }

		/* Hills: cliffs along the height lines, with gaps */
		h = fbm(30, gx, gy, 24) * 9;
		h -= floor(h);
		if (wh > .3 && h < .16 * wh && fbm(40, gx, gy, 9) < .60) { G(y, x) = FEAT_MOUNTAIN; continue; }

		/* The forest */
		td = (.09 + .20 * wf + .10 * wh - .06 * wm + .04 * wr) * (.25 + 1.5 * fbm(50, gx, gy, 8));
		if (rn(1000) < td * 1000) G(y, x) = FEAT_TREE;
		else if (pc(9)) G(y, x) = FEAT_FERN;
		else if (pc(3)) G(y, x) = FEAT_BUSH;
		else if (rn(100) < 3 + 16 * wm) G(y, x) = FEAT_FLOWER;
		else G(y, x) = pc(16) ? FEAT_DIRT : FEAT_GRASS;
	}

	/* Very old trees */
	n = land(WORLD_ENDOR, lx, ly) == 'f' ? rr(9, 15) : rr(2, 5);
	while (n--) {
		y = rr(3, MAX_HGT - 5); x = rr(3, MAX_WID - 7);
		if (!feat_is_water(G(y, x))) rect(y, x, y + 1, x + 2, FEAT_TRUNK);
	}
	/* Fallen trees */
	for (n = rr(4, 9); n; n--) {
		y = rr(3, MAX_HGT - 12); x = rr(3, MAX_WID - 20); l = rr(5, 14); k = rn(3);
		for (i = 0; i < l; i++) if (k == 0) put(y, x + i, FEAT_ROOT); else put(y + i / 2, x + (k == 1 ? i : l - i), FEAT_ROOT);
	}

	path_floor = FEAT_DIRT; path_cross = FEAT_WALKWAY;
	trails(WORLD_ENDOR, lx, ly, 1);

	/* A clearing with something in it */
	cy = rr(14, 50); cx = rr(26, 170);
	if (ABS(cy - CY) < 9 && ABS(cx - CX) < 30) cx += cx > CX ? 32 : -32;
	switch (rn(5)) {
	case 0: /* Ewok camp */
		disc(cy, cx, 8, FEAT_GRASS);
		for (i = 0; i < 5; i++) {
			y = cy + (int)(6 * sin(i * 1.2566)); x = cx + (int)(12 * cos(i * 1.2566));
			hut(y - 1, x - 2, y + 1, x + 2, FEAT_ROOT, FEAT_DIRT, y > cy ? 8 : 2, FEAT_DIRT);
			mark(y, x - 1, y, x + 1, PG_LOOT);
		}
		put(cy, cx, FEAT_CAMPFIRE);
		mark(cy - 5, cx - 9, cy + 5, cx + 9, PG_MON);
		break;
	case 1: /* Imperial checkpoint */
		rect(cy - 6, cx - 15, cy + 6, cx + 15, FEAT_DIRT);
		hut(cy - 3, cx - 8, cy + 3, cx + 8, FEAT_PERM_EXTRA, FEAT_TILE, 2, FEAT_DOOR_HEAD);
		line(cy - 2, cx, cy + 1, cx, 1, FEAT_PERM_EXTRA); put(cy + 2, cx, FEAT_DOOR_HEAD);
		mark(cy - 2, cx - 7, cy + 2, cx + 7, PG_LOOT | PG_MON);
		strew(cy - 6, cx - 15, cy + 6, cx + 15, 12, FEAT_CRATE, FEAT_DIRT);
		put(cy - 5, cx - 13, FEAT_BURNING_LAMP); put(cy - 5, cx + 13, FEAT_BURNING_LAMP);
		mark(cy - 6, cx - 15, cy + 6, cx + 15, PG_MON);
		break;
	case 2: /* A crashed shuttle */
		for (i = 0; i < 16; i++) line(cy - 6 + i / 2, cx - 24 + i, cy - 6 + i / 2, cx - 22 + i, 1, FEAT_ASH);
		disc(cy, cx, 5, FEAT_ASH);
		for (i = -6; i <= 6; i++) for (k = -(6 - ABS(i)) / 2; k <= (6 - ABS(i)) / 2; k++) put(cy + k, cx + i, FEAT_SHIP);
		rect(cy, cx - 3, cy, cx + 3, FEAT_TILE); put(cy, cx + 4, FEAT_BROKEN); put(cy, cx + 5, FEAT_ASH); put(cy, cx + 6, FEAT_ASH);
		mark(cy, cx - 3, cy, cx + 3, PG_LOOT);
		strew(cy - 6, cx - 13, cy + 6, cx + 13, 8, FEAT_SMALL_FIRE, FEAT_ASH);
		break;
	case 3: /* A stone circle of the first Ewoks */
		disc(cy, cx, 7, FEAT_GRASS);
		for (i = 0; i < 10; i++) put(cy + (int)(5.5 * sin(i * .6283)), cx + (int)(11 * cos(i * .6283)), FEAT_PERM_EXTRA);
		put(cy, cx, FEAT_STATUE);
		strew(cy - 5, cx - 10, cy + 5, cx + 10, 14, FEAT_FLOWER, FEAT_GRASS);
		mark(cy - 3, cx - 5, cy + 3, cx + 5, PG_LOOT);
		break;
	default: /* Just a quiet clearing */
		disc(cy, cx, rr(4, 7), FEAT_GRASS);
		strew(cy - 5, cx - 10, cy + 5, cx + 10, 20, FEAT_FLOWER, FEAT_GRASS);
	}
}

/* --------------------------------- Kashyyyk --------------------------------- */

#define TRUNK_W	34	/* distance between the great trees */
#define TRUNK_H	15

static bool great_tree(int tx, int ty, double *cx, double *cy, double *r, int *k) {
	int lx, ly;
	char c;

	*cx = (tx + .5 + (hash2(200, tx, ty) - .5) * .55) * TRUNK_W;
	*cy = (ty + .5 + (hash2(201, tx, ty) - .5) * .55) * TRUNK_H;
	lx = (int)floor(*cx / MAX_WID); ly = PLANET_SIZE - 1 - (int)floor(*cy / MAX_HGT);
	if (lx < 0 || ly < 0 || lx >= PLANET_SIZE || ly >= PLANET_SIZE) return(FALSE);
	c = land(WORLD_KASHYYYK, lx, ly);
	*r = (c == 'w' ? 3.2 : c == 's' ? 2.4 : 1.6) + hash2(202, tx, ty) * 2.2;
	*k = 3 + (int)(hash2(203, tx, ty) * 4);
	return(hash2(204, tx, ty) < (c == 'w' ? .80 : c == 's' ? .92 : c == 'g' ? .30 : 0));
}

/* Trees as wide as houses, bridges between them, a sea with beaches, and the dark below */
static void gen_kashyyyk(int lx, int ly) {
	int y, x, tx, ty, k, n, i, x2, y2;
	double gx, gy, ws, wb, wd, wg, v, cx, cy, r, d, a, cx2, cy2, r2;

	for (y = 1; y < MAX_HGT - 1; y++)
	for (x = 1; x < MAX_WID - 1; x++) {
		gx = lx * MAX_WID + x; gy = (PLANET_SIZE - 1 - ly) * MAX_HGT + y;
		ws = share(WORLD_KASHYYYK, lx, ly, y, x, 'o'); wb = share(WORLD_KASHYYYK, lx, ly, y, x, 'b');
		wd = share(WORLD_KASHYYYK, lx, ly, y, x, 's'); wg = share(WORLD_KASHYYYK, lx, ly, y, x, 'g');

		/* Sea and beach */
		v = ws + .5 * wb + (fbm(210, gx / 2, gy, 18) - .5) * .45;
		if (v > .74) { G(y, x) = FEAT_DEEP_WATER; continue; }
		if (v > .60) { G(y, x) = FEAT_SHAL_WATER; continue; }
		if (v > .34) { G(y, x) = pc(2) ? FEAT_BUSH : pc(1) ? FEAT_LOGS : FEAT_SAND; continue; }

		/* The Shadowlands: black soil, webs and things that glow */
		if (wd > .5) {
			a = fbm(220, gx / 2, gy, 9);
			if (a > .60 && pc(45)) G(y, x) = FEAT_WEB;
			else if (a < .40 && pc(30)) G(y, x) = FEAT_FUNGUS;
			else if (pc(6)) G(y, x) = FEAT_DEAD_TREE;
			else if (pc(4)) G(y, x) = FEAT_ROOT;
			else if (pc(3)) G(y, x) = FEAT_MUD;
			else G(y, x) = pc(70) ? FEAT_DIRT : FEAT_ASH;
			continue;
		}
		/* Marsh */
		if (wg > .4) {
			a = fbm(230, gx / 2, gy, 10);
			if (a > .62) { G(y, x) = FEAT_DEEP_WATER; continue; }
			if (a > .52) { G(y, x) = FEAT_SHAL_WATER; continue; }
			G(y, x) = pc(35) ? FEAT_MUD : pc(18) ? FEAT_FERN : pc(6) ? FEAT_BUSH : pc(5) ? FEAT_TREE : FEAT_GRASS;
			continue;
		}
		/* The forest floor */
		G(y, x) = pc(20) ? FEAT_FERN : pc(6) ? FEAT_BUSH : pc(3) ? FEAT_TREE : pc(4) ? FEAT_IVY : pc(30) ? FEAT_DIRT : FEAT_GRASS;
	}

	path_floor = wd > .5 ? FEAT_DIRT : FEAT_GRASS; path_cross = FEAT_WALKWAY;
	trails(WORLD_KASHYYYK, lx, ly, 1);

	/* The great trees, with their roots. Trails run around them. */
	for (ty = (PLANET_SIZE - 1 - ly) * MAX_HGT / TRUNK_H - 1; ty <= (PLANET_SIZE - ly) * MAX_HGT / TRUNK_H + 1; ty++)
	for (tx = lx * MAX_WID / TRUNK_W - 1; tx <= (lx + 1) * MAX_WID / TRUNK_W + 1; tx++) {
		if (!great_tree(tx, ty, &cx, &cy, &r, &k)) continue;
		x2 = (int)cx - lx * MAX_WID; y2 = (int)cy - (PLANET_SIZE - 1 - ly) * MAX_HGT;
		for (y = y2 - (int)r - 4; y <= y2 + (int)r + 4; y++)
		for (x = x2 - 2 * (int)r - 8; x <= x2 + 2 * (int)r + 8; x++) {
			if (!IN(y, x) || (pg_info[y][x] & PG_KEEP)) continue;
			d = hypot((x - x2) / 2.0, y - y2); a = atan2(y - y2, (x - x2) / 2.0);
			if (d <= r) G(y, x) = FEAT_TRUNK;
			else if (d <= r + 3 * pow(fabs(cos(a * k / 2.0 + r)), 14) && !feat_is_deep_water(G(y, x))) G(y, x) = FEAT_ROOT;
		}
		/* Some are hollow */
		if (hash2(205, tx, ty) < .22 && r > 3.5) {
			disc(y2, x2, r - 1.5, FEAT_WALKWAY);
			for (y = y2; y <= y2 + (int)r + 4; y++) if (IN(y, x2) && blocked(G(y, x2))) G(y, x2) = FEAT_WALKWAY;
			mark(y2 - 1, x2 - 3, y2 + 1, x2 + 3, PG_LOOT | PG_MON);
		}
	}
	/* Hanging bridges from tree to tree */
	if (land(WORLD_KASHYYYK, lx, ly) != 'o')
	for (ty = (PLANET_SIZE - 1 - ly) * MAX_HGT / TRUNK_H - 1; ty <= (PLANET_SIZE - ly) * MAX_HGT / TRUNK_H + 1; ty++)
	for (tx = lx * MAX_WID / TRUNK_W - 2; tx <= (lx + 1) * MAX_WID / TRUNK_W + 1; tx++) {
		if (hash2(206, tx, ty) > .40 || !great_tree(tx, ty, &cx, &cy, &r, &k)) continue;
		n = hash2(207, tx, ty) < .7;
		if (!great_tree(tx + n, ty + !n, &cx2, &cy2, &r2, &k)) continue;
		n = (int)MAX(fabs(cx2 - cx), fabs(cy2 - cy));
		for (i = 0; i <= n; i++) {
			x = (int)(cx + (cx2 - cx) * i / n) - lx * MAX_WID; y = (int)(cy + (cy2 - cy) * i / n) - (PLANET_SIZE - 1 - ly) * MAX_HGT;
			for (k = 0; k < 2; k++, y += fabs(cx2 - cx) >= fabs(cy2 - cy), x += fabs(cx2 - cx) < fabs(cy2 - cy))
				if (IN(y, x) && G(y, x) != FEAT_TRUNK && !(pg_info[y][x] & PG_KEEP)) G(y, x) = FEAT_WALKWAY;
		}
	}

	/* What lies between the trees */
	y = rr(12, 52); x = rr(24, 170);
	if (ABS(y - CY) < 8 && ABS(x - CX) < 24) x += x > CX ? 28 : -28;
	switch (land(WORLD_KASHYYYK, lx, ly)) {
	case 's': /* A nest */
		for (i = 0; i < 160; i++) { k = rn(360); n = rn(8); put(y + (int)(n * .8 * sin(k)), x + (int)(n * 1.8 * cos(k)), FEAT_WEB); }
		mark(y - 4, x - 9, y + 4, x + 9, PG_MON | PG_LOOT);
		break;
	case 'b': /* A stranded ship of the old battle */
		disc(y, x, 6, FEAT_SAND);
		for (i = -11; i <= 11; i++) for (k = -(11 - ABS(i)) / 4; k <= (11 - ABS(i)) / 4; k++) put(y + k, x + i, FEAT_SHIP);
		rect(y, x - 8, y, x + 8, FEAT_TILE); rect(y, x + 9, y, x + 13, FEAT_SAND); put(y, x + 10, FEAT_BROKEN);
		mark(y, x - 8, y, x + 8, PG_LOOT | PG_MON);
		break;
	case 'w':
		if (pc(45)) { /* Wookiee huts */
			disc(y, x, 6, FEAT_GRASS);
			for (i = 0; i < 3; i++) {
				hut(y - 2, x - 12 + i * 9, y + 1, x - 6 + i * 9, FEAT_LOGS, FEAT_WALKWAY, 2, FEAT_WALKWAY);
				mark(y - 1, x - 11 + i * 9, y, x - 7 + i * 9, PG_LOOT);
			}
			put(y + 4, x, FEAT_CAMPFIRE);
		} else if (pc(40)) { /* Trandoshan traps and cages */
			rect(y - 3, x - 9, y + 3, x + 9, FEAT_DIRT);
			for (i = 0; i < 3; i++) { frame(y - 2, x - 8 + i * 6, y + 2, x - 4 + i * 6, FEAT_BARS_V); put(y + 2, x - 6 + i * 6, FEAT_DOOR_HEAD); }
			mark(y - 3, x - 9, y + 3, x + 9, PG_MON);
			mark(y - 1, x - 7, y + 1, x + 7, PG_LOOT);
		}
	}
}

/* --------------------------------- Mustafar --------------------------------- */

/* A net of lava rivers, black islands, ash, canyons and volcanoes */
static void gen_mustafar(int lx, int ly) {
	int y, x, i, k, n;
	double gx, gy, wk, wr, wc, wv, rd, t, v, d, a;

	for (y = 1; y < MAX_HGT - 1; y++)
	for (x = 1; x < MAX_WID - 1; x++) {
		gx = (lx * MAX_WID + x) / 2.0; gy = (PLANET_SIZE - 1 - ly) * MAX_HGT + y;
		wk = share(WORLD_MUSTAFAR, lx, ly, y, x, 'k'); wr = share(WORLD_MUSTAFAR, lx, ly, y, x, 'r');
		wc = share(WORLD_MUSTAFAR, lx, ly, y, x, 'c'); wv = share(WORLD_MUSTAFAR, lx, ly, y, x, 'v');

		rd = fabs(fbm(310, gx, gy, 38) - .5);
		t = .006 + .055 * wr + .035 * wk + .03 * wv;
		v = fbm(320, gx, gy, 13) + .16 * wk;
		if (rd < t * .6 || v > .80) { G(y, x) = FEAT_DEEP_LAVA; continue; }
		if (rd < t || v > .74) { G(y, x) = FEAT_SHAL_LAVA; continue; }
		if (rd < t + .012 || v > .715) { G(y, x) = pc(70) ? FEAT_CRUST : FEAT_VOLCANIC; continue; }

		/* Canyons */
		if (wc > .35 && fbm(330, gx, gy, 12) > .66 - .15 * wc) { G(y, x) = FEAT_SPIRE; continue; }

		if (rn(1000) < 9) G(y, x) = FEAT_SPIRE;
		else if (rn(1000) < 5) G(y, x) = FEAT_SMALL_FIRE;
		else if (rn(1000) < 12) G(y, x) = FEAT_RUBBLE;
		else if (wk + wr > .5) G(y, x) = pc(70) ? FEAT_VOLCANIC : FEAT_CRUST;
		else if (wc > .5) G(y, x) = pc(70) ? FEAT_ROCKY : FEAT_VOLCANIC;
		else G(y, x) = pc(80) ? FEAT_ASH : FEAT_VOLCANIC;
	}

	/* The volcano itself */
	if (land(WORLD_MUSTAFAR, lx, ly) == 'v') {
		n = rr(3, 5);
		for (y = 1; y < MAX_HGT - 1; y++)
		for (x = 1; x < MAX_WID - 1; x++) {
			d = hypot((x - CX) / 2.0, y - CY); a = atan2(y - CY, (x - CX) / 2.0);
			d += 2.2 * sin(a * 3 + lx) + 1.1 * sin(a * 7 + ly);
			v = cos(a * n / 2.0 + ly);
			if (d < 7) G(y, x) = FEAT_DEEP_LAVA;
			else if (d < 9) G(y, x) = FEAT_SHAL_LAVA;
			else if (d < 13) G(y, x) = pc(8) ? FEAT_SMALL_FIRE : FEAT_CRUST;
			else if (d < 17) G(y, x) = fabs(v) > .97 ? FEAT_SHAL_LAVA : fabs(v) < .16 ? FEAT_VOLCANIC : FEAT_SPIRE;
			else if (fabs(v) > .985) G(y, x) = d < 40 ? FEAT_SHAL_LAVA : FEAT_CRUST;
		}
	}

	path_floor = FEAT_VOLCANIC; path_cross = FEAT_CRUST;
	if (land(WORLD_MUSTAFAR, lx, ly) == 'v') {
		/* Around the crater, not through it */
		trail(8, 60, 58, 60, 2); trail(8, 138, 58, 138, 2); trail(8, 60, 8, 138, 2); trail(58, 60, 58, 138, 2);
		if (ly < PLANET_SIZE - 1) trail(8, 99, 1, gate(WORLD_MUSTAFAR, lx, ly, 8), 2);
		if (ly > 0) trail(58, 99, MAX_HGT - 2, gate(WORLD_MUSTAFAR, lx, ly, 2), 2);
		if (lx > 0) trail(33, 60, gate(WORLD_MUSTAFAR, lx, ly, 4), 1, 2);
		if (lx < PLANET_SIZE - 1) trail(33, 138, gate(WORLD_MUSTAFAR, lx, ly, 6), MAX_WID - 2, 2);
		return;
	}
	trails(WORLD_MUSTAFAR, lx, ly, 2);

	/* Works of the miners, or older ruins */
	y = rr(12, 52); x = rr(28, 168);
	if (ABS(y - CY) < 9 && ABS(x - CX) < 30) x += x > CX ? 34 : -34;
	switch (rn(4)) {
	case 0: /* A lava collector */
		rect(y - 4, x - 12, y + 4, x + 12, FEAT_TILE);
		disc(y, x, 2.5, FEAT_DEEP_LAVA);
		for (i = -1; i <= 1; i += 2) { rect(y + i * 3, x - 11, y + i * 3, x - 7, FEAT_MACHINE); rect(y + i * 3, x + 7, y + i * 3, x + 11, FEAT_MACHINE); }
		hut(y - 2, x + 7, y + 2, x + 12, FEAT_PERM_EXTRA, FEAT_TILE, 4, FEAT_DOOR_HEAD);
		mark(y - 1, x + 8, y + 1, x + 11, PG_LOOT);
		mark(y - 4, x - 12, y + 4, x + 12, PG_MON);
		path_cross = FEAT_CRUST; trail(y, x - 12, CY, CX, 2);
		break;
	case 1: /* A ring of black stones */
		disc(y, x, 6, FEAT_ASH);
		for (i = 0; i < 12; i++) put(y + (int)(5 * sin(i * .5236)), x + (int)(10 * cos(i * .5236)), i % 3 ? FEAT_SPIRE : FEAT_ASH);
		mark(y - 2, x - 5, y + 2, x + 5, PG_LOOT | PG_MON);
		trail(y, x, CY, CX, 1);
		break;
	case 2: /* An Imperial landing pad */
		disc(y, x, 6, FEAT_LAUNCHPAD); ring(y, x, 5.2, 6, FEAT_TILE);
		strew(y - 6, x - 12, y + 6, x + 12, 9, FEAT_CRATE, FEAT_TILE);
		mark(y - 4, x - 8, y + 4, x + 8, PG_MON);
		mark(y - 1, x - 3, y + 1, x + 3, PG_LOOT);
		trail(y, x, CY, CX, 1);
		break;
	default:
		for (k = 0; k < 14; k++) put(rr(3, MAX_HGT - 4), rr(3, MAX_WID - 4), FEAT_SPIRE);
	}
}

/* --------------------------------- Coruscant --------------------------------- */

/* Rooms on both sides of a corridor */
static void apartments(int y1, int x1, int y2, int x2, int wall, int floor) {
	int m = (y1 + y2) / 2, x, w;

	rect(y1, x1, y2, x2, floor); frame(y1, x1, y2, x2, wall);
	for (x = x1; x <= x2; x++) { put(m - 1, x, wall); put(m + 1, x, wall); }
	put(m, x1, FEAT_DOOR_HEAD); put(m, x2, FEAT_DOOR_HEAD);
	for (x = x1; x + 4 < x2; x += w) {
		w = rr(5, 9);
		if (x + w + 4 > x2) w = x2 - x;
		line(y1, x + w, m - 1, x + w, 1, wall); line(m + 1, x + w, y2, x + w, 1, wall);
		put(m - 1, x + rr(1, w - 1), FEAT_DOOR_HEAD); put(m + 1, x + rr(1, w - 1), FEAT_DOOR_HEAD);
		if (pc(60)) put(rr(y1 + 1, MAX(y1 + 1, m - 3)), x + rr(1, w - 1), FEAT_WOODEN_TABLE);
		if (pc(60)) put(rr(MIN(m + 3, y2 - 1), y2 - 1), x + rr(1, w - 1), FEAT_WOODEN_TABLE);
	}
	/* Windows */
	for (x = x1 + 2; x < x2 - 1; x += 3) { if (G(y1 + 1, x) == floor) put(y1, x, FEAT_WINDOW); if (G(y2 - 1, x) == floor) put(y2, x, FEAT_WINDOW); }
	mark(y1 + 1, x1 + 1, m - 2, x2 - 1, PG_LOOT); mark(m + 2, x1 + 1, y2 - 1, x2 - 1, PG_LOOT);
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_MON | PG_IN);
}

/* A glass tower: lobby, columns and an office behind it */
static void glass_tower(int y1, int x1, int y2, int x2) {
	int x, m = (x1 + x2) / 2;

	rect(y1, x1, y2, x2, FEAT_TILE); frame(y1, x1, y2, x2, FEAT_SKYSCRAPER);
	for (x = x1 + 1; x < x2; x += 2) { put(y1, x, FEAT_GLASS_WALL); put(y2, x, FEAT_GLASS_WALL); }
	put(y2, m, FEAT_DOOR_HEAD); put(y2, m + 1, FEAT_DOOR_HEAD); put(y1, m, FEAT_DOOR_HEAD);
	for (x = x1 + 4; x < x2 - 3; x += 6) { put((y1 + y2) / 2 + 2, x, FEAT_SKYSCRAPER); put((y1 + y2) / 2 - 2, x, FEAT_SKYSCRAPER); }
	if (x2 - x1 > 22 && y2 - y1 > 9) {
		hut(y1 + 2, x1 + 2, y1 + 6, x1 + 9, FEAT_SKYSCRAPER, FEAT_CARPET, 6, FEAT_DOOR_HEAD);
		hut(y1 + 2, x2 - 9, y1 + 6, x2 - 2, FEAT_SKYSCRAPER, FEAT_CARPET, 4, FEAT_DOOR_HEAD);
		mark(y1 + 3, x1 + 3, y1 + 5, x1 + 8, PG_LOOT); mark(y1 + 3, x2 - 8, y1 + 5, x2 - 3, PG_LOOT);
		rect((y1 + y2) / 2 + 3, m - 3, (y1 + y2) / 2 + 3, m + 4, FEAT_WOODEN_TABLE);
	}
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_MON | PG_IN);
}

/* A factory hall: machines, pipes, pools and crates */
static void factory(int y1, int x1, int y2, int x2) {
	int x, y, k = rn(3);

	rect(y1, x1, y2, x2, FEAT_FLOOR); frame(y1, x1, y2, x2, FEAT_PERM_EXTRA);
	put(y1, x1 + 5, FEAT_DOOR_HEAD); put(y2, x2 - 5, FEAT_DOOR_HEAD); put((y1 + y2) / 2, x1, FEAT_DOOR_HEAD); put((y1 + y2) / 2, x2, FEAT_DOOR_HEAD);
	if (k == 0) /* assembly lines */
		for (y = y1 + 3; y < y2 - 1; y += 4) for (x = x1 + 3; x < x2 - 2; x++) if (x % 11) put(y, x, x % 4 ? FEAT_WALKWAY : FEAT_MACHINE);
	if (k == 1) /* tanks */
		for (x = x1 + 7; x < x2 - 6; x += 13) { disc((y1 + y2) / 2, x, 2.4, FEAT_PERM_EXTRA); disc((y1 + y2) / 2, x, 1.4, pc(50) ? FEAT_DEEP_LAVA : FEAT_TAINTED_WATER); }
	if (k == 2) /* a store house */
		for (y = y1 + 2; y < y2 - 1; y += 3) for (x = x1 + 3; x < x2 - 2; x++) if (x % 8 > 1) put(y, x, pc(80) ? FEAT_CRATE : FEAT_FLOOR);
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_MON | PG_IN | (k == 2 ? PG_LOOT : 0));
	mark(y1 + 1, x1 + 1, y1 + 2, x1 + 6, PG_LOOT);
}

/* A club: dance floor, bar, back room */
static void club(int y1, int x1, int y2, int x2) {
	int y, x, m = (x1 + x2) / 2;

	rect(y1, x1, y2, x2, FEAT_CARPET); frame(y1, x1, y2, x2, FEAT_PERM_EXTRA);
	for (x = x1; x <= x2; x += 3) { put(y1, x, FEAT_NEON); put(y2, x, FEAT_NEON); }
	put(y2, m, FEAT_DOOR_HEAD); put(y2, m + 1, FEAT_DOOR_HEAD);
	for (y = y1 + 4; y <= y2 - 3; y++) for (x = m - 7; x <= m + 7; x++) put(y, x, (x + y) % 2 ? FEAT_NEONFLOOR : FEAT_TILE);
	rect(y1 + 3, x1 + 3, y1 + 3, m - 9, FEAT_WOODEN_TABLE);
	hut(y1 + 2, x2 - 9, y2 - 2, x2 - 2, FEAT_PERM_EXTRA, FEAT_CARPET, 4, FEAT_DOOR_HEAD + 3);
	mark(y1 + 3, x2 - 8, y2 - 3, x2 - 3, PG_LOOT);
	strew(y1 + 4, x1 + 2, y2 - 2, m - 9, 7, FEAT_WOODEN_TABLE, FEAT_CARPET);
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_MON | PG_IN);
}

/* Shacks, rubble, puddles */
static void shacks(int y1, int x1, int y2, int x2) {
	int y, x, n, w, h, f;

	rect(y1, x1, y2, x2, FEAT_DIRT);
	for (y = y1; y + 4 <= y2; y += 6)
	for (x = x1; x + 6 <= x2; x += rr(9, 12)) {
		if (pc(18)) continue;
		h = MIN(rr(3, 5), y2 - y); w = MIN(rr(5, 8), x2 - x);
		f = pc(50) ? FEAT_WALL_EXTRA : pc(50) ? FEAT_PERM_EXTRA : FEAT_LOGS;
		hut(y, x, y + h - 1, x + w, f, FEAT_DIRT, pc(50) ? 2 : 8, pc(70) ? FEAT_DOOR_HEAD : FEAT_BROKEN);
		if (h > 2) mark(y + 1, x + 1, y + h - 2, x + w - 1, PG_IN | (pc(45) ? PG_LOOT : 0));
	}
	for (n = 0; n < 9; n++) strew(y1, x1, y2, x2, 1, pc(35) ? FEAT_PUDDLE : pc(40) ? FEAT_RUBBLE : pc(50) ? FEAT_CRATE : FEAT_SMALL_CAMPFIRE, FEAT_DIRT);
	mark(y1, x1, y2, x2, PG_MON);
}

/* A park: lawn, trees in rows, a fountain or a statue */
static void park(int y1, int x1, int y2, int x2) {
	int y, x, m = (x1 + x2) / 2, c = (y1 + y2) / 2;

	rect(y1, x1, y2, x2, FEAT_GRASS);
	for (y = y1 + 1; y <= y2 - 1; y += 3) for (x = x1 + 2; x <= x2 - 1; x += 5) put(y, x, pc(80) ? FEAT_TREE : FEAT_BUSH);
	strew(y1, x1, y2, x2, 24, FEAT_FLOWER, FEAT_GRASS);
	rect(c, x1, c, x2, FEAT_STREET); rect(y1, m, y2, m + 1, FEAT_STREET);
	disc(c, m, 4, FEAT_STREET);
	if (pc(50)) disc(c, m, 2, FEAT_DECO_WATER);
	else { ring(c, m, 1.5, 2.2, FEAT_FLOWER); put(c, m, FEAT_STATUE); }
	mark(y1, x1, y2, x2, PG_MON);
}

/* A landing pad with a ship or with freight */
static void pad(int y1, int x1, int y2, int x2) {
	int c = (y1 + y2) / 2, m = (x1 + x2) / 2, r = MIN((y2 - y1) / 2, (x2 - x1) / 4), i, k;

	rect(y1, x1, y2, x2, FEAT_TILE);
	disc(c, m, r, FEAT_LAUNCHPAD); ring(c, m, r - .6, r, FEAT_LANE);
	if (pc(70)) {
		int len = MIN(r * 2 - 3, 12);

		for (i = -len; i <= len; i++) for (k = -(len - ABS(i)) / 4; k <= (len - ABS(i)) / 4; k++) put(c + k, m + i, FEAT_SHIP);
	}
	strew(y1, x1, y2, x2, 14, FEAT_CRATE, FEAT_TILE);
	hut(y1, x1, y1 + 4, x1 + 8, FEAT_PERM_EXTRA, FEAT_TILE, 2, FEAT_DOOR_HEAD);
	mark(y1 + 1, x1 + 1, y1 + 3, x1 + 7, PG_LOOT | PG_IN);
	mark(y1, x1, y2, x2, PG_MON);
}

/* The streets of the districts with stores */
static void streets(int road) {
	int y, x;

	rect(1, 1, MAX_HGT - 2, MAX_WID - 2, road);
	/* the two big avenues */
	for (x = 1; x < MAX_WID - 1; x++) if (x % 4 < 2) { put(CY - 1, x, FEAT_LANE); put(CY + 1, x, FEAT_LANE); }
	for (y = 1; y < MAX_HGT - 1; y++) if (y % 2) { put(y, CX - 2, FEAT_LANE); put(y, CX + 2, FEAT_LANE); }
}

/* ------------------------------- The city itself ------------------------------- */

/* Somebody belongs here: npc.c finds a person for each job */
pg_role pg_cast[PG_MAX_CAST];
int pg_num_cast;

static void cast(int y, int x, int who) {
	if (!IN(y, x) || pg_num_cast >= PG_MAX_CAST) return;
	pg_cast[pg_num_cast].y = y; pg_cast[pg_num_cast].x = x;
	pg_cast[pg_num_cast++].who = who;
}
/* n of them, on ground of a certain kind */
static void crowd(int y1, int x1, int y2, int x2, int n, int who, int on) {
	int y, x, tries = n * 12;

	while (n > 0 && tries--) {
		y = rr(y1, y2); x = rr(x1, x2);
		if (!IN(y, x) || (on >= 0 ? G(y, x) != on : blocked(G(y, x)))) continue;
		cast(y, x, who); n--;
	}
}

/* What kind of district is this? */
static char district;
static bool good_part(void) { return(strchr("htg", district) != NULL); }
static bool bad_part(void) { return(strchr("is", district) != NULL); }
static int street_of(void) { return(district == 's' ? FEAT_DIRT : FEAT_STREET); }

/* Walls are not the same everywhere */
static int some_wall(void) {
	switch (district) {
	case 'h': return(pc(55) ? FEAT_SKYSCRAPER : pc(50) ? FEAT_PERM_EXTRA : 125);
	case 't': return(pc(50) ? FEAT_SKYSCRAPER : pc(60) ? FEAT_GLASS_WALL : 125);
	case 'g': return(pc(50) ? 125 : FEAT_GLASS_WALL);
	case 'n': return(pc(50) ? FEAT_PERM_EXTRA : pc(60) ? FEAT_SKYSCRAPER : FEAT_GRAFFITI);
	case 's': return(pc(35) ? FEAT_GRAFFITI : pc(60) ? FEAT_PERM_EXTRA : FEAT_SKYSCRAPER);
	}
	return(pc(70) ? FEAT_PERM_EXTRA : FEAT_SKYSCRAPER);
}

/* An empty building with doors in the middle of some sides (bits: 1 south, 2 north, 4 west, 8 east) */
static void shell(int y1, int x1, int y2, int x2, int wall, int floor, int doors) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2;

	rect(y1, x1, y2, x2, floor); frame(y1, x1, y2, x2, wall);
	if (doors & 1) { put(y2, m, FEAT_DOOR_HEAD); put(y2, m + 1, FEAT_DOOR_HEAD); }
	if (doors & 2) { put(y1, m, FEAT_DOOR_HEAD); put(y1, m + 1, FEAT_DOOR_HEAD); }
	if (doors & 4) put(c, x1, FEAT_DOOR_HEAD);
	if (doors & 8) put(c, x2, FEAT_DOOR_HEAD);
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_MON | PG_IN);
}
/* An inner wall across a building, with a door in it */
static void wall_h(int y, int x1, int x2, int wall, int door) { int x; for (x = x1; x <= x2; x++) put(y, x, wall); if (door) put(y, door, FEAT_DOOR_HEAD); }
static void wall_v(int x, int y1, int y2, int wall, int door) { int y; for (y = y1; y <= y2; y++) put(y, x, wall); if (door) put(door, x, FEAT_DOOR_HEAD); }

/* A table with people around it */
static void table(int y, int x, int who) {
	put(y, x, FEAT_WOODEN_TABLE); put(y, x + 1, FEAT_WOODEN_TABLE);
	if (who && pc(70)) cast(y, x - 1, who);
	if (who && pc(60)) cast(y, x + 2, who);
}
/* Airspeeders, parked in a row */
static void parked(int y, int x1, int x2, int gap) {
	int x;

	for (x = x1; x + 1 <= x2; x += gap) if (pc(80)) { put(y, x, FEAT_SPEEDER); put(y, x + 1, FEAT_SPEEDER); }
}

/* --------------------------------- Street life --------------------------------- */

/* A square full of stalls, with somebody behind each of them */
static void b_market(int y1, int x1, int y2, int x2) {
	int y, x, f = pc(50) ? FEAT_TILE : street_of();

	rect(y1, x1, y2, x2, f);
	for (y = y1 + 2; y + 2 <= y2; y += 5) for (x = x1 + 2 + rn(3); x + 4 <= x2; x += rr(8, 11)) {
		if (pc(12)) continue;
		rect(y, x, y, x + 3, pc(50) ? FEAT_STALL : FEAT_AWNING);
		if (pc(55)) { put(y + 1, x, FEAT_CRATE); put(y + 1, x + 3, FEAT_CRATE); }
		put(y, x + 1, f); cast(y, x + 1, CAST_VENDOR); /* in the gap, so that one can talk to him */
		if (pc(45)) cast(y - 1, x + 1 + rn(3), CAST_GUEST);
	}
	strew(y1, x1, y2, x2, 5, FEAT_BURNING_LAMP, f); strew(y1, x1, y2, x2, 4, FEAT_CRATE, f);
	mark(y1, x1, y2, x2, PG_MON);
}
/* A diner: a counter around the kitchen, and tables */
static void b_diner(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, y, x;

	shell(y1, x1, y2, x2, some_wall(), pc(50) ? FEAT_TILE : FEAT_FLOOR, 1 | 4);
	for (x = x1 + 2; x < x2 - 1; x += 3) put(y2, x, G(y2, x) == FEAT_DOOR_HEAD ? FEAT_DOOR_HEAD : FEAT_WINDOW);
	rect(y1 + 3, m - 7, y1 + 3, m + 7, FEAT_STALL); put(y1 + 1, m - 5, FEAT_MACHINE); put(y1 + 1, m, FEAT_MACHINE); put(y1 + 1, m + 5, FEAT_MACHINE);
	cast(y1 + 2, m - 3, CAST_COOK); cast(y1 + 2, m + 3, CAST_COOK);
	for (y = y1 + 5; y <= y2 - 2; y += 3) for (x = x1 + 3; x <= x2 - 5; x += 7) table(y, x, CAST_GUEST);
	put(y1 - 1, m, FEAT_NEON);
}
/* A place with benches around a fountain, and a band that plays for change */
static void b_plaza(int y1, int x1, int y2, int x2) {
	int c = (y1 + y2) / 2, m = (x1 + x2) / 2, i;

	rect(y1, x1, y2, x2, FEAT_TILE);
	if (pc(60)) { disc(c, m, 2.4, FEAT_DECO_WATER); ring(c, m, 2.5, 3.2, 126); }
	else { put(c, m, FEAT_STATUE); ring(c, m, 1, 1.6, FEAT_FLOWER); }
	for (i = 0; i < 8; i++) put(c + (int)(4.6 * sin(i * .785)), m + (int)(9.4 * cos(i * .785)), i % 2 ? FEAT_BENCH : FEAT_BURNING_LAMP);
	if (x2 - x1 > 26) {
		rect(y1 + 1, x1 + 2, y1 + 2, x1 + 7, FEAT_STAGE);
		cast(y1 + 1, x1 + 3, CAST_MUSICIAN); cast(y1 + 1, x1 + 6, CAST_MUSICIAN); if (pc(50)) cast(y1 + 2, x1 + 4, CAST_DANCER);
		crowd(y1 + 3, x1 + 1, y1 + 5, x1 + 10, 4, CAST_GUEST, FEAT_TILE);
	}
	crowd(y1, x1, y2, x2, 3, CAST_GUEST, FEAT_TILE);
	if (pc(70)) { put(y2 - 1, x2 - 5, FEAT_AWNING); put(y2 - 1, x2 - 3, FEAT_AWNING); cast(y2 - 1, x2 - 4, CAST_VENDOR); }
	mark(y1, x1, y2, x2, PG_MON);
}
/* Decks full of parked speeders */
static void b_parking(int y1, int x1, int y2, int x2) {
	int y;

	rect(y1, x1, y2, x2, FEAT_GRATING);
	for (y = y1 + 1; y <= y2 - 1; y += 3) parked(y, x1 + 2, x2 - 2, 4);
	hut(y1, x2 - 7, y1 + 3, x2, FEAT_PERM_EXTRA, FEAT_TILE, 2, FEAT_DOOR_HEAD);
	crowd(y1, x1, y2, x2, 2, CAST_PILOT, FEAT_GRATING);
	mark(y1, x1, y2, x2, PG_MON); mark(y1 + 1, x2 - 6, y1 + 2, x2 - 1, PG_LOOT);
}
/* A workshop for speeders and droids */
static void b_garage(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, x;

	shell(y1, x1, y2, x2, FEAT_PERM_EXTRA, FEAT_GRATING, 1 | 2);
	rect(y2, m - 2, y2, m + 3, FEAT_GRATING);
	for (x = x1 + 4; x + 6 < x2; x += 9) { rect((y1 + y2) / 2, x, (y1 + y2) / 2, x + 2, FEAT_SPEEDER); if (pc(60)) cast((y1 + y2) / 2 + 1, x + 1, CAST_WORKER); }
	for (x = x1 + 2; x < x2 - 1; x += 4) if (ABS(x - m) > 2) put(y1 + 1, x, pc(50) ? FEAT_MACHINE : FEAT_CRATE);
	strew(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 5, FEAT_SCRAPHEAP, FEAT_GRATING);
	if (pc(60)) cast(y2 - 1, x1 + 3, CAST_DROID);
	mark(y1 + 1, x1 + 1, y1 + 2, x2 - 1, PG_LOOT);
}
/* A hotel: a lobby, and rooms along two corridors */
static void b_hotel(int y1, int x1, int y2, int x2) {
	int w = some_wall(), m = (x1 + x2) / 2, x, c = (y1 + y2) / 2;

	apartments(y1, x1, y2, x2, w, FEAT_CARPET);
	/* the lobby goes through the middle */
	rect(y1 + 1, m - 5, y2 - 1, m + 5, FEAT_TILE); wall_v(m - 6, y1, y2, w, c); wall_v(m + 6, y1, y2, w, c);
	put(y2, m, FEAT_DOOR_HEAD); put(y1, m, FEAT_DOOR_HEAD);
	rect(c - 2, m - 2, c - 2, m + 2, FEAT_STALL); cast(c - 3, m, CAST_DROID);
	for (x = x1 + 3; x < x2 - 2; x += 5) if (ABS(x - m) > 7) { if (G(y1 + 1, x) == FEAT_CARPET) put(y1 + 1, x, FEAT_BED); if (G(y2 - 1, x) == FEAT_CARPET) put(y2 - 1, x, FEAT_BED); }
	crowd(y1 + 1, m - 5, y2 - 1, m + 5, 3, CAST_RICH, FEAT_TILE);
}
/* Rows of seats in front of a holoscreen */
static void b_theatre(int y1, int x1, int y2, int x2) {
	int y, x;

	shell(y1, x1, y2, x2, some_wall(), FEAT_CARPET, 1);
	rect(y1 + 1, x1 + 3, y1 + 1, x2 - 3, FEAT_HOLOAD); rect(y1 + 2, x1 + 5, y1 + 2, x2 - 5, FEAT_STAGE);
	for (y = y1 + 5; y <= y2 - 2; y += 2) for (x = x1 + 3; x <= x2 - 3; x++) if (x % 9) put(y, x, FEAT_SEATS);
	crowd(y1 + 4, x1 + 2, y2 - 1, x2 - 2, 5, CAST_GUEST, FEAT_SEATS);
	if (pc(60)) { cast(y1 + 2, (x1 + x2) / 2, CAST_MUSICIAN); cast(y1 + 2, (x1 + x2) / 2 + 4, CAST_DANCER); }
}
/* Offices: desks behind glass */
static void b_offices(int y1, int x1, int y2, int x2) {
	int y, x, c = (y1 + y2) / 2;

	shell(y1, x1, y2, x2, some_wall(), FEAT_TILE, 1 | 2 | 4 | 8);
	for (y = y1 + 1; y < y2; y += 1) for (x = x1 + 8; x < x2 - 3; x += 8) if (ABS(y - c) > 1) put(y, x, FEAT_GLASS_WALL);
	for (x = x1 + 1; x < x2; x++) { if (x % 8 != (x1 + 4) % 8) { if (G(c - 2, x) != FEAT_GLASS_WALL) put(c - 2, x, FEAT_GLASS_WALL); if (y2 - c > 3 && G(c + 2, x) != FEAT_GLASS_WALL) put(c + 2, x, FEAT_GLASS_WALL); } }
	put(c - 2, (x1 + x2) / 2, FEAT_DOOR_HEAD); if (y2 - c > 3) { put(c + 2, (x1 + x2) / 2, FEAT_DOOR_HEAD); put(c + 2, (x1 + x2) / 2 + 1, FEAT_DOOR_HEAD); }
	for (x = x1 + 3; x + 3 < x2; x += 8) { put(y1 + 2, x, FEAT_WOODEN_TABLE); put(y1 + 2, x + 1, FEAT_WOODEN_TABLE); if (pc(60)) cast(y1 + 1, x, CAST_RICH); }
	crowd(c - 1, x1 + 1, c + 1, x2 - 1, 3, pc(50) ? CAST_RICH : CAST_DROID, FEAT_TILE);
	mark(y1 + 1, x1 + 1, c - 3, x2 - 1, PG_LOOT);
}
/* Bath house: warm water and steam */
static void b_baths(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2;

	shell(y1, x1, y2, x2, 125, FEAT_TILE, 1 | 2);
	rect(c - 1, x1 + 4, c + 1, m - 3, FEAT_DECO_WATER); rect(c - 1, m + 4, c + 1, x2 - 4, FEAT_DECO_WATER);
	strew(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 14, FEAT_STEAM, FEAT_TILE);
	put(y1 + 1, x1 + 2, FEAT_BENCH); put(y1 + 1, x2 - 2, FEAT_BENCH); put(y2 - 1, x1 + 2, FEAT_BENCH); put(y2 - 1, x2 - 2, FEAT_BENCH);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 4, CAST_RICH, FEAT_TILE);
}
/* Something new is being built, as always */
static void b_construction(int y1, int x1, int y2, int x2) {
	int y, x;

	rect(y1, x1, y2, x2, FEAT_DIRT);
	for (x = x1; x <= x2; x += 2) { put(y1, x, FEAT_BARRICADE); put(y2, x, FEAT_BARRICADE); }
	for (y = y1 + 2; y <= y2 - 2; y += 4) for (x = x1 + 3; x <= x2 - 3; x += 6) { put(y, x, FEAT_SKYSCRAPER); if (pc(50)) rect(y, x + 1, y, x + 3, FEAT_GRATING); if (pc(35)) put(y, x + 4, FEAT_CRATE); }
	strew(y1, x1, y2, x2, 12, FEAT_RUBBLE, FEAT_DIRT);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 4, CAST_WORKER, FEAT_DIRT); crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 1, CAST_DROID, FEAT_DIRT);
	mark(y1, x1, y2, x2, PG_MON | PG_LOOT);
}
/* Gardens under glass that feed the towers */
static void b_hydroponics(int y1, int x1, int y2, int x2) {
	int y, x;

	shell(y1, x1, y2, x2, FEAT_GLASS_WALL, FEAT_GRATING, 1 | 2 | 4 | 8);
	for (y = y1 + 2; y <= y2 - 2; y += 2) for (x = x1 + 3; x <= x2 - 3; x++) if (x % 12 > 1) put(y, x, pc(88) ? FEAT_HYDROPONICS : FEAT_FLOWER);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 3, CAST_WORKER, FEAT_GRATING);
	mark(y1 + 1, x1 + 1, y1 + 1, x2 - 1, PG_LOOT);
}
/* Children, benches, a hedge */
static void b_garden(int y1, int x1, int y2, int x2) {
	int y, x, c = (y1 + y2) / 2, m = (x1 + x2) / 2;

	rect(y1, x1, y2, x2, FEAT_GRASS);
	if (pc(50)) { /* a maze of hedges */
		for (y = y1 + 1; y <= y2 - 1; y += 2) for (x = x1 + 1; x <= x2 - 1; x++) put(y, x, FEAT_BUSH);
		for (y = y1 + 1; y <= y2 - 1; y += 2) for (x = x1 + 1 + rn(8); x <= x2 - 1; x += rr(7, 14)) put(y, x, FEAT_GRASS);
		disc(c, m, 2.2, FEAT_TILE); put(c, m, FEAT_STATUE);
	} else { /* a pond with a path around it */
		disc(c, m, MIN(4.4, (y2 - y1) / 2.0 - 1), FEAT_TILE); disc(c, m, MIN(3.4, (y2 - y1) / 2.0 - 2), FEAT_SHAL_WATER);
		strew(y1, x1, y2, x2, 14, FEAT_TREE, FEAT_GRASS); strew(y1, x1, y2, x2, 20, FEAT_FLOWER, FEAT_GRASS); strew(y1, x1, y2, x2, 4, FEAT_BENCH, FEAT_GRASS);
	}
	crowd(y1, x1, y2, x2, 3, CAST_GUEST, FEAT_GRASS);
	mark(y1, x1, y2, x2, PG_MON);
}

/* ---------------------------------- Landmarks ---------------------------------- */

/* The opera: a round stage, and seats around it */
static void b_opera(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = y1 + 5, r, i;
	double a;

	shell(y1, x1, y2, x2, 125, FEAT_CARPET, 1 | 4 | 8);
	for (r = 5; r < y2 - c - 1; r += 2) for (i = 0; i < 90; i++) { a = i * .0349; put(c + (int)(r * sin(a)), m + (int)(2 * r * cos(a)), i % 15 < 2 ? FEAT_CARPET : FEAT_SEATS); }
	disc(c, m, 3.4, FEAT_STAGE);
	rect(y1 + 1, x1 + 1, y1 + 1, x2 - 1, FEAT_CARPET);
	cast(c, m, CAST_MUSICIAN); cast(c - 1, m - 4, CAST_MUSICIAN); cast(c - 1, m + 4, CAST_MUSICIAN); cast(c + 1, m, CAST_DANCER); cast(c, m - 2, CAST_DANCER); cast(c, m + 2, CAST_DANCER);
	crowd(c + 4, x1 + 1, y2 - 1, x2 - 1, 9, CAST_RICH, FEAT_SEATS);
	for (i = x1 + 3; i < x2 - 2; i += 7) if (ABS(i - m) > 3) put(y2 + 1, i, FEAT_STATUE);
}
/* A round shaft that goes down for thousands of levels. Traffic all around it. */
static void b_portal(int y1, int x1, int y2, int x2) {
	int c = (y1 + y2) / 2, m = (x1 + x2) / 2, y, x, r = MIN((y2 - y1) / 2, (x2 - x1) / 4);
	double d;

	rect(y1, x1, y2, x2, FEAT_TILE);
	for (y = y1; y <= y2; y++) for (x = x1; x <= x2; x++) {
		d = hypot((x - m) / 2.0, y - c);
		if (d < r - 2.4) put(y, x, FEAT_CANYON);
		else if (d < r - 1.5) put(y, x, (x + y) % 3 ? ((x + y) % 2 ? FEAT_TRAFFIC_H1 : FEAT_TRAFFIC_H2) : FEAT_CANYON);
		else if (d < r - .7) put(y, x, FEAT_CORDON_N);
	}
	cast(y1, x1 + 2, CAST_POLICE); cast(y2, x2 - 2, CAST_POLICE);
	put(y1, x1, FEAT_HOLOAD); put(y1, x2, FEAT_HOLOAD); put(y2, x1, FEAT_HOLOAD); put(y2, x2, FEAT_HOLOAD);
	crowd(y1, x1, y2, x2, 3, CAST_PILOT, FEAT_TILE);
	mark(y1, x1, y2, x2, PG_MON);
}
/* A medcenter: beds on both sides, tanks in the back */
static void b_hospital(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, x;

	shell(y1, x1, y2, x2, 125, FEAT_TILE, 1);
	wall_h(c, x1, x2, 125, m); put(c, m + 1, FEAT_DOOR_HEAD);
	for (x = x1 + 3; x < x2 - 2; x += 5) {
		if (ABS(x - m) > 2) { put(y1 + 1, x, pc(35) ? FEAT_BACTATANK : FEAT_BED); if (pc(45)) cast(y1 + 2, x, CAST_PATIENT); }
	}
	crowd(y1 + 2, x1 + 1, c - 1, x2 - 1, 3, CAST_MEDIC, FEAT_TILE);
	rect(c + 2, m - 3, c + 2, m + 4, FEAT_STALL); cast(c + 1, m, CAST_MEDIC);
	for (x = x1 + 2; x < m - 5; x += 4) put(y2 - 1, x, FEAT_BENCH);
	crowd(c + 2, x1 + 1, y2 - 1, m - 5, 3, CAST_PATIENT, FEAT_TILE);
	mark(y1 + 1, x1 + 1, c - 1, x2 - 1, PG_LOOT);
}
/* The university: a lecture hall and a library */
static void b_university(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, y, x, c = (y1 + y2) / 2;

	shell(y1, x1, y2, x2, 125, FEAT_CARPET, 1 | 2);
	wall_v(m - 2, y1, y2, 125, c); wall_v(m + 3, y1, y2, 125, c);
	/* left: seats in front of a desk */
	rect(c - 1, x1 + 2, c + 1, x1 + 2, FEAT_WOODEN_TABLE); cast(c, x1 + 1, CAST_SCHOLAR);
	for (x = x1 + 6; x < m - 4; x += 3) for (y = y1 + 2; y <= y2 - 2; y++) if (y != c) put(y, x, FEAT_SEATS);
	crowd(y1 + 2, x1 + 5, y2 - 2, m - 4, 6, CAST_SCHOLAR, FEAT_SEATS);
	/* right: shelves */
	for (y = y1 + 2; y <= y2 - 2; y += 2) for (x = m + 6; x <= x2 - 3; x++) if (x % 9 > 1) put(y, x, FEAT_SHELF);
	crowd(y1 + 1, m + 5, y2 - 1, x2 - 1, 3, CAST_SCHOLAR, FEAT_CARPET);
	mark(y1 + 1, m + 4, y2 - 1, x2 - 1, PG_LOOT);
}
/* Where senators live: few rooms, big ones, with a garden on the roof */
static void b_penthouse(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, w = pc(50) ? FEAT_GLASS_WALL : 125;

	shell(y1, x1, y2, x2, w, FEAT_CARPET, 1);
	wall_v(m - 6, y1, y2, w, c); wall_v(m + 7, y1, y2, w, c);
	rect(y1 + 1, m + 8, y2 - 1, x2 - 1, FEAT_GRASS); strew(y1 + 1, m + 8, y2 - 1, x2 - 1, 7, FEAT_TREE, FEAT_GRASS); strew(y1 + 1, m + 8, y2 - 1, x2 - 1, 9, FEAT_FLOWER, FEAT_GRASS);
	disc(c, m, 1.4, FEAT_DECO_WATER);
	put(y1 + 1, x1 + 3, FEAT_BED); put(y1 + 1, x1 + 4, FEAT_BED); put(y2 - 2, x1 + 4, FEAT_WOODEN_TABLE);
	put(y1 + 1, m - 4, FEAT_STATUE); put(y1 + 1, m + 5, FEAT_STATUE);
	cast(y2 - 1, m - 3, CAST_POLICE); cast(y2 - 1, m + 4, CAST_POLICE);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 3, CAST_RICH, FEAT_CARPET); crowd(y1 + 1, x1 + 1, y2 - 1, m, 1, CAST_DROID, FEAT_CARPET);
	mark(y1 + 1, x1 + 1, y2 - 1, m - 7, PG_LOOT);
}
/* A gallery */
static void b_gallery(int y1, int x1, int y2, int x2) {
	int x, y, c = (y1 + y2) / 2;

	shell(y1, x1, y2, x2, 125, FEAT_TILE, 1 | 2 | 4 | 8);
	for (y = y1 + 2; y <= y2 - 2; y += MAX(3, (y2 - y1 - 4))) for (x = x1 + 4; x < x2 - 3; x += 6) put(y, x, pc(70) ? FEAT_STATUE : FEAT_HOLOAD);
	rect(c, x1 + 2, c, x2 - 2, FEAT_CARPET);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 3, CAST_RICH, FEAT_TILE); cast(c, x1 + 3, CAST_SCHOLAR);
	mark(y1 + 1, x1 + 1, y1 + 2, x2 - 1, PG_LOOT);
}
/* A bank with its vault */
static void b_vault(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, i;

	shell(y1, x1, y2, x2, FEAT_SKYSCRAPER, FEAT_TILE, 1);
	for (i = 0; i < 4; i++) { put(y2 - 2, m - 9 + i * 6, FEAT_STATUE); }
	rect(c + 1, x1 + 3, c + 1, x2 - 3, FEAT_STALL); put(c + 1, x1 + 5, FEAT_TILE);
	for (i = x1 + 8; i < x2 - 4; i += 7) cast(c, i, CAST_RICH);
	hut(y1 + 1, m - 6, c - 1, m + 7, FEAT_PERM_EXTRA, FEAT_TILE, 2, FEAT_DOOR_HEAD + 6);
	mark(y1 + 2, m - 5, c - 2, m + 6, PG_LOOT);
	cast(y2 - 1, m - 3, CAST_POLICE); cast(y2 - 1, m + 4, CAST_POLICE);
	crowd(c + 2, x1 + 1, y2 - 1, x2 - 1, 3, CAST_RICH, FEAT_TILE);
}
/* A memorial for the dead of the Clone Wars. The Empire took the names off. */
static void b_memorial(int y1, int x1, int y2, int x2) {
	int x, c = (y1 + y2) / 2;

	rect(y1, x1, y2, x2, FEAT_TILE);
	rect(c, x1, c, x2, FEAT_CARPET);
	for (x = x1 + 3; x <= x2 - 3; x += 5) { put(c - 2, x, FEAT_STATUE); put(c + 2, x, FEAT_STATUE); if (pc(60)) { put(c - 3, x, FEAT_FLOWER); put(c + 3, x, FEAT_FLOWER); } }
	put(c, (x1 + x2) / 2, 131); /* a flame */
	crowd(y1, x1, y2, x2, 3, CAST_GUEST, FEAT_TILE);
	mark(y1, x1, y2, x2, PG_MON);
}

/* ------------------------------------- Crime ------------------------------------- */

/* A gang lives here: barricades, a big table, and what they have stolen */
static void b_hideout(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, x;

	shell(y1, x1, y2, x2, pc(60) ? FEAT_GRAFFITI : FEAT_PERM_EXTRA, FEAT_FLOOR, 1 | 4);
	wall_v(x2 - 9, y1, y2, FEAT_PERM_EXTRA, c);
	for (x = m - 6; x <= m + 6; x += 2) if (ABS(x - m) > 1) put(y2 - 2, x, FEAT_BARRICADE);
	table(c, m - 6, CAST_GANG); table(c - 2, x1 + 5, CAST_GANG);
	cast(c, m - 1, CAST_BOSS); cast(y2 - 1, m - 3, CAST_GANG); cast(y2 - 1, m + 3, CAST_GANG);
	strew(y1 + 1, x2 - 8, y2 - 1, x2 - 1, 9, FEAT_CRATE, FEAT_FLOOR);
	mark(y1 + 1, x2 - 8, y2 - 1, x2 - 1, PG_LOOT);
}
/* A spice den: cushions, smoke, and nobody who asks */
static void b_den(int y1, int x1, int y2, int x2) {
	int y, x;

	shell(y1, x1, y2, x2, FEAT_PERM_EXTRA, FEAT_CARPET, pc(50) ? 1 : 2);
	for (y = y1 + 2; y <= y2 - 2; y += 3) for (x = x1 + 3; x <= x2 - 3; x += 6) { put(y, x, pc(50) ? FEAT_BED : FEAT_SEATS); if (pc(40)) cast(y, x + 1, pc(60) ? CAST_GUEST : CAST_GANG); }
	strew(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 16, FEAT_STEAM, FEAT_CARPET);
	cast(y1 + 1, x2 - 2, CAST_BOSS);
	mark(y1 + 1, x2 - 5, y1 + 2, x2 - 1, PG_LOOT);
}
/* Two fight, everybody else has money on it */
static void b_fight(int y1, int x1, int y2, int x2) {
	int c = (y1 + y2) / 2, m = (x1 + x2) / 2, i, f = pc(50) ? FEAT_DIRT : FEAT_GRATING;
	double r = MIN(4.0, (y2 - y1) / 2.0 - 2);

	rect(y1, x1, y2, x2, f);
	ring(c, m, r - .4, r + .4, FEAT_BARS_N); put(c + (int)r, m, f); put(c + (int)r, m + 1, f); put(c - (int)r, m, f);
	cast(c, m - 2, CAST_FIGHTER); cast(c, m + 2, CAST_FIGHTER);
	for (i = 0; i < 12; i++) { int y = c + (int)((r + 1.6) * sin(i * .5236)), x = m + (int)(2 * (r + 1.6) * cos(i * .5236)); if (y > y1 && y < y2 && pc(65)) cast(y, x, pc(80) ? CAST_GUEST : CAST_GANG); }
	put(y1, x1, FEAT_SMALL_CAMPFIRE); put(y1, x2, FEAT_SMALL_CAMPFIRE); put(y2, x1, FEAT_SMALL_CAMPFIRE); put(y2, x2, FEAT_SMALL_CAMPFIRE);
	mark(y1, x1, y2, x2, PG_MON);
}
/* The start of an illegal race */
static void b_race(int y1, int x1, int y2, int x2) {
	int y, x, c = (y1 + y2) / 2;

	rect(y1, x1, y2, x2, FEAT_STREET);
	for (y = c - 2; y <= c + 2; y++) for (x = x1; x <= x2; x++) if (y == c - 2 || y == c + 2 ? x % 3 : (x < x1 + 5 && (x + y) % 2)) put(y, x, FEAT_LANE);
	for (y = c - 1; y <= c + 1; y++) { put(y, x1 + 7, FEAT_SPEEDER); put(y, x1 + 8, FEAT_SPEEDER); cast(y, x1 + 6, CAST_RACER); }
	for (x = x1 + 12; x < x2; x += 9) { put(c - 2, x, FEAT_NEON); put(c + 2, x, FEAT_NEON); }
	crowd(y1, x1, c - 3, x2, 5, CAST_GUEST, FEAT_STREET); crowd(c + 3, x1, y2, x2, 4, CAST_GUEST, FEAT_STREET); crowd(c + 3, x1, y2, x2, 1, CAST_GANG, FEAT_STREET);
	mark(y1, x1, y2, x2, PG_MON);
}
/* Crates up to the ceiling, and people who do not want to be seen between them */
static void b_warehouse(int y1, int x1, int y2, int x2) {
	int y, x;

	shell(y1, x1, y2, x2, FEAT_PERM_EXTRA, FEAT_FLOOR, 1 | 2);
	for (y = y1 + 2; y <= y2 - 2; y++) for (x = x1 + 3; x <= x2 - 3; x++) if ((x - x1) % 7 > 1 && (y - y1) % 4 > 1 && pc(92)) put(y, x, FEAT_CRATE);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 3, bad_part() ? CAST_GANG : CAST_WORKER, FEAT_FLOOR);
	if (bad_part()) crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 1, CAST_BOSS, FEAT_FLOOR);
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_LOOT);
}
/* Cards, dice, and a man with four arms at the door */
static void b_casino(int y1, int x1, int y2, int x2) {
	int y, x, m = (x1 + x2) / 2;

	shell(y1, x1, y2, x2, some_wall(), FEAT_CARPET, 1);
	for (x = x1; x <= x2; x += 4) put(y1, x, FEAT_NEON);
	for (y = y1 + 3; y <= y2 - 3; y += 4) for (x = x1 + 5; x <= x2 - 6; x += 9) { disc(y, x, 1, FEAT_WOODEN_TABLE); if (pc(75)) cast(y, x - 3, CAST_GUEST); if (pc(75)) cast(y, x + 3, CAST_GUEST); if (pc(40)) cast(y - 2, x, CAST_RICH); }
	cast(y2 - 1, m - 2, bad_part() ? CAST_BOSS : CAST_MUSICIAN);
	mark(y1 + 1, x1 + 1, y1 + 1, x2 - 1, PG_LOOT);
}

/* ------------------------------------- Law ------------------------------------- */

/* A police station: the desk, the cells, the lockers */
static void b_police(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, x;

	shell(y1, x1, y2, x2, FEAT_SKYSCRAPER, FEAT_TILE, 1);
	for (x = x1; x + 5 <= x2; x += 6) {
		wall_v(x, y1, c - 2, FEAT_SKYSCRAPER, 0);
		rect(c - 2, x + 1, c - 2, x + 5, FEAT_BARS_V); put(c - 2, x + 3, FEAT_DOOR_HEAD + 4);
		if (pc(55)) cast(y1 + 1, x + 2, CAST_PRISONER);
		put(y1 + 1, x + 4, FEAT_BED);
	}
	frame(y1, x1, y2, x2, FEAT_SKYSCRAPER); put(y2, m, FEAT_DOOR_HEAD); put(y2, m + 1, FEAT_DOOR_HEAD);
	rect(c + 1, m - 4, c + 1, m + 4, FEAT_STALL); cast(c, m, CAST_POLICE);
	cast(y2 - 1, m - 3, CAST_POLICE); cast(y2 - 1, m + 4, CAST_POLICE); cast(c, x1 + 3, CAST_POLICE);
	hut(y2 - 4, x2 - 7, y2, x2, FEAT_SKYSCRAPER, FEAT_TILE, 4, FEAT_DOOR_HEAD + 5);
	mark(y2 - 3, x2 - 6, y2 - 1, x2 - 1, PG_LOOT);
}
/* A checkpoint: barricades across the square, and a scanner */
static void b_checkpoint(int y1, int x1, int y2, int x2) {
	int y, c = (y1 + y2) / 2, m = (x1 + x2) / 2;

	rect(y1, x1, y2, x2, FEAT_TILE);
	for (y = y1; y <= y2; y++) if (ABS(y - c) > 1) { put(y, m - 5, y % 2 ? FEAT_BARRICADE : FEAT_CORDON_V); put(y, m + 6, y % 2 ? FEAT_BARRICADE : FEAT_CORDON_V); }
	hut(y1 + 1, m - 2, y1 + 4, m + 3, FEAT_PERM_EXTRA, FEAT_TILE, 2, FEAT_DOOR_HEAD);
	put(c - 1, m - 6, FEAT_HOLOAD); put(c + 1, m + 7, FEAT_HOLOAD);
	cast(c, m - 3, CAST_POLICE); cast(c, m + 4, CAST_POLICE); cast(c + 2, m, CAST_POLICE); cast(c + 1, m + 1, CAST_DROID);
	crowd(c - 1, x1, c + 1, m - 7, 4, CAST_GUEST, FEAT_TILE);
	mark(y1, x1, y2, x2, PG_MON); mark(y1 + 2, m - 1, y1 + 3, m + 2, PG_LOOT);
}
/* The police has found a hideout, right now */
static void b_raid(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, x;

	rect(y1, x1, y2, x2, FEAT_STREET);
	shell(y1, x1 + 3, c + 1, x2 - 3, FEAT_GRAFFITI, FEAT_FLOOR, 1);
	put(c + 1, m - 7, FEAT_RUBBLE); put(c + 1, m - 6, FEAT_FLOOR); put(c + 2, m - 7, FEAT_SMALL_CAMPFIRE);
	strew(y1 + 1, x1 + 4, c, x2 - 4, 8, FEAT_CRATE, FEAT_FLOOR); strew(y1 + 1, x1 + 4, c, x2 - 4, 4, FEAT_BARRICADE, FEAT_FLOOR);
	crowd(y1 + 1, x1 + 4, c, x2 - 4, 4, CAST_GANG, FEAT_FLOOR); crowd(y1 + 1, x1 + 4, c, x2 - 4, 1, CAST_BOSS, FEAT_FLOOR);
	for (x = m - 12; x <= m + 12; x += 6) { put(y2 - 2, x, FEAT_SPEEDER); put(y2 - 2, x + 1, FEAT_SPEEDER); if (ABS(x - m) > 1) cast(y2 - 1, x, CAST_POLICE); }
	cast(c + 2, m - 3, CAST_POLICE); cast(c + 2, m + 4, CAST_POLICE);
	mark(y1, x1, y2, x2, PG_MON); mark(y1 + 1, x1 + 4, c, x2 - 4, PG_LOOT);
}
/* Prisoners on their way to a ship */
static void b_transport(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, i, k;

	rect(y1, x1, y2, x2, FEAT_TILE); frame(y1, x1, y2, x2, FEAT_BARS_N); rect(y2, m - 2, y2, m + 3, FEAT_TILE); put(c, x1, FEAT_TILE);
	disc(c, m + 6, MIN(5, (y2 - y1) / 2 - 1), FEAT_LAUNCHPAD);
	for (i = -8; i <= 8; i++) for (k = -(8 - ABS(i)) / 3; k <= (8 - ABS(i)) / 3; k++) put(c + k, m + 6 + i, FEAT_SHIP);
	for (i = 0; i < 4; i++) cast(c, m - 6 - i * 3, CAST_PRISONER);
	cast(c - 1, m - 8, CAST_POLICE); cast(c + 1, m - 11, CAST_POLICE); cast(c + 2, m - 5, CAST_POLICE);
	mark(y1, x1, y2, x2, PG_MON);
}

/* --------------------------------- The dark parts --------------------------------- */

/* What is left of a tower that came down */
static void b_ruin(int y1, int x1, int y2, int x2) {
	int y, x, w = some_wall();

	for (y = y1; y <= y2; y++) for (x = x1; x <= x2; x++) put(y, x, pc(60) ? FEAT_DIRT : pc(50) ? FEAT_FLOOR : pc(40) ? FEAT_RUBBLE : FEAT_ASH);
	for (x = x1; x <= x2; x++) { if (pc(55)) put(y1, x, w); if (pc(45)) put(y2, x, w); if (pc(35)) put((y1 + y2) / 2, x, w); }
	for (y = y1; y <= y2; y++) { if (pc(55)) put(y, x1, w); if (pc(55)) put(y, x2, w); if (pc(40)) put(y, (x1 + x2) / 2, w); }
	strew(y1, x1, y2, x2, 3, FEAT_SMALL_CAMPFIRE, FEAT_DIRT);
	crowd(y1, x1, y2, x2, 2, CAST_VERMIN, FEAT_DIRT);
	mark(y1, x1, y2, x2, PG_MON | PG_LOOT);
}
/* Canals of something that was water once, with gratings across */
static void b_canals(int y1, int x1, int y2, int x2) {
	int y, x;

	rect(y1, x1, y2, x2, FEAT_FLOOR);
	for (y = y1 + 2; y <= y2 - 2; y += 4) rect(y, x1 + 1, y + 1, x2 - 1, FEAT_TAINTED_WATER);
	for (x = x1 + 4 + rn(4); x < x2 - 1; x += rr(9, 14)) rect(y1, x, y2, x + 1, FEAT_GRATING);
	for (x = x1 + 2; x < x2; x += 11) put(y1, x, FEAT_MACHINE);
	strew(y1, x1, y2, x2, 8, FEAT_STEAM, FEAT_FLOOR);
	crowd(y1, x1, y2, x2, 2, CAST_VERMIN, FEAT_FLOOR);
	mark(y1, x1, y2, x2, PG_MON);
}
/* A yard full of dead speeders, dead droids and living dogs */
static void b_scrapyard(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2;

	rect(y1, x1, y2, x2, FEAT_DIRT); frame(y1, x1, y2, x2, FEAT_BARS_N);
	rect(y2, m - 1, y2, m + 2, FEAT_DIRT); rect(y1, m - 1, y1, m + 2, FEAT_DIRT);
	strew(y1 + 1, x1 + 1, y2 - 1, x2 - 1, (y2 - y1) * (x2 - x1) / 7, FEAT_SCRAPHEAP, FEAT_DIRT);
	strew(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 10, FEAT_SPEEDER, FEAT_DIRT);
	hut(y1 + 1, x1 + 1, y1 + 4, x1 + 8, FEAT_LOGS, FEAT_DIRT, 2, FEAT_DOOR_HEAD); cast(y1 + 5, x1 + 4, CAST_VENDOR);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 2, bad_part() ? CAST_GANG : CAST_WORKER, FEAT_DIRT);
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_MON | PG_LOOT);
}
/* A power station: generators in cages, and a glowing core */
static void b_power(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2, c = (y1 + y2) / 2, x;

	shell(y1, x1, y2, x2, FEAT_PERM_EXTRA, FEAT_GRATING, 1 | 2 | 4 | 8);
	disc(c, m, 2.6, FEAT_PERM_EXTRA); disc(c, m, 1.5, FEAT_DEEP_LAVA); ring(c, m, 3.5, 4.1, FEAT_CORDON_N);
	for (x = x1 + 3; x < x2 - 2; x += 5) if (ABS(x - m) > 10) { rect(c - 2, x, c - 1, x + 1, FEAT_MACHINE); rect(c + 1, x, c + 2, x + 1, FEAT_MACHINE); }
	strew(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 10, FEAT_STEAM, FEAT_GRATING);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 3, CAST_WORKER, FEAT_GRATING);
	mark(y1 + 1, x1 + 1, y1 + 1, x2 - 1, PG_LOOT);
}
/* Doss house: beds, beds, beds */
static void b_doss(int y1, int x1, int y2, int x2) {
	int y, x;

	shell(y1, x1, y2, x2, some_wall(), FEAT_FLOOR, 1);
	for (y = y1 + 2; y <= y2 - 2; y += 2) for (x = x1 + 2; x <= x2 - 2; x += 4) if (pc(80)) put(y, x, FEAT_BED);
	crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 4, pc(50) ? CAST_GUEST : CAST_PATIENT, FEAT_FLOOR);
	mark(y1 + 1, x1 + 1, y2 - 1, x2 - 1, PG_LOOT);
}

/* The older kinds, in this form */
static void b_flats(int y1, int x1, int y2, int x2) { apartments(y1, x1, y2, x2, some_wall(), pc(60) ? FEAT_TILE : FEAT_CARPET); }
static void b_poor_flats(int y1, int x1, int y2, int x2) { apartments(y1, x1, y2, x2, some_wall(), FEAT_DIRT); }
static void b_tower(int y1, int x1, int y2, int x2) { glass_tower(y1, x1, y2, x2); crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 3, CAST_RICH, FEAT_TILE); }
static void b_factory(int y1, int x1, int y2, int x2) { factory(y1, x1, y2, x2); crowd(y1 + 1, x1 + 1, y2 - 1, x2 - 1, 2, CAST_WORKER, FEAT_FLOOR); }
static void b_club(int y1, int x1, int y2, int x2) {
	int m = (x1 + x2) / 2;

	club(y1, x1, y2, x2);
	crowd(y1 + 4, m - 7, y2 - 3, m + 7, 4, CAST_DANCER, FEAT_NEONFLOOR); crowd(y1 + 4, x1 + 2, y2 - 2, m - 9, 4, CAST_GUEST, FEAT_CARPET);
	cast(y1 + 2, m - 3, CAST_MUSICIAN); cast(y1 + 2, m, CAST_MUSICIAN); cast(y1 + 2, m + 3, CAST_MUSICIAN); cast(y1 + 2, x1 + 4, CAST_COOK);
}
static void b_shacks(int y1, int x1, int y2, int x2) { shacks(y1, x1, y2, x2); }
static void b_park(int y1, int x1, int y2, int x2) { park(y1, x1, y2, x2); crowd(y1, x1, y2, x2, 3, CAST_GUEST, FEAT_GRASS); }
static void b_pad(int y1, int x1, int y2, int x2) { pad(y1, x1, y2, x2); crowd(y1, x1, y2, x2, 2, CAST_PILOT, FEAT_TILE); crowd(y1, x1, y2, x2, 2, CAST_WORKER, FEAT_TILE); }

/* Which building stands where: smallest size, how common it is in each kind of
 * district (homes, towers, industry, slums, green, pads, night), and how many of
 * them one sector may have. */
typedef struct building building;
struct building {
	void (*draw)(int y1, int x1, int y2, int x2);
	byte hgt, wid;
	byte h, t, i, s, g, p, n;
	byte max;
};
static const building buildings[] = {
	/*		 hgt wid   h   t   i   s   g   p   n  max */
	{b_flats,	  9, 14,  34, 10,  4,  0,  6,  4, 10,  6},
	{b_poor_flats,	  9, 14,   0,  0,  6, 16,  0,  2,  6,  3},
	{b_tower,	  9, 16,   8, 34,  0,  0, 10,  4,  6,  5},
	{b_offices,	  8, 20,   4, 22,  4,  0,  4,  8,  4,  3},
	{b_factory,	  9, 18,   0,  0, 34, 10,  0, 12,  2,  4},
	{b_club,	 10, 32,   0,  0,  0,  2,  0,  0, 26,  2},
	{b_shacks,	  8, 14,   0,  0,  6, 34,  0,  0,  4,  4},
	{b_park,	  7, 16,  12, 12,  0,  0, 34,  0,  2,  3},
	{b_garden,	  8, 16,  10,  8,  0,  0, 30,  0,  2,  3},
	{b_pad,		 11, 26,   2,  4, 10,  0,  0, 40,  2,  4},
	{b_market,	  8, 18,  12,  4,  4, 10,  8, 12, 12,  2},
	{b_diner,	  9, 20,  10,  5,  3,  3,  4, 10, 14,  2},
	{b_plaza,	  9, 22,  10, 12,  0,  0, 20,  4, 12,  2},
	{b_parking,	  7, 18,   8,  8,  6,  2,  2, 16,  8,  2},
	{b_garage,	  8, 20,   4,  2, 10,  6,  0, 16,  5,  2},
	{b_hotel,	 10, 30,  10, 10,  0,  0,  4, 10, 12,  1},
	{b_theatre,	 11, 22,   7,  6,  0,  0,  6,  0, 16,  1},
	{b_baths,	  8, 24,   4,  8,  0,  0,  8,  0,  6,  1},
	{b_construction,  8, 18,   5,  5,  8,  4,  2,  5,  4,  1},
	{b_hydroponics,	  8, 18,   4,  3,  8,  0, 16,  0,  0,  1},
	{b_opera,	 15, 32,   3, 10,  0,  0, 10,  0,  8,  1},
	{b_portal,	 13, 28,   7,  7,  7, 10,  4,  8,  9,  1},
	{b_hospital,	 11, 28,  10,  6,  1,  2,  5,  4,  3,  1},
	{b_university,	 10, 32,   9,  7,  0,  0, 10,  0,  0,  1},
	{b_penthouse,	 10, 30,   3, 14,  0,  0,  7,  0,  2,  1},
	{b_gallery,	  9, 20,   4, 10,  0,  0, 12,  0,  5,  1},
	{b_vault,	 11, 26,   2, 12,  0,  0,  0,  3,  4,  1},
	{b_memorial,	  9, 22,   4,  5,  0,  0, 12,  0,  1,  1},
	{b_hideout,	 10, 26,   1,  0, 12, 16,  0,  4,  8,  2},
	{b_den,		  8, 16,   1,  0,  6, 14,  0,  2, 12,  2},
	{b_fight,	 11, 24,   0,  0, 10, 13,  0,  3,  8,  1},
	{b_race,	 11, 28,   1,  0,  9,  6,  0,  4, 11,  1},
	{b_warehouse,	  8, 18,   0,  0, 24,  9,  0, 18,  4,  2},
	{b_casino,	 10, 24,   0,  4,  0,  4,  0,  2, 18,  1},
	{b_police,	 11, 26,   7,  7,  3,  3,  3,  7,  6,  1},
	{b_checkpoint,	 10, 26,   5,  8,  4,  3,  4, 10,  5,  1},
	{b_raid,	 13, 30,   3,  2,  8, 10,  0,  5,  8,  1},
	{b_transport,	 11, 30,   2,  2,  5,  4,  0,  9,  2,  1},
	{b_ruin,	  7, 14,   0,  0, 12, 20,  0,  0,  2,  2},
	{b_canals,	  9, 20,   0,  0, 14, 14,  0,  0,  1,  1},
	{b_scrapyard,	  9, 22,   0,  0, 16, 12,  0,  5,  1,  1},
	{b_power,	  9, 24,   1,  1, 14,  3,  0,  4,  1,  1},
	{b_doss,	  8, 16,   0,  0,  4, 12,  0,  2,  5,  2},
	{NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
};
#define NUM_BUILDINGS	((int)(sizeof(buildings) / sizeof(building)) - 1)
static byte built[64];

/* Something for this lot. What stands here already becomes less likely, so that
 * every block looks different. */
static void lot(char c, int y1, int x1, int y2, int x2) {
	int i, w, sum, pass, r = 0, hgt = y2 - y1 + 1, wid = x2 - x1 + 1;
	const building *b;
	char old = district;

	if (hgt < 3 || wid < 5) { rect(y1, x1, y2, x2, FEAT_PERM_EXTRA); return; }
	district = c;
	for (pass = 0; pass < 2; pass++) {
		for (i = sum = 0; i < NUM_BUILDINGS; i++) {
			b = &buildings[i];
			if (hgt < b->hgt || wid < b->wid || built[i] >= b->max) continue;
			switch (c) {
			case 'h': w = b->h; break;
			case 't': w = b->t; break;
			case 'i': w = b->i; break;
			case 's': w = b->s; break;
			case 'g': w = b->g; break;
			case 'p': w = b->p; break;
			default: w = b->n;
			}
			/* Big things want big lots */
			if (b->hgt * b->wid * 5 < hgt * wid) w = w * 2 / 3;
			w = w * 6 / (1 + 3 * built[i]);
			sum += w;
			if (pass && r < sum) { built[i]++; b->draw(y1, x1, y2, x2); district = old; return; }
		}
		if (!sum) break;
		r = rn(sum);
	}
	/* Too small for anything */
	if (bad_part()) { rect(y1, x1, y2, x2, FEAT_DIRT); strew(y1, x1, y2, x2, 6, FEAT_RUBBLE, FEAT_DIRT); strew(y1, x1, y2, x2, 3, FEAT_CRATE, FEAT_DIRT); }
	else if (pc(50)) { rect(y1, x1, y2, x2, FEAT_GRASS); strew(y1, x1, y2, x2, 8, FEAT_TREE, FEAT_GRASS); strew(y1, x1, y2, x2, 6, FEAT_FLOWER, FEAT_GRASS); }
	else rect(y1, x1, y2, x2, some_wall());
	district = old;
}

/* -------------------------------- Plans of the streets -------------------------------- */

/* The kind of the neighbour begins near the border */
static char here(int lx, int ly, int y, int x) {
	int dx = x < 40 ? -1 : x > 158 ? 1 : 0, dy = y < 14 ? 1 : y > 52 ? -1 : 0;

	if (dx && dy) { if (pc(50)) dx = 0; else dy = 0; }
	if ((dx || dy) && pc(30)) return(land(WORLD_CORUSCANT, lx + dx, ly + dy));
	return(land(WORLD_CORUSCANT, lx, ly));
}

/* Cut a block into smaller ones, with streets of different width between them */
static void blocks(int lx, int ly, int y1, int x1, int y2, int x2, int big) {
	int hgt = y2 - y1 + 1, wid = x2 - x1 + 1, s, cut;

	/* Letters are twice as high as wide */
	if (hgt <= 26 && wid <= 58 && hgt >= 9 && wid >= 18 && pc(16)) { /* a big one */
		lot(here(lx, ly, (y1 + y2) / 2, (x1 + x2) / 2), y1, x1, y2, x2);
		return;
	}
	if (hgt * 2 > wid ? hgt >= 19 + big : 0) {
		s = pc(25) ? 3 : pc(60) ? 2 : 1;
		cut = y1 + rr(8, hgt - 9 - s);
		blocks(lx, ly, y1, x1, cut - 1, x2, big); blocks(lx, ly, cut + s, x1, y2, x2, big);
		return;
	}
	if (wid >= 37 + big * 2) {
		s = pc(25) ? 5 : pc(60) ? 3 : 2;
		cut = x1 + rr(16, wid - 17 - s);
		blocks(lx, ly, y1, x1, y2, cut - 1, big); blocks(lx, ly, y1, cut + s, y2, x2, big);
		return;
	}
	if (hgt >= 21 + big) {
		s = pc(50) ? 2 : 1;
		cut = y1 + rr(8, hgt - 9 - s);
		blocks(lx, ly, y1, x1, cut - 1, x2, big); blocks(lx, ly, cut + s, x1, y2, x2, big);
		return;
	}
	lot(here(lx, ly, (y1 + y2) / 2, (x1 + x2) / 2), y1, x1, y2, x2);
}

/* A street cuts through houses: they get a new wall there */
static bool is_street[MAX_HGT][MAX_WID];
static void heal(void) {
	int y, x, dy, dx, i;
	bool edge;

	for (y = 2; y < MAX_HGT - 2; y++) for (x = 2; x < MAX_WID - 2; x++) {
		if (is_street[y][x]) { pg_info[y][x] &= ~(PG_IN | PG_LOOT); continue; }
		for (edge = FALSE, dy = -1; dy <= 1; dy++) for (dx = -1; dx <= 1; dx++) if (is_street[y + dy][x + dx]) edge = TRUE;
		if (edge && (pg_info[y][x] & PG_IN)) { G(y, x) = pc(8) ? FEAT_DOOR_HEAD : FEAT_SKYSCRAPER; pg_info[y][x] &= ~(PG_IN | PG_LOOT); }
	}
	/* Whoever stood there is gone */
	for (i = 0; i < pg_num_cast; i++) if (is_street[pg_cast[i].y][pg_cast[i].x] || blocked(G(pg_cast[i].y, pg_cast[i].x))) pg_cast[i--] = pg_cast[--pg_num_cast];
}

/* A canyon between the towers, with traffic in it and bridges across */
static void canyon(bool upright, int at, int half) {
	int y, x, i, k, w, n, len = upright ? MAX_HGT : MAX_WID;
	int next = upright ? rr(8, 14) : rr(16, 30);

	for (i = 2; i < len - 2; i++) {
		w = half + (int)(1.6 * sin(i * (upright ? .16 : .07) + at));
		if (upright) w *= 2;
		for (k = -w - 2; k <= w + 2; k++) {
			y = upright ? i : at + k; x = upright ? at + k : i;
			if (!IN(y, x) || y < 2 || x < 2 || y > MAX_HGT - 3 || x > MAX_WID - 3) continue;
			is_street[y][x] = TRUE;
			if (ABS(k) > w) { G(y, x) = ABS(k) == w + 2 ? FEAT_STREET : FEAT_TILE; continue; }
			if (ABS(k) == w) { G(y, x) = upright ? 127 : 126; continue; }
			n = upright ? k / 2 : k;
			G(y, x) = FEAT_CANYON;
			if (n % 2 && (i * 7 + n * 13 + rn(5)) % 5 < 3) G(y, x) = upright ? (n > 0 ? FEAT_TRAFFIC_V1 : FEAT_TRAFFIC_V2) : (n > 0 ? FEAT_TRAFFIC_H1 : FEAT_TRAFFIC_H2);
		}
	}
	/* Bridges, and platforms where taxis stop */
	for (i = next; i < len - 6; i += upright ? rr(12, 18) : rr(24, 42)) {
		w = (half + 2) * (upright ? 2 : 1);
		for (k = -w - 1; k <= w + 1; k++) for (n = 0; n < (upright ? 2 : 4); n++) {
			y = upright ? i + n : at + k; x = upright ? at + k : i + n;
			if (IN(y, x) && y > 1 && x > 1 && y < MAX_HGT - 2 && x < MAX_WID - 2) { G(y, x) = FEAT_GRATING; is_street[y][x] = TRUE; }
		}
	}
}

/* Curved buildings around a big round square */
static void radial(int lx, int ly) {
	int y, x, i, spokes = rr(4, 7), k;
	double d, a, u, r1 = rr(8, 10), r2 = r1 + rr(7, 9), off = rn(100) / 100.0;

	blocks(lx, ly, 3, 3, MAX_HGT - 4, MAX_WID - 4, 0);
	for (y = 2; y < MAX_HGT - 2; y++) for (x = 2; x < MAX_WID - 2; x++) {
		d = hypot((x - CX) / 2.0, y - CY); a = atan2(y - CY, (x - CX) / 2.0) / 6.28319 + 1 + off;
		u = a * spokes - floor(a * spokes); u = MIN(u, 1 - u) * d * 6.28319 / spokes; /* distance to the next spoke */
		if (d < r2 + 2.6) {
			pg_info[y][x] = 0; is_street[y][x] = TRUE;
			if (d < r1 || d > r2 || u < 1.3) { G(y, x) = d < r1 ? FEAT_TILE : FEAT_STREET; continue; }
			/* a ring of houses with rooms */
			if (d < r1 + .9 || d > r2 - .9 || u < 2.2) G(y, x) = d < r1 + .9 && ((x / 2 + y) % 3 == 0) ? FEAT_WINDOW : FEAT_SKYSCRAPER;
			else { G(y, x) = FEAT_CARPET; pg_info[y][x] |= PG_IN | PG_MON | PG_LOOT; }
		} else if (u < 1.2 && d < 60) { G(y, x) = FEAT_STREET; is_street[y][x] = TRUE; }
	}
	/* a door in each arc, towards the square */
	for (k = 0; k < spokes; k++) {
		a = (k + .5) / spokes - off;
		for (d = r1 - 1; d < r1 + 2.4; d += .4) { y = CY + (int)floor(d * sin(a * 6.28319) + .5); x = CX + (int)floor(2 * d * cos(a * 6.28319) + .5); if (IN(y, x) && G(y, x) != FEAT_TILE && G(y, x) != FEAT_CARPET) { G(y, x) = FEAT_DOOR_HEAD; if (IN(y, x + 1) && G(y, x + 1) != FEAT_CARPET) G(y, x + 1) = FEAT_DOOR_HEAD; } }
	}
	heal();
	/* The square itself */
	switch (rn(5)) {
	case 0: disc(CY, CX, 4, FEAT_DECO_WATER); ring(CY, CX, 4.1, 4.9, 126); disc(CY, CX, 1, FEAT_STATUE); break;
	case 1: b_market(CY - 5, CX - 13, CY + 5, CX + 13); break;
	case 2: b_portal(CY - 6, CX - 13, CY + 6, CX + 13); break;
	case 3: disc(CY, CX, 6, FEAT_GRASS); for (i = 0; i < 14; i++) put(CY + (int)(5 * sin(i * .449)), CX + (int)(10 * cos(i * .449)), FEAT_TREE); put(CY, CX, FEAT_STATUE); break;
	default: disc(CY, CX, 3, FEAT_STAGE); cast(CY, CX, CAST_MUSICIAN); cast(CY, CX - 3, CAST_MUSICIAN); cast(CY + 1, CX + 2, CAST_DANCER); crowd(CY - 6, CX - 12, CY + 6, CX + 12, 8, CAST_GUEST, FEAT_TILE);
	}
	crowd(CY - 7, CX - 14, CY + 7, CX + 14, 4, CAST_GUEST, FEAT_TILE);
}

/* One huge building over the whole sector: halls, courts, and streets inside */
static void megablock(int lx, int ly) {
	int w = some_wall(), x, y, i, cx, n = rr(2, 3), wid;
	int fl = bad_part() ? FEAT_FLOOR : FEAT_TILE;

	rect(4, 6, MAX_HGT - 5, MAX_WID - 7, fl);
	frame(4, 6, MAX_HGT - 5, MAX_WID - 7, w); frame(5, 7, MAX_HGT - 6, MAX_WID - 8, w);
	mark(5, 7, MAX_HGT - 6, MAX_WID - 8, PG_IN | PG_MON);
	/* gates */
	for (i = 0; i < 2; i++) {
		rect(i ? MAX_HGT - 6 : 4, CX - 3, i ? MAX_HGT - 5 : 5, CX + 3, fl);
		rect(CY - 1, i ? MAX_WID - 8 : 6, CY + 1, i ? MAX_WID - 7 : 7, fl);
	}
	/* courts in a row, with the lots of the inner city around them */
	wid = (MAX_WID - 20) / n;
	for (i = 0; i < n; i++) {
		cx = 10 + i * wid + wid / 2;
		blocks(lx, ly, 8, 10 + i * wid, CY - 9, 10 + (i + 1) * wid - 4, 4);
		blocks(lx, ly, CY + 9, 10 + i * wid, MAX_HGT - 9, 10 + (i + 1) * wid - 4, 4);
		if (pc(40)) b_plaza(CY - 6, cx - 14, CY + 6, cx + 14);
		else if (pc(50)) b_market(CY - 5, cx - 16, CY + 5, cx + 16);
		else if (bad_part()) b_canals(CY - 5, cx - 16, CY + 5, cx + 16);
		else b_garden(CY - 5, cx - 14, CY + 5, cx + 14);
	}
	for (x = 12; x < MAX_WID - 12; x += 9) for (y = CY - 8; y <= CY + 8; y += 16) if (G(y, x) == fl) put(y, x, pc(50) ? 125 : FEAT_BURNING_LAMP);
}

/* The oldest parts: houses that nobody has planned, and alleys between them */
static void alleys(int lx, int ly) {
	int tries, y, x, h, w, i, j, wall;
	bool free;

	/* Something bigger first, so that there is a reason to come here */
	for (i = 0; i < 3; i++) { x = 12 + i * 62 + rn(16); y = pc(50) ? rr(5, 14) : rr(34, 44); lot(here(lx, ly, y + 6, x + 16), y, x, y + rr(11, 15), x + rr(28, 38)); }
	for (tries = 0; tries < 1500; tries++) {
		h = rr(4, 7); w = rr(8, 17);
		y = rr(3, MAX_HGT - 5 - h); x = rr(3, MAX_WID - 5 - w);
		for (free = TRUE, i = y - 1; i <= y + h && free; i++) for (j = x - 2; j <= x + w + 1; j++) if (G(i, j) != street_of()) { free = FALSE; break; }
		if (!free) continue;
		wall = some_wall();
		hut(y, x, y + h - 1, x + w - 1, wall, pc(50) ? FEAT_FLOOR : FEAT_DIRT, pc(50) ? 2 : 8, pc(80) ? FEAT_DOOR_HEAD : FEAT_BROKEN);
		if (h > 5 && w > 11 && pc(50)) wall_v(x + w / 2, y, y + h - 1, wall, y + h / 2);
		if (pc(50)) put(y + 1, x + 1, FEAT_BED);
		if (pc(40)) put(y + h - 2, x + w - 2, FEAT_WOODEN_TABLE);
		mark(y + 1, x + 1, y + h - 2, x + w - 2, PG_IN | PG_MON | (pc(35) ? PG_LOOT : 0));
	}
}

/* Rows of houses, each row with streets at other places */
static void brickwork(int lx, int ly) {
	int y = 3, x, h, w;

	while (y < MAX_HGT - 9) {
		h = rr(9, 14);
		if (y + h > MAX_HGT - 13) h = MAX_HGT - 3 - y;
		for (x = 3 + rn(8); x < MAX_WID - 14; x += w + rr(3, 5)) {
			w = rr(16, 40);
			if (x + w > MAX_WID - 20) w = MAX_WID - 4 - x;
			lot(here(lx, ly, y + h / 2, x + w / 2), y, x, y + h - 1, x + w - 1);
		}
		y += h + rr(2, 3);
	}
}

/* A wide avenue from corner to corner */
static void diagonal(int lx, int ly) {
	int y, x, s = pc(50) ? 1 : -1, off = rr(-18, 18);
	double d;

	blocks(lx, ly, 3, 3, MAX_HGT - 4, MAX_WID - 4, 0);
	for (y = 2; y < MAX_HGT - 2; y++) for (x = 2; x < MAX_WID - 2; x++) {
		d = fabs((x - CX - off) / 2.0 - s * (y - CY) * 1.15);
		if (d > 4.4) continue;
		is_street[y][x] = TRUE;
		G(y, x) = d < .6 ? ((y % 2) ? FEAT_LANE : FEAT_STREET) : d > 3.4 && (x + y) % 11 == 0 ? (good_part() ? FEAT_TREE : FEAT_BURNING_LAMP) : FEAT_STREET;
	}
	heal();
}

/* Everything that stands and lies around in the streets */
static void furniture(char c) {
	int i, y, x, s = street_of(), n;

	strew_open(60, FEAT_BURNING_LAMP, FEAT_STREET);
	if (good_part()) { strew_open(26, FEAT_BENCH, FEAT_STREET); strew_open(16, FEAT_TREE, FEAT_STREET); }
	if (c == 'n' || c == 'p' || c == 't') strew_open(24, FEAT_HOLOAD, FEAT_STREET);
	if (c == 'n') strew_open(26, FEAT_NEON, FEAT_STREET);
	if (bad_part()) {
		strew_open(70, FEAT_RUBBLE, s); strew(1, 1, MAX_HGT - 2, MAX_WID - 2, 60, FEAT_PUDDLE, s);
		strew_open(26, FEAT_CRATE, s); strew(1, 1, MAX_HGT - 2, MAX_WID - 2, 12, FEAT_SMALL_CAMPFIRE, s); strew_open(14, FEAT_SCRAPHEAP, s);
	}
	strew(1, 1, MAX_HGT - 2, MAX_WID - 2, c == 'g' ? 10 : 50, FEAT_STEAM, s);
	/* parked speeders, stalls at the corners, buskers */
	for (i = 0; i < 400; i++) {
		y = rr(3, MAX_HGT - 5); x = rr(4, MAX_WID - 10);
		for (n = -1; n < 5; n++) if (G(y, x + n) != s || G(y + 1, x + n) != s) break;
		if (n < 5) continue;
		if (i % 5 < 3) { put(y, x, FEAT_SPEEDER); put(y, x + 1, FEAT_SPEEDER); i += 30; }
		else if (i % 5 == 3) { put(y, x + 1, FEAT_AWNING); put(y, x + 2, FEAT_AWNING); cast(y + 1, x + 1, CAST_VENDOR); i += 90; }
		else { cast(y, x + 1, CAST_MUSICIAN); cast(y + 1, x + 2, CAST_GUEST); i += 110; }
	}
}

static void gen_coruscant(int lx, int ly) {
	char c = land(WORLD_CORUSCANT, lx, ly);
	int x, y, k = rn(100), i, s;
	/* percentages: blocks, radial, canyon, megablock, alleys, brickwork, diagonal */
	static const byte plan[7][7] = {
		{24, 14, 18, 10,  6, 16, 12},	/* homes */
		{18, 20, 26,  8,  0, 10, 18},	/* towers */
		{26,  4, 18, 18, 10, 18,  6},	/* industry */
		{ 8,  4, 16, 14, 42, 12,  4},	/* slums */
		{22, 26, 14,  4,  0, 18, 16},	/* green */
		{30,  8, 26,  8,  4, 18,  6},	/* pads */
		{16, 16, 20, 14, 14, 10, 10},	/* night */
	};
	const char *order = "htisgpn", *t = strchr(order, c);
	const byte *p = plan[t ? t - order : 0];

	district = c;
	memset(built, 0, sizeof(built));
	memset(is_street, 0, sizeof(is_street));
	s = street_of();
	rect(1, 1, MAX_HGT - 2, MAX_WID - 2, s);
	for (i = 0; i < 6 && k >= p[i]; i++) k -= p[i];

	switch (i) {
	case 1: radial(lx, ly); break;
	case 2:
		blocks(lx, ly, 3, 3, MAX_HGT - 4, MAX_WID - 4, 0);
		if (pc(65)) canyon(FALSE, rr(22, 44), rr(4, 6)); else canyon(TRUE, rr(60, 138), rr(4, 6));
		heal();
		break;
	case 3: megablock(lx, ly); break;
	case 4: alleys(lx, ly); break;
	case 5: brickwork(lx, ly); break;
	case 6: diagonal(lx, ly); break;
	default: blocks(lx, ly, 3, 3, MAX_HGT - 4, MAX_WID - 4, pc(50) ? 0 : 5);
	}
	/* The streets along the border are the same everywhere, so that one can always go on */
	for (x = 1; x < MAX_WID - 1; x++) { G(1, x) = G(2, x) = G(MAX_HGT - 2, x) = s; if (blocked(G(MAX_HGT - 3, x)) && x % 9 == 0) G(MAX_HGT - 3, x) = s; }
	for (y = 1; y < MAX_HGT - 1; y++) { G(y, 1) = G(y, 2) = G(y, MAX_WID - 2) = G(y, MAX_WID - 3) = s; }
	furniture(c);
}

/* ------------------------------- The entrances ------------------------------- */

/* What stands around the way into a dungeon. The stairs are at ey,ex, the way out leads south. */
static void entrance(int style, int ey, int ex) {
	int i, x, y;

	switch (style) {
	case ENT_CAVE: /* a hole in the rocks */
		for (y = ey - 5; y <= ey + 1; y++) for (x = ex - 11; x <= ex + 11; x++)
			if (hypot((x - ex) / 2.0, y - ey - 1) < 5.5 + rn(2)) put(y, x, FEAT_MOUNTAIN);
		rect(ey, ex - 1, ey + 2, ex + 1, FEAT_DIRT);
		break;
	case ENT_BUNKER:
		rect(ey - 5, ex - 14, ey + 5, ex + 14, FEAT_DIRT);
		rect(ey - 3, ex - 9, ey + 1, ex + 9, FEAT_PERM_EXTRA);
		rect(ey, ex - 3, ey, ex + 3, FEAT_TILE); put(ey + 1, ex, FEAT_DOOR_HEAD);
		put(ey + 2, ex - 4, FEAT_BURNING_LAMP); put(ey + 2, ex + 4, FEAT_BURNING_LAMP);
		strew(ey - 5, ex - 14, ey + 5, ex + 14, 9, FEAT_CRATE, FEAT_DIRT);
		rect(ey + 2, ex - 1, ey + 5, ex + 1, FEAT_DIRT);
		break;
	case ENT_YARD: /* a fence with walkers behind it */
		rect(ey - 7, ex - 24, ey + 7, ex + 24, FEAT_DIRT);
		frame(ey - 7, ex - 24, ey + 7, ex + 24, FEAT_BARS_N);
		for (i = -18; i <= 18; i += 9) { rect(ey - 5, ex + i - 1, ey - 4, ex + i + 1, FEAT_SHIP); put(ey - 3, ex + i - 1, FEAT_SHIP); put(ey - 3, ex + i + 1, FEAT_SHIP); }
		rect(ey + 7, ex - 2, ey + 7, ex + 2, FEAT_DIRT);
		strew(ey - 1, ex - 23, ey + 6, ex + 23, 16, FEAT_CRATE, FEAT_DIRT);
		break;
	case ENT_TREE: /* a door in the biggest tree of all */
		disc(ey - 4, ex, 9, FEAT_TRUNK);
		for (i = 0; i < 7; i++) line(ey - 4 + (int)(9 * sin(i * .9)), ex + (int)(18 * cos(i * .9)), ey - 4 + (int)(12 * sin(i * .9)), ex + (int)(24 * cos(i * .9)), 1, FEAT_ROOT);
		disc(ey, ex, 1.6, FEAT_WALKWAY); rect(ey, ex - 1, ey + 9, ex + 1, FEAT_WALKWAY);
		break;
	case ENT_LODGE:
		rect(ey - 6, ex - 16, ey + 6, ex + 16, FEAT_DIRT);
		for (x = ex - 16; x <= ex + 16; x += 2) { put(ey - 6, x, FEAT_ROOT); put(ey + 6, x, FEAT_ROOT); }
		rect(ey - 4, ex - 9, ey + 1, ex + 9, FEAT_LOGS);
		rect(ey - 1, ex - 5, ey, ex + 5, FEAT_WALKWAY); put(ey + 1, ex, FEAT_DOOR_HEAD); rect(ey + 2, ex - 1, ey + 6, ex + 1, FEAT_DIRT);
		put(ey + 3, ex - 6, FEAT_STATUE); put(ey + 3, ex + 6, FEAT_STATUE);
		break;
	case ENT_TOWERS: /* a black fortress */
		rect(ey - 9, ex - 20, ey + 8, ex + 20, FEAT_VOLCANIC);
		for (i = -1; i <= 1; i += 2) for (y = ey - 9; y <= ey + 1; y++) { x = 2 + (y - ey + 9) / 3; rect(y, ex + i * 8 - x, y, ex + i * 8 + x, FEAT_SPIRE); }
		rect(ey - 3, ex - 12, ey + 1, ex + 12, FEAT_PERM_EXTRA);
		rect(ey - 1, ex - 2, ey + 1, ex + 2, FEAT_CARPET); rect(ey + 2, ex - 1, ey + 8, ex + 1, FEAT_CARPET);
		put(ey + 3, ex - 5, FEAT_BURNING_LAMP); put(ey + 3, ex + 5, FEAT_BURNING_LAMP);
		break;
	case ENT_HALL: /* a big building with steps */
		rect(ey - 9, ex - 22, ey + 5, ex + 22, FEAT_TILE);
		rect(ey - 8, ex - 18, ey + 1, ex + 18, FEAT_PERM_EXTRA);
		for (x = ex - 16; x <= ex + 16; x += 4) put(ey + 1, x, FEAT_WINDOW);
		rect(ey - 1, ex - 6, ey, ex + 6, FEAT_CARPET); put(ey + 1, ex, FEAT_DOOR_HEAD); put(ey + 1, ex + 1, FEAT_DOOR_HEAD);
		for (x = ex - 12; x <= ex + 12; x += 6) if (x != ex) put(ey + 3, x, FEAT_STATUE);
		break;
	case ENT_SHAFT: /* a hole in the ground */
		disc(ey, ex, 6, FEAT_DIRT); ring(ey, ex, 3, 3.9, FEAT_CORDON_N);
		rect(ey, ex - 1, ey + 5, ex + 1, FEAT_DIRT);
		strew(ey - 5, ex - 11, ey + 5, ex + 11, 14, FEAT_RUBBLE, FEAT_DIRT);
		break;
	case ENT_PALACE: /* the Imperial Palace */
		rect(ey - 20, ex - 46, ey + 9, ex + 46, FEAT_TILE);
		for (i = 0; i < 8; i++) rect(ey - 18 + i * 2, ex - 6 - i * 5, ey + 1, ex + 6 + i * 5, i % 2 ? FEAT_PERM_EXTRA : FEAT_SKYSCRAPER);
		for (i = -2; i <= 2; i++) { rect(ey - 19 + ABS(i) * 4, ex + i * 14 - 1, ey - 8, ex + i * 14 + 1, FEAT_SKYSCRAPER); }
		rect(ey - 2, ex - 4, ey + 1, ex + 4, FEAT_CARPET); rect(ey + 2, ex - 2, ey + 9, ex + 2, FEAT_CARPET);
		for (i = 2; i < 9; i += 2) { put(ey + i, ex - 6, FEAT_STATUE); put(ey + i, ex + 6, FEAT_STATUE); }
		for (x = ex - 38; x <= ex + 38; x += 6) if (ABS(x - ex) > 8) put(ey + 4, x, FEAT_TREE);
		break;
	case ENT_RUIN: /* white walls, most of them fallen */
		for (y = ey - 11; y <= ey + 8; y++) for (x = ex - 34; x <= ex + 34; x++) put(y, x, pc(70) ? FEAT_ROCKY : pc(60) ? FEAT_GRASS : FEAT_RUBBLE);
		for (i = -30; i <= 30; i += 4) { if (pc(70)) put(ey - 10, ex + i, 125); if (pc(70)) put(ey + 5, ex + i, 125); }
		for (i = -1; i <= 1; i++) for (y = ey - 9; y <= ey - 4; y++) if (pc(75)) { put(y, ex + i * 22 - 2, 125); put(y, ex + i * 22 + 2, 125); }
		rect(ey - 1, ex - 3, ey + 9, ex + 3, FEAT_TILE);
		for (y = ey - 1; y <= ey + 1; y++) { put(y, ex - 4, 125); put(y, ex + 4, 125); }
		put(ey + 7, ex - 6, FEAT_STATUE);
		break;
	}
	put(ey, ex, FEAT_MORE);
	mark(ey - 3, ex - 3, ey + 3, ex + 3, PG_KEEP);
}


/* --------------------------------- The towns --------------------------------- */

/* Ways out of town in all four directions */
static void town_ways(int w, int lx, int ly, int floor, int cross, int width) {
	path_floor = floor; path_cross = cross;
	trails(w, lx, ly, width);
}

/* Endor: tents and a landed ship on a big clearing */
static void town_rebel_camp(int lx, int ly) {
	int i;

	gen_endor(lx, ly);
	memset(pg_info, 0, sizeof(pg_info));
	disc(CY, CX, 24, FEAT_GRASS);
	strew(10, 50, 56, 148, 60, FEAT_DIRT, FEAT_GRASS);
	/* The transport */
	disc(16, 66, 8, FEAT_DIRT);
	for (i = -14; i <= 14; i++) line(16 - (14 - ABS(i)) / 4, 66 + i, 16 + (14 - ABS(i)) / 4, 66 + i, 1, FEAT_SHIP);
	shop(21, 73, 24, 79, FEAT_PERM_EXTRA, 192, STORE_SPACEPORT, 6);
	/* Tents around the campfire */
	disc(CY, CX, 5, FEAT_DIRT); put(CY, CX, FEAT_CAMPFIRE);
	shop(16, 92, 20, 104, FEAT_PERM_EXTRA, 191, STORE_REBEL_ARMORY, 2);
	shop(24, 118, 28, 128, FEAT_PERM_EXTRA, 191, STORE_REBEL_MEDIC, 4);
	shop(38, 118, 42, 128, FEAT_PERM_EXTRA, 191, STORE_TEMPLE, 4);
	shop(46, 92, 50, 104, FEAT_PERM_EXTRA, 191, STORE_HUNT_BOARD, 8);
	shop(38, 70, 42, 80, FEAT_PERM_EXTRA, 191, STORE_GENERAL, 6);
	/* Sandbags, crates and a dish */
	for (i = 0; i < 26; i++) if (i % 5) put(CY + (int)(21 * sin(i * .2417)), CX + (int)(42 * cos(i * .2417)), FEAT_RUBBLE);
	strew(12, 60, 54, 138, 26, FEAT_CRATE, FEAT_GRASS);
	disc(50, 130, 3, FEAT_TILE); ring(50, 130, 2.2, 3, FEAT_MACHINE);
	for (i = 0; i < 8; i++) strew(12, 60, 54, 138, 1, FEAT_BURNING_LAMP, FEAT_GRASS);
	town_ways(WORLD_ENDOR, lx, ly, FEAT_DIRT, FEAT_WALKWAY, 1);
}

/* A round platform in the trees with a hut on it */
static void platform(int y, int x, double r, int store) {
	disc(y, x, r, FEAT_WALKWAY);
	if (store >= 0) shop(y - 2, x - 5, y, x + 5, FEAT_TRUNK, 191, store, 2);
}

/* Endor: a village high up in the trees */
static void town_bright_tree(int lx, int ly) {
	int y, x, i;
	static const int px[8] = {99, 60, 138, 52, 146, 74, 124, 99}, py[8] = {33, 20, 20, 40, 40, 54, 54, 12};
	static const int st[8] = {-1, STORE_EWOK_TRAPPER, STORE_HIDE_TAILOR, STORE_KITCHEN, STORE_GENERAL, STORE_TEMPLE, -1, -1};

	for (y = 1; y < MAX_HGT - 1; y++) for (x = 1; x < MAX_WID - 1; x++) G(y, x) = pc(70) ? FEAT_TREE : FEAT_IVY;
	for (y = 1; y < MAX_HGT - 1; y++) for (x = 1; x < MAX_WID - 1; x++) if (G(y, x) == FEAT_IVY) G(y, x) = FEAT_TREE;
	/* Bridges first, then what they lead to */
	for (i = 1; i < 8; i++) line(py[i], px[i], CY, CX, 2, FEAT_WALKWAY);
	line(20, 60, 12, 99, 1, FEAT_WALKWAY); line(20, 138, 12, 99, 1, FEAT_WALKWAY); line(40, 52, 54, 74, 1, FEAT_WALKWAY); line(40, 146, 54, 124, 1, FEAT_WALKWAY);
	for (i = 1; i < 8; i++) platform(py[i], px[i], st[i] >= 0 ? 5 : 4, st[i]);
	disc(CY, CX, 8, FEAT_WALKWAY); disc(CY, CX, 2, FEAT_TRUNK);
	put(CY, CX + 9, FEAT_CAMPFIRE); put(CY, CX - 9, FEAT_CAMPFIRE);
	hut(52, 118, 55, 130, FEAT_TRUNK, FEAT_WALKWAY, 8, FEAT_WALKWAY); hut(9, 94, 12, 104, FEAT_TRUNK, FEAT_WALKWAY, 2, FEAT_WALKWAY);
	for (i = 0; i < 40; i++) strew(4, 20, 60, 180, 1, FEAT_TRUNK, FEAT_TREE);
	town_ways(WORLD_ENDOR, lx, ly, FEAT_WALKWAY, FEAT_WALKWAY, 1);
}

/* Kashyyyk: the great tree at the lagoon, with decks over the water */
static void town_kachirho(int lx, int ly) {
	int y, x, i;
	double d;

	gen_kashyyyk(lx, ly);
	memset(pg_info, 0, sizeof(pg_info));
	for (y = 1; y < MAX_HGT - 1; y++) for (x = 1; x < MAX_WID - 1; x++) {
		d = hypot((x - CX) / 2.6, y - 46) + 2 * sin(x * .11) + 1.5 * sin(x * .05 + 2);
		if (d < 27) G(y, x) = d < 19 ? FEAT_DEEP_WATER : d < 22 ? FEAT_SHAL_WATER : pc(4) ? FEAT_FERN : FEAT_SAND;
	}
	/* The tree */
	disc(24, CX, 13, FEAT_TRUNK);
	for (i = 0; i < 9; i++) line(24 + (int)(12 * sin(i * .7)), CX + (int)(24 * cos(i * .7)), 24 + (int)(16 * sin(i * .7)), CX + (int)(32 * cos(i * .7)), 1, FEAT_ROOT);
	/* Decks around it */
	for (y = 1; y < MAX_HGT - 1; y++) for (x = 1; x < MAX_WID - 1; x++) {
		d = hypot((x - CX) / 2.0, y - 24);
		if (d > 9.2 && d < 12.5 && y > 23) G(y, x) = FEAT_WALKWAY;
	}
	line(35, CX - 1, 60, CX - 1, 3, FEAT_WALKWAY);
	line(44, 40, 44, 160, 3, FEAT_WALKWAY);
	shop(38, 76, 42, 86, FEAT_TRUNK, 191, STORE_BOWCASTER, 2);
	shop(38, 112, 42, 122, FEAT_TRUNK, 191, STORE_WOOD_ARMOR, 2);
	shop(48, 76, 52, 86, FEAT_TRUNK, 191, STORE_BEAST_TAMER, 8);
	shop(48, 112, 52, 122, FEAT_TRUNK, 191, STORE_TREETOP_MARKET, 8);
	shop(38, 54, 42, 64, FEAT_TRUNK, 191, STORE_WAR_ROOM, 2);
	shop(38, 134, 42, 144, FEAT_TRUNK, 191, STORE_TEMPLE, 2);
	rect(43, 56, 43, 62, FEAT_WALKWAY); rect(43, 78, 43, 84, FEAT_WALKWAY); rect(43, 114, 43, 120, FEAT_WALKWAY); rect(43, 136, 43, 142, FEAT_WALKWAY);
	rect(47, 78, 47, 84, FEAT_WALKWAY); rect(47, 114, 47, 120, FEAT_WALKWAY);
	/* Where the ships come down */
	disc(56, CX, 5, FEAT_LAUNCHPAD); ring(56, CX, 4.4, 5, FEAT_LANE);
	shop(55, 114, 58, 122, FEAT_TRUNK, 191, STORE_SPACEPORT, 4); rect(56, 109, 57, 113, FEAT_WALKWAY);
	for (i = 46; i < 160; i += 12) put(43, i, FEAT_BURNING_LAMP);
	/* Ways to the shore */
	path_floor = FEAT_WALKWAY; path_cross = FEAT_WALKWAY;
	trail(45, 41, 44, 14, 1); trail(45, 159, 44, 184, 1);
	path_floor = FEAT_GRASS;
	trail(44, 14, gate(WORLD_KASHYYYK, lx, ly, 4), 1, 1); trail(44, 184, gate(WORLD_KASHYYYK, lx, ly, 6), MAX_WID - 2, 1);
	trail(44, 14, 6, 40, 1); trail(6, 40, 1, gate(WORLD_KASHYYYK, lx, ly, 8), 1); trail(60, CX, MAX_HGT - 2, gate(WORLD_KASHYYYK, lx, ly, 2), 1);
}

/* Kashyyyk: a palisade with cages and trophies */
static void town_trandoshan(int lx, int ly) {
	int x, y, i;

	gen_kashyyyk(lx, ly);
	memset(pg_info, 0, sizeof(pg_info));
	rect(12, 56, 54, 142, FEAT_DIRT);
	frame(12, 56, 54, 142, FEAT_ROOT);
	for (x = 60; x < 142; x += 8) { put(11, x, FEAT_ROOT); put(55, x, FEAT_ROOT); }
	rect(12, 97, 12, 101, FEAT_DIRT); rect(54, 97, 54, 101, FEAT_DIRT); rect(31, 56, 35, 56, FEAT_DIRT); rect(31, 142, 35, 142, FEAT_DIRT);
	rect(8, 97, 11, 101, FEAT_DIRT); rect(55, 97, 58, 101, FEAT_DIRT);
	shop(16, 62, 21, 76, FEAT_LOGS, 193, STORE_TROPHY, 2);
	shop(16, 118, 21, 134, FEAT_LOGS, 193, STORE_GENERAL, 2);
	shop(44, 118, 49, 134, FEAT_LOGS, 193, STORE_TEMPLE, 8);
	/* Cages */
	for (i = 0; i < 4; i++) { frame(42, 62 + i * 9, 48, 68 + i * 9, FEAT_BARS_V); if (pc(60)) put(45, 65 + i * 9, FEAT_STATUE); }
	/* The fire in the middle, with skulls around */
	disc(CY, CX, 4, FEAT_ASH); put(CY, CX, FEAT_CAMPFIRE);
	for (i = 0; i < 8; i++) put(CY + (int)(5.4 * sin(i * .7854 + .4)), CX + (int)(11 * cos(i * .7854 + .4)), FEAT_STATUE);
	disc(18, CX, 4, FEAT_LAUNCHPAD); for (i = -6; i <= 6; i++) line(18 - (6 - ABS(i)) / 3, CX + i, 18 + (6 - ABS(i)) / 3, CX + i, 1, FEAT_SHIP);
	for (y = 14; y < 54; y += 12) { put(y, 58, FEAT_BURNING_LAMP); put(y, 140, FEAT_BURNING_LAMP); }
	path_floor = FEAT_GRASS; path_cross = FEAT_WALKWAY;
	trail(8, 99, 1, gate(WORLD_KASHYYYK, lx, ly, 8), 1); trail(58, 99, MAX_HGT - 2, gate(WORLD_KASHYYYK, lx, ly, 2), 1);
	trail(33, 54, gate(WORLD_KASHYYYK, lx, ly, 4), 1, 1); trail(33, 144, gate(WORLD_KASHYYYK, lx, ly, 6), MAX_WID - 2, 1);
}

/* Mustafar: a village on islands of rock */
static void town_fralideja(int lx, int ly) {
	int y, x, i;
	static const int px[6] = {99, 54, 144, 54, 144, 99}, py[6] = {33, 18, 18, 48, 48, 54};
	static const int st[6] = {-1, STORE_FIREPROOF, STORE_LAVA_FLEAS, STORE_GENERAL, STORE_TEMPLE, -1};

	for (y = 1; y < MAX_HGT - 1; y++) for (x = 1; x < MAX_WID - 1; x++) {
		double v = fbm(340, x / 2.0, y, 9);

		G(y, x) = v > .56 ? FEAT_VOLCANIC : v > .52 ? FEAT_CRUST : v > .48 ? FEAT_SHAL_LAVA : FEAT_DEEP_LAVA;
	}
	rect(1, 1, 3, MAX_WID - 2, FEAT_VOLCANIC); rect(MAX_HGT - 4, 1, MAX_HGT - 2, MAX_WID - 2, FEAT_VOLCANIC);
	rect(1, 1, MAX_HGT - 2, 5, FEAT_VOLCANIC); rect(1, MAX_WID - 6, MAX_HGT - 2, MAX_WID - 2, FEAT_VOLCANIC);
	for (i = 1; i < 6; i++) line(py[i], px[i], CY, CX, 3, FEAT_CRUST);
	for (i = 0; i < 6; i++) { disc(py[i], px[i], i ? 8 : 10, FEAT_VOLCANIC); ring(py[i], px[i], i ? 7.4 : 9.4, i ? 8 : 10, FEAT_CRUST); }
	for (i = 1; i < 5; i++) shop(py[i] - 4, px[i] - 7, py[i], px[i] + 7, FEAT_SPIRE, 192, st[i], 2);
	disc(CY, CX, 3, FEAT_CRUST); put(CY, CX, FEAT_GREAT_FIRE);
	for (i = 0; i < 6; i++) put(CY + (int)(6 * sin(i * 1.05)), CX + (int)(12 * cos(i * 1.05)), FEAT_SPIRE);
	hut(50, 90, 54, 98, FEAT_SPIRE, FEAT_VOLCANIC, 2, FEAT_VOLCANIC); hut(50, 102, 54, 110, FEAT_SPIRE, FEAT_VOLCANIC, 2, FEAT_VOLCANIC);
	town_ways(WORLD_MUSTAFAR, lx, ly, FEAT_VOLCANIC, FEAT_CRUST, 2);
}

/* Mustafar: platforms of steel over the lava */
static void town_mensix(int lx, int ly) {
	int i, x;

	gen_mustafar(lx, ly);
	memset(pg_info, 0, sizeof(pg_info));
	disc(CY, CX, 27, FEAT_DEEP_LAVA);
	/* Three decks and the bridges between them */
	rect(10, 62, 22, 136, FEAT_TILE); rect(28, 48, 40, 150, FEAT_TILE); rect(46, 62, 57, 136, FEAT_TILE);
	rect(22, 78, 28, 82, FEAT_WALKWAY); rect(22, 116, 28, 120, FEAT_WALKWAY); rect(40, 78, 46, 82, FEAT_WALKWAY); rect(40, 116, 46, 120, FEAT_WALKWAY);
	for (x = 62; x <= 136; x += 2) { if (!(x >= 78 && x <= 82) && !(x >= 116 && x <= 120)) { put(22, x, FEAT_CORDON_H); put(46, x, FEAT_CORDON_H); } }
	shop(11, 88, 16, 110, FEAT_PERM_EXTRA, 192, STORE_ORE_EXCHANGE, 2);
	shop(29, 60, 33, 74, FEAT_PERM_EXTRA, 192, STORE_BLACK_SUN, 2);
	shop(29, 124, 33, 138, FEAT_PERM_EXTRA, 192, STORE_TEMPLE, 2);
	shop(51, 66, 56, 80, FEAT_PERM_EXTRA, 192, STORE_GENERAL, 8);
	disc(52, 104, 5, FEAT_LAUNCHPAD); ring(52, 104, 4.4, 5, FEAT_LANE);
	for (i = -7; i <= 7; i++) line(52 - (7 - ABS(i)) / 4, 104 + i, 52 + (7 - ABS(i)) / 4, 104 + i, 1, FEAT_SHIP);
	shop(51, 120, 56, 132, FEAT_PERM_EXTRA, 192, STORE_SPACEPORT, 8);
	for (i = 0; i < 5; i++) { rect(36, 60 + i * 18, 37, 66 + i * 18, FEAT_MACHINE); put(12, 66 + i * 4, FEAT_MACHINE); put(12, 116 + i * 4, FEAT_MACHINE); }
	for (x = 52; x < 150; x += 16) put(35, x, FEAT_BURNING_LAMP);
	path_floor = FEAT_VOLCANIC; path_cross = FEAT_WALKWAY;
	trail(34, 48, 34, 24, 2); trail(34, 150, 34, 174, 2); trail(10, 99, 4, 99, 2); trail(57, 99, 61, 99, 2);
	trail(4, 99, 1, gate(WORLD_MUSTAFAR, lx, ly, 8), 2); trail(61, 99, MAX_HGT - 2, gate(WORLD_MUSTAFAR, lx, ly, 2), 2);
	trail(34, 24, gate(WORLD_MUSTAFAR, lx, ly, 4), 1, 2); trail(34, 174, gate(WORLD_MUSTAFAR, lx, ly, 6), MAX_WID - 2, 2);
}

/* Coruscant: the districts. Streets as everywhere, but each has a face of its own. */
#define CSHOP(Y1,X1,Y2,X2,S,D) shop(Y1, X1, Y2, X2, FEAT_SKYSCRAPER, 192, S, D)

static void town_spaceport(void) {
	int i, k;

	streets(FEAT_STREET);
	for (i = 0; i < 6; i++) pad(i < 3 ? 3 : 47, 6 + i % 3 * 66 + (i % 3 == 2 ? 4 : 0), i < 3 ? 19 : 62, 6 + i % 3 * 66 + 42);
	memset(pg_info, 0, sizeof(pg_info));
	/* The terminal */
	rect(23, 8, 29, 92, FEAT_TILE); rect(23, 106, 29, 190, FEAT_TILE); rect(36, 8, 43, 92, FEAT_TILE); rect(36, 106, 43, 190, FEAT_TILE);
	CSHOP(24, 74, 28, 90, STORE_SPACEPORT, 2); CSHOP(24, 108, 28, 124, STORE_CUSTOMS, 2);
	CSHOP(37, 74, 42, 90, STORE_TAXI, 8); CSHOP(37, 108, 42, 124, STORE_TRAVEL, 8);
	CSHOP(24, 30, 28, 46, STORE_TEMPLE, 2);
	for (k = 14; k < 190; k += 12) if (k < 70 || k > 128) { put(29, k, FEAT_BURNING_LAMP); put(36, k, k % 24 < 12 ? FEAT_BURNING_LAMP : FEAT_CRATE); }
	/* People */
	crowd(3, 6, 19, 190, 8, CAST_WORKER, FEAT_TILE); crowd(47, 6, 62, 190, 6, CAST_PILOT, FEAT_TILE);
	for (i = 0; i < 4; i++) { int x = 50 + i * 28 + (i > 1) * 14; put(33, x, FEAT_AWNING); put(33, x + 2, FEAT_AWNING); cast(33, x + 1, CAST_VENDOR); }
	cast(30, 80, CAST_POLICE); cast(30, 116, CAST_POLICE);
}

static void town_coco(void) {
	int i;

	streets(FEAT_STREET);
	/* Small old houses, close together */
	for (i = 0; i < 6; i++) { apartments(3, 5 + i * 32 + (i > 2 ? 4 : 0), 14, 30 + i * 32, FEAT_WALL_EXTRA, FEAT_FLOOR); apartments(53, 5 + i * 32 + (i > 2 ? 4 : 0), 63, 30 + i * 32, FEAT_WALL_EXTRA, FEAT_FLOOR); }
	CSHOP(20, 74, 29, 92, STORE_DEX, 2); CSHOP(20, 108, 29, 124, STORE_PAWN, 2); CSHOP(37, 74, 46, 92, STORE_DROID_PARTS, 8);
	CSHOP(37, 108, 46, 124, STORE_GENERAL, 8); CSHOP(37, 140, 46, 156, STORE_TAXI, 8); CSHOP(20, 140, 29, 156, STORE_TEMPLE, 2);
	/* Market stalls */
	for (i = 0; i < 10; i++) { int x = 8 + i * 6; put(22, x, FEAT_WOODEN_TABLE); put(22, x + 1, FEAT_WOODEN_TABLE); put(26, x + 2, FEAT_WOODEN_TABLE); put(41, x, FEAT_WOODEN_TABLE); put(41, x + 1, FEAT_WOODEN_TABLE); }
	park(20, 164, 46, 192);
	strew(18, 5, 48, 66, 14, FEAT_CRATE, FEAT_STREET);
	for (i = 0; i < 12; i++) put(i % 2 ? 31 : 35, 8 + i * 16, FEAT_BURNING_LAMP);
	/* People */
	for (i = 0; i < 10; i += 2) { cast(22, 10 + i * 6, CAST_VENDOR); if (i % 4) cast(41, 10 + i * 6, CAST_VENDOR); cast(25, 12 + i * 6, CAST_GUEST); }
	cast(36, 40, CAST_MUSICIAN); cast(36, 43, CAST_MUSICIAN); crowd(30, 70, 36, 130, 4, CAST_GUEST, FEAT_STREET);
}

static void town_uscru(void) {
	int i;

	streets(FEAT_STREET);
	club(3, 6, 28, 60); club(38, 6, 63, 60); club(3, 140, 28, 192); club(40, 140, 63, 192);
	memset(pg_info, 0, sizeof(pg_info));
	rect(2, 66, 63, 134, FEAT_TILE);
	for (i = 0; i < 9; i++) { put(3, 68 + i * 8, FEAT_NEON); put(62, 68 + i * 8, FEAT_NEON); }
	streets(FEAT_STREET); /* the avenues again */
	club(3, 6, 28, 60); club(38, 6, 63, 60); club(3, 140, 28, 192); club(40, 140, 63, 192);
	shop(4, 68, 14, 90, FEAT_NEON, 192, STORE_OUTLANDER, 2); shop(4, 108, 14, 130, FEAT_NEON, 192, STORE_SABACC, 2);
	shop(50, 68, 60, 90, FEAT_NEON, 192, STORE_79S, 8); CSHOP(50, 108, 60, 130, STORE_TAXI, 8);
	CSHOP(20, 68, 27, 82, STORE_DAWN, 2); CSHOP(20, 116, 27, 130, STORE_TEMPLE, 2);
	disc(CY, CX, 6, FEAT_TILE); ring(CY, CX, 4, 4.9, FEAT_NEONFLOOR); disc(CY, CX, 2.2, FEAT_DECO_WATER);
	for (i = 0; i < 12; i++) put(i % 2 ? 30 : 36, 66 + i * 6, FEAT_NEON);
	memset(pg_info, 0, sizeof(pg_info));
	for (i = 0; i < 6; i++) cast(CY + (int)(5 * sin(i * 1.05)), CX + (int)(10 * cos(i * 1.05)), i % 3 ? CAST_DANCER : CAST_MUSICIAN);
	cast(16, 78, CAST_GUEST); cast(16, 118, CAST_GUEST); cast(48, 78, CAST_GUEST); cast(28, 90, CAST_VENDOR); cast(39, 106, CAST_VENDOR);
	crowd(7, 26, 25, 40, 5, CAST_DANCER, FEAT_NEONFLOOR); crowd(42, 26, 60, 40, 5, CAST_DANCER, FEAT_NEONFLOOR);
}

static void town_senate(void) {
	int i;

	streets(FEAT_STREET);
	rect(2, 4, 63, 194, FEAT_TILE);
	/* The rotunda */
	disc(17, CX, 15.5, FEAT_SKYSCRAPER); disc(17, CX, 13, 194); disc(17, CX, 9, 191); disc(17, CX, 4, 194);
	/* The avenue with its statues */
	rect(33, 90, 63, 108, FEAT_CARPET);
	for (i = 36; i < 63; i += 5) { put(i, 86, FEAT_STATUE); put(i, 112, FEAT_STATUE); }
	CSHOP(38, 44, 46, 68, STORE_TAILOR, 6); CSHOP(52, 44, 60, 68, STORE_JEWELER, 6);
	CSHOP(38, 130, 46, 154, STORE_BANK, 4); CSHOP(52, 130, 60, 154, STORE_TAXI, 4);
	CSHOP(20, 40, 28, 56, STORE_TEMPLE, 2);
	glass_tower(4, 8, 20, 34); glass_tower(4, 164, 20, 190); glass_tower(42, 8, 60, 34); glass_tower(42, 164, 60, 190);
	for (i = 74; i <= 124; i += 10) if (ABS(i - CX) > 11) { put(36, i, FEAT_TREE); put(48, i, FEAT_TREE); put(60, i, FEAT_TREE); }
	memset(pg_info, 0, sizeof(pg_info));
	for (i = 0; i < 4; i++) { cast(40 + i * 6, 89, CAST_POLICE); }
	crowd(34, 90, 62, 108, 7, CAST_RICH, FEAT_CARPET);
}

static void town_financial(void) {
	int i, k;

	streets(FEAT_STREET);
	for (i = 0; i < 5; i++) for (k = 0; k < 2; k++) {
		int x = 6 + i * 39, y = k ? 40 : 4;

		if (i == 2) x += 4;
		if (i == 1 || i == 3) continue;
		glass_tower(y, x, y + 21, x + 26);
	}
	rect(4, 38, 26, 72, FEAT_TILE); rect(4, 122, 26, 156, FEAT_TILE); rect(40, 38, 62, 72, FEAT_TILE); rect(40, 122, 62, 156, FEAT_TILE);
	shop(8, 44, 20, 66, FEAT_GLASS_WALL, 192, STORE_GUN_BOUTIQUE, 2); shop(8, 128, 20, 150, FEAT_GLASS_WALL, 192, STORE_RARE_GEAR, 2);
	shop(46, 44, 58, 66, FEAT_GLASS_WALL, 192, STORE_TAXI, 8); shop(46, 128, 58, 150, FEAT_GLASS_WALL, 192, STORE_TEMPLE, 8);
	for (i = 40; i < 72; i += 6) { put(24, i, FEAT_TREE); put(42, i, FEAT_TREE); put(24, i + 84, FEAT_TREE); put(42, i + 84, FEAT_TREE); }
	for (i = 1; i < MAX_WID - 1; i++) { put(CY, i, FEAT_STREET); }
	memset(pg_info, 0, sizeof(pg_info));
	crowd(28, 4, 38, 194, 8, CAST_RICH, FEAT_STREET); cast(22, 55, CAST_POLICE); cast(22, 139, CAST_POLICE); cast(37, 100, CAST_VENDOR);
}

static void town_works(void) {
	int i;

	streets(FEAT_STREET);
	factory(3, 5, 27, 64); factory(39, 5, 62, 64); factory(3, 142, 27, 192); factory(39, 142, 62, 192);
	/* Chimneys and a pool of slag */
	for (i = 0; i < 4; i++) { disc(8, 74 + i * 17, 3.4, FEAT_PERM_EXTRA); disc(8, 74 + i * 17, 2, FEAT_DEEP_LAVA); }
	CSHOP(18, 72, 27, 90, STORE_UPGRADES, 2); CSHOP(18, 108, 27, 130, STORE_COMPONENTS, 2);
	CSHOP(40, 72, 48, 90, STORE_TAXI, 8); CSHOP(40, 108, 48, 130, STORE_BLACK_SUN_DEN, 8); CSHOP(54, 72, 61, 90, STORE_TEMPLE, 6);
	rect(54, 108, 61, 130, FEAT_DIRT); disc(57, 119, 3, FEAT_TAINTED_WATER);
	strew(28, 70, 38, 134, 14, FEAT_CRATE, FEAT_STREET); strew(50, 66, 63, 134, 20, FEAT_RUBBLE, FEAT_STREET);
	memset(pg_info, 0, sizeof(pg_info));
	crowd(5, 8, 25, 62, 3, CAST_WORKER, FEAT_FLOOR); crowd(41, 8, 60, 62, 5, CAST_GANG, FEAT_FLOOR); cast(30, 100, CAST_VENDOR);
}

static void town_1313(void) {
	int i, x, y;

	streets(FEAT_DIRT);
	/* A maze of pipes and shacks around one crooked square */
	for (y = 3; y < 62; y += 7) for (x = 4; x < 188; x += 13) {
		if (hypot((x - 93) / 2.0, y - 30) < 23) continue;
		if (pc(35)) rect(y, x, y + 1, x + 10, FEAT_MACHINE);
		else hut(y, x, y + 4, x + 9, pc(50) ? FEAT_PERM_EXTRA : FEAT_WALL_EXTRA, FEAT_DIRT, pc(50) ? 2 : 8, FEAT_DOOR_HEAD);
	}
	shop(12, 72, 18, 88, FEAT_PERM_EXTRA, 192, STORE_HUTT_MARKET, 2); shop(12, 110, 18, 126, FEAT_PERM_EXTRA, 192, STORE_BOUNTY, 2);
	shop(26, 58, 31, 72, FEAT_PERM_EXTRA, 192, STORE_SLICER, 6); shop(26, 128, 31, 142, FEAT_PERM_EXTRA, 192, STORE_PYKE, 4);
	shop(48, 72, 54, 88, FEAT_PERM_EXTRA, 192, STORE_TAXI, 8); shop(48, 110, 54, 126, FEAT_PERM_EXTRA, 192, STORE_TEMPLE, 8);
	/* The Pit: benches around a hole */
	for (i = 0; i < 40; i++) { put(33 + (int)(9 * sin(i * .157)), CX + (int)(18 * cos(i * .157)), i % 10 < 2 ? FEAT_DIRT : FEAT_WOODEN_TABLE); }
	ring(33, CX, 6, 6.8, FEAT_BARS_N); rect(39, CX - 1, 40, CX + 1, FEAT_DIRT);
	shop(28, 94, 30, 104, FEAT_PERM_EXTRA, 192, STORE_PIT, 2);
	put(35, CX, FEAT_MORE);
	strew(3, 5, 62, 192, 30, FEAT_PUDDLE, FEAT_DIRT); strew(3, 5, 62, 192, 20, FEAT_RUBBLE, FEAT_DIRT);
	for (i = 0; i < 12; i++) strew(8, 40, 58, 158, 1, FEAT_NEON, FEAT_DIRT);
	memset(pg_info, 0, sizeof(pg_info));
	mark(32, CX - 5, 38, CX + 5, PG_KEEP);
	/* The audience of the Pit, and those who live from it */
	for (i = 0; i < 9; i++) cast(33 + (int)(8 * sin(i * .7)), CX + (int)(16 * cos(i * .7)), i % 4 ? CAST_GUEST : CAST_GANG);
	cast(20, 80, CAST_VENDOR); cast(20, 118, CAST_VENDOR); cast(46, 100, CAST_VENDOR);
}

static void town_monument(void) {
	int i, x;

	streets(FEAT_STREET);
	rect(18, 50, 48, 150, FEAT_TILE);
	/* The peak of Umate: the last piece of the planet one can touch */
	disc(CY, CX, 5, FEAT_MOUNTAIN); disc(CY, CX, 3, FEAT_HIGH_MOUNTAIN); ring(CY, CX, 6, 6.6, FEAT_CORDON_N);
	for (i = 0; i < 12; i++) put(CY + (int)(11 * sin(i * .5236)), CX + (int)(22 * cos(i * .5236)), i % 2 ? FEAT_STATUE : FEAT_BURNING_LAMP);
	CSHOP(19, 54, 25, 70, STORE_MUSEUM, 2); CSHOP(19, 128, 25, 146, STORE_LANDLORD, 2);
	CSHOP(41, 54, 47, 70, STORE_TAXI, 8); CSHOP(41, 128, 47, 146, STORE_TEMPLE, 8);
	/* Apartments for sale, in long rows */
	for (i = 0; i < 9; i++) { x = 6 + i * 21; if (x > 88 && x < 104) continue; house(4, x, 13, x + 16, 2); house(53, x, 62, x + 16, 8); }
	house(20, 8, 29, 26, 6); house(38, 8, 47, 26, 6); house(20, 170, 29, 188, 4); house(38, 170, 47, 188, 4);
	park(20, 32, 29, 46); park(38, 32, 47, 46); park(20, 153, 29, 166); park(38, 153, 47, 166);
	memset(pg_info, 0, sizeof(pg_info));
	cast(CY + 8, CX, CAST_SCHOLAR); cast(27, 60, CAST_VENDOR); cast(39, 138, CAST_VENDOR); crowd(26, 60, 40, 140, 6, CAST_GUEST, FEAT_TILE);
}

static void town_jedi(void) {
	int x, y, i;

	streets(FEAT_STREET);
	/* The wall of the old temple gardens */
	for (y = 3; y < 29; y++) for (x = 40; x < 160; x++) put(y, x, pc(45) ? FEAT_GRASS : pc(50) ? FEAT_TILE : pc(12) ? FEAT_RUBBLE : FEAT_ROCKY);
	for (x = 40; x < 160; x += 2) { if (pc(80)) put(3, x, 125); if (pc(70) && ABS(x - CX) > 8) put(28, x, 125); }
	for (i = -2; i <= 2; i++) { x = CX + i * 24; for (y = 6; y < 22; y++) if (pc(82)) { put(y, x - 3 + (y < 10), 125); put(y, x + 3 - (y < 10), 125); } }
	put(24, 88, FEAT_STATUE); put(24, 110, FEAT_STATUE);
	strew(4, 41, 27, 158, 14, FEAT_TREE, FEAT_GRASS); strew(4, 41, 27, 158, 40, FEAT_FLOWER, FEAT_GRASS);
	/* Hidden doors: they look like more of the ruins */
	shop(10, 56, 15, 68, 125, 125, STORE_HOLOCRONS, 2); shop(10, 132, 15, 144, 125, 125, STORE_SABERSMITH, 2);
	rect(16, 58, 20, 66, FEAT_GRASS); rect(16, 134, 20, 142, FEAT_GRASS); rect(20, 58, 30, 60, FEAT_GRASS); rect(20, 138, 30, 140, FEAT_GRASS);
	shop(10, 94, 14, 104, 125, 125, STORE_RELICS, 2); rect(15, 97, 30, 101, FEAT_TILE);
	apartments(40, 6, 62, 60, FEAT_SKYSCRAPER, FEAT_TILE); apartments(40, 138, 62, 192, FEAT_SKYSCRAPER, FEAT_TILE);
	CSHOP(41, 70, 50, 88, STORE_TAXI, 8); CSHOP(41, 110, 50, 130, STORE_TEMPLE, 8);
	park(54, 68, 63, 132);
	memset(pg_info, 0, sizeof(pg_info));
	cast(31, 96, CAST_POLICE); cast(31, 104, CAST_POLICE); cast(31, 70, CAST_POLICE); crowd(31, 40, 36, 160, 3, CAST_SCHOLAR, FEAT_STREET);
}

/* ------------------------------- Entry points ------------------------------- */

static void border(void) {
	int y, x;

	for (x = 0; x < MAX_WID; x++) pg_map[0][x] = pg_map[MAX_HGT - 1][x] = FEAT_PERM_CLEAR;
	for (y = 0; y < MAX_HGT; y++) pg_map[y][0] = pg_map[y][MAX_WID - 1] = FEAT_PERM_CLEAR;
}

/* Everything one can walk to from the middle gets marked. Returns the number of grids. */
static short qy[MAX_HGT * MAX_WID], qx[MAX_HGT * MAX_WID];
static bool passable(int f) {
	if (f == FEAT_SHOP || f == FEAT_HOME) return(TRUE);
	if (f >= FEAT_DOOR_HEAD && f <= FEAT_DOOR_TAIL) return(TRUE);
	return(!blocked(f) && !feat_is_deep_water(f) && !feat_is_deep_lava(f) && f != FEAT_DARK_PIT);
}
int pg_flood(int sy, int sx) {
	int a = 0, b = 0, d, y, x;

	for (y = 0; y < MAX_HGT; y++) for (x = 0; x < MAX_WID; x++) pg_info[y][x] &= ~PG_REACH;
	qy[b] = sy; qx[b++] = sx; pg_info[sy][sx] |= PG_REACH;
	while (a < b) {
		if (pg_map[qy[a]][qx[a]] == FEAT_SHOP) { a++; continue; } /* walk in, not through */
		for (d = 0; d < 8; d++) {
			static const int dy[8] = {-1, -1, -1, 0, 0, 1, 1, 1}, dx[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

			y = qy[a] + dy[d]; x = qx[a] + dx[d];
			if (!IN(y, x) || (pg_info[y][x] & PG_REACH) || !passable(pg_map[y][x])) continue;
			pg_info[y][x] |= PG_REACH; qy[b] = y; qx[b++] = x;
		}
		a++;
	}
	return(b);
}

/* Cut a way to a place that cannot be reached */
static void join_up(int y, int x) {
	int k, best = 9999, by = 0, bx = 0, i, j;

	if (pg_info[y][x] & PG_REACH) return;
	for (i = 1; i < MAX_HGT - 1; i++) for (j = 1; j < MAX_WID - 1; j++)
		if ((pg_info[i][j] & PG_REACH) && G(i, j) != FEAT_SHOP) { k = ABS(i - y) * 2 + ABS(j - x); if (k < best) { best = k; by = i; bx = j; } }
	if (best == 9999) return;
	while (y != by || x != bx) {
		if (ABS(by - y) * 2 > ABS(bx - x)) y += by > y ? 1 : -1; else x += bx > x ? 1 : -1;
		if (G(y, x) == FEAT_SHOP || G(y, x) == FEAT_MORE) continue;
		if (!passable(G(y, x))) G(y, x) = (feat_is_deep_water(G(y, x)) || feat_is_deep_lava(G(y, x))) ? path_cross : path_floor;
	}
	pg_flood(by, bx);
}

/* Rooms without a door get one */
static void open_up(int sy, int sx) {
	static const int dy[4] = {0, 0, 1, -1}, dx[4] = {1, -1, 0, 0};
	int y, x, d, n = 0;

	for (y = 3; y < MAX_HGT - 3; y++) for (x = 3; x < MAX_WID - 3; x++) {
		if (!blocked(G(y, x)) || (pg_info[y][x] & PG_KEEP) || G(y, x) == FEAT_CANYON) continue;
		for (d = 0; d < 4; d++) {
			if (!(pg_info[y + dy[d]][x + dx[d]] & PG_REACH) || G(y + dy[d], x + dx[d]) == FEAT_SHOP) continue;
			if ((pg_info[y - dy[d]][x - dx[d]] & PG_REACH) || !(pg_info[y - dy[d]][x - dx[d]] & PG_IN) || !passable(G(y - dy[d], x - dx[d]))) continue;
			G(y, x) = FEAT_DOOR_HEAD;
			pg_flood(sy, sx);
			if (++n > 60) return;
			break;
		}
	}
}

/* Draw a sector or a town. (ex,ey) is the way into a dungeon, or 0. */
void pg_sector(int w, int lx, int ly, u32b world_seed, int town_type, int ent, int ex, int ey) {
	int y, x, i;

	base_seed = mix(world_seed + 77);
	seed(w, lx, ly, 1);
	memset(pg_info, 0, sizeof(pg_info));
	pg_num_shops = pg_num_houses = pg_num_cast = 0;
	district = 't';
	path_floor = FEAT_DIRT; path_cross = FEAT_WALKWAY;

	switch (town_type) {
	case TOWN_REBEL_CAMP: town_rebel_camp(lx, ly); break;
	case TOWN_BRIGHT_TREE: town_bright_tree(lx, ly); break;
	case TOWN_KACHIRHO: town_kachirho(lx, ly); break;
	case TOWN_TRANDOSHAN: town_trandoshan(lx, ly); break;
	case TOWN_FRALIDEJA: town_fralideja(lx, ly); break;
	case TOWN_MENSIX: town_mensix(lx, ly); break;
	case TOWN_SPACEPORT: town_spaceport(); break;
	case TOWN_COCO: town_coco(); break;
	case TOWN_USCRU: town_uscru(); break;
	case TOWN_SENATE: town_senate(); break;
	case TOWN_FINANCIAL: town_financial(); break;
	case TOWN_THE_WORKS: town_works(); break;
	case TOWN_1313: town_1313(); break;
	case TOWN_MONUMENT: town_monument(); break;
	case TOWN_JEDI: town_jedi(); break;
	default:
		switch (w) {
		case WORLD_ENDOR: gen_endor(lx, ly); break;
		case WORLD_KASHYYYK: gen_kashyyyk(lx, ly); break;
		case WORLD_MUSTAFAR: gen_mustafar(lx, ly); break;
		case WORLD_CORUSCANT: gen_coruscant(lx, ly); path_floor = path_cross = FEAT_STREET; break;
		}
		if (ex) {
			entrance(ent, ey, ex);
			if (w != WORLD_CORUSCANT) trail(MIN(ey + 10, MAX_HGT - 4), ex, CY, CX > ex ? CX - 3 : CX + 3, 2);
		}
	}
	border();

	/* Nobody may be locked in or out */
	if (w == WORLD_CORUSCANT) path_floor = path_cross = FEAT_STREET;
	y = CY; x = CX;
	if (w == WORLD_CORUSCANT) { y = 2; x = 2; }
	else if (land(w, lx, ly) == 'v') { y = 8; x = 99; }
	for (i = 0; !passable(G(y, x)) && i < 400; i++) { x += i % 2 ? i : -i; if (!IN(y, x)) { x = CX; y += 3; if (y > 60) y = 4; } }
	pg_flood(y, x);
	if (w == WORLD_CORUSCANT) open_up(y, x);
	for (i = 0; i < pg_num_shops; i++) join_up(pg_shops[i].y, pg_shops[i].x);
	if (ex) join_up(ey, ex);
	if (w != WORLD_CORUSCANT) {
		if (ly < PLANET_SIZE - 1) join_up(1, gate(w, lx, ly, 8));
		if (ly > 0) join_up(MAX_HGT - 2, gate(w, lx, ly, 2));
		if (lx > 0) join_up(gate(w, lx, ly, 4), 1);
		if (lx < PLANET_SIZE - 1) join_up(gate(w, lx, ly, 6), MAX_WID - 2);
	}
}
