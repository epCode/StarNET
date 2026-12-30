/* File: force.c */

/* StarNET: How the Force is learned.
 *
 * Nobody trains single techniques. Every technique sits in a holocron, and to
 * learn it costs skill points, once. From then on it belongs to the character
 * and grows with the character's level. The holocron goes dark.
 *
 * What is found in a temple is free (force_altar_*). Passive powers are only
 * found there, and each one costs a kyber crystal. See powers.c and temples.c.
 *
 * What a technique costs, who can learn it and at which level is decided in
 * lib/scpt/s_aux.lua (learn_cost, learn_reason), because the client needs the
 * same rules to show them. Its strength comes from lua_get_level(), which uses
 * force_curve() in common.c: it grows with every level since the character could
 * learn it, quickly at first and then slower.
 */

#define SERVER
#include "angband.h"

/* The skill trees, in the order of lib/scpt/spells.lua */
#define TREES		12
#define TREE_SABER	4
#define TREE_JEDI	10
#define TREE_SITH	11

/* Releasing minds comes for free with controlling them */
#define TWIN(s)		((s) == __lua_MTRELEASE)
/* The first technique that was added after the trees were given up */
#define FORCE_FIRST_NEW	77


/* ------------------------------ Who knows what ------------------------------ */

bool force_user(player_type *p_ptr) {
	switch (p_ptr->pclass) {
	case CLASS_JEDI: case CLASS_SITH: case CLASS_TEMPLE_GUARD: case CLASS_ADVENTURER: return(TRUE);
	}
	return(FALSE);
}

bool force_knows(player_type *p_ptr, int s) {
	if (s < 0 || s >= max_spells || s >= FORCE_BYTES * 8) return(FALSE);
	return((p_ptr->force_known[s / 8] & (1 << (s % 8))) != 0);
}
/* for the scripts */
s32b lua_force_knows(int Ind, int s) {
	if (Ind < 1 || !Players[Ind]) return(0);
	return(force_knows(Players[Ind], s) ? 1 : 0);
}
static void force_set(player_type *p_ptr, int s) {
	if (s < 0 || s >= max_spells || s >= FORCE_BYTES * 8) return;
	p_ptr->force_known[s / 8] |= (1 << (s % 8));
	if (s == __lua_MTCHARM && __lua_MTRELEASE < max_spells)
		p_ptr->force_known[__lua_MTRELEASE / 8] |= (1 << (__lua_MTRELEASE % 8));
}

/* What the scripts say */
static cptr force_reason(int Ind, int s, int free) {
	return(string_exec_lua(Ind, format(free ? "return learn_reason(%d, %d, %d)" : "return learn_reason(%d, %d)", Ind, s, free)));
}

#if 0 /* The side benefits of the trees are passive powers now */
/* How far has somebody come in a tree? The best technique you know of it counts,
 * and it can't be better than your level. Side benefits of a tree depend on this. */
static int force_tree(player_type *p_ptr, int tree) {
	int s, i, n = 0, rank, best = 0;

	for (s = 0; s < max_spells; s++) if (spell_school[s] == tree && !TWIN(s)) n++;
	if (!n) return(0);
	for (s = 0; s < max_spells; s++) {
		if (spell_school[s] != tree || TWIN(s) || !force_knows(p_ptr, s)) continue;
		rank = 0;
		for (i = 0; i < max_spells; i++)
			if (spell_school[i] == tree && !TWIN(i) && school_spells[i].skill_level <= school_spells[s].skill_level) rank++;
		if ((50 * rank) / n > best) best = (50 * rank) / n;
	}
	return(best > p_ptr->lev ? p_ptr->lev : best);
}
#endif

/* The trees aren't trained any more, but the rest of the game still asks for them. */
void force_refresh(int Ind) {
	player_type *p_ptr = Players[Ind];
	int t, skill, old, now;

	for (t = 0; t < TREES; t++) {
		if (t == TREE_SABER) continue; /* that is a weapon skill */
		skill = schools[t].skill;
		old = p_ptr->s_info[skill].value;
		now = 0;
		p_ptr->s_info[skill].base_value = 0;
		p_ptr->s_info[skill].mod = 0;
		p_ptr->s_info[skill].flags1 |= SKF1_HIDDEN;
		if (now == old) continue;
		p_ptr->s_info[skill].value = now;
		if (p_ptr->force_ready && now > old) msg_gained_abilities(Ind, old / 100, skill, old);
	}
	p_ptr->force_ready = 1;
}


