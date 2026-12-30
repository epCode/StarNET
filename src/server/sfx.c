/* File: sfx.c
 *
 * StarNET: Which sound belongs to which gun, lightsaber, enemy, place and material.
 *
 * The events are listed in lib/scpt/audio.lua, the files in lib/xtra/starnet-sounds/sound.cfg
 * and in my-sounds.cfg next to it. A name like "gun_e11.luke" or "saber_swing.17" is a set of
 * samples of its own, see sound_set() in common/common.c. If the client has no such set, it
 * plays the normal samples of the event.
 */

#define SERVER

#include "angband.h"

#ifdef USE_SOUND_2010

/* Several names can be in use at the same time */
#define SFX_BUFFERS	8
static char *sfx_name(cptr event, cptr set) {
	static char buf[SFX_BUFFERS][48];
	static int n = 0;

	n = (n + 1) % SFX_BUFFERS;
	strnfmt(buf[n], sizeof(buf[n]), "%s.%s", event, set);
	return(buf[n]);
}


/* ------------------------------ Places and materials ------------------------------ */

/* What does it sound like here? Shots echo differently in a cave than between trees. */
static cptr sfx_place(struct worldpos *wpos) {
	if (wpos->wz) {
		dungeon_type *d_ptr = getdungeon(wpos);

		if (d_ptr) switch (d_ptr->type) {
		case 27: case 29: /* Womp Rat Dens (in Beggar's Canyon), Slot Canyons */
			return("canyon");
		case 36: case 37: /* The Shadowlands, The Origin Tree */
			return("forest");
		case 7: case 9: case 18: case 20: case 25: case 32: case 40: case 47: case 54:
			/* Underground Lake, Sarlacc, Podrace Arena, Krayt Dragon Lair, Gladiator Pits, Gorax Cave, Lava Mines, Detention Center, The Pit */
			return("hall");
		}
		return("indoor");
	}

	if (istown(wpos)) return("town");
	switch (wild_info[wpos->wy][wpos->wx].type) {
	case WILD_FOREST: case WILD_DENSEFOREST:
	case WILD_END_FOREST: case WILD_KAS_WROSHYR: case WILD_KAS_SHADOW: case WILD_KAS_MARSH:
		return("forest");
	case WILD_MOUNTAIN: case WILD_VOLCANO: case WILD_MUS_VOLCANO: case WILD_MUS_CANYON:
		return("canyon");
	case WILD_COR_HOMES: case WILD_COR_TOWERS: case WILD_COR_INDUSTRY: case WILD_COR_SLUMS: case WILD_COR_PADS: case WILD_COR_NIGHT:
		return("town");
	}
	return("field");
}

/* Is everything made of metal here? */
static bool sfx_metal_place(struct worldpos *wpos) {
	dungeon_type *d_ptr = wpos->wz ? getdungeon(wpos) : NULL;

	if (d_ptr) switch (d_ptr->type) {
	case 2: case 6: case 16: case 17: /* Imperial Garrison, Death Star, Sandcrawler, Shipwreck */
	case 33: case 34: case 35: case 38: /* Scout Trooper Outpost, AT-ST Yard, Shield Generator Bunker, Imperial Refinery */
	case 44: case 45: case 47: case 48: case 49: case 51: /* The Works, Level 1313, Detention Center, Academy, ISB, Grand Admiral's Command */
		return(TRUE);
	}
	return(FALSE);
}

/* What is this grid made of? */
static cptr sfx_material(struct worldpos *wpos, int y, int x) {
	cave_type **zcave = getcave(wpos);
	int feat;
	cptr name;

	if (!zcave || !in_bounds_array(y, x)) return("rock");
	feat = zcave[y][x].feat;
	name = f_name + f_info[feat].name;

	if (my_strcasestr(name, "water")) return("water");
	if (my_strcasestr(name, "ice")) return("ice");
	if (my_strcasestr(name, "snow")) return("snow");
	if (my_strcasestr(name, "tree") || my_strcasestr(name, "bush") || my_strcasestr(name, "grass") ||
	    my_strcasestr(name, "ivy") || my_strcasestr(name, "web") || my_strcasestr(name, "flower") || my_strcasestr(name, "crop"))
		return("plant");
	if (my_strcasestr(name, "sand") || my_strcasestr(name, "dirt") || my_strcasestr(name, "mud") || my_strcasestr(name, "ash")) return("sand");
	if (my_strcasestr(name, "door") || my_strcasestr(name, "metal") || sfx_metal_place(wpos)) return("metal");
	/* The desert floor */
	if (!wpos->wz && cave_floor_bold(zcave, y, x)) return("sand");
	return("rock");
}


/* ------------------------------ Guns ------------------------------ */

