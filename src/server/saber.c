/* File: saber.c
 *
 * StarNET: a lightsaber that was thrown (Saber Throw) and flies on its own.
 *
 * It leaves the hand towards the target and goes on past it, until it reaches a
 * wall or the end of its range. Then it turns around and comes back in a slight
 * curve, to wherever its owner is by now. It spins all the way and cuts everyone
 * it passes, once on the way out and once more on the way back.
 *
 * The target takes one and a half normal strikes with this lightsaber, everybody
 * else half of that.
 *
 * It always flies at the same speed, so how long it takes depends on how far it
 * goes. How far it can go depends on the power of the technique, see f_saber.lua.
 * Until the lightsaber is back it can neither be thrown again nor be fought with, and
 * its owner cannot block, parry or deflect anything.
 *
 * The item itself never leaves its equipment slot, so nothing can get lost if the
 * player leaves the floor, dies or disconnects meanwhile.
 */

#define SERVER

#include "angband.h"
#include <math.h>

/* Speed in grids per second. The longest way out and back, 36 grids, takes half a second. */
#define SABER_SPEED	72.0
/* Damage in percent of a normal strike */
#define SABER_DAM_TARGET	150
#define SABER_DAM_FAR	200	/* with a long-flight cell in it, see ownsaber.c */
#define SABER_DAM_OTHERS	75
/* A long-flight cell brings it so many squares farther */
#define SABER_FAR	4
/* How hot the blade is for bushes, webs and things on the floor */
#define SABER_HEAT		100
/* Paranoia: It is back after so many seconds, no matter what */
#define SABER_MAX_TIME	3
/* It turns by an eighth every so many frames */
#define SABER_SPIN	2
/* The curve on the way back: one grid sideways for so many grids of distance, up to a maximum */
#define SABER_CURVE	8.0
#define SABER_CURVE_MAX	2.0


/* Is this player's lightsaber in the air right now? */
bool saber_in_air(int Ind) {
	return(Players[Ind]->saber.slot != 0);
}

/* Tell him, but only once for each throw */
void saber_in_air_msg(int Ind) {
	saber_flight *s = &Players[Ind]->saber;

	if (s->told) return;
	s->told = TRUE;
	msg_print(Ind, "\377yYour lightsaber is still in the air.");
}

/* Is the weapon that he would hit with in the air? With a weapon in each hand he can go on fighting with the other one. */
bool saber_cannot_hit(int Ind) {
	player_type *p_ptr = Players[Ind];
	bool main_hand, other_hand;

	if (!p_ptr->saber.slot) return(FALSE);

	main_hand = is_melee_item(p_ptr->inventory[INVEN_WIELD].tval);
	other_hand = (p_ptr->inventory[INVEN_ARM].tval && p_ptr->inventory[INVEN_ARM].tval != TV_SHIELD);
	if (p_ptr->saber2.slot) return(TRUE);
	if (p_ptr->dual_mode && main_hand && other_hand) return(FALSE);

	return(p_ptr->saber.slot == ((p_ptr->dual_mode && !main_hand && other_hand) ? INVEN_ARM : INVEN_WIELD));
}


/* Show the lightsaber on a grid, or nowhere if y is 0, and clean up where it was before */
static void saber_show(int Ind, int y, int x) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	int i, dispy, dispx;
	char ch = "|/-\\"[(s->frame / SABER_SPIN) % 4];

	if (s->shown_y && (s->shown_y != y || s->shown_x != x)) everyone_lite_spot(&s->wpos, s->shown_y, s->shown_x);

	/* Never on top of its owner */
	if (y == p_ptr->py && x == p_ptr->px) y = 0;

	s->shown_y = y;
	s->shown_x = x;
	if (!y) return;

	for (i = 1; i <= NumPlayers; i++) {
		p_ptr = Players[i]; /* panel_contains() needs this name */

		if (p_ptr->conn == NOT_CONNECTED) continue;
		if (!inarea(&p_ptr->wpos, &s->wpos)) continue;
		if (p_ptr->blind) continue;
		if (!panel_contains(y, x)) continue;
		if (!player_has_los_bold(i, y, x)) continue;

		dispx = x - p_ptr->panel_col_prt;
		dispy = y - p_ptr->panel_row_prt;

		p_ptr->scr_info[dispy][dispx].c = ch;
		p_ptr->scr_info[dispy][dispx].a = s->attr;
#ifdef GRAPHICS_BG_MASK
		Send_char(i, dispx, dispy, s->attr, ch, 0, 0);
#else
		Send_char(i, dispx, dispy, s->attr, ch);
#endif
	}
}