/* ------------------------------ Holocrons ------------------------------ */

/* The techniques inside. Returns how many. */
int force_inside(object_type *o_ptr, int *list) {
	s16b x[9];
	int i, n = 0;

	if (o_ptr->tval != TV_BOOK) return(0);
	if (o_ptr->sval == SV_SPELLBOOK) {
		list[0] = o_ptr->pval;
		return(1);
	}
	if (!is_custom_tome(o_ptr->sval)) return(0);
	x[0] = o_ptr->xtra1; x[1] = o_ptr->xtra2; x[2] = o_ptr->xtra3; x[3] = o_ptr->xtra4; x[4] = o_ptr->xtra5;
	x[5] = o_ptr->xtra6; x[6] = o_ptr->xtra7; x[7] = o_ptr->xtra8; x[8] = o_ptr->xtra9;
	for (i = 0; i < 9 && n < FORCE_GREAT_MAX; i++) if (x[i] > 0 && x[i] <= max_spells) list[n++] = x[i] - 1;
	return(n);
}

/* Put these techniques into a holocron: one makes a normal one, more make a Great Holocron */
static void force_fill(object_type *o_ptr, int *list, int n) {
	int old = o_ptr->sval;

	o_ptr->tval = TV_BOOK;
	o_ptr->xtra1 = o_ptr->xtra2 = o_ptr->xtra3 = o_ptr->xtra4 = o_ptr->xtra5 = 0;
	o_ptr->xtra6 = o_ptr->xtra7 = o_ptr->xtra8 = o_ptr->xtra9 = 0;
	o_ptr->pval = 0;
	if (n > 1) {
		o_ptr->sval = SV_GREAT_HOLOCRON;
		o_ptr->bpval = n;
		o_ptr->xtra1 = list[0] + 1;
		o_ptr->xtra2 = list[1] + 1;
		if (n > 2) o_ptr->xtra3 = list[2] + 1;
	} else {
		o_ptr->sval = SV_SPELLBOOK;
		o_ptr->bpval = 0;
		o_ptr->pval = list[0];
	}
	if (o_ptr->sval != old || !o_ptr->k_idx) o_ptr->k_idx = lookup_kind(o_ptr->tval, o_ptr->sval);
	o_ptr->weight = k_info[o_ptr->k_idx].weight;
}

/* From which level on can somebody learn (some of) it? */
int force_min_level(object_type *o_ptr) {
	int list[FORCE_GREAT_MAX], n = force_inside(o_ptr, list), i, l, best = 0;

	for (i = 0; i < n; i++) {
		l = (school_spells[list[i]].skill_level + 1) / 2;
		if (!best || l < best) best = l;
	}
	return(best ? best : 1);
}

/* Pick a technique that isn't in the list yet.
 * place: 0 = found somewhere, 1 = in a shop, 2 = in a Jedi temple, 3 = in a Sith temple */
static int force_pick(int level, int place, int *list, int n) {
	int s, i, b, side = -1, w[FORCE_BYTES * 8], total = 0, max;

	/* What lies in a temple? Mostly what its owners taught, but not always */
	if (place >= 2) {
		i = rand_int(100);
		side = i < 45 ? place - 1 : (i < 80 ? 0 : 4 - place);
		max = level + 12 > 18 ? level + 12 : 18;
	} else if (place == 1) max = level;
	else max = level + 8 > FORCE_FIND_MIN ? level + 8 : FORCE_FIND_MIN;

	for (s = 0; s < max_spells && s < FORCE_BYTES * 8; s++) {
		w[s] = 0;
		b = school_spells[s].skill_level;
		if (TWIN(s) || b > max || force_kind(s)) continue;
		for (i = 0; i < n; i++) if (list[i] == s) break;
		if (i < n) continue;
		if (place >= 2) {
			if (b < FORCE_FIND_MIN || force_side(s) != side) continue;
			w[s] = b - 6; /* the stronger ones are what people hid there */
		} else if (place == 1) w[s] = 1;
		else w[s] = b <= FORCE_SHOP_MAX ? 1 : 4; /* shops have the simple ones */
		total += w[s];
	}
	if (!total) return(0);
	i = rand_int(total);
	for (s = 0; s < max_spells && s < FORCE_BYTES * 8; s++) if ((i -= w[s]) < 0) return(s);
	return(0);
}

