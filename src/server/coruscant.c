/* File: coruscant.c
 *
 * StarNET: what one can do on the other worlds, above all on Coruscant: jobs,
 * hunts, wanted criminals, the Pit, bets, lost relics, gangs, the police,
 * speeder taxis, upgrades and flats.
 *
 * Everything is remembered in p_ptr->pdata[], see PD_* in planetgen.h.
 */

#define SERVER

#include "angband.h"
#include "planetgen.h"
#include "planet_data.h"

#define PD(X)	(p_ptr->pdata[X])

/* ----------------------------------- Tools ----------------------------------- */

/* A clean page inside of a store */
static void page(int Ind) { Send_store_special_clr(Ind, 3, 19); }
static void text(int Ind, int row, byte attr, cptr str) {
	char buf[1024], *c, *e;
	int len = 74;

	/* wrap long lines */
	strnfmt(buf, sizeof(buf), "%s", str);
	c = buf;
	while (*c && row < 20) {
		if ((int)strlen(c) <= len) { Send_store_special_str(Ind, row, 2, attr, c); return; }
		e = c + len;
		while (e > c && *e != ' ') e--;
		if (e == c) e = c + len;
		*e = 0;
		Send_store_special_str(Ind, row++, 2, attr, c);
		c = e + 1;
	}
}

static cptr mon_name(int r_idx) { return(r_name + r_info[r_idx].name); }

/* Into the pack, or onto the floor if the pack is full */
static void hand_over(int Ind, object_type *o_ptr) {
	player_type *p_ptr = Players[Ind];
	char o_name[ONAME_LEN];
	int slot;

	object_desc(Ind, o_name, o_ptr, TRUE, 3);
	msg_format(Ind, "\377UYou receive %s!", o_name);
	slot = inven_carry(Ind, o_ptr);
	if (slot == -1) {
		msg_print(Ind, "Your pack is full. It lies in front of the door now.");
		drop_near(TRUE, 0, o_ptr, -1, &p_ptr->wpos, p_ptr->py, p_ptr->px);
	} else {
		inven_item_describe(Ind, slot);
		p_ptr->window |= PW_INVEN;
	}
}

static void give_kind(int Ind, int tval, int sval, int num) {
	object_type forge;
	int k = lookup_kind(tval, sval);

	if (!k) return;
	invcopy(&forge, k);
	forge.number = num;
	apply_magic(&Players[Ind]->wpos, &forge, 100, FALSE, FALSE, FALSE, FALSE, RESF_NONE);
	forge.ident |= ID_KNOWN;
	object_aware(Ind, &forge);
	forge.level = 1;
	hand_over(Ind, &forge);
}

static void give_artifact(int Ind, int a_idx) {
	object_type forge;
	artifact_type *a_ptr = &a_info[a_idx];
	int k = lookup_kind(a_ptr->tval, a_ptr->sval);

	if (!k) return;
	invcopy(&forge, k);
	forge.name1 = a_idx;
	apply_magic(&Players[Ind]->wpos, &forge, 100, TRUE, TRUE, TRUE, FALSE, RESF_NONE);
	forge.ident |= ID_KNOWN | ID_MENTAL;
	object_aware(Ind, &forge);
	handle_art_inum(a_idx);
	hand_over(Ind, &forge);
}

/* Somebody jumps out of a side street */
static bool ambush(int Ind, int r_idx, int near, int far) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	int tries, y, x, d;

	if (!zcave || !r_idx) return(FALSE);
	for (tries = 0; tries < 2000; tries++) {
		y = p_ptr->py + rand_int(far * 2 + 1) - far;
		x = p_ptr->px + rand_int(far * 4 + 1) - far * 2;
		if (!in_bounds(y, x) || !cave_empty_bold(zcave, y, x)) continue;
		if (zcave[y][x].info & (CAVE_ICKY | CAVE_PROT)) continue;
		d = distance(y, x, p_ptr->py, p_ptr->px);
		if (d < near || d > far) continue;
		if (place_monster_aux(&p_ptr->wpos, y, x, r_idx, FALSE, TRUE, FALSE, 0) == 0) return(TRUE);
	}
	return(FALSE);
}

static bool on_coruscant(player_type *p_ptr) { return(world_at(&p_ptr->wpos) == WORLD_CORUSCANT); }

static cptr district_name(int type) {
	switch (type) {
	case WILD_COR_HOMES: return("the residential towers");
	case WILD_COR_TOWERS: return("the skyscrapers of the rich");
	case WILD_COR_INDUSTRY: return("the factories");
	case WILD_COR_SLUMS: return("the slums");
	case WILD_COR_PARK: return("the parks and plazas");
	case WILD_COR_PADS: return("the landing fields");
	case WILD_COR_NIGHT: return("the entertainment quarters");
	}
	return("the city");
}

/* ----------------------------------- Gangs ----------------------------------- */

static cptr gang_names[4] = {"nobody", "the Pyke Syndicate", "Black Sun", "Crimson Dawn"};

#define GANG_FEE	100000	/* to leave a gang, and to join one after you have killed your own people */
static int gang_of(int r_idx) {
	cptr name;

	if (r_idx < RI_PLANET_FIRST || r_idx > RI_PLANET_LAST) return(0);
	/* Their names say it */
	name = r_name + r_info[r_idx].name;
	if (prefix(name, "Pyke ")) return(1);
	if (prefix(name, "Black Sun ")) return(2);
	if (prefix(name, "Crimson Dawn ")) return(3);
	return(0);
}
static int gang_store(int st) {
	switch (st) {
	case STORE_HUTT_MARKET: case STORE_SLICER: case STORE_PAWN: return(1);
	case STORE_COMPONENTS: case STORE_GUN_BOUTIQUE: case STORE_BLACK_SUN: return(2);
	case STORE_OUTLANDER: case STORE_SABACC: case STORE_RARE_GEAR: return(3);
	}
	return(0);
}

/* Monsters of your own gang leave you alone */
bool gang_peace(player_type *p_ptr, int r_idx) {
	return(PD(PD_GANG) && gang_of(r_idx) == PD(PD_GANG));
}

/* Percentage of the usual price */
int gang_price(player_type *p_ptr, int st) {
	int g = gang_store(st);

	if (!g || !PD(PD_GANG)) return(100);
	return(g == PD(PD_GANG) ? 80 : 125);
}

/* ----------------------------------- Police ----------------------------------- */

static const int heat_steps[5] = {12, 35, 75, 130, 210};

int wanted_level(player_type *p_ptr) {
	int i;

	for (i = 0; i < 5; i++) if (PD(PD_HEAT) < heat_steps[i]) return(i);
	return(5);
}
static void add_heat(int Ind, int heat) {
	player_type *p_ptr = Players[Ind];
	int old = wanted_level(p_ptr);

	PD(PD_HEAT) += heat;
	if (PD(PD_HEAT) < 0) PD(PD_HEAT) = 0;
	if (PD(PD_HEAT) > 260) PD(PD_HEAT) = 260;
	if (wanted_level(p_ptr) > old) msg_format(Ind, "\377rYour wanted level on Coruscant rises to %d of 5.", wanted_level(p_ptr));
	else if (wanted_level(p_ptr) < old) msg_format(Ind, "\377GYour wanted level on Coruscant sinks to %d of 5.", wanted_level(p_ptr));
}
/* The same for crimes that npc.c sees */
void planet_heat(int Ind, int heat) { add_heat(Ind, heat); }
/* The police forgets, slowly */
static void cool_down(int Ind) {
	player_type *p_ptr = Players[Ind];
	int n;

	/* Not as long as they hunt you for a murder, see npc_murderer() */
	if (!PD(PD_HEAT) || (PD(PD_MURDER) & (1 << WORLD_CORUSCANT))) { PD(PD_HEAT_TURN) = turn; return; }
	if (turn < PD(PD_HEAT_TURN)) PD(PD_HEAT_TURN) = turn;
	n = (turn - PD(PD_HEAT_TURN)) / (cfg.fps * 45);
	if (n > 0) {
		PD(PD_HEAT_TURN) = turn;
		add_heat(Ind, -n);
	}
}

/* ------------------------------------ Jobs ------------------------------------ */

#define ST_END	0
#define ST_SPOT	1	/* find a place in the city: x, y */
#define ST_DUN	2	/* find a place in a dungeon: type, level */
#define ST_KILL	3	/* kill some of them: monster, number */
#define ST_BOSS	4	/* kill somebody special */

typedef struct cor_stage cor_stage;
struct cor_stage {
	byte type;
	s16b a, b;
	s16b guard;		/* who is waiting there */
	cptr todo;		/* what to do */
	cptr done;		/* what happens then */
};
typedef struct cor_job cor_job;
struct cor_job {
	byte giver, gang;
	cptr title, offer, thanks;
	s32b reward;
	s16b tval, sval, art;	/* what else you get */
	cor_stage st[3];
};

