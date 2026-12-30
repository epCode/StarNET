/* File: powers.c
 *
 * StarNET: what makes a Jedi or Sith strong without any equipment.
 *
 *  - Passive powers: never switched on, no energy, there for good once they are learned.
 *    They are found in temples (temples.c) and cost a kyber crystal each. Everything that
 *    heavy armor does to them is in passive().
 *  - The techniques of lib/scpt/f_found.lua, which can only be found as well.
 *  - Kyber crystals.
 *
 * None of the states in here are saved: they end when a player leaves.
 */

#define SERVER
#include "angband.h"
#include "npc.h"
#include <math.h>

/* One tick of a state is about one turn of a player */

/* Kyber: how many can somebody carry? */
#define KYBER_MAX	3
/* How many strokes does it take to cut one out of the rock? */
#define KYBER_STROKES	30
/* How far can that be heard? */
#define KYBER_NOISE	24


/* ------------------------------ Passive powers ------------------------------ */

static const cptr pv_name[PV_MAX] = {
	"Breath Control",
	"Stand Firm",
	"Drain Energy",
	"Blind Fighting",
	"Killstreak",
	"Party Resistance",
	"Crucitorn",
	"Shared Senses",
	"Ward Against the Dark",
	"Unbroken Focus",
	"Retaliation",
	"Fortress",
	"Sense Danger",
	"See the Hidden",
	"Study Object",
	"Feed on Pain",
	"Tutaminis",
	"Battle Awareness",
	"Fearless",
	"Safe Landing",
	"Quick Recovery",
	"Clear Head",
	"Lightning in the Bones",
	"Unbending",
	"Body of Energy",
	"Floating Step",
	"Free of Need",
	"Gentle Return",
	"Untouchable",
	"Outside of Time",
	"Inner Light",
	"Weightless Load",
	"Strength of the Force",
	"Guided Strikes",
	"Living Grace",
	"Unseen",
	"Deep Reserves",
	"Deep Connection",
	"Unbound",
	"Blade and Arm",
	"Battle Reflexes",
	"Natural Speed",
	"Phantom Shove",
	"Natural Deflection",
	"Weak Minds",
	"Flow of Battle",
	"Mind Fortress",
	"Effortless",
	"Blur",
	"Skin of the Force",
	"Quiet Breathing",
	"Enduring Body",
	"Closing Wounds",
	"Elemental Endurance",
	"Calm Center",
	"Clean Blood",
	"Whole",
	"Guardian's Presence",
	"Hardened Senses",
	"Second Heartbeat",
	"One Against Many",
	"Fire and Ice",
	"Hate Makes Strong",
	"Crackling Skin",
	"Scarred",
	"Hunger",
	"Tightening Grip",
	"Hardened by Hate",
	"Dread",
	"Storm in the Blood",
	"Forged in Fire",
	"Dark Vitality",
};

/* Their numbers in the list of techniques */
static s16b pv_num[PV_MAX];
static byte pv_kind[FORCE_BYTES * 8];
static bool pv_ready = FALSE;

/* Called when the scripts have been loaded */
void powers_init(void) {
	int i, s;

	for (s = 0; s < max_spells && s < FORCE_BYTES * 8; s++) pv_kind[s] = exec_lua(0, format("return power_kind(%d)", s));
	for (i = 0; i < PV_MAX; i++) {
		pv_num[i] = -1;
		for (s = 0; s < max_spells && s < FORCE_BYTES * 8; s++) if (!strcmp(school_spells[s].name, pv_name[i])) pv_num[i] = s;
		if (pv_num[i] < 0) s_printf("POWERS: there is no passive called '%s'!\n", pv_name[i]);
	}
	if (max_spells > FORCE_BYTES * 8) s_printf("POWERS: too many techniques, only %d can be saved!\n", FORCE_BYTES * 8);
	pv_ready = TRUE;
}

/* 0 = a technique, 1 = one that doesn't exist any more, 2 = a passive */
int force_kind(int s) {
	return(s < 0 || s >= FORCE_BYTES * 8 ? 1 : pv_kind[s]);
}

/* What can a Force user wear before it gets in his way? In tenths of a pound. 0 = his class has other rules. */
int force_max_armor(player_type *p_ptr) {
	switch (p_ptr->pclass) {
	case CLASS_JEDI: case CLASS_SITH: return(100);
	case CLASS_TEMPLE_GUARD: return(200);
	}
	return(0);
}

/* How strong are the passives of this player? 0 to 100. Every pound of armor too much takes ten away. */
static int passive_strength(player_type *p_ptr) {
	int max = force_max_armor(p_ptr), w;

	if (!max) max = 200; /* Adventurers */
	w = worn_armour_weight(p_ptr) - max;
	return(w <= 0 ? 100 : (w >= 100 ? 0 : 100 - w));
}

/* How strong is this one? 0 = he doesn't know it, or is too weak for it. */
int passive_pow(player_type *p_ptr, int pv) {
	int s = pv_num[pv];

	if (!pv_ready || s < 0 || !force_knows(p_ptr, s) || p_ptr->lev * 2 < school_spells[s].skill_level) return(0);
	return(p_ptr->passive_pow);
}

/* Does it work? Those that can't be weaker stop when only half of the strength is left. */
bool passive(player_type *p_ptr, int pv) {
	return(passive_pow(p_ptr, pv) >= 50);
}

/* The others get weaker step by step */
int passive_val(player_type *p_ptr, int pv, int val) {
	return((val * passive_pow(p_ptr, pv)) / 100);
}

/* for the scripts */
s32b lua_passive(int Ind, int s) {
	player_type *p_ptr;

	if (Ind < 1 || Ind > NumPlayers || s < 0 || !(p_ptr = Players[Ind])) return(0);
	if (!force_knows(p_ptr, s) || p_ptr->lev * 2 < school_spells[s].skill_level) return(0);
	return(p_ptr->passive_pow);
}

/* Up to level 50 */
#define PLEV(P)	((P)->lev > 50 ? 50 : (P)->lev)

/* The resistances that a party can share, and what to call them */
#define PR_NUM	14
static u32b own_resist(player_type *p_ptr) {
	return((p_ptr->resist_fire ? 0x1 : 0) | (p_ptr->resist_cold ? 0x2 : 0) | (p_ptr->resist_elec ? 0x4 : 0) | (p_ptr->resist_acid ? 0x8 : 0) |
	    (p_ptr->resist_pois ? 0x10 : 0) | (p_ptr->resist_conf ? 0x20 : 0) | (p_ptr->resist_sound ? 0x40 : 0) | (p_ptr->resist_lite ? 0x80 : 0) |
	    (p_ptr->resist_dark ? 0x100 : 0) | (p_ptr->resist_shard ? 0x200 : 0) | (p_ptr->resist_nexus ? 0x400 : 0) | (p_ptr->resist_neth ? 0x800 : 0) |
	    (p_ptr->resist_blind ? 0x1000 : 0) | (p_ptr->resist_mana ? 0x2000 : 0));
}

/* Called early in calc_boni(): attributes, speed, blows and so on, before they are used */
void passive_boni_early(int Ind, int *extra_blows_tmp) {
	player_type *p_ptr = Players[Ind];
	int i = PLEV(p_ptr) / 10, v;

	p_ptr->passive_pow = passive_strength(p_ptr);

	if ((v = passive_val(p_ptr, PV_STRENGTH_OF_THE_FORCE, i))) p_ptr->stat_add[A_STR] += v;
	if ((v = passive_val(p_ptr, PV_LIVING_GRACE, i))) p_ptr->stat_add[A_DEX] += v;
	if ((v = passive_val(p_ptr, PV_ENDURING_BODY, i))) p_ptr->stat_add[A_CON] += v;
	if ((v = passive_val(p_ptr, PV_DEEP_CONNECTION, i))) {
		p_ptr->stat_add[A_INT] += v;
		p_ptr->stat_add[A_WIS] += v;
	}

	if (wielded_saber(Ind)) {
		if (passive(p_ptr, PV_FLOW_OF_BATTLE)) p_ptr->extra_blows++;
		form_boni_early(Ind);
	}

	if (p_ptr->tim_wallrun) p_ptr->climb = p_ptr->feather_fall = TRUE;
	(void) extra_blows_tmp;

	/* Resistances */
	if (passive(p_ptr, PV_BLIND_FIGHTING)) {
		p_ptr->resist_blind = p_ptr->see_inv = p_ptr->resist_dark = TRUE;
		if (p_ptr->cur_darkvision < 2) p_ptr->cur_darkvision = 2;
	}
	if (passive(p_ptr, PV_UNBROKEN_FOCUS)) p_ptr->resist_conf = p_ptr->resist_blind = p_ptr->resist_fear = p_ptr->free_act = TRUE;
	if (passive(p_ptr, PV_SEE_THE_HIDDEN)) p_ptr->see_inv = TRUE;
	if (passive(p_ptr, PV_STUDY_OBJECT)) p_ptr->auto_id = TRUE;
	if (passive(p_ptr, PV_BATTLE_AWARENESS)) p_ptr->telepathy |= ESP_ALL;
	if (passive(p_ptr, PV_FEARLESS)) p_ptr->resist_fear = TRUE;
	if (passive(p_ptr, PV_SAFE_LANDING)) p_ptr->feather_fall = TRUE;
	if (passive(p_ptr, PV_CLEAR_HEAD) && !p_ptr->reduce_insanity) p_ptr->reduce_insanity = 1;
	if (passive(p_ptr, PV_LIGHTNING_IN_THE_BONES)) {
		p_ptr->resist_elec = TRUE;
		if (p_ptr->lev >= 45) p_ptr->immune_elec = TRUE;
	}
	if (passive(p_ptr, PV_UNBENDING))
		p_ptr->sustain_str = p_ptr->sustain_int = p_ptr->sustain_wis = p_ptr->sustain_dex = p_ptr->sustain_con = p_ptr->sustain_chr = TRUE;
	if (passive(p_ptr, PV_BODY_OF_ENERGY)) p_ptr->resist_mana = TRUE;
	if (passive(p_ptr, PV_FLOATING_STEP)) p_ptr->levitate = p_ptr->feather_fall = TRUE;
	if (passive(p_ptr, PV_OUTSIDE_OF_TIME)) p_ptr->resist_time = TRUE;
	if (passive(p_ptr, PV_INNER_LIGHT) && p_ptr->cur_lite < 3) p_ptr->cur_lite = 3;
	if (passive(p_ptr, PV_UNBOUND)) p_ptr->free_act = TRUE;
	if (passive(p_ptr, PV_STAND_FIRM)) p_ptr->res_tele = TRUE;
	if (passive(p_ptr, PV_TUTAMINIS)) p_ptr->resist_fire = p_ptr->resist_cold = p_ptr->resist_elec = p_ptr->resist_acid = p_ptr->resist_mana = TRUE;
	if (passive(p_ptr, PV_ELEMENTAL_ENDURANCE)) p_ptr->resist_fire = p_ptr->resist_cold = p_ptr->resist_elec = p_ptr->resist_acid = TRUE;
	if (passive(p_ptr, PV_HARDENED_BY_HATE)) p_ptr->resist_fire = p_ptr->resist_cold = p_ptr->resist_acid = p_ptr->resist_pois = TRUE;
	if (passive(p_ptr, PV_CLEAN_BLOOD)) p_ptr->immune_poison = p_ptr->resist_pois = TRUE;
	if (passive(p_ptr, PV_WHOLE) || passive(p_ptr, PV_DARK_VITALITY)) p_ptr->hold_life = TRUE;
	if (passive(p_ptr, PV_HARDENED_SENSES)) p_ptr->resist_sound = p_ptr->resist_lite = p_ptr->resist_dark = p_ptr->resist_shard = TRUE;
	if (passive(p_ptr, PV_FIRE_AND_ICE)) p_ptr->immune_fire = p_ptr->immune_cold = p_ptr->resist_fire = p_ptr->resist_cold = TRUE;
	if (passive(p_ptr, PV_FORGED_IN_FIRE)) p_ptr->immune_fire = p_ptr->resist_fire = TRUE;
	if (passive(p_ptr, PV_CLOSING_WOUNDS)) p_ptr->regenerate = TRUE;
	if (passive(p_ptr, PV_CRACKLING_SKIN)) p_ptr->sh_elec = TRUE;
	if (passive(p_ptr, PV_FORTRESS)) {
		p_ptr->resist_fire = p_ptr->resist_cold = p_ptr->resist_elec = p_ptr->resist_acid = p_ptr->resist_pois = TRUE;
		p_ptr->resist_conf = p_ptr->resist_sound = p_ptr->resist_lite = p_ptr->resist_dark = p_ptr->resist_shard = TRUE;
		p_ptr->resist_nexus = p_ptr->resist_neth = p_ptr->resist_blind = p_ptr->resist_mana = p_ptr->resist_chaos = TRUE;
		p_ptr->resist_disen = p_ptr->resist_time = p_ptr->resist_water = p_ptr->resist_fear = TRUE;
	}

	/* What the party has, see party_resist() */
	p_ptr->pr_own = own_resist(p_ptr);
	if ((i = p_ptr->pr_got)) {
		if (i & 0x1) p_ptr->resist_fire = TRUE;
		if (i & 0x2) p_ptr->resist_cold = TRUE;
		if (i & 0x4) p_ptr->resist_elec = TRUE;
		if (i & 0x8) p_ptr->resist_acid = TRUE;
		if (i & 0x10) p_ptr->resist_pois = TRUE;
		if (i & 0x20) p_ptr->resist_conf = TRUE;
		if (i & 0x40) p_ptr->resist_sound = TRUE;
		if (i & 0x80) p_ptr->resist_lite = TRUE;
		if (i & 0x100) p_ptr->resist_dark = TRUE;
		if (i & 0x200) p_ptr->resist_shard = TRUE;
		if (i & 0x400) p_ptr->resist_nexus = TRUE;
		if (i & 0x800) p_ptr->resist_neth = TRUE;
		if (i & 0x1000) p_ptr->resist_blind = TRUE;
		if (i & 0x2000) p_ptr->resist_mana = TRUE;
	}

	/* Speed. The -5 of the Fortress stay, no matter what you wear. */
	p_ptr->pspeed += passive_val(p_ptr, PV_NATURAL_SPEED, PLEV(p_ptr) / 5);
	p_ptr->pspeed += passive_val(p_ptr, PV_BLUR, 5);
	if (passive_pow(p_ptr, PV_FORTRESS) || (pv_num[PV_FORTRESS] >= 0 && force_knows(p_ptr, pv_num[PV_FORTRESS]))) p_ptr->pspeed -= 5;
	if (p_ptr->streak) p_ptr->pspeed += p_ptr->streak;
}

