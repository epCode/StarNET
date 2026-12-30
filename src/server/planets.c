/* File: planets.c
 *
 * StarNET: the worlds that open up once Jabba the Hutt is dead, and the rules
 * for his palace.
 *
 * Tatooine is the northern part of wild_info[][]. South of it lie four more
 * worlds of 30x30 sectors each: Endor, Kashyyyk, Mustafar and Coruscant. They
 * are not connected to each other. The only way between them is a ship: it
 * waits in Docking Bay 94 in Mos Eisley, and only takes winners.
 * The Death Star is a dungeon in space. Its hatch only opens for somebody who
 * has blown up the shield generator on Endor.
 *
 * What the land looks like is in planetgen.c, what one can do on Coruscant is
 * in coruscant.c. planet_data.h is written by a script.
 */

#define SERVER

#include "angband.h"
#include "planetgen.h"
#include "planet_data.h"
#include "npc.h"

typedef struct world_info world_info;
struct world_info {
	int x0, y0, wid, hgt;
	cptr name;
	cptr desc;
	int port;		/* town where the ships land */
};

static world_info worlds[MAX_WORLDS] = {
	{0,	0,	MAX_WILD_X,	MAIN_WILD_Y,	"Tatooine",	"Sand, two suns, and one crime lord less.",		TOWN_MINAS_ANOR},
	{0,	66,	PLANET_SIZE,	PLANET_SIZE,	"Endor",	"A forest moon. Ewoks, Rebels and an Imperial secret.",	TOWN_REBEL_CAMP},
	{33,	66,	PLANET_SIZE,	PLANET_SIZE,	"Kashyyyk",	"Trees as big as mountains, and what lives below them.", TOWN_KACHIRHO},
	{0,	98,	PLANET_SIZE,	PLANET_SIZE,	"Mustafar",	"Rivers of lava. Bring something fireproof.",		TOWN_MENSIX},
	{33,	98,	PLANET_SIZE,	PLANET_SIZE,	"Coruscant",	"One city, all around the world. Home of the Emperor.",	TOWN_SPACEPORT},
};

/* Which world does this sector belong to? */
int world_of(int wx, int wy) {
	int w;

	if (wy < MAIN_WILD_Y) return(WORLD_TATOOINE);
	for (w = 1; w < MAX_WORLDS; w++)
		if (wx >= worlds[w].x0 && wx < worlds[w].x0 + worlds[w].wid && wy >= worlds[w].y0 && wy < worlds[w].y0 + worlds[w].hgt) return(w);
	return(WORLD_NONE);
}
int world_at(struct worldpos *wpos) {
	int w = world_of(wpos->wx, wpos->wy);

	return(w == WORLD_NONE ? WORLD_TATOOINE : w);
}
int world_x0(int w) { return(worlds[w].x0); }
int world_y0(int w) { return(worlds[w].y0); }
int world_wid(int w) { return(worlds[w].wid); }
int world_hgt(int w) { return(worlds[w].hgt); }
cptr world_name(int w) { return(w < 0 ? "deep space" : worlds[w].name); }

/* Can one go a step into this direction without falling off the world? */
bool world_step(struct worldpos *wpos, int dx, int dy) {
	int x = wpos->wx + dx, y = wpos->wy + dy;

	if (x < 0 || y < 0 || x >= MAX_WILD_X || y >= MAX_WILD_Y) return(FALSE);
	return(world_of(x, y) == world_of(wpos->wx, wpos->wy));
}

/* Is this dungeon type on another planet? */
bool planet_dungeon(int type) {
	return(type >= DI_PLANET_FIRST && type <= DI_PLANET_LAST);
}

/* Is this place beyond Tatooine? */
bool on_planet(struct worldpos *wpos) {
	struct dungeon_type *d_ptr;

	if (world_at(wpos) != WORLD_TATOOINE) return(TRUE);
	if (!wpos->wz) return(FALSE);
	d_ptr = getdungeon(wpos);
	return(d_ptr && d_ptr->type == DI_NETHER_REALM);
}

/* Is this place on the Death Star? */
bool in_death_star(struct worldpos *wpos) {
	struct dungeon_type *d_ptr;

	if (!wpos->wz) return(FALSE);
	d_ptr = getdungeon(wpos);
	return(d_ptr && d_ptr->type == DI_NETHER_REALM);
}

/* Is this place inside of Jabba's Palace? */
bool in_palace(struct worldpos *wpos) {
	struct dungeon_type *d_ptr;

	if (!wpos->wz) return(FALSE);
	d_ptr = getdungeon(wpos);
	return(d_ptr && d_ptr->type == DI_PALACE);
}

/* Find the town of a certain type */
static int find_town(int type) {
	int i;

	for (i = 0; i < numtowns; i++) if (town[i].type == type) return(i);
	return(0);
}