/* Decide what is inside of a holocron that has just been made */
void force_holocron(object_type *o_ptr, int level, int place) {
	int list[FORCE_GREAT_MAX], n = 0, want = 1;

	if (o_ptr->sval != SV_SPELLBOOK && place != 1) want = magik(75) ? 2 : 3;
	while (n < want) {
		list[n] = force_pick(level, place, list, n);
		n++;
	}
	force_fill(o_ptr, list, n);
	o_ptr->name2 = o_ptr->name2b = 0;
	o_ptr->level = force_min_level(o_ptr);
}


/* ------------------------------ Learning ------------------------------ */

/* Now the character knows it */
static void force_teach(int Ind, int s) {
	player_type *p_ptr = Players[Ind];

	force_set(p_ptr, s);
	force_refresh(Ind);
	Send_force(Ind);
	p_ptr->update |= (PU_BONUS | PU_HP | PU_MANA);
	p_ptr->redraw |= PR_SKILLS;
}

/* Ask for the next technique in this holocron that can be learned */
static void force_offer(int Ind, object_type *o_ptr, int from) {
	player_type *p_ptr = Players[Ind];
	int list[FORCE_GREAT_MAX], n = force_inside(o_ptr, list), i;
	char why[MAX_CHARS_WIDE];

	for (i = from; i < n; i++) {
		strncpy(why, string_exec_lua(Ind, format("return learn_reason(%d, %d)", Ind, list[i])), MAX_CHARS_WIDE - 1);
		why[MAX_CHARS_WIDE - 1] = 0;
		if (why[0]) {
			if (!from) msg_format(Ind, "\377y%s\377w: %s", school_spells[list[i]].name, why);
			continue;
		}
		p_ptr->force_ask = list[i];
		Send_request_cfr(Ind, RID_LEARN, format("Learn %s for %d of your %d skill points?", school_spells[list[i]].name,
		    (int)exec_lua(Ind, format("return learn_cost(%d, %d)", Ind, list[i])), p_ptr->skill_points), 1);
		return;
	}
}

/* 'r' on a holocron */
void force_read(int Ind, int item) {
	object_type *o_ptr;

	if (!get_inven_item(Ind, item, &o_ptr) || o_ptr->tval != TV_BOOK) return;
	if (!force_user(Players[Ind])) {
		msg_print(Ind, "The holocron stays dark in your hands. Only those who can use the Force can open it.");
		return;
	}
	if (!can_use_verbose(Ind, o_ptr)) return;
	force_offer(Ind, o_ptr, 0);
}

/* ------------------------------ In a temple ------------------------------ */

/* How rare is a passive among the others of its level? */
static int passive_weight(int s) {
	if (!strcmp(school_spells[s].name, "Blur")) return(1);
	if (!strcmp(school_spells[s].name, "Natural Speed")) return(6);
	return(20);
}

/* Which technique or passive does this player find on this floor? -1 = he knows all that there could be.
 * It is always something that he can learn some day and doesn't know yet. (See ALTAR_ in temples.c)
 * The deeper, the better: a technique has a base level from half the floor up to ten more than the floor,
 * a passive is found on the floors around its own base level. */
int force_altar_pick(int Ind, int lev, bool sith, bool pass) {
	int s, b, tries, lo, hi, total, w[FORCE_BYTES * 8], i, free;

	for (tries = 0; tries < 6; tries++) {
		if (pass) {
			/* Low ones don't lie on deep floors, unless there is nothing else left for him */
			static const int down[6] = { 6, 15, 6, 15, 200, 200 }, when[6] = { 1, 1, 2, 2, 1, 2 };

			free = when[tries];
			lo = lev - down[tries];
			hi = lev + 4;
		} else {
			/* First those that he can learn right now, then those for later */
			free = tries < 3 ? 1 : 2;
			lo = tries % 3 == 0 ? lev / 2 : (tries % 3 == 1 ? lev / 4 : 0);
			hi = lev + 10;
		}
		total = 0;
		for (s = 0; s < max_spells && s < FORCE_BYTES * 8; s++) {
			w[s] = 0;
			b = school_spells[s].skill_level;
			if (TWIN(s) || force_kind(s) != (pass ? 2 : 0) || b < lo || b > hi) continue;
			/* What the others taught is not here */
			if (force_side(s) == (sith ? 1 : 2)) continue;
			if (force_reason(Ind, s, free)[0]) continue;
			w[s] = pass ? passive_weight(s) : 5 + b;
			total += w[s];
		}
		if (!total) continue;
		i = rand_int(total);
		for (s = 0; s < max_spells && s < FORCE_BYTES * 8; s++) if ((i -= w[s]) < 0) return(s);
	}
	return(-1);
}

