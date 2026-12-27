/* File: planets.c
 *
 * StarNET: the worlds that open up once Jabba the Hutt is dead, and the rules
 * for his palace.
 *
 * Every world is a dungeon of its own (see d_info.txt). Their sectors lie
 * somewhere in the desert, but have no entrance there: the only way in is a
 * ship from Docking Bay 94 in Mos Eisley, and that only takes winners. Leaving
 * a world in any way brings the player back to Mos Eisley.
 */

#define SERVER

#include "angband.h"

typedef struct planet_info planet_info;
struct planet_info {
	int type;		/* d_info index */
	cptr name;
	cptr desc;
};

static planet_info planets[] = {
	{DI_HOTH,	"Hoth",		"A frozen world full of wampas and Imperial patrols."},
	{DI_ENDOR,	"Endor",	"The forest moon. The Empire is building something there."},
	{DI_KASHYYYK,	"Kashyyyk",	"The home of the Wookiees. The spiders live below the trees."},
	{DI_DAGOBAH,	"Dagobah",	"A swamp without a single city. Something big swims in it."},
	{DI_GEONOSIS,	"Geonosis",	"Red rock, droid factories and a hive with a queen."},
	{DI_MUSTAFAR,	"Mustafar",	"Rivers of lava, and a fortress of the Inquisitors."},
	{DI_CORUSCANT,	"Coruscant",	"The Imperial capital. One city, thousands of levels deep."},
	{DI_KORRIBAN,	"Korriban",	"The old tombs of the Sith."},
	{DI_CLOUD_PLANES, "Bespin",	"Cloud City and the storms around it."},
	{DI_NETHER_REALM, "the Death Star", "Only the very best return. Darth Vader is on board."},
	{0, NULL, NULL}
};

/* Is this dungeon type another world? */
bool planet_type(int type) {
	int i;

	for (i = 0; planets[i].type; i++) if (planets[i].type == type) return(TRUE);
	return(FALSE);
}

/* Is this place on another world? */
bool on_planet(struct worldpos *wpos) {
	struct dungeon_type *d_ptr;

	if (!wpos->wz) return(FALSE);
	d_ptr = getdungeon(wpos);
	return(d_ptr && planet_type(d_ptr->type));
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

/* Show the list of destinations. */
void planet_menu(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i;

	if (!p_ptr->total_winner && !p_ptr->once_winner && !is_admin(p_ptr)) {
		msg_print(Ind, "The bay is empty. Sand blows in through a hole in the roof.");
		return;
	}

	Send_store_special_clr(Ind, 3, 19);
	Send_store_special_str(Ind, 4, 3, TERM_YELLOW, "Jabba's old freighter is fuelled up. Where to?");
	for (i = 0; planets[i].type; i++) {
		Send_store_special_str(Ind, 6 + i, 3, TERM_L_BLUE, format("%2d) %s", i + 1, planets[i].name));
		Send_store_special_str(Ind, 6 + i, 24, TERM_WHITE, format("%s", planets[i].desc));
	}
	Send_request_num(Ind, RID_PLANET, format("Destination (1-%d, 0 to stay here): ", i), 0, 0, i);
}

/* Fly there. */
void planet_fly(int Ind, int num) {
	player_type *p_ptr = Players[Ind];
	int i, x, y, z = 0;
	struct dungeon_type *d_ptr;

	for (i = 0; planets[i].type; i++);
	if (num < 1 || num > i) return;
	num--;

	if (!p_ptr->total_winner && !p_ptr->once_winner && !is_admin(p_ptr)) return;
	if (p_ptr->ghost || p_ptr->wpos.wz) return;

	for (y = 0; y < MAX_WILD_Y && !z; y++)
	for (x = 0; x < MAX_WILD_X && !z; x++) {
		if ((d_ptr = wild_info[y][x].dungeon) && d_ptr->type == planets[num].type) z = -1;
		else if ((d_ptr = wild_info[y][x].tower) && d_ptr->type == planets[num].type) z = 1;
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

	if (p_ptr->store_num != -1) store_kick(Ind, FALSE);
	p_ptr->word_recall = 0;
	p_ptr->new_level_method = LEVEL_RAND;
	msg_format(Ind, "\377BThe stars turn into lines. A few hours later you land on %s.", planets[num].name);
	recall_player(Ind, "The ship lifts off with a roar.");
}

/* Called for every player who is about to arrive somewhere. Corrects the
 * destination if someone leaves another world, or sneaks past Boba Fett.
 */
void planet_check_arrival(int Ind) {
	player_type *p_ptr = Players[Ind];
	struct worldpos dest;
	wilderness_type *w_ptr;
	int t;

	wpcopy(&dest, &p_ptr->wpos);

	/* Coming back from another world */
	if (!dest.wz && p_ptr->wpos_old.wz && p_ptr->wpos_old.wx == dest.wx && p_ptr->wpos_old.wy == dest.wy) {
		w_ptr = &wild_info[dest.wy][dest.wx];
		if ((w_ptr->dungeon && planet_type(w_ptr->dungeon->type)) || (w_ptr->tower && planet_type(w_ptr->tower->type))) {
			t = find_town(TOWN_MINAS_ANOR);
			dest.wx = town[t].x;
			dest.wy = town[t].y;
			p_ptr->new_level_method = LEVEL_TO_TEMPLE;
			msg_print(Ind, "\377BYour ship brings you back to Mos Eisley.");
		}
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

/* Put the people of the palace where they belong: every lieutenant on his own
 * floor, Boba Fett above the throne room, and Jabba at the very bottom.
 */
void palace_place_bosses(struct worldpos *wpos, player_type *p_ptr) {
	int lev = getlevel(wpos), i, x, y, tries;
	cave_type **zcave = getcave(wpos);
	struct dun_level *l_ptr = getfloor(wpos);

	if (!p_ptr || !zcave || !l_ptr || !in_palace(wpos)) return;

	for (i = 1; i < MAX_R_IDX; i++) {
		if (!r_info[i].name || r_info[i].level != lev) continue;
		if (!(r_info[i].flags7 & RF7_NAZGUL) && i != RI_SAURON && i != RI_MORGOTH) continue;
		if (p_ptr->r_killed[i] == 1) continue;
		if (r_info[i].cur_num >= r_info[i].max_num) continue;

		for (tries = 0; tries < 3000; tries++) {
			x = rand_int(l_ptr->wid - 4) + 2;
			y = rand_int(l_ptr->hgt - 4) + 2;
			if (!cave_empty_bold(zcave, y, x)) continue;
			if (place_monster_one(wpos, y, x, i, FALSE, FALSE, FALSE, 0, 0) == 0) break;
		}
		s_printf("PALACE: %s %s on level %d.\n", r_name + r_info[i].name, tries < 3000 ? "placed" : "NOT placed", lev);
	}
}