/* Every gun can have its own sound. Clients that have none for it play the one of its kind instead. */
cptr gun_sound(int sval) {
	switch (sval) {
	case 1: return("gun_dl18");
	case 2: return("gun_rg4d");
	case 3: return("gun_se14c");
	case 4: return("gun_dh17");
	case 5: return("gun_s5");
	case 6: return("gun_defender");
	case 7: return("gun_dt12");
	case 8: return("gun_dc17");
	case 9: return("gun_blurrg1120");
	case 10: return("gun_se44");
	case 11: return("gun_se44c");
	case 12: return("gun_glie44");
	case 13: return("gun_a180");
	case 14: return("gun_x8");
	case 15: return("gun_k16");
	case 16: return("gun_dt29");
	case 17: return("gun_dl44");
	case SV_P_LL30: return("gun_ll30");
	case SV_P_WESTAR: return("gun_westar35");
	case 20: return("gun_e5");
	case 21: return("gun_a280c");
	case 22: return("gun_e11");
	case 23: return("gun_ee4");
	case 24: return("gun_cr2");
	case 25: return("gun_dc15");
	case 26: return("gun_a280");
	case 27: return("gun_el16");
	case 28: return("gun_e11d");
	case 29: return("gun_f11d");
	case 30: return("gun_stw48");
	case 31: return("gun_ee3");
	case 32: return("gun_dc15a");
	case 33: return("gun_el16hfe");
	case SV_P_A300: return("gun_a300");
	case 40: return("gun_rt97c");
	case 41: return("gun_t21");
	case 42: return("gun_dlt19");
	case 43: return("gun_e5c");
	case 44: return("gun_m45");
	case 45: return("gun_t21b");
	case 46: return("gun_dc15le");
	case 47: return("gun_fwmb10");
	case 48: return("gun_tl50");
	case 49: return("gun_fwmb10k");
	case SV_P_Z6: return("gun_z6");
	case 61: return("gun_valken38x");
	case 62: return("gun_dlt20a");
	case 63: return("gun_e5s");
	case 64: return("gun_relbyv10");
	case 65: return("gun_a280cfe");
	case 66: return("gun_dlt19x");
	case 67: return("gun_iqa11");
	case 68: return("gun_dlt19d");
	case 69: return("gun_nt242");
	case SV_P_E11S: return("gun_e11s");
	case SV_GUN_DISRUPTOR_PISTOL: return("gun_de10");
	case SV_GUN_DISRUPTOR_RIFLE: return("gun_dxr6");
	case SV_P_HBOWCASTER: return("gun_hbowcaster");
	case SV_P_RBOWCASTER: return("gun_rbowcaster");
	}
	return(gun_kind_sound(sval));
}

/* Every kind of blaster has its own sound */
cptr gun_kind_sound(int sval) {
	switch (sval) {
	case SV_GUN_CYCLER: return("gun_cycler");
	case SV_GUN_SCATTER: return("gun_scatter");
	case SV_GUN_SHOCK: return("gun_shock");
	case SV_GUN_BOWCASTER: case SV_P_HBOWCASTER: case SV_P_RBOWCASTER: return("gun_bowcaster");
	case SV_GUN_ROCKET: return("gun_rocket");
	case SV_GUN_DISRUPTOR_PISTOL:
	case SV_GUN_DISRUPTOR_RIFLE: return("gun_disruptor");
	}
	if (sval <= SV_GUN_PISTOL_END) return("gun_pistol");
	if (sval <= SV_GUN_RIFLE_END) return("gun_rifle");
	if (sval <= SV_GUN_HEAVY_END) return("gun_heavy");
	return("gun_sniper");
}

/* Famous guns sound a bit different from the others of their model */
static cptr gun_owner(object_type *o_ptr) {
	switch (o_ptr->name1) {
	case 124: return("cassian");
	case 125: return("chewbacca");
	case 126: return("phasma");
	case 152: return("bossk");
	case 171: return("boba");
	case 172: return("luke");
	case 173: return("leia");
	case 213: return("iden");
	case 215: return("han");
	case 230: return("dengar");
	case 269: return("dune");
	case 277: return("rex");
	case 301: return("rako");
	}
	return(NULL);
}

/* The echo of a shot depends on the place and on the kind of gun */
static cptr gun_echo(struct worldpos *wpos, cptr kind) {
	char set[30];

	strnfmt(set, sizeof(set), "%s_%s", sfx_place(wpos), kind);
	return(sfx_name("gun_echo", set));
}

/* A player fires a shot. at_target: He aims at somebody, precise: The technique Precision Shot. */
void sfx_shot(int Ind, object_type *g_ptr, int pack, bool at_target, bool precise) {
	cptr gun = gun_sound(g_ptr->sval), kind = gun_kind_sound(g_ptr->sval), owner = gun_owner(g_ptr);
	struct worldpos *wpos = &Players[Ind]->wpos;

	if (pack == SV_PACK_STUN && g_ptr->sval != SV_GUN_ROCKET) sound(Ind, "gun_stun", gun, SFX_TYPE_ATTACK, FALSE);
	else if (precise) sound(Ind, "gun_deadeye", gun, SFX_TYPE_ATTACK, FALSE);
	/* Smart rockets find their target by themselves, if they have one */
	else if (g_ptr->sval == SV_GUN_ROCKET) sound(Ind, at_target ? sfx_name(gun, "alt") : gun, kind, SFX_TYPE_ATTACK, FALSE);
	else if (owner) sound(Ind, sfx_name(gun, owner), kind, SFX_TYPE_ATTACK, FALSE);
	/* A charged shot */
	else if (pack == SV_PACK_OVERCHARGED || pack == SV_PACK_EXPLOSIVE) sound(Ind, sfx_name(gun, "alt"), kind, SFX_TYPE_ATTACK, FALSE);
	else sound(Ind, gun, kind, SFX_TYPE_ATTACK, FALSE);

	if (pack == SV_PACK_ION) sound(Ind, "gun_ion", NULL, SFX_TYPE_ATTACK, FALSE);

	/* One echo at a time is enough */
	if (g_ptr->sval <= SV_GUN_PISTOL_END) sound(Ind, gun_echo(wpos, "pistol"), sfx_name("gun_echo", sfx_place(wpos)), SFX_TYPE_NO_OVERLAP, FALSE);
	else if (gun_class(g_ptr->sval) == GUN_SCOPE) sound(Ind, gun_echo(wpos, "sniper"), sfx_name("gun_echo", sfx_place(wpos)), SFX_TYPE_NO_OVERLAP, FALSE);
	else if (g_ptr->sval > SV_GUN_RIFLE_END) sound(Ind, gun_echo(wpos, "heavy"), sfx_name("gun_echo", sfx_place(wpos)), SFX_TYPE_NO_OVERLAP, FALSE);
	else sound(Ind, sfx_name("gun_echo", sfx_place(wpos)), NULL, SFX_TYPE_NO_OVERLAP, FALSE);
}