/* The sector where ships land on a world */
void world_port(int w, struct worldpos *wpos) {
	int t = find_town(worlds[w].port);

	wpos->wx = town[t].x;
	wpos->wy = town[t].y;
	wpos->wz = 0;
}

/* Local coordinates of a sector */
int world_lx(struct worldpos *wpos) { return(wpos->wx - worlds[world_at(wpos)].x0); }
int world_ly(struct worldpos *wpos) { return(wpos->wy - worlds[world_at(wpos)].y0); }

/* The same for lists: coordinates, and the name of a place with its planet */
int world_sx(int x, int y) { int w = world_of(x, y); return(w > 0 ? x - worlds[w].x0 : x); }
int world_sy(int x, int y) { int w = world_of(x, y); return(w > 0 ? y - worlds[w].y0 : y); }
cptr world_tag(cptr name, int x, int y) {
	static char buf[MAX_CHARS];
	int w = world_of(x, y);

	strnfmt(buf, MAX_CHARS, w > 0 ? "%s, %s" : "%s", name, w > 0 ? worlds[w].name : "");
	return(buf);
}
cptr world_prefix(struct worldpos *wpos) {
	static char buf[20];
	int w = world_of(wpos->wx, wpos->wy);

	if (w <= 0) return("");
	strnfmt(buf, 20, "%s ", worlds[w].name);
	return(buf);
}


/* ------------------------- Setting up the worlds ------------------------- */

static int terrain_of(int w, char c) {
	switch (w) {
	case WORLD_ENDOR:
		switch (c) {
		case 'f': return(WILD_END_FOREST);
		case 'm': return(WILD_END_MEADOW);
		case 'r': return(WILD_END_RIVER);
		case 'h': return(WILD_END_HILLS);
		case 'l': return(WILD_END_LAKE);
		}
		break;
	case WORLD_KASHYYYK:
		switch (c) {
		case 'w': return(WILD_KAS_WROSHYR);
		case 'b': return(WILD_KAS_BEACH);
		case 'o': return(WILD_KAS_SEA);
		case 's': return(WILD_KAS_SHADOW);
		case 'g': return(WILD_KAS_MARSH);
		}
		break;
	case WORLD_MUSTAFAR:
		switch (c) {
		case 'k': return(WILD_MUS_LAVA);
		case 'a': return(WILD_MUS_ASH);
		case 'v': return(WILD_MUS_VOLCANO);
		case 'c': return(WILD_MUS_CANYON);
		case 'r': return(WILD_MUS_RIVER);
		}
		break;
	case WORLD_CORUSCANT:
		switch (c) {
		case 'h': return(WILD_COR_HOMES);
		case 't': return(WILD_COR_TOWERS);
		case 'i': return(WILD_COR_INDUSTRY);
		case 's': return(WILD_COR_SLUMS);
		case 'g': return(WILD_COR_PARK);
		case 'p': return(WILD_COR_PADS);
		case 'n': return(WILD_COR_NIGHT);
		}
	}
	return(WILD_UNDEFINED);
}

/* What a sector looks like on the world map */
void planet_map_symbol(int type, char32_t *c, byte *a) {
	switch (type) {
	case WILD_END_FOREST: *c = ':'; *a = TERM_GREEN; break;
	case WILD_END_MEADOW: *c = '.'; *a = TERM_L_GREEN; break;
	case WILD_END_RIVER: *c = '~'; *a = TERM_L_BLUE; break;
	case WILD_END_HILLS: *c = '^'; *a = TERM_UMBER; break;
	case WILD_END_LAKE: *c = '~'; *a = TERM_BLUE; break;
	case WILD_KAS_WROSHYR: *c = '#'; *a = TERM_UMBER; break;
	case WILD_KAS_BEACH: *c = '.'; *a = TERM_YELLOW; break;
	case WILD_KAS_SEA: *c = '~'; *a = TERM_BLUE; break;
	case WILD_KAS_SHADOW: *c = '%'; *a = TERM_L_DARK; break;
	case WILD_KAS_MARSH: *c = '"'; *a = TERM_GREEN; break;
	case WILD_MUS_LAVA: *c = '%'; *a = TERM_RED; break;
	case WILD_MUS_ASH: *c = '.'; *a = TERM_SLATE; break;
	case WILD_MUS_VOLCANO: *c = '^'; *a = TERM_L_RED; break;
	case WILD_MUS_CANYON: *c = '^'; *a = TERM_L_DARK; break;
	case WILD_MUS_RIVER: *c = '~'; *a = TERM_L_RED; break;
	case WILD_COR_HOMES: *c = '#'; *a = TERM_SLATE; break;
	case WILD_COR_TOWERS: *c = '#'; *a = TERM_L_BLUE; break;
	case WILD_COR_INDUSTRY: *c = '#'; *a = TERM_UMBER; break;
	case WILD_COR_SLUMS: *c = '#'; *a = TERM_L_DARK; break;
	case WILD_COR_PARK: *c = '"'; *a = TERM_L_GREEN; break;
	case WILD_COR_PADS: *c = '+'; *a = TERM_WHITE; break;
	case WILD_COR_NIGHT: *c = '#'; *a = TERM_VIOLET; break;
	}
}