/* Is that what lies there something for him? "" = yes */
cptr force_altar_reason(int Ind, int s) {
	return(force_reason(Ind, s, 1));
}

void force_altar_learn(int Ind, int s) {
	msg_format(Ind, "\374\377GYou have learned %s!", school_spells[s].name);
	if (force_kind(s) == 2) msg_print(Ind, "It is a part of you now. ('\377om\377w' shows all your passive powers)");
	s_printf("FORCE_TEMPLE: %s (%d) learned %s.\n", Players[Ind]->name, Players[Ind]->lev, school_spells[s].name);
#ifdef USE_SOUND_2010
	sound(Ind, "force_sense", NULL, SFX_TYPE_COMMAND, FALSE);
#endif
	force_teach(Ind, s);
}


/* ------------------------------ Holocrons from shops and loot ------------------------------ */

/* The answer */
void force_confirm(int Ind, bool yes) {
	player_type *p_ptr = Players[Ind];
	int list[FORCE_GREAT_MAX], n = 0, i, j = 0, s = p_ptr->force_ask, cost;
	object_type *o_ptr = NULL, forge;

	/* Where is it? */
	for (i = 0; i < INVEN_PACK; i++) {
		o_ptr = &p_ptr->inventory[i];
		if (o_ptr->tval != TV_BOOK) continue;
		n = force_inside(o_ptr, list);
		for (j = 0; j < n; j++) if (list[j] == s) break;
		if (j < n) break;
	}
	if (i == INVEN_PACK) return;

	if (!yes) {
		/* Maybe the next one in it? */
		force_offer(Ind, o_ptr, j + 1);
		return;
	}
	if (p_ptr->ghost || p_ptr->death) return;
	if (string_exec_lua(Ind, format("return learn_reason(%d, %d)", Ind, s))[0]) return;

	cost = exec_lua(Ind, format("return learn_cost(%d, %d)", Ind, s));
	p_ptr->skill_points -= cost;
	p_ptr->force_spent += cost;
	/* This is for good: '/undoskills' can't go back before it */
	memcpy(p_ptr->s_info_old, p_ptr->s_info, MAX_SKILLS * sizeof(skill_player));
	p_ptr->skill_points_old = p_ptr->skill_points;
	p_ptr->reskill_possible |= RESKILL_F_UNDO;
	Send_skill_points(Ind);

	p_ptr->energy -= level_speed(&p_ptr->wpos);
	msg_format(Ind, "\374\377GYou have learned %s!", school_spells[s].name);
	s_printf("FORCE_LEARN: %s (%d) learned %s for %d.\n", p_ptr->name, p_ptr->lev, school_spells[s].name, cost);
	force_teach(Ind, s);
#ifdef USE_SOUND_2010
	sound(Ind, "force_sense", NULL, SFX_TYPE_COMMAND, FALSE);
#endif

	/* It gives everything away only once */
	if (n > 1) {
		forge = *o_ptr;
		forge.number = 1;
		for (; j < n - 1; j++) list[j] = list[j + 1];
		n--;
	}
	else n = 0;
	inven_item_increase(Ind, i, -1);
	inven_item_describe(Ind, i);
	inven_item_optimize(Ind, i);
	if (n) {
		force_fill(&forge, list, n);
		i = inven_carry(Ind, &forge);
		if (i >= 0) {
			inven_item_describe(Ind, i);
			force_offer(Ind, &p_ptr->inventory[i], 0);
		}
	} else msg_print(Ind, "The holocron goes dark.");
	p_ptr->window |= PW_INVEN;
	handle_stuff(Ind);
}

