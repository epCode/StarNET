/* File: ownsaber.c */

/* StarNET: A lightsaber that you build yourself.
 *
 * Jedi, Sith and Jedi Temple Guards can build one at an old forge in a temple. They need a
 * kyber crystal, an emitter, a lens, a grip, a power cell and an old lightsaber that gives it
 * its shape. It grows with its owner, nobody else can use it, and it never gets lost.
 *
 * It has five parts. For every ten levels one of them can be a special one. Special parts can
 * be bought from the Jawas ("Salvaged Sabers"), be found, or be taken out of an excellent
 * lightsaber: then the part holds the power that this one had.
 *
 * How it is stored in the item:
 *  xtra1..xtra5  the parts, see PART_..: 0 = a plain one, below 256 = the sval of a special one,
 *                from EGO_CODE on = a power of e_info.txt together with its pval
 *  pval2, pval3, xtra6  the seeds of these powers (16 bits each). They decide what is random about them.
 *  tval2         the level of its owner, just to show it
 *  sval2         1 if it is the second one, for the other hand
 *  xtra7, xtra8  voice and blade color, as for all lightsabers
 * Its dice and its boni are worked out again whenever the boni of its owner are, see own_saber_update().
 */

#define SERVER
#include "angband.h"

#define PART_CRYSTAL	0
#define PART_EMITTER	1
#define PART_LENS	2
#define PART_GRIP	3
#define PART_CELL	4
#define PARTS	5

#define EGO_CODE	1024

/* Credits for putting a part in, for another shape, and for building in the Kyber Heart */
#define INSTALL_PRICE	5000
#define SHAPE_PRICE	5000
#define HEART_PRICE	150000
/* A second lightsaber: from which level on, and how many special parts it can have */
#define SECOND_LEVEL	30
#define SECOND_PARTS	2
/* What an overcharged emitter does */
#define OVERCHARGE	12
/* A cracked crystal: more damage, in percent, and 1 in so many hits burns */
#define CRACKED_MORE	25
#define CRACKED_BURNS	20

/* Loot: 1 in so many things in places where ships and garrisons lie is an emitter,
   and 1 in so many things in all dungeons is a special part. */
#define EMITTER_RATE	100
#define PART_RATE	350
#define PART_LEVEL	12
/* 1 in so many of these is the one that no store has */
#define QUICK_RATE	20
/* How often does a famous Sith lose his special part, in percent? */
#define BOSS_PART	33

/* The Jawas have so many special parts */
#define SALVAGE_PARTS	6

/* What are we waiting for an answer to? */
#define ASK_NOTHING	0
#define ASK_OLD	1	/* which old lightsaber */
#define ASK_COLOR	2
#define ASK_BUILD	3
#define ASK_WHICH	4	/* which one of your two */
#define ASK_CUT	5	/* what becomes of the crystal */
#define ASK_INSTALL	6
#define ASK_BREAK	7
#define ASK_DESTROY	8
#define ASK_SHAPE_OLD	9	/* which old lightsaber gives the new shape */
#define ASK_SHAPE	10

static cptr part_names[PARTS] = {"crystal", "emitter", "lens", "grip", "power cell"};
static const byte plain_parts[PARTS] = {SV_KYBER_CRYSTAL, SV_PART_EMITTER, SV_PART_LENS, SV_PART_GRIP, SV_PART_CELL};

/* ------------------------------ The table of parts ------------------------------ */

typedef struct saber_part {
	byte sval, slot;
	bool sold;		/* the Jawas can have it */
	s16b ds, dd;		/* bigger and more dice */
	s16b hit, crit, parry;
	u32b f1, f3, f5;
	cptr does;
} saber_part;

static const saber_part saber_parts[] = {
	{ SV_PART_FOCUSED, PART_EMITTER, TRUE,		2, 0, 0, 0, 0,	0, 0, 0,	"hits harder" },
	{ SV_PART_OVERCHARGED, PART_EMITTER, TRUE,	0, 0, 0, 0, 0,	0, 0, 0,	"12 more damage, each hit costs 1 energy" },
	{ SV_PART_FLICKER, PART_EMITTER, TRUE,		0, 0, 0, 0, 0,	0, 0, 0,	"enemies can't block or parry it" },
	{ SV_PART_MAUL, PART_EMITTER, FALSE,		3, 0, 0, 0, 0,	0, 0, 0,	"hits much harder" },
	{ SV_PART_DUELIST, PART_LENS, TRUE,		0, 0, 0, 5, 0,	0, 0, TR5_CRIT,	"many more critical hits" },
	{ SV_PART_CUTTING, PART_LENS, TRUE,		0, 0, 0, 0, 0,	0, 0, TR5_VORPAL,	"some hits cut very deep" },
	{ SV_PART_DROID, PART_LENS, TRUE,		0, 0, 0, 0, 0,	TR1_KILL_UNDEAD, 0, 0,	"triple dice against droids" },
	{ SV_PART_IMPERIAL, PART_LENS, TRUE,		0, 0, 0, 0, 0,	TR1_KILL_DEMON, 0, 0,	"triple dice against Imperials" },
	{ SV_PART_KRAYT, PART_LENS, TRUE,		0, 0, 0, 0, 0,	TR1_KILL_DRAGON, 0, 0,	"triple dice against krayts" },
	{ SV_PART_WRAPPED, PART_GRIP, TRUE,		0, 0, 10, 0, 0,	0, 0, 0,	"you hit more easily" },
	{ SV_PART_GUARD, PART_GRIP, TRUE,		0, 0, 0, 0, 5,	0, 0, 0,	"you parry and deflect more" },
	{ SV_PART_QUICK, PART_GRIP, FALSE,		0, 0, 0, 0, 0,	TR1_BLOWS, 0, 0,	"one more blow every turn" },
	{ SV_PART_DOOKU, PART_GRIP, FALSE,		0, 0, 10, 5, 0,	0, 0, TR5_CRIT,	"you hit more easily, and many more critical hits" },
	{ SV_PART_LONGFLIGHT, PART_CELL, TRUE,		0, 0, 0, 0, 0,	0, 0, 0,	"Saber Throw goes farther and hits harder" },
	{ SV_PART_CALM, PART_CELL, TRUE,		0, 0, 0, 0, 0,	0, 0, 0,	"techniques cost a tenth less energy" },
	{ SV_PART_FLOW, PART_CELL, TRUE,		0, 0, 0, 0, 0,	0, TR3_REGEN_MANA, 0,	"your energy comes back faster" },
	{ SV_PART_GRIEVOUS, PART_CELL, FALSE,		0, 0, 0, 0, 0,	TR1_SPEED, 0, 0,	"you are faster" },
	{ SV_PART_FROST, PART_CRYSTAL, FALSE,		0, 0, 0, 0, 0,	TR1_BRAND_COLD, 0, 0,	"the blade also freezes" },
	{ SV_PART_STORM, PART_CRYSTAL, FALSE,		0, 0, 0, 0, 0,	TR1_BRAND_ELEC, 0, 0,	"the blade also shocks" },
	{ SV_PART_VENOM, PART_CRYSTAL, FALSE,		0, 0, 0, 0, 0,	TR1_BRAND_POIS, 0, 0,	"the blade also poisons" },
	{ SV_PART_CRACKED, PART_CRYSTAL, FALSE,		0, 0, 0, 0, 0,	0, 0, 0,	"a quarter more damage, but it burns you sometimes" },
	{ SV_P_KYBERHEART, PART_CRYSTAL, FALSE,		0, 3, 0, 0, 0,	TR1_BRAND_COLD | TR1_BRAND_ELEC | TR1_BRAND_POIS, 0, 0,	"fire, ice, lightning, poison and three more dice" },
	{ 0 }
};
/* How much faster General Grievous's cell makes you, and how much the quick grip */
#define GRIEVOUS_SPEED	3
#define QUICK_BLOWS	1

/* The shapes: compared to a normal one */
typedef struct saber_shape {
	byte sval;
	s16b dd, ds;
	s16b hit, crit, parry;
	cptr name;
} saber_shape;

static const saber_shape saber_shapes[] = {
	{ SV_OWN_SINGLE,	 0, 0, 0, 0, 0, "a normal lightsaber" },
	{ SV_OWN_CURVED,	 0, 0, 3, 2, 0, "a curved lightsaber" },
	{ SV_OWN_CROSS,		 0, 1, 0, 0, 3, "a crossguard lightsaber" },
	{ SV_OWN_SHORT,		-1, 0, 0, 0, 0, "a shoto" },
	{ SV_OWN_PIKE,		 1, 0, 0, 0, 5, "a lightsaber pike" },
	{ SV_OWN_DOUBLE,	 2, 0, 0, 0, 0, "a double-bladed lightsaber" },
	{ 0 }
};

/* Which shape does it get from this old lightsaber? */
static byte shape_of(int sval) {
	switch (sval) {
	case 3: return(SV_OWN_SHORT);
	case 5: return(SV_OWN_CURVED);
	case 7: case 14: return(SV_OWN_DOUBLE);
	case 8: return(SV_OWN_CROSS);
	case 9: case 10: case 15: return(SV_OWN_PIKE);
	}
	return(SV_OWN_SINGLE);
}