/* A shot (or something that was thrown) hits a wall or the ground */
void sfx_impact(struct worldpos *wpos, int y, int x, bool thrown) {
	sound_near_site(y, x, wpos, 0, sfx_name(thrown ? "arrow_hit" : "gun_wall", sfx_material(wpos, y, x)), NULL, SFX_TYPE_ATTACK, FALSE);
}

/* A shot (or something that was thrown) hits a monster */
void sfx_impact_monster(int Ind, int m_idx, bool thrown) {
	monster_type *m_ptr = &m_list[m_idx];
	bool droid = is_droid(race_inf(m_ptr));

	if (thrown) sound_near_site(m_ptr->fy, m_ptr->fx, &m_ptr->wpos, 0, droid ? "arrow_hit.metal" : "arrow_hit.soft", NULL, SFX_TYPE_ATTACK, FALSE);
	else sound_near_site(m_ptr->fy, m_ptr->fx, &m_ptr->wpos, 0, droid ? "gun_hit.droid" : "gun_hit", NULL, SFX_TYPE_ATTACK, FALSE);
}

/* A gun or lightsaber that was put away goes into the inventory. That makes no second noise. */
static int sfx_put_away_ind = 0;
static s32b sfx_put_away_turn = 0;
bool sfx_was_put_away(int Ind, int tval) {
	return((tval == TV_BOW || tval == TV_AXE) && sfx_put_away_ind == Ind && sfx_put_away_turn == turn);
}

/* Something gets ready, is loaded, put on or taken off. Returns FALSE if it is nothing special. */
bool sfx_equip(int Ind, object_type *o_ptr, bool on) {
	if (!on) {
		sfx_put_away_ind = Ind;
		sfx_put_away_turn = turn;
	}
	switch (o_ptr->tval) {
	case TV_AXE:
		sound(Ind, saber_sfx(o_ptr, on ? "on" : "off"), "item_axe", SFX_TYPE_COMMAND, FALSE);
		return(TRUE);
	case TV_BOW:
		sound(Ind, sfx_name(gun_sound(o_ptr->sval), on ? "on" : "off"), "item_bow", SFX_TYPE_COMMAND, FALSE);
		return(TRUE);
	case TV_SHOT:
		if (!on) return(FALSE);
		sound(Ind, "gun_reload", "item_shot", SFX_TYPE_COMMAND, FALSE);
		return(TRUE);
	}
	return(FALSE);
}


/* ------------------------------ What enemies shoot with ------------------------------ */

/* Everybody whose weapon is known. "magic": Uses it for fire and plasma bolts, too.
   "heavy" is for missiles, if that is another weapon. All others use the usual sound of the attack. */