static cor_job jobs[] = {
	{STORE_CUSTOMS, 0, "A crate without papers",
	"The customs officer looks left and right. \"A crate stands on a landing field in the east. It has no papers, and it must not get any. Bring it to a friend of mine in the slums.\"",
	"\"I have never seen you before.\" He smiles and gives you an envelope.", 120000, 0, 0, 0,
	{{ST_SPOT, 23, 11, RI_P_CORUSCANT_GUARD_TROOPER, "Find the crate on the landing fields at (23,11).", "You find the crate and put it on your shoulder. It ticks."},
	 {ST_SPOT, 8, 6, RI_P_PYKE_ENFORCER, "Bring the crate to the slums at (8,6).", "A man with a hood takes the crate, nods, and is gone."}}},
	{STORE_DEX, 0, "The missing waitress",
	"Dexter Jettster puts down his spatula. \"FLO is gone! My waitress droid! Some thugs have been hanging around here. Ask them, will ya? With your fists.\"",
	"\"FLO! Get back to table four!\" Dex hugs you with all four arms. \"You eat for free today, old buddy!\"", 110000, TV_FOOD, SV_P_DEXSPECIAL, 0,
	{{ST_KILL, RI_P_STREET_THUG, 6, 0, "Beat up 6 street thugs until one of them talks.", "\"All right, all right! The swoop gang has her! In the entertainment quarters!\""},
	 {ST_SPOT, 8, 12, RI_P_SWOOP_GANG_RIDER, "Free FLO at (8,12).", "FLO is tied to a pipe. \"Took you long enough, hon.\""}}},
	{STORE_PAWN, 0, "The old lady's ring",
	"\"An old lady sold me her ring last week, and I sold it to a collector. Now she wants it back, and she cries so loud that nobody buys anything. He won't give it back. You understand?\"",
	"He gives the ring to the old lady. She kisses you on both cheeks.", 115000, 0, 0, 0,
	{{ST_SPOT, 17, 18, RI_P_POLICE_DROID, "Break into the collector's flat at (17,18).", "The ring lies on a velvet cushion. An alarm starts to scream."}}},
	{STORE_DROID_PARTS, 0, "Motivators",
	"\"There are crates full of motivators in the old droid factories, just lying there! Well, next to a few droids that shoot at people. Bring me one crate.\"",
	"\"Beautiful! Not one of them has a bad motivator!\"", 125000, TV_JUNK, SV_P_CORTOSISPLATE, 0,
	{{ST_DUN, DI_WORKS, 93, RI_P_ROGUE_WELDING_DROID, "Find the crate on level 93 of the Works Factories.", "You find a crate of motivators under a layer of dust."}}},
	{STORE_OUTLANDER, 0, "The singer's debt",
	"The bartender leans over. \"Our singer owes money to Crimson Dawn. They took her earpiece, and she cannot sing without it. Get it back, and be quick, she is on in an hour.\"",
	"The singer smiles at you from the stage. The next song is for you.", 130000, 0, 0, 0,
	{{ST_SPOT, 5, 16, RI_P_CRIMSON_DAWN_ENFORCER, "Get the earpiece from Crimson Dawn at (5,16).", "The earpiece is in the pocket of a man who does not need his pockets any more."}}},
	{STORE_79S, 0, "One more clone",
	"An old clone sits at the bar and looks into his glass. \"My brother is in the Detention Center. He asked too many questions about an order. There used to be millions of us. Get him out.\"",
	"Two old men with the same face hug each other. The whole bar sings.", 190000, TV_BOW, SV_P_Z6, 0,
	{{ST_DUN, DI_DETENTION, 104, RI_P_DETENTION_GUARD, "Free the old clone on level 104 of the Central Detention Center.", "You open the cell. \"Good soldiers follow orders,\" he says. \"I was never a good soldier.\""}}},
	{STORE_TAILOR, 0, "A small button",
	"\"A senator gets his new robe today. This button is a microphone. Sew it on. Then get the recording from the receiver, but be careful, the ISB listens too.\"",
	"\"Oh, that is worth more than the robe,\" says the tailor. You do not ask whom he works for.", 160000, 0, 0, 0,
	{{ST_SPOT, 18, 27, RI_P_ISB_AGENT, "Put the button on the robe at (18,27).", "One stitch, two stitches. Nobody has seen you. Almost nobody."},
	 {ST_SPOT, 23, 26, RI_P_ISB_LOYALTY_OFFICER, "Get the recording from the receiver at (23,26).", "The recording is hidden in a flower pot."}}},
	{STORE_BANK, 0, "The money transport",
	"\"The InterGalactic Banking Clan does not like to lose money. A swoop gang has stopped one of our transports. Please explain to them why this was a mistake. Then bring the money back.\"",
	"The banker counts everything twice. \"Three credits are missing. We will send you a bill.\"", 200000, 0, 0, 0,
	{{ST_KILL, RI_P_SWOOP_GANG_RIDER, 5, 0, "Explain it to 5 swoop gang riders.", "One of them tells you where the money is."},
	 {ST_SPOT, 2, 21, RI_P_SWOOP_GANG_RIDER, "Bring back the money from (2,21).", "The boxes are still closed. Mostly."}}},
	{STORE_GUN_BOUTIQUE, 0, "The prototype",
	"The dealer whispers. \"The Academy is testing a new force pike. I have a customer who would pay anything for it. I would not pay anything, but a lot.\"",
	"He strokes the pike like a pet. \"I had a copy made for you.\"", 210000, TV_POLEARM, SV_P_GUARDPIKE, 0,
	{{ST_DUN, DI_ACADEMY, 106, RI_P_COMBAT_INSTRUCTOR, "Steal the prototype from level 106 of the Imperial Academy.", "The prototype is in a glass case. It was in a glass case."}}},
	{STORE_SLICER, 0, "The list of names",
	"\"The ISB has a list with ten thousand names. People who talked too loud. I can delete it, but somebody has to plug this into their computer. Somebody who is not me.\"",
	"\"Ten thousand people will sleep better tonight. They will never know why.\"", 230000, TV_GLOVES, SV_P_SLICERGLOVES, 0,
	{{ST_DUN, DI_ISB, 108, RI_P_ISB_LOYALTY_OFFICER, "Plug in the data spike on level 108 of the ISB Headquarters.", "The screen goes black, then it shows a laughing Hutt."}}},
	{STORE_MUSEUM, 0, "The stolen mask",
	"\"Thieves! In my museum! They took a mask that is four thousand years old! Find them in the museum, they always come back for more. One of them will know where the mask is.\"",
	"The curator puts the mask back and dries a tear. \"Culture is saved.\"", 180000, TV_HELM, SV_P_TGMASK, 0,
	{{ST_KILL, RI_P_ART_THIEF, 3, 0, "Catch 3 art thieves in the Galactic Museum.", "\"It is in a flat in the residential towers, at (25,19)! Please don't hurt me!\""},
	 {ST_SPOT, 25, 19, RI_P_ART_THIEF, "Get the mask from the flat at (25,19).", "The mask hangs on a wall between two holos of cats."}}},
	{STORE_RELICS, 0, "The child",
	"The old woman takes your hand. \"There is a child in the slums who can move things without touching them. The Inquisitors know it already. Please hurry.\"",
	"\"The child is safe. A new hope, maybe.\" She gives you something that she has kept for a long time.", 250000, TV_JUNK, SV_P_KYBERHEART, 0,
	{{ST_SPOT, 15, 3, RI_P_ELECTROSTAFF_PURGE_TROOPER, "Find the child in the slums at (15,3).", "A small girl looks out from behind a crate. The crate floats."},
	 {ST_SPOT, 23, 12, RI_P_INQUISITOR_OF_THE_RED_BLADE, "Bring the child to a ship at (23,12).", "The ship lifts off. She waves at you through the window."}}},

	/* The Pykes */
	{STORE_PYKE, 1, "Red rings", "\"Crimson Dawn sells our spice in our streets. Take their red rings, and the fingers that they are on.\"",
	"\"The streets are quieter now.\"", 120000, 0, 0, 0,
	{{ST_KILL, RI_P_CRIMSON_DAWN_ENFORCER, 8, 0, "Kill 8 Crimson Dawn enforcers.", "That was the last one."}}},
	{STORE_PYKE, 1, "The spice kitchen", "\"Black Sun has a spice kitchen between the factories. Put this into the pot. Do not smell it.\"",
	"\"Their customers will come back to us. The ones who still can.\"", 180000, 0, 0, 0,
	{{ST_SPOT, 26, 8, RI_P_BLACK_SUN_SOLDIER, "Spoil the spice in the kitchen at (26,8).", "The pot turns green, then blue. Then you run."}}},
	{STORE_PYKE, 1, "A new boss", "The Pyke speaks very low. \"Lom Pyke has become old and greedy. Some of us want a new boss. He is down there, in the depths of Level 1313. You were never here.\"",
	"\"The Syndicate has a new head. It will not forget what you did. It will also never talk about it.\"", 300000, 0, 0, ART_PLANET_PYKE,
	{{ST_BOSS, RI_P_LOM_PYKE, 1, 0, "Kill Lom Pyke in the Level 1313 Depths.", "Lom Pyke is dead. Long live Pyke."}}},
	/* Black Sun */
	{STORE_BLACK_SUN_DEN, 2, "Long faces", "\"The Pykes have become careless. Make them careful again. Eight dead ones should be enough.\"",
	"\"Eight. I like people who can count.\"", 120000, 0, 0, 0,
	{{ST_KILL, RI_P_PYKE_ENFORCER, 8, 0, "Kill 8 Pyke enforcers.", "That was the last one."}}},
	{STORE_BLACK_SUN_DEN, 2, "The ledger", "\"A banker writes down who pays whom. We are in his book. Bring us the book.\"",
	"He tears out one page and burns the rest. \"Now we know everybody's secrets.\"", 180000, 0, 0, 0,
	{{ST_SPOT, 15, 11, RI_P_ISB_AGENT, "Steal the ledger from the tower at (15,11).", "The ledger is made of real paper. How old-fashioned."}}},
	{STORE_BLACK_SUN_DEN, 2, "The hat", "\"Somebody has hired Embo to kill our leaders. We cannot hire him, he is already paid. So he has to go. Beware of the hat.\"",
	"\"You are family now. Nobody leaves the family.\"", 300000, 0, 0, ART_PLANET_BLACK_SUN_DEN,
	{{ST_BOSS, RI_P_EMBO, 1, 0, "Kill Embo. The Bounty Office knows where he was seen.", "The hat rolls down the street and falls over."}}},
	/* Crimson Dawn */
	{STORE_DAWN, 3, "Black suns go down", "\"Black Sun thinks that this district belongs to them. Eight of them will not think that tomorrow.\"",
	"She draws a red ring on your sleeve.", 120000, 0, 0, 0,
	{{ST_KILL, RI_P_BLACK_SUN_SOLDIER, 8, 0, "Kill 8 Black Sun soldiers.", "That was the last one."}}},
	{STORE_DAWN, 3, "A private collection", "\"In the museum stands a statue from Dathomir. Our boss wants to have it. He was born there. Do not ask who he is.\"",
	"\"He says thank you. He does not say that often.\"", 200000, 0, 0, 0,
	{{ST_DUN, DI_MUSEUM, 101, RI_P_LIVING_STATUE_DROID, "Steal the Dathomir statue from level 101 of the Galactic Museum.", "The statue is ugly and heavy. Now it is yours, for a moment."}}},
	{STORE_DAWN, 3, "He knows too much", "\"Major Partagaz of the ISB has found out who leads Crimson Dawn. That name must not leave his office. He must not leave it either.\"",
	"A hologram appears: red skin, black tattoos, horns. \"You have done well,\" says Maul. \"Take this. I have another one.\"", 300000, 0, 0, ART_PLANET_DAWN,
	{{ST_BOSS, RI_P_MAJOR_PARTAGAZ, 1, 0, "Kill Major Partagaz in the ISB Headquarters.", "The file burns. The name is safe."}}},
	{0}
};
#define NUM_JOBS ((int)(sizeof(jobs) / sizeof(jobs[0])) - 1)