/* Has this player found out that there are other worlds? */
bool knows_planets(int Ind) {
	return(Players[Ind]->total_winner || Players[Ind]->once_winner || is_admin(Players[Ind]));
}

/* News from another world are only for people who know that it exists */
void planet_news(int Ind, struct worldpos *wpos, cptr fmt, ...) {
	char buf[MSG_LEN];
	va_list vp;
	int i;

	va_start(vp, fmt);
	(void)vstrnfmt(buf, MSG_LEN, fmt, vp);
	va_end(vp);
	for (i = 1; i <= NumPlayers; i++) {
		if (i == Ind || Players[i]->conn == NOT_CONNECTED) continue;
		if (world_at(wpos) != WORLD_TATOOINE && !knows_planets(i)) continue;
		msg_print(i, buf);
	}
}

/* How dangerous is the surface here? */
int planet_level(struct worldpos *wpos) {
	int lx = world_lx(wpos), ly = world_ly(wpos);

	switch (world_at(wpos)) {
	case WORLD_ENDOR: return(88 + (lx + ly) / 7);
	case WORLD_KASHYYYK: return((wild_info[wpos->wy][wpos->wx].type == WILD_KAS_SHADOW ? 101 : 94) + (lx + ly) / 10);
	case WORLD_MUSTAFAR: return(103 + (wild_info[wpos->wy][wpos->wx].type == WILD_MUS_VOLCANO ? 5 : 0) + ly / 7);
	case WORLD_CORUSCANT:
		switch (wild_info[wpos->wy][wpos->wx].type) {
		case WILD_COR_PADS: return(90);
		case WILD_COR_HOMES: case WILD_COR_PARK: return(94);
		case WILD_COR_NIGHT: return(98);
		case WILD_COR_INDUSTRY: return(102);
		case WILD_COR_TOWERS: return(106);
		case WILD_COR_SLUMS: return(108);
		}
		return(95);
	}
	return(0);
}

/* A store that this town really has? All others stay empty, to save memory. */
bool town_has_store(int type, int which) {
	int i;

	/* (the Jawas in their trading camp sell parts for lightsabers) */
	if (type < TOWN_PLANET_FIRST) return(which < STORE_PLANET_FIRST || (which == STORE_SALVAGE && type == TOWN_LOTHLORIEN));
	for (i = 0; planet_town_stores[type - TOWN_PLANET_FIRST][i]; i++)
		if (planet_town_stores[type - TOWN_PLANET_FIRST][i] == which) return(TRUE);
	return(which == STORE_GENERAL);
}

/* Called at each start of the server. Builds whatever is missing: the land,
 * the towns and the dungeons of the other worlds, also in worlds that were
 * made before there were any.
 */
void planets_setup(void) {
	struct worldpos wpos;
	int w, x, y, i, n, t;
	bool tower;
	dungeon_type *d_ptr;

	/* Monsters that did not exist when the world was made */
	for (i = RI_PLANET_FIRST; i < MAX_R_IDX - 1; i++) if (r_info[i].name && r_info[i].max_num < 1) r_info[i].max_num = 1;

	/* The planets used to be dungeons below the sand of Tatooine */
	wpos.wz = 0;
	for (y = 0; y < MAIN_WILD_Y; y++)
	for (x = 0; x < MAX_WILD_X; x++) {
		wpos.wx = x; wpos.wy = y;
		if ((d_ptr = wild_info[y][x].dungeon) && planet_dungeon(d_ptr->type)) rem_dungeon(&wpos, FALSE);
		if ((d_ptr = wild_info[y][x].tower) && planet_dungeon(d_ptr->type)) rem_dungeon(&wpos, TRUE);
	}

	for (w = 1; w < MAX_WORLDS; w++) {
		/* The land */
		for (y = 0; y < PLANET_SIZE; y++)
		for (x = 0; x < PLANET_SIZE; x++) {
			wilderness_type *w_ptr = &wild_info[worlds[w].y0 + y][worlds[w].x0 + x];

			if (w_ptr->type != WILD_TOWN) w_ptr->type = terrain_of(w, planet_maps[w - 1][y][x]);
		}

		/* The towns */
		for (i = 0; planet_towns[i].type; i++) {
			if (planet_towns[i].world != w) continue;
			t = -1;
			for (n = 0; n < numtowns; n++) if (town[n].type == planet_towns[i].type) t = n;
			if (t == -1) addtown(worlds[w].y0 + planet_towns[i].y, worlds[w].x0 + planet_towns[i].x, planet_towns[i].level, 0, planet_towns[i].type);
		}

		/* The dungeons */
		for (i = 0; planet_dungeons[i].type; i++) {
			if (planet_dungeons[i].world != w) continue;
			wpos.wx = worlds[w].x0 + planet_dungeons[i].x;
			wpos.wy = worlds[w].y0 + planet_dungeons[i].y;
			wpos.wz = 0;
			tower = (d_info[planet_dungeons[i].type].flags1 & DF1_TOWER) != 0;
			d_ptr = tower ? wild_info[wpos.wy][wpos.wx].tower : wild_info[wpos.wy][wpos.wx].dungeon;
			if (d_ptr && d_ptr->type != planet_dungeons[i].type) {
				rem_dungeon(&wpos, tower);
				d_ptr = NULL;
			}
			if (d_ptr) continue;
			add_dungeon(&wpos, 0, 0, 0x0, 0x0, 0x0, tower, planet_dungeons[i].type, 0, 0, 0);
		}
	}

	/* New stores have been built since the world was saved */
	for (i = 0; i < numtowns; i++)
		for (n = town[i].num_stores; n < max_st_idx; n++) {
			town[i].townstore[n].town = i;
			store_init(&town[i].townstore[n]);
			if (town_has_store(town[i].type, n)) store_maint(&town[i].townstore[n]);
			if (n == max_st_idx - 1) town[i].num_stores = max_st_idx;
		}
}