/* Which part can hold this power of an excellent lightsaber? -1 = none */
static int power_slot(int ego) {
	switch (ego) {
	case EGO_HA: case EGO_WEST: case EGO_SLAYING_WEAPON: case EGO_DRAGON: case EGO_GONDOLIN: case EGO_SPECTRAL:
		return(PART_EMITTER);
	case EGO_DF: case EGO_ATTACKS: case EGO_SPINNING: case EGO_STAR_DF: case EGO_DWARVISH:
		return(PART_GRIP);
	case EGO_BLESSED_WEAPON: case EGO_LIFE: case EGO_FURY:
		return(PART_CELL);
	case EGO_BRAND_ACID: case EGO_BRAND_ELEC: case EGO_BRAND_COLD: case EGO_BRAND_POIS: case EGO_CHAOTIC: case EGO_ELEMENTAL:
		return(PART_CRYSTAL);
	case EGO_SHARPNESS:
		return(PART_LENS);
	}
	if (ego >= EGO_SLAY_ANIMAL && ego <= EGO_KILL_DRAGON) return(PART_LENS);
	return(-1);
}


/* ------------------------------ What is in it ------------------------------ */

bool own_saber(object_type *o_ptr) {
	return(o_ptr->tval == TV_AXE && o_ptr->sval >= SV_OWN_SINGLE && o_ptr->sval <= SV_OWN_DOUBLE);
}

static const saber_shape *own_shape(object_type *o_ptr) {
	return(&saber_shapes[o_ptr->sval - SV_OWN_SINGLE]);
}

static const saber_part *part_info(int sval) {
	int i;

	for (i = 0; saber_parts[i].sval; i++) if (saber_parts[i].sval == sval) return(&saber_parts[i]);
	return(NULL);
}

static s16b *part_code(object_type *o_ptr, int slot) {
	switch (slot) {
	case 0: return(&o_ptr->xtra1);
	case 1: return(&o_ptr->xtra2);
	case 2: return(&o_ptr->xtra3);
	case 3: return(&o_ptr->xtra4);
	}
	return(&o_ptr->xtra5);
}
static u32b part_seed(object_type *o_ptr, int slot) {
	switch (slot) {
	case 0: return((u32b)o_ptr->pval2 & 0xFFFF);
	case 1: return(((u32b)o_ptr->pval2 >> 16) & 0xFFFF);
	case 2: return((u32b)o_ptr->pval3 & 0xFFFF);
	case 3: return(((u32b)o_ptr->pval3 >> 16) & 0xFFFF);
	}
	return((u32b)(u16b)o_ptr->xtra6);
}
static void set_part_seed(object_type *o_ptr, int slot, u32b seed) {
	seed &= 0xFFFF;
	switch (slot) {
	case 0: o_ptr->pval2 = (s32b)(((u32b)o_ptr->pval2 & 0xFFFF0000U) | seed); break;
	case 1: o_ptr->pval2 = (s32b)(((u32b)o_ptr->pval2 & 0xFFFFU) | (seed << 16)); break;
	case 2: o_ptr->pval3 = (s32b)(((u32b)o_ptr->pval3 & 0xFFFF0000U) | seed); break;
	case 3: o_ptr->pval3 = (s32b)(((u32b)o_ptr->pval3 & 0xFFFFU) | (seed << 16)); break;
	default: o_ptr->xtra6 = (s16b)(u16b)seed;
	}
}
#define CODE_EGO(C)	((C) >= EGO_CODE ? ((C) - EGO_CODE) & 511 : 0)
#define CODE_PVAL(C)	(((C) - EGO_CODE) >> 9)

/* The special part in a slot, or NULL */
static const saber_part *special_part(object_type *o_ptr, int slot) {
	int c = *part_code(o_ptr, slot);

	return(c > 0 && c < EGO_CODE ? part_info(c) : NULL);
}

static bool saber_has(object_type *o_ptr, int sval) {
	int i;

	if (!own_saber(o_ptr)) return(FALSE);
	for (i = 0; i < PARTS; i++) if (*part_code(o_ptr, i) == sval) return(TRUE);
	return(FALSE);
}

static int special_count(object_type *o_ptr) {
	int i, n = 0;

	for (i = 0; i < PARTS; i++) if (*part_code(o_ptr, i)) n++;
	return(n);
}

/* What a power does. The kind of lightsaber is always the same, so that a seed always gives the same. */
static artifact_type *power_flags(int ego, u32b seed) {
	static object_type forge;

	invcopy(&forge, lookup_kind(TV_AXE, SV_OWN_SINGLE));
	forge.level = 40;
	forge.name2 = ego;
	forge.name3 = seed;
	return(ego_make(&forge));
}

/* For object_flags() */
void own_saber_flags(object_type *o_ptr, u32b *f1, u32b *f2, u32b *f3, u32b *f4, u32b *f5, u32b *f6, u32b *esp) {
	const saber_part *p;
	artifact_type *a_ptr;
	int i, c;

	if (own_shape(o_ptr)->crit) *f5 |= TR5_CRIT;
	for (i = 0; i < PARTS; i++) {
		if (!(c = *part_code(o_ptr, i))) continue;
		if ((p = special_part(o_ptr, i))) {
			*f1 |= p->f1;
			*f3 |= p->f3;
			*f5 |= p->f5;
		} else if (CODE_EGO(c)) {
			a_ptr = power_flags(CODE_EGO(c), part_seed(o_ptr, i));
			*f1 |= a_ptr->flags1;
			*f2 |= a_ptr->flags2;
			*f3 |= a_ptr->flags3;
			*f4 |= a_ptr->flags4;
			*f5 |= a_ptr->flags5;
			*f6 |= a_ptr->flags6;
			*esp |= a_ptr->esp;
		}
	}
}

/* Has it taken over this power? For activating it. */
bool own_saber_power(object_type *o_ptr, int ego) {
	int i;

	if (!own_saber(o_ptr)) return(FALSE);
	for (i = 0; i < PARTS; i++) if (CODE_EGO(*part_code(o_ptr, i)) == ego) return(TRUE);
	return(FALSE);
}

/* Boni that several powers can give, each with a number of its own: the sum of all with one of these flags */
static int power_sum(object_type *o_ptr, u32b f1, u32b f5) {
	artifact_type *a_ptr;
	int i, c, n = 0;

	for (i = 0; i < PARTS; i++) {
		c = *part_code(o_ptr, i);
		if (!CODE_EGO(c) || !CODE_PVAL(c) || CODE_EGO(c) == EGO_SLAYING_WEAPON) continue;
		a_ptr = power_flags(CODE_EGO(c), part_seed(o_ptr, i));
		if ((a_ptr->flags1 & f1) || (a_ptr->flags5 & f5)) n += CODE_PVAL(c);
	}
	return(n);
}

int own_saber_blows(object_type *o_ptr) {
	if (!own_saber(o_ptr)) return(0);
	return(power_sum(o_ptr, TR1_BLOWS, 0) + (saber_has(o_ptr, SV_PART_QUICK) ? QUICK_BLOWS : 0));
}
int own_saber_crit(object_type *o_ptr) {
	const saber_part *p;
	int i, n;

	if (!own_saber(o_ptr)) return(0);
	n = own_shape(o_ptr)->crit + power_sum(o_ptr, 0, TR5_CRIT);
	for (i = 0; i < PARTS; i++) if ((p = special_part(o_ptr, i))) n += p->crit;
	return(n);
}
/* Everything but blows and critical hits, for calc_boni(). 'flag' is one of TR1_.. */
int own_saber_bonus(object_type *o_ptr, u32b flag) {
	return(power_sum(o_ptr, flag, 0) + (flag == TR1_SPEED && saber_has(o_ptr, SV_PART_GRIEVOUS) ? GRIEVOUS_SPEED : 0));
}

/* How much better does he parry with what he holds, in percent? */
int own_saber_parry(int Ind) {
	player_type *p_ptr = Players[Ind];
	const saber_part *p;
	int i, slot, n = 0;

	for (slot = INVEN_WIELD; slot <= INVEN_ARM; slot++) {
		object_type *o_ptr = &p_ptr->inventory[slot];

		if (!o_ptr->k_idx || !own_saber(o_ptr)) continue;
		n += own_shape(o_ptr)->parry;
		for (i = 0; i < PARTS; i++) if ((p = special_part(o_ptr, i))) n += p->parry;
	}
	return(n);
}
/* Does he hold one with this part? */
static bool holds_part(int Ind, int sval) {
	player_type *p_ptr = Players[Ind];

	return((p_ptr->inventory[INVEN_WIELD].k_idx && saber_has(&p_ptr->inventory[INVEN_WIELD], sval)) ||
	    (p_ptr->inventory[INVEN_ARM].k_idx && saber_has(&p_ptr->inventory[INVEN_ARM], sval)));
}
/* Out of 20 */
int own_saber_deflect(int Ind) {
	return(holds_part(Ind, SV_PART_GUARD) ? 2 : 0);
}
bool own_saber_calm(int Ind) {
	return(holds_part(Ind, SV_PART_CALM));
}
bool own_saber_flickers(object_type *o_ptr) {
	return(saber_has(o_ptr, SV_PART_FLICKER));
}
bool own_saber_flies_far(object_type *o_ptr) {
	return(saber_has(o_ptr, SV_PART_LONGFLIGHT));
}