static bool job_done(player_type *p_ptr, int j) { return((PD(PD_JOBS_DONE) & (1 << j)) != 0); }

/* The next job of a store, or -1 */
static int job_offer(player_type *p_ptr, int st) {
	int j;

	for (j = 0; j < NUM_JOBS; j++) if (jobs[j].giver == st && !job_done(p_ptr, j)) return(j);
	return(-1);
}
static void job_state(int Ind, int row) {
	player_type *p_ptr = Players[Ind];
	int j = PD(PD_JOB) - 1;
	cor_stage *st;

	if (j < 0) { text(Ind, row, TERM_SLATE, "You have no job at the moment."); return; }
	st = &jobs[j].st[PD(PD_JOB_STAGE)];
	text(Ind, row, TERM_L_BLUE, format("Your job: %s", jobs[j].title));
	if (PD(PD_JOB_STAGE) > 2 || st->type == ST_END) text(Ind, row + 1, TERM_L_GREEN, "Done! Go back and get your reward.");
	else text(Ind, row + 1, TERM_WHITE, st->type == ST_KILL ? format("%s (%d left)", st->todo, PD(PD_JOB_COUNT)) : st->todo);
}
static void job_start_stage(int Ind) {
	player_type *p_ptr = Players[Ind];
	cor_job *j_ptr = &jobs[PD(PD_JOB) - 1];
	cor_stage *st;

	if (PD(PD_JOB_STAGE) > 2 || j_ptr->st[PD(PD_JOB_STAGE)].type == ST_END) {
		PD(PD_JOB_STAGE) = 3;
		msg_format(Ind, "\377GYour job is done. Go back and get your reward for \"%s\".", j_ptr->title);
		return;
	}
	st = &j_ptr->st[PD(PD_JOB_STAGE)];
	if (st->type == ST_KILL) PD(PD_JOB_COUNT) = st->b;
	if (st->type == ST_BOSS && p_ptr->r_killed[st->a] == 1) {
		PD(PD_JOB_STAGE)++;
		job_start_stage(Ind);
		return;
	}
	msg_format(Ind, "\377B%s", st->todo);
}

static void job_talk(int Ind, int st) {
	player_type *p_ptr = Players[Ind];
	int j = PD(PD_JOB) - 1, o;

	page(Ind);
	/* Payday */
	if (j >= 0 && jobs[j].giver == st && PD(PD_JOB_STAGE) >= 3) {
		text(Ind, 5, TERM_WHITE, jobs[j].thanks);
		text(Ind, 9, TERM_L_GREEN, format("You get %d credits.", jobs[j].reward));
		gain_au(Ind, jobs[j].reward, FALSE, FALSE);
		PD(PD_JOBS_DONE) |= 1 << j;
		PD(PD_JOB) = PD(PD_JOB_STAGE) = PD(PD_JOB_COUNT) = 0;
		if (jobs[j].tval) give_kind(Ind, jobs[j].tval, jobs[j].sval, 1);
		if (jobs[j].art) give_artifact(Ind, jobs[j].art);
		Send_gold(Ind, p_ptr->au, p_ptr->balance);
		s_printf("CORJOB: %s finished %d.\n", p_ptr->name, j);
		for (o = 0; o < 12; o++) if (!job_done(p_ptr, o)) break;
		if (o == 12 && j < 12) msg_print(Ind, "\377UThe whole city talks about you. There is no job left that you have not done.");
		return;
	}
	if (j >= 0) {
		if (jobs[j].giver == st) {
			job_state(Ind, 5);
			Send_request_cfr(Ind, RID_JOB_QUIT, "Do you want to give this job up?", 0);
			return;
		}
		text(Ind, 5, TERM_WHITE, "\"Finish your other job first. Then we can talk.\"");
		job_state(Ind, 8);
		return;
	}
	o = job_offer(p_ptr, st);
	if (o < 0) { text(Ind, 5, TERM_WHITE, "\"I have nothing for you. You have done enough for me already.\""); return; }
	if (jobs[o].gang && jobs[o].gang != PD(PD_GANG)) { text(Ind, 5, TERM_WHITE, "\"We only give work to our own people.\""); return; }
	text(Ind, 4, TERM_YELLOW, jobs[o].title);
	text(Ind, 6, TERM_WHITE, jobs[o].offer);
	text(Ind, 13, TERM_L_GREEN, format("Reward: %d credits%s", jobs[o].reward, jobs[o].art ? ", and something very special." : jobs[o].tval ? ", and something useful." : "."));
	PD(PD_JOB_OFFER) = o + 1;
	Send_request_cfr(Ind, RID_JOB_ACCEPT, "Do you take the job?", 1);
}

/* Is the current stage of the job at this place? */
static cor_stage *job_here(player_type *p_ptr) {
	cor_stage *st;

	if (!PD(PD_JOB) || PD(PD_JOB_STAGE) > 2) return(NULL);
	st = &jobs[PD(PD_JOB) - 1].st[PD(PD_JOB_STAGE)];
	if (st->type == ST_SPOT && on_coruscant(p_ptr) && !p_ptr->wpos.wz && world_lx(&p_ptr->wpos) == st->a && world_ly(&p_ptr->wpos) == st->b) return(st);
	if (st->type == ST_DUN && p_ptr->wpos.wz && getdungeon(&p_ptr->wpos)->type == st->a && getlevel(&p_ptr->wpos) == st->b) return(st);
	return(NULL);
}

/* ---------------------------------- Relics ---------------------------------- */

typedef struct cor_relic cor_relic;
struct cor_relic {
	byte type;		/* ST_SPOT or ST_DUN */
	s16b a, b;
	cptr name, hint;
};
static cor_relic relics[8] = {
	{ST_SPOT, 11, 27, "a youngling's training remote", "Children play in the residential towers in the far north, around (11,27). One of them has a very old toy."},
	{ST_SPOT, 23, 21, "a string of Padawan beads", "In the big park next to the Senate, around (23,21), an old gardener found something and buried it again."},
	{ST_SPOT, 2, 2, "the bent hilt of a lightsaber", "A junk dealer in the south-western corner of the slums, around (2,2), sells a \"broken torch\"."},
	{ST_SPOT, 28, 2, "a healer's crystal", "The workers in the south-eastern factories, around (28,2), say that one machine there never makes anybody sick."},
	{ST_DUN, DI_WORKS, 94, "a half-melted holobook", "A droid in the old factories, on level 94, still files books."},
	{ST_DUN, DI_MUSEUM, 100, "a cracked holocron", "The Empire put one thing into the museum, on level 100, and wrote \"paperweight\" on the label."},
	{ST_DUN, DI_JEDI_TEMPLE, 111, "the seal of the Jedi Council", "Something in the ruins of the Temple, on level 111, was too hot to steal. It has cooled down by now."},
	{ST_DUN, DI_UNDERCITY, 118, "the lantern of a Temple Guard", "Deep in the Undercity, on level 118, there is a yellow light that never goes out."},
};
static int relic_count(player_type *p_ptr) {
	int i, n = 0;

	for (i = 0; i < 8; i++) if (PD(PD_RELICS) & (1 << i)) n++;
	return(n);
}
static int relic_here(player_type *p_ptr) {
	int i;

	for (i = 0; i < 8; i++) {
		if (PD(PD_RELICS) & (1 << i)) continue;
		if (relics[i].type == ST_SPOT && on_coruscant(p_ptr) && !p_ptr->wpos.wz && world_lx(&p_ptr->wpos) == relics[i].a && world_ly(&p_ptr->wpos) == relics[i].b) return(i);
		if (relics[i].type == ST_DUN && p_ptr->wpos.wz && getdungeon(&p_ptr->wpos)->type == relics[i].a && getlevel(&p_ptr->wpos) == relics[i].b) return(i);
	}
	return(-1);
}