/* -------------------- Who and what belongs to which world -------------------- */

/* Which places does this monster live in? 0 = it doesn't belong to a planet */
static u32b planet_places(int r_idx) {
	static u32b places[MAX_R_IDX];
	static bool ready = FALSE;
	int i;

	if (!ready) {
		for (i = 0; planet_monsters[i].r_idx; i++) places[planet_monsters[i].r_idx] = planet_monsters[i].places;
		for (i = 1; i < MAX_R_IDX; i++) places[i] |= npc_dungeons(i);
		ready = TRUE;
	}
	return(places[r_idx]);
}

/* The places are numbered: first the dungeons, then the surfaces. */
static int place_of_dungeon(int dun_type) {
	if (planet_dungeon(dun_type)) return(dun_type - DI_PLANET_FIRST);
	if (dun_type > MAX_D_IDX) return(DI_PLANET_LAST - DI_PLANET_FIRST + (dun_type - MAX_D_IDX));
	return(-1);
}

/* Percentage for the monster tables; -1 if the usual rules apply */
int planet_monster_percent(int r_idx, int dun_type) {
	int p = place_of_dungeon(dun_type);
	u32b places = planet_places(r_idx);

	/* Friendly people come to the streets, not into the dungeons. See npc.c. */
	if (npc_only_here(r_idx)) return(0);
	if (p >= 0) return((places & (1U << p)) ? 100 : 0);
	if (r_idx >= RI_PLANET_FIRST && r_idx <= RI_PLANET_LAST) return(0);
	return(-1);
}

/* May a thing of this kind turn up in the world where we are creating things? */
int gen_world = 0;
bool planet_kind_ok(int k_idx) {
	int n = k_idx - k_info_num[K_PLANET_FIRST];	/* they stand next to each other in k_info.txt */

	if (n < 0 || n > K_PLANET_LAST - K_PLANET_FIRST) return(TRUE);
	return((planet_kinds[n] & (1 << gen_world)) != 0);
}

/* On their own world these things are not that rare */
int planet_kind_bonus(int k_idx) {
	int n = k_idx - k_info_num[K_PLANET_FIRST];

	return(gen_world && n >= 0 && n <= K_PLANET_LAST - K_PLANET_FIRST ? 3 : 1);
}

/* Which monster table is right for this place? */
int planet_table(struct worldpos *wpos) {
	struct dungeon_type *d_ptr;
	int w;

	if (wpos->wz) {
		d_ptr = getdungeon(wpos);
		return(d_ptr ? (d_ptr->type ? d_ptr->type : (d_ptr->theme ? d_ptr->theme : 0)) : 0);
	}
	w = world_at(wpos);
	return(w == WORLD_TATOOINE ? 0 : MAX_D_IDX + w);
}

/* ------------------------------ Space travel ------------------------------ */

static bool may_fly(player_type *p_ptr) {
	return(p_ptr->total_winner || p_ptr->once_winner || is_admin(p_ptr));
}