/* Called late in calc_boni(): armor, hitting, dodging, parrying */
void passive_boni_late(int Ind) {
	player_type *p_ptr = Players[Ind];
	int v;

	v = passive_val(p_ptr, PV_SKIN_OF_THE_FORCE, PLEV(p_ptr)) + passive_val(p_ptr, PV_SCARRED, PLEV(p_ptr) / 2) + passive_val(p_ptr, PV_FORTRESS, 80);
	p_ptr->to_a += v;
	p_ptr->dis_to_a += v;

	if ((v = passive_val(p_ptr, PV_GUIDED_STRIKES, 5 + PLEV(p_ptr) / 3))) {
		p_ptr->to_h_melee += v;
		p_ptr->xtra_crit += passive_val(p_ptr, PV_GUIDED_STRIKES, 10);
	}
	if (wielded_saber(Ind)) p_ptr->to_d_melee += passive_val(p_ptr, PV_BLADE_AND_ARM, PLEV(p_ptr) / 2);
	p_ptr->dodge_level += passive_val(p_ptr, PV_BATTLE_REFLEXES, PLEV(p_ptr));
	p_ptr->skill_stl += passive_val(p_ptr, PV_UNSEEN, 6);

	if (wielded_saber(Ind)) form_boni_late(Ind);

	/* (You can't attack meanwhile) */
	if (p_ptr->tim_flow) p_ptr->dodge_level += 200;

	/* The client has to know what techniques cost, and how strong the passives are */
	if (p_ptr->force_sent != p_ptr->passive_pow + 256 * (int)lua_form_saves(Ind)) {
		p_ptr->force_sent = p_ptr->passive_pow + 256 * (int)lua_form_saves(Ind);
		Send_force(Ind);
	}
}

/* What does more health do for him? In percent. */
int passive_health(player_type *p_ptr) {
	return(100 + passive_val(p_ptr, PV_SECOND_HEARTBEAT, 20) + passive_val(p_ptr, PV_SCARRED, 10) + passive_val(p_ptr, PV_DARK_VITALITY, 25));
}

/* Party Resistance: everybody in the party on this floor has what one of them has */
static void party_resist(int Ind) {
	player_type *p_ptr = Players[Ind], *q_ptr;
	bool found = passive(p_ptr, PV_PARTY_RESISTANCE);
	u32b got = 0;
	byte n[PR_NUM];
	int i, b;

	memset(n, 0, sizeof(n));
	if (p_ptr->party) {
		for (i = 1; i <= NumPlayers; i++) {
			q_ptr = Players[i];
			if (q_ptr->conn == NOT_CONNECTED || q_ptr->party != p_ptr->party || !inarea(&q_ptr->wpos, &p_ptr->wpos) || q_ptr->ghost) continue;
			if (passive(q_ptr, PV_PARTY_RESISTANCE)) found = TRUE;
			for (b = 0; b < PR_NUM; b++) if (q_ptr->pr_own & (1U << b)) n[b]++;
		}
		if (!found) memset(n, 0, sizeof(n));
	}
	for (b = 0; b < PR_NUM; b++) if (n[b]) got |= 1U << b;
	memcpy(p_ptr->pr_num, n, PR_NUM);
	if (got == p_ptr->pr_got) return;
	p_ptr->pr_got = got;
	p_ptr->update |= PU_BONUS;
}

static bool mon_mindless(monster_type *m_ptr);

/* Shared Senses: does somebody in the party who has it, and who is not far away, see or feel this enemy right now? */
bool powers_shared_sight(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind], *q_ptr;
	monster_type *m_ptr = &m_list[m_idx];
	int i;

	for (i = 1; i <= NumPlayers; i++) {
		q_ptr = Players[i];
		if (i == Ind || q_ptr->conn == NOT_CONNECTED || q_ptr->party != p_ptr->party || !inarea(&q_ptr->wpos, &p_ptr->wpos) || q_ptr->ghost) continue;
		if (!passive(q_ptr, PV_SHARED_SENSES) || distance(q_ptr->py, q_ptr->px, p_ptr->py, p_ptr->px) > 20) continue;
		if (!q_ptr->blind && (q_ptr->cave_flag[m_ptr->fy][m_ptr->fx] & CAVE_VIEW)) return(TRUE);
		if ((q_ptr->telepathy & ESP_ALL) && !mon_mindless(m_ptr) && distance(q_ptr->py, q_ptr->px, m_ptr->fy, m_ptr->fx) <= MAX_SIGHT) return(TRUE);
	}
	return(FALSE);
}

/* The same resistance from several people: every further one takes away 15% more of the damage */
static int party_stack(player_type *p_ptr, int typ) {
	int b;

	switch (typ) {
	case GF_FIRE: b = 0; break;
	case GF_COLD: case GF_ICE: b = 1; break;
	case GF_ELEC: b = 2; break;
	case GF_ACID: b = 3; break;
	case GF_POIS: b = 4; break;
	case GF_CONFUSION: b = 5; break;
	case GF_SOUND: b = 6; break;
	case GF_LITE: b = 7; break;
	case GF_DARK: b = 8; break;
	case GF_SHARDS: b = 9; break;
	case GF_NEXUS: b = 10; break;
	case GF_NETHER: b = 11; break;
	case GF_MANA: b = 13; break;
	default: return(100);
	}
	if (p_ptr->pr_num[b] < 2) return(100);
	return(p_ptr->pr_num[b] > 4 ? 55 : 100 - 15 * (p_ptr->pr_num[b] - 1));
}

/* A projection reaches a player: what is left of the damage? -1 = it doesn't get there at all. */
int powers_projected(int Ind, int who, int typ, int dam, bool friendly) {
	player_type *p_ptr = Players[Ind], *q_ptr;
	int i;

	if (friendly) return(dam);

	/* From outside of a ring of pure Force */
	if (who > 0 && ward_between(&p_ptr->wpos, m_list[who].fy, m_list[who].fx, p_ptr->py, p_ptr->px)) return(-1);

	if ((typ == GF_POIS || typ == GF_UNBREATH || typ == GF_WATERPOISON || typ == GF_VAPOUR) && passive(p_ptr, PV_BREATH_CONTROL)) {
		if (typ != GF_WATERPOISON) return(0);
		dam /= 2;
	}
	if (dam <= 0) return(dam);
	dam = (dam * party_stack(p_ptr, typ)) / 100;

	/* Ward Against the Dark: for the whole party */
	if (typ == GF_ELEC || typ == GF_NETHER || typ == GF_DISP_LIVING || typ == GF_OLD_DRAIN || typ == GF_LIFE_SLOW || typ == GF_CURSE || typ == GF_CAUSE || typ == GF_DARK) {
		for (i = 1; i <= NumPlayers; i++) {
			q_ptr = Players[i];
			if (i != Ind && (!p_ptr->party || q_ptr->party != p_ptr->party || !inarea(&q_ptr->wpos, &p_ptr->wpos) || distance(q_ptr->py, q_ptr->px, p_ptr->py, p_ptr->px) > MAX_SIGHT)) continue;
			if (!passive(q_ptr, PV_WARD_AGAINST_THE_DARK)) continue;
			dam = (dam + 1) / 2;
			break;
		}
	}
	if ((typ == GF_PSI || typ == GF_CONFUSION || typ == GF_BLIND || typ == GF_TERROR) && passive(p_ptr, PV_MIND_FORTRESS) && magik(75)) {
		msg_print(Ind, "\377gYour mind is a fortress.");
		return(0);
	}
	return(dam);
}

/* Lightning that a player makes himself */
int powers_projecting(int Ind, int typ, int dam) {
	if (typ == GF_ELEC && dam > 0) dam += (dam * passive_val(Players[Ind], PV_STORM_IN_THE_BLOOD, 25)) / 100;
	return(dam);
}

/* How many enemies are next to him? */
int powers_enemies(int Ind) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	int d, n = 0, m;

	if (!zcave) return(0);
	for (d = 0; d < 8; d++) {
		m = zcave[p_ptr->py + ddy_ddd[d]][p_ptr->px + ddx_ddd[d]].m_idx;
		if (m > 0 && !npc_peace(Ind, m) && !m_list[m].csleep) n++;
	}
	return(n);
}

/* An enemy hits a player in close combat: how much of it is left? Before armor. */
int powers_melee_taken(int Ind, int m_idx, int dam) {
	player_type *p_ptr = Players[Ind];
	int n;

	(void) m_idx;
	if ((n = passive_val(p_ptr, PV_ONE_AGAINST_MANY, 100)) && (n = (n * powers_enemies(Ind) * 8) / 100 - 8) > 0) dam = (dam * (100 - (n > 48 ? 48 : n))) / 100;
	return(dam);
}

/* May this enemy strike at all? */
bool powers_melee_stopped(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];

	if (m_ptr->fs_lift) return(TRUE);
	if (ward_between(&p_ptr->wpos, m_ptr->fy, m_ptr->fx, p_ptr->py, p_ptr->px)) return(TRUE);
	if (passive(p_ptr, PV_DREAD) && magik(15)) {
		if (p_ptr->mon_vis[m_idx]) msg_print(Ind, "\377gYour enemy hesitates.");
		return(TRUE);
	}
	return(FALSE);
}