static const struct {
	int r_idx;
	cptr gun;
	bool magic;
	cptr heavy;
} monster_guns[] = {
	{   83, "gun_dl18", FALSE, NULL },		/* Rookie bounty hunter */
	{  138, "gun_ee3", FALSE, NULL },		/* Jodo Kast */
	{  142, "gun_dh17", FALSE, NULL },		/* Rookie tracker */
	{  185, "gun_uwing", FALSE, NULL },		/* Abandoned pack crate */
	{  234, "gun_dl18", FALSE, NULL },		/* Krykna rider */
	{  244, "gun_cycler", FALSE, NULL },		/* Black-wrapped Tusken */
	{  313, "gun_cycler", FALSE, NULL },		/* Elite Tusken */
	{  345, "gun_ee4", FALSE, NULL },		/* Bounty hunter */
	{  516, "gun_k23", FALSE, NULL },		/* Master burglar */
	{  539, "ewok_bow", FALSE, NULL },		/* Ewok sharpshooter */
	{  558, "gun_f11aba", FALSE, NULL },		/* Colossus droid */
	{  604, "gun_e5bx", TRUE, NULL },		/* Commando droid captain */
	{  607, "gun_e5bx", TRUE, NULL },		/* Black commando droid */
	{  608, "gun_dlt19d", TRUE, NULL },		/* Dark trooper */
	{  609, "gun_walker", TRUE, NULL },		/* AT-RT walker */
	{  612, "gun_e5bx", TRUE, NULL },		/* Nether commando droid */
	{  637, "gun_westar35", FALSE, NULL },		/* Bounty hunter veteran */
	{  659, "gun_e11.trooper", TRUE, NULL },	/* Imperial jet trooper */
	{  691, "gun_f11aba", FALSE, NULL },		/* Scrap krayt */
	{  696, "gun_defender", FALSE, NULL },		/* Grand master thief */
	{  763, "gun_walker", FALSE, NULL },		/* Bile walker */
	{  807, "gun_f11aba", TRUE, NULL },		/* AT-AT walker */
	{  860, "gun_ee3.boba", FALSE, NULL },		/* Boba Fett */
	{  864, "gun_a280cfe", FALSE, NULL },		/* Togruta sharpshooter */
	{  866, "gun_cycler", FALSE, NULL },		/* Tusken war band elite */
	{  945, "gun_nt242", FALSE, NULL },		/* Chiss sharpshooter */
	{  947, "gun_valken38x", FALSE, NULL },		/* Zuckuss */
	{  948, "gun_dt12", FALSE, NULL },		/* Greedo */
	{  949, "gun_dlt20a", TRUE, NULL },		/* IG-88 */
	{  950, "gun_dlt19", FALSE, NULL },		/* 4-LOM */
	{  951, "gun_dlt19.dengar", TRUE, NULL },	/* Dengar */
	{  952, "gun_relbyv10.bossk", TRUE, NULL },	/* Bossk */
	{  991, "gun_rk3", TRUE, NULL },		/* Imperial signals officer */
	{  992, "gun_dlt19", TRUE, NULL },		/* Heavy stormtrooper */
	{  993, "gun_walker", TRUE, NULL },		/* AT-DP walker */
	{  999, "gun_rk3", TRUE, NULL },		/* Imperial pilot */
	{ 1015, "gun_b2", TRUE, NULL },			/* Bronze war droid */
	{ 1166, "gun_dt29", FALSE, NULL },		/* General Grievous */
	{ 1169, "gun_scout", FALSE, NULL },		/* Forest scout trooper */
	{ 1170, "gun_scout", FALSE, "gun_uwing" },	/* Speeder bike scout */
	{ 1171, "gun_e11.trooper", FALSE, NULL },	/* Forest stormtrooper */
	{ 1172, "gun_walker", TRUE, NULL },		/* Forest AT-ST */
	{ 1175, "gun_dlt19d", FALSE, NULL },		/* Death trooper scout */
	{ 1179, "ewok_bow", FALSE, NULL },		/* Dulok raider */
	{ 1194, "gun_relbyv10", FALSE, NULL },		/* Trandoshan guild hunter */
	{ 1195, "gun_ee4", FALSE, NULL },		/* Trandoshan slaver */
	{ 1196, "gun_dlt19x", FALSE, NULL },		/* Trandoshan trophy hunter */
	{ 1197, "gun_e11.trooper", FALSE, NULL },	/* Occupation trooper */
	{ 1201, "gun_e11d", FALSE, NULL },		/* KX security droid */
	{ 1205, "gun_a180", FALSE, NULL },		/* Mustafarian warrior */
	{ 1206, "gun_a180", FALSE, NULL },		/* Mustafarian lava rider */
	{ 1212, "gun_uwing", FALSE, NULL },		/* Lava skiff gunner */
	{ 1213, "gun_ee4", FALSE, NULL },		/* Black Sun soldier */
	{ 1214, "gun_x8", FALSE, NULL },		/* Black Sun assassin */
	{ 1215, "gun_ee4", FALSE, NULL },		/* Black Sun bodyguard */
	{ 1217, "gun_e11.trooper", FALSE, NULL },	/* 501st Legion trooper */
	{ 1218, "gun_dlt19", FALSE, NULL },		/* Lava trooper sergeant */
	{ 1224, "gun_k23", FALSE, NULL },		/* Street thug */
	{ 1227, "gun_defender", FALSE, NULL },		/* Pyke enforcer */
	{ 1228, "gun_dh17", FALSE, NULL },		/* Pyke spice captain */
	{ 1229, "gun_dl44", FALSE, NULL },		/* Crimson Dawn enforcer */
	{ 1230, "gun_se14c", FALSE, NULL },		/* Swoop gang rider */
	{ 1231, "gun_stun", FALSE, NULL },		/* Police droid */
	{ 1232, "gun_dc15", FALSE, NULL },		/* Coruscant Guard trooper */
	{ 1233, "gun_e11d", FALSE, NULL },		/* Coruscant riot trooper */
	{ 1241, "gun_e5", FALSE, NULL },		/* Scrapped battle droid */
	{ 1242, "gun_droideka", FALSE, NULL },		/* Rusty droideka */
	{ 1247, "gun_b2", TRUE, NULL },			/* Clone Wars relic droid */
	{ 1248, "gun_e11.trooper", FALSE, NULL },	/* Detention guard */
	{ 1251, "gun_rk3", FALSE, NULL },		/* Imperial cadet */
	{ 1252, "gun_e11.trooper", FALSE, NULL },	/* Combat instructor */
	{ 1253, "gun_walker", TRUE, NULL },		/* AT-DP training walker */
	{ 1254, "gun_rk3", FALSE, NULL },		/* ISB agent */
	{ 1255, "gun_rk3", FALSE, NULL },		/* ISB loyalty officer */
	{ 1256, "gun_e11d", FALSE, NULL },		/* Death trooper */
	{ 1257, "gun_dc17m", FALSE, NULL },		/* Purge trooper commander */
	{ 1259, "gun_stun", TRUE, NULL },		/* Jedi training droid */
	{ 1260, "gun_a280c", FALSE, NULL },		/* Ruin scavenger */
	{ 1263, "gun_rk3", FALSE, NULL },		/* Star Destroyer captain */
	{ 1273, "gun_rk3", FALSE, NULL },		/* Colonel Dyer */
	{ 1274, "gun_walker", TRUE, NULL },		/* Tempest 1 */
	{ 1276, "gun_valken38x", FALSE, NULL },		/* Grand Moff Tolruck */
	{ 1277, "gun_relbyv10", FALSE, NULL },		/* Garnac */
	{ 1279, "gun_ee4", FALSE, NULL },		/* Ziton Moj */
	{ 1282, "gun_dh17", FALSE, NULL },		/* Lom Pyke */
	{ 1283, "gun_b2", TRUE, NULL },			/* The Museum's Security Droid */
	{ 1285, "gun_rk3", FALSE, NULL },		/* Major Partagaz */
	{ 1292, "gun_k23", FALSE, NULL },		/* Cassie Cryar */
	{ 1293, "gun_k23", FALSE, NULL },		/* Ione Marcy */
	{ 1294, "gun_s5", FALSE, NULL },		/* Cato Parasitti */
	{ 1296, "gun_dt29", FALSE, NULL },		/* Shahan Alama */
	{ 1297, "gun_iqa11.rako", FALSE, NULL },	/* Rako Hardeen */
	{ 1298, "gun_ee4", FALSE, NULL },		/* Twazzi */
	{ 1299, "gun_blurrg1120", FALSE, NULL },	/* Latts Razzi */
	{ 1300, "gun_bowcaster", FALSE, NULL },		/* Embo */
	{ 1301, "gun_nt242", FALSE, NULL },		/* Aurra Sing */
	{ 1302, "gun_ll30", FALSE, NULL },		/* Cad Bane */
	{ 1312, "gun_westar35", FALSE, NULL },		/* The Undefeated */
	{ 0, NULL, FALSE, NULL }
};