/* ---------------------------------- Criminals ---------------------------------- */

/* Where does a criminal hide? Somewhere in his kind of district. */
static void hideout(int c, int *lx, int *ly) {
	u32b s = seed_town + c * 7717;
	int i, x, y;

	for (i = 0; i < 5000; i++) {
		s = s * 1103515245U + 12345U;
		x = (s >> 16) % PLANET_SIZE;
		s = s * 1103515245U + 12345U;
		y = (s >> 16) % PLANET_SIZE;
		if (wild_info[world_y0(WORLD_CORUSCANT) + y][world_x0(WORLD_CORUSCANT) + x].type != planet_criminals[c].area) continue;
		if (wild_info[world_y0(WORLD_CORUSCANT) + y][world_x0(WORLD_CORUSCANT) + x].flags & (WILD_F_UP | WILD_F_DOWN)) continue;
		break;
	}
	*lx = x; *ly = y;
}

/* ------------------------------------ Hunts ------------------------------------ */

static const s16b hunt_endor[] = {RI_P_FOREST_STORMTROOPER, 10, RI_P_SPEEDER_BIKE_SCOUT, 4, RI_P_FOREST_AT_ST, 3, RI_P_CONDOR_DRAGON, 3, RI_P_BOAR_WOLF, 8, RI_P_DULOK_RAIDER, 10, RI_P_FOREST_PROBE_DROID, 4, RI_P_YUZZUM_RAIDER, 4, 0};
static const s16b hunt_kash[] = {RI_P_OCCUPATION_TROOPER, 12, RI_P_TRANDOSHAN_SLAVER, 4, RI_P_FOREST_FLAME_TROOPER, 4, RI_P_TRANDOSHAN_GUILD_HUNTER, 10, RI_P_KX_SECURITY_DROID, 3, RI_P_ELECTROSTAFF_PURGE_TROOPER, 3, 0};
static const s16b hunt_trophy[] = {RI_P_WYYYSCHOKK, 5, RI_P_ALBINO_WYYYSCHOKK, 3, RI_P_JOTAZ, 4, RI_P_KATARN, 8, RI_P_SHYYYO_BIRD, 2, RI_P_SLYYYG, 4, RI_P_MYLAYA, 4, RI_P_SAAVA_PLANT, 4, 0};
static const s16b hunt_cor[] = {RI_P_STREET_THUG, 12, RI_P_DEATH_STICK_DEALER, 4, RI_P_ZYGERRIAN_SLAVER, 4, RI_P_SWOOP_GANG_RIDER, 5, RI_P_DURACRETE_SLUG, 4, RI_P_UNDERCITY_PICKPOCKET, 4, RI_P_TRANDOSHAN_BOUNCER, 4, 0};
static const s16b hunt_must[] = {RI_P_LAVA_FLEA, 8, RI_P_LAVA_EEL, 3, RI_P_XANDANK, 8, RI_P_KLEGGER_MINING_DROID, 4, RI_P_MUSTAFARIAN_LAVA_RIDER, 4, RI_P_DARKGHAST, 3, 0};

static const s16b *hunt_list(int st, int *slot) {
	switch (st) {
	case STORE_HUNT_BOARD: *slot = 0; return(hunt_endor);
	case STORE_WAR_ROOM: *slot = 1; return(hunt_kash);
	case STORE_TROPHY: *slot = 2; return(hunt_trophy);
	case STORE_ORE_EXCHANGE: *slot = 3; return(hunt_must);
	case STORE_BOUNTY: *slot = 4; return(hunt_cor);
	}
	return(NULL);
}
/* PD_HUNT + slot * 3: monster, left, number of finished hunts */
static void hunt_talk(int Ind, int st) {
	player_type *p_ptr = Players[Ind];
	int slot = 0, n, k;
	const s16b *l = hunt_list(st, &slot);
	s32b *h, reward;

	if (!l) return;
	h = &PD(PD_HUNT + slot * 3);
	page(Ind);

	if (h[0] && h[1] <= 0) {
		reward = r_info[h[0]].level * (r_info[h[0]].level - 60) * (12 + MIN(h[2], 20));
		h[2]++;
		text(Ind, 5, TERM_WHITE, "\"Good work. Here is your money.\"");
		text(Ind, 7, TERM_L_GREEN, format("You get %d credits. That was hunt number %d for this place.", reward, h[2]));
		gain_au(Ind, reward, FALSE, FALSE);
		Send_gold(Ind, p_ptr->au, p_ptr->balance);
		h[0] = 0;
		if (h[2] % 5 == 0) {
			object_type forge;
			char o_name[ONAME_LEN];
			int old = gen_world;

			gen_world = world_at(&p_ptr->wpos);
			create_reward(Ind, &forge, 95, 100, TRUE, TRUE, make_resf(p_ptr) | RESF_NOHIDSM, 3000);
			gen_world = old;
			object_aware(Ind, &forge);
			forge.ident |= ID_KNOWN;
			object_desc(Ind, o_name, &forge, TRUE, 3);
			text(Ind, 9, TERM_L_BLUE, "For every fifth hunt there is something extra:");
			text(Ind, 10, TERM_WHITE, o_name);
			hand_over(Ind, &forge);
		}
		return;
	}
	if (h[0]) {
		text(Ind, 5, TERM_WHITE, format("Your hunt: %s. %d left.", mon_name(h[0]), h[1]));
		return;
	}
	for (n = 0; l[n]; n += 2);
	k = rand_int(n / 2) * 2;
	h[0] = l[k];
	h[1] = l[k + 1];
	text(Ind, 5, TERM_WHITE, format("Wanted: %d of these: %s.", h[1], mon_name(h[0])));
	text(Ind, 7, TERM_SLATE, "Come back when they are dead. For every fifth hunt there is something extra.");
}

/* ----------------------------------- The Pit ----------------------------------- */

static void pit_talk(int Ind) {
	player_type *p_ptr = Players[Ind];
	int r = PD(PD_PIT);

	page(Ind);
	if (r < NUM_PIT) {
		text(Ind, 4, TERM_WHITE, "\"Ten fights, ten winners, and one prize. The cage is right behind you. Going in is free. Coming out is up to you.\"");
		text(Ind, 8, TERM_L_BLUE, format("Your next fight is number %d: %s.", r + 1, mon_name(RI_PIT_FIRST + r)));
		text(Ind, 9, TERM_L_GREEN, format("Prize money: %d credits.", (r + 1) * 25000));
	} else if (!PD(PD_PIT_PRIZE)) {
		PD(PD_PIT_PRIZE) = 1;
		text(Ind, 5, TERM_YELLOW, "The whole Pit shouts your name.");
		give_artifact(Ind, ART_PLANET_PIT);
	} else text(Ind, 5, TERM_WHITE, "\"Champion! Nobody wants to fight you any more. But you can still bet on the others.\"");
}

/* Bets on a fight between two others */
static void pit_bet(int Ind, int gold) {
	player_type *p_ptr = Players[Ind];
	int a, b, la, lb;

	page(Ind);
	if (gold < 100) { text(Ind, 5, TERM_WHITE, "\"A hundred credits is the minimum.\""); return; }
	if (gold > 250000) gold = 250000;
	if (gold > p_ptr->au) { text(Ind, 5, TERM_WHITE, "\"Show me the money first.\""); return; }
	a = rand_int(NUM_PIT); do b = rand_int(NUM_PIT); while (a == b);
	la = r_info[RI_PIT_FIRST + a].level - 80; lb = r_info[RI_PIT_FIRST + b].level - 80;
	PD(PD_BET) = gold;
	PD(PD_BET_FIGHT) = a * 100 + b;
	text(Ind, 4, TERM_YELLOW, format("Your bet: %d credits.", gold));
	text(Ind, 6, TERM_WHITE, format("1) %s  (pays x%d.%d)", mon_name(RI_PIT_FIRST + a), (95 * (la + lb) / la) / 100, (95 * (la + lb) / la) / 10 % 10));
	text(Ind, 7, TERM_WHITE, format("2) %s  (pays x%d.%d)", mon_name(RI_PIT_FIRST + b), (95 * (la + lb) / lb) / 100, (95 * (la + lb) / lb) / 10 % 10));
	Send_request_num(Ind, RID_BET, "Who wins? (1 or 2, 0 to keep your money): ", 1, 0, 2);
}
static void pit_fight(int Ind, int num) {
	static cptr moves[8] = {"lands a heavy blow", "slips on something wet and gets up again", "throws sand", "is slammed against the cage", "goes for the legs", "roars, and the crowd roars back", "bleeds, and does not care", "takes a step back"};
	player_type *p_ptr = Players[Ind];
	int gold = PD(PD_BET), a = PD(PD_BET_FIGHT) / 100, b = PD(PD_BET_FIGHT) % 100, la, lb, i, w, pay;

	PD(PD_BET) = 0;
	if (!gold || num < 1 || num > 2 || gold > p_ptr->au || p_ptr->store_num != STORE_PIT) return;
	la = r_info[RI_PIT_FIRST + a].level - 80; lb = r_info[RI_PIT_FIRST + b].level - 80;
	page(Ind);
	text(Ind, 4, TERM_YELLOW, format("%s against %s!", mon_name(RI_PIT_FIRST + a), mon_name(RI_PIT_FIRST + b)));
	for (i = 0; i < 5; i++) text(Ind, 6 + i, TERM_SLATE, format("%s %s.", mon_name(RI_PIT_FIRST + (rand_int(2) ? a : b)), moves[rand_int(8)]));
	w = rand_int(la + lb) < la ? 1 : 2;
	text(Ind, 12, TERM_WHITE, format("The winner is: %s!", mon_name(RI_PIT_FIRST + (w == 1 ? a : b))));
	p_ptr->au -= gold;
	if (w == num) {
		pay = (int)((double)gold * 0.95 * (la + lb) / (w == 1 ? la : lb));
		text(Ind, 14, TERM_L_GREEN, format("You win %d credits.", pay));
		gain_au(Ind, pay, FALSE, FALSE);
	} else text(Ind, 14, TERM_L_RED, format("You lose %d credits.", gold));
	p_ptr->redraw |= PR_GOLD;
	Send_gold(Ind, p_ptr->au, p_ptr->balance);
}