/* An enemy has done so much damage in close combat */
void powers_melee_done(int Ind, int m_idx, int dam) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	int y, x, i;
	cave_type **zcave = getcave(&p_ptr->wpos);

	if (!m_ptr->r_idx || dam <= 0 || !zcave) return;

	if (passive(p_ptr, PV_RETALIATION)) {
		p_ptr->last_hurt = MAX(p_ptr->last_hurt, dam);
		p_ptr->last_hurt_t = 5;
	}

	if (passive(p_ptr, PV_PHANTOM_SHOVE) && magik(25) && !(race_inf(m_ptr)->flags1 & RF1_UNIQUE) && !(race_inf(m_ptr)->flags2 & RF2_NEVER_MOVE)) {
		for (i = 0; i < 2; i++) {
			y = m_ptr->fy + SGN(m_ptr->fy - p_ptr->py);
			x = m_ptr->fx + SGN(m_ptr->fx - p_ptr->px);
			if (!in_bounds(y, x) || !cave_empty_bold(zcave, y, x) || (zcave[y][x].info & CAVE_ICKY) != (zcave[m_ptr->fy][m_ptr->fx].info & CAVE_ICKY)) break;
			mon_move_to(m_idx, y, x);
		}
		if (i) msg_print(Ind, "\377gThe Force throws your enemy back.");
	}
}

/* Close combat of a player: k = damage before critical hits */
int powers_strike(int Ind, int m_idx, int slot, int k) {
	player_type *p_ptr = Players[Ind];
	int hurt = p_ptr->mhp > 0 ? 100 - (100 * MAX(0, p_ptr->chp)) / p_ptr->mhp : 0;

	if (k <= 0) return(k);
	k += (k * passive_val(p_ptr, PV_HATE_MAKES_STRONG, (hurt * 6) / 10)) / 100;
	if (p_ptr->last_hurt) {
		k += passive_val(p_ptr, PV_RETALIATION, MIN(p_ptr->last_hurt / 2, 20 + PLEV(p_ptr) * 3));
		p_ptr->last_hurt = p_ptr->last_hurt_t = 0;
	}
	if (p_ptr->tim_reckless) k *= 2;
	if (p_ptr->inventory[slot].tval == TV_AXE) k = own_saber_strike(Ind, slot, form_strike(Ind, m_idx, k));
	return(k);
}

/* It has landed */
void powers_struck(int Ind, int m_idx, int slot, int k) {
	player_type *p_ptr = Players[Ind];
	monster_race *r_ptr = race_inf(&m_list[m_idx]);

	if (p_ptr->inventory[slot].tval != TV_AXE) return;
	form_practice(Ind);
	if (k > 0 && !(r_ptr->flags3 & (RF3_UNDEAD | RF3_NONLIVING)) && passive(p_ptr, PV_HUNGER)) hp_player(Ind, MIN(1 + k / 20, 25), TRUE, TRUE);
}

/* Everything that hurts an enemy: how much does it really do? */
int powers_hurt_monster(int Ind, int m_idx, int dam) {
	monster_type *m_ptr = &m_list[m_idx];
	player_type *p_ptr = Players[Ind];

	if (dam <= 0) return(dam);
	if (m_ptr->fs_weak == p_ptr->id) dam = (dam * 115 + 50) / 100;
	if (m_ptr->fs_panic) dam = (dam * 130) / 100;
	if (m_ptr->fs_shatter == p_ptr->id) {
		m_ptr->fs_shatter = 0;
		dam = (dam * 5) / 2;
		msg_print(Ind, "\377GYou hit the shatterpoint!");
	}
	return(dam);
}

/* A player has killed somebody. Called while the enemy is still there. */
void powers_killed(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	monster_race *r_ptr = race_inf(m_ptr);
	int mana, i;

	if (passive(p_ptr, PV_KILLSTREAK) && r_ptr->level * 2 >= p_ptr->lev) {
		if (p_ptr->streak < 5) {
			p_ptr->streak++;
			p_ptr->update |= PU_BONUS;
			if (p_ptr->streak == 5) msg_print(Ind, "\377rNothing can stop you now!");
		}
		p_ptr->streak_t = 15;
	}

	/* Those who use powers have energy left */
	if (passive(p_ptr, PV_DRAIN_ENERGY) && p_ptr->cmp < p_ptr->mmp && r_ptr->freq_spell && !m_ptr->fs_forget &&
	    (r_ptr->flags5 || (r_ptr->flags4 & ~(RF4_ARROW_1 | RF4_ARROW_2 | RF4_ARROW_3 | RF4_ARROW_4 | RF4_BOULDER)) || r_ptr->flags6)) {
		mana = MIN(5 + r_ptr->level, p_ptr->mmp - p_ptr->cmp);
		p_ptr->cmp += mana;
		p_ptr->redraw |= PR_MANA;
		msg_format(Ind, "\377rYou take %d energy.", mana);
	}

	/* Whoever held or choked him has to stop */
	for (i = 1; i <= NumPlayers; i++) {
		if (Players[i]->wills_m == m_idx) Players[i]->wills_m = 0;
		if (Players[i]->choke_m == m_idx) Players[i]->choke_t = 0;
	}

	forms_duel_won(Ind, m_idx);
	kyber_drop(Ind, m_idx);
	saber_part_drop(Ind, m_idx);
}

/* Damage to a player, last of all: what does he feel now? */
int powers_take_hit(int Ind, int dam, cptr from) {
	player_type *p_ptr = Players[Ind], *q_ptr;
	int i, later;

	if (dam <= 0 || bypass_invuln || !strcmp(from, "life draining") || !strcmp(from, "starvation") || !strcmp(from, "old wounds")) return(dam);
	if (!strcmp(from, "poisoning") || !strcmp(from, "a mortal wound") || strstr(from, "bleeding")) return(dam);

	if (p_ptr->tim_reckless) dam *= 2;

	/* Retribution: he feels nothing, but others will */
	if (p_ptr->tim_retri) {
		p_ptr->retri_pool = MIN(p_ptr->retri_pool + dam, 30000);
		msg_format(Ind, "\377BYou hold back %d damage.", dam);
		return(0);
	}

	/* Guardian's Presence */
	if (p_ptr->party) for (i = 1; i <= NumPlayers; i++) {
		q_ptr = Players[i];
		if (i == Ind || q_ptr->party != p_ptr->party || !inarea(&q_ptr->wpos, &p_ptr->wpos)) continue;
		if (distance(q_ptr->py, q_ptr->px, p_ptr->py, p_ptr->px) > 10 || !passive(q_ptr, PV_GUARDIANS_PRESENCE)) continue;
		dam = (dam * (100 - passive_val(q_ptr, PV_GUARDIANS_PRESENCE, 10)) + 50) / 100;
		break;
	}

	if ((i = passive_val(p_ptr, PV_FEED_ON_PAIN, 20)) && p_ptr->cmp < p_ptr->mmp) {
		p_ptr->cmp = MIN(p_ptr->mmp, p_ptr->cmp + (dam * i) / 100);
		p_ptr->redraw |= PR_MANA;
	}

	/* Crucitorn: a half of it comes later */
	if (dam >= 10 && (later = passive_val(p_ptr, PV_CRUCITORN, dam / 2))) {
		p_ptr->cru_pool += later;
		dam -= later;
	}
	return(dam);
}


/* ------------------------------ Enemies under an influence ------------------------------ */

/* Put an enemy somewhere else */
void mon_move_to(int m_idx, int y, int x) {
	monster_type *m_ptr = &m_list[m_idx];
	cave_type **zcave = getcave(&m_ptr->wpos);
	int oy = m_ptr->fy, ox = m_ptr->fx;

	if (!zcave) return;
	zcave[oy][ox].m_idx = 0;
	m_ptr->fy = y;
	m_ptr->fx = x;
	zcave[y][x].m_idx = m_idx;
	update_mon(m_idx, TRUE);
	everyone_lite_spot(&m_ptr->wpos, oy, ox);
	everyone_lite_spot(&m_ptr->wpos, y, x);
}

/* One step towards a grid. FALSE: he can't get any closer */
static bool mon_step_to(int m_idx, int ty, int tx) {
	monster_type *m_ptr = &m_list[m_idx];
	monster_race *r_ptr = race_inf(m_ptr);
	cave_type **zcave = getcave(&m_ptr->wpos);
	int d, y, x, k, best = 9999, by = 0, bx = 0;

	if (!zcave || (r_ptr->flags2 & RF2_NEVER_MOVE) || m_ptr->no_move) return(FALSE);
	for (d = 0; d < 8; d++) {
		y = m_ptr->fy + ddy_ddd[d];
		x = m_ptr->fx + ddx_ddd[d];
		if (!in_bounds(y, x) || !cave_empty_bold(zcave, y, x) || !monster_can_cross_terrain(zcave[y][x].feat, r_ptr, FALSE, zcave[y][x].info)) continue;
		if (zcave[y][x].feat == FEAT_GLYPH || zcave[y][x].feat == FEAT_RUNE || ward_between(&m_ptr->wpos, m_ptr->fy, m_ptr->fx, y, x)) continue;
		k = distance(y, x, ty, tx);
		if (k < best) { best = k; by = y; bx = x; }
	}
	if (best > distance(m_ptr->fy, m_ptr->fx, ty, tx)) return(FALSE);
	mon_move_to(m_idx, by, bx);
	return(TRUE);
}

static bool mon_strong(monster_type *m_ptr) {
	monster_race *r_ptr = race_inf(m_ptr);

	return((r_ptr->flags1 & RF1_UNIQUE) || (r_ptr->flags7 & RF7_NAZGUL));
}
static bool mon_mindless(monster_type *m_ptr) {
	monster_race *r_ptr = race_inf(m_ptr);

	return(is_droid(r_ptr) || (r_ptr->flags2 & RF2_EMPTY_MIND) || (r_ptr->flags3 & RF3_NONLIVING));
}
static bool mon_alive(monster_type *m_ptr) {
	monster_race *r_ptr = race_inf(m_ptr);

	return(!is_droid(r_ptr) && !(r_ptr->flags3 & (RF3_NONLIVING | RF3_UNDEAD)) && !strchr("Egv", r_ptr->d_char));
}

/* The nearest of his friends, for somebody who has turned against them */
static int mon_find_friend(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx], *t_ptr;
	int i, d, best = 13, who = 0;

	for (i = 1; i < m_max; i++) {
		t_ptr = &m_list[i];
		if (i == m_idx || !t_ptr->r_idx || !inarea(&t_ptr->wpos, &m_ptr->wpos)) continue;
		if (t_ptr->owner || t_ptr->pet || t_ptr->questor || t_ptr->special || t_ptr->fs_turn || (t_ptr->status & M_STATUS_FRIENDLY)) continue;
		if (npc_role(t_ptr->r_idx) > NPC_ENEMY || (race_inf(t_ptr)->flags7 & (RF7_NO_DEATH | RF7_NO_TARGET))) continue;
		if ((d = distance(t_ptr->fy, t_ptr->fx, m_ptr->fy, m_ptr->fx)) >= best) continue;
		if (!los(&m_ptr->wpos, m_ptr->fy, m_ptr->fx, t_ptr->fy, t_ptr->fx)) continue;
		best = d;
		who = i;
	}
	return(who);
}