/* A hit with it: k = damage before critical hits */
int own_saber_strike(int Ind, int slot, int k) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr = &p_ptr->inventory[slot];
	int dam;

	if (k <= 0 || !own_saber(o_ptr)) return(k);
	if (saber_has(o_ptr, SV_PART_OVERCHARGED) && p_ptr->cmp > 0) {
		p_ptr->cmp--;
		p_ptr->redraw |= PR_MANA;
		k += OVERCHARGE;
	}
	if (saber_has(o_ptr, SV_PART_CRACKED)) {
		k += (k * CRACKED_MORE) / 100;
		if (!rand_int(CRACKED_BURNS)) {
			dam = damroll(2, 6) + p_ptr->lev / 5;
			if (p_ptr->immune_fire) dam = 0;
			else if (p_ptr->resist_fire || p_ptr->oppose_fire) dam /= 2;
			/* It hurts, but it doesn't kill */
			if (dam >= p_ptr->chp) dam = p_ptr->chp - 1;
			if (dam > 0) {
				msg_format(Ind, "\377oYour cracked crystal spits fire and burns you for \377r%d \377odamage.", dam);
				take_hit(Ind, dam, "a cracked kyber crystal", 0);
			}
		}
	}
	return(k);
}

/* How strong is it on this level? */
static void saber_grow(object_type *o_ptr, int lev) {
	const saber_shape *s = own_shape(o_ptr);
	const saber_part *p;
	int i, c, dd, ds = 8, plus;

	/* On level 50: 7d8 (+17,+17), that is 80 against most enemies. Later it grows more slowly. */
	if (lev <= 50) {
		dd = 1 + (lev * 6) / 50;
		plus = (lev * 17) / 50;
	} else {
		dd = 7 + (lev - 50) / 12;
		plus = 17 + (lev - 50) / 4;
	}
	dd += s->dd;
	ds += s->ds;
	o_ptr->to_h = plus + s->hit;
	o_ptr->to_d = plus;
	for (i = 0; i < PARTS; i++) {
		c = *part_code(o_ptr, i);
		if ((p = special_part(o_ptr, i))) {
			dd += p->dd;
			ds += p->ds;
			o_ptr->to_h += p->hit;
		} else if (CODE_EGO(c) == EGO_SLAYING_WEAPON) o_ptr->to_d += CODE_PVAL(c);
	}
	o_ptr->dd = MAX(1, dd);
	o_ptr->ds = ds;
	o_ptr->to_a = 0;
	o_ptr->tval2 = lev;
}

/* Called before the boni of a player are worked out. (Always all of it: dice don't survive a saved game.) */
void own_saber_update(int Ind) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr;
	int i, lev, dd;

	for (i = 0; i < INVEN_TOTAL; i++) {
		o_ptr = &p_ptr->inventory[i];
		if (!o_ptr->k_idx || !own_saber(o_ptr)) continue;
		lev = o_ptr->tval2;
		dd = o_ptr->dd;
		saber_grow(o_ptr, p_ptr->lev);
		if (lev != o_ptr->tval2 || dd != o_ptr->dd) p_ptr->window |= PW_INVEN | PW_EQUIP;
	}
}

/* It belongs to nobody else, and it can't be left behind */
bool own_saber_stays(int Ind, object_type *o_ptr) {
	if (!own_saber(o_ptr)) return(FALSE);
	if (Ind) msg_print(Ind, "\377yYou would never leave your own lightsaber behind.");
	return(TRUE);
}

/* Which one of his is it? 0 = the first one, 1 = the one for the other hand. Returns the slot, or -1 */
static int find_own(player_type *p_ptr, int second) {
	int i;

	for (i = 0; i < INVEN_TOTAL; i++)
		if (p_ptr->inventory[i].k_idx && own_saber(&p_ptr->inventory[i]) && (p_ptr->inventory[i].sval2 != 0) == (second != 0)) return(i);
	return(-1);
}

/* After death: what he held goes into his pack */
void own_saber_death(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i, j;

	for (i = INVEN_WIELD; i < INVEN_TOTAL; i++) {
		if (!p_ptr->inventory[i].k_idx || !own_saber(&p_ptr->inventory[i])) continue;
		for (j = 0; j < INVEN_PACK; j++) if (!p_ptr->inventory[j].k_idx) break;
		if (j == INVEN_PACK) continue; /* can't be */
		p_ptr->inventory[j] = p_ptr->inventory[i];
		invwipe(&p_ptr->inventory[i]);
		p_ptr->inven_cnt++;
		p_ptr->equip_cnt--;
	}
}


/* ------------------------------ Parts ------------------------------ */

bool saber_part_p(object_type *o_ptr) {
	return(o_ptr->tval == TV_JUNK && o_ptr->sval >= SV_PART_EMITTER && o_ptr->sval <= SV_PART_CRACKED);
}

/* Where does it go? -1 = nowhere */
static int part_slot(object_type *o_ptr) {
	const saber_part *p;

	if (o_ptr->tval != TV_JUNK) return(-1);
	switch (o_ptr->sval) {
	case SV_KYBER_CRYSTAL: case SV_PART_CRYSTAL: return(PART_CRYSTAL);
	case SV_PART_EMITTER: return(PART_EMITTER);
	case SV_PART_LENS: return(PART_LENS);
	case SV_PART_GRIP: return(PART_GRIP);
	case SV_PART_CELL: return(PART_CELL);
	}
	return((p = part_info(o_ptr->sval)) ? p->slot : -1);
}

/* What it costs in a store: exactly what it says */
s64b saber_part_price(object_type *o_ptr) {
	return(saber_part_p(o_ptr) && !o_ptr->name2 ? k_info[o_ptr->k_idx].cost : 0);
}

static void make_part(object_type *o_ptr, int sval) {
	invcopy(o_ptr, lookup_kind(TV_JUNK, sval));
	o_ptr->number = 1;
	o_ptr->level = 1;
	object_known(o_ptr);
}

/* One that somebody can find */
static int random_part(bool store) {
	int i, n;

	if (!store && !rand_int(QUICK_RATE)) return(SV_PART_QUICK);
	for (i = 0, n = 0; saber_parts[i].sval; i++) if (saber_parts[i].sold) n++;
	n = rand_int(n);
	for (i = 0; saber_parts[i].sval; i++) if (saber_parts[i].sold && !n--) return(saber_parts[i].sval);
	return(SV_PART_WRAPPED);
}

/* Instead of what usually lies here. Returns the kind of item, or 0. */
int saber_part_loot(struct worldpos *wpos) {
	dungeon_type *d_ptr;

	if (!wpos->wz || !(d_ptr = getdungeon(wpos))) return(0);
	switch (d_ptr->type) {
	case 2: case 17: case 22: /* Imperial Garrison, Buried Shipwreck, Old Mines */
		if (!rand_int(EMITTER_RATE)) return(lookup_kind(TV_JUNK, SV_PART_EMITTER));
	}
	if (getlevel(wpos) >= PART_LEVEL && !rand_int(PART_RATE)) return(lookup_kind(TV_JUNK, random_part(FALSE)));
	return(0);
}

/* Three Sith have special parts in theirs */
void saber_part_drop(int Ind, int m_idx) {
	player_type *p_ptr = Players[Ind];
	monster_type *m_ptr = &m_list[m_idx];
	object_type forge;
	int sval;

	switch (m_ptr->r_idx) {
	case 818: sval = SV_PART_MAUL; break;
	case 819: sval = SV_PART_DOOKU; break;
	case RI_GRIEVOUS: sval = SV_PART_GRIEVOUS; break;
	default: return;
	}
	/* Only the first time */
	if (m_ptr->clone || p_ptr->r_killed[m_ptr->r_idx] == 1 || !magik(BOSS_PART)) return;
	make_part(&forge, sval);
	forge.marked2 = ITEM_REMOVAL_NEVER;
	msg_print(Ind, "\377BA part of his lightsaber rolls over the floor.");
	s_printf("SABERPART: %s (%d) got %d.\n", p_ptr->name, p_ptr->lev, sval);
	drop_near(TRUE, 0, &forge, -1, &m_ptr->wpos, m_ptr->fy, m_ptr->fx);
}

