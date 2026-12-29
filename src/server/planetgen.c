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

static void lot(char c, int y1, int x1, int y2, int x2) {
	int k = rn(100), m;

	switch (c) {
	case 'h':
		if (k < 15) park(y1, x1, y2, x2);
		else if (k < 60 && x2 - x1 > 30) { m = (x1 + x2) / 2; apartments(y1, x1, y2, m - 2, FEAT_SKYSCRAPER, FEAT_TILE); apartments(y1, m + 2, y2, x2, FEAT_SKYSCRAPER, FEAT_TILE); }
		else apartments(y1, x1, y2, x2, FEAT_SKYSCRAPER, k < 80 ? FEAT_TILE : FEAT_CARPET);
		break;
	case 't':
		if (k < 12) park(y1, x1, y2, x2);
		else if (k < 45 && x2 - x1 > 30) { m = (x1 + x2) / 2; glass_tower(y1, x1, y2, m - 2); glass_tower(y1, m + 2, y2, x2); }
		else if (k < 85) glass_tower(y1, x1, y2, x2);
		else apartments(y1, x1, y2, x2, FEAT_GLASS_WALL, FEAT_CARPET);
		break;
	case 'i':
		if (k < 78) factory(y1, x1, y2, x2);
		else if (k < 90) pad(y1, x1, y2, x2);
		else { rect(y1, x1, y2, x2, FEAT_DIRT); disc((y1 + y2) / 2, (x1 + x2) / 2, 5, FEAT_TAINTED_WATER); strew(y1, x1, y2, x2, 40, FEAT_RUBBLE, FEAT_DIRT); mark(y1, x1, y2, x2, PG_MON); }
		break;
	case 's':
		if (k < 75) shacks(y1, x1, y2, x2);
		else if (k < 90) apartments(y1, x1, y2, x2, FEAT_PERM_EXTRA, FEAT_DIRT);
		else factory(y1, x1, y2, x2);
		break;
	case 'g':
		if (k < 75) park(y1, x1, y2, x2);
		else glass_tower(y1, x1, y2, x2);
		break;
	case 'p':
		if (k < 65) pad(y1, x1, y2, x2);
		else if (k < 85) factory(y1, x1, y2, x2);
		else apartments(y1, x1, y2, x2, FEAT_SKYSCRAPER, FEAT_TILE);
		break;
	default: /* 'n' */
		if (k < 60 && x2 - x1 > 26) club(y1, x1, y2, x2);
		else if (k < 80) apartments(y1, x1, y2, x2, FEAT_SKYSCRAPER, FEAT_CARPET);
		else { rect(y1, x1, y2, x2, FEAT_STREET); strew(y1, x1, y2, x2, 9, FEAT_NEON, FEAT_STREET); disc((y1 + y2) / 2, (x1 + x2) / 2, 3, FEAT_DECO_WATER); mark(y1, x1, y2, x2, PG_MON); }
	}
}

/* Streets: they are at the same place in every sector, so the whole planet is one net */
static void streets(int road) {
	int y, x;

	rect(1, 1, MAX_HGT - 2, MAX_WID - 2, road);
	/* the two big avenues */
	for (x = 1; x < MAX_WID - 1; x++) if (x % 4 < 2) { put(CY - 1, x, FEAT_LANE); put(CY + 1, x, FEAT_LANE); }
	for (y = 1; y < MAX_HGT - 1; y++) if (y % 2) { put(y, CX - 2, FEAT_LANE); put(y, CX + 2, FEAT_LANE); }
}

static void gen_coruscant(int lx, int ly) {
	int cols[5] = {2, 0, 105, 0, MAX_WID - 2}, rows[5] = {2, 0, 37, 0, MAX_HGT - 2};
	char c = land(WORLD_CORUSCANT, lx, ly), d;
	int i, j, x1, x2, y1, y2, tall, wide;
	bool done[4][4];

	streets(c == 's' ? FEAT_DIRT : FEAT_STREET);
	memset(done, 0, sizeof(done));
	for (j = 0; j < 4; j++) {
		/* The side streets lie differently on each side of the avenues */
		if (!(j % 2)) rows[j + 1] = j ? rr(48, 55) : rr(13, 20);
		for (i = 0; i < 4; i++) {
			if (!(i % 2)) cols[i + 1] = i ? rr(136, 164) : rr(36, 66);
			if (done[j][i]) continue;
			/* Some buildings take two lots */
			tall = !(j % 2) && pc(16) && !done[j + 1][i];
			wide = !(i % 2) && pc(16) && !tall;
			if (tall) done[j + 1][i] = TRUE;
			if (wide) done[j][i + 1] = TRUE;
			y1 = rows[j] + 1; x1 = cols[i] + 1;
			y2 = (j + tall) % 2 ? (j < 2 ? 29 : 63) : rows[j + 1] - 2;
			x2 = (i + wide) % 2 ? (i < 2 ? 93 : 194) : cols[i + 1] - 3;
			/* Near the border the next district begins */
			d = c;
			if (pc(30)) d = land(WORLD_CORUSCANT, lx + (i == 0 ? -1 : i == 3), ly + (j == 0 ? 1 : j == 3 ? -1 : 0));
			/* One big building, or two small ones */
			if (!tall && !wide && pc(25) && x2 - x1 > 34) {
				lot(d, y1, x1, y2, (x1 + x2) / 2 - 2);
				lot(d, y1, (x1 + x2) / 2 + 2, y2, x2);
			} else lot(d, y1, x1, y2, x2);
		}
	}
	/* Lamps, drains and garbage */
	strew(1, 1, MAX_HGT - 2, MAX_WID - 2, 34, FEAT_BURNING_LAMP, FEAT_STREET);
	if (c == 's') strew(1, 1, MAX_HGT - 2, MAX_WID - 2, 60, FEAT_RUBBLE, FEAT_DIRT);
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

/* Draw a sector or a town. (ex,ey) is the way into a dungeon, or 0. */
void pg_sector(int w, int lx, int ly, u32b world_seed, int town_type, int ent, int ex, int ey) {
	int y, x, i;

	base_seed = mix(world_seed + 77);
	seed(w, lx, ly, 1);
	memset(pg_info, 0, sizeof(pg_info));
	pg_num_shops = pg_num_houses = 0;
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
	for (i = 0; i < pg_num_shops; i++) join_up(pg_shops[i].y, pg_shops[i].x);
	if (ex) join_up(ey, ex);
	if (w != WORLD_CORUSCANT) {
		if (ly < PLANET_SIZE - 1) join_up(1, gate(w, lx, ly, 8));
		if (ly > 0) join_up(MAX_HGT - 2, gate(w, lx, ly, 2));
		if (lx > 0) join_up(gate(w, lx, ly, 4), 1);
		if (lx < PLANET_SIZE - 1) join_up(gate(w, lx, ly, 6), MAX_WID - 2);
	}
}