/* What does this monster shoot with? Ewoks have slings and bows. */
cptr monster_gun_sound(int m_idx, int sfx_typ) {
	monster_race *r_ptr = race_inf(&m_list[m_idx]);
	int i;

	for (i = 0; monster_guns[i].gun; i++) {
		if (monster_guns[i].r_idx != m_list[m_idx].r_idx) continue;
		if (sfx_typ == SFX_BOLT_MAGIC && !monster_guns[i].magic) break;
		if (sfx_typ == SFX_BOLT_MISSILE && monster_guns[i].heavy) return(monster_guns[i].heavy);
		return(monster_guns[i].gun);
	}

	if (sfx_typ == SFX_BOLT_ARROW && my_strcasestr(r_name + r_ptr->name, "ewok")) return("ewok_bow");
	return(monster_gun_kind(m_idx, sfx_typ));
}

/* The usual sound of an attack, also for clients that have none for this gun */
cptr monster_gun_kind(int m_idx, int sfx_typ) {
	monster_race *r_ptr = race_inf(&m_list[m_idx]);

	if (sfx_typ != SFX_BOLT_MISSILE && is_droid(r_ptr)) return("gun_droid");

	switch (sfx_typ) {
	case SFX_BOLT_SHOT: return(my_strcasestr(r_name + r_ptr->name, "ewok") ? "fire_shot" : "gun_pistol");
	case SFX_BOLT_ARROW: return(my_strcasestr(r_name + r_ptr->name, "ewok") ? "fire_arrow" : "gun_rifle");
	case SFX_BOLT_BOLT: return("gun_sniper");
	/* Beasts throw spikes, everybody else has rockets */
	case SFX_BOLT_MISSILE: return((r_ptr->flags3 & RF3_ANIMAL) || r_ptr->d_char == 'H' ? "fire_missile" : "gun_rocket");
	}
	return("cast_bolt");
}

/* The echo of an enemy's shot */
void sfx_monster_echo(int m_idx, cptr gun) {
	if (strncmp(gun, "gun_", 4)) return;
	sound_near_monster_atk(m_idx, 0, gun_echo(&m_list[m_idx].wpos, "far"), NULL, SFX_TYPE_NO_OVERLAP);
}

/* An enemy launches a rocket */
cptr monster_rocket_sound(int m_idx) {
	if (m_idx <= 0) return("rocket");
	switch (m_list[m_idx].r_idx) {
	case 860: case 1196: case 1295: case 1302: /* Boba Fett, Trandoshan trophy hunter, Robonino, Cad Bane */
		return("rocket.wrist");
	case 949: case 951: case 1173: case 1217: case 1277: /* IG-88, Dengar, Imperial combat engineer, 501st Legion trooper, Garnac */
		return("rocket.missile");
	case 816: case 843: case 1172: case 1212: case 1274: /* walkers and a skiff */
		return("rocket.torpedo");
	}
	return("rocket");
}

/* An enemy breathes, or uses a flamethrower */
cptr monster_breath_sound(int m_idx, int typ) {
	monster_race *r_ptr;

	if (m_idx <= 0) return("breath");
	r_ptr = race_inf(&m_list[m_idx]);
	if (typ == GF_FIRE && !(r_ptr->flags3 & (RF3_ANIMAL | RF3_DRAGON)) && strchr("pUgGhVWsku", r_ptr->d_char)) return("flamethrower");
	return("breath");
}