static int stock_find(store_type *st_ptr, int k_idx) {
	int i;

	for (i = 0; i < st_ptr->stock_num; i++) if (st_ptr->stock[i].k_idx == k_idx && !st_ptr->stock[i].name2) return(i);
	return(-1);
}
/* Some things are always there: plain parts in the Gadget Shop, and an emitter in the camp of the Jawas */
void saber_stock(store_type *st_ptr) {
	object_type forge;
	int i, a, b;

	switch (st_ptr->st_idx) {
	case STORE_MAGIC: case STORE_MAGIC_DUN: a = PART_LENS; b = PART_CELL; break;
	case STORE_SALVAGE: a = b = PART_EMITTER; break;
	default: return;
	}
	for (i = a; i <= b; i++) {
		if (stock_find(st_ptr, lookup_kind(TV_JUNK, plain_parts[i])) != -1) continue;
		if (st_ptr->stock_num >= st_ptr->stock_size) store_stock_remove(st_ptr, st_ptr->stock_num - 1);
		make_part(&forge, plain_parts[i]);
		forge.number = 2;
		store_stock_add(st_ptr, &forge);
	}
}
/* What the Jawas sell. Called when some time has gone by. */
void salvage_stock(store_type *st_ptr) {
	static const byte used[][2] = {{2, 30}, {3, 25}, {4, 10}, {5, 10}, {10, 15}, {8, 5}, {7, 5}, {0, 0}};
	object_type forge;
	int i, n, tries, sv;

	/* Somebody else has bought something */
	for (i = st_ptr->stock_num - 1; i >= 0; i--)
		if (magik(st_ptr->stock[i].tval == TV_AXE ? 30 : 20)) store_stock_remove(st_ptr, i);

	saber_stock(st_ptr);

	/* Special parts */
	for (i = 0, n = 0; i < st_ptr->stock_num; i++)
		if (saber_part_p(&st_ptr->stock[i]) && (st_ptr->stock[i].name2 || st_ptr->stock[i].sval != SV_PART_EMITTER)) n++;
	for (tries = 0; n < SALVAGE_PARTS && tries < 100; tries++) {
		sv = random_part(TRUE);
		if (stock_find(st_ptr, lookup_kind(TV_JUNK, sv)) != -1) continue;
		make_part(&forge, sv);
		store_stock_add(st_ptr, &forge);
		n++;
	}

	/* Two or three used lightsabers */
	for (i = 0, n = 0; i < st_ptr->stock_num; i++) if (st_ptr->stock[i].tval == TV_AXE) n += st_ptr->stock[i].number;
	for (tries = 0; n < 2 + (tries ? 0 : rand_int(2)) && tries < 100; tries++) {
		i = rand_int(100);
		for (sv = 0; used[sv][0]; sv++) if ((i -= used[sv][1]) < 0) break;
		if (!used[sv][0]) sv = 0;
		i = lookup_kind(TV_AXE, used[sv][0]);
		if (stock_find(st_ptr, i) != -1) continue;
		invcopy(&forge, i);
		forge.number = 1;
		forge.level = 5;
		object_known(&forge);
		forge.ident |= ID_MENTAL;
		store_stock_add(st_ptr, &forge);
		n++;
	}
}
/* ------------------------------ In the stores and at the forge ------------------------------ */

static void page(int Ind) { Send_store_special_clr(Ind, 3, 19); }
/* Returns the next free row */
static int text(int Ind, int row, byte attr, cptr str) {
	char buf[1024], *c, *e;
	int len = 74;

	strnfmt(buf, sizeof(buf), "%s", str);
	c = buf;
	while (*c && row < 20) {
		if ((int)strlen(c) <= len) {
			Send_store_special_str(Ind, row++, 2, attr, c);
			break;
		}
		e = c + len;
		while (e > c && *e != ' ') e--;
		if (e == c) e = c + len;
		*e = 0;
		Send_store_special_str(Ind, row++, 2, attr, c);
		c = e + 1;
	}
	return(row);
}

/* At a place where somebody can work on lightsabers? */
static bool at_forge(player_type *p_ptr) {
	return(p_ptr->store_num == STORE_FORGE);
}
static bool at_workshop(player_type *p_ptr) {
	return(at_forge(p_ptr) || p_ptr->store_num == STORE_SALVAGE || p_ptr->store_num == STORE_MECHANIC || p_ptr->store_num == STORE_SABERSMITH);
}

/* Can he build one? */
static bool can_build(player_type *p_ptr) {
	switch (p_ptr->pclass) {
	case CLASS_JEDI: case CLASS_SITH: case CLASS_TEMPLE_GUARD: return(TRUE);
	}
	return(FALSE);
}

static int find_plain(player_type *p_ptr, int slot) {
	int i;

	for (i = 0; i < INVEN_PACK; i++)
		if (p_ptr->inventory[i].k_idx && p_ptr->inventory[i].tval == TV_JUNK && p_ptr->inventory[i].sval == plain_parts[slot] && !p_ptr->inventory[i].name2) return(i);
	return(-1);
}

/* An old lightsaber that can be taken apart */
static bool old_saber(object_type *o_ptr) {
	return(o_ptr->k_idx && o_ptr->tval == TV_AXE && !own_saber(o_ptr) && !artifact_p(o_ptr) && !o_ptr->questor);
}

/* 0 = his first one, 1 = the one for the other hand, -1 = he can't, and is told why (unless 'quiet') */
static int build_which(int Ind, bool quiet) {
	player_type *p_ptr = Players[Ind];
	cptr why = NULL;

	if (!can_build(p_ptr)) why = "Only Jedi, Sith and Jedi Temple Guards know how to build a lightsaber.";
	else if (find_own(p_ptr, 0) == -1) return(0);
	else if (find_own(p_ptr, 1) != -1) why = "You have built two lightsabers. More than two hands you don't have.";
	else if (p_ptr->lev < SECOND_LEVEL) why = "You have a lightsaber of your own. On level 30 you can build a second, short one for your other hand.";
	else if (!get_skill(p_ptr, SKILL_DUAL)) why = "You have a lightsaber of your own. A second one is only for those who can fight with two weapons.";
	else return(1);
	if (!quiet) {
		page(Ind);
		text(Ind, 5, TERM_YELLOW, why);
	}
	return(-1);
}

/* What he needs, and what he has. Returns TRUE if nothing is missing. */
static bool build_list(int Ind, int row) {
	player_type *p_ptr = Players[Ind];
	static cptr where[PARTS] = {
		"deep caves and vaults, big krayts, famous duelists",
		"Imperial Garrison, Shipwreck, Old Mines, or the Jawas",
		"the Gadget Shop in any town", "the Gadget Shop in any town", "the Gadget Shop in any town"};
	static cptr what[PARTS] = {"a kyber crystal", "an emitter", "a lens", "a grip", "a power cell"};
	bool all = TRUE, have;
	int i;

	for (i = 0; i <= PARTS; i++) {
		if (i < PARTS) have = find_plain(p_ptr, i) != -1;
		else {
			int j;

			for (j = 0, have = FALSE; j < INVEN_TOTAL; j++) if (old_saber(&p_ptr->inventory[j]) && !(j >= INVEN_WIELD && cursed_p(&p_ptr->inventory[j]))) have = TRUE;
		}
		if (!have) all = FALSE;
		Send_store_special_str(Ind, row + i, 2, have ? TERM_L_GREEN : TERM_L_DARK, have ? "[X]" : "[ ]");
		Send_store_special_str(Ind, row + i, 6, have ? TERM_WHITE : TERM_SLATE, i < PARTS ? what[i] : "an old lightsaber");
		if (!have) Send_store_special_str(Ind, row + i, 25, TERM_L_DARK, i < PARTS ? where[i] : "any one, it decides the shape");
	}
	return(all);
}

/* A look at the forge */
void forge_enter(int Ind) {
	int w, row;

	page(Ind);
	if (!can_build(Players[Ind])) {
		text(Ind, 4, TERM_WHITE, "An old forge. The tools for a lightsaber still lie here, but you don't know what to do with them.");
		return;
	}
	text(Ind, 4, TERM_WHITE, "An old forge. It is still warm, although nobody has been here for a long time.");
	w = build_which(Ind, TRUE);
	if (w == -1) {
		text(Ind, 6, TERM_WHITE, "Here you can install parts in your lightsaber, or give it another shape.");
		return;
	}
	row = text(Ind, 6, TERM_YELLOW, w ? "You can build a second lightsaber here, a short one for your other hand. You need:" : "You can build your own lightsaber here. You need:");
	if (build_list(Ind, row + 1)) text(Ind, row + 9, TERM_L_GREEN, "You have everything!");
}

/* He turns away from it: one step aside, but still in the temple. FALSE: he isn't at a forge, or all is full around it. */
bool forge_leave(int Ind) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	int i, k, y, x;

	if (!at_forge(p_ptr) || !zcave) return(FALSE);
	for (i = 0, k = rand_int(8); i < 8; i++) {
		y = p_ptr->py + ddy_ddd[(k + i) % 8];
		x = p_ptr->px + ddx_ddd[(k + i) % 8];
		if (!in_bounds(y, x) || !cave_empty_bold(zcave, y, x)) continue;
		teleport_player_to(Ind, y, x, -2);
		return(TRUE);
	}
	return(FALSE);
}

/* Building it, first step: which old one? */
static void build_color(int Ind);
static void build_start(int Ind) {
	player_type *p_ptr = Players[Ind];
	char o_name[ONAME_LEN];
	int i, w;

	p_ptr->own_ask.what = ASK_NOTHING;
	if (!at_forge(p_ptr) || (w = build_which(Ind, FALSE)) == -1) return;
	page(Ind);
	if (!build_list(Ind, 7)) {
		text(Ind, 5, TERM_YELLOW, "You don't have everything yet. You need:");
		return;
	}
	p_ptr->own_ask.num = 0;
	for (i = 0; i < INVEN_TOTAL && p_ptr->own_ask.num < OWN_ASK_MAX; i++)
		if (old_saber(&p_ptr->inventory[i]) && !(i >= INVEN_WIELD && cursed_p(&p_ptr->inventory[i]))) p_ptr->own_ask.list[p_ptr->own_ask.num++] = i;
	p_ptr->own_ask.kind = w;
	if (p_ptr->own_ask.num == 1) {
		p_ptr->own_ask.item = p_ptr->own_ask.list[0];
		build_color(Ind);
		return;
	}
	page(Ind);
	text(Ind, 4, TERM_YELLOW, w ? "Which old lightsaber do you take apart?" : "Which old lightsaber do you take apart? It decides the shape of yours.");
	for (i = 0; i < p_ptr->own_ask.num; i++) {
		object_desc(Ind, o_name, &p_ptr->inventory[p_ptr->own_ask.list[i]], TRUE, 0);
		Send_store_special_str(Ind, 6 + i, 2, TERM_WHITE, format("%2d) %s", i + 1, o_name));
	}
	p_ptr->own_ask.what = ASK_OLD;
	Send_request_num(Ind, RID_SABER_NUM, "Which one? (0 for none): ", 0, 0, p_ptr->own_ask.num);
}