/* Show the list of destinations. */
void planet_menu(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i, here = world_at(&p_ptr->wpos);
	bool open;

	if (!may_fly(p_ptr)) {
		msg_print(Ind, "The bay is empty. Sand blows in through a hole in the roof.");
		return;
	}

	Send_store_special_clr(Ind, 3, 19);
	Send_store_special_str(Ind, 4, 3, TERM_YELLOW, "Jabba's old freighter is fuelled up. Where to?");
	for (i = 0; i < MAX_WORLDS; i++) {
		Send_store_special_str(Ind, 6 + i, 3, i == here ? TERM_L_DARK : TERM_L_BLUE, format("%2d) %s", i + 1, worlds[i].name));
		Send_store_special_str(Ind, 6 + i, 24, i == here ? TERM_L_DARK : TERM_WHITE, i == here ? "You are here." : worlds[i].desc);
	}
	open = p_ptr->r_killed[RI_IGAR] == 1 || is_admin(p_ptr);
	Send_store_special_str(Ind, 6 + i, 3, open ? TERM_L_RED : TERM_L_DARK, format("%2d) the Death Star", i + 1));
	Send_store_special_str(Ind, 6 + i, 24, open ? TERM_WHITE : TERM_L_DARK, open ? "The shield is down. Darth Vader is on board." : "Behind a shield. The generator stands on Endor.");
	Send_request_num(Ind, RID_PLANET, format("Destination (1-%d, 0 to stay here): ", i + 1), 0, 0, i + 1);
}

/* Fly there. */
void planet_fly(int Ind, int num) {
	player_type *p_ptr = Players[Ind];
	int x, y, z = 0;
	struct dungeon_type *d_ptr;

	if (num < 1 || num > MAX_WORLDS + 1) return;
	num--;

	if (!may_fly(p_ptr)) return;
	if (p_ptr->ghost || p_ptr->wpos.wz) return;

	/* The port of Coruscant is watched */
	if (world_at(&p_ptr->wpos) == WORLD_CORUSCANT && wanted_level(p_ptr) >= 4 && !is_admin(p_ptr)) {
		msg_print(Ind, "\377rYour face is on every screen of the spaceport. Pay a customs officer or a slicer first, or hide until they forget you.");
		return;
	}

	if (num < MAX_WORLDS) {
		if (num == world_at(&p_ptr->wpos)) {
			msg_print(Ind, "You are already here.");
			return;
		}
		world_port(num, &p_ptr->recall_pos);
		p_ptr->new_level_method = LEVEL_TO_PORT;
	} else {
		if (p_ptr->r_killed[RI_IGAR] != 1 && !is_admin(p_ptr)) {
			msg_print(Ind, "\377oThe Death Star is protected by a shield. Its generator stands in a bunker on Endor.");
			return;
		}
		for (y = 0; y < MAIN_WILD_Y && !z; y++)
		for (x = 0; x < MAX_WILD_X && !z; x++) {
			if ((d_ptr = wild_info[y][x].dungeon) && d_ptr->type == DI_NETHER_REALM) z = -1;
			else if ((d_ptr = wild_info[y][x].tower) && d_ptr->type == DI_NETHER_REALM) z = 1;
			if (z) {
				p_ptr->recall_pos.wx = x;
				p_ptr->recall_pos.wy = y;
				p_ptr->recall_pos.wz = z;
			}
		}
		if (!z) {
			msg_print(Ind, "The ship's computer cannot find a route.");
			return;
		}
		p_ptr->new_level_method = LEVEL_RAND;
	}

	if (p_ptr->store_num != -1) store_kick(Ind, FALSE);
	p_ptr->word_recall = 0;
	msg_format(Ind, "\377BThe stars turn into lines. A few hours later you land on %s.", num < MAX_WORLDS ? worlds[num].name : "the Death Star");
	recall_player(Ind, "The ship lifts off with a roar.");
}

/* The speeder stays on this planet: Correct a destination that lies on another one. */
void recall_stay_here(int Ind) {
	player_type *p_ptr = Players[Ind];
	struct dungeon_type *d_ptr = NULL;
	int w = world_at(&p_ptr->wpos);
	bool away = world_of(p_ptr->recall_pos.wx, p_ptr->recall_pos.wy) != w;

	/* The Death Star isn't on Tatooine either */
	if (!away && p_ptr->recall_pos.wz) {
		d_ptr = getdungeon(&p_ptr->recall_pos);
		if (d_ptr && d_ptr->type == DI_NETHER_REALM) away = TRUE;
	}
	if (!away) return;

	world_port(w, &p_ptr->recall_pos);
	p_ptr->recall_x = p_ptr->recall_y = 0;
	msg_format(Ind, "\377oA speeder cannot leave %s. You need a ship from the spaceport for that.", world_name(w));
}

/* Called for every player who is about to arrive somewhere. Corrects the
 * destination if someone leaves the Death Star, or sneaks past Boba Fett.
 */