/* A shot misses a player by a hair */
void sfx_passby(int Ind, int who, int typ) {
	cptr gun, set = typ == GF_SHOT ? "small" : "rifle";

	if (!Players[Ind]->sfx_defense) return;
	if (who > 0) {
		gun = monster_gun_sound(who, typ == GF_SHOT ? SFX_BOLT_SHOT : typ == GF_ARROW ? SFX_BOLT_ARROW : typ == GF_BOLT ? SFX_BOLT_BOLT :
		    typ == GF_MISSILE ? SFX_BOLT_MISSILE : SFX_BOLT_MAGIC);

		if (!strcmp(gun, "cast_bolt")) return;
		if (!strcmp(gun, "ewok_bow") || !strcmp(gun, "fire_shot") || !strcmp(gun, "fire_missile")) set = "arrow";
		else if (!strcmp(gun, "gun_rocket")) set = "rocket";
		else if (strstr(gun, "bowcaster")) set = "bowcaster";
		else if (!strcmp(gun, "gun_walker") || !strcmp(gun, "gun_f11aba")) set = "cannon";
		else if (!strcmp(gun, "gun_droideka") || !strcmp(gun, "gun_b2") || !strcmp(gun, "gun_stun")) set = "ion";
		else if (!strcmp(gun, "gun_dxr6") || !strcmp(gun, "gun_de10")) set = "disruptor";
		else if (!strncmp(gun, "gun_dlt19", 9) || !strcmp(gun, "gun_uwing") || !strcmp(gun, "gun_heavy")) set = "heavy";
		else if (!strcmp(gun, "gun_sniper") || !strcmp(gun, "gun_cycler") || !strcmp(gun, "gun_nt242") || !strcmp(gun, "gun_dlt20a") ||
		    !strcmp(gun, "gun_a280cfe") || !strcmp(gun, "gun_valken38x") || !strncmp(gun, "gun_iqa11", 9) || !strncmp(gun, "gun_relbyv10", 12))
			set = "sniper";
	} else if (typ != GF_SHOT && typ != GF_ARROW && typ != GF_BOLT && typ != GF_MISSILE) return;

	sound(Ind, sfx_name("gun_passby", set), NULL, SFX_TYPE_ATTACK, FALSE);
}

/* A player is hit by a shot or by fire */
void sfx_hurt(int Ind, int who, int typ, int dam) {
	player_type *p_ptr = Players[Ind];

	if (dam <= 0 || !p_ptr->sfx_defense) return;

	switch (typ) {
	case GF_ARROW: case GF_SHOT: case GF_BOLT: case GF_MISSILE:
		if (who > 0) {
			cptr gun = monster_gun_sound(who, typ == GF_SHOT ? SFX_BOLT_SHOT : typ == GF_ARROW ? SFX_BOLT_ARROW : typ == GF_BOLT ? SFX_BOLT_BOLT : SFX_BOLT_MISSILE);

			if (strncmp(gun, "gun_", 4)) {
				sound(Ind, p_ptr->prace == RACE_VAMPIRE ? "arrow_hit.metal" : "arrow_hit.soft", NULL, SFX_TYPE_ATTACK, FALSE);
				return;
			}
		}
		/* fall through */
	case GF_PLASMA: case GF_ELEC:
		if (p_ptr->prace == RACE_VAMPIRE) sound(Ind, "gun_hurt.droid", NULL, SFX_TYPE_ATTACK, FALSE); /* Droids */
		else sound(Ind, dam >= p_ptr->mhp / 4 ? "gun_hurt.hard" : "gun_hurt", NULL, SFX_TYPE_ATTACK, FALSE);
		return;
	case GF_FIRE:
		sound(Ind, "gun_hurt.fire", NULL, SFX_TYPE_ATTACK, FALSE);
		return;
	}
}


/* ------------------------------ Lightsabers ------------------------------ */

/* Every lightsaber has a voice: a set of samples for everything that it does. It keeps the voice
   forever, and another one of the same kind has another voice. The voices of famous ones: */
#define VOICE_AHSOKA	1
#define VOICE_KYLO	2
#define VOICE_CROSS	3	/* other crossguard lightsabers that crackle like his */
#define VOICE_MAUL	4
#define VOICE_DOUBLE	5	/* other double-bladed lightsabers */
#define VOICE_REY	6
#define VOICE_SKYWALKER	7	/* the lightsaber of Anakin, Luke and Rey, with her sounds */
/* 10 to 39: one for each of the other famous ones */
#define VOICE_FAMOUS	10
/* And these are for all others. Red blades sound darker. */
#define VOICE_LIGHT	40
#define VOICE_LIGHT_NUM	32
#define VOICE_DARK	80
#define VOICE_DARK_NUM	12

/* Voices of the famous lightsabers, by the number of the legendary item */
static int saber_famous_voice(int a_idx) {
	switch (a_idx) {
	case 286: case 287: return(VOICE_AHSOKA);
	case 150: return(VOICE_KYLO);
	case 91: return(VOICE_MAUL);
	case 147: return(VOICE_REY);
	case 82: return(VOICE_SKYWALKER);
	case 81: return(VOICE_FAMOUS + 0);	/* Asajj Ventress */
	case 84: return(VOICE_FAMOUS + 1);	/* Count Dooku */
	case 92: return(VOICE_FAMOUS + 2);	/* Mace Windu */
	case 101: return(VOICE_FAMOUS + 3);	/* Kit Fisto */
	case 102: return(VOICE_FAMOUS + 4);	/* Luke Skywalker */
	case 103: return(VOICE_FAMOUS + 5);	/* Plo Koon */
	case 104: return(VOICE_FAMOUS + 6);	/* Gungi */
	case 105: return(VOICE_FAMOUS + 7);	/* Cal Kestis */
	case 106: return(VOICE_FAMOUS + 8);	/* Ezra Bridger */
	case 131: return(VOICE_FAMOUS + 9);	/* Jmmaar */
	case 145: return(VOICE_FAMOUS + 10);	/* the Grand Inquisitor */
	case 154: return(VOICE_FAMOUS + 11);	/* Jaro Tapal */
	case 155: return(VOICE_FAMOUS + 12);	/* Obi-Wan Kenobi */
	case 156: return(VOICE_FAMOUS + 13);	/* Anakin Skywalker */
	case 157: return(VOICE_FAMOUS + 14);	/* Darth Sidious */
	case 158: return(VOICE_FAMOUS + 15);	/* Savage Opress */
	case 159: return(VOICE_FAMOUS + 16);	/* Stellan Gios */
	case 219: return(VOICE_FAMOUS + 17);	/* Pong Krell */
	case 235: return(VOICE_FAMOUS + 18);	/* Yoda */
	case 243: return(VOICE_FAMOUS + 19);	/* Qui-Gon Jinn */
	case 246: return(VOICE_FAMOUS + 20);	/* the Second Sister */
	case 248: return(VOICE_FAMOUS + 21);	/* The Darksaber */
	case 273: return(VOICE_FAMOUS + 22);	/* Baylan Skoll */
	case 279: return(VOICE_FAMOUS + 23);	/* Darth Vader */
	case 293: return(VOICE_FAMOUS + 24);	/* the Ninth Sister */
	case 296: return(VOICE_FAMOUS + 25);	/* Lord Corvax */
	case 308: return(VOICE_FAMOUS + 26);	/* the Lost Jedi */
	}
	return(0);
}