/* Orbiting Blade: how far away does it circle? (Grids are higher than wide) */
#define ORBIT_Y	2.0
#define ORBIT_X	3.0
/* Everybody can be cut again after so many frames: twice a second */
#define ORBIT_AGAIN	(cfg.fps / 2)

/* It is back in the hand */
static void saber_catch(int Ind) {
	saber_show(Ind, 0, 0);
	Players[Ind]->saber.slot = 0;
}

/* Cut everything on a grid. Returns FALSE if the player is gone after that. */
static bool saber_cut(int Ind, int y, int x, bool items) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	struct worldpos wpos = s->wpos;
	cave_type **zcave = getcave(&wpos);
	char attacker[80];
	int flg = PROJECT_NORF | PROJECT_NODF | PROJECT_NODO | PROJECT_JUMP | PROJECT_HIDE;
	int i, m_idx, dam;

	if (!zcave) return(FALSE);
	strcpy(attacker, s->attacker);

	/* The hot blade burns bushes, webs and things on the floor */
	(void)project(0 - Ind, 0, &wpos, y, x, SABER_HEAT, GF_PLASMA, flg | PROJECT_GRID | (items ? PROJECT_ITEM : 0), attacker);
	if (Ind > NumPlayers || Players[Ind] != p_ptr) return(FALSE);

	/* Everyone only once in each direction, even if they walk along with it */
	m_idx = zcave[y][x].m_idx;
	if (!m_idx || (m_idx < 0 && !check_hostile(Ind, 0 - m_idx))) return(TRUE);
	for (i = 0; i < s->hits; i++) if (s->hit[i] == m_idx) return(TRUE);
	if (s->hits < SABER_MAX_HITS) s->hit[s->hits++] = m_idx;

	/* Thrown without a target: The first one in its way is the target */
	if (!s->target) s->target = m_idx;

#ifdef USE_SOUND_2010
	if (p_ptr->sfx_combat) sound(Ind, saber_sfx(&p_ptr->inventory[s->slot], "hit"), NULL, SFX_TYPE_ATTACK, FALSE);
#endif

	dam = (normal_strike_dam(Ind, s->slot, m_idx) * (m_idx == s->target ? (own_saber_flies_far(&p_ptr->inventory[s->slot]) ? SABER_DAM_FAR : SABER_DAM_TARGET) : SABER_DAM_OTHERS)) / 100;

	/* WRAITHFORM reduces damage/effect */
	if (p_ptr->tim_wraith) dam = divide_spell_damage(dam, 2, GF_MISSILE);

	/* This type of damage is purely physical, nobody resists it */
	(void)project(0 - Ind, 0, &wpos, y, x, dam, GF_MISSILE, flg | PROJECT_KILL, attacker);

	/* Somebody may have died or left, so that the players have new numbers now */
	return(Ind <= NumPlayers && Players[Ind] == p_ptr);
}

/* Where the curve is at t (0 = turning point, 1 = back at the player) */
static void saber_curve(saber_flight *s, player_type *p_ptr, double t, double *y, double *x) {
	double u = 1.0 - t;

	*y = u * u * s->turn_y + 2.0 * u * t * s->curve_y + t * t * p_ptr->py;
	*x = u * u * s->turn_x + 2.0 * u * t * s->curve_x + t * t * p_ptr->px;
}