void planet_check_arrival(int Ind) {
	player_type *p_ptr = Players[Ind];
	struct worldpos dest;
	wilderness_type *w_ptr;

	wpcopy(&dest, &p_ptr->wpos);
	p_ptr->update |= PU_BONUS; /* riding */

	/* Coming back from the Death Star */
	if (!dest.wz && p_ptr->wpos_old.wz && p_ptr->wpos_old.wx == dest.wx && p_ptr->wpos_old.wy == dest.wy) {
		w_ptr = &wild_info[dest.wy][dest.wx];
		if ((w_ptr->dungeon && w_ptr->dungeon->type == DI_NETHER_REALM) || (w_ptr->tower && w_ptr->tower->type == DI_NETHER_REALM)) {
			world_port(WORLD_TATOOINE, &dest);
			p_ptr->new_level_method = LEVEL_TO_PORT;
			msg_print(Ind, "\377BYour ship brings you back to Mos Eisley.");
		}
	}

	/* The Pit: everybody goes to his next fight */
	else if (dest.wz && getdungeon(&dest) && getdungeon(&dest)->type == DI_THE_PIT && ABS(dest.wz) != pit_floor(p_ptr) && !is_admin(p_ptr)) {
		dest.wz = -pit_floor(p_ptr);
		p_ptr->new_level_method = LEVEL_RAND;
	}

	/* Nobody can stand between the worlds */
	else if (world_of(dest.wx, dest.wy) == WORLD_NONE) {
		world_port(WORLD_TATOOINE, &dest);
		p_ptr->new_level_method = LEVEL_TO_PORT;
	}

	/* The bottom of the palace is closed as long as its guard is alive */
	else if (dest.wz && in_palace(&dest) && getlevel(&dest) >= 100 &&
	    p_ptr->r_killed[RI_SAURON] != 1 && !is_admin(p_ptr)) {
		dest.wz += (dest.wz < 0) ? 1 : -1;
		p_ptr->new_level_method = LEVEL_RAND;
		msg_print(Ind, "\377rThe door to the throne room is locked. Boba Fett carries the key.");
	}

	if (inarea(&dest, &p_ptr->wpos)) return;

	new_players_on_depth(&p_ptr->wpos, -1, TRUE);
	wpcopy(&p_ptr->wpos, &dest);
	new_players_on_depth(&p_ptr->wpos, 1, TRUE);
}

/* Put a boss somewhere on this floor */
bool boss_place(struct worldpos *wpos, int r_idx) {
	int x, y, tries;
	cave_type **zcave = getcave(wpos);
	struct dun_level *l_ptr = getfloor(wpos);
	int wid = l_ptr ? l_ptr->wid : MAX_WID, hgt = l_ptr ? l_ptr->hgt : MAX_HGT;

	if (r_info[r_idx].cur_num >= r_info[r_idx].max_num) return(FALSE);
	/* Wanted people hide on the surface */
	if (!wpos->wz) summon_override_checks |= SO_SURFACE | SO_FORCE_DEPTH;
	for (tries = 0; tries < 3000; tries++) {
		x = rand_int(wid - 4) + 2;
		y = rand_int(hgt - 4) + 2;
		if (!cave_empty_bold(zcave, y, x)) continue;
		if (place_monster_one(wpos, y, x, r_idx, FALSE, FALSE, FALSE, 0, 0) == 0) break;
	}
	if (!wpos->wz) summon_override_checks &= ~(SO_SURFACE | SO_FORCE_DEPTH);
	s_printf("BOSS: %s %s at %d,%d,%d.\n", r_name + r_info[r_idx].name, tries < 3000 ? "placed" : "NOT placed", wpos->wx, wpos->wy, wpos->wz);
	return(tries < 3000);
}

/* Put the people of the palace where they belong: every lieutenant on his own
 * floor, Boba Fett above the throne room, and Jabba at the very bottom.
 */
void palace_place_bosses(struct worldpos *wpos, player_type *p_ptr) {
	int lev = getlevel(wpos), i;
	cave_type **zcave = getcave(wpos);
	struct dun_level *l_ptr = getfloor(wpos);

	if (!p_ptr || !zcave || !l_ptr) return;

	/* The other worlds have bosses with a floor of their own, too */
	if (wpos->wz && planet_dungeon(getdungeon(wpos)->type)) {
		for (i = 0; planet_bosses[i].type; i++) {
			if (planet_bosses[i].type != getdungeon(wpos)->type || planet_bosses[i].level != lev) continue;
			if (p_ptr->r_killed[planet_bosses[i].r_idx] == 1 && planet_bosses[i].type != DI_THE_PIT) continue;
			boss_place(wpos, planet_bosses[i].r_idx);
		}
		return;
	}
	if (!in_palace(wpos)) return;

	for (i = 1; i < MAX_R_IDX; i++) {
		if (!r_info[i].name || r_info[i].level != lev) continue;
		if (!(r_info[i].flags7 & RF7_NAZGUL) && i != RI_SAURON && i != RI_MORGOTH) continue;
		if (p_ptr->r_killed[i] == 1) continue;
		if (r_info[i].cur_num >= r_info[i].max_num) continue;

		boss_place(wpos, i);
	}
}

/* ------------------------------ Building a sector ------------------------------ */

bool planet_surface_okay(int r_idx) {
	/* Bosses, criminals and champions have places of their own */
	return(!(r_info[r_idx].flags1 & RF1_UNIQUE));
}

