/* File: saber.c
 *
 * StarNET: a lightsaber that was thrown (Saber Throw) and flies on its own.
 *
 * It leaves the hand towards the target and goes on past it, until it reaches a
 * wall or the end of its range. Then it turns around and comes back in a slight
 * curve, to wherever its owner is by now. It spins all the way and cuts everyone
 * it passes, once on the way out and once more on the way back.
 *
 * The whole flight takes half a second, no matter how far it goes. Until the
 * lightsaber is back it can neither be thrown again nor be fought with.
 *
 * The item itself never leaves its equipment slot, so nothing can get lost if the
 * player leaves the floor, dies or disconnects meanwhile.
 */

#define SERVER

#include "angband.h"
#include <math.h>

/* How many frames one way takes. Out and back makes half a second. */
#define SABER_FRAMES	(cfg.fps / 4)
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
	char attacker[80];
	int flg = PROJECT_NORF | PROJECT_NODF | PROJECT_NODO | PROJECT_JUMP | PROJECT_HIDE | PROJECT_GRID;
	cave_type **zcave = getcave(&wpos);
	int i, m_idx;

	if (!zcave) return(FALSE);
	m_idx = zcave[y][x].m_idx;

	if (items) flg |= PROJECT_ITEM;

	/* Everyone only once in each direction, even if they walk along with it */
	if (m_idx) {
		for (i = 0; i < s->hits; i++) if (s->hit[i] == m_idx) break;
		if (i == s->hits) {
			flg |= PROJECT_KILL;
			if (s->hits < SABER_MAX_HITS) s->hit[s->hits++] = m_idx;
		}
	}

	strcpy(attacker, s->attacker);
	(void)project(0 - Ind, 0, &wpos, y, x, s->dam, GF_PLASMA, flg, attacker);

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

	s->back = TRUE;
	s->hits = 0;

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
		for (side = 1.0; side >= -1.0; side -= 2.0) {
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

/* One frame of the way out. */
static void saber_fly_out(int Ind, cave_type **zcave) {
	saber_flight *s = &Players[Ind]->saber;
	int i, y, x, want = (s->num * s->frame + SABER_FRAMES - 1) / SABER_FRAMES;

	while (s->pos < want) {
		i = s->pos++;
		y = s->way_y[i];
		x = s->way_x[i];
		/* Things on the floor get hit too, but not what has just been dropped by its victims */
		if (!saber_cut(Ind, y, x, s->way_item[i] && zcave[y][x].o_idx == s->way_item[i])) return;
	}
	if (s->pos) saber_show(Ind, s->way_y[s->pos - 1], s->way_x[s->pos - 1]);
}

/* One frame of the way back. */
static void saber_fly_back(int Ind, cave_type **zcave) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	double t = (double)(s->frame - SABER_FRAMES) / SABER_FRAMES, fy, fx;
	int i, n, y, x, want;

	if (!s->retrace) {
		saber_curve(s, p_ptr, t, &fy, &fx);
		n = 1 + (int)(2.0 * (fabs(fy - s->fy) > fabs(fx - s->fx) ? fabs(fy - s->fy) : fabs(fx - s->fx)));
		for (i = 1; i <= n; i++) {
			y = (int)floor(s->fy + (fy - s->fy) * i / n + 0.5);
			x = (int)floor(s->fx + (fx - s->fx) * i / n + 0.5);
			if (y == s->y && x == s->x) continue;

			/* Arrived */
			if (y == p_ptr->py && x == p_ptr->px) {
				s->y = y;
				s->x = x;
				break;
			}

			/* The player went around a corner */
			if (!in_bounds(y, x) || !cave_contact(zcave, y, x)) {
				if (i < n) continue;
				s->retrace = TRUE;
				break;
			}

			s->y = y;
			s->x = x;
			if (!saber_cut(Ind, y, x, FALSE)) return;
		}
		s->fy = fy;
		s->fx = fx;
		if (!s->retrace) {
			saber_show(Ind, s->y, s->x);
			return;
		}
		s->pos = 1 + (int)(s->num * (1.0 - t));
		if (s->pos > s->num) s->pos = s->num;
	}

	/* Go back the way it came, that one is always free */
	want = (int)(s->num * (1.0 - t));
	while (s->pos > want) {
		s->pos--;
		y = s->way_y[s->pos];
		x = s->way_x[s->pos];
		if (y == p_ptr->py && x == p_ptr->px) continue;
		/* The turning point has already been hit */
		if (s->pos < s->num - 1 && !saber_cut(Ind, y, x, FALSE)) return;
	}
	if (s->pos < s->num) saber_show(Ind, s->way_y[s->pos], s->way_x[s->pos]);
}

/* Called for each player in every frame */
void process_saber(int Ind) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	cave_type **zcave;

	if (!s->slot) return;

	/* The player left, or something happened to the lightsaber */
	if (p_ptr->death || p_ptr->ghost || !inarea(&p_ptr->wpos, &s->wpos) || !(zcave = getcave(&s->wpos)) ||
	    p_ptr->inventory[s->slot].tval != TV_AXE || s->frame >= 2 * SABER_FRAMES) {
		saber_catch(Ind);
		return;
	}

	s->frame++;
	if (s->frame <= SABER_FRAMES) {
		saber_fly_out(Ind, zcave);
		return;
	}
	if (!s->back) saber_turn(Ind, zcave);
	if (s->frame < 2 * SABER_FRAMES) saber_fly_back(Ind, zcave);
	else saber_catch(Ind);
}

/* Throw the lightsaber. Returns FALSE if that is not possible. */
bool throw_saber(int Ind, int dir, int dam, char *attacker) {
	player_type *p_ptr = Players[Ind];
	saber_flight *s = &p_ptr->saber;
	cave_type **zcave;
	int slot, y1 = p_ptr->py, x1 = p_ptr->px, y2, x2, y, x;
	bool sure = FALSE, wall;

	if (s->slot) {
		saber_in_air_msg(Ind);
		return(FALSE);
	}

	if (p_ptr->inventory[INVEN_WIELD].tval == TV_AXE) slot = INVEN_WIELD;
	else if (p_ptr->inventory[INVEN_ARM].tval == TV_AXE) slot = INVEN_ARM;
	else return(FALSE);

	if (!(zcave = getcave(&p_ptr->wpos))) return(FALSE);

	/* Where to? */
	if (dir == 5) {
		if (!target_okay(Ind)) {
			msg_print(Ind, "\377yYou have no target.");
			return(FALSE);
		}
		y2 = p_ptr->target_row;
		x2 = p_ptr->target_col;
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

	/* WRAITHFORM reduces damage/effect */
	if (p_ptr->tim_wraith) dam = divide_spell_damage(dam, 2, GF_PLASMA);
	s->dam = dam;

	/* The way out: through the target and on, up to a wall or the end of the range */
	y = y1;
	x = x1;
	while (s->num < MAX_RANGE) {
		mmove2(&y, &x, y1, x1, y2, x2);
		if (!in_bounds(y, x) || distance(y1, x1, y, x) > MAX_RANGE) break;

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