/* A dungeon master may know everything that his class can know */
void force_learn_all(int Ind) {
	player_type *p_ptr = Players[Ind];
	int s, old = p_ptr->lev, sp = p_ptr->skill_points;

	p_ptr->lev = 99;
	p_ptr->skill_points = 10000;
	for (s = 0; s < max_spells; s++) if (!force_reason(Ind, s, 2)[0]) force_set(p_ptr, s);
	p_ptr->forms = (1 << FORMS) - 2;
	p_ptr->lev = old;
	p_ptr->skill_points = sp;
	force_teach(Ind, -1);
}

/* '/holo <technique>[, <technique>..]': A dungeon master makes a holocron */
void force_make(int Ind, char *names) {
	int list[FORCE_GREAT_MAX], n = 0, s, found;
	char *c = names, *next;
	object_type forge;

	while (c && n < FORCE_GREAT_MAX) {
		if ((next = strchr(c, ','))) *next++ = 0;
		while (*c == ' ') c++;
		found = -1;
		for (s = 0; s < max_spells && *c; s++) if (!TWIN(s)) {
			if (force_kind(s)) continue; /* passives don't come in holocrons that can be carried */
			if (!strcasecmp(school_spells[s].name, c)) { found = s; break; }
			if (found == -1 && !strncasecmp(school_spells[s].name, c, strlen(c))) found = s;
		}
		if (found != -1) list[n++] = found;
		else msg_format(Ind, "There is no technique called '%s'.", c);
		c = next;
	}
	if (!n) return;
	invcopy(&forge, lookup_kind(TV_BOOK, SV_SPELLBOOK));
	forge.number = 1;
	force_fill(&forge, list, n);
	forge.level = force_min_level(&forge);
	object_known(&forge);
	s = inven_carry(Ind, &forge);
	if (s >= 0) inven_item_describe(Ind, s);
}

/* What everybody was taught before the game begins */
void force_birth(player_type *p_ptr) {
	switch (p_ptr->pclass) {
	case CLASS_JEDI: force_set(p_ptr, 0); force_set(p_ptr, 46); force_set(p_ptr, 32); break; /* Force Push, Force Barrier, Ignite */
	case CLASS_TEMPLE_GUARD: force_set(p_ptr, 46); force_set(p_ptr, 32); break; /* Force Barrier, Ignite */
	case CLASS_SITH: force_set(p_ptr, 52); force_set(p_ptr, 63); force_set(p_ptr, 32); break; /* Shock, Fury, Ignite */
	}
	/* They see with the Force */
	if (p_ptr->prace == RACE_MIRALUKA && force_user(p_ptr)) force_set(p_ptr, 24); /* Sense Presence */
}


/* ------------------------------ Attacking by itself ------------------------------ */

/* '/arf <technique>' */
void force_auto_command(int Ind, cptr name) {
	player_type *p_ptr = Players[Ind];
	int s, len = strlen(name), found = -1;

	if (!name[0] || !strcmp(name, "-")) {
		p_ptr->force_auto = 0;
		Send_force(Ind);
		msg_print(Ind, "You no longer use the Force by yourself when an enemy is next to you.");
		return;
	}
	for (s = 0; s < max_spells; s++) {
		if (!force_knows(p_ptr, s) || force_kind(s)) continue;
		if (!strcasecmp(school_spells[s].name, name)) { found = s; break; }
		if (found == -1 && !strncasecmp(school_spells[s].name, name, len)) found = s;
	}
	if (found == -1) {
		msg_print(Ind, "\377yYou don't know a technique with that name.");
		return;
	}
	if (!exec_lua(Ind, format("return get_spell_ftk(%d)", found))) {
		msg_format(Ind, "\377y%s is not an attack.", school_spells[found].name);
		return;
	}
	p_ptr->force_auto = found + 1;
	Send_force(Ind);
	msg_format(Ind, "From now on you use \377B%s\377w by yourself when an enemy is next to you.", school_spells[found].name);
	msg_print(Ind, "When your energy runs out, you use your weapon.");
}

/* Returns TRUE if it was used (or tried) */
bool force_auto_attack(int Ind) {
	player_type *p_ptr = Players[Ind];
	int s = p_ptr->force_auto - 1;

	if (s < 0 || !force_knows(p_ptr, s)) return(FALSE);
	if (!target_able(Ind, p_ptr->target_who)) return(FALSE);
	/* out of energy, confused.. */
	if (exec_lua(Ind, format("return test_school_spell(%d, %d, -1)", Ind, s))) return(FALSE);
	cast_school_spell(Ind, -1, s, 5, -1, 0);
	return(TRUE);
}