/* An enemy may act now. Returns TRUE if that was it: he is under somebody's influence. */
bool powers_monster_turn(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];
	monster_race *r_ptr = race_inf(m_ptr);
	player_type *p_ptr;
	int i, foe;

	if (m_ptr->fs_lift) m_ptr->fs_lift--;
	if (m_ptr->fs_disarm) m_ptr->fs_disarm--;
	if (m_ptr->fs_panic) {
		m_ptr->fs_panic--;
		if (m_ptr->monfear < 5) m_ptr->monfear = 5;
		m_ptr->monfear_gone = 0;
	}
	if (m_ptr->csleep || m_ptr->stunned > 100 || !getcave(&m_ptr->wpos)) return(FALSE);

	/* Somebody holds him with all his will */
	if (m_ptr->fs_held) {
		m_ptr->fs_held--;
		return(TRUE);
	}

	/* He fights against his own friends */
	if (m_ptr->fs_turn) {
		if (!--m_ptr->fs_turn) msg_print_near_monster(m_idx, "comes to his senses.");
		if (!(foe = mon_find_friend(m_idx))) return(m_ptr->fs_turn > 0); /* he just stands there */
		if (npc_attack(m_idx, foe)) return(TRUE);
		(void)mon_step_to(m_idx, m_list[foe].fy, m_list[foe].fx);
		return(TRUE);
	}

	/* He has heard something over there */
	if (m_ptr->fs_lure) {
		if (distance(m_ptr->fy, m_ptr->fx, m_ptr->fs_lure_y, m_ptr->fs_lure_x) <= 1 || m_ptr->hp < m_ptr->fs_lure_hp) m_ptr->fs_lure = 0;
		else {
			m_ptr->fs_lure--;
			(void)mon_step_to(m_idx, m_ptr->fs_lure_y, m_ptr->fs_lure_x);
			return(TRUE);
		}
	}

	for (i = 1; i <= NumPlayers; i++) {
		p_ptr = Players[i];
		if (p_ptr->conn == NOT_CONNECTED || !inarea(&p_ptr->wpos, &m_ptr->wpos)) continue;

		/* Weak ones run when they see a Sith Master who is feared */
		if (passive(p_ptr, PV_DREAD) && r_ptr->level * 2 < p_ptr->lev && !mon_strong(m_ptr) && !(r_ptr->flags3 & RF3_NO_FEAR) && !m_ptr->monfear && !npc_peace(i, m_idx) &&
		    distance(p_ptr->py, p_ptr->px, m_ptr->fy, m_ptr->fx) <= 12 && los(&m_ptr->wpos, p_ptr->py, p_ptr->px, m_ptr->fy, m_ptr->fx)) {
			m_ptr->monfear = 20;
			m_ptr->monfear_gone = 0;
		}

		/* The false one looks so real */
		if (p_ptr->double_t && !mon_mindless(m_ptr) && !npc_peace(i, m_idx) && distance(p_ptr->double_y, p_ptr->double_x, m_ptr->fy, m_ptr->fx) <= 16 &&
		    magik(mon_strong(m_ptr) ? 45 : 85) && los(&m_ptr->wpos, p_ptr->double_y, p_ptr->double_x, m_ptr->fy, m_ptr->fx)) {
			if (distance(p_ptr->double_y, p_ptr->double_x, m_ptr->fy, m_ptr->fx) <= 1) {
				if (!rand_int(4)) msg_print_near_monster(m_idx, "strikes at thin air.");
			} else (void)mon_step_to(m_idx, p_ptr->double_y, p_ptr->double_x);
			return(TRUE);
		}
	}
	return(FALSE);
}

/* Weak Minds: does he simply look past this player? Always the same ones do. */
bool powers_overlooked(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];

	if (!passive(p_ptr, PV_WEAK_MINDS)) return(FALSE);
	if (race_inf(m_ptr)->level * 2 > p_ptr->lev || mon_strong(m_ptr) || mon_mindless(m_ptr) || m_ptr->hp < m_ptr->maxhp) return(FALSE);
	return(m_idx % 3 == 0);
}

#define GUNS4	(RF4_ARROW_1 | RF4_ARROW_2 | RF4_ARROW_3 | RF4_ARROW_4 | RF4_ROCKET)
#define GUNS5	(RF5_BO_ACID | RF5_BO_ELEC | RF5_BO_FIRE | RF5_BO_COLD | RF5_BO_PLAS | RF5_MISSILE)

/* Are the bolts of this one shot with something that he holds in his hands? (Not lightning, and no animals) */
static bool mon_bolts_are_guns(int m_idx) {
	return(strchr("pthuUoOkK", race_inf(&m_list[m_idx])->d_char) && !monster_saber_voice(m_idx));
}

/* Has he got a blaster or something like that? */
static bool mon_has_gun(int m_idx) {
	monster_race *r_ptr = race_inf(&m_list[m_idx]);

	return((r_ptr->flags4 & GUNS4) || ((r_ptr->flags5 & GUNS5) && mon_bolts_are_guns(m_idx)));
}

/* Which powers has he left? */
void powers_mask(int m_idx, u32b *f4, u32b *f5, u32b *f6, u32b *f0) {
	monster_type *m_ptr = &m_list[m_idx];
	u32b guns = GUNS4;

	if (m_ptr->fs_forget) {
		*f4 &= guns | RF4_BOULDER;
		*f5 = *f6 = *f0 = 0;
	}
	if (m_ptr->fs_disarm || m_ptr->fs_nogun) {
		*f4 &= ~guns;
		if (mon_bolts_are_guns(m_idx)) *f5 &= ~GUNS5;
	}
}

/* May he use a power or a blaster against this player at all? */
bool powers_shot_stopped(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];

	return(m_ptr->fs_held || ward_between(&p_ptr->wpos, m_ptr->fy, m_ptr->fx, p_ptr->py, p_ptr->px));
}


/* ------------------------------ The ring of pure Force ------------------------------ */

static bool ward_in(player_type *p_ptr, int y, int x) {
	return(distance(p_ptr->ward_y, p_ptr->ward_x, y, x) <= p_ptr->ward_r);
}

/* Is there the edge of such a ring between these two grids, seen from outside? (From 1 to 2) */
bool ward_between(struct worldpos *wpos, int y1, int x1, int y2, int x2) {
	player_type *p_ptr;
	int i;

	for (i = 1; i <= NumPlayers; i++) {
		p_ptr = Players[i];
		if (!p_ptr->ward_t || !inarea(&p_ptr->ward_wpos, wpos)) continue;
		if (ward_in(p_ptr, y2, x2) != ward_in(p_ptr, y1, x1)) return(TRUE);
	}
	return(FALSE);
}

/* Nobody can appear in there */
bool ward_at(struct worldpos *wpos, int y, int x) {
	int i;

	for (i = 1; i <= NumPlayers; i++) if (Players[i]->ward_t && inarea(&Players[i]->ward_wpos, wpos) && ward_in(Players[i], y, x)) return(TRUE);
	return(FALSE);
}


/* ------------------------------ Things to see ------------------------------ */

/* Show something for a moment. everyone_lite_spot() takes it away again. */
static void powers_show(struct worldpos *wpos, int y, int x, byte a, char c) {
	player_type *p_ptr;
	int i, dispy, dispx;

	for (i = 1; i <= NumPlayers; i++) {
		p_ptr = Players[i]; /* panel_contains() needs this name */
		if (p_ptr->conn == NOT_CONNECTED || !inarea(&p_ptr->wpos, wpos) || p_ptr->blind) continue;
		if (!panel_contains(y, x) || !player_has_los_bold(i, y, x)) continue;
		if (y == p_ptr->py && x == p_ptr->px) continue;
		dispx = x - p_ptr->panel_col_prt;
		dispy = y - p_ptr->panel_row_prt;
		p_ptr->scr_info[dispy][dispx].c = c;
		p_ptr->scr_info[dispy][dispx].a = a;
#ifdef GRAPHICS_BG_MASK
		Send_char(i, dispx, dispy, a, c, 0, 0);
#else
		Send_char(i, dispx, dispy, a, c);
#endif
	}
}

static void ward_show(int Ind, bool on) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->ward_wpos);
	int y, x;

	if (!zcave) return;
	for (y = p_ptr->ward_y - p_ptr->ward_r - 1; y <= p_ptr->ward_y + p_ptr->ward_r + 1; y++)
	for (x = p_ptr->ward_x - p_ptr->ward_r - 1; x <= p_ptr->ward_x + p_ptr->ward_r + 1; x++) {
		if (!in_bounds(y, x) || distance(p_ptr->ward_y, p_ptr->ward_x, y, x) != p_ptr->ward_r + 1) continue;
		if (!on) everyone_lite_spot(&p_ptr->ward_wpos, y, x);
		else if (!zcave[y][x].m_idx && cave_floor_bold(zcave, y, x)) powers_show(&p_ptr->ward_wpos, y, x, TERM_L_BLUE, '*');
	}
}


/* ------------------------------ Time goes by ------------------------------ */

/* A state that ends. Returns TRUE when it has just run out. */
static bool run_down(s16b *t) {
	if (!*t) return(FALSE);
	(*t)--;
	return(*t == 0);
}

static void retribution(int Ind) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr;
	int list[64], n = 0, i, dam;
	struct worldpos wpos = p_ptr->wpos;

	for (i = 1; i < m_max && n < 64; i++) {
		m_ptr = &m_list[i];
		if (!m_ptr->r_idx || !inarea(&m_ptr->wpos, &wpos) || npc_peace(Ind, i)) continue;
		if (distance(m_ptr->fy, m_ptr->fx, p_ptr->py, p_ptr->px) > p_ptr->retri_rad || !projectable(&wpos, p_ptr->py, p_ptr->px, m_ptr->fy, m_ptr->fx, MAX_RANGE)) continue;
		list[n++] = i;
	}
	dam = p_ptr->retri_pool;
	p_ptr->retri_pool = 0;
	if (!dam) {
		msg_print(Ind, "\377BYou held back nothing.");
		return;
	}
	msg_format(Ind, "\377BYou let go of %d damage!", dam);
	msg_format_near(Ind, "\377B%s lets go of all that was held back!", p_ptr->name);
#ifdef USE_SOUND_2010
	sound(Ind, "force_push", NULL, SFX_TYPE_COMMAND, TRUE);
#endif
	/* (only to be seen) */
	(void)project(0 - Ind, p_ptr->retri_rad, &wpos, p_ptr->py, p_ptr->px, 0, GF_FORCE, PROJECT_NORF | PROJECT_NODF | PROJECT_JUMP | PROJECT_GRID, "");
	for (i = 0; i < n; i++) {
		if (Ind > NumPlayers || Players[Ind] != p_ptr) return;
		if (m_list[list[i]].r_idx) powers_harm(Ind, list[i], dam / n, GF_MISSILE, " pays you back for");
	}
}

/* Hurt one enemy, wherever he is. Nothing stops it. */
void powers_harm(int Ind, int m_idx, int dam, int typ, char *attacker) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	struct worldpos wpos = m_ptr->wpos;
	char buf[80];

	snprintf(buf, sizeof(buf), "%s%s", p_ptr->name, attacker);
	(void)project(0 - Ind, 0, &wpos, m_ptr->fy, m_ptr->fx, dam, typ, PROJECT_NORF | PROJECT_NODF | PROJECT_NODO | PROJECT_JUMP | PROJECT_HIDE | PROJECT_KILL, buf);
}