/* A new voice for a lightsaber. None of the last ones again, so that two that are found
   (or bought) one after the other never sound the same. */
#define VOICE_MEMORY	10
static int new_saber_voice(object_type *o_ptr) {
	static int last[VOICE_MEMORY] = { 0 }, n = 0;
	int voice, i, tries = 50;
	bool dark = (saber_color(o_ptr) == TERM_L_RED || saber_color(o_ptr) == TERM_L_DARK);

	do {
		/* Some crossguard and double-bladed lightsabers sound like the famous ones */
		if (o_ptr->sval == 8 && tries == 50 && magik(50)) voice = VOICE_CROSS;
		else if ((o_ptr->sval == 7 || o_ptr->sval == 14) && tries == 50 && magik(50)) voice = VOICE_DOUBLE;
		/* The first one of the others is the one of Ahsoka */
		else if (!dark) voice = (i = rand_int(VOICE_LIGHT_NUM + 1)) ? VOICE_LIGHT + i - 1 : VOICE_AHSOKA;
		else voice = VOICE_DARK + rand_int(VOICE_DARK_NUM);

		for (i = 0; i < VOICE_MEMORY; i++) if (last[i] == voice) break;
	} while (i < VOICE_MEMORY && --tries);

	last[n] = voice;
	n = (n + 1) % VOICE_MEMORY;
	return(voice);
}

/* It is decided when it is first heard or seen */
int saber_voice(object_type *o_ptr) {
	int voice = o_ptr->name1 ? saber_famous_voice(o_ptr->name1) : 0;

	if (voice) return(voice);
	if (o_ptr->xtra7 <= 0 || o_ptr->xtra7 >= SOUND_SET_NAMED) o_ptr->xtra7 = new_saber_voice(o_ptr);
	return(o_ptr->xtra7);
}

static char *voice_name(cptr what, int voice) {
	char event[30], set[10];

	strnfmt(event, sizeof(event), "saber_%s", what);
	strnfmt(set, sizeof(set), "%d", voice);
	return(sfx_name(event, set));
}

/* Name of a sound of this lightsaber: on, off, swing, hit, kill, clash, deflect, sparks, throw, return */
cptr saber_sfx(object_type *o_ptr, cptr what) {
	return(voice_name(what, saber_voice(o_ptr)));
}

/* The lightsaber that a player holds, or NULL */
object_type *wielded_saber(int Ind) {
	player_type *p_ptr = Players[Ind];

	if (p_ptr->inventory[INVEN_WIELD].tval == TV_AXE) return(&p_ptr->inventory[INVEN_WIELD]);
	if (p_ptr->inventory[INVEN_ARM].tval == TV_AXE) return(&p_ptr->inventory[INVEN_ARM]);
	return(NULL);
}

/* The voice of an enemy's lightsaber, or 0 if he has none. Famous ones have the same as their legendary item. */
int monster_saber_voice(int m_idx) {
	switch (m_list[m_idx].r_idx) {
	case 818: return(VOICE_MAUL);
	case 819: return(saber_famous_voice(84));	/* Count Dooku */
	case 831: return(saber_famous_voice(145));	/* The Grand Inquisitor */
	case 857: return(saber_famous_voice(296));	/* Darth Momin */
	case 1074: return(saber_famous_voice(92));	/* Mace Windu */
	case 1097: return(saber_famous_voice(279));	/* Darth Vader */
	case 1275: return(saber_famous_voice(293));	/* The Ninth Sister */
	case 1290: return(saber_famous_voice(157));	/* Emperor Palpatine */
	case 1166: /* General Grievous has four of them, and they are all stolen. One is from Jmmaar. */
		return(!rand_int(4) ? saber_famous_voice(131) : VOICE_LIGHT + 1 + rand_int(3));

	/* Jedi */
	case 417: case 456: case 511: case 605: case 661: case 764: case 765: case 769:
	case 1071: case 1072: case 1073: case 1100: case 1104: case 1291:
	case RI_CHAMPION_FIRST: case RI_CHAMPION_FIRST + 1: case RI_CHAMPION_FIRST + 2:
	case RI_DUEL_GUARD: case RI_DUEL_GUARD + 1: case RI_DUEL_GUARD + 2: case RI_DUEL_GUARD + 3:
	case RI_DUEL_GHOST: case RI_DUEL_GHOST + 1: case RI_DUEL_GHOST + 2: case RI_DUEL_GHOST + 3:
		return(VOICE_LIGHT + m_idx % VOICE_LIGHT_NUM);
	/* Sith, Inquisitors and those who fell */
	case 652: case 731: case 771: case 1105: case 1219: case 1221: case 1258: case 1286:
	case RI_CHAMPION_LAST - 2: case RI_CHAMPION_LAST - 1: case RI_CHAMPION_LAST:
		return(VOICE_DARK + m_idx % VOICE_DARK_NUM);
	}
	return(0);
}