/* Second step: the color of the blade */
static void build_color(int Ind) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr = &p_ptr->inventory[p_ptr->own_ask.item];
	byte sv = p_ptr->own_ask.kind ? SV_OWN_SHORT : shape_of(o_ptr->sval);
	char o_name[ONAME_LEN];
	int row;

	page(Ind);
	object_desc(Ind, o_name, o_ptr, FALSE, 256);
	row = text(Ind, 4, TERM_WHITE, format("You take your %s apart. Together with your parts it becomes %s.", o_name, saber_shapes[sv - SV_OWN_SINGLE].name));
	row = text(Ind, row + 1, TERM_WHITE, "It grows with you. Nobody else can use it, and it never gets lost.");
	if (p_ptr->pclass == CLASS_SITH) {
		text(Ind, row + 1, TERM_L_RED, "You let your anger flow into the crystal. It bleeds, and turns red.");
		p_ptr->own_ask.what = ASK_BUILD;
		Send_request_cfr(Ind, RID_SABER_YES, "Build your lightsaber?", 1);
		return;
	}
	row = text(Ind, row + 1, TERM_YELLOW, "Which color does the blade have?");
	Send_store_special_str(Ind, row + 1, 4, TERM_L_BLUE, "1) blue");
	Send_store_special_str(Ind, row + 2, 4, TERM_L_GREEN, "2) green");
	Send_store_special_str(Ind, row + 3, 4, TERM_YELLOW, "3) yellow");
	Send_store_special_str(Ind, row + 4, 4, TERM_VIOLET, "4) purple");
	p_ptr->own_ask.what = ASK_COLOR;
	Send_request_num(Ind, RID_SABER_NUM, "Which one? (0 to stop): ", 0, 0, 4);
}

static void use_up(int Ind, int item) {
	inven_item_increase(Ind, item, -1);
	inven_item_describe(Ind, item);
	inven_item_optimize(Ind, item);
}

static void hand_over(int Ind, object_type *o_ptr) {
	player_type *p_ptr = Players[Ind];
	char o_name[ONAME_LEN];
	int slot;

	object_desc(Ind, o_name, o_ptr, TRUE, 3);
	slot = inven_carry(Ind, o_ptr);
	if (slot == -1) {
		msg_format(Ind, "Your pack is full. %s lies on the ground.", o_name);
		drop_near(TRUE, 0, o_ptr, -1, &p_ptr->wpos, p_ptr->py, p_ptr->px);
	} else inven_item_describe(Ind, slot);
	p_ptr->window |= PW_INVEN | PW_EQUIP;
}

/* Last step. color: 1 to 5, see saber_color() */
static void build_do(int Ind, int color) {
	player_type *p_ptr = Players[Ind];
	object_type forge;
	int i, item = p_ptr->own_ask.item, slot;
	byte sv;

	if (!at_forge(p_ptr) || p_ptr->ghost || build_which(Ind, TRUE) != p_ptr->own_ask.kind) return;
	if (item < 0 || item >= INVEN_TOTAL || !old_saber(&p_ptr->inventory[item])) return;
	for (i = 0; i < PARTS; i++) if (find_plain(p_ptr, i) == -1) return;

	sv = p_ptr->own_ask.kind ? SV_OWN_SHORT : shape_of(p_ptr->inventory[item].sval);
	invcopy(&forge, lookup_kind(TV_AXE, sv));
	forge.number = 1;
	forge.owner = p_ptr->id;
	forge.mode = p_ptr->mode;
	forge.level = 0;
	forge.sval2 = p_ptr->own_ask.kind;
	forge.xtra8 = color;
	forge.ident |= ID_MENTAL;
	object_known(&forge);
	saber_grow(&forge, p_ptr->lev);

	/* (that one first: its place in the pack may change when something else is used up) */
	use_up(Ind, item);
	for (i = 0; i < PARTS; i++) if ((slot = find_plain(p_ptr, i)) != -1) use_up(Ind, slot);

	page(Ind);
	text(Ind, 5, TERM_WHITE, "The parts rise from the forge and turn around the crystal. One after the other they find their place.");
	text(Ind, 8, saber_color(&forge), p_ptr->own_ask.kind ? "Your second blade lights up!" : "Your own blade lights up!");
#ifdef USE_SOUND_2010
	sound(Ind, saber_sfx(&forge, "on"), NULL, SFX_TYPE_COMMAND, FALSE);
#endif
	msg_print(Ind, "\377GYou have built your own lightsaber.");
	s_printf("OWNSABER: %s (%d) built %d, color %d.\n", p_ptr->name, p_ptr->lev, sv, color);
	hand_over(Ind, &forge);
	p_ptr->update |= PU_BONUS;
}

/* ---------- Installing parts ---------- */

/* What a part does, as a name or for its description */
static cptr code_name(int code, int slot) {
	static char buf[ONAME_LEN];
	object_type forge;

	if (!code) {
		if (slot == PART_CRYSTAL) return("plain kyber crystal");
		make_part(&forge, plain_parts[slot]);
	} else if (code < EGO_CODE) make_part(&forge, code);
	else {
		make_part(&forge, slot == PART_CRYSTAL ? SV_PART_CRYSTAL : plain_parts[slot]);
		forge.name2 = CODE_EGO(code);
	}
	object_desc(0, buf, &forge, FALSE, 256);
	return(buf);
}

static int slots_open(player_type *p_ptr, object_type *o_ptr) {
	int n = MIN(PARTS, p_ptr->lev / 10);

	return(o_ptr->sval2 ? MIN(n, SECOND_PARTS) : n);
}

/* The code of a part that lies in the pack. For a kyber crystal it is what it will become. */
static int item_code(object_type *o_ptr, int cut) {
	if (o_ptr->sval == SV_KYBER_CRYSTAL) return(cut);
	if (o_ptr->name2) return(EGO_CODE + o_ptr->name2 + (MIN(61, MAX(0, o_ptr->pval)) << 9));
	if (o_ptr->sval >= SV_PART_FOCUSED || o_ptr->sval == SV_P_KYBERHEART) return(o_ptr->sval);
	return(0);
}

static void install_ask(int Ind);
/* A part was chosen from the pack */
static void install_start(int Ind, int item) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr;
	int a, b;

	p_ptr->own_ask.what = ASK_NOTHING;
	if (item < 0 || item >= INVEN_PACK || !at_workshop(p_ptr)) return;
	o_ptr = &p_ptr->inventory[item];
	page(Ind);
	a = find_own(p_ptr, 0);
	b = find_own(p_ptr, 1);
	if (a == -1 && b == -1) {
		text(Ind, 5, TERM_YELLOW, "This is only for a lightsaber that you have built yourself.");
		return;
	}
	if (!o_ptr->k_idx || part_slot(o_ptr) == -1) {
		text(Ind, 5, TERM_YELLOW, "That is no part of a lightsaber.");
		return;
	}
	if (o_ptr->sval == SV_P_KYBERHEART && p_ptr->store_num != STORE_SABERSMITH) {
		text(Ind, 5, TERM_YELLOW, "Only a master can build this in. There is one on Coruscant who can.");
		return;
	}
	p_ptr->own_ask.item = item;
	p_ptr->own_ask.kind = 0;
	p_ptr->own_ask.saber = a != -1 ? a : b;
	if (a != -1 && b != -1) {
		text(Ind, 5, TERM_YELLOW, "Which one of your lightsabers?");
		text(Ind, 7, TERM_WHITE, "1) your first one");
		text(Ind, 8, TERM_WHITE, "2) the short one for your other hand");
		p_ptr->own_ask.what = ASK_WHICH;
		Send_request_num(Ind, RID_SABER_NUM, "Which one? (0 for none): ", 0, 0, 2);
		return;
	}
	install_ask(Ind);
}

/* Is there room for one more special part? Tells him if not. */
static bool install_room(int Ind, object_type *s_ptr, int slot, int code) {
	player_type *p_ptr = Players[Ind];

	if (!code || *part_code(s_ptr, slot) || special_count(s_ptr) < slots_open(p_ptr, s_ptr)) return(TRUE);
	page(Ind);
	if (s_ptr->sval2 && special_count(s_ptr) >= SECOND_PARTS) text(Ind, 5, TERM_YELLOW, "Your second lightsaber can't take more than two special parts.");
	else text(Ind, 5, TERM_YELLOW, format("On level %d your lightsaber can have one special part%s.", (special_count(s_ptr) + 1) * 10, special_count(s_ptr) ? " more" : ""));
	return(FALSE);
}