/* Before arriving in the Pit: every fighter has a cage of his own */
int pit_floor(player_type *p_ptr) {
	return(MIN(PD(PD_PIT) + 1, NUM_PIT));
}

/* -------------------------------- Things in stores -------------------------------- */

static const byte taxi_towns[9] = {TOWN_SPACEPORT, TOWN_COCO, TOWN_USCRU, TOWN_SENATE, TOWN_FINANCIAL, TOWN_THE_WORKS, TOWN_1313, TOWN_MONUMENT, TOWN_JEDI};
#define TAXI_FARE	2000

static void taxi_talk(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i;

	page(Ind);
	text(Ind, 4, TERM_YELLOW, format("\"Where to? Every ride is %d credits. I only fly where you have been before.\"", TAXI_FARE));
	for (i = 0; i < 9; i++)
		text(Ind, 6 + i, (PD(PD_TAXI) & (1 << i)) ? TERM_L_BLUE : TERM_L_DARK, format("%d) %s", i + 1, (PD(PD_TAXI) & (1 << i)) ? town_profile[taxi_towns[i]].name : "(never been there)"));
	Send_request_num(Ind, RID_TAXI, "Where to? (0 to stay here): ", 0, 0, 9);
}
static void taxi_ride(int Ind, int num) {
	player_type *p_ptr = Players[Ind];
	int i;

	if (num < 1 || num > 9 || p_ptr->store_num != STORE_TAXI || p_ptr->ghost) return;
	num--;
	if (!(PD(PD_TAXI) & (1 << num))) { msg_print(Ind, "\"Never been there? Then I can't bring you there. Union rules.\""); return; }
	if (p_ptr->au < TAXI_FARE) { msg_print(Ind, "\"No credits, no ride.\""); return; }
	for (i = 0; i < numtowns; i++) if (town[i].type == taxi_towns[num]) break;
	if (i == numtowns || (town[i].x == p_ptr->wpos.wx && town[i].y == p_ptr->wpos.wy)) { msg_print(Ind, "\"We are already there. That was easy.\""); return; }
	p_ptr->au -= TAXI_FARE;
	p_ptr->redraw |= PR_GOLD;
	p_ptr->recall_pos.wx = town[i].x;
	p_ptr->recall_pos.wy = town[i].y;
	p_ptr->recall_pos.wz = 0;
	p_ptr->new_level_method = LEVEL_TO_PORT;
	store_kick(Ind, FALSE);
	p_ptr->word_recall = 0;
	recall_player(Ind, "The taxi dives off the landing and falls between the skyscrapers. Then it finds its lane.");
}

/* Metal for better gear: weapons and guns get more damage, armor more protection */
static int find_junk(player_type *p_ptr, int sval) {
	int i;

	for (i = 0; i < INVEN_PACK; i++) if (p_ptr->inventory[i].k_idx && p_ptr->inventory[i].tval == TV_JUNK && p_ptr->inventory[i].sval == sval) return(i);
	return(-1);
}
static void upgrade(int Ind, int item) {
	player_type *p_ptr = Players[Ind];
	object_type *o_ptr = &p_ptr->inventory[item];
	char o_name[ONAME_LEN];
	int metal, limit, now;
	bool armor;

	page(Ind);
	if (!o_ptr->k_idx) return;
	armor = is_armour(o_ptr->tval);
	if (!armor && !is_weapon(o_ptr->tval) && o_ptr->tval != TV_BOW) { text(Ind, 5, TERM_WHITE, "\"I can only work on weapons, blasters and armor.\""); return; }
	metal = find_junk(p_ptr, armor ? SV_P_BESKARINGOT : SV_P_CORTOSISPLATE);
	if (metal < 0) { text(Ind, 5, TERM_WHITE, armor ? "\"For armor I need a Beskar Ingot.\"" : "\"For a weapon I need a Cortosis Plate.\""); return; }
	if (p_ptr->au < 50000) { text(Ind, 5, TERM_WHITE, "\"My work costs 50000 credits.\""); return; }
	limit = armor ? 45 : (ordinary_blaster(o_ptr) ? BLASTER_MAX_PLUS : 40);
	now = armor ? o_ptr->to_a : (ordinary_blaster(o_ptr) ? MIN(o_ptr->to_d, o_ptr->to_h) : o_ptr->to_d);
	if (now >= limit && ordinary_blaster(o_ptr)) { text(Ind, 5, TERM_WHITE, "\"That is an ordinary blaster. Nobody can make it better than +6. Bring me an excellent one.\""); return; }
	if (now >= limit) { text(Ind, 5, TERM_WHITE, "\"It cannot get any better than this.\""); return; }
	if (armor) o_ptr->to_a = MIN(limit, now + 5);
	else {
		/* Never make anything worse that is already better than the limit */
		o_ptr->to_d = MAX(o_ptr->to_d, MIN(limit, o_ptr->to_d + 4));
		o_ptr->to_h = MAX(o_ptr->to_h, MIN(limit, o_ptr->to_h + 4));
	}
	o_ptr->ident |= ID_KNOWN;
	p_ptr->au -= 50000;
	inven_item_increase(Ind, metal, -1);
	inven_item_optimize(Ind, metal);
	p_ptr->update |= PU_BONUS;
	p_ptr->window |= PW_INVEN | PW_EQUIP;
	p_ptr->redraw |= PR_GOLD;
	object_desc(Ind, o_name, o_ptr, TRUE, 3);
	text(Ind, 5, TERM_WHITE, "Sparks fly for an hour. Then the mechanic wipes his forehead and hands you:");
	text(Ind, 7, TERM_L_GREEN, o_name);
	Send_gold(Ind, p_ptr->au, p_ptr->balance);
}

/* The secret lightsaber smith: a kyber heart makes a new, better lightsaber */
static void smith(int Ind) {
	player_type *p_ptr = Players[Ind];
	object_type forge;
	char o_name[ONAME_LEN];
	int heart = find_junk(p_ptr, SV_P_KYBERHEART), tries, k;
	static const byte sv[6] = {4, 7, 11, 12, SV_P_JMSABER, SV_P_TGPIKE};

	page(Ind);
	if (heart < 0) { text(Ind, 5, TERM_WHITE, "\"Without a Kyber Heart I can only sell you what I have. They grow on Mustafar, and the Empire has a few here.\""); return; }
	if (p_ptr->au < 150000) { text(Ind, 5, TERM_WHITE, "\"The other parts cost 150000 credits. I have to eat, too.\""); return; }
	k = lookup_kind(TV_AXE, sv[rand_int(6)]);
	for (tries = 0; tries < 400; tries++) {
		invcopy(&forge, k);
		apply_magic(&p_ptr->wpos, &forge, 125, TRUE, TRUE, TRUE, FALSE, RESF_NOART);
		if (forge.name2 && !forge.name1) break;
	}
	if (forge.to_d < 20) forge.to_d = 20;
	if (forge.to_h < 20) forge.to_h = 20;
	forge.ident |= ID_KNOWN;
	object_aware(Ind, &forge);
	p_ptr->au -= 150000;
	p_ptr->redraw |= PR_GOLD;
	inven_item_increase(Ind, heart, -1);
	inven_item_optimize(Ind, heart);
	object_desc(Ind, o_name, &forge, TRUE, 3);
	text(Ind, 5, TERM_WHITE, "He works the whole night without a word. In the morning he lights a blade that nobody has ever held before you.");
	text(Ind, 8, TERM_L_GREEN, o_name);
	hand_over(Ind, &forge);
	Send_gold(Ind, p_ptr->au, p_ptr->balance);
}

static void bounties(int Ind) {
	player_type *p_ptr = Players[Ind];
	int c, x, y, n = 0;
	s32b pay = 0;

	page(Ind);
	Send_store_special_str(Ind, 3, 2, TERM_YELLOW, "The twelve most wanted people on Coruscant");
	for (c = 0; c < NUM_CRIMINALS; c++) {
		int r = planet_criminals[c].r_idx;

		if (p_ptr->r_killed[r] == 1) {
			n++;
			if (!(PD(PD_CRIMINALS) & (1 << c))) {
				PD(PD_CRIMINALS) |= 1 << c;
				pay += planet_criminals[c].reward;
			}
			Send_store_special_str(Ind, 5 + c, 2, TERM_L_DARK, format("%-16s caught", mon_name(r)));
			continue;
		}
		hideout(c, &x, &y);
		/* The witnesses are not quite sure */
		x += (int)((seed_town >> (c % 13)) % 3) - 1;
		y += (int)((seed_town >> (c % 11 + 3)) % 3) - 1;
		if (x < 0) x = 1;
		if (y < 0) y = 1;
		if (x >= PLANET_SIZE) x = PLANET_SIZE - 2;
		if (y >= PLANET_SIZE) y = PLANET_SIZE - 2;
		Send_store_special_str(Ind, 5 + c, 2, TERM_WHITE, format("%-16s %6d cr  seen near (%2d,%2d), in %s", mon_name(r), planet_criminals[c].reward, x, y, district_name(planet_criminals[c].area)));
	}
	if (pay) {
		gain_au(Ind, pay, FALSE, FALSE);
		msg_format(Ind, "\377GThe officer pays you %d credits.", pay);
		Send_gold(Ind, p_ptr->au, p_ptr->balance);
	}
	if (n == NUM_CRIMINALS && !PD(PD_CRIM_PRIZE)) {
		PD(PD_CRIM_PRIZE) = 1;
		msg_print(Ind, "\377UAll twelve! The Bounty Office gives you the best armor from the evidence room.");
		give_kind(Ind, TV_DRAG_ARMOR, SV_P_DTARMOR, 1);
		gain_au(Ind, 1000000, FALSE, FALSE);
	}
}