/* Once for each turn of a player. Returns FALSE if he is dead or gone after that. */
bool powers_tick(int Ind) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr;
	cave_type **zcave = getcave(&p_ptr->wpos);
	int i, d, m, dam;

	party_resist(Ind);

	/* Passives */
	if (run_down(&p_ptr->streak_t)) {
		p_ptr->streak = 0;
		p_ptr->update |= PU_BONUS;
	}
	if (run_down(&p_ptr->last_hurt_t)) p_ptr->last_hurt = 0;
	if (p_ptr->cru_pool > 0) {
		dam = MIN(p_ptr->cru_pool, p_ptr->cru_pool / 5 + 1);
		p_ptr->cru_pool -= dam;
		take_hit(Ind, dam, "old wounds", 0);
		if (Ind > NumPlayers || Players[Ind] != p_ptr || p_ptr->death || p_ptr->ghost) return(FALSE);
	}
	if (zcave && p_ptr->wpos.wz && passive(p_ptr, PV_SENSE_DANGER)) {
		int y, x;
		struct c_special *cs_ptr;

		for (y = p_ptr->py - 3; y <= p_ptr->py + 3; y++) for (x = p_ptr->px - 3; x <= p_ptr->px + 3; x++) {
			if (!in_bounds(y, x) || !(cs_ptr = GetCS(&zcave[y][x], CS_TRAPS)) || cs_ptr->sc.trap.found) continue;
			if (!projectable(&p_ptr->wpos, p_ptr->py, p_ptr->px, y, x, 5)) continue;
			trap_found(&p_ptr->wpos, y, x);
			p_ptr->cave_flag[y][x] |= CAVE_MARK;
			lite_spot(Ind, y, x);
			disturb(Ind, 1, 0);
			msg_print(Ind, "\377gYou feel danger ahead.");
		}
	}

	/* Techniques */
	if (run_down(&p_ptr->tim_wallrun)) {
		msg_print(Ind, "Your feet are back on the ground.");
		p_ptr->update |= PU_BONUS;
	}
	if (run_down(&p_ptr->tim_flow)) {
		msg_print(Ind, "You stop dodging.");
		p_ptr->update |= PU_BONUS;
	}
	if (run_down(&p_ptr->tim_reflexes)) {
		msg_print(Ind, "\377yYou are exhausted.");
		p_ptr->tim_exhausted = TRUE;
		set_slow(Ind, p_ptr->slow + 12);
		p_ptr->tim_exhausted = FALSE;
	}
	if (run_down(&p_ptr->tim_reckless)) msg_print(Ind, "Your fury cools down.");
	if (run_down(&p_ptr->tim_hate)) {
		msg_print(Ind, "\377yThe hate leaves you, and all your strength with it.");
		p_ptr->update |= PU_BONUS;
		p_ptr->tim_exhausted = TRUE;
		set_slow(Ind, p_ptr->slow + 15);
		p_ptr->tim_exhausted = FALSE;
	}
	if (run_down(&p_ptr->tim_retri)) {
		retribution(Ind);
		if (Ind > NumPlayers || Players[Ind] != p_ptr) return(FALSE);
	}
	if (run_down(&p_ptr->double_t)) {
		everyone_lite_spot(&p_ptr->double_wpos, p_ptr->double_y, p_ptr->double_x);
		msg_print(Ind, "Your double fades away.");
	}
	if (p_ptr->double_t && !inarea(&p_ptr->wpos, &p_ptr->double_wpos)) p_ptr->double_t = 0;
	if (p_ptr->ward_t && (run_down(&p_ptr->ward_t) || !inarea(&p_ptr->wpos, &p_ptr->ward_wpos))) {
		p_ptr->ward_t = 0;
		ward_show(Ind, FALSE);
		msg_print(Ind, "\377yThe ring of Force around you breaks down.");
	}

	if (p_ptr->tim_static) {
		if (run_down(&p_ptr->tim_static)) msg_print(Ind, "The sparks around you die out.");
		else if (zcave) for (d = 0; d < 8; d++) {
			m = zcave[p_ptr->py + ddy_ddd[d]][p_ptr->px + ddx_ddd[d]].m_idx;
			if (m <= 0 || npc_peace(Ind, m) || m_list[m].csleep) continue;
			powers_harm(Ind, m, p_ptr->static_dam, GF_ELEC, "'s static field shocks you for");
			if (Ind > NumPlayers || Players[Ind] != p_ptr) return(FALSE);
		}
	}

	/* Battle of Wills */
	if (p_ptr->wills_m) {
		m_ptr = &m_list[p_ptr->wills_m];
		if (!m_ptr->r_idx || m_ptr->r_idx != p_ptr->wills_r || !inarea(&m_ptr->wpos, &p_ptr->wpos) || p_ptr->py != p_ptr->wills_y || p_ptr->px != p_ptr->wills_x ||
		    p_ptr->confused || p_ptr->paralyzed || p_ptr->stun > 50 || !target_able(Ind, p_ptr->wills_m)) powers_break_will(Ind);
		else if (p_ptr->cmp < 4) powers_break_will(Ind);
		else {
			p_ptr->cmp -= 4;
			p_ptr->redraw |= PR_MANA;
			m_ptr->fs_held = 3;
		}
	}

	/* Slow Suffocation: it goes on behind walls, as long as both are on this floor */
	if (p_ptr->choke_t) {
		m_ptr = &m_list[p_ptr->choke_m];
		if (!m_ptr->r_idx || m_ptr->r_idx != p_ptr->choke_r || !inarea(&m_ptr->wpos, &p_ptr->wpos)) p_ptr->choke_t = 0;
		else {
			dam = p_ptr->choke_dam;
			p_ptr->choke_dam += p_ptr->choke_dam / 7 + 1;
			p_ptr->choke_t--;
			powers_harm(Ind, p_ptr->choke_m, dam, GF_MISSILE, " chokes you for");
			if (Ind > NumPlayers || Players[Ind] != p_ptr) return(FALSE);
		}
	}

	(void) i;
	return(TRUE);
}

/* He has died: nothing goes on */
void powers_end(int Ind) {
	player_type *p_ptr = Players[Ind];

	powers_break_will(Ind);
	if (p_ptr->ward_t) ward_show(Ind, FALSE);
	p_ptr->streak = p_ptr->streak_t = p_ptr->last_hurt_t = p_ptr->double_t = p_ptr->ward_t = p_ptr->choke_t = p_ptr->orb_t = p_ptr->kyber_strokes = 0;
	p_ptr->last_hurt = p_ptr->cru_pool = p_ptr->retri_pool = 0;
	p_ptr->tim_wallrun = p_ptr->tim_flow = p_ptr->tim_reflexes = p_ptr->tim_reckless = p_ptr->tim_hate = p_ptr->tim_static = p_ptr->tim_retri = 0;
	p_ptr->update |= PU_BONUS;
}

/* He does something else */
void powers_break_will(int Ind) {
	player_type *p_ptr = Players[Ind];

	if (!p_ptr->wills_m) return;
	if (m_list[p_ptr->wills_m].r_idx) m_list[p_ptr->wills_m].fs_held = 0;
	p_ptr->wills_m = 0;
	msg_print(Ind, "\377yYou let go of your enemy.");
}

/* In every frame: what moves or has to be drawn again */
void powers_frame(int Ind) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave;
	int y, x;

	if (p_ptr->ward_t && !(turn % (cfg.fps / 6 + 1))) ward_show(Ind, TRUE);
	if (p_ptr->double_t && !(turn % (cfg.fps / 10 + 1))) powers_show(&p_ptr->double_wpos, p_ptr->double_y, p_ptr->double_x, TERM_WHITE, '@');

	/* Ball Lightning */
	if (!p_ptr->orb_t || (turn % (cfg.fps / 5 + 1))) return;
	if (!inarea(&p_ptr->orb_wpos, &p_ptr->wpos) || !(zcave = getcave(&p_ptr->orb_wpos))) {
		p_ptr->orb_t = 0;
		return;
	}
	everyone_lite_spot(&p_ptr->orb_wpos, p_ptr->orb_y, p_ptr->orb_x);
	p_ptr->orb_n++;
	y = p_ptr->orb_oy + (p_ptr->orb_dy * p_ptr->orb_n + (p_ptr->orb_dy >= 0 ? 50 : -50)) / 100;
	x = p_ptr->orb_ox + (p_ptr->orb_dx * p_ptr->orb_n + (p_ptr->orb_dx >= 0 ? 50 : -50)) / 100;
	if (!in_bounds(y, x) || !cave_contact(zcave, y, x) || !--p_ptr->orb_t) {
		p_ptr->orb_t = 0;
		return;
	}
	p_ptr->orb_y = y;
	p_ptr->orb_x = x;
	{
		char buf[80];
		struct worldpos wpos = p_ptr->orb_wpos;

		snprintf(buf, sizeof(buf), "%s's ball lightning shocks you for", p_ptr->name);
		(void)project(0 - Ind, 1, &wpos, y, x, p_ptr->orb_dam, GF_ELEC, PROJECT_NORF | PROJECT_NODF | PROJECT_NODO | PROJECT_JUMP | PROJECT_KILL | PROJECT_FULL, buf);
	}
	if (Ind > NumPlayers || Players[Ind] != p_ptr) return;
	powers_show(&p_ptr->orb_wpos, y, x, TERM_ELEC, '*');
}


/* ------------------------------ Techniques ------------------------------ */

/* Who is meant? 0 = nobody */
static int aim_at(int Ind, int dir) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	int i, y = p_ptr->py, x = p_ptr->px;

	if (!zcave) return(0);
	if (dir == 5) {
		if (target_okay(Ind) && p_ptr->target_who > 0) return(p_ptr->target_who);
		msg_print(Ind, "\377yYou have no target.");
		return(0);
	}
	if (dir < 1 || dir > 9) return(0);
	for (i = 0; i < MAX_RANGE; i++) {
		y += ddy[dir];
		x += ddx[dir];
		if (!in_bounds(y, x)) break;
		if (zcave[y][x].m_idx > 0 && !npc_peace(Ind, zcave[y][x].m_idx)) return(zcave[y][x].m_idx);
		if (!cave_contact(zcave, y, x)) break;
	}
	msg_print(Ind, "\377yThere is nobody in that direction.");
	return(0);
}

/* Where to? The target or the last free grid in that direction. */
static bool aim_grid(int Ind, int dir, int *yp, int *xp) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	int i, y = p_ptr->py, x = p_ptr->px;

	if (!zcave) return(FALSE);
	if (dir == 5) {
		if (!target_okay(Ind)) {
			msg_print(Ind, "\377yYou have no target.");
			return(FALSE);
		}
		*yp = p_ptr->target_row;
		*xp = p_ptr->target_col;
		return(TRUE);
	}
	if (dir < 1 || dir > 9) return(FALSE);
	for (i = 0; i < MAX_RANGE; i++) {
		if (!in_bounds(y + ddy[dir], x + ddx[dir]) || !cave_contact(zcave, y + ddy[dir], x + ddx[dir])) break;
		y += ddy[dir];
		x += ddx[dir];
	}
	*yp = y;
	*xp = x;
	return(i > 0);
}

/* Does he resist? Strong minds do. */
static bool too_strong(int Ind, int m_idx, int bonus, bool mind) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	monster_race *r_ptr = race_inf(m_ptr);
	int power = p_ptr->lev + bonus;

	if (mind && passive(p_ptr, PV_WEAK_MINDS)) power += 15;
	if (mind && (mon_mindless(m_ptr) || (r_ptr->flags9 & RF9_IM_PSI))) return(TRUE);
	return(r_ptr->level + (mon_strong(m_ptr) ? 25 : 0) >= power + rand_int(20));
}
/* ..and tell the player */
static bool holds_out(int Ind, int m_idx, int bonus, bool mind) {
	player_type *p_ptr = Players[Ind];
	char m_name[MNAME_LEN];

	if (!too_strong(Ind, m_idx, bonus, mind)) return(FALSE);
	if (p_ptr->mon_vis[m_idx]) {
		monster_desc(Ind, m_name, m_idx, 0);
		msg_format(Ind, "%^s is unaffected.", m_name);
	}
	return(TRUE);
}

/* All enemies in sight. Returns how many. */
#define MAX_SEEN 200
static int in_sight(int Ind, int *list) {
	player_type *p_ptr = Players[Ind];
	int i, n = 0;

	for (i = 1; i < m_max && n < MAX_SEEN; i++) {
		if (!m_list[i].r_idx || !inarea(&m_list[i].wpos, &p_ptr->wpos) || npc_peace(Ind, i)) continue;
		if (m_list[i].owner == p_ptr->id || m_list[i].pet || (m_list[i].status & M_STATUS_FRIENDLY)) continue;
		if (distance(m_list[i].fy, m_list[i].fx, p_ptr->py, p_ptr->px) > MAX_RANGE || !player_has_los_bold(Ind, m_list[i].fy, m_list[i].fx)) continue;
		list[n++] = i;
	}
	return(n);
}

static void tell(int Ind, int m_idx, cptr what) {
	char m_name[MNAME_LEN];

	if (!Players[Ind]->mon_vis[m_idx]) return;
	monster_desc(Ind, m_name, m_idx, 0);
	msg_format(Ind, "%^s %s", m_name, what);
}

/* Force Push: the enemy that was hit by it, see GF_FORCE in project_m() */
static int force_hit = 0;
void powers_force_hit(int m_idx) {
	force_hit = m_idx;
}

/* Push an enemy one grid further, together with those who stand behind him.
 * FALSE: there is no room, or somebody in the way does not move. */