/* Nothing in the way of the curve? */
static bool saber_curve_free(saber_flight *s, player_type *p_ptr, cave_type **zcave) {
	double fy, fx;
	int i, y, x;

	for (i = 1; i < 64; i++) {
		saber_curve(s, p_ptr, i / 64.0, &fy, &fx);
		y = (int)floor(fy + 0.5);
		x = (int)floor(fx + 0.5);
		if (y == s->turn_y && x == s->turn_x) continue;
		if (y == p_ptr->py && x == p_ptr->px) continue;
		if (!in_bounds(y, x) || !cave_contact(zcave, y, x)) return(FALSE);
	}
	return(TRUE);
}

/* It reached a wall or the end of its range: Find a way back */
static void saber_turn(int Ind, cave_type **zcave) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	double dy, dx, len, bend, side;

#ifdef USE_SOUND_2010
	sound(Ind, saber_sfx(&p_ptr->inventory[s->slot], "return"), NULL, SFX_TYPE_COMMAND, FALSE);
#endif

	s->back = TRUE;
	s->t = 0.0;
	s->hits = 0; /* on the way back everyone can be hit once more */

	/* It could not even leave the hand */
	if (!s->num) {
		s->retrace = TRUE;
		return;
	}

	s->turn_y = s->way_y[s->num - 1];
	s->turn_x = s->way_x[s->num - 1];
	s->y = s->fy = s->turn_y;
	s->x = s->fx = s->turn_x;

	dy = s->turn_y - p_ptr->py;
	dx = s->turn_x - p_ptr->px;
	len = sqrt(dy * dy + dx * dx);

	/* Curve to the right of the thrower. If there is a wall, then flatter, then to the left, then straight. */
	if (len >= 2.0) {
		int tries;

		/* (the second one of two goes to the left first) */
		for (tries = 0, side = s->left ? -1.0 : 1.0; tries < 2; tries++, side = -side) {
			bend = len / SABER_CURVE;
			if (bend > SABER_CURVE_MAX) bend = SABER_CURVE_MAX;
			if (bend < 0.6) bend = 0.6;
			for (; bend >= 0.5; bend -= 0.5) {
				/* The middle of the curve is half as far out as this point.
				   Grids are higher than wide, so sideways it needs a bit more to look the same. */
				s->curve_y = p_ptr->py + dy / 2.0 + side * 2.0 * bend * dx / len;
				s->curve_x = p_ptr->px + dx / 2.0 - side * 3.0 * bend * dy / len;
				if (saber_curve_free(s, p_ptr, zcave)) return;
			}
		}
	}
	s->curve_y = p_ptr->py + dy / 2.0;
	s->curve_x = p_ptr->px + dx / 2.0;
	if (!saber_curve_free(s, p_ptr, zcave)) s->retrace = TRUE;
}

/* True distance between two points */
static double saber_dist(double y1, double x1, double y2, double x2) {
	return(sqrt((y2 - y1) * (y2 - y1) + (x2 - x1) * (x2 - x1)));
}

/* On the way out. Returns FALSE if the player is gone. */
static bool saber_fly_out(int Ind, cave_type **zcave) {
	saber_flight *s = &Players[Ind]->saber;
	int i, y, x;
	double step;

	while (s->pos < s->num) {
		i = s->pos;
		y = s->way_y[i];
		x = s->way_x[i];
		step = i ? saber_dist(s->way_y[i - 1], s->way_x[i - 1], y, x) : saber_dist(s->from_y, s->from_x, y, x);
		if (step > s->go) return(TRUE);
		s->go -= step;
		s->pos++;

		/* Things on the floor get hit too, but not what has just been dropped by its victims */
		if (!saber_cut(Ind, y, x, s->way_item[i] && zcave[y][x].o_idx == s->way_item[i])) return(FALSE);
	}
	return(TRUE);
}