static void install_ask(int Ind) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr = &p_ptr->inventory[p_ptr->own_ask.item], *s_ptr = &p_ptr->inventory[p_ptr->own_ask.saber];
	int slot = part_slot(o_ptr), code, old, row, price = o_ptr->sval == SV_P_KYBERHEART ? HEART_PRICE : INSTALL_PRICE;
	char name[ONAME_LEN];

	if (slot == -1) return;
	code = item_code(o_ptr, p_ptr->own_ask.kind);
	old = *part_code(s_ptr, slot);
	if (!install_room(Ind, s_ptr, slot, o_ptr->sval == SV_KYBER_CRYSTAL ? SV_PART_FROST : code)) return;
	page(Ind);

	/* A kyber crystal can become one of four things */
	if (o_ptr->sval == SV_KYBER_CRYSTAL && !p_ptr->own_ask.kind) {
		text(Ind, 4, TERM_YELLOW, "What do you make of the crystal?");
		text(Ind, 6, TERM_WHITE, "1) Frost Crystal: the blade also freezes.");
		text(Ind, 7, TERM_WHITE, "2) Storm Crystal: the blade also shocks.");
		text(Ind, 8, TERM_WHITE, "3) Venom Crystal: the blade also poisons.");
		text(Ind, 9, TERM_WHITE, "4) Cracked Crystal: a quarter more damage, but about 1 in 20 hits burns you too.");
		p_ptr->own_ask.what = ASK_CUT;
		Send_request_num(Ind, RID_SABER_NUM, "Which one? (0 for none): ", 0, 0, 4);
		return;
	}
	if (code == old && (!CODE_EGO(code) || (o_ptr->name3 & 0xFFFF) == part_seed(s_ptr, slot))) {
		text(Ind, 5, TERM_YELLOW, "There is one of these in your lightsaber already.");
		return;
	}
	if (p_ptr->au < price) {
		text(Ind, 5, TERM_YELLOW, format("That costs %d credits, and you don't have them.", price));
		return;
	}
	strcpy(name, code_name(code, slot));
	row = text(Ind, 5, TERM_WHITE, format("In goes: %s", name));
	if (slot != PART_CRYSTAL || old) (void)text(Ind, row, TERM_WHITE, format("Back into your pack: %s", code_name(old, slot)));
	p_ptr->own_ask.what = ASK_INSTALL;
	Send_request_cfr(Ind, RID_SABER_YES, format("Install it for %d credits?", price), 2);
}

static void install_do(int Ind) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr, *s_ptr, back;
	int slot, code, old, price;
	u32b seed;

	if (!at_workshop(p_ptr) || p_ptr->ghost) return;
	o_ptr = &p_ptr->inventory[p_ptr->own_ask.item];
	s_ptr = &p_ptr->inventory[p_ptr->own_ask.saber];
	if (!o_ptr->k_idx || !s_ptr->k_idx || !own_saber(s_ptr) || (slot = part_slot(o_ptr)) == -1) return;
	price = o_ptr->sval == SV_P_KYBERHEART ? HEART_PRICE : INSTALL_PRICE;
	if (o_ptr->sval == SV_P_KYBERHEART && p_ptr->store_num != STORE_SABERSMITH) return;
	code = item_code(o_ptr, p_ptr->own_ask.kind);
	if ((slot == PART_CRYSTAL && !code) || p_ptr->au < price || !install_room(Ind, s_ptr, slot, code)) return;

	/* The old part. A plain crystal stays in there: the new one is built around it. */
	old = *part_code(s_ptr, slot);
	back.k_idx = 0;
	if (old || slot != PART_CRYSTAL) {
		make_part(&back, old && old < EGO_CODE ? old : (slot == PART_CRYSTAL ? SV_PART_CRYSTAL : plain_parts[slot]));
		if (CODE_EGO(old)) {
			back.name2 = CODE_EGO(old);
			back.name3 = part_seed(s_ptr, slot);
			back.pval = CODE_PVAL(old);
		}
		back.owner = p_ptr->id;
		back.mode = p_ptr->mode;
	}

	seed = o_ptr->name3;
	*part_code(s_ptr, slot) = code;
	set_part_seed(s_ptr, slot, CODE_EGO(code) ? seed : 0);
	saber_grow(s_ptr, p_ptr->lev);
	p_ptr->au -= price;
	Send_gold(Ind, p_ptr->au, p_ptr->balance);
	p_ptr->redraw |= PR_GOLD;
	page(Ind);
	text(Ind, 5, TERM_L_GREEN, slot == PART_CRYSTAL && p_ptr->store_num == STORE_SABERSMITH ? "He works the whole night without a word. In the morning your blade sings." : "It fits. Your blade hums a new note.");
	s_printf("OWNSABER: %s (%d) installed %d (was %d) in slot %d.\n", p_ptr->name, p_ptr->lev, code, old, slot);

	/* (this moves things in the pack, so it is last) */
	use_up(Ind, p_ptr->own_ask.item);
	if (back.k_idx) hand_over(Ind, &back);
	p_ptr->update |= PU_BONUS;
	p_ptr->window |= PW_INVEN | PW_EQUIP;
}

/* The smith on Coruscant */
void own_saber_heart(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i;

	for (i = 0; i < INVEN_PACK; i++)
		if (p_ptr->inventory[i].k_idx && p_ptr->inventory[i].tval == TV_JUNK && p_ptr->inventory[i].sval == SV_P_KYBERHEART) break;
	page(Ind);
	if (i == INVEN_PACK) text(Ind, 5, TERM_WHITE, "\"Bring me a Kyber Heart, and I build it into the lightsaber that you made. They grow on Mustafar, and the Empire has a few here.\"");
	else if (find_own(p_ptr, 0) == -1 && find_own(p_ptr, 1) == -1) text(Ind, 5, TERM_WHITE, "\"A Kyber Heart only follows somebody who has built a lightsaber with his own hands. Come back when you have done that.\"");
	else install_start(Ind, i);
}

/* ---------- Another shape ---------- */

/* Can this old lightsaber give it another shape than the one that it has? */
static bool new_shape(player_type *p_ptr, int item, object_type *s_ptr) {
	object_type *o_ptr = &p_ptr->inventory[item];

	return(old_saber(o_ptr) && !(item >= INVEN_WIELD && cursed_p(o_ptr)) && shape_of(o_ptr->sval) != s_ptr->sval);
}

/* A long one doesn't fit when he holds something in the other hand. Tells him if so. */
static bool shape_fits(int Ind, int item, int slot) {
	player_type *p_ptr = Players[Ind];
	int k_idx = lookup_kind(TV_AXE, shape_of(p_ptr->inventory[item].sval));

	if (slot < INVEN_WIELD || !(k_info[k_idx].flags4 & TR4_MUST2H)) return(TRUE);
	if (slot == INVEN_WIELD && (!p_ptr->inventory[INVEN_ARM].k_idx || item == INVEN_ARM)) return(TRUE);
	page(Ind);
	text(Ind, 5, TERM_YELLOW, "That shape needs both hands. Take off what you hold in your other hand first.");
	return(FALSE);
}

static void shape_ask(int Ind);
static void shape_start(int Ind) {
	player_type *p_ptr = Players[Ind];
	object_type *s_ptr;
	char o_name[ONAME_LEN];
	int i, slot, row;

	p_ptr->own_ask.what = ASK_NOTHING;
	if (!at_forge(p_ptr)) return;
	page(Ind);
	if ((slot = find_own(p_ptr, 0)) == -1) {
		text(Ind, 5, TERM_YELLOW, find_own(p_ptr, 1) == -1 ? "This is only for a lightsaber that you have built yourself." : "The one for your other hand always stays a short one.");
		return;
	}
	s_ptr = &p_ptr->inventory[slot];
	p_ptr->own_ask.saber = slot;
	p_ptr->own_ask.num = 0;
	for (i = 0; i < INVEN_TOTAL && p_ptr->own_ask.num < OWN_ASK_MAX; i++)
		if (new_shape(p_ptr, i, s_ptr)) p_ptr->own_ask.list[p_ptr->own_ask.num++] = i;
	if (!p_ptr->own_ask.num) {
		row = text(Ind, 5, TERM_YELLOW, format("Your own lightsaber is %s. To change that, bring an old lightsaber that has the shape you want.", own_shape(s_ptr)->name));
		text(Ind, row + 1, TERM_WHITE, "It is taken apart, and everything in yours moves into it. A legendary one doesn't work.");
		return;
	}
	if (p_ptr->own_ask.num == 1) {
		p_ptr->own_ask.item = p_ptr->own_ask.list[0];
		shape_ask(Ind);
		return;
	}
	text(Ind, 4, TERM_YELLOW, format("Yours is %s. Which old one gives it a new shape?", own_shape(s_ptr)->name));
	for (i = 0; i < p_ptr->own_ask.num; i++) {
		object_desc(Ind, o_name, &p_ptr->inventory[p_ptr->own_ask.list[i]], TRUE, 0);
		Send_store_special_str(Ind, 6 + i, 2, TERM_WHITE, format("%2d) %-.42s", i + 1, o_name));
		Send_store_special_str(Ind, 6 + i, 50, TERM_L_GREEN, saber_shapes[shape_of(p_ptr->inventory[p_ptr->own_ask.list[i]].sval) - SV_OWN_SINGLE].name);
	}
	p_ptr->own_ask.what = ASK_SHAPE_OLD;
	Send_request_num(Ind, RID_SABER_NUM, "Which one? (0 for none): ", 0, 0, p_ptr->own_ask.num);
}

