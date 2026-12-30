/* File: forms.c
 *
 * StarNET: the lightsaber forms. They are not a part of the Force: whoever trains
 * Lightsaber Combat can use them. They are found in temples (temples.c), some of them
 * only by winning a fight. One of them is on at a time and costs nothing. Whoever fights
 * in a form gets better at it, step by step.
 *
 * The names are in lib/scpt/forms.lua, the numbers in powers.h.
 */

#define SERVER
#include "angband.h"

/* So many hits does it take for rank 2, 3, 4 and 5 */
static const s32b form_steps[4] = { 150, 600, 2000, 6000 };
#define FORM_RANKS	5

static cptr form_name(int form) {
	static char buf[40];

	strncpy(buf, string_exec_lua(0, format("return form_name(%d)", form)), sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	return(buf);
}

bool form_knows(player_type *p_ptr, int form) {
	return(form > 0 && form < FORMS && (p_ptr->forms & (1 << form)));
}

/* 1 to 5 */
int form_rank(player_type *p_ptr, int form) {
	int r;

	for (r = 1; r < FORM_RANKS; r++) if (p_ptr->form_hits[form] < form_steps[r - 1]) break;
	return(r);
}

/* The form that he is using right now */
int form_now(int Ind) {
	player_type *p_ptr = Players[Ind];

	return(p_ptr->form && wielded_saber(Ind) ? p_ptr->form : FORM_NONE);
}

/* for the scripts */
s32b lua_form(int Ind) {
	return(Ind < 1 || Ind > NumPlayers || !Players[Ind] ? 0 : form_now(Ind));
}

/* Two lightsabers, and he knows how */
static bool jarkai(int Ind) {
	player_type *p_ptr = Players[Ind];

	return(form_knows(p_ptr, FORM_JARKAI) && p_ptr->dual_mode && p_ptr->inventory[INVEN_WIELD].tval == TV_AXE && p_ptr->inventory[INVEN_ARM].tval == TV_AXE);
}

/* Two early and late parts of calc_boni(), see powers.c */
void form_boni_early(int Ind) {
	player_type *p_ptr = Players[Ind];

	if (jarkai(Ind)) p_ptr->extra_blows++;
	switch (form_now(Ind)) {
	case FORM_ATARU: p_ptr->extra_blows++; break;
	case FORM_JUYO: p_ptr->extra_blows += 2; break;
	case FORM_SORESU: case FORM_SHIEN: p_ptr->reflect = TRUE; break;
	}
}

void form_boni_late(int Ind) {
	player_type *p_ptr = Players[Ind];
	int f = form_now(Ind), r = f ? form_rank(p_ptr, f) : 0, a = 0;

	if (jarkai(Ind)) p_ptr->to_h_melee += 2 * form_rank(p_ptr, FORM_JARKAI);
	switch (f) {
	case FORM_SHIICHO:
		p_ptr->to_h_melee += 5 + 3 * r;
		a = 5 + 3 * r;
		break;
	case FORM_MAKASHI:
		p_ptr->to_h_melee += 5 + 2 * r;
		p_ptr->weapon_parry += 3 + 2 * r;
		break;
	case FORM_SORESU:
		p_ptr->weapon_parry += 10 + 4 * r;
		a = 10 + 2 * r;
		break;
	case FORM_ATARU:
		p_ptr->dodge_level += 10 + 6 * r;
		a = -30 + 4 * r;
		break;
	case FORM_SHIEN:
		p_ptr->weapon_parry += 2 + r;
		break;
	case FORM_DJEMSO:
		p_ptr->weapon_parry += 5 + 2 * r;
		break;
	case FORM_NIMAN:
		p_ptr->to_h_melee += 3 + r;
		p_ptr->weapon_parry += 2 + r;
		a = 5 + 2 * r;
		break;
	case FORM_JUYO:
		p_ptr->weapon_parry = (p_ptr->weapon_parry * (2 + r)) / 10;
		p_ptr->dodge_level = (p_ptr->dodge_level * (2 + r)) / 10;
		a = -50 + 5 * r;
		break;
	}
	p_ptr->to_a += a;
	p_ptr->dis_to_a += a;
}

/* What does the form do to the damage of a strike? */
int form_strike(int Ind, int m_idx, int k) {
	player_type *p_ptr = Players[Ind];
	int f = form_now(Ind), r = f ? form_rank(p_ptr, f) : 0;

	(void) m_idx;
	switch (f) {
	case FORM_MAKASHI: return((k * (powers_enemies(Ind) <= 1 ? 115 + 5 * r : 85)) / 100);
	case FORM_SORESU: return((k * (65 + 3 * r)) / 100);
	case FORM_DJEMSO: return((k * (105 + 2 * r)) / 100);
	case FORM_JUYO: return((k * (100 + 2 * r)) / 100);
	}
	return(k);
}

/* Niman: how much less do techniques cost? In percent. */
s32b lua_form_saves(int Ind) {
	int saves = 0;

	if (Ind < 1 || Ind > NumPlayers) return(0);
	if (form_now(Ind) == FORM_NIMAN) saves = 8 + 3 * form_rank(Players[Ind], FORM_NIMAN);
	/* A calm cell in his lightsaber: a tenth less */
	if (own_saber_calm(Ind)) saves = 100 - ((100 - saves) * 90) / 100;
	return(saves);
}

/* He has hit somebody */
void form_practice(int Ind) {
	player_type *p_ptr = Players[Ind];
	int list[2], i, r;

	list[0] = form_now(Ind);
	list[1] = jarkai(Ind) ? FORM_JARKAI : 0;
	for (i = 0; i < 2; i++) {
		if (!list[i] || p_ptr->form_hits[list[i]] >= form_steps[FORM_RANKS - 2]) continue;
		r = form_rank(p_ptr, list[i]);
		p_ptr->form_hits[list[i]]++;
		if (form_rank(p_ptr, list[i]) == r) continue;
		msg_format(Ind, "\374\377GYou get better at %s. (Rank %d of %d)", form_name(list[i]), r + 1, FORM_RANKS);
		p_ptr->update |= PU_BONUS;
		Send_force(Ind);
	}
}

/* Shien: right back at him, and never past him */
bool form_returns_bolts(int Ind) {
	return(form_now(Ind) == FORM_SHIEN);
}
/* How often does he deflect a shot? Out of 20. */
int form_deflect(int Ind, int chance) {
	player_type *p_ptr = Players[Ind];
	int f = form_now(Ind);

	if (f == FORM_SORESU || f == FORM_SHIEN) chance += form_rank(p_ptr, f) / 2;
	if (wielded_saber(Ind)) chance += passive_val(p_ptr, PV_NATURAL_DEFLECTION, 2);
	chance += own_saber_deflect(Ind);
	return(chance > 18 ? 18 : chance);
}

/* Djem So: a parry turns into a strike. Returns TRUE if the enemy is dead. */
bool form_riposte(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	object_type *o_ptr = wielded_saber(Ind);
	bool fear = FALSE;
	int k;
	char m_name[MNAME_LEN];

	if (form_now(Ind) != FORM_DJEMSO || !o_ptr || !magik(25 + 10 * form_rank(p_ptr, FORM_DJEMSO))) return(FALSE);
	k = normal_strike_dam(Ind, o_ptr == &p_ptr->inventory[INVEN_WIELD] ? INVEN_WIELD : INVEN_ARM, m_idx);
	monster_desc(Ind, m_name, m_idx, 0);
	msg_format(Ind, "You strike back at %s for \377g%d \377wdamage.", m_name, k);
	form_practice(Ind);
	(void) m_ptr;
	return(mon_take_hit(Ind, m_idx, k, &fear, NULL));
}


/* Choose one. 0 = none */
void do_cmd_form(int Ind, int form) {
	player_type *p_ptr = Players[Ind];

	if (form && (form == FORM_JARKAI || !form_knows(p_ptr, form))) {
		msg_print(Ind, form == FORM_JARKAI ? "Jar'Kai is on by itself when you hold two lightsabers." : "You don't know that form.");
		return;
	}
	if (form && !wielded_saber(Ind)) {
		msg_print(Ind, "\377yYou need to be holding a lightsaber.");
		return;
	}
	if (p_ptr->form == form) {
		msg_print(Ind, form ? "You already use that form." : "You don't use any form.");
		return;
	}
	p_ptr->form = form;
	p_ptr->combat_stance = 0;
	p_ptr->energy -= level_speed(&p_ptr->wpos);
	if (form) msg_format(Ind, "\377sYou change to %s. (Rank %d)", form_name(form), form_rank(p_ptr, form));
	else msg_print(Ind, "\377sYou fight without any form.");
	p_ptr->update |= PU_BONUS;
	p_ptr->redraw |= PR_PLUSSES | PR_STATE;
	Send_force(Ind);
}

void form_learn(int Ind, int form) {
	player_type *p_ptr = Players[Ind];

	p_ptr->forms |= 1 << form;
	msg_format(Ind, "\374\377GYou have learned %s!", form_name(form));
	if (form == FORM_JARKAI) {
		msg_print(Ind, "Hold a lightsaber in each hand to use it.");
		/* He can hold two of them now, whoever he is */
		if (!p_ptr->s_info[SKILL_DUAL].value) {
			p_ptr->s_info[SKILL_DUAL].value = p_ptr->s_info[SKILL_DUAL].base_value = 1000;
			p_ptr->s_info_old[SKILL_DUAL] = p_ptr->s_info[SKILL_DUAL];
			Send_skill_info(Ind, SKILL_DUAL, TRUE);
		}
	} else msg_print(Ind, "Press '\377om\377w' and choose the lightsaber forms to use it.");
	s_printf("FORM_LEARN: %s (%d) learned form %d.\n", p_ptr->name, p_ptr->lev, form);
	Send_force(Ind);
	Send_skill_info(Ind, SKILL_STANCE, TRUE);
	p_ptr->update |= PU_BONUS;
}

/* One that he doesn't know yet, 0 = he knows all of them */
int form_pick(player_type *p_ptr) {
	int f, n = 0, pick = 0;

	for (f = 1; f < FORMS; f++) if (!form_knows(p_ptr, f) && !rand_int(++n)) pick = f;
	return(pick);
}

/* ------------------------------ Fights for a form ------------------------------ */

static const int duel_level[DUEL_RANKS] = { 12, 30, 50, 75 };

/* The guard or the ghost steps out of the dark. Returns FALSE if there is no room. */
bool forms_duel_start(int Ind, int form, int y, int x, int lev, bool ghost) {
	player_type *p_ptr = Players[Ind];
	int i, r, ty, tx, m = 0;
	cave_type **zcave = getcave(&p_ptr->wpos);
	monster_type *m_ptr;

	if (!zcave) return(FALSE);
	for (i = 1; i < m_max; i++) if (m_list[i].r_idx && m_list[i].fs_duel == p_ptr->id && inarea(&m_list[i].wpos, &p_ptr->wpos)) {
		msg_print(Ind, "\377yYou are in the middle of a fight already.");
		return(TRUE);
	}
	for (r = DUEL_RANKS - 1; r > 0; r--) if (duel_level[r] <= lev + 6) break;
	r += ghost ? RI_DUEL_GHOST : RI_DUEL_GUARD;
	for (i = 0; i < 40 && !m; i++) {
		scatter(&p_ptr->wpos, &ty, &tx, y, x, 2 + i / 10, 0);
		if (!cave_empty_bold(zcave, ty, tx)) continue;
		summon_override_checks = SO_ALL & ~SO_SURFACE;
		(void)place_monster_one(&p_ptr->wpos, ty, tx, r, 0, 0, FALSE, 0, 0);
		summon_override_checks = SO_NONE;
		if (zcave[ty][tx].m_idx > 0) m = zcave[ty][tx].m_idx;
	}
	if (!m) return(FALSE);
	m_ptr = &m_list[m];
	m_ptr->fs_duel = p_ptr->id;
	m_ptr->fs_duel_form = form;
	m_ptr->csleep = 0;
	msg_print(Ind, ghost ? "\377BThe air turns blue, and somebody who died long ago raises a blade." : "\377yA masked guard steps out of the dark and ignites a blade.");
	return(TRUE);
}

void forms_duel_won(int Ind, int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	player_type *p_ptr = Players[Ind];

	/* (a champion of a temple teaches nothing, see temple_challenge()) */
	if (!m_ptr->fs_duel || !m_ptr->fs_duel_form) return;
	if (m_ptr->fs_duel != p_ptr->id) {
		msg_print(Ind, "\377yThis was not your fight. Nobody learns anything from it.");
		return;
	}
	if (form_knows(p_ptr, m_ptr->fs_duel_form)) return;
	msg_print(Ind, "\377B\"Well fought. Now watch closely.\"");
	form_learn(Ind, m_ptr->fs_duel_form);
}