#define SHOVE_ROW	4	/* so many can stand behind him */
static bool shove(int Ind, int m_idx, int dy, int dx, int row) {
	monster_type *m_ptr = &m_list[m_idx];
	monster_race *r_ptr = race_inf(m_ptr);
	cave_type **zcave = getcave(&m_ptr->wpos), *c_ptr;
	int y = m_ptr->fy + dy, x = m_ptr->fx + dx;

	if (!zcave || !in_bounds(y, x) || (r_ptr->flags2 & RF2_NEVER_MOVE)) return(FALSE);
	if (m_ptr->questor || m_ptr->special || m_ptr->pet || m_ptr->owner) return(FALSE);
	c_ptr = &zcave[y][x];
	/* Nobody is pushed into something where he can't live, or in or out of a vault */
	if (!cave_floor_bold(zcave, y, x) || !monster_can_cross_terrain(c_ptr->feat, r_ptr, FALSE, c_ptr->info)) return(FALSE);
	if (c_ptr->feat == FEAT_GLYPH || c_ptr->feat == FEAT_RUNE || ward_between(&m_ptr->wpos, m_ptr->fy, m_ptr->fx, y, x)) return(FALSE);
	if ((c_ptr->info & CAVE_ICKY) != (zcave[m_ptr->fy][m_ptr->fx].info & CAVE_ICKY)) return(FALSE);
	if (c_ptr->m_idx) {
		if (c_ptr->m_idx < 0 || row >= SHOVE_ROW) return(FALSE);
		if (npc_peace(Ind, c_ptr->m_idx) || mon_strong(&m_list[c_ptr->m_idx])) return(FALSE);
		if (!shove(Ind, c_ptr->m_idx, dy, dx, row + 1)) return(FALSE);
	}
	mon_move_to(m_idx, y, x);
	return(TRUE);
}

/* What does he resist, and what not? */
static void read_weakness(int Ind, int m_idx) {
	monster_race *r_ptr = race_inf(&m_list[m_idx]);
	char m_name[MNAME_LEN], buf[MAX_CHARS_WIDE];
	static const struct { u32b im, sus; cptr name; } el[5] = {
		{ RF3_IM_FIRE, RF3_SUSCEP_FIRE, "fire" }, { RF3_IM_COLD, RF3_SUSCEP_COLD, "cold" }, { RF3_IM_ELEC, 0, "lightning" },
		{ RF3_IM_ACID, 0, "acid" }, { RF3_IM_POIS, 0, "poison" } };
	int i;

	monster_desc(Ind, m_name, m_idx, 0);
	msg_format(Ind, "\377G%^s: level %d, %d of %d health, armor %d, speed %+d.", m_name, r_ptr->level, m_list[m_idx].hp, m_list[m_idx].maxhp, m_list[m_idx].ac, m_list[m_idx].mspeed - 110);
	buf[0] = 0;
	for (i = 0; i < 5; i++) if (r_ptr->flags3 & el[i].im) strcat(strcat(buf, buf[0] ? ", " : ""), el[i].name);
	if (r_ptr->flags3 & RF3_NO_SLEEP) strcat(strcat(buf, buf[0] ? ", " : ""), "sleep");
	if (r_ptr->flags3 & RF3_NO_CONF) strcat(strcat(buf, buf[0] ? ", " : ""), "confusion");
	if (r_ptr->flags3 & RF3_NO_STUN) strcat(strcat(buf, buf[0] ? ", " : ""), "stun");
	if (r_ptr->flags9 & RF9_IM_PSI) strcat(strcat(buf, buf[0] ? ", " : ""), "attacks on the mind");
	msg_format(Ind, "\377GImmune to: %s.", buf[0] ? buf : "nothing");
	buf[0] = 0;
	for (i = 0; i < 5; i++) if (r_ptr->flags3 & el[i].sus) strcat(strcat(buf, buf[0] ? ", " : ""), el[i].name);
	if (r_ptr->flags3 & RF3_HURT_LITE) strcat(strcat(buf, buf[0] ? ", " : ""), "bright light");
	if (buf[0]) msg_format(Ind, "\377GEspecially weak against: %s.", buf);
}

/* The nearest piece of rock */
static bool find_rock(int Ind, int *yp, int *xp) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	int y, x, d, best = 9;

	for (y = p_ptr->py - 7; y <= p_ptr->py + 7; y++) for (x = p_ptr->px - 7; x <= p_ptr->px + 7; x++) {
		if (!in_bounds(y, x) || cave_floor_bold(zcave, y, x) || (zcave[y][x].info & CAVE_ICKY)) continue;
		if (!(f_info[zcave[y][x].feat].flags1 & FF1_WALL) || !(f_info[zcave[y][x].feat].flags1 & FF1_TUNNELABLE) || (f_info[zcave[y][x].feat].flags2 & FF2_NO_TFORM)) continue;
		if ((f_info[zcave[y][x].feat].flags1 & FF1_PERMANENT) || (d = distance(y, x, p_ptr->py, p_ptr->px)) >= best) continue;
		best = d;
		*yp = y;
		*xp = x;
	}
	return(best < 9);
}