/* Only the kind changes: parts, color, sound and inscription stay */
static void set_shape(object_type *o_ptr, byte sv, int lev) {
	o_ptr->sval = sv;
	o_ptr->k_idx = lookup_kind(TV_AXE, sv);
	o_ptr->weight = k_info[o_ptr->k_idx].weight;
	saber_grow(o_ptr, lev);
}

static void shape_ask(int Ind) {
	player_type *p_ptr = Players[Ind];
	int item = p_ptr->own_ask.item, slot = p_ptr->own_ask.saber, row;
	object_type *o_ptr = &p_ptr->inventory[item], *s_ptr = &p_ptr->inventory[slot], then;
	char o_name[ONAME_LEN];

	if (!shape_fits(Ind, item, slot)) return;
	page(Ind);
	if (p_ptr->au < SHAPE_PRICE) {
		text(Ind, 5, TERM_YELLOW, format("That costs %d credits, and you don't have them.", SHAPE_PRICE));
		return;
	}
	then = *s_ptr;
	set_shape(&then, shape_of(o_ptr->sval), p_ptr->lev);
	object_desc(Ind, o_name, o_ptr, FALSE, 256);
	row = text(Ind, 4, TERM_WHITE, format("You take your %s apart, and it is gone. Your own lightsaber becomes %s.", o_name, own_shape(&then)->name));
	if (o_ptr->name2) row = text(Ind, row, TERM_ORANGE, "Its powers are lost, too. If you want to keep them, break it down instead.");
	row = text(Ind, row + 1, TERM_WHITE, format("Now: %dd%d (%+d,%+d).  Then: %dd%d (%+d,%+d).", s_ptr->dd, s_ptr->ds, s_ptr->to_h, s_ptr->to_d, then.dd, then.ds, then.to_h, then.to_d));
	text(Ind, row, TERM_WHITE, "The crystal, all other parts and the color stay the same.");
	p_ptr->own_ask.what = ASK_SHAPE;
	Send_request_cfr(Ind, RID_SABER_YES, format("Change its shape for %d credits?", SHAPE_PRICE), 2);
}

static void shape_do(int Ind) {
	player_type *p_ptr = Players[Ind];
	int item = p_ptr->own_ask.item, slot = p_ptr->own_ask.saber;
	object_type *s_ptr = &p_ptr->inventory[slot];
	byte sv;

	if (!at_forge(p_ptr) || p_ptr->ghost || p_ptr->au < SHAPE_PRICE) return;
	if (find_own(p_ptr, 0) != slot || !new_shape(p_ptr, item, s_ptr) || !shape_fits(Ind, item, slot)) return;
	if (saber_in_air(Ind)) {
		saber_in_air_msg(Ind);
		return;
	}
	sv = shape_of(p_ptr->inventory[item].sval);
	s_printf("OWNSABER: %s (%d) changed the shape from %d to %d.\n", p_ptr->name, p_ptr->lev, s_ptr->sval, sv);
	set_shape(s_ptr, sv, p_ptr->lev);
	p_ptr->au -= SHAPE_PRICE;
	Send_gold(Ind, p_ptr->au, p_ptr->balance);
	p_ptr->redraw |= PR_GOLD;
	page(Ind);
	text(Ind, 5, TERM_L_GREEN, format("Part after part finds its new place. Now you have %s.", own_shape(s_ptr)->name));
#ifdef USE_SOUND_2010
	sound(Ind, saber_sfx(s_ptr, "on"), NULL, SFX_TYPE_COMMAND, FALSE);
#endif

	/* (this moves things in the pack, so it is last) */
	use_up(Ind, item);
	p_ptr->update |= PU_BONUS;
	p_ptr->window |= PW_INVEN | PW_EQUIP;
}

/* ---------- Breaking down excellent lightsabers ---------- */

static int bits(u32b f) {
	int n = 0;

	while (f) {
		f &= f - 1;
		n++;
	}
	return(n);
}

/* A part can only remember 16 bits of what was random about a power. Look for the 16 bits that give
   the same, or else as much of it as possible. (With two powers on one lightsaber 'f' has the flags of both.) */
static u32b find_seed(int ego, u32b f[7]) {
	u32b seed, best = 1;
	int score, best_score = -100000, max;
	artifact_type *a_ptr;

	for (max = 0, score = 0; score < 7; score++) max += bits(f[score]);
	for (seed = 1; seed < 20000; seed++) {
		a_ptr = power_flags(ego, seed);
#define SEED_SCORE(A, B) (bits((A) & (B)) - 100 * bits((A) & ~(B)))
		score = SEED_SCORE(a_ptr->flags1, f[1]) + SEED_SCORE(a_ptr->flags2, f[2]) + SEED_SCORE(a_ptr->flags3, f[3]) +
		    SEED_SCORE(a_ptr->flags4, f[4]) + SEED_SCORE(a_ptr->flags5, f[5]) + SEED_SCORE(a_ptr->flags6, f[6]) + SEED_SCORE(a_ptr->esp, f[0]);
		if (score > best_score) {
			best_score = score;
			best = seed;
			if (score == max) break;
		}
	}
	return(best);
}

static bool breakable(int Ind, object_type *o_ptr, bool tell) {
	cptr why = NULL;

	if (!o_ptr->k_idx || o_ptr->tval != TV_AXE) why = "That is no lightsaber.";
	else if (own_saber(o_ptr)) why = "Not your own lightsaber!";
	else if (artifact_p(o_ptr)) why = "Nobody breaks down a legendary lightsaber.";
	else if (!object_known_p(Ind, o_ptr)) why = "First find out what it can do.";
	else if (!o_ptr->name2) why = "There is nothing special about it. Only the powers of excellent lightsabers can be moved.";
	else if (power_slot(o_ptr->name2) == -1 && (!o_ptr->name2b || power_slot(o_ptr->name2b) == -1))
		why = o_ptr->name2 == EGO_BRAND_FIRE ? "Every lightsaber burns already. There is nothing to move." : "Whatever is in there, you don't want it in yours.";
	if (!why) return(TRUE);
	if (tell) {
		page(Ind);
		text(Ind, 5, TERM_YELLOW, why);
	}
	return(FALSE);
}

static void break_start(int Ind, int item) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr;
	char o_name[ONAME_LEN];
	int i, ego, row;

	p_ptr->own_ask.what = ASK_NOTHING;
	if (item < 0 || item >= INVEN_TOTAL || !at_workshop(p_ptr)) return;
	o_ptr = &p_ptr->inventory[item];
	if (!breakable(Ind, o_ptr, TRUE)) return;
	if (item >= INVEN_WIELD && cursed_p(o_ptr)) return;
	page(Ind);
	object_desc(Ind, o_name, o_ptr, FALSE, 256);
	row = text(Ind, 5, TERM_WHITE, format("If you break down your %s, it is gone. You get:", o_name));
	for (i = 0; i < 2; i++) {
		ego = i ? o_ptr->name2b : o_ptr->name2;
		if (!ego || power_slot(ego) == -1) continue;
		row = text(Ind, row, TERM_L_GREEN, format("  %s", code_name(EGO_CODE + ego, power_slot(ego))));
	}
	text(Ind, row + 1, TERM_WHITE, "You can put it into the lightsaber that you built yourself.");
	p_ptr->own_ask.item = item;
	p_ptr->own_ask.what = ASK_BREAK;
	Send_request_cfr(Ind, RID_SABER_YES, "Break it down?", 2);
}

static void break_do(int Ind) {
	player_type *p_ptr = Players[Ind];
	int item = p_ptr->own_ask.item, i, ego, n = 0;
	object_type *o_ptr = &p_ptr->inventory[item], part[2];
	object_kind *k_ptr;
	artifact_type *a_ptr;
	u32b f[7];

	if (!at_workshop(p_ptr) || p_ptr->ghost || !breakable(Ind, o_ptr, FALSE)) return;
	k_ptr = &k_info[o_ptr->k_idx];
	for (i = 0; i < 2; i++) {
		ego = i ? o_ptr->name2b : o_ptr->name2;
		if (!ego || power_slot(ego) == -1) continue;
		a_ptr = ego_make(o_ptr);
		f[0] = a_ptr->esp; f[1] = a_ptr->flags1; f[2] = a_ptr->flags2; f[3] = a_ptr->flags3;
		f[4] = a_ptr->flags4; f[5] = a_ptr->flags5; f[6] = a_ptr->flags6;
		make_part(&part[n], power_slot(ego) == PART_CRYSTAL ? SV_PART_CRYSTAL : plain_parts[power_slot(ego)]);
		part[n].name2 = ego;
		part[n].name3 = find_seed(ego, f);
		/* Slaying is about bigger dice: so much more does it hurt, on average, with a burning blade */
		if (ego == EGO_SLAYING_WEAPON) part[n].pval = MIN(30, MAX(4, o_ptr->dd * (o_ptr->ds + 1) - k_ptr->dd * (k_ptr->ds + 1)));
		else {
			a_ptr = power_flags(ego, part[n].name3);
			if ((a_ptr->flags1 & TR1_PVAL_MASK) || (a_ptr->flags5 & TR5_PVAL_MASK)) part[n].pval = MIN(15, MAX(0, o_ptr->pval));
		}
		part[n].owner = p_ptr->id;
		part[n].mode = p_ptr->mode;
		n++;
	}
	s_printf("OWNSABER: %s (%d) broke down %d/%d.\n", p_ptr->name, p_ptr->lev, o_ptr->name2, o_ptr->name2b);
	page(Ind);
	text(Ind, 5, TERM_L_GREEN, "Sparks fly, and the old hilt falls apart.");
	use_up(Ind, item);
	for (i = 0; i < n; i++) hand_over(Ind, &part[i]);
	p_ptr->update |= PU_BONUS;
}