/* Force Toss: Who gets it? */
void force_toss(int Ind, int max_weight) {
	player_type *p_ptr = Players[Ind];
	int i, n = 0, who = 0;

	/* (players are aimed at with negative numbers) */
	for (i = 1; i <= NumPlayers; i++) if (i != Ind && i == 0 - p_ptr->target_who) who = i;
	if (!who && p_ptr->party) {
		for (i = 1; i <= NumPlayers; i++) if (i != Ind && Players[i]->party == p_ptr->party) { who = i; n++; }
		if (n != 1) who = 0;
	}
	if (!who) {
		msg_print(Ind, "\377yWho should get it? Aim at another player first.");
		return;
	}
	telekinesis(Ind, &p_ptr->inventory[0], max_weight);
	p_ptr->force_toss_id = Players[who]->id;
}


/* ------------------------------ Characters from before ------------------------------ */

/* Holocrons used to hold a whole tree, or a handful of techniques */
static const signed char old_books[9][9] = {
	{ 0, 9, 24, 46, 39, 32, -1 },		/* Padawan */
	{ 52, 58, 63, 9, 24, 32, -1 },		/* Acolyte */
	{ 32, 33, 46, 34, 0, 47, -1 },		/* Temple Guard */
	{ 33, 34, 35, 36, 9, 13, 12, -1 },	/* Duelist */
	{ 24, 25, 26, 27, 28, 32, 3, 9, 10 },	/* Wayfinder */
	{ 40, 38, 42, 47, 48, 15, 16, 24, -1 },	/* Consular */
	{ 55, 60, 59, 64, 65, 18, 13, -1 },	/* Inquisitor */
	{ 15, 16, 20, 21, 22, 23, 9, -1 },	/* Negotiator */
	{ 2, 7, 5, 12, 8, 4, -1 }		/* War */
};

/* What was in the holocron that has just been loaded? */
static int was_in[9 * 2], was_num = 0;

/* An item from an old save file: Turn it into what it would be now. */
void force_old_item(object_type *o_ptr) {
	int i, s, list[9 * 2], n = 0;

	was_num = 0;
	if (o_ptr->tval != TV_BOOK) return;

	if (o_ptr->sval == SV_SPELLBOOK) list[n++] = o_ptr->pval;
	else if (is_custom_tome(o_ptr->sval)) {
		o_ptr->sval = SV_GREAT_HOLOCRON;
		n = force_inside(o_ptr, list);
	} else if (o_ptr->sval < TREES) {
		for (s = 0; s < max_spells && n < 9; s++) if (spell_school[s] == o_ptr->sval && s < FORCE_FIRST_NEW) list[n++] = s;
	} else if (o_ptr->sval >= 50 && o_ptr->sval <= 58) {
		for (i = 0; i < 9; i++) if (old_books[o_ptr->sval - 50][i] >= 0) list[n++] = old_books[o_ptr->sval - 50][i];
	}
	if (!n) list[n++] = force_pick(5, 1, NULL, 0);

	for (i = 0; i < n; i++) was_in[i] = list[i];
	was_num = n;

	/* From now on it holds one of them, or up to three if somebody put those in himself */
	if (!is_custom_tome(o_ptr->sval)) n = 1;
	force_fill(o_ptr, list, n);
	o_ptr->name2 = o_ptr->name2b = 0;
	o_ptr->level = force_min_level(o_ptr);
	o_ptr->k_idx = lookup_kind(o_ptr->tval, o_ptr->sval);
}

/* Could this character use it, back when the trees were trained? */
static bool force_old_use(player_type *p_ptr, int s) {
	int tree = spell_school[s], b = school_spells[s].skill_level;

	if (!force_user(p_ptr)) return(FALSE);
	/* these started at 1 */
	if (tree == TREE_JEDI || tree == TREE_SITH) b = b == 20 ? 1 : (b == 30 ? 10 : (b == 36 ? 18 : 28));
	return(p_ptr->s_info[schools[tree].skill].value >= b * 1000);
}

/* A character from an old save file carries this. Learn everything that he could use from it.
 * Returns TRUE if the holocron is gone after that. */
bool force_old_carried(player_type *p_ptr) {
	int i, n = 0;

	for (i = 0; i < was_num; i++) if (force_old_use(p_ptr, was_in[i])) {
		force_set(p_ptr, was_in[i]);
		n++;
	}
	return(n > 0);
}