static void relics_talk(int Ind, bool hints) {
	player_type *p_ptr = Players[Ind];
	int i, n = relic_count(p_ptr), row;

	page(Ind);
	if (hints) {
		text(Ind, 3, TERM_YELLOW, "\"People tell me strange stories, because I listen to them.\"");
		for (i = 0, row = 5; i < 8; i++) {
			if (PD(PD_RELICS) & (1 << i)) continue;
			text(Ind, row, TERM_WHITE, relics[i].hint);
			row += strlen(relics[i].hint) > 74 ? 2 : 1;
		}
		if (n == 8) text(Ind, 5, TERM_WHITE, "\"No more stories. You have heard them all.\"");
		return;
	}
	text(Ind, 4, TERM_WHITE, "\"On the night when the Temple burned, a few things were carried out. Eight of them are still somewhere in this city. Bring them home.\"");
	for (i = 0; i < 8; i++) Send_store_special_str(Ind, 7 + i, 4, (PD(PD_RELICS) & (1 << i)) ? TERM_L_GREEN : TERM_L_DARK, (PD(PD_RELICS) & (1 << i)) ? relics[i].name : "(still lost)");
	if (n == 8 && !PD(PD_RELIC_PRIZE)) {
		PD(PD_RELIC_PRIZE) = 1;
		text(Ind, 16, TERM_YELLOW, "She lays the eight relics in a circle. They begin to glow, and in the middle something takes shape.");
		give_artifact(Ind, ART_PLANET_RELICS);
	} else if (PD(PD_RELIC_PRIZE)) text(Ind, 16, TERM_WHITE, "\"They are home. Thank you.\"");
}

static void gang_talk(int Ind, int st) {
	player_type *p_ptr = Players[Ind];
	int g = st == STORE_PYKE ? 1 : st == STORE_BLACK_SUN_DEN ? 2 : 3;

	page(Ind);
	if (PD(PD_GANG) == g) {
		text(Ind, 5, TERM_WHITE, format("You belong to %s. Our people leave you alone, and our stores are 20%% cheaper for you. The other two gangs hunt you.", gang_names[g]));
		Send_request_cfr(Ind, RID_GANG_LEAVE, "Do you want to leave the gang? It costs 100000 credits.", 0);
		return;
	}
	if (PD(PD_GANG)) {
		text(Ind, 5, TERM_L_RED, format("\"You smell of %s. Get out, before I forget that this is a store.\"", gang_names[PD(PD_GANG)]));
		return;
	}
	text(Ind, 4, TERM_YELLOW, format("So you want to join %s?", gang_names[g]));
	text(Ind, 6, TERM_WHITE, "Then our people leave you alone, and our stores are 20% cheaper for you. We also have work for you, and the last job pays very well.");
	text(Ind, 9, TERM_WHITE, "But the other two gangs will hunt you, and their stores will be 25% more expensive.");
	if (PD(PD_GANG_OUT)) {
		text(Ind, 11, TERM_ORANGE, format("\"I hear you kill your own people. Then it costs %d credits first.\"", GANG_FEE));
		Send_request_cfr(Ind, RID_GANG_JOIN, format("Do you pay %d credits to join %s?", GANG_FEE, gang_names[g]), 0);
		return;
	}
	Send_request_cfr(Ind, RID_GANG_JOIN, format("Do you want to join %s?", gang_names[g]), 0);
}

static void record_talk(int Ind) {
	player_type *p_ptr = Players[Ind];
	int l, price;

	cool_down(Ind);
	l = wanted_level(p_ptr);
	price = PD(PD_HEAT) * 1500;
	page(Ind);
	text(Ind, 5, l ? TERM_L_RED : TERM_L_GREEN, format("Your wanted level is %d of 5.", l));
	if (!PD(PD_HEAT)) { text(Ind, 7, TERM_WHITE, "\"You are a model citizen. I would like to have more of your kind here.\""); return; }
	if (PD(PD_MURDER) & (1 << WORLD_CORUSCANT)) { text(Ind, 7, TERM_WHITE, "\"Computers forget for money, people do not. You have killed somebody. Lie low for a day and kill nobody else.\""); return; }
	text(Ind, 7, TERM_WHITE, format("\"Computers make mistakes, you know? For %d credits this one could forget your name.\"", price));
	Send_request_cfr(Ind, RID_BRIBE, format("Do you pay %d credits?", price), 0);
}

static void rumor(int Ind) {
	static cptr r[12] = {
		"\"The sewers below 1313 go deeper than any map. Something with scales lives down there. My cousin saw one eye.\"",
		"\"You need to be on foot and hungry to understand the slums. And armed.\"",
		"\"Thrawn collects art. If you ever get into his office, look at the paintings, then run.\"",
		"\"Cad Bane never sits with his back to the door. If you see an empty chair by the wall, that is his.\"",
		"\"The Pit is fair. That is why it is so dangerous.\"",
		"\"Palpatine has not left his palace for months. They say he does not sleep.\"",
		"\"Kyber? On Mustafar, below the old castle. That is what the pilots say, the ones with the burned boots.\"",
		"\"Beskar and cortosis. Bring that to The Works, and they make a tank out of your shirt.\"",
		"\"If too many troopers die around you, the whole garrison comes. Buy a customs officer a drink. A very expensive drink.\"",
		"\"The gangs fight for this city street by street. Pick a side, or duck.\"",
		"\"Some doors at the old Temple look like walls. Walk around the ruins with open eyes.\"",
		"\"There are flats for sale at Monument Plaza. With a view of the only mountain that is left.\""};
	player_type *p_ptr = Players[Ind];

	if (p_ptr->au < 500) { msg_print(Ind, "\"Come back when you have 500 credits.\""); return; }
	p_ptr->au -= 500;
	p_ptr->redraw |= PR_GOLD;
	Send_gold(Ind, p_ptr->au, p_ptr->balance);
	page(Ind);
	text(Ind, 5, TERM_WHITE, "You buy a round. Everybody likes you for a few minutes.");
	text(Ind, 7, TERM_L_BLUE, r[rand_int(12)]);
	set_hero(Ind, p_ptr->hero + 200);
}

static void flats(int Ind) {
	int i, n = 0, free = 0;

	page(Ind);
	text(Ind, 3, TERM_YELLOW, "Flats at Monument Plaza. Stand in front of a door, press h and the direction, then 1.");
	for (i = 0; i < num_houses; i++) {
		if (!inarea(&houses[i].wpos, &Players[Ind]->wpos) || (houses[i].flags & HF_DELETED)) continue;
		n++;
		if (houses[i].dna->owner) continue;
		if (free < 12) Send_store_special_str(Ind, 5 + free, 4, TERM_WHITE, format("Door at (%3d,%2d): %d x %d steps inside, %d credits", houses[i].dx, houses[i].dy, houses[i].coords.rect.width - 2, houses[i].coords.rect.height - 2, house_price_player(houses[i].dna->price, Players[Ind]->stat_ind[A_CHR])));
		free++;
	}
	if (!free) text(Ind, 5, TERM_WHITE, "\"I am sorry, everything is sold.\"");
}

static void city_map(int Ind) {
	player_type *p_ptr = Players[Ind];
	int x, y, w = world_at(&p_ptr->wpos);

	if (p_ptr->au < 40000) { msg_print(Ind, "\"The map costs 40000 credits.\""); return; }
	p_ptr->au -= 40000;
	p_ptr->redraw |= PR_GOLD;
	for (y = world_y0(w); y < world_y0(w) + world_hgt(w); y++)
		for (x = world_x0(w); x < world_x0(w) + world_wid(w); x++)
			p_ptr->wild_map[(x + y * MAX_WILD_X) / 8] |= (1U << ((x + y * MAX_WILD_X) % 8));
	Send_gold(Ind, p_ptr->au, p_ptr->balance);
	page(Ind);
	text(Ind, 5, TERM_WHITE, "The slicer copies the whole map of the planet to you. Press M anywhere outside of the districts to see it.");
}

/* ------------------------------------ Hooks ------------------------------------ */

/* A command in one of the stores. FALSE: not one of ours. */
bool coruscant_action(int Ind, int act, int item, int gold) {
	int st = Players[Ind]->store_num;

	switch (act) {
	case BACT_TAXI: taxi_talk(Ind); break;
	case BACT_JOB: job_talk(Ind, st); break;
	case BACT_BOUNTIES: bounties(Ind); break;
	case BACT_HUNT: hunt_talk(Ind, st); break;
	case BACT_GANG: gang_talk(Ind, st); break;
	case BACT_RECORD: record_talk(Ind); break;
	case BACT_BET: pit_bet(Ind, gold); break;
	case BACT_PIT: pit_talk(Ind); break;
	case BACT_RELICS: relics_talk(Ind, FALSE); break;
	case BACT_STORIES: relics_talk(Ind, TRUE); break;
	case BACT_FLATS: flats(Ind); break;
	case BACT_UPGRADE: upgrade(Ind, item); break;
	case BACT_SMITH: smith(Ind); break;
	case BACT_ROUND: rumor(Ind); break;
	case BACT_CITY_MAP: city_map(Ind); break;
	default: return(FALSE);
	}
	return(TRUE);
}