/* The lightsaber of an enemy is switched on or off */
void sfx_monster_saber(int m_idx, bool on) {
	int voice = monster_saber_voice(m_idx);

	if (voice) sound_near_monster(m_idx, voice_name(on ? "on" : "off", voice), NULL, SFX_TYPE_MON_MISC);
}

/* An enemy hits or misses a player in close combat */
void sfx_monster_melee(int Ind, int m_idx, int method, int effect, bool hit) {
	monster_race *r_ptr = race_inf(&m_list[m_idx]);
	int voice = monster_saber_voice(m_idx);

	if (!Players[Ind]->sfx_monsterattack) return;

	if (voice && method == RBM_HIT) {
		sound(Ind, voice_name(hit ? "hit" : "swing", voice), NULL, SFX_TYPE_MON_ATTACK, FALSE);
		return;
	}

	if (method != RBM_HIT && method != RBM_PUNCH && method != RBM_KICK && method != RBM_BUTT) return;
	if (hit && effect == RBE_FIRE) sound_vol(Ind, "flame_punch", NULL, SFX_TYPE_MON_ATTACK, FALSE, 70);
	else if (hit) sound_vol(Ind, "bash", NULL, SFX_TYPE_MON_ATTACK, FALSE, 60);
	else sound_vol(Ind, is_droid(r_ptr) ? "bash_miss.droid" : "bash_miss", NULL, SFX_TYPE_MON_ATTACK, FALSE, 60);
}


/* ------------------------------ Things that break ------------------------------ */

/* An item breaks. Returns FALSE if it is nothing that makes a noise (paper, cloth..) */
bool sfx_break(object_type *o_ptr, struct worldpos *wpos, int y, int x) {
	cptr s;

	switch (o_ptr->tval) {
	case TV_POTION: case TV_POTION2: case TV_BOTTLE:
		s = "shatter_potion";
		break;
	case TV_FLASK:
		s = "break_water";
		break;
	case TV_AMULET: case TV_FIRESTONE:
		s = "break_glass.small";
		break;
	case TV_RUNE: case TV_SKELETON: case TV_JUNK:
		s = "break_ceramic";
		break;
	case TV_CHEST:
		s = (o_ptr->sval == 1 || o_ptr->sval == 5) ? "break_wood.medium" : "break_metal.medium";
		break;
	case TV_ARROW: case TV_BOLT: case TV_MSTAFF: case TV_BOOMERANG:
		s = "break_wood.small";
		break;
	case TV_WAND: case TV_ROD: case TV_STAFF: case TV_TRAPKIT: case TV_BOOK: case TV_LITE: case TV_TOOL:
		s = "break_sparks";
		break;
	case TV_FOOD:
		s = "item_food";
		break;
	case TV_SHOT: case TV_RING: case TV_CROWN: case TV_HELM: case TV_SHIELD: case TV_GOLEM: case TV_SPIKE: case TV_KEY:
		s = "break_metal.small";
		break;
	case TV_SWORD: case TV_BLUNT: case TV_AXE: case TV_POLEARM: case TV_BOW: case TV_DIGGING:
	case TV_HARD_ARMOR: case TV_DRAG_ARMOR:
		s = "break_metal.medium";
		break;
	default:
		return(FALSE);
	}
	sound_near_site(y, x, wpos, 0, s, NULL, SFX_TYPE_MISC, FALSE);
	return(TRUE);
}

/* A walker collapses. Returns FALSE if it is no walker. */
bool sfx_walker_die(int m_idx) {
	monster_type *m_ptr = &m_list[m_idx];

	switch (m_ptr->r_idx) {
	case 388: case 609: case 763: case 807: case 816: case 843: case 993: case 996: case 1172: case 1253: case 1274:
		sound_near_monster(m_idx, sfx_name("walker_die", sfx_material(&m_ptr->wpos, m_ptr->fy, m_ptr->fx)), "droid_die", SFX_TYPE_MON_MISC);
		return(TRUE);
	}
	return(FALSE);
}

/* Part of the scenery is gone: a tree falls over, a wall crumbles */
void sfx_dug(int Ind, int feat) {
	cptr s = "break_rock";

	switch (feat) {
	case FEAT_TREE: s = "break_tree.large"; break;
	case FEAT_DEAD_TREE: s = "break_tree.medium"; break;
	case FEAT_BUSH: s = "break_tree.small"; break;
	}
	sound(Ind, s, NULL, SFX_TYPE_COMMAND, TRUE);
}

/* A gadget scans the surroundings */
void sfx_scan(int Ind, object_type *o_ptr) {
	cptr name = k_name + k_info[o_ptr->k_idx].name;

	if (strstr(name, "Scan") || !strcmp(name, "Detection") || !strcmp(name, "Local Knowledge") || !strcmp(name, "Probing"))
		sound(Ind, "scan", NULL, SFX_TYPE_COMMAND, FALSE);
}

#endif