/* ---------- What the Jawa knows ---------- */

static void ask(int Ind) {
	player_type *p_ptr = Players[Ind];
	int row, w;

	page(Ind);
	if (!can_build(p_ptr)) {
		text(Ind, 4, TERM_WHITE, "\"Utinni! Good parts, all found, nobody wanted them. Only Jedi, Sith and Temple Guards can build with them. But anybody can buy, yes?\"");
		return;
	}
	w = build_which(Ind, TRUE);
	if (w == -1) {
		row = text(Ind, 4, TERM_WHITE, "\"You have made your own? Good, good! Then you want special parts. We have special parts. One on level 10, one more on level 20, until it has five.\"");
		row = text(Ind, row, TERM_WHITE, "\"I install them here, 5000 credits. The mechanic in Tosche Station does it too, and at an old forge you do it yourself. There you can give it another shape, too.\"");
		text(Ind, row, TERM_WHITE, "\"You have an excellent lightsaber that you don't need? I break it down, and its power goes into yours. Legendary ones I don't touch!\"");
		return;
	}
	row = text(Ind, 4, TERM_WHITE, w ? "\"A second one, for the other hand? A short one. You need all of it once more:\"" : "\"You want to make your own? Nobody can take it from you, and it gets better when you get better. You need:\"");
	build_list(Ind, row + 1);
	text(Ind, row + 8, TERM_WHITE, "\"Then find an old forge. The Jedi and the Sith had them in their temples, below the ground. About one temple in three still has one.\"");
}

/* ---------- Commands and answers ---------- */

/* A command in one of the stores. FALSE: not one of ours. */
bool own_saber_action(int Ind, int act, int item) {
	switch (act) {
	case BACT_SABER_BUILD: build_start(Ind); break;
	case BACT_SABER_INSTALL: install_start(Ind, item); break;
	case BACT_SABER_BREAK: break_start(Ind, item); break;
	case BACT_SABER_SHAPE: shape_start(Ind); break;
	case BACT_SABER_ASK: ask(Ind); break;
	default: return(FALSE);
	}
	return(TRUE);
}

void own_saber_number(int Ind, int num) {
	static const byte cuts[4] = {SV_PART_FROST, SV_PART_STORM, SV_PART_VENOM, SV_PART_CRACKED};
	player_type *p_ptr = Players[Ind];
	int what = p_ptr->own_ask.what, i;

	p_ptr->own_ask.what = ASK_NOTHING;
	if (num < 1 || p_ptr->store_num == -1) {
		if (p_ptr->store_num != -1 && at_workshop(p_ptr)) page(Ind);
		return;
	}
	switch (what) {
	case ASK_OLD:
		if (num > p_ptr->own_ask.num || !old_saber(&p_ptr->inventory[p_ptr->own_ask.list[num - 1]])) return;
		p_ptr->own_ask.item = p_ptr->own_ask.list[num - 1];
		build_color(Ind);
		break;
	case ASK_SHAPE_OLD:
		if (num > p_ptr->own_ask.num || !new_shape(p_ptr, p_ptr->own_ask.list[num - 1], &p_ptr->inventory[p_ptr->own_ask.saber])) return;
		p_ptr->own_ask.item = p_ptr->own_ask.list[num - 1];
		shape_ask(Ind);
		break;
	case ASK_COLOR:
		if (num <= 4) build_do(Ind, num);
		break;
	case ASK_WHICH:
		if (num > 2 || (i = find_own(p_ptr, num - 1)) == -1) return;
		p_ptr->own_ask.saber = i;
		install_ask(Ind);
		break;
	case ASK_CUT:
		if (num > 4) return;
		p_ptr->own_ask.kind = cuts[num - 1];
		install_ask(Ind);
		break;
	}
}

void own_saber_confirm(int Ind, bool yes) {
	player_type *p_ptr = Players[Ind];
	int what = p_ptr->own_ask.what;

	p_ptr->own_ask.what = ASK_NOTHING;
	if (what == ASK_DESTROY) {
		object_type *o_ptr = &p_ptr->inventory[p_ptr->own_ask.item];

		if (!yes || !o_ptr->k_idx || !own_saber(o_ptr) || saber_in_air(Ind)) return;
		s_printf("OWNSABER: %s (%d) destroyed one.\n", p_ptr->name, p_ptr->lev);
		msg_print(Ind, "You let go, and the crystal falls silent.");
		use_up(Ind, p_ptr->own_ask.item);
		p_ptr->update |= PU_BONUS;
		return;
	}
	if (p_ptr->store_num == -1) return;
	if (!yes) {
		page(Ind);
		return;
	}
	switch (what) {
	case ASK_BUILD: build_do(Ind, 5); break;
	case ASK_INSTALL: install_do(Ind); break;
	case ASK_SHAPE: shape_do(Ind); break;
	case ASK_BREAK: break_do(Ind); break;
	}
}

/* He wants to throw it away for good. TRUE: he is asked first. */
bool own_saber_destroy(int Ind, int item) {
	player_type *p_ptr = Players[Ind];

	if (item < 0 || !own_saber(&p_ptr->inventory[item])) return(FALSE);
	p_ptr->own_ask.what = ASK_DESTROY;
	p_ptr->own_ask.item = item;
	Send_request_cfr(Ind, RID_SABER_YES, "This is your own lightsaber! Destroy it with everything in it?", 2);
	return(TRUE);
}

/* When somebody looks at it closely */
void own_saber_describe(object_type *o_ptr, FILE *fff) {
	const saber_part *p;
	artifact_type *a_ptr;
	int i, c, n;
	static const struct { u32b f; cptr name; } boni[] = {
		{TR1_STR, "strength"}, {TR1_INT, "intelligence"}, {TR1_WIS, "wisdom"}, {TR1_DEX, "dexterity"}, {TR1_CON, "constitution"}, {TR1_CHR, "charisma"},
		{TR1_MANA, "energy capacity"}, {TR1_LIFE, "health"}, {TR1_STEALTH, "stealth"}, {TR1_SPEED, "speed"}, {TR1_BLOWS, "blows per turn"}, {0, NULL}};

	if (saber_part_p(o_ptr)) {
		if (!o_ptr->name2) return;
		if (o_ptr->name2 == EGO_SLAYING_WEAPON) fprintf(fff, "\377W%d more damage with every hit.\n", (int)o_ptr->pval);
		else if (o_ptr->pval) {
			a_ptr = power_flags(o_ptr->name2, o_ptr->name3);
			for (i = 0; boni[i].f; i++) if (a_ptr->flags1 & boni[i].f) fprintf(fff, "\377WIt gives %+d to your %s.\n", (int)o_ptr->pval, boni[i].name);
		}
		return;
	}
	if (!own_saber(o_ptr)) return;
	fprintf(fff, "\377WIt has:\n");
	for (i = 0; i < PARTS; i++) {
		c = *part_code(o_ptr, i);
		p = special_part(o_ptr, i);
		if (!c) fprintf(fff, "\377s a plain %s\n", part_names[i]);
		else if (p) fprintf(fff, "\377B %s\377W: %s\n", code_name(c, i), p->does);
		else fprintf(fff, "\377B %s\n", code_name(c, i));
	}
	for (i = 0; boni[i].f; i++) {
		n = boni[i].f == TR1_BLOWS ? own_saber_blows(o_ptr) : own_saber_bonus(o_ptr, boni[i].f);
		if (n) fprintf(fff, "\377WIt gives %+d to your %s.\n", n, boni[i].name);
	}
	if ((n = own_saber_crit(o_ptr))) fprintf(fff, "\377WIt gives %+d to your critical hits.\n", n);
	if (own_shape(o_ptr)->parry || saber_has(o_ptr, SV_PART_GUARD)) {
		for (i = 0, n = own_shape(o_ptr)->parry; i < PARTS; i++) if ((p = special_part(o_ptr, i))) n += p->parry;
		fprintf(fff, "\377WYou parry %d%% more attacks with it.\n", n);
	}
}

/* The powers of a part, or of what is in it, for the description: which flags does it have? */
void saber_part_flags(object_type *o_ptr, u32b *f1, u32b *f2, u32b *f3, u32b *f4, u32b *f5, u32b *f6, u32b *esp) {
	artifact_type *a_ptr = power_flags(o_ptr->name2, o_ptr->name3);

	(*f1) |= a_ptr->flags1;
	(*f2) |= a_ptr->flags2;
	(*f3) |= a_ptr->flags3 & ~TR3_ACTIVATE;
	(*f4) |= a_ptr->flags4;
	(*f5) |= a_ptr->flags5;
	(*f6) |= a_ptr->flags6;
	(*esp) |= a_ptr->esp;
}