/* The sun never reaches the bottom of the Shadowlands */
bool planet_is_dark(struct worldpos *wpos) {
	return(!wpos->wz && wild_info[wpos->wy][wpos->wx].type == WILD_KAS_SHADOW);
}
/* Coruscant never sleeps, and on Mustafar the ground glows */
bool planet_is_lit(struct worldpos *wpos) {
	int w = world_at(wpos);

	return(!wpos->wz && (w == WORLD_CORUSCANT || w == WORLD_MUSTAFAR));
}

/* Copy the drawing into the real level */
static void planet_build(struct worldpos *wpos, int town_type) {
	int x, y, i, ent = 0, ex = 0, ey = 0, w = world_at(wpos), lx = world_lx(wpos), ly = world_ly(wpos);
	cave_type **zcave = getcave(wpos), *c_ptr;
	struct c_special *cs_ptr;
	wilderness_type *w_ptr = &wild_info[wpos->wy][wpos->wx];

	for (i = 0; planet_dungeons[i].type; i++)
		if (planet_dungeons[i].world == w && planet_dungeons[i].x == lx && planet_dungeons[i].y == ly) {
			ent = planet_dungeons[i].ent;
			ex = planet_dungeons[i].ex;
			ey = planet_dungeons[i].ey;
		}

	pg_sector(w, lx, ly, seed_town, town_type, ent, ex, ey);

	for (y = 0; y < MAX_HGT; y++)
	for (x = 0; x < MAX_WID; x++) {
		c_ptr = &zcave[y][x];
		c_ptr->feat = pg_map[y][x];
		if (planet_is_lit(wpos)) c_ptr->info |= CAVE_GLOW;
		else if (pg_info[y][x] & PG_IN) c_ptr->info |= CAVE_GLOW | CAVE_ROOM;
	}

	/* The way into the dungeon */
	if (ex) {
		if ((w_ptr->flags & WILD_F_DOWN) && w_ptr->dungeon) {
			zcave[ey][ex].feat = FEAT_MORE;
			new_level_up_x(wpos, ex);
			new_level_up_y(wpos, ey);
		} else if ((w_ptr->flags & WILD_F_UP) && w_ptr->tower) {
			zcave[ey][ex].feat = FEAT_LESS;
			new_level_down_x(wpos, ex);
			new_level_down_y(wpos, ey);
		} else zcave[ey][ex].feat = FEAT_FLOOR;
	}

	for (i = 0; i < pg_num_shops; i++) {
		c_ptr = &zcave[pg_shops[i].y][pg_shops[i].x];
		c_ptr->feat = FEAT_SHOP;
		if ((cs_ptr = AddCS(c_ptr, CS_SHOP))) cs_ptr->sc.omni = pg_shops[i].what;
	}
	for (i = 0; i < pg_num_houses; i++)
		planet_add_house(wpos, pg_houses[i].y, pg_houses[i].x, pg_houses[i].y2, pg_houses[i].x2, pg_houses[i].what);
}

static bool planet_spot(struct worldpos *wpos, int bit, int *yp, int *xp);
/* The people in a town: called after everything else is in its place */
static int planet_cast(struct worldpos *wpos) {
	int i, n = 0;

	for (i = 0; i < pg_num_cast; i++) {
		/* A sector of clubs and theatres would get too crowded */
		if (pg_num_cast > 75 && pg_cast[i].who != CAST_VENDOR && pg_cast[i].who != CAST_POLICE && !magik(7500 / pg_num_cast)) continue;
		if (npc_cast(wpos, pg_cast[i].y, pg_cast[i].x, pg_cast[i].who)) n++;
	}
	return(n);
}
void planet_town_people(struct worldpos *wpos) {
	int i, n = 0, t, y, x;

	if (world_at(wpos) != WORLD_CORUSCANT || npc_place(wpos) < 0) return;
	for (i = 1; i < m_max; i++) if (m_list[i].r_idx && inarea(&m_list[i].wpos, wpos)) n++;
	t = 26 + rand_int(9);
	if (n < 8) {
		n += planet_cast(wpos);
		if (t < n + 14) t = n + 14;
	}
	for (; n < t; n++) if (planet_spot(wpos, 0, &y, &x)) npc_add(wpos, y, x);
}

void planet_town_gen(struct worldpos *wpos, int type) {
	planet_build(wpos, type);
}

/* A spot for a thing or for somebody. bit: 0 = anywhere outside */
static bool planet_spot(struct worldpos *wpos, int bit, int *yp, int *xp) {
	cave_type **zcave = getcave(wpos);
	int tries, x, y;

	for (tries = 0; tries < 4000; tries++) {
		y = rand_int(MAX_HGT - 4) + 2;
		x = rand_int(MAX_WID - 4) + 2;
		if (bit ? !(pg_info[y][x] & bit) : (pg_info[y][x] & PG_IN) != 0) continue;
		if (!(pg_info[y][x] & PG_REACH) || !cave_naked_bold(zcave, y, x) || feat_is_lava(zcave[y][x].feat)) continue;
		*yp = y; *xp = x;
		return(TRUE);
	}
	return(FALSE);
}