/* Answers to our questions */
void coruscant_number(int Ind, int id, int num) {
	if (id == RID_TAXI) taxi_ride(Ind, num);
	else if (id == RID_BET) pit_fight(Ind, num);
}
void coruscant_confirm(int Ind, int id, bool yes) {
	player_type *p_ptr = Players[Ind];
	int g, st = p_ptr->store_num;

	if (!yes || st == -1) return;
	switch (id) {
	case RID_JOB_ACCEPT:
		if (PD(PD_JOB) || !PD(PD_JOB_OFFER) || jobs[PD(PD_JOB_OFFER) - 1].giver != st) return;
		PD(PD_JOB) = PD(PD_JOB_OFFER);
		PD(PD_JOB_OFFER) = PD(PD_JOB_STAGE) = 0;
		page(Ind);
		job_start_stage(Ind);
		if (PD(PD_JOB_STAGE) >= 3) text(Ind, 5, TERM_WHITE, "\"What, already done? Then ask me again for your reward.\"");
		else job_state(Ind, 5);
		break;
	case RID_JOB_QUIT:
		PD(PD_JOB) = PD(PD_JOB_STAGE) = PD(PD_JOB_COUNT) = 0;
		page(Ind);
		text(Ind, 5, TERM_WHITE, "\"I should have known. Come back if you change your mind.\"");
		break;
	case RID_GANG_JOIN:
		g = st == STORE_PYKE ? 1 : st == STORE_BLACK_SUN_DEN ? 2 : st == STORE_DAWN ? 3 : 0;
		if (!g || PD(PD_GANG)) return;
		if (PD(PD_GANG_OUT)) {
			if (p_ptr->au < GANG_FEE) { msg_print(Ind, "\"Come back when you have the money.\""); return; }
			p_ptr->au -= GANG_FEE;
			p_ptr->redraw |= PR_GOLD;
			PD(PD_GANG_OUT) = 0;
			Send_gold(Ind, p_ptr->au, p_ptr->balance);
		}
		PD(PD_GANG) = g;
		msg_format(Ind, "\377UYou are now a member of %s.", gang_names[g]);
		break;
	case RID_GANG_LEAVE:
		if (!PD(PD_GANG)) return;
		if (p_ptr->au < GANG_FEE) { msg_print(Ind, "\"You cannot even afford to leave.\""); return; }
		p_ptr->au -= GANG_FEE;
		p_ptr->redraw |= PR_GOLD;
		msg_format(Ind, "\377oYou have left %s.", gang_names[PD(PD_GANG)]);
		PD(PD_GANG) = 0;
		if (PD(PD_JOB) && jobs[PD(PD_JOB) - 1].gang) PD(PD_JOB) = PD(PD_JOB_STAGE) = 0;
		Send_gold(Ind, p_ptr->au, p_ptr->balance);
		break;
	case RID_BRIBE:
		if (PD(PD_MURDER) & (1 << WORLD_CORUSCANT)) return;
		g = PD(PD_HEAT) * 1500;
		if (p_ptr->au < g) { msg_print(Ind, "\"That is not enough. Not even close.\""); return; }
		p_ptr->au -= g;
		p_ptr->redraw |= PR_GOLD;
		PD(PD_HEAT) = 0;
		msg_print(Ind, "\377GYour name is gone from the computers of the police.");
		Send_gold(Ind, p_ptr->au, p_ptr->balance);
		break;
	}
}

/* Does he have a hunt or a job that asks for these? Then there are more of them in the
   streets, see npc_pick() in npc.c. */
bool planet_sought(int Ind, int r_idx) {
	player_type *p_ptr = Players[Ind];
	cor_stage *st;
	int i;

	for (i = 0; i < 5; i++) if (PD(PD_HUNT + i * 3) == r_idx && PD(PD_HUNT + i * 3 + 1) > 0) return(TRUE);
	if (!PD(PD_JOB) || PD(PD_JOB_STAGE) >= 3) return(FALSE);
	st = &jobs[PD(PD_JOB) - 1].st[PD(PD_JOB_STAGE)];
	return(st->type == ST_KILL && st->a == r_idx);
}

/* Somebody was killed by this player */
void planet_kill(int Ind, int r_idx) {
	player_type *p_ptr = Players[Ind];
	cor_stage *st;
	int i, g;

	if (world_at(&p_ptr->wpos) == WORLD_TATOOINE) return;

	/* Hunts */
	for (i = 0; i < 5; i++) {
		s32b *h = &PD(PD_HUNT + i * 3);

		if (h[0] != r_idx || h[1] <= 0) continue;
		if (--h[1] == 0) msg_format(Ind, "\377GYour hunt is finished (%s). Get your reward.", mon_name(r_idx));
		else if (h[1] % 5 == 0 || h[1] < 4) msg_format(Ind, "\377gHunt: %d more.", h[1]);
	}

	/* Jobs */
	if (PD(PD_JOB) && PD(PD_JOB_STAGE) < 3) {
		st = &jobs[PD(PD_JOB) - 1].st[PD(PD_JOB_STAGE)];
		if (st->type == ST_KILL && st->a == r_idx) {
			if (--PD(PD_JOB_COUNT) <= 0) {
				msg_print(Ind, st->done);
				PD(PD_JOB_STAGE)++;
				job_start_stage(Ind);
			} else msg_format(Ind, "\377gJob: %d more.", PD(PD_JOB_COUNT));
		} else if (st->type == ST_BOSS && st->a == r_idx) {
			msg_print(Ind, st->done);
			PD(PD_JOB_STAGE)++;
			job_start_stage(Ind);
		}
	}

	/* The Pit */
	if (r_idx >= RI_PIT_FIRST && r_idx < RI_PIT_FIRST + NUM_PIT) {
		i = r_idx - RI_PIT_FIRST + 1;
		if (i > PD(PD_PIT)) {
			PD(PD_PIT) = i;
			msg_format(Ind, "\377UThe crowd goes wild! You have won fight number %d and %d credits.", i, i * 25000);
			gain_au(Ind, i * 25000, FALSE, FALSE);
			if (i == NUM_PIT) msg_print(Ind, "\377UYou are the champion of the Pit! Your prize waits at the counter.");
			else msg_print(Ind, "\377BThe way to the next cage is open.");
		}
	}

	if (!on_coruscant(p_ptr)) return;

	/* Criminals */
	for (i = 0; i < NUM_CRIMINALS; i++)
		if (planet_criminals[i].r_idx == r_idx) msg_format(Ind, "\377GThat was %s. The Bounty Office on Level 1313 pays %d credits.", mon_name(r_idx), planet_criminals[i].reward);

	/* The police does not like dead policemen */
	if (!p_ptr->wpos.wz) {
		if ((r_info[r_idx].flags3 & RF3_DEMON) || r_idx == RI_P_POLICE_DROID) {
			cool_down(Ind);
			add_heat(Ind, 1 + r_info[r_idx].level / 40);
		}
	}
	/* Nobody kills his own people for free, also not where nobody sees it: they never shoot back */
	if ((g = gang_of(r_idx)) && g == PD(PD_GANG)) {
		msg_format(Ind, "\377r%s does not forgive that. You are out!", gang_names[g]);
		PD(PD_GANG) = 0;
		PD(PD_GANG_OUT) = 1;
		if (PD(PD_JOB) && jobs[PD(PD_JOB) - 1].gang) PD(PD_JOB) = PD(PD_JOB_STAGE) = 0;
	}
}

/* Where can this player walk to? */
static bool reach[MAX_HGT][MAX_WID];
static void find_reach(int Ind) {
	static short qy[MAX_HGT * MAX_WID], qx[MAX_HGT * MAX_WID];
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	int a = 0, b = 0, d, x, y, f;

	memset(reach, 0, sizeof(reach));
	qy[b] = p_ptr->py; qx[b++] = p_ptr->px;
	reach[p_ptr->py][p_ptr->px] = TRUE;
	while (a < b) {
		for (d = 0; d < 8; d++) {
			y = qy[a] + ddy_ddd[d]; x = qx[a] + ddx_ddd[d];
			if (!in_bounds(y, x) || reach[y][x]) continue;
			f = zcave[y][x].feat;
			if (!(f >= FEAT_DOOR_HEAD && f <= FEAT_DOOR_TAIL) && f != FEAT_SECRET && f != FEAT_RUBBLE &&
			    ((f_info[f].flags1 & (FF1_WALL | FF1_NO_WALK)) || feat_is_deep_lava(f) || feat_is_deep_water(f))) continue;
			reach[y][x] = TRUE;
			qy[b] = y; qx[b++] = x;
		}
		a++;
	}
}