/* Returns FALSE if nothing happened, then it costs nothing */
bool force_power(int Ind, int what, int dir, int a, int b) {
	player_type *p_ptr = Players[Ind], *q_ptr;
	struct worldpos wpos = p_ptr->wpos;
	cave_type **zcave = getcave(&wpos);
	monster_type *m_ptr;
	monster_race *r_ptr;
	int list[MAX_SEEN], n, i, j, m = 0, y, x, dam, y2;
	char buf[80];
	object_type *o_ptr;

	if (!zcave) return(FALSE);

	switch (what) {
	case FP_LIFT:
		if (!aim_grid(Ind, dir, &y, &x)) return(FALSE);
		if (dir != 5 && (m = aim_at(Ind, dir))) { y = m_list[m].fy; x = m_list[m].fx; }
		for (i = 1, n = 0; i < m_max; i++) {
			m_ptr = &m_list[i];
			if (!m_ptr->r_idx || !inarea(&m_ptr->wpos, &wpos) || distance(m_ptr->fy, m_ptr->fx, y, x) > b || npc_peace(Ind, i)) continue;
			if (!projectable(&wpos, y, x, m_ptr->fy, m_ptr->fx, MAX_RANGE)) continue;
			m_ptr->csleep = 0;
			n++;
			if (holds_out(Ind, i, 25, FALSE)) continue;
			j = mon_strong(m_ptr) ? MAX(2, a / 3) : a;
			m_ptr->fs_lift = MAX(m_ptr->fs_lift, j);
			m_ptr->no_move = MAX(m_ptr->no_move, j);
			tell(Ind, i, "is lifted off the ground!");
		}
		return(n > 0);

	case FP_DISARM:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_ptr = &m_list[m];
		m_ptr->csleep = 0;
		if (!mon_has_gun(m)) {
			tell(Ind, m, "has no blaster.");
			return(FALSE);
		}
		if (holds_out(Ind, m, 20, FALSE)) return(TRUE);
		m_ptr->fs_disarm = mon_strong(m_ptr) ? a / 3 : a;
		tell(Ind, m, "loses his blaster!");
		return(TRUE);

	case FP_BOULDER:
		if (!find_rock(Ind, &y, &x)) {
			msg_print(Ind, "\377yThere is no rock close to you that you could tear out.");
			return(FALSE);
		}
		if (dir == 5 && !target_okay(Ind)) {
			msg_print(Ind, "\377yYou have no target.");
			return(FALSE);
		}
		(void)twall(Ind, &wpos, y, x, FEAT_FLOOR);
		(void)fire_bolt(Ind, GF_BOULDER, dir, a, " hurls a boulder for");
		return(TRUE);

	case FP_WALLRUN:
		if (!p_ptr->tim_wallrun) msg_print(Ind, "\377BNothing is too steep for you now.");
		p_ptr->tim_wallrun = MAX(p_ptr->tim_wallrun, a);
		p_ptr->update |= PU_BONUS;
		return(TRUE);

	case FP_RUSH: {
		int py[MAX_RANGE], px[MAX_RANGE], num = 0, ly = 0, lx = 0;

		if (p_ptr->anti_tele || p_ptr->tim_hate) {
			msg_print(Ind, "\377yYou can't do that now.");
			return(FALSE);
		}
		if (!aim_grid(Ind, dir, &y, &x)) return(FALSE);
		/* Straight on, also past the target */
		y2 = p_ptr->py;
		for (i = 0; i < a; i++) {
			int ny, nx, dy = y - p_ptr->py, dx = x - p_ptr->px, big = MAX(ABS(dy), ABS(dx));

			if (!big) return(FALSE);
			ny = p_ptr->py + (dy * (i + 1) * 2 + SGN(dy) * big) / (2 * big);
			nx = p_ptr->px + (dx * (i + 1) * 2 + SGN(dx) * big) / (2 * big);
			if (!in_bounds(ny, nx) || !cave_floor_bold(zcave, ny, nx) || (zcave[ny][nx].info & CAVE_STCK)) break;
			if (ward_between(&wpos, p_ptr->py, p_ptr->px, ny, nx)) break;
			py[num] = ny;
			px[num++] = nx;
			if (!zcave[ny][nx].m_idx) { ly = ny; lx = nx; j = num; y2 = -1; }
		}
		if (y2 != -1) {
			msg_print(Ind, "\377yThere is no room for that.");
			return(FALSE);
		}
		num = j;
		teleport_player_to(Ind, ly, lx, -2);
		for (i = 0; i < num; i++) {
			m = zcave[py[i]][px[i]].m_idx;
			if (m <= 0 || npc_peace(Ind, m)) continue;
			if (p_ptr->inventory[INVEN_WIELD].k_idx) dam = (normal_strike_dam(Ind, INVEN_WIELD, m) * b) / 100;
			else dam = damroll(4 + p_ptr->lev / 5, 8);
			powers_harm(Ind, m, dam, GF_MISSILE, " rushes past you for");
			if (Ind > NumPlayers || Players[Ind] != p_ptr) return(TRUE);
		}
		return(TRUE);
	}

	case FP_SLIPSTREAM:
		set_fast(Ind, MAX(p_ptr->fast, a), MAX(p_ptr->fast_mod, b));
		if (p_ptr->party) for (i = 1; i <= NumPlayers; i++) {
			q_ptr = Players[i];
			if (i == Ind || q_ptr->party != p_ptr->party || !inarea(&q_ptr->wpos, &wpos) || distance(q_ptr->py, q_ptr->px, p_ptr->py, p_ptr->px) > 8) continue;
			set_fast(i, MAX(q_ptr->fast, a), MAX(q_ptr->fast_mod, b));
		}
		return(TRUE);

	case FP_FLOW:
		p_ptr->tim_flow = a;
		p_ptr->update |= PU_BONUS;
		msg_print(Ind, "\377BYou move before they strike.");
		return(TRUE);

	case FP_MASSSLOW:
		n = in_sight(Ind, list);
		for (i = 0, j = 0; i < n; i++) {
			m_ptr = &m_list[list[i]];
			y = mon_strong(m_ptr) ? a / 2 : a;
			m_ptr->csleep = 0;
			if (m_ptr->mspeed <= m_ptr->speed - y || m_ptr->mspeed <= 60) continue;
			m_ptr->mspeed = MAX(60, m_ptr->speed - y);
			j++;
			tell(Ind, list[i], "starts moving slower.");
		}
		if (!n) msg_print(Ind, "There is nobody in sight.");
		return(n > 0);

	case FP_REFLEXES:
		if (p_ptr->tim_reflexes) return(FALSE);
		p_ptr->tim_reflexes = a;
		set_fast(Ind, a, b);
		return(TRUE);

	case FP_NOISE:
		if (!aim_grid(Ind, dir, &y, &x)) return(FALSE);
		for (i = 1, n = 0; i < m_max; i++) {
			m_ptr = &m_list[i];
			if (!m_ptr->r_idx || !inarea(&m_ptr->wpos, &wpos) || distance(m_ptr->fy, m_ptr->fx, y, x) > 18 || npc_peace(Ind, i)) continue;
			if (mon_strong(m_ptr) || mon_mindless(m_ptr) || (race_inf(m_ptr)->level > p_ptr->lev + 15)) continue;
			/* Those who are fighting think twice */
			if (!m_ptr->csleep && m_ptr->hp < m_ptr->maxhp && magik(60)) continue;
			m_ptr->csleep = 0;
			m_ptr->fs_lure = a;
			m_ptr->fs_lure_y = y;
			m_ptr->fs_lure_x = x;
			m_ptr->fs_lure_hp = m_ptr->hp;
			n++;
		}
		msg_print(Ind, n ? "\377BYou make a noise over there. Somebody goes to look." : "You make a noise over there. Nobody cares.");
		return(TRUE);

	case FP_SLEEP:
		n = in_sight(Ind, list);
		for (i = 0; i < n; i++) {
			m_ptr = &m_list[list[i]];
			r_ptr = race_inf(m_ptr);
			if (mon_strong(m_ptr) || (r_ptr->flags3 & RF3_NO_SLEEP) || holds_out(Ind, list[i], a / 4, TRUE)) {
				if (mon_strong(m_ptr) || (r_ptr->flags3 & RF3_NO_SLEEP)) tell(Ind, list[i], "is unaffected.");
				continue;
			}
			m_ptr->csleep = 500 + a * 10;
			m_ptr->knocked_out = TRUE; /* noise doesn't matter */
			tell(Ind, list[i], "falls into a deep sleep!");
		}
		return(n > 0);

	case FP_TURNCOAT:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_ptr = &m_list[m];
		m_ptr->csleep = 0;
		if (mon_strong(m_ptr)) {
			tell(Ind, m, "is unaffected.");
			return(TRUE);
		}
		if (holds_out(Ind, m, 10, TRUE)) return(TRUE);
		m_ptr->fs_turn = a;
		tell(Ind, m, "turns against his friends!");
		return(TRUE);

	case FP_CROWD:
		n = in_sight(Ind, list);
		for (i = 0, j = 0; i < n; i++) {
			m_ptr = &m_list[list[i]];
			if (mon_strong(m_ptr) || holds_out(Ind, list[i], 0, TRUE)) continue;
			m_ptr->csleep = 0;
			m_ptr->fs_turn = a;
			j++;
		}
		if (j) msg_format(Ind, "\377B%d of them do as you say.", j);
		return(n > 0);

	case FP_DOUBLE:
		if (p_ptr->double_t) everyone_lite_spot(&p_ptr->double_wpos, p_ptr->double_y, p_ptr->double_x);
		p_ptr->double_t = a;
		p_ptr->double_wpos = wpos;
		p_ptr->double_y = p_ptr->py;
		p_ptr->double_x = p_ptr->px;
		msg_print(Ind, "\377BThere are two of you now. Step away from the other one!");
		return(TRUE);

	case FP_FORGET:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_ptr = &m_list[m];
		m_ptr->csleep = 0;
		if (mon_strong(m_ptr)) {
			tell(Ind, m, "is unaffected.");
			return(TRUE);
		}
		if (holds_out(Ind, m, a / 8, TRUE)) return(TRUE);
		m_ptr->fs_forget = TRUE;
		tell(Ind, m, "forgets everything he could do.");
		return(TRUE);

	case FP_PANIC:
		n = in_sight(Ind, list);
		for (i = 0; i < n; i++) {
			m_ptr = &m_list[list[i]];
			if (mon_strong(m_ptr) || holds_out(Ind, list[i], 15, TRUE)) continue;
			m_ptr->csleep = 0;
			m_ptr->fs_panic = a;
			m_ptr->monfear = MIN(200, MAX(m_ptr->monfear, a));
			m_ptr->monfear_gone = 0;
			tell(Ind, list[i], "panics!");
		}
		return(n > 0);

	case FP_WILLS:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_ptr = &m_list[m];
		m_ptr->csleep = 0;
		if (mon_mindless(m_ptr) || (race_inf(m_ptr)->flags7 & RF7_NO_DEATH)) {
			tell(Ind, m, "is unaffected.");
			return(TRUE);
		}
		if (p_ptr->wills_m) m_list[p_ptr->wills_m].fs_held = 0;
		p_ptr->wills_m = m;
		p_ptr->wills_r = m_ptr->r_idx;
		p_ptr->wills_y = p_ptr->py;
		p_ptr->wills_x = p_ptr->px;
		m_ptr->fs_held = 3;
		tell(Ind, m, "can't move while you hold him.");
		return(TRUE);

	case FP_WEAKNESS:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_list[m].fs_weak = p_ptr->id;
		read_weakness(Ind, m);
		return(TRUE);

	case FP_MACHINES:
		for (i = 1, n = 0; i < m_max; i++) {
			m_ptr = &m_list[i];
			if (!m_ptr->r_idx || !inarea(&m_ptr->wpos, &wpos) || !is_droid(race_inf(m_ptr)) || distance(m_ptr->fy, m_ptr->fx, p_ptr->py, p_ptr->px) > a) continue;
			n++;
		}
		(void)detect_trap(Ind, a);
		(void)detect_creatures_xxx(Ind, RF3_NONLIVING | RF3_UNDEAD);
		msg_format(Ind, n ? "You feel %d droid%s close to you." : "You feel no droids.", n, n == 1 ? "" : "s");
		return(TRUE);

	case FP_SHATTER:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_list[m].fs_shatter = p_ptr->id;
		tell(Ind, m, "has a shatterpoint, and you see it.");
		return(TRUE);

	case FP_HOARD:
		identify_pack(Ind);
		for (i = 0; i < INVEN_TOTAL; i++) if (p_ptr->inventory[i].k_idx) {
			object_aware(Ind, &p_ptr->inventory[i]);
			object_known(&p_ptr->inventory[i]);
			p_ptr->inventory[i].ident |= ID_MENTAL;
		}
		for (y = MAX(1, p_ptr->py - MAX_SIGHT); y <= MIN(MAX_HGT - 2, p_ptr->py + MAX_SIGHT); y++) for (x = MAX(1, p_ptr->px - MAX_SIGHT); x <= MIN(MAX_WID - 2, p_ptr->px + MAX_SIGHT); x++) {
			if (!in_bounds(y, x) || !zcave[y][x].o_idx || !player_has_los_bold(Ind, y, x)) continue;
			for (i = zcave[y][x].o_idx; i; i = o_list[i].next_o_idx) {
				o_ptr = &o_list[i];
				if (o_ptr->tval == TV_GOLD) continue;
				object_aware(Ind, o_ptr);
				object_known(o_ptr);
				o_ptr->ident |= ID_MENTAL;
			}
			lite_spot(Ind, y, x);
		}
		p_ptr->window |= PW_INVEN | PW_EQUIP;
		p_ptr->update |= PU_BONUS;
		msg_print(Ind, "\377GNothing here has any secrets from you.");
		return(TRUE);

	case FP_SUNDJEM:
	case FP_WHIRL:
		j = p_ptr->inventory[INVEN_WIELD].tval == TV_AXE ? INVEN_WIELD : INVEN_ARM;
		if (what == FP_SUNDJEM) {
			if (!(m = aim_at(Ind, dir))) return(FALSE);
			if (distance(m_list[m].fy, m_list[m].fx, p_ptr->py, p_ptr->px) > 1) {
				msg_print(Ind, "\377yYou have to stand next to your enemy.");
				return(FALSE);
			}
			m_list[m].csleep = 0;
			if (mon_has_gun(m)) {
				m_list[m].fs_nogun = TRUE;
				tell(Ind, m, "holds two halves of a blaster.");
			}
			powers_harm(Ind, m, normal_strike_dam(Ind, j, m), GF_MISSILE, " cuts you for");
			return(TRUE);
		}
		for (i = 0, n = 0; i < 8; i++) {
			m = zcave[p_ptr->py + ddy_ddd[i]][p_ptr->px + ddx_ddd[i]].m_idx;
			if (m <= 0 || npc_peace(Ind, m)) continue;
			n++;
			powers_harm(Ind, m, (normal_strike_dam(Ind, j, m) * a) / 100, GF_MISSILE, " cuts you for");
			if (Ind > NumPlayers || Players[Ind] != p_ptr) return(TRUE);
		}
#ifdef USE_SOUND_2010
		if (n) sound(Ind, saber_sfx(&p_ptr->inventory[j], "swing"), NULL, SFX_TYPE_ATTACK, FALSE);
#endif
		if (!n) msg_print(Ind, "\377yThere is nobody next to you.");
		return(n > 0);

	case FP_CUT:
		if (dir == 5 || dir < 1 || dir > 9) {
			msg_print(Ind, "\377yYou need a direction for that.");
			return(FALSE);
		}
		y = p_ptr->py;
		x = p_ptr->px;
		for (i = 0, n = 0; i < a; i++) {
			y += ddy[dir];
			x += ddx[dir];
			if (!in_bounds(y, x)) break;
			if (cave_floor_bold(zcave, y, x)) {
				if (n) break;
				continue;
			}
			j = zcave[y][x].feat;
			if ((f_info[j].flags1 & FF1_PERMANENT) || (f_info[j].flags2 & FF2_NO_TFORM) || (zcave[y][x].info & CAVE_NO_TFORM) || !allow_terraforming(&wpos, FEAT_FLOOR)) {
				if (!n) msg_print(Ind, "\377yNot even a lightsaber cuts through this.");
				break;
			}
			(void)twall(Ind, &wpos, y, x, FEAT_FLOOR);
			n++;
		}
		if (n) {
			msg_print(Ind, "The wall glows, melts and falls out.");
			p_ptr->update |= PU_VIEW | PU_LITE | PU_FLOW | PU_MONSTERS;
		} else if (i >= a) msg_print(Ind, "\377yThere is nothing to cut through.");
		return(n > 0);

	case FP_TWIN:
		if (p_ptr->inventory[INVEN_WIELD].tval != TV_AXE || p_ptr->inventory[INVEN_ARM].tval != TV_AXE) {
			msg_print(Ind, "\377yYou need a lightsaber in each hand.");
			return(FALSE);
		}
		return(throw_sabers(Ind, dir, a, " throws a lightsaber for"));

	case FP_ORBIT:
		return(orbit_saber(Ind, a, b, "'s circling lightsaber cuts you for"));

	case FP_CLEANSE:
		for (i = 1; i <= NumPlayers; i++) {
			q_ptr = Players[i];
			if (i != Ind && (!inarea(&q_ptr->wpos, &wpos) || distance(q_ptr->py, q_ptr->px, p_ptr->py, p_ptr->px) > 5 || check_hostile(Ind, i))) continue;
			set_poisoned(i, 0, 0);
			set_diseased(i, 0, 0);
			set_cut(i, 0, 0);
			set_stun(i, 0);
			set_confused(i, 0);
			if (i != Ind) msg_format(i, "\377g%s cleanses you.", p_ptr->name);
		}
		return(TRUE);

	case FP_PULSE:
		set_tim_regen(Ind, a, b, 0);
		return(TRUE);

	case FP_WARD:
		if (p_ptr->ward_t) ward_show(Ind, FALSE);
		p_ptr->ward_wpos = wpos;
		p_ptr->ward_y = p_ptr->py;
		p_ptr->ward_x = p_ptr->px;
		p_ptr->ward_r = b;
		p_ptr->ward_t = a;
		ward_show(Ind, TRUE);
		msg_print(Ind, "\377BA ring of pure Force closes around you. Nothing gets in.");
		return(TRUE);

	case FP_RETRI:
		if (p_ptr->tim_retri) return(FALSE);
		p_ptr->tim_retri = MIN(a, 10);
		p_ptr->retri_rad = b;
		p_ptr->retri_pool = 0;
		msg_print(Ind, "\377BYou hold back everything that they throw at you.");
		return(TRUE);

	case FP_STATIC:
		p_ptr->tim_static = a;
		p_ptr->static_dam = b;
		msg_print(Ind, "\377bSparks jump around you.");
		return(TRUE);

	case FP_FORK: {
		int hit[3], k;

		if (!(m = aim_at(Ind, dir))) return(FALSE);
		hit[0] = m;
		n = in_sight(Ind, list);
		for (k = 1; k < 3; k++) {
			int best = 9, who = 0;

			for (i = 0; i < n; i++) {
				if (list[i] == hit[0] || (k > 1 && list[i] == hit[1])) continue;
				j = distance(m_list[list[i]].fy, m_list[list[i]].fx, m_list[m].fy, m_list[m].fx);
				if (j < best && !m_list[list[i]].csleep) { best = j; who = list[i]; }
			}
			hit[k] = who;
		}
		snprintf(buf, sizeof(buf), "%s's lightning shocks you for", p_ptr->name);
		for (k = 0; k < 3; k++) {
			if (!hit[k] || !m_list[hit[k]].r_idx) continue;
			(void)project(0 - Ind, 0, &wpos, m_list[hit[k]].fy, m_list[hit[k]].fx, a, GF_ELEC, PROJECT_NORF | PROJECT_NODF | PROJECT_NODO | PROJECT_BEAM | PROJECT_KILL | PROJECT_STOP, buf);
			if (Ind > NumPlayers || Players[Ind] != p_ptr) return(TRUE);
		}
		return(TRUE);
	}

	case FP_ORB:
		if (!aim_grid(Ind, dir, &y, &x)) return(FALSE);
		if (p_ptr->orb_t) everyone_lite_spot(&p_ptr->orb_wpos, p_ptr->orb_y, p_ptr->orb_x);
		j = MAX(ABS(y - p_ptr->py), ABS(x - p_ptr->px));
		if (!j) return(FALSE);
		p_ptr->orb_wpos = wpos;
		p_ptr->orb_oy = p_ptr->orb_y = p_ptr->py;
		p_ptr->orb_ox = p_ptr->orb_x = p_ptr->px;
		p_ptr->orb_dy = ((y - p_ptr->py) * 100) / j;
		p_ptr->orb_dx = ((x - p_ptr->px) * 100) / j;
		p_ptr->orb_n = 0;
		p_ptr->orb_dam = a;
		p_ptr->orb_t = b;
		return(TRUE);

	case FP_CHARGE:
		if (!is_melee_item(p_ptr->inventory[INVEN_WIELD].tval) && !is_melee_item(p_ptr->inventory[INVEN_ARM].tval)) {
			msg_print(Ind, "\377yYou have no weapon in your hands.");
			return(FALSE);
		}
		set_melee_brand(Ind, a, TBRAND_ELEC, 0, TRUE, TRUE);
		return(TRUE);

	case FP_FENCE:
		if (dir == 5 && !target_okay(Ind)) {
			msg_print(Ind, "\377yYou have no target.");
			return(FALSE);
		}
		(void)fire_wall(Ind, GF_ELEC, dir, a, b, 9, "'s lightning fence burns you for");
		return(TRUE);

	case FP_SUFFOCATE:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_ptr = &m_list[m];
		m_ptr->csleep = 0;
		if (!mon_alive(m_ptr)) {
			tell(Ind, m, "doesn't breathe.");
			return(FALSE);
		}
		p_ptr->choke_m = m;
		p_ptr->choke_r = m_ptr->r_idx;
		p_ptr->choke_t = b;
		p_ptr->choke_dam = a;
		tell(Ind, m, "grabs at his throat.");
		return(TRUE);

	case FP_HEART:
		if (!(m = aim_at(Ind, dir))) return(FALSE);
		m_ptr = &m_list[m];
		m_ptr->csleep = 0;
		if (!mon_alive(m_ptr)) {
			tell(Ind, m, "has no heart.");
			return(FALSE);
		}
		if (!mon_strong(m_ptr) && race_inf(m_ptr)->level <= p_ptr->lev && !(race_inf(m_ptr)->flags7 & RF7_NO_DEATH)) {
			bool fear = FALSE;

			tell(Ind, m, "clutches his chest.");
			(void)mon_take_hit(Ind, m, m_ptr->hp + 1, &fear, NULL);
			return(TRUE);
		}
		powers_harm(Ind, m, a, GF_MISSILE, " stops your heart for");
		return(TRUE);

	case FP_RECKLESS:
		p_ptr->tim_reckless = a;
		msg_print(Ind, "\377rYou stop caring what happens to you.");
		return(TRUE);

	case FP_HATE:
		if (p_ptr->tim_hate) return(FALSE);
		p_ptr->tim_hate = a;
		p_ptr->update |= PU_BONUS;
		msg_print(Ind, "\377rThere is nothing left in you but hate.");
		return(TRUE);

	case FP_DRAINALL:
		n = in_sight(Ind, list);
		for (i = 0, j = 0; i < n; i++) {
			m_ptr = &m_list[list[i]];
			if (!m_ptr->r_idx || !mon_alive(m_ptr)) continue;
			j += MIN(a, m_ptr->hp);
			powers_harm(Ind, list[i], a, GF_MISSILE, " drains your life for");
			if (Ind > NumPlayers || Players[Ind] != p_ptr) return(TRUE);
		}
		if (j) hp_player(Ind, MIN(j / b, p_ptr->mhp / 2), FALSE, FALSE);
		else msg_print(Ind, "There is nothing alive in sight.");
		return(j > 0);

	case FP_DESTRUCT:
		if (dir == 5 && !target_okay(Ind)) {
			msg_print(Ind, "\377yYou have no target.");
			return(FALSE);
		}
		(void)fire_ball(Ind, GF_MANA, dir, a, b, "'s dark energy tears you apart for");
		return(TRUE);

	/* It hurts a little, but above all it keeps them away: up to b grids */
	case FP_PUSH: {
		int dy, dx, big;
		char m_name[MNAME_LEN];
		bool seen;

		force_hit = 0;
		(void)fire_bolt(Ind, GF_FORCE, dir, a, " pushes with the Force for");
		m = force_hit;
		force_hit = 0;
		if (!m || Ind > NumPlayers || Players[Ind] != p_ptr) return(TRUE);
		m_ptr = &m_list[m];
		if (!m_ptr->r_idx || !inarea(&m_ptr->wpos, &wpos) || !inarea(&p_ptr->wpos, &wpos)) return(TRUE);

		dy = m_ptr->fy - p_ptr->py;
		dx = m_ptr->fx - p_ptr->px;
		big = MAX(ABS(dy), ABS(dx));
		if (!big) return(TRUE);
		seen = p_ptr->mon_vis[m];
		monster_desc(Ind, m_name, m, 0);

		/* The strong ones don't go far, and those who are much stronger than you don't move at all */
		if (too_strong(Ind, m, 20, FALSE) || (race_inf(m_ptr)->flags2 & RF2_NEVER_MOVE)) {
			if (seen) msg_format(Ind, "%^s stands firm.", m_name);
			return(TRUE);
		}
		n = mon_strong(m_ptr) ? (b + 1) / 2 : b;
		for (i = 1; i <= n; i++) {
			y = p_ptr->py + (dy * (big + i) * 2 + SGN(dy) * big) / (2 * big);
			x = p_ptr->px + (dx * (big + i) * 2 + SGN(dx) * big) / (2 * big);
			if (!shove(Ind, m, y - m_ptr->fy, x - m_ptr->fx, 0)) break;
		}
		if (i > 1 && seen) msg_format(Ind, "%^s is thrown back.", m_name);
		return(TRUE);
	}
	}
	return(FALSE);
}


