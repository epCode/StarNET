/* File: powers.h: passive powers, techniques that are done in C, lightsaber forms. See powers.c, forms.c */

#ifndef POWERS_H
#define POWERS_H

/* Passive powers. The names are in powers.c, in the same order. */
#define PV_BREATH_CONTROL       0
#define PV_STAND_FIRM           1
#define PV_DRAIN_ENERGY         2
#define PV_BLIND_FIGHTING       3
#define PV_KILLSTREAK           4
#define PV_PARTY_RESISTANCE     5
#define PV_CRUCITORN            6
#define PV_SHARED_SENSES        7
#define PV_WARD_AGAINST_THE_DARK	8
#define PV_UNBROKEN_FOCUS       9
#define PV_RETALIATION          10
#define PV_FORTRESS             11
#define PV_SENSE_DANGER         12
#define PV_SEE_THE_HIDDEN       13
#define PV_STUDY_OBJECT         14
#define PV_FEED_ON_PAIN         15
#define PV_TUTAMINIS            16
#define PV_BATTLE_AWARENESS     17
#define PV_FEARLESS             18
#define PV_SAFE_LANDING         19
#define PV_QUICK_RECOVERY       20
#define PV_CLEAR_HEAD           21
#define PV_LIGHTNING_IN_THE_BONES	22
#define PV_UNBENDING            23
#define PV_BODY_OF_ENERGY       24
#define PV_FLOATING_STEP        25
#define PV_FREE_OF_NEED         26
#define PV_GENTLE_RETURN        27
#define PV_UNTOUCHABLE          28
#define PV_OUTSIDE_OF_TIME      29
#define PV_INNER_LIGHT          30
#define PV_WEIGHTLESS_LOAD      31
#define PV_STRENGTH_OF_THE_FORCE	32
#define PV_GUIDED_STRIKES       33
#define PV_LIVING_GRACE         34
#define PV_UNSEEN               35
#define PV_DEEP_RESERVES        36
#define PV_DEEP_CONNECTION      37
#define PV_UNBOUND              38
#define PV_BLADE_AND_ARM        39
#define PV_BATTLE_REFLEXES      40
#define PV_NATURAL_SPEED        41
#define PV_PHANTOM_SHOVE        42
#define PV_NATURAL_DEFLECTION   43
#define PV_WEAK_MINDS           44
#define PV_FLOW_OF_BATTLE       45
#define PV_MIND_FORTRESS        46
#define PV_EFFORTLESS           47
#define PV_BLUR                 48
#define PV_SKIN_OF_THE_FORCE    49
#define PV_QUIET_BREATHING      50
#define PV_ENDURING_BODY        51
#define PV_CLOSING_WOUNDS       52
#define PV_ELEMENTAL_ENDURANCE  53
#define PV_CALM_CENTER          54
#define PV_CLEAN_BLOOD          55
#define PV_WHOLE                56
#define PV_GUARDIANS_PRESENCE   57
#define PV_HARDENED_SENSES      58
#define PV_SECOND_HEARTBEAT     59
#define PV_ONE_AGAINST_MANY     60
#define PV_FIRE_AND_ICE         61
#define PV_HATE_MAKES_STRONG    62
#define PV_CRACKLING_SKIN       63
#define PV_SCARRED              64
#define PV_HUNGER               65
#define PV_TIGHTENING_GRIP      66
#define PV_HARDENED_BY_HATE     67
#define PV_DREAD                68
#define PV_STORM_IN_THE_BLOOD   69
#define PV_FORGED_IN_FIRE       70
#define PV_DARK_VITALITY        71
#define PV_MAX			72

/* What force_power() can do. The numbers are used in lib/scpt/f_found.lua. */
#define FP_LIFT                 1
#define FP_DISARM               2
#define FP_BOULDER              3
#define FP_WALLRUN              4
#define FP_RUSH                 5
#define FP_SLIPSTREAM           6
#define FP_FLOW                 7
#define FP_MASSSLOW             8
#define FP_REFLEXES             9
#define FP_NOISE                10
#define FP_SLEEP                11
#define FP_TURNCOAT             12
#define FP_DOUBLE               13
#define FP_FORGET               14
#define FP_PANIC                15
#define FP_WILLS                16
#define FP_CROWD                17
#define FP_WEAKNESS             18
#define FP_MACHINES             19
#define FP_SHATTER              20
#define FP_HOARD                21
#define FP_SUNDJEM              22
#define FP_WHIRL                23
#define FP_CUT                  24
#define FP_TWIN                 25
#define FP_ORBIT                26
#define FP_CLEANSE              27
#define FP_PULSE                28
#define FP_WARD                 29
#define FP_RETRI                30
#define FP_STATIC               31
#define FP_FORK                 32
#define FP_ORB                  33
#define FP_CHARGE               34
#define FP_FENCE                35
#define FP_SUFFOCATE            36
#define FP_HEART                37
#define FP_RECKLESS             38
#define FP_HATE                 39
#define FP_DRAINALL             40
#define FP_DESTRUCT             41
#define FP_PUSH                 42

/* Lightsaber forms, in the order of lib/scpt/forms.lua */
#define FORM_NONE	0
#define FORM_SHIICHO	1
#define FORM_MAKASHI	2
#define FORM_SORESU	3
#define FORM_ATARU	4
#define FORM_SHIEN	5
#define FORM_DJEMSO	6
#define FORM_NIMAN	7
#define FORM_JUYO	8
#define FORM_JARKAI	9	/* on by itself */
#define FORMS		10

/* What an altar holds */
#define ALTAR_TECH	0
#define ALTAR_PASSIVE	1
#define ALTAR_FORM	2
#define ALTAR_DUEL	3

#endif