/* A place that this player is looking for: put the mark onto the ground */
static void place_mark(int Ind, int guard) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	struct dun_level *l_ptr = getfloor(&p_ptr->wpos);
	int x, y, tries, hgt = l_ptr ? l_ptr->hgt : MAX_HGT, wid = l_ptr ? l_ptr->wid : MAX_WID;

	for (y = 1; y < hgt - 1; y++) for (x = 1; x < wid - 1; x++) if (zcave[y][x].feat == FEAT_JOBSPOT) return;
	find_reach(Ind);
	for (tries = 0; tries < 20000; tries++) {
		y = rand_int(hgt - 4) + 2;
		x = rand_int(wid - 4) + 2;
		if (!cave_naked_bold(zcave, y, x) || (zcave[y][x].info & (CAVE_ICKY | CAVE_STCK | CAVE_NEST_PIT))) continue;
		if (distance(y, x, p_ptr->py, p_ptr->px) < (tries < 10000 ? 25 : 8)) continue;
		if (!reach[y][x]) continue;
		cave_set_feat_live(&p_ptr->wpos, y, x, FEAT_JOBSPOT);
		zcave[y][x].info |= CAVE_GLOW;
		if (guard) {
			int i, k;

			for (i = 0, k = 0; i < 200 && k < 2; i++) {
				int gy = y + rand_int(7) - 3, gx = x + rand_int(11) - 5;

				if (!in_bounds(gy, gx) || !cave_empty_bold(zcave, gy, gx) || (gy == y && gx == x)) continue;
				if (place_monster_aux(&p_ptr->wpos, gy, gx, guard, TRUE, TRUE, FALSE, 0) == 0) k++;
			}
		}
		return;
	}
	s_printf("CORJOB: no place for a mark.\n");
}

/* In which direction is it? */
static void mark_hint(int Ind) {
	player_type *p_ptr = Players[Ind];
	cave_type **zcave = getcave(&p_ptr->wpos);
	struct dun_level *l_ptr = getfloor(&p_ptr->wpos);
	int x, y, dx, dy, hgt = l_ptr ? l_ptr->hgt : MAX_HGT, wid = l_ptr ? l_ptr->wid : MAX_WID;
	char a[40], b[40];

	if (!zcave) return;
	for (y = 1; y < hgt - 1; y++) for (x = 1; x < wid - 1; x++) {
		if (zcave[y][x].feat != FEAT_JOBSPOT) continue;
		dx = x - p_ptr->px; dy = y - p_ptr->py;
		if (dx) strnfmt(a, 40, "%d steps %s", ABS(dx), dx > 0 ? "east" : "west"); else a[0] = 0;
		if (dy) strnfmt(b, 40, "%d steps %s", ABS(dy), dy > 0 ? "south" : "north"); else b[0] = 0;
		msg_format(Ind, "\377BLook for a yellow !. It is %s%s%s of you.", a, dx && dy ? " and " : "", b);
		return;
	}
}

/* Somebody walks onto such a mark */
void coruscant_spot(int Ind) {
	player_type *p_ptr = Players[Ind];
	cor_stage *st = job_here(p_ptr);
	int r = relic_here(p_ptr);

	if (!st && r < 0) return;
	cave_set_feat_live(&p_ptr->wpos, p_ptr->py, p_ptr->px, p_ptr->wpos.wz ? FEAT_FLOOR : FEAT_TILE);
	disturb(Ind, 0, 0);
	if (r >= 0 && !st) {
		PD(PD_RELICS) |= 1 << r;
		msg_format(Ind, "\377UYou have found %s! (%d of 8 relics)", relics[r].name, relic_count(p_ptr));
		if (relic_count(p_ptr) == 8) msg_print(Ind, "\377BBring the relics to the Relic Keeper in the Jedi Temple Precinct.");
		return;
	}
	msg_format(Ind, "\377U%s", st->done);
	PD(PD_JOB_STAGE)++;
	job_start_stage(Ind);
	/* The next place may be right here, or a relic lies around, too */
	if (job_here(p_ptr)) place_mark(Ind, job_here(p_ptr)->guard);
	else if (r >= 0) place_mark(Ind, 0);
	mark_hint(Ind);
}

/* A player has just arrived somewhere on another world */
void planet_arrive(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i, t, w, x, y;
	cor_stage *st;

	if (world_at(&p_ptr->wpos) == WORLD_TATOOINE || !getcave(&p_ptr->wpos)) return;

#ifdef PLANET_DEBUG
	{
		int n = 0;

		s_printf("PTEST %d,%d,%d lev %d:", p_ptr->wpos.wx, p_ptr->wpos.wy, p_ptr->wpos.wz, getlevel(&p_ptr->wpos));
		for (i = 1; i < m_max; i++) if (m_list[i].r_idx && inarea(&m_list[i].wpos, &p_ptr->wpos)) {
			n++;
			if (r_info[m_list[i].r_idx].flags1 & RF1_UNIQUE) s_printf(" [%s]", mon_name(m_list[i].r_idx));
			else if (n % 4 == 0) s_printf(" %s;", mon_name(m_list[i].r_idx));
		}
		s_printf(" n=%d\n", n);
		fflush(stdout);
	}
#endif

	/* A district for the taxi drivers */
	if (istown(&p_ptr->wpos) && !p_ptr->wpos.wz) {
		t = -1;
		for (i = 0; i < numtowns; i++) if (town[i].x == p_ptr->wpos.wx && town[i].y == p_ptr->wpos.wy) t = town[i].type;
		for (i = 0; i < 9; i++) if (taxi_towns[i] == t && !(PD(PD_TAXI) & (1 << i))) {
			PD(PD_TAXI) |= 1 << i;
			msg_format(Ind, "\377BThe speeder taxis can bring you to %s from now on.", town_profile[t].name);
		}
	}
	if (p_ptr->ghost) return;

	/* The place of a job or of a relic */
	st = job_here(p_ptr);
	if (st) {
		msg_format(Ind, "\377B%s", st->todo);
		place_mark(Ind, st->guard);
		mark_hint(Ind);
	} else if (relic_here(p_ptr) >= 0) {
		msg_print(Ind, "\377BYou have a strange feeling. Something old is near.");
		place_mark(Ind, 0);
		mark_hint(Ind);
	}

	if (!on_coruscant(p_ptr) || p_ptr->wpos.wz || istown(&p_ptr->wpos)) return;

	/* Criminals in their hideouts */
	for (i = 0; i < NUM_CRIMINALS; i++) {
		if (p_ptr->r_killed[planet_criminals[i].r_idx] == 1) continue;
		hideout(i, &x, &y);
		if (x != world_lx(&p_ptr->wpos) || y != world_ly(&p_ptr->wpos)) continue;
		if (r_info[planet_criminals[i].r_idx].cur_num == 0) boss_place(&p_ptr->wpos, planet_criminals[i].r_idx);
		msg_format(Ind, "\377oPeople look over their shoulders here. Is this the hideout of %s?", mon_name(planet_criminals[i].r_idx));
	}

	/* The police */
	cool_down(Ind);
	w = wanted_level(p_ptr);
	if (w && magik(15 + 13 * w)) {
		static const s16b squads[5] = {RI_P_CORUSCANT_GUARD_TROOPER, RI_P_CORUSCANT_RIOT_TROOPER, RI_P_DEATH_TROOPER, RI_P_PURGE_TROOPER_COMMANDER, RI_P_INQUISITOR_OF_THE_RED_BLADE};

		if (ambush(Ind, squads[rand_int(w)], 10, 24)) msg_print(Ind, "\377rSirens! The police has found you.");
		if (w > 3 && ambush(Ind, squads[w - 1], 12, 26)) msg_print(Ind, "\377rThey have sent their best people.");
	}

	/* The other gangs */
	if (PD(PD_GANG) && magik(14)) {
		do i = randint(3); while (i == PD(PD_GANG));
		if (ambush(Ind, i == 1 ? RI_P_PYKE_ENFORCER : i == 2 ? RI_P_BLACK_SUN_SOLDIER : RI_P_CRIMSON_DAWN_ENFORCER, 8, 20))
			msg_format(Ind, "\377rThis street belongs to %s, and they know your face.", gang_names[i]);
	}
}

/* /job: what am I doing here? */
void planet_journal(int Ind) {
	player_type *p_ptr = Players[Ind];
	int i, n = 0, j = PD(PD_JOB) - 1;

	for (i = 0; i < MAX_WORLDS; i++)
		if (PD(PD_MURDER) & (1 << i)) msg_format(Ind, "\377rYou have murdered somebody on %s. They hunt you there for %d more hours if you kill nobody else, or until you die.", world_name(i), npc_murder_hours(Ind));
	if (!p_ptr->total_winner && !p_ptr->once_winner && !is_admin(p_ptr)) {
		msg_print(Ind, "You have no job at the moment.");
		return;
	}
	if (j < 0) msg_print(Ind, "\377wYou have no job at the moment.");
	else if (PD(PD_JOB_STAGE) > 2) msg_format(Ind, "\377BJob: %s\377w - done. Get your reward.", jobs[j].title);
	else msg_format(Ind, "\377BJob: %s\377w - %s%s", jobs[j].title, jobs[j].st[PD(PD_JOB_STAGE)].todo, jobs[j].st[PD(PD_JOB_STAGE)].type == ST_KILL ? format(" (%d left)", PD(PD_JOB_COUNT)) : "");
	for (i = 0; i < 5; i++) if (PD(PD_HUNT + i * 3)) msg_format(Ind, "\377BHunt: \377w%s, %d left", mon_name(PD(PD_HUNT + i * 3)), PD(PD_HUNT + i * 3 + 1));
	for (i = 0; i < NUM_CRIMINALS; i++) if (p_ptr->r_killed[planet_criminals[i].r_idx] == 1) n++;
	msg_format(Ind, "\377wCriminals caught: %d of 12. Fights won in the Pit: %d of 10. Relics found: %d of 8.", n, PD(PD_PIT), relic_count(p_ptr));
	cool_down(Ind);
	if (job_here(p_ptr) || relic_here(p_ptr) >= 0) mark_hint(Ind);
	msg_format(Ind, "\377wGang: %s. Wanted level on Coruscant: %d of 5.", gang_names[PD(PD_GANG)], wanted_level(p_ptr));
}