/* ------------------------------ Kyber crystals ------------------------------ */

int kyber_count(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i, n = 0;

	for (i = 0; i < INVEN_PACK; i++)
		if (p_ptr->inventory[i].tval == TV_JUNK && p_ptr->inventory[i].sval == SV_KYBER_CRYSTAL) n += p_ptr->inventory[i].number;
	return(n);
}

/* How many of these can he still take? */
int kyber_room(int Ind) {
	return(MAX(0, KYBER_MAX - kyber_count(Ind)));
}

bool kyber_pay(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i;

	for (i = 0; i < INVEN_PACK; i++) {
		if (p_ptr->inventory[i].tval != TV_JUNK || p_ptr->inventory[i].sval != SV_KYBER_CRYSTAL) continue;
		inven_item_increase(Ind, i, -1);
		inven_item_describe(Ind, i);
		inven_item_optimize(Ind, i);
		p_ptr->window |= PW_INVEN;
		return(TRUE);
	}
	return(FALSE);
}

void kyber_place(struct worldpos *wpos, int y, int x) {
	object_type forge;

	invcopy(&forge, lookup_kind(TV_JUNK, SV_KYBER_CRYSTAL));
	forge.number = 1;
	forge.level = 1;
	forge.marked2 = ITEM_REMOVAL_NEVER;
	object_known(&forge);
	drop_near(TRUE, 0, &forge, -1, wpos, y, x);
}

/* Who carries one? Named duelists and champions always, big krayts sometimes. */
static int kyber_chance(int r_idx) {
	monster_race *r_ptr = &r_info[r_idx];

	switch (r_idx) {
	case 818: case 819: case 831: case 1097: case RI_GRIEVOUS: /* Maul, Dooku, the Grand Inquisitor, Vader */
	case RI_P_INQUISITOR_OF_THE_RED_BLADE: case RI_P_NINTH_SISTER: case RI_P_FIFTH_BROTHER: case RI_PALPATINE:
	case 697: /* The Golden Krayt */
		return(100);
	}
	if (r_idx >= RI_CHAMPION_FIRST && r_idx <= RI_CHAMPION_LAST) return(100);
	if ((r_ptr->flags3 & RF3_DRAGON) && r_ptr->d_char == 'D' && r_ptr->level >= 40) return((r_ptr->flags1 & RF1_UNIQUE) ? 40 : 7);
	return(0);
}

void kyber_drop(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	int c = kyber_chance(m_ptr->r_idx);

	if (!c || m_ptr->clone || !magik(c)) return;
	/* A boss who is killed again gives nothing */
	if ((r_info[m_ptr->r_idx].flags1 & RF1_UNIQUE) && p_ptr->r_killed[m_ptr->r_idx] == 1) return;
	msg_print(Ind, "\377BSomething glows on the ground.");
	s_printf("KYBER: %s (%d) got one from %s.\n", p_ptr->name, p_ptr->lev, r_name_get(m_ptr));
	kyber_place(&m_ptr->wpos, m_ptr->fy, m_ptr->fx);
}

/* Cut one out of the rock. It takes long, and everybody hears it. */
void kyber_dig(int Ind, int y, int x) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	monster_type *m_ptr;
	int i;

	if (!force_user(p_ptr) && p_ptr->kyber_strokes == 0) msg_print(Ind, "The crystal hums when you touch it. It will be worth something.");
	if (p_ptr->kyber_y != y || p_ptr->kyber_x != x || p_ptr->kyber_floor != getfloor(&p_ptr->wpos)->id) {
		p_ptr->kyber_strokes = 0;
		p_ptr->kyber_y = y;
		p_ptr->kyber_x = x;
		p_ptr->kyber_floor = getfloor(&p_ptr->wpos)->id;
		msg_print(Ind, "\377yYou start to cut the crystal out of the rock. Every stroke rings through the caves.");
	}
	p_ptr->energy -= level_speed(&p_ptr->wpos);
	p_ptr->kyber_strokes += 1 + get_skill_scale(p_ptr, SKILL_DIG, 1);

	/* The noise */
	for (i = 1; i < m_max; i++) {
		m_ptr = &m_list[i];
		if (!m_ptr->r_idx || !m_ptr->csleep || !inarea(&m_ptr->wpos, &p_ptr->wpos)) continue;
		if (distance(m_ptr->fy, m_ptr->fx, y, x) > KYBER_NOISE || !magik(35)) continue;
		m_ptr->csleep = 0;
		m_ptr->knocked_out = FALSE;
	}
	if (p_ptr->kyber_strokes < KYBER_STROKES) {
		if (!(p_ptr->kyber_strokes % 8)) msg_print(Ind, "The crystal gets loose a bit.");
		p_ptr->command_rep = PKT_TUNNEL;
		return;
	}
	p_ptr->kyber_strokes = 0;
	p_ptr->command_rep = 0;
	cave_set_feat_live(&p_ptr->wpos, y, x, FEAT_FLOOR);
	(void) zcave;
	msg_print(Ind, "\377BThe crystal comes free!");
	s_printf("KYBER: %s (%d) cut one out of the rock.\n", p_ptr->name, p_ptr->lev);
	kyber_place(&p_ptr->wpos, y, x);
}