/* There are only two kinds of guns now, pistols and rifles */
static void guns_old_character(player_type *p_ptr) {
	static const int gone[2] = { SKILL_HEAVY, SKILL_SNIPER };
	skill_player *s_ptr;
	s32b v = 0, m = 0, points;
	int i;

	for (i = 0; i < 2; i++) {
		s_ptr = &p_ptr->s_info[gone[i]];
		if (s_ptr->mod && s_ptr->value > s_ptr->base_value) p_ptr->skill_points += (s_ptr->value - s_ptr->base_value + s_ptr->mod - 1) / s_ptr->mod;
		s_ptr->value = s_ptr->base_value = 0;
		s_ptr->mod = 0;
		s_ptr->flags1 |= SKF1_HIDDEN;
	}
	/* Many learn to use rifles faster than before */
	compute_skills(p_ptr, &v, &m, SKILL_RIFLE);
	s_ptr = &p_ptr->s_info[SKILL_RIFLE];
	points = s_ptr->mod && s_ptr->value > s_ptr->base_value ? (s_ptr->value - s_ptr->base_value + s_ptr->mod - 1) / s_ptr->mod : 0;
	if (v < s_ptr->base_value) v = s_ptr->base_value;
	if (m < s_ptr->mod) m = s_ptr->mod;
	s_ptr->base_value = v;
	s_ptr->mod = m;
	s_ptr->value = v + points * m;
	if (s_ptr->value > SKILL_MAX) s_ptr->value = SKILL_MAX;
}

/* Before there were passives and forms (save files older than 4.9.25):
 * The four old Forms were techniques of the Force, and everything cost much more. */
void force_old_prices(player_type *p_ptr) {
	static const int old[4][2] = { { 33, FORM_SHIICHO }, { 35, FORM_SORESU }, { 36, FORM_ATARU }, { 37, FORM_DJEMSO } };
	int i, s, now = 0, c;

	for (i = 0; i < 4; i++) {
		if (!(p_ptr->force_known[old[i][0] / 8] & (1 << (old[i][0] % 8)))) continue;
		p_ptr->forms |= 1 << old[i][1];
		p_ptr->force_known[old[i][0] / 8] &= ~(1 << (old[i][0] % 8));
	}
	for (s = 0; s < max_spells && s < FORCE_BYTES * 8; s++) {
		if (!force_knows(p_ptr, s) || TWIN(s) || force_kind(s) == 2) continue;
		c = 1 + school_spells[s].skill_level / 20;
		if (p_ptr->pclass == CLASS_TEMPLE_GUARD) c = (c * 3 + 1) / 2;
		if (p_ptr->pclass == CLASS_ADVENTURER) c *= 2;
		now += c;
	}
	if (now >= p_ptr->force_spent) return;
	p_ptr->skill_points += p_ptr->force_spent - now;
	p_ptr->skill_points_old += p_ptr->force_spent - now;
	p_ptr->force_spent = now;
}

/* The trees are gone: Give the points back. */
void force_old_character(player_type *p_ptr) {
	int t, skill, base, max;
	s32b v;

	for (t = 0; t < TREES; t++) {
		if (t == TREE_SABER) continue;
		skill = schools[t].skill;
		base = p_ptr->s_info[skill].base_value;
		if (t == TREE_JEDI || t == TREE_SITH) base = 1000; /* a gift when he became a Master */
		v = p_ptr->s_info[skill].value - base;
		if (v > 0 && p_ptr->s_info[skill].mod) p_ptr->skill_points += (v + p_ptr->s_info[skill].mod - 1) / p_ptr->s_info[skill].mod;
		p_ptr->s_info[skill].value = p_ptr->s_info[skill].base_value = 0;
		p_ptr->s_info[skill].mod = 0;
		p_ptr->s_info[skill].flags1 |= SKF1_HIDDEN;
	}
	guns_old_character(p_ptr);
	max = (p_ptr->max_plv - 1) * SKILL_NB_BASE;
	if (p_ptr->skill_points > max) p_ptr->skill_points = max;
	memcpy(p_ptr->s_info_old, p_ptr->s_info, MAX_SKILLS * sizeof(skill_player));
	p_ptr->skill_points_old = p_ptr->skill_points;
}