/* On the way back along the curve. Returns FALSE if the player is gone. */
static bool saber_fly_curve(int Ind, cave_type **zcave) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	double fy, fx, step, tiny;
	int y, x;

	/* Tiny steps of about a fifth of a grid */
	tiny = 0.2 / (1.0 + saber_dist(s->turn_y, s->turn_x, p_ptr->py, p_ptr->px));

	while (s->t < 1.0) {
		saber_curve(s, p_ptr, s->t + tiny < 1.0 ? s->t + tiny : 1.0, &fy, &fx);
		step = saber_dist(s->fy, s->fx, fy, fx);
		if (step > s->go) return(TRUE);
		s->go -= step;
		s->t += tiny;
		s->fy = fy;
		s->fx = fx;

		y = (int)floor(fy + 0.5);
		x = (int)floor(fx + 0.5);
		if (y == s->y && x == s->x) continue;

		/* Caught */
		if (y == p_ptr->py && x == p_ptr->px) {
			s->t = 1.0;
			break;
		}

		/* The player went around a corner: Go back the way it came, that one is always free */
		if (!in_bounds(y, x) || !cave_contact(zcave, y, x)) {
			step = saber_dist(s->from_y, s->from_x, s->y, s->x);
			while (s->pos > 0 && saber_dist(s->from_y, s->from_x, s->way_y[s->pos - 1], s->way_x[s->pos - 1]) > step) s->pos--;
			s->retrace = TRUE;
			return(TRUE);
		}

		s->y = y;
		s->x = x;
		if (!saber_cut(Ind, y, x, FALSE)) return(FALSE);
	}
	return(TRUE);
}

/* On the way back exactly along the way it came. Returns FALSE if the player is gone. */
static bool saber_fly_retrace(int Ind) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	int i;
	double step;

	/* s->pos is the number of grids from the hand up to where it is now */
	while (s->pos > 0) {
		i = s->pos - 1;
		step = i ? saber_dist(s->way_y[i], s->way_x[i], s->way_y[i - 1], s->way_x[i - 1]) : saber_dist(s->way_y[0], s->way_x[0], s->from_y, s->from_x);
		if (step > s->go) return(TRUE);
		s->go -= step;
		s->pos--;
		if (!s->pos || (s->way_y[i - 1] == p_ptr->py && s->way_x[i - 1] == p_ptr->px)) {
			s->pos = 0;
			break;
		}
		if (!saber_cut(Ind, s->way_y[i - 1], s->way_x[i - 1], FALSE)) return(FALSE);
	}
	return(TRUE);
}

/* It circles around its owner, who can walk with it */
static void saber_circle(int Ind, cave_type **zcave) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	double way = SABER_SPEED / cfg.fps;
	int y, x;

	if (!--s->orbit) {
#ifdef USE_SOUND_2010
		sound(Ind, saber_sfx(&p_ptr->inventory[s->slot], "return"), NULL, SFX_TYPE_COMMAND, FALSE);
#endif
		saber_catch(Ind);
		return;
	}
	if (!(s->orbit % ORBIT_AGAIN)) {
		s->hits = 0;
#ifdef USE_SOUND_2010
		if (p_ptr->sfx_combat) sound(Ind, saber_sfx(&p_ptr->inventory[s->slot], "swing"), NULL, SFX_TYPE_COMMAND, FALSE);
#endif
	}
	for (; way > 0.0; way -= 0.25) {
		s->t += 0.25 / 2.5;
		y = (int)floor(p_ptr->py + ORBIT_Y * sin(s->t) + 0.5);
		x = (int)floor(p_ptr->px + ORBIT_X * cos(s->t) + 0.5);
		if (y == s->y && x == s->x) continue;
		if (!in_bounds(y, x) || !cave_contact(zcave, y, x) || !projectable(&s->wpos, p_ptr->py, p_ptr->px, y, x, MAX_RANGE)) continue;
		s->y = y;
		s->x = x;
		if (!saber_cut(Ind, y, x, FALSE)) return;
		/* Everything between the blade and the hand is cut as well */
		y = p_ptr->py + SGN(y - p_ptr->py);
		x = p_ptr->px + SGN(x - p_ptr->px);
		if (zcave[y][x].m_idx > 0 && !saber_cut(Ind, y, x, FALSE)) return;
	}
	saber_show(Ind, s->y, s->x);
}