/* Called by wilderness_gen(). Returns FALSE on Tatooine. */
bool planet_sector_gen(struct worldpos *wpos) {
	wilderness_type *w_ptr = &wild_info[wpos->wy][wpos->wx];
	int i, n, x, y, w = world_of(wpos->wx, wpos->wy), t;
	cave_type **zcave = getcave(wpos);

	if (w == WORLD_TATOOINE) return(FALSE);
	if (w == WORLD_NONE) {
		/* Between the worlds */
		for (y = 1; y < MAX_HGT - 1; y++) for (x = 1; x < MAX_WID - 1; x++) zcave[y][x].feat = FEAT_PERM_CLEAR;
		return(TRUE);
	}

	planet_build(wpos, 0);

	/* Those who are already here */
	setup_objects();
	setup_monsters();
	n = 0;
	for (i = 1; i < m_max; i++) if (m_list[i].r_idx && inarea(&m_list[i].wpos, wpos)) n++;

	/* New ones */
	t = (w == WORLD_CORUSCANT ? 34 : w == WORLD_KASHYYYK ? 9 : 8) + rand_int(w == WORLD_CORUSCANT ? 9 : 6);
	monster_level = planet_level(wpos);
	/* The people who belong into the scenes: vendors behind their stalls, a band on its stage.. */
	if (w == WORLD_CORUSCANT && n < 8) {
		n += planet_cast(wpos);
		/* ..and those who walk around. A big scene must not leave the streets empty. */
		if (t < n + 16) t = n + 16;
	}
	for (; n < t; n++) {
		if (!planet_spot(wpos, magik(60) ? PG_MON : 0, &y, &x)) continue;
		planet_place_monster(wpos, y, x);
	}

	/* Things to find: again after some hours. The time is saved, or a restart of the server would bring them back. */
	if (!w_ptr->looted || turn < w_ptr->looted || turn - w_ptr->looted > 6L * HOUR) {
		w_ptr->looted = turn;
		object_level = planet_level(wpos);
		place_object_restrictor = RESF_NOHIDSM;
		for (n = 3 + rand_int(w == WORLD_CORUSCANT ? 6 : 3); n; n--) {
			if (!planet_spot(wpos, magik(85) ? PG_LOOT : 0, &y, &x)) continue;
			if (magik(35)) place_gold(0, wpos, y, x, 4, 0);
			else place_object(0, wpos, y, x, magik(20), FALSE, FALSE, RESF_WINNER, default_obj_theme, 0, ITEM_REMOVAL_NORMAL, FALSE);
		}
		place_object_restrictor = RESF_NONE;

		/* Traps of the Ewoks and of the people who hide below the city */
		n = w == WORLD_ENDOR ? rand_int(7) : (wild_info[wpos->wy][wpos->wx].type == WILD_COR_SLUMS || w == WORLD_KASHYYYK) ? rand_int(4) : 0;
		while (n--) if (planet_spot(wpos, 0, &y, &x)) place_trap(wpos, y, x, 0);
	}

	return(TRUE);
}

/* Somebody who fits to this place */
void planet_place_monster(struct worldpos *wpos, int y, int x) {
	cave_type **zcave = getcave(wpos);
	dun_level *l_ptr = getfloor(wpos);
	int r_idx, lev = planet_level(wpos);

	/* Coruscant is full of people, good and bad */
	if (npc_place(wpos) >= 0) {
		npc_add(wpos, y, x);
		return;
	}

	get_mon_num_hook = planet_surface_okay;
	set_mon_num2_hook(zcave[y][x].feat);
	get_mon_num_prep(planet_table(wpos), l_ptr ? l_ptr->uniques_killed : NULL);
	r_idx = get_mon_num(lev, lev);
	if (r_idx) place_monster_aux(wpos, y, x, r_idx, magik(30), TRUE, FALSE, 0);
	get_mon_num_hook = dungeon_aux;
}

/* Riding: speeders and animals in the pack help under the open sky */
void planet_mount(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i, speed = 0;

	if (p_ptr->wpos.wz || istown(&p_ptr->wpos)) return;
	for (i = 0; i < INVEN_PACK; i++) {
		if (!p_ptr->inventory[i].k_idx || p_ptr->inventory[i].tval != TV_JUNK) continue;
		switch (p_ptr->inventory[i].sval) {
		case SV_P_SPEEDERBIKE: speed = MAX(speed, 20); break;
		case SV_P_MYLAYA: speed = MAX(speed, 15); p_ptr->pass_trees = TRUE; break;
		case SV_P_FLEA: speed = MAX(speed, 15); p_ptr->levitate = TRUE; p_ptr->climb = TRUE; break;
		}
	}
	p_ptr->pspeed += speed;
}