static void process_one_saber(int Ind);

/* Called for each player in every frame */
void process_saber(int Ind) {
	player_type *p_ptr = Players[Ind];
	saber_flight s;

	/* The second one of two (Twin Throw): it takes the place of the first one for a moment */
	if (p_ptr->saber2.slot) {
		if (!p_ptr->saber.slot) {
			p_ptr->saber = p_ptr->saber2;
			p_ptr->saber2.slot = 0;
		} else if (p_ptr->saber2.wait) p_ptr->saber2.wait--;
		else {
			s = p_ptr->saber;
			p_ptr->saber = p_ptr->saber2;
			process_one_saber(Ind);
			if (Ind > NumPlayers || Players[Ind] != p_ptr) return;
			p_ptr->saber2 = p_ptr->saber;
			p_ptr->saber = s;
		}
	}
	process_one_saber(Ind);
}

static void process_one_saber(int Ind) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	cave_type **zcave;

	if (!s->slot) return;
	if (s->orbit) {
		s->from_y = p_ptr->py;
		s->from_x = p_ptr->px;
	}

	/* The player left or was teleported, or something happened to the lightsaber */
	if (p_ptr->death || p_ptr->ghost || !inarea(&p_ptr->wpos, &s->wpos) || !(zcave = getcave(&s->wpos)) ||
	    distance(s->from_y, s->from_x, p_ptr->py, p_ptr->px) > MAX_RANGE ||
	    p_ptr->inventory[s->slot].tval != TV_AXE || (!s->orbit && s->frame >= SABER_MAX_TIME * cfg.fps)) {
		saber_catch(Ind);
		return;
	}

	s->frame++;
	if (s->orbit) {
		saber_circle(Ind, zcave);
		return;
	}
	s->go += SABER_SPEED / cfg.fps;

	if (!s->back) {
		if (!saber_fly_out(Ind, zcave)) return;
		if (s->pos) saber_show(Ind, s->way_y[s->pos - 1], s->way_x[s->pos - 1]);
		if (s->pos < s->num) return;

		/* It is seen for a moment where it turns around */
		saber_turn(Ind, zcave);
		if (s->num) return;
	}

	if (!s->retrace && !saber_fly_curve(Ind, zcave)) return;
	if (s->retrace && !saber_fly_retrace(Ind)) return;

	if (s->retrace ? !s->pos : s->t >= 1.0) saber_catch(Ind);
	else if (s->retrace) saber_show(Ind, s->way_y[s->pos - 1], s->way_x[s->pos - 1]);
	else saber_show(Ind, s->y, s->x);
}

/* Let it circle around you for some seconds */
bool orbit_saber(int Ind, int secs, int dam, char *attacker) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	object_type *o_ptr = wielded_saber(Ind);

	if (!o_ptr) return(FALSE);
	if (s->slot) {
		saber_in_air_msg(Ind);
		return(FALSE);
	}
	WIPE(s, saber_flight);
	s->wpos = p_ptr->wpos;
	s->attr = saber_color(o_ptr);
	strnfmt(s->attacker, sizeof(s->attacker), "%s%s", p_ptr->name, attacker);
	s->orbit = secs * cfg.fps;
	s->target = -99999; /* nobody gets more than the others: SABER_DAM_OTHERS */
	(void) dam;
	s->slot = o_ptr == &p_ptr->inventory[INVEN_WIELD] ? INVEN_WIELD : INVEN_ARM;
	return(TRUE);
}

/* Which one? 0 = the one that he holds */
static int saber_which = 0;

/* Twin Throw: both at once */
bool throw_sabers(int Ind, int dir, int range, char *attacker) {
	player_type *p_ptr = Players[Ind];
	saber_flight first;
	bool ok;

	if (p_ptr->saber.slot || p_ptr->saber2.slot) {
		saber_in_air_msg(Ind);
		return(FALSE);
	}
	if (!throw_saber(Ind, dir, range, attacker)) return(FALSE);
	first = p_ptr->saber;
	p_ptr->saber.slot = 0;
	saber_which = INVEN_ARM;
	ok = throw_saber(Ind, dir, range, attacker);
	saber_which = 0;
	if (ok) {
		p_ptr->saber2 = p_ptr->saber;
		p_ptr->saber2.left = TRUE;
		p_ptr->saber2.wait = cfg.fps / 12;
	}
	p_ptr->saber = first;
	return(TRUE);
}

/* Throw the lightsaber. Returns FALSE if that is not possible. */
bool throw_saber(int Ind, int dir, int range, char *attacker) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	cave_type **zcave;
	int slot, y1 = p_ptr->py, x1 = p_ptr->px, y2, x2, y, x;
	bool sure = FALSE, wall;

	if (s->slot) {
		saber_in_air_msg(Ind);
		return(FALSE);
	}

	if (saber_which) slot = saber_which;
	else if (p_ptr->inventory[INVEN_WIELD].tval == TV_AXE) slot = INVEN_WIELD;
	else if (p_ptr->inventory[INVEN_ARM].tval == TV_AXE) slot = INVEN_ARM;
	else return(FALSE);

	if (!(zcave = getcave(&p_ptr->wpos))) return(FALSE);
	if (own_saber_flies_far(&p_ptr->inventory[slot])) range += SABER_FAR;
	if (range > MAX_RANGE) range = MAX_RANGE;

	/* Where to? */
	if (dir == 5) {
		if (!target_okay(Ind)) {
			msg_print(Ind, "\377yYou have no target.");
			return(FALSE);
		}
		y2 = p_ptr->target_row;
		x2 = p_ptr->target_col;
		if (distance(y1, x1, y2, x2) > range) {
			msg_print(Ind, "\377yYour target is too far away.");
			/* Don't try again and again */
			p_ptr->shooting_till_kill = p_ptr->shooty_till_kill = FALSE;
			return(FALSE);
		}
		/* Whoever can be targetted can be hit, even close around a corner. See project(). */
		sure = projectable_wall(&p_ptr->wpos, y1, x1, y2, x2, MAX_RANGE);
	} else {
		if (dir < 1 || dir > 9) return(FALSE);
		y2 = y1 + ddy[dir];
		x2 = x1 + ddx[dir];
	}
	if (y1 == y2 && x1 == x2) return(FALSE);

	WIPE(s, saber_flight);
	s->wpos = p_ptr->wpos;
	s->attr = saber_color(&p_ptr->inventory[slot]);
	strnfmt(s->attacker, sizeof(s->attacker), "%s%s", p_ptr->name, attacker);
	s->from_y = y1;
	s->from_x = x1;

	/* Whoever stands where he aims at */
	if (dir == 5) s->target = zcave[y2][x2].m_idx;

	/* The way out: through the target and on, up to a wall or the end of the range */
	y = y1;
	x = x1;
	while (s->num < MAX_RANGE) {
		mmove2(&y, &x, y1, x1, y2, x2);
		if (!in_bounds(y, x) || distance(y1, x1, y, x) > range) break;

		if (y == y2 && x == x2) sure = FALSE;
		wall = !sure && !cave_contact(zcave, y, x);
		/* Someone can be inside of a wall */
		if (wall && !zcave[y][x].m_idx) break;

		s->way_y[s->num] = y;
		s->way_x[s->num] = x;
		s->way_item[s->num] = zcave[y][x].o_idx;
		s->num++;

		if (wall) break;
	}

	/* Off it goes */
	s->slot = slot;
	return(TRUE);
}
