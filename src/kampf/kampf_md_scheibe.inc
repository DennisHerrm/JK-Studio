// ERZEUGT von tools/kampf_scheibe.py aus der Spielquelle - nicht von Hand aendern.
// Liste: kampf_md_liste.txt (Pruefsumme 55f18ae49747d2a6)
// Quelle: Movie Duels (MovieDuels-SJE-SP-MP, Update 9), https://github.com/Jacesolaris/MovieDuels-SJE-SP-MP-master
// Stand der Quelle: Commit 03e8c88d137e vom 17.11.2026
// Lizenz: GNU General Public License, Version 2 (LICENSE im Wurzelordner, Eintrag in THIRD-PARTY.md).
// Der Quelltext der Stuecke ist woertlich uebernommen; je Stueck Datei:Zeile.
// Geschnitten aus: AI_AssassinDroid.cpp, AI_Character.cpp, AI_Jedi.cpp, G_Timer.cpp, NPC.cpp, NPC_combat.cpp,
//   NPC_senses.cpp, Q3_Interface.cpp, ai.h, anims.h, b_public.h, bg_panimate.cpp, bg_pmove.cpp, bg_public.h,
//   bstate.h, channels.h, g_active.cpp, g_client.cpp, g_functions.h, g_items.cpp, g_local.h, g_shared.h, g_utils.cpp,
//   g_vehicles.cpp, ghoul2_shared.h, q_color.h, q_math.h, q_shared.h, statindex.h, surfaceflags.h, teams.h,
//   weapons.h, wp_saber.cpp, wp_saber.h, wp_saberLoad.cpp, wp_saberblocking.cpp.
// Urheberrechtszeilen und Lizenzhinweis dieser Dateien (woertlich aus ihrem Dateikopf):
//   Copyright (C) 2000 - 2013, Raven Software, Inc.
//   Copyright (C) 2001 - 2013, Activision, Inc.
//   Copyright (C) 2013 - 2015, OpenJK contributors
//   Copyright (C) 1999 - 2005, Id Software, Inc.
//   Copyright (C) 2005 - 2015, ioquake3 contributors
//
//   This file is part of the OpenJK source code.
//
//   OpenJK is free software; you can redistribute it and/or modify it
//   under the terms of the GNU General Public License version 2 as
//   published by the Free Software Foundation.
//
//   This program is distributed in the hope that it will be useful,
//   but WITHOUT ANY WARRANTY; without even the implied warranty of
//   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//   GNU General Public License for more details.
//
//   You should have received a copy of the GNU General Public License
//   along with this program; if not, see <http://www.gnu.org/licenses/>.
// Ohne eigenen Dateikopf in der Quelle (es gilt die Lizenz des Projekts): q_color.h.
// clang-format off
#ifdef KAMPF_SCHEIBE_TEIL_A   // Aufzaehlungen, #define und Namen - vor der Umgebung
// --- enum mit BOTH_STAND1: anims.h:27-5698
using animNumber_t = enum animNumber_e //# animNumber_e
{
	//=================================================
	//HEAD ANIMS
	//=================================================
	//# #sep Head-only anims
	FACE_TALK0,
	//# silent
	FACE_TALK1,
	//# quiet
	FACE_TALK2,
	//# semi-quiet
	FACE_TALK3,
	//# semi-loud
	FACE_TALK4,
	//# loud
	FACE_ALERT,
	//#
	FACE_SMILE,
	//#
	FACE_FROWN,
	//#
	FACE_DEAD,
	//#

	//=================================================
	//ANIMS IN WHICH UPPER AND LOWER OBJECTS ARE IN MD3
	//=================================================
	//# #sep BOTH_ DEATHS
	BOTH_DEATH1,
	//# First Death anim
	BOTH_DEATH2,
	//# Second Death anim
	BOTH_DEATH3,
	//# Third Death anim
	BOTH_DEATH4,
	//# Fourth Death anim
	BOTH_DEATH5,
	//# Fifth Death anim
	BOTH_DEATH6,
	//# Sixth Death anim
	BOTH_DEATH7,
	//# Seventh Death anim
	BOTH_DEATH8,
	//#
	BOTH_DEATH9,
	//#
	BOTH_DEATH10,
	//#
	BOTH_DEATH11,
	//#
	BOTH_DEATH12,
	//#
	BOTH_DEATH13,
	//#
	BOTH_DEATH14,
	//#
	BOTH_DEATH15,
	//#
	BOTH_DEATH16,
	//#
	BOTH_DEATH17,
	//#
	BOTH_DEATH18,
	//#
	BOTH_DEATH19,
	//#
	BOTH_DEATH20,
	//#
	BOTH_DEATH21,
	//#
	BOTH_DEATH22,
	//#
	BOTH_DEATH23,
	//#
	BOTH_DEATH24,
	//#
	BOTH_DEATH25,
	//#

	BOTH_DEATHFORWARD1,
	//# First Death in which they get thrown forward
	BOTH_DEATHFORWARD2,
	//# Second Death in which they get thrown forward
	BOTH_DEATHFORWARD3,
	//# Tavion's falling in cin# 23
	BOTH_DEATHBACKWARD1,
	//# First Death in which they get thrown backward
	BOTH_DEATHBACKWARD2,
	//# Second Death in which they get thrown backward
	BOTH_DEATHBACKWARD3,
	//# Second Death in which they get thrown backward

	BOTH_DEATH1IDLE,
	//# Idle while close to death
	BOTH_LYINGDEATH1,
	//# Death to play when killed lying down
	BOTH_STUMBLEDEATH1,
	//# Stumble forward and fall face first death
	BOTH_FALLDEATH1,
	//# Fall forward off a high cliff and splat death - start
	BOTH_FALLDEATH1INAIR,
	//# Fall forward off a high cliff and splat death - loop
	BOTH_FALLDEATH1LAND,
	//# Fall forward off a high cliff and splat death - hit bottom
	BOTH_DEATH_ROLL,
	//# Death anim from a roll
	BOTH_DEATH_FLIP,
	//# Death anim from a flip
	BOTH_DEATH_SPIN_90_R,
	//# Death anim when facing 90 degrees right
	BOTH_DEATH_SPIN_90_L,
	//# Death anim when facing 90 degrees left
	BOTH_DEATH_SPIN_180,
	//# Death anim when facing backwards
	BOTH_DEATH_LYING_UP,
	//# Death anim when lying on back
	BOTH_DEATH_LYING_DN,
	//# Death anim when lying on front
	BOTH_DEATH_FALLING_DN,
	//# Death anim when falling on face
	BOTH_DEATH_FALLING_UP,
	//# Death anim when falling on back
	BOTH_DEATH_CROUCHED,
	//# Death anim when crouched
	//# #sep BOTH_ DEAD POSES # Should be last frame of corresponding previous anims
	BOTH_DEAD1,
	//# First Death finished pose
	BOTH_DEAD2,
	//# Second Death finished pose
	BOTH_DEAD3,
	//# Third Death finished pose
	BOTH_DEAD4,
	//# Fourth Death finished pose
	BOTH_DEAD5,
	//# Fifth Death finished pose
	BOTH_DEAD6,
	//# Sixth Death finished pose
	BOTH_DEAD7,
	//# Seventh Death finished pose
	BOTH_DEAD8,
	//#
	BOTH_DEAD9,
	//#
	BOTH_DEAD10,
	//#
	BOTH_DEAD11,
	//#
	BOTH_DEAD12,
	//#
	BOTH_DEAD13,
	//#
	BOTH_DEAD14,
	//#
	BOTH_DEAD15,
	//#
	BOTH_DEAD16,
	//#
	BOTH_DEAD17,
	//#
	BOTH_DEAD18,
	//#
	BOTH_DEAD19,
	//#
	BOTH_DEAD20,
	//#
	BOTH_DEAD21,
	//#
	BOTH_DEAD22,
	//#
	BOTH_DEAD23,
	//#
	BOTH_DEAD24,
	//#
	BOTH_DEAD25,
	//#
	BOTH_DEADFORWARD1,
	//# First thrown forward death finished pose
	BOTH_DEADFORWARD2,
	//# Second thrown forward death finished pose
	BOTH_DEADBACKWARD1,
	//# First thrown backward death finished pose
	BOTH_DEADBACKWARD2,
	//# Second thrown backward death finished pose
	BOTH_LYINGDEAD1,
	//# Killed lying down death finished pose
	BOTH_STUMBLEDEAD1,
	//# Stumble forward death finished pose
	BOTH_FALLDEAD1LAND,
	//# Fall forward and splat death finished pose
	//# #sep BOTH_ DEAD TWITCH/FLOP # React to being shot from death poses
	BOTH_DEADFLOP1,
	//# React to being shot from First Death finished pose
	BOTH_DEADFLOP2,
	//# React to being shot from Second Death finished pose
	BOTH_DISMEMBER_HEAD1,
	//#
	BOTH_DISMEMBER_TORSO1,
	//#
	BOTH_DISMEMBER_LLEG,
	//#
	BOTH_DISMEMBER_RLEG,
	//#
	BOTH_DISMEMBER_RARM,
	//#
	BOTH_DISMEMBER_LARM,
	//#
	//# #sep BOTH_ PAINS
	BOTH_PAIN1,
	//# First take pain anim
	BOTH_PAIN2,
	//# Second take pain anim
	BOTH_PAIN3,
	//# Third take pain anim
	BOTH_PAIN4,
	//# Fourth take pain anim
	BOTH_PAIN5,
	//# Fifth take pain anim - from behind
	BOTH_PAIN6,
	//# Sixth take pain anim - from behind
	BOTH_PAIN7,
	//# Seventh take pain anim - from behind
	BOTH_PAIN8,
	//# Eigth take pain anim - from behind
	BOTH_PAIN9,
	//#
	BOTH_PAIN10,
	//#
	BOTH_PAIN11,
	//#
	BOTH_PAIN12,
	//#
	BOTH_PAIN13,
	//#
	BOTH_PAIN14,
	//#
	BOTH_PAIN15,
	//#
	BOTH_PAIN16,
	//#
	BOTH_PAIN17,
	//#
	BOTH_PAIN18,
	//#

	//# #sep BOTH_ ATTACKS
	BOTH_ATTACK1,
	//# Attack with stun baton
	BOTH_ATTACK2,
	//# Attack with one-handed pistol
	BOTH_ATTACK3,
	//# Attack with blaster rifle
	BOTH_ATTACK4,
	//# Attack with disruptor
	BOTH_ATTACK5,
	//# Another Rancor Attack
	BOTH_ATTACK6,
	//# Yet Another Rancor Attack
	BOTH_ATTACK7,
	//# Yet Another Rancor Attack
	BOTH_ATTACK10,
	//# Attack with thermal det
	BOTH_ATTACK11,
	//# "Attack" with tripmine and detpack
	BOTH_ATTACKJANGO,
	//# Attack with one-handed pistol
	BOTH_MELEE1,
	//# First melee attack
	BOTH_MELEE2,
	//# Second melee attack
	BOTH_THERMAL_READY,
	//# pull back with thermal
	BOTH_THERMAL_THROW,
	//# throw thermal
	//* #sep BOTH_ SABER ANIMS
	//Saber attack anims - power level 1
	BOTH_A1_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_A1__L__R,
	//# Fast weak horizontal attack left to right
	BOTH_A1__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_A1_TL_BR,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A1_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A1_BL_TR,
	//# Fast weak diagonal attack bottom left to top right
	BOTH_A1_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	//Saber Arc and Spin Transitions
	BOTH_T1_BR__R,
	//# Fast arc bottom right to right
	BOTH_T1_BR_TL,
	//# Fast weak spin bottom right to top left
	BOTH_T1_BR__L,
	//# Fast weak spin bottom right to left
	BOTH_T1_BR_BL,
	//# Fast weak spin bottom right to bottom left
	BOTH_T1__R_TR,
	//# Fast arc right to top right
	BOTH_T1__R_TL,
	//# Fast arc right to top left
	BOTH_T1__R__L,
	//# Fast weak spin right to left
	BOTH_T1__R_BL,
	//# Fast weak spin right to bottom left
	BOTH_T1_TR_BR,
	//# Fast arc top right to bottom right
	BOTH_T1_TR_TL,
	//# Fast arc top right to top left
	BOTH_T1_TR__L,
	//# Fast arc top right to left
	BOTH_T1_TR_BL,
	//# Fast weak spin top right to bottom left
	BOTH_T1_T__BR,
	//# Fast arc top to bottom right
	BOTH_T1_T___R,
	//# Fast arc top to right
	BOTH_T1_T__TR,
	//# Fast arc top to top right
	BOTH_T1_T__TL,
	//# Fast arc top to top left
	BOTH_T1_T___L,
	//# Fast arc top to left
	BOTH_T1_T__BL,
	//# Fast arc top to bottom left
	BOTH_T1_TL_BR,
	//# Fast weak spin top left to bottom right
	BOTH_T1_TL_BL,
	//# Fast arc top left to bottom left
	BOTH_T1__L_BR,
	//# Fast weak spin left to bottom right
	BOTH_T1__L__R,
	//# Fast weak spin left to right
	BOTH_T1__L_TL,
	//# Fast arc left to top left
	BOTH_T1_BL_BR,
	//# Fast weak spin bottom left to bottom right
	BOTH_T1_BL__R,
	//# Fast weak spin bottom left to right
	BOTH_T1_BL_TR,
	//# Fast weak spin bottom left to top right
	BOTH_T1_BL__L,
	//# Fast arc bottom left to left
	//Saber Arc Transitions that use existing animations played backwards
	BOTH_T1_BR_TR,
	//# Fast arc bottom right to top right		(use: BOTH_T1_TR_BR)
	BOTH_T1_BR_T_,
	//# Fast arc bottom right to top			(use: BOTH_T1_T__BR)
	BOTH_T1__R_BR,
	//# Fast arc right to bottom right			(use: BOTH_T1_BR__R)
	BOTH_T1__R_T_,
	//# Fast ar right to top				(use: BOTH_T1_T___R)
	BOTH_T1_TR__R,
	//# Fast arc top right to right			(use: BOTH_T1__R_TR)
	BOTH_T1_TR_T_,
	//# Fast arc top right to top				(use: BOTH_T1_T__TR)
	BOTH_T1_TL__R,
	//# Fast arc top left to right			(use: BOTH_T1__R_TL)
	BOTH_T1_TL_TR,
	//# Fast arc top left to top right			(use: BOTH_T1_TR_TL)
	BOTH_T1_TL_T_,
	//# Fast arc top left to top				(use: BOTH_T1_T__TL)
	BOTH_T1_TL__L,
	//# Fast arc top left to left				(use: BOTH_T1__L_TL)
	BOTH_T1__L_TR,
	//# Fast arc left to top right			(use: BOTH_T1_TR__L)
	BOTH_T1__L_T_,
	//# Fast arc left to top				(use: BOTH_T1_T___L)
	BOTH_T1__L_BL,
	//# Fast arc left to bottom left			(use: BOTH_T1_BL__L)
	BOTH_T1_BL_T_,
	//# Fast arc bottom left to top			(use: BOTH_T1_T__BL)
	BOTH_T1_BL_TL,
	//# Fast arc bottom left to top left		(use: BOTH_T1_TL_BL)
	//Saber Attack Start Transitions
	BOTH_S1_S1_T_,
	//# Fast plain transition from stance1 to top-to-bottom Fast weak attack
	BOTH_S1_S1__L,
	//# Fast plain transition from stance1 to left-to-right Fast weak attack
	BOTH_S1_S1__R,
	//# Fast plain transition from stance1 to right-to-left Fast weak attack
	BOTH_S1_S1_TL,
	//# Fast plain transition from stance1 to top-left-to-bottom-right Fast weak attack
	BOTH_S1_S1_BR,
	//# Fast plain transition from stance1 to bottom-right-to-top-left Fast weak attack
	BOTH_S1_S1_BL,
	//# Fast plain transition from stance1 to bottom-left-to-top-right Fast weak attack
	BOTH_S1_S1_TR,
	//# Fast plain transition from stance1 to top-right-to-bottom-left Fast weak attack
	//Saber Attack Return Transitions
	BOTH_R1_B__S1,
	//# Fast plain transition from top-to-bottom Fast weak attack to stance1
	BOTH_R1__L_S1,
	//# Fast plain transition from left-to-right Fast weak attack to stance1
	BOTH_R1__R_S1,
	//# Fast plain transition from right-to-left Fast weak attack to stance1
	BOTH_R1_TL_S1,
	//# Fast plain transition from top-left-to-bottom-right Fast weak attack to stance1
	BOTH_R1_BR_S1,
	//# Fast plain transition from bottom-right-to-top-left Fast weak attack to stance1
	BOTH_R1_BL_S1,
	//# Fast plain transition from bottom-left-to-top-right Fast weak attack to stance1
	BOTH_R1_TR_S1,
	//# Fast plain transition from top-right-to-bottom-left Fast weak attack
	//Saber Attack Bounces (first 4 frames of an attack, played backwards)
	BOTH_B1_BR___,
	//# Bounce-back if attack from BR is blocked
	BOTH_B1__R___,
	//# Bounce-back if attack from R is blocked
	BOTH_B1_TR___,
	//# Bounce-back if attack from TR is blocked
	BOTH_B1_T____,
	//# Bounce-back if attack from T is blocked
	BOTH_B1_TL___,
	//# Bounce-back if attack from TL is blocked
	BOTH_B1__L___,
	//# Bounce-back if attack from L is blocked
	BOTH_B1_BL___,
	//# Bounce-back if attack from BL is blocked
	//Saber Attack Deflections (last 4 frames of an attack)
	BOTH_D1_BR___,
	//# Deflection toward BR
	BOTH_D1__R___,
	//# Deflection toward R
	BOTH_D1_TR___,
	//# Deflection toward TR
	BOTH_D1_TL___,
	//# Deflection toward TL
	BOTH_D1__L___,
	//# Deflection toward L
	BOTH_D1_BL___,
	//# Deflection toward BL
	BOTH_D1_B____,
	//# Deflection toward B
	//Saber attack anims - power level 2
	BOTH_A2_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_A2__L__R,
	//# Fast weak horizontal attack left to right
	BOTH_A2__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_A2_TL_BR,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A2_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A2_BL_TR,
	//# Fast weak diagonal attack bottom left to top right
	BOTH_A2_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	//Saber Arc and Spin Transitions
	BOTH_T2_BR__R,
	//# Fast arc bottom right to right
	BOTH_T2_BR_TL,
	//# Fast weak spin bottom right to top left
	BOTH_T2_BR__L,
	//# Fast weak spin bottom right to left
	BOTH_T2_BR_BL,
	//# Fast weak spin bottom right to bottom left
	BOTH_T2__R_TR,
	//# Fast arc right to top right
	BOTH_T2__R_TL,
	//# Fast arc right to top left
	BOTH_T2__R__L,
	//# Fast weak spin right to left
	BOTH_T2__R_BL,
	//# Fast weak spin right to bottom left
	BOTH_T2_TR_BR,
	//# Fast arc top right to bottom right
	BOTH_T2_TR_TL,
	//# Fast arc top right to top left
	BOTH_T2_TR__L,
	//# Fast arc top right to left
	BOTH_T2_TR_BL,
	//# Fast weak spin top right to bottom left
	BOTH_T2_T__BR,
	//# Fast arc top to bottom right
	BOTH_T2_T___R,
	//# Fast arc top to right
	BOTH_T2_T__TR,
	//# Fast arc top to top right
	BOTH_T2_T__TL,
	//# Fast arc top to top left
	BOTH_T2_T___L,
	//# Fast arc top to left
	BOTH_T2_T__BL,
	//# Fast arc top to bottom left
	BOTH_T2_TL_BR,
	//# Fast weak spin top left to bottom right
	BOTH_T2_TL_BL,
	//# Fast arc top left to bottom left
	BOTH_T2__L_BR,
	//# Fast weak spin left to bottom right
	BOTH_T2__L__R,
	//# Fast weak spin left to right
	BOTH_T2__L_TL,
	//# Fast arc left to top left
	BOTH_T2_BL_BR,
	//# Fast weak spin bottom left to bottom right
	BOTH_T2_BL__R,
	//# Fast weak spin bottom left to right
	BOTH_T2_BL_TR,
	//# Fast weak spin bottom left to top right
	BOTH_T2_BL__L,
	//# Fast arc bottom left to left
	//Saber Arc Transitions that use existing animations played backwards
	BOTH_T2_BR_TR,
	//# Fast arc bottom right to top right		(use: BOTH_T2_TR_BR)
	BOTH_T2_BR_T_,
	//# Fast arc bottom right to top			(use: BOTH_T2_T__BR)
	BOTH_T2__R_BR,
	//# Fast arc right to bottom right			(use: BOTH_T2_BR__R)
	BOTH_T2__R_T_,
	//# Fast ar right to top				(use: BOTH_T2_T___R)
	BOTH_T2_TR__R,
	//# Fast arc top right to right			(use: BOTH_T2__R_TR)
	BOTH_T2_TR_T_,
	//# Fast arc top right to top				(use: BOTH_T2_T__TR)
	BOTH_T2_TL__R,
	//# Fast arc top left to right			(use: BOTH_T2__R_TL)
	BOTH_T2_TL_TR,
	//# Fast arc top left to top right			(use: BOTH_T2_TR_TL)
	BOTH_T2_TL_T_,
	//# Fast arc top left to top				(use: BOTH_T2_T__TL)
	BOTH_T2_TL__L,
	//# Fast arc top left to left				(use: BOTH_T2__L_TL)
	BOTH_T2__L_TR,
	//# Fast arc left to top right			(use: BOTH_T2_TR__L)
	BOTH_T2__L_T_,
	//# Fast arc left to top				(use: BOTH_T2_T___L)
	BOTH_T2__L_BL,
	//# Fast arc left to bottom left			(use: BOTH_T2_BL__L)
	BOTH_T2_BL_T_,
	//# Fast arc bottom left to top			(use: BOTH_T2_T__BL)
	BOTH_T2_BL_TL,
	//# Fast arc bottom left to top left		(use: BOTH_T2_TL_BL)
	//Saber Attack Start Transitions
	BOTH_S2_S1_T_,
	//# Fast plain transition from stance1 to top-to-bottom Fast weak attack
	BOTH_S2_S1__L,
	//# Fast plain transition from stance1 to left-to-right Fast weak attack
	BOTH_S2_S1__R,
	//# Fast plain transition from stance1 to right-to-left Fast weak attack
	BOTH_S2_S1_TL,
	//# Fast plain transition from stance1 to top-left-to-bottom-right Fast weak attack
	BOTH_S2_S1_BR,
	//# Fast plain transition from stance1 to bottom-right-to-top-left Fast weak attack
	BOTH_S2_S1_BL,
	//# Fast plain transition from stance1 to bottom-left-to-top-right Fast weak attack
	BOTH_S2_S1_TR,
	//# Fast plain transition from stance1 to top-right-to-bottom-left Fast weak attack
	//Saber Attack Return Transitions
	BOTH_R2_B__S1,
	//# Fast plain transition from top-to-bottom Fast weak attack to stance1
	BOTH_R2__L_S1,
	//# Fast plain transition from left-to-right Fast weak attack to stance1
	BOTH_R2__R_S1,
	//# Fast plain transition from right-to-left Fast weak attack to stance1
	BOTH_R2_TL_S1,
	//# Fast plain transition from top-left-to-bottom-right Fast weak attack to stance1
	BOTH_R2_BR_S1,
	//# Fast plain transition from bottom-right-to-top-left Fast weak attack to stance1
	BOTH_R2_BL_S1,
	//# Fast plain transition from bottom-left-to-top-right Fast weak attack to stance1
	BOTH_R2_TR_S1,
	//# Fast plain transition from top-right-to-bottom-left Fast weak attack
	//Saber Attack Bounces (first 4 frames of an attack, played backwards)
	BOTH_B2_BR___,
	//# Bounce-back if attack from BR is blocked
	BOTH_B2__R___,
	//# Bounce-back if attack from R is blocked
	BOTH_B2_TR___,
	//# Bounce-back if attack from TR is blocked
	BOTH_B2_T____,
	//# Bounce-back if attack from T is blocked
	BOTH_B2_TL___,
	//# Bounce-back if attack from TL is blocked
	BOTH_B2__L___,
	//# Bounce-back if attack from L is blocked
	BOTH_B2_BL___,
	//# Bounce-back if attack from BL is blocked
	//Saber Attack Deflections (last 4 frames of an attack)
	BOTH_D2_BR___,
	//# Deflection toward BR
	BOTH_D2__R___,
	//# Deflection toward R
	BOTH_D2_TR___,
	//# Deflection toward TR
	BOTH_D2_TL___,
	//# Deflection toward TL
	BOTH_D2__L___,
	//# Deflection toward L
	BOTH_D2_BL___,
	//# Deflection toward BL
	BOTH_D2_B____,
	//# Deflection toward B
	//Saber attack anims - power level 3
	BOTH_A3_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_A3__L__R,
	//# Fast weak horizontal attack left to right
	BOTH_A3__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_A3_TL_BR,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A3_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A3_BL_TR,
	//# Fast weak diagonal attack bottom left to top right
	BOTH_A3_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	//Saber Arc and Spin Transitions
	BOTH_T3_BR__R,
	//# Fast arc bottom right to right
	BOTH_T3_BR_TL,
	//# Fast weak spin bottom right to top left
	BOTH_T3_BR__L,
	//# Fast weak spin bottom right to left
	BOTH_T3_BR_BL,
	//# Fast weak spin bottom right to bottom left
	BOTH_T3__R_TR,
	//# Fast arc right to top right
	BOTH_T3__R_TL,
	//# Fast arc right to top left
	BOTH_T3__R__L,
	//# Fast weak spin right to left
	BOTH_T3__R_BL,
	//# Fast weak spin right to bottom left
	BOTH_T3_TR_BR,
	//# Fast arc top right to bottom right
	BOTH_T3_TR_TL,
	//# Fast arc top right to top left
	BOTH_T3_TR__L,
	//# Fast arc top right to left
	BOTH_T3_TR_BL,
	//# Fast weak spin top right to bottom left
	BOTH_T3_T__BR,
	//# Fast arc top to bottom right
	BOTH_T3_T___R,
	//# Fast arc top to right
	BOTH_T3_T__TR,
	//# Fast arc top to top right
	BOTH_T3_T__TL,
	//# Fast arc top to top left
	BOTH_T3_T___L,
	//# Fast arc top to left
	BOTH_T3_T__BL,
	//# Fast arc top to bottom left
	BOTH_T3_TL_BR,
	//# Fast weak spin top left to bottom right
	BOTH_T3_TL_BL,
	//# Fast arc top left to bottom left
	BOTH_T3__L_BR,
	//# Fast weak spin left to bottom right
	BOTH_T3__L__R,
	//# Fast weak spin left to right
	BOTH_T3__L_TL,
	//# Fast arc left to top left
	BOTH_T3_BL_BR,
	//# Fast weak spin bottom left to bottom right
	BOTH_T3_BL__R,
	//# Fast weak spin bottom left to right
	BOTH_T3_BL_TR,
	//# Fast weak spin bottom left to top right
	BOTH_T3_BL__L,
	//# Fast arc bottom left to left
	//Saber Arc Transitions that use existing animations played backwards
	BOTH_T3_BR_TR,
	//# Fast arc bottom right to top right		(use: BOTH_T3_TR_BR)
	BOTH_T3_BR_T_,
	//# Fast arc bottom right to top			(use: BOTH_T3_T__BR)
	BOTH_T3__R_BR,
	//# Fast arc right to bottom right			(use: BOTH_T3_BR__R)
	BOTH_T3__R_T_,
	//# Fast ar right to top				(use: BOTH_T3_T___R)
	BOTH_T3_TR__R,
	//# Fast arc top right to right			(use: BOTH_T3__R_TR)
	BOTH_T3_TR_T_,
	//# Fast arc top right to top				(use: BOTH_T3_T__TR)
	BOTH_T3_TL__R,
	//# Fast arc top left to right			(use: BOTH_T3__R_TL)
	BOTH_T3_TL_TR,
	//# Fast arc top left to top right			(use: BOTH_T3_TR_TL)
	BOTH_T3_TL_T_,
	//# Fast arc top left to top				(use: BOTH_T3_T__TL)
	BOTH_T3_TL__L,
	//# Fast arc top left to left				(use: BOTH_T3__L_TL)
	BOTH_T3__L_TR,
	//# Fast arc left to top right			(use: BOTH_T3_TR__L)
	BOTH_T3__L_T_,
	//# Fast arc left to top				(use: BOTH_T3_T___L)
	BOTH_T3__L_BL,
	//# Fast arc left to bottom left			(use: BOTH_T3_BL__L)
	BOTH_T3_BL_T_,
	//# Fast arc bottom left to top			(use: BOTH_T3_T__BL)
	BOTH_T3_BL_TL,
	//# Fast arc bottom left to top left		(use: BOTH_T3_TL_BL)
	//Saber Attack Start Transitions
	BOTH_S3_S1_T_,
	//# Fast plain transition from stance1 to top-to-bottom Fast weak attack
	BOTH_S3_S1__L,
	//# Fast plain transition from stance1 to left-to-right Fast weak attack
	BOTH_S3_S1__R,
	//# Fast plain transition from stance1 to right-to-left Fast weak attack
	BOTH_S3_S1_TL,
	//# Fast plain transition from stance1 to top-left-to-bottom-right Fast weak attack
	BOTH_S3_S1_BR,
	//# Fast plain transition from stance1 to bottom-right-to-top-left Fast weak attack
	BOTH_S3_S1_BL,
	//# Fast plain transition from stance1 to bottom-left-to-top-right Fast weak attack
	BOTH_S3_S1_TR,
	//# Fast plain transition from stance1 to top-right-to-bottom-left Fast weak attack
	//Saber Attack Return Transitions
	BOTH_R3_B__S1,
	//# Fast plain transition from top-to-bottom Fast weak attack to stance1
	BOTH_R3__L_S1,
	//# Fast plain transition from left-to-right Fast weak attack to stance1
	BOTH_R3__R_S1,
	//# Fast plain transition from right-to-left Fast weak attack to stance1
	BOTH_R3_TL_S1,
	//# Fast plain transition from top-left-to-bottom-right Fast weak attack to stance1
	BOTH_R3_BR_S1,
	//# Fast plain transition from bottom-right-to-top-left Fast weak attack to stance1
	BOTH_R3_BL_S1,
	//# Fast plain transition from bottom-left-to-top-right Fast weak attack to stance1
	BOTH_R3_TR_S1,
	//# Fast plain transition from top-right-to-bottom-left Fast weak attack
	//Saber Attack Bounces (first 4 frames of an attack, played backwards)
	BOTH_B3_BR___,
	//# Bounce-back if attack from BR is blocked
	BOTH_B3__R___,
	//# Bounce-back if attack from R is blocked
	BOTH_B3_TR___,
	//# Bounce-back if attack from TR is blocked
	BOTH_B3_T____,
	//# Bounce-back if attack from T is blocked
	BOTH_B3_TL___,
	//# Bounce-back if attack from TL is blocked
	BOTH_B3__L___,
	//# Bounce-back if attack from L is blocked
	BOTH_B3_BL___,
	//# Bounce-back if attack from BL is blocked
	//Saber Attack Deflections (last 4 frames of an attack)
	BOTH_D3_BR___,
	//# Deflection toward BR
	BOTH_D3__R___,
	//# Deflection toward R
	BOTH_D3_TR___,
	//# Deflection toward TR
	BOTH_D3_TL___,
	//# Deflection toward TL
	BOTH_D3__L___,
	//# Deflection toward L
	BOTH_D3_BL___,
	//# Deflection toward BL
	BOTH_D3_B____,
	//# Deflection toward B
	//Saber attack anims - power level 4  - Desann's
	BOTH_A4_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_A4__L__R,
	//# Fast weak horizontal attack left to right
	BOTH_A4__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_A4_TL_BR,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A4_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A4_BL_TR,
	//# Fast weak diagonal attack bottom left to top right
	BOTH_A4_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	//Saber Arc and Spin Transitions
	BOTH_T4_BR__R,
	//# Fast arc bottom right to right
	BOTH_T4_BR_TL,
	//# Fast weak spin bottom right to top left
	BOTH_T4_BR__L,
	//# Fast weak spin bottom right to left
	BOTH_T4_BR_BL,
	//# Fast weak spin bottom right to bottom left
	BOTH_T4__R_TR,
	//# Fast arc right to top right
	BOTH_T4__R_TL,
	//# Fast arc right to top left
	BOTH_T4__R__L,
	//# Fast weak spin right to left
	BOTH_T4__R_BL,
	//# Fast weak spin right to bottom left
	BOTH_T4_TR_BR,
	//# Fast arc top right to bottom right
	BOTH_T4_TR_TL,
	//# Fast arc top right to top left
	BOTH_T4_TR__L,
	//# Fast arc top right to left
	BOTH_T4_TR_BL,
	//# Fast weak spin top right to bottom left
	BOTH_T4_T__BR,
	//# Fast arc top to bottom right
	BOTH_T4_T___R,
	//# Fast arc top to right
	BOTH_T4_T__TR,
	//# Fast arc top to top right
	BOTH_T4_T__TL,
	//# Fast arc top to top left
	BOTH_T4_T___L,
	//# Fast arc top to left
	BOTH_T4_T__BL,
	//# Fast arc top to bottom left
	BOTH_T4_TL_BR,
	//# Fast weak spin top left to bottom right
	BOTH_T4_TL_BL,
	//# Fast arc top left to bottom left
	BOTH_T4__L_BR,
	//# Fast weak spin left to bottom right
	BOTH_T4__L__R,
	//# Fast weak spin left to right
	BOTH_T4__L_TL,
	//# Fast arc left to top left
	BOTH_T4_BL_BR,
	//# Fast weak spin bottom left to bottom right
	BOTH_T4_BL__R,
	//# Fast weak spin bottom left to right
	BOTH_T4_BL_TR,
	//# Fast weak spin bottom left to top right
	BOTH_T4_BL__L,
	//# Fast arc bottom left to left
	//Saber Arc Transitions that use existing animations played backwards
	BOTH_T4_BR_TR,
	//# Fast arc bottom right to top right		(use: BOTH_T4_TR_BR)
	BOTH_T4_BR_T_,
	//# Fast arc bottom right to top			(use: BOTH_T4_T__BR)
	BOTH_T4__R_BR,
	//# Fast arc right to bottom right			(use: BOTH_T4_BR__R)
	BOTH_T4__R_T_,
	//# Fast ar right to top				(use: BOTH_T4_T___R)
	BOTH_T4_TR__R,
	//# Fast arc top right to right			(use: BOTH_T4__R_TR)
	BOTH_T4_TR_T_,
	//# Fast arc top right to top				(use: BOTH_T4_T__TR)
	BOTH_T4_TL__R,
	//# Fast arc top left to right			(use: BOTH_T4__R_TL)
	BOTH_T4_TL_TR,
	//# Fast arc top left to top right			(use: BOTH_T4_TR_TL)
	BOTH_T4_TL_T_,
	//# Fast arc top left to top				(use: BOTH_T4_T__TL)
	BOTH_T4_TL__L,
	//# Fast arc top left to left				(use: BOTH_T4__L_TL)
	BOTH_T4__L_TR,
	//# Fast arc left to top right			(use: BOTH_T4_TR__L)
	BOTH_T4__L_T_,
	//# Fast arc left to top				(use: BOTH_T4_T___L)
	BOTH_T4__L_BL,
	//# Fast arc left to bottom left			(use: BOTH_T4_BL__L)
	BOTH_T4_BL_T_,
	//# Fast arc bottom left to top			(use: BOTH_T4_T__BL)
	BOTH_T4_BL_TL,
	//# Fast arc bottom left to top left		(use: BOTH_T4_TL_BL)
	//Saber Attack Start Transitions
	BOTH_S4_S1_T_,
	//# Fast plain transition from stance1 to top-to-bottom Fast weak attack
	BOTH_S4_S1__L,
	//# Fast plain transition from stance1 to left-to-right Fast weak attack
	BOTH_S4_S1__R,
	//# Fast plain transition from stance1 to right-to-left Fast weak attack
	BOTH_S4_S1_TL,
	//# Fast plain transition from stance1 to top-left-to-bottom-right Fast weak attack
	BOTH_S4_S1_BR,
	//# Fast plain transition from stance1 to bottom-right-to-top-left Fast weak attack
	BOTH_S4_S1_BL,
	//# Fast plain transition from stance1 to bottom-left-to-top-right Fast weak attack
	BOTH_S4_S1_TR,
	//# Fast plain transition from stance1 to top-right-to-bottom-left Fast weak attack
	//Saber Attack Return Transitions
	BOTH_R4_B__S1,
	//# Fast plain transition from top-to-bottom Fast weak attack to stance1
	BOTH_R4__L_S1,
	//# Fast plain transition from left-to-right Fast weak attack to stance1
	BOTH_R4__R_S1,
	//# Fast plain transition from right-to-left Fast weak attack to stance1
	BOTH_R4_TL_S1,
	//# Fast plain transition from top-left-to-bottom-right Fast weak attack to stance1
	BOTH_R4_BR_S1,
	//# Fast plain transition from bottom-right-to-top-left Fast weak attack to stance1
	BOTH_R4_BL_S1,
	//# Fast plain transition from bottom-left-to-top-right Fast weak attack to stance1
	BOTH_R4_TR_S1,
	//# Fast plain transition from top-right-to-bottom-left Fast weak attack
	//Saber Attack Bounces (first 4 frames of an attack, played backwards)
	BOTH_B4_BR___,
	//# Bounce-back if attack from BR is blocked
	BOTH_B4__R___,
	//# Bounce-back if attack from R is blocked
	BOTH_B4_TR___,
	//# Bounce-back if attack from TR is blocked
	BOTH_B4_T____,
	//# Bounce-back if attack from T is blocked
	BOTH_B4_TL___,
	//# Bounce-back if attack from TL is blocked
	BOTH_B4__L___,
	//# Bounce-back if attack from L is blocked
	BOTH_B4_BL___,
	//# Bounce-back if attack from BL is blocked
	//Saber Attack Deflections (last 4 frames of an attack)
	BOTH_D4_BR___,
	//# Deflection toward BR
	BOTH_D4__R___,
	//# Deflection toward R
	BOTH_D4_TR___,
	//# Deflection toward TR
	BOTH_D4_TL___,
	//# Deflection toward TL
	BOTH_D4__L___,
	//# Deflection toward L
	BOTH_D4_BL___,
	//# Deflection toward BL
	BOTH_D4_B____,
	//# Deflection toward B
	//Saber attack anims - power level 5  - Tavion's
	BOTH_A5_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_A5__L__R,
	//# Fast weak horizontal attack left to right
	BOTH_A5__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_A5_TL_BR,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A5_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A5_BL_TR,
	//# Fast weak diagonal attack bottom left to top right
	BOTH_A5_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	//Saber Arc and Spin Transitions
	BOTH_T5_BR__R,
	//# Fast arc bottom right to right
	BOTH_T5_BR_TL,
	//# Fast weak spin bottom right to top left
	BOTH_T5_BR__L,
	//# Fast weak spin bottom right to left
	BOTH_T5_BR_BL,
	//# Fast weak spin bottom right to bottom left
	BOTH_T5__R_TR,
	//# Fast arc right to top right
	BOTH_T5__R_TL,
	//# Fast arc right to top left
	BOTH_T5__R__L,
	//# Fast weak spin right to left
	BOTH_T5__R_BL,
	//# Fast weak spin right to bottom left
	BOTH_T5_TR_BR,
	//# Fast arc top right to bottom right
	BOTH_T5_TR_TL,
	//# Fast arc top right to top left
	BOTH_T5_TR__L,
	//# Fast arc top right to left
	BOTH_T5_TR_BL,
	//# Fast weak spin top right to bottom left
	BOTH_T5_T__BR,
	//# Fast arc top to bottom right
	BOTH_T5_T___R,
	//# Fast arc top to right
	BOTH_T5_T__TR,
	//# Fast arc top to top right
	BOTH_T5_T__TL,
	//# Fast arc top to top left
	BOTH_T5_T___L,
	//# Fast arc top to left
	BOTH_T5_T__BL,
	//# Fast arc top to bottom left
	BOTH_T5_TL_BR,
	//# Fast weak spin top left to bottom right
	BOTH_T5_TL_BL,
	//# Fast arc top left to bottom left
	BOTH_T5__L_BR,
	//# Fast weak spin left to bottom right
	BOTH_T5__L__R,
	//# Fast weak spin left to right
	BOTH_T5__L_TL,
	//# Fast arc left to top left
	BOTH_T5_BL_BR,
	//# Fast weak spin bottom left to bottom right
	BOTH_T5_BL__R,
	//# Fast weak spin bottom left to right
	BOTH_T5_BL_TR,
	//# Fast weak spin bottom left to top right
	BOTH_T5_BL__L,
	//# Fast arc bottom left to left
	//Saber Arc Transitions that use existing animations played backwards
	BOTH_T5_BR_TR,
	//# Fast arc bottom right to top right		(use: BOTH_T5_TR_BR)
	BOTH_T5_BR_T_,
	//# Fast arc bottom right to top			(use: BOTH_T5_T__BR)
	BOTH_T5__R_BR,
	//# Fast arc right to bottom right			(use: BOTH_T5_BR__R)
	BOTH_T5__R_T_,
	//# Fast ar right to top				(use: BOTH_T5_T___R)
	BOTH_T5_TR__R,
	//# Fast arc top right to right			(use: BOTH_T5__R_TR)
	BOTH_T5_TR_T_,
	//# Fast arc top right to top				(use: BOTH_T5_T__TR)
	BOTH_T5_TL__R,
	//# Fast arc top left to right			(use: BOTH_T5__R_TL)
	BOTH_T5_TL_TR,
	//# Fast arc top left to top right			(use: BOTH_T5_TR_TL)
	BOTH_T5_TL_T_,
	//# Fast arc top left to top				(use: BOTH_T5_T__TL)
	BOTH_T5_TL__L,
	//# Fast arc top left to left				(use: BOTH_T5__L_TL)
	BOTH_T5__L_TR,
	//# Fast arc left to top right			(use: BOTH_T5_TR__L)
	BOTH_T5__L_T_,
	//# Fast arc left to top				(use: BOTH_T5_T___L)
	BOTH_T5__L_BL,
	//# Fast arc left to bottom left			(use: BOTH_T5_BL__L)
	BOTH_T5_BL_T_,
	//# Fast arc bottom left to top			(use: BOTH_T5_T__BL)
	BOTH_T5_BL_TL,
	//# Fast arc bottom left to top left		(use: BOTH_T5_TL_BL)
	//Saber Attack Start Transitions
	BOTH_S5_S1_T_,
	//# Fast plain transition from stance1 to top-to-bottom Fast weak attack
	BOTH_S5_S1__L,
	//# Fast plain transition from stance1 to left-to-right Fast weak attack
	BOTH_S5_S1__R,
	//# Fast plain transition from stance1 to right-to-left Fast weak attack
	BOTH_S5_S1_TL,
	//# Fast plain transition from stance1 to top-left-to-bottom-right Fast weak attack
	BOTH_S5_S1_BR,
	//# Fast plain transition from stance1 to bottom-right-to-top-left Fast weak attack
	BOTH_S5_S1_BL,
	//# Fast plain transition from stance1 to bottom-left-to-top-right Fast weak attack
	BOTH_S5_S1_TR,
	//# Fast plain transition from stance1 to top-right-to-bottom-left Fast weak attack
	//Saber Attack Return Transitions
	BOTH_R5_B__S1,
	//# Fast plain transition from top-to-bottom Fast weak attack to stance1
	BOTH_R5__L_S1,
	//# Fast plain transition from left-to-right Fast weak attack to stance1
	BOTH_R5__R_S1,
	//# Fast plain transition from right-to-left Fast weak attack to stance1
	BOTH_R5_TL_S1,
	//# Fast plain transition from top-left-to-bottom-right Fast weak attack to stance1
	BOTH_R5_BR_S1,
	//# Fast plain transition from bottom-right-to-top-left Fast weak attack to stance1
	BOTH_R5_BL_S1,
	//# Fast plain transition from bottom-left-to-top-right Fast weak attack to stance1
	BOTH_R5_TR_S1,
	//# Fast plain transition from top-right-to-bottom-left Fast weak attack
	//Saber Attack Bounces (first 4 frames of an attack, played backwards)
	BOTH_B5_BR___,
	//# Bounce-back if attack from BR is blocked
	BOTH_B5__R___,
	//# Bounce-back if attack from R is blocked
	BOTH_B5_TR___,
	//# Bounce-back if attack from TR is blocked
	BOTH_B5_T____,
	//# Bounce-back if attack from T is blocked
	BOTH_B5_TL___,
	//# Bounce-back if attack from TL is blocked
	BOTH_B5__L___,
	//# Bounce-back if attack from L is blocked
	BOTH_B5_BL___,
	//# Bounce-back if attack from BL is blocked
	//Saber Attack Deflections (last 4 frames of an attack)
	BOTH_D5_BR___,
	//# Deflection toward BR
	BOTH_D5__R___,
	//# Deflection toward R
	BOTH_D5_TR___,
	//# Deflection toward TR
	BOTH_D5_TL___,
	//# Deflection toward TL
	BOTH_D5__L___,
	//# Deflection toward L
	BOTH_D5_BL___,
	//# Deflection toward BL
	BOTH_D5_B____,
	//# Deflection toward B
	//Saber attack anims - power level 6
	BOTH_A6_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_A6__L__R,
	//# Fast weak horizontal attack left to right
	BOTH_A6__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_A6_TL_BR,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A6_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A6_BL_TR,
	//# Fast weak diagonal attack bottom left to top right
	BOTH_A6_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	//Saber Arc and Spin Transitions
	BOTH_T6_BR__R,
	//# Fast arc bottom right to right
	BOTH_T6_BR_TL,
	//# Fast weak spin bottom right to top left
	BOTH_T6_BR__L,
	//# Fast weak spin bottom right to left
	BOTH_T6_BR_BL,
	//# Fast weak spin bottom right to bottom left
	BOTH_T6__R_TR,
	//# Fast arc right to top right
	BOTH_T6__R_TL,
	//# Fast arc right to top left
	BOTH_T6__R__L,
	//# Fast weak spin right to left
	BOTH_T6__R_BL,
	//# Fast weak spin right to bottom left
	BOTH_T6_TR_BR,
	//# Fast arc top right to bottom right
	BOTH_T6_TR_TL,
	//# Fast arc top right to top left
	BOTH_T6_TR__L,
	//# Fast arc top right to left
	BOTH_T6_TR_BL,
	//# Fast weak spin top right to bottom left
	BOTH_T6_T__BR,
	//# Fast arc top to bottom right
	BOTH_T6_T___R,
	//# Fast arc top to right
	BOTH_T6_T__TR,
	//# Fast arc top to top right
	BOTH_T6_T__TL,
	//# Fast arc top to top left
	BOTH_T6_T___L,
	//# Fast arc top to left
	BOTH_T6_T__BL,
	//# Fast arc top to bottom left
	BOTH_T6_TL_BR,
	//# Fast weak spin top left to bottom right
	BOTH_T6_TL_BL,
	//# Fast arc top left to bottom left
	BOTH_T6__L_BR,
	//# Fast weak spin left to bottom right
	BOTH_T6__L__R,
	//# Fast weak spin left to right
	BOTH_T6__L_TL,
	//# Fast arc left to top left
	BOTH_T6_BL_BR,
	//# Fast weak spin bottom left to bottom right
	BOTH_T6_BL__R,
	//# Fast weak spin bottom left to right
	BOTH_T6_BL_TR,
	//# Fast weak spin bottom left to top right
	BOTH_T6_BL__L,
	//# Fast arc bottom left to left
	//Saber Arc Transitions that use existing animations played backwards
	BOTH_T6_BR_TR,
	//# Fast arc bottom right to top right		(use: BOTH_T6_TR_BR)
	BOTH_T6_BR_T_,
	//# Fast arc bottom right to top			(use: BOTH_T6_T__BR)
	BOTH_T6__R_BR,
	//# Fast arc right to bottom right			(use: BOTH_T6_BR__R)
	BOTH_T6__R_T_,
	//# Fast ar right to top				(use: BOTH_T6_T___R)
	BOTH_T6_TR__R,
	//# Fast arc top right to right			(use: BOTH_T6__R_TR)
	BOTH_T6_TR_T_,
	//# Fast arc top right to top				(use: BOTH_T6_T__TR)
	BOTH_T6_TL__R,
	//# Fast arc top left to right			(use: BOTH_T6__R_TL)
	BOTH_T6_TL_TR,
	//# Fast arc top left to top right			(use: BOTH_T6_TR_TL)
	BOTH_T6_TL_T_,
	//# Fast arc top left to top				(use: BOTH_T6_T__TL)
	BOTH_T6_TL__L,
	//# Fast arc top left to left				(use: BOTH_T6__L_TL)
	BOTH_T6__L_TR,
	//# Fast arc left to top right			(use: BOTH_T6_TR__L)
	BOTH_T6__L_T_,
	//# Fast arc left to top				(use: BOTH_T6_T___L)
	BOTH_T6__L_BL,
	//# Fast arc left to bottom left			(use: BOTH_T6_BL__L)
	BOTH_T6_BL_T_,
	//# Fast arc bottom left to top			(use: BOTH_T6_T__BL)
	BOTH_T6_BL_TL,
	//# Fast arc bottom left to top left		(use: BOTH_T6_TL_BL)
	//Saber Attack Start Transitions
	BOTH_S6_S6_T_,
	//# Fast plain transition from stance1 to top-to-bottom Fast weak attack
	BOTH_S6_S6__L,
	//# Fast plain transition from stance1 to left-to-right Fast weak attack
	BOTH_S6_S6__R,
	//# Fast plain transition from stance1 to right-to-left Fast weak attack
	BOTH_S6_S6_TL,
	//# Fast plain transition from stance1 to top-left-to-bottom-right Fast weak attack
	BOTH_S6_S6_BR,
	//# Fast plain transition from stance1 to bottom-right-to-top-left Fast weak attack
	BOTH_S6_S6_BL,
	//# Fast plain transition from stance1 to bottom-left-to-top-right Fast weak attack
	BOTH_S6_S6_TR,
	//# Fast plain transition from stance1 to top-right-to-bottom-left Fast weak attack
	//Saber Attack Return Transitions
	BOTH_R6_B__S6,
	//# Fast plain transition from top-to-bottom Fast weak attack to stance1
	BOTH_R6__L_S6,
	//# Fast plain transition from left-to-right Fast weak attack to stance1
	BOTH_R6__R_S6,
	//# Fast plain transition from right-to-left Fast weak attack to stance1
	BOTH_R6_TL_S6,
	//# Fast plain transition from top-left-to-bottom-right Fast weak attack to stance1
	BOTH_R6_BR_S6,
	//# Fast plain transition from bottom-right-to-top-left Fast weak attack to stance1
	BOTH_R6_BL_S6,
	//# Fast plain transition from bottom-left-to-top-right Fast weak attack to stance1
	BOTH_R6_TR_S6,
	//# Fast plain transition from top-right-to-bottom-left Fast weak attack
	//Saber Attack Bounces (first 4 frames of an attack, played backwards)
	BOTH_B6_BR___,
	//# Bounce-back if attack from BR is blocked
	BOTH_B6__R___,
	//# Bounce-back if attack from R is blocked
	BOTH_B6_TR___,
	//# Bounce-back if attack from TR is blocked
	BOTH_B6_T____,
	//# Bounce-back if attack from T is blocked
	BOTH_B6_TL___,
	//# Bounce-back if attack from TL is blocked
	BOTH_B6__L___,
	//# Bounce-back if attack from L is blocked
	BOTH_B6_BL___,
	//# Bounce-back if attack from BL is blocked
	//Saber Attack Deflections (last 4 frames of an attack)
	BOTH_D6_BR___,
	//# Deflection toward BR
	BOTH_D6__R___,
	//# Deflection toward R
	BOTH_D6_TR___,
	//# Deflection toward TR
	BOTH_D6_TL___,
	//# Deflection toward TL
	BOTH_D6__L___,
	//# Deflection toward L
	BOTH_D6_BL___,
	//# Deflection toward BL
	BOTH_D6_B____,
	//# Deflection toward B
	//Saber attack anims - power level 7
	BOTH_A7_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_A7__L__R,
	//# Fast weak horizontal attack left to right
	BOTH_A7__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_A7_TL_BR,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A7_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_A7_BL_TR,
	//# Fast weak diagonal attack bottom left to top right
	BOTH_A7_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	//Saber Arc and Spin Transitions
	BOTH_T7_BR__R,
	//# Fast arc bottom right to right
	BOTH_T7_BR_TL,
	//# Fast weak spin bottom right to top left
	BOTH_T7_BR__L,
	//# Fast weak spin bottom right to left
	BOTH_T7_BR_BL,
	//# Fast weak spin bottom right to bottom left
	BOTH_T7__R_TR,
	//# Fast arc right to top right
	BOTH_T7__R_TL,
	//# Fast arc right to top left
	BOTH_T7__R__L,
	//# Fast weak spin right to left
	BOTH_T7__R_BL,
	//# Fast weak spin right to bottom left
	BOTH_T7_TR_BR,
	//# Fast arc top right to bottom right
	BOTH_T7_TR_TL,
	//# Fast arc top right to top left
	BOTH_T7_TR__L,
	//# Fast arc top right to left
	BOTH_T7_TR_BL,
	//# Fast weak spin top right to bottom left
	BOTH_T7_T__BR,
	//# Fast arc top to bottom right
	BOTH_T7_T___R,
	//# Fast arc top to right
	BOTH_T7_T__TR,
	//# Fast arc top to top right
	BOTH_T7_T__TL,
	//# Fast arc top to top left
	BOTH_T7_T___L,
	//# Fast arc top to left
	BOTH_T7_T__BL,
	//# Fast arc top to bottom left
	BOTH_T7_TL_BR,
	//# Fast weak spin top left to bottom right
	BOTH_T7_TL_BL,
	//# Fast arc top left to bottom left
	BOTH_T7__L_BR,
	//# Fast weak spin left to bottom right
	BOTH_T7__L__R,
	//# Fast weak spin left to right
	BOTH_T7__L_TL,
	//# Fast arc left to top left
	BOTH_T7_BL_BR,
	//# Fast weak spin bottom left to bottom right
	BOTH_T7_BL__R,
	//# Fast weak spin bottom left to right
	BOTH_T7_BL_TR,
	//# Fast weak spin bottom left to top right
	BOTH_T7_BL__L,
	//# Fast arc bottom left to left
	//Saber Arc Transitions that use existing animations played backwards
	BOTH_T7_BR_TR,
	//# Fast arc bottom right to top right		(use: BOTH_T7_TR_BR)
	BOTH_T7_BR_T_,
	//# Fast arc bottom right to top			(use: BOTH_T7_T__BR)
	BOTH_T7__R_BR,
	//# Fast arc right to bottom right			(use: BOTH_T7_BR__R)
	BOTH_T7__R_T_,
	//# Fast ar right to top				(use: BOTH_T7_T___R)
	BOTH_T7_TR__R,
	//# Fast arc top right to right			(use: BOTH_T7__R_TR)
	BOTH_T7_TR_T_,
	//# Fast arc top right to top				(use: BOTH_T7_T__TR)
	BOTH_T7_TL__R,
	//# Fast arc top left to right			(use: BOTH_T7__R_TL)
	BOTH_T7_TL_TR,
	//# Fast arc top left to top right			(use: BOTH_T7_TR_TL)
	BOTH_T7_TL_T_,
	//# Fast arc top left to top				(use: BOTH_T7_T__TL)
	BOTH_T7_TL__L,
	//# Fast arc top left to left				(use: BOTH_T7__L_TL)
	BOTH_T7__L_TR,
	//# Fast arc left to top right			(use: BOTH_T7_TR__L)
	BOTH_T7__L_T_,
	//# Fast arc left to top				(use: BOTH_T7_T___L)
	BOTH_T7__L_BL,
	//# Fast arc left to bottom left			(use: BOTH_T7_BL__L)
	BOTH_T7_BL_T_,
	//# Fast arc bottom left to top			(use: BOTH_T7_T__BL)
	BOTH_T7_BL_TL,
	//# Fast arc bottom left to top left		(use: BOTH_T7_TL_BL)
	//Saber Attack Start Transitions
	BOTH_S7_S7_T_,
	//# Fast plain transition from stance1 to top-to-bottom Fast weak attack
	BOTH_S7_S7__L,
	//# Fast plain transition from stance1 to left-to-right Fast weak attack
	BOTH_S7_S7__R,
	//# Fast plain transition from stance1 to right-to-left Fast weak attack
	BOTH_S7_S7_TL,
	//# Fast plain transition from stance1 to top-left-to-bottom-right Fast weak attack
	BOTH_S7_S7_BR,
	//# Fast plain transition from stance1 to bottom-right-to-top-left Fast weak attack
	BOTH_S7_S7_BL,
	//# Fast plain transition from stance1 to bottom-left-to-top-right Fast weak attack
	BOTH_S7_S7_TR,
	//# Fast plain transition from stance1 to top-right-to-bottom-left Fast weak attack
	//Saber Attack Return Transitions
	BOTH_R7_B__S7,
	//# Fast plain transition from top-to-bottom Fast weak attack to stance1
	BOTH_R7__L_S7,
	//# Fast plain transition from left-to-right Fast weak attack to stance1
	BOTH_R7__R_S7,
	//# Fast plain transition from right-to-left Fast weak attack to stance1
	BOTH_R7_TL_S7,
	//# Fast plain transition from top-left-to-bottom-right Fast weak attack to stance1
	BOTH_R7_BR_S7,
	//# Fast plain transition from bottom-right-to-top-left Fast weak attack to stance1
	BOTH_R7_BL_S7,
	//# Fast plain transition from bottom-left-to-top-right Fast weak attack to stance1
	BOTH_R7_TR_S7,
	//# Fast plain transition from top-right-to-bottom-left Fast weak attack
	//Saber Attack Bounces (first 4 frames of an attack, played backwards)
	BOTH_B7_BR___,
	//# Bounce-back if attack from BR is blocked
	BOTH_B7__R___,
	//# Bounce-back if attack from R is blocked
	BOTH_B7_TR___,
	//# Bounce-back if attack from TR is blocked
	BOTH_B7_T____,
	//# Bounce-back if attack from T is blocked
	BOTH_B7_TL___,
	//# Bounce-back if attack from TL is blocked
	BOTH_B7__L___,
	//# Bounce-back if attack from L is blocked
	BOTH_B7_BL___,
	//# Bounce-back if attack from BL is blocked
	//Saber Attack Deflections (last 4 frames of an attack)
	BOTH_D7_BR___,
	//# Deflection toward BR
	BOTH_D7__R___,
	//# Deflection toward R
	BOTH_D7_TR___,
	//# Deflection toward TR
	BOTH_D7_TL___,
	//# Deflection toward TL
	BOTH_D7__L___,
	//# Deflection toward L
	BOTH_D7_BL___,
	//# Deflection toward BL
	BOTH_D7_B____,
	//# Deflection toward B
	//Saber parry anims
	BOTH_P1_S1_T_,
	//# Block shot/saber top
	BOTH_P1_S1_TR,
	//# Block shot/saber top right
	BOTH_P1_S1_TL,
	//# Block shot/saber top left
	BOTH_P1_S1_BL,
	//# Block shot/saber bottom left
	BOTH_P1_S1_BR,
	//# Block shot/saber bottom right
	//Saber knockaway
	BOTH_K1_S1_T_,
	//# knockaway saber top
	BOTH_K1_S1_TR,
	//# knockaway saber top right
	BOTH_K1_S1_TL,
	//# knockaway saber top left
	BOTH_K1_S1_BL,
	//# knockaway saber bottom left
	BOTH_K1_S1_B_,
	//# knockaway saber bottom
	BOTH_K1_S1_BR,
	//# knockaway saber bottom right
	//Saber attack knocked away
	BOTH_V1_BR_S1,
	//# BR attack knocked away
	BOTH_V1__R_S1,
	//# R attack knocked away
	BOTH_V1_TR_S1,
	//# TR attack knocked away
	BOTH_V1_T__S1,
	//# T attack knocked away
	BOTH_V1_TL_S1,
	//# TL attack knocked away
	BOTH_V1__L_S1,
	//# L attack knocked away
	BOTH_V1_BL_S1,
	//# BL attack knocked away
	BOTH_V1_B__S1,
	//# B attack knocked away
	//Saber parry broken
	BOTH_H1_S1_T_,
	//# saber knocked down from top parry
	BOTH_H1_S1_TR,
	//# saber knocked down-left from TR parry
	BOTH_H1_S1_TL,
	//# saber knocked down-right from TL parry
	BOTH_H1_S1_BL,
	//# saber knocked up-right from BL parry
	BOTH_H1_S1_B_,
	//# saber knocked up over head from ready?
	BOTH_H1_S1_BR,
	//# saber knocked up-left from BR parry
	//Dual Saber parry anims
	BOTH_P6_S6_T_,
	//# Block shot/saber top
	BOTH_P6_S6_TR,
	//# Block shot/saber top right
	BOTH_P6_S6_TL,
	//# Block shot/saber top left
	BOTH_P6_S6_BL,
	//# Block shot/saber bottom left
	BOTH_P6_S6_BR,
	//# Block shot/saber bottom right
	//Dual Saber knockaway
	BOTH_K6_S6_T_,
	//# knockaway saber top
	BOTH_K6_S6_TR,
	//# knockaway saber top right
	BOTH_K6_S6_TL,
	//# knockaway saber top left
	BOTH_K6_S6_BL,
	//# knockaway saber bottom left
	BOTH_K6_S6_B_,
	//# knockaway saber bottom
	BOTH_K6_S6_BR,
	//# knockaway saber bottom right
	//Dual Saber attack knocked away
	BOTH_V6_BR_S6,
	//# BR attack knocked away
	BOTH_V6__R_S6,
	//# R attack knocked away
	BOTH_V6_TR_S6,
	//# TR attack knocked away
	BOTH_V6_T__S6,
	//# T attack knocked away
	BOTH_V6_TL_S6,
	//# TL attack knocked away
	BOTH_V6__L_S6,
	//# L attack knocked away
	BOTH_V6_BL_S6,
	//# BL attack knocked away
	BOTH_V6_B__S6,
	//# B attack knocked away
	//Dual Saber parry broken
	BOTH_H6_S6_T_,
	//# saber knocked down from top parry
	BOTH_H6_S6_TR,
	//# saber knocked down-left from TR parry
	BOTH_H6_S6_TL,
	//# saber knocked down-right from TL parry
	BOTH_H6_S6_BL,
	//# saber knocked up-right from BL parry
	BOTH_H6_S6_B_,
	//# saber knocked up over head from ready?
	BOTH_H6_S6_BR,
	//# saber knocked up-left from BR parry
	//SaberStaff parry anims
	BOTH_P7_S7_T_,
	//# Block shot/saber top
	BOTH_P7_S7_TR,
	//# Block shot/saber top right
	BOTH_P7_S7_TL,
	//# Block shot/saber top left
	BOTH_P7_S7_BL,
	//# Block shot/saber bottom left
	BOTH_P7_S7_BR,
	//# Block shot/saber bottom right
	//SaberStaff knockaway
	BOTH_K7_S7_T_,
	//# knockaway saber top
	BOTH_K7_S7_TR,
	//# knockaway saber top right
	BOTH_K7_S7_TL,
	//# knockaway saber top left
	BOTH_K7_S7_BL,
	//# knockaway saber bottom left
	BOTH_K7_S7_B_,
	//# knockaway saber bottom
	BOTH_K7_S7_BR,
	//# knockaway saber bottom right
	//SaberStaff attack knocked away
	BOTH_V7_BR_S7,
	//# BR attack knocked away
	BOTH_V7__R_S7,
	//# R attack knocked away
	BOTH_V7_TR_S7,
	//# TR attack knocked away
	BOTH_V7_T__S7,
	//# T attack knocked away
	BOTH_V7_TL_S7,
	//# TL attack knocked away
	BOTH_V7__L_S7,
	//# L attack knocked away
	BOTH_V7_BL_S7,
	//# BL attack knocked away
	BOTH_V7_B__S7,
	//# B attack knocked away
	//SaberStaff parry broken
	BOTH_H7_S7_T_,
	//# saber knocked down from top parry
	BOTH_H7_S7_TR,
	//# saber knocked down-left from TR parry
	BOTH_H7_S7_TL,
	//# saber knocked down-right from TL parry
	BOTH_H7_S7_BL,
	//# saber knocked up-right from BL parry
	BOTH_H7_S7_B_,
	//# saber knocked up over head from ready?
	BOTH_H7_S7_BR,
	//# saber knocked up-left from BR parry
	//Sabers locked anims
	//* #sep BOTH_ SABER LOCKED ANIMS
	//BOTH_(DL, S, ST)_(DL, S, ST)_(T, S)_(L, B, SB)_1(_W, _L)
	//===Single locks==================================================================
	//SINGLE vs. DUAL
	//side locks - I'm using a single and they're using dual
	BOTH_LK_S_DL_S_B_1_L,
	//normal break I lost
	BOTH_LK_S_DL_S_B_1_W,
	//normal break I won
	BOTH_LK_S_DL_S_L_1,
	//lock if I'm using single vs. a dual
	BOTH_LK_S_DL_S_SB_1_L,
	//super break I lost
	BOTH_LK_S_DL_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_S_DL_T_B_1_L,
	//normal break I lost
	BOTH_LK_S_DL_T_B_1_W,
	//normal break I won
	BOTH_LK_S_DL_T_L_1,
	//lock if I'm using single vs. a dual
	BOTH_LK_S_DL_T_SB_1_L,
	//super break I lost
	BOTH_LK_S_DL_T_SB_1_W,
	//super break I won
	//SINGLE vs. STAFF
	//side locks
	BOTH_LK_S_ST_S_B_1_L,
	//normal break I lost
	BOTH_LK_S_ST_S_B_1_W,
	//normal break I won
	BOTH_LK_S_ST_S_L_1,
	//lock if I'm using single vs. a staff
	BOTH_LK_S_ST_S_SB_1_L,
	//super break I lost
	BOTH_LK_S_ST_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_S_ST_T_B_1_L,
	//normal break I lost
	BOTH_LK_S_ST_T_B_1_W,
	//normal break I won
	BOTH_LK_S_ST_T_L_1,
	//lock if I'm using single vs. a staff
	BOTH_LK_S_ST_T_SB_1_L,
	//super break I lost
	BOTH_LK_S_ST_T_SB_1_W,
	//super break I won
	//SINGLE vs. SINGLE
	//side locks
	BOTH_LK_S_S_S_B_1_L,
	//normal break I lost
	BOTH_LK_S_S_S_B_1_W,
	//normal break I won
	BOTH_LK_S_S_S_L_1,
	//lock if I'm using single vs. a single and I initiated
	BOTH_LK_S_S_S_SB_1_L,
	//super break I lost
	BOTH_LK_S_S_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_S_S_T_B_1_L,
	//normal break I lost
	BOTH_LK_S_S_T_B_1_W,
	//normal break I won
	BOTH_LK_S_S_T_L_1,
	//lock if I'm using single vs. a single and I initiated
	BOTH_LK_S_S_T_SB_1_L,
	//super break I lost
	BOTH_LK_S_S_T_SB_1_W,
	//super break I won
	//===Dual Saber locks==================================================================
	//DUAL vs. DUAL
	//side locks
	BOTH_LK_DL_DL_S_B_1_L,
	//normal break I lost
	BOTH_LK_DL_DL_S_B_1_W,
	//normal break I won
	BOTH_LK_DL_DL_S_L_1,
	//lock if I'm using dual vs. dual and I initiated
	BOTH_LK_DL_DL_S_SB_1_L,
	//super break I lost
	BOTH_LK_DL_DL_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_DL_DL_T_B_1_L,
	//normal break I lost
	BOTH_LK_DL_DL_T_B_1_W,
	//normal break I won
	BOTH_LK_DL_DL_T_L_1,
	//lock if I'm using dual vs. dual and I initiated
	BOTH_LK_DL_DL_T_SB_1_L,
	//super break I lost
	BOTH_LK_DL_DL_T_SB_1_W,
	//super break I won
	//DUAL vs. STAFF
	//side locks
	BOTH_LK_DL_ST_S_B_1_L,
	//normal break I lost
	BOTH_LK_DL_ST_S_B_1_W,
	//normal break I won
	BOTH_LK_DL_ST_S_L_1,
	//lock if I'm using dual vs. a staff
	BOTH_LK_DL_ST_S_SB_1_L,
	//super break I lost
	BOTH_LK_DL_ST_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_DL_ST_T_B_1_L,
	//normal break I lost
	BOTH_LK_DL_ST_T_B_1_W,
	//normal break I won
	BOTH_LK_DL_ST_T_L_1,
	//lock if I'm using dual vs. a staff
	BOTH_LK_DL_ST_T_SB_1_L,
	//super break I lost
	BOTH_LK_DL_ST_T_SB_1_W,
	//super break I won
	//DUAL vs. SINGLE
	//side locks
	BOTH_LK_DL_S_S_B_1_L,
	//normal break I lost
	BOTH_LK_DL_S_S_B_1_W,
	//normal break I won
	BOTH_LK_DL_S_S_L_1,
	//lock if I'm using dual vs. a single
	BOTH_LK_DL_S_S_SB_1_L,
	//super break I lost
	BOTH_LK_DL_S_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_DL_S_T_B_1_L,
	//normal break I lost
	BOTH_LK_DL_S_T_B_1_W,
	//normal break I won
	BOTH_LK_DL_S_T_L_1,
	//lock if I'm using dual vs. a single
	BOTH_LK_DL_S_T_SB_1_L,
	//super break I lost
	BOTH_LK_DL_S_T_SB_1_W,
	//super break I won
	//===Saber Staff locks==================================================================
	//STAFF vs. DUAL
	//side locks
	BOTH_LK_ST_DL_S_B_1_L,
	//normal break I lost
	BOTH_LK_ST_DL_S_B_1_W,
	//normal break I won
	BOTH_LK_ST_DL_S_L_1,
	//lock if I'm using staff vs. dual
	BOTH_LK_ST_DL_S_SB_1_L,
	//super break I lost
	BOTH_LK_ST_DL_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_ST_DL_T_B_1_L,
	//normal break I lost
	BOTH_LK_ST_DL_T_B_1_W,
	//normal break I won
	BOTH_LK_ST_DL_T_L_1,
	//lock if I'm using staff vs. dual
	BOTH_LK_ST_DL_T_SB_1_L,
	//super break I lost
	BOTH_LK_ST_DL_T_SB_1_W,
	//super break I won
	//STAFF vs. STAFF
	//side locks
	BOTH_LK_ST_ST_S_B_1_L,
	//normal break I lost
	BOTH_LK_ST_ST_S_B_1_W,
	//normal break I won
	BOTH_LK_ST_ST_S_L_1,
	//lock if I'm using staff vs. a staff and I initiated
	BOTH_LK_ST_ST_S_SB_1_L,
	//super break I lost
	BOTH_LK_ST_ST_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_ST_ST_T_B_1_L,
	//normal break I lost
	BOTH_LK_ST_ST_T_B_1_W,
	//normal break I won
	BOTH_LK_ST_ST_T_L_1,
	//lock if I'm using staff vs. a staff and I initiated
	BOTH_LK_ST_ST_T_SB_1_L,
	//super break I lost
	BOTH_LK_ST_ST_T_SB_1_W,
	//super break I won
	//STAFF vs. SINGLE
	//side locks
	BOTH_LK_ST_S_S_B_1_L,
	//normal break I lost
	BOTH_LK_ST_S_S_B_1_W,
	//normal break I won
	BOTH_LK_ST_S_S_L_1,
	//lock if I'm using staff vs. a single
	BOTH_LK_ST_S_S_SB_1_L,
	//super break I lost
	BOTH_LK_ST_S_S_SB_1_W,
	//super break I won
	//top locks
	BOTH_LK_ST_S_T_B_1_L,
	//normal break I lost
	BOTH_LK_ST_S_T_B_1_W,
	//normal break I won
	BOTH_LK_ST_S_T_L_1,
	//lock if I'm using staff vs. a single
	BOTH_LK_ST_S_T_SB_1_L,
	//super break I lost
	BOTH_LK_ST_S_T_SB_1_W,
	//super break I won
	//Special cases for same saber style vs. each other (won't fit in nice 5-anim size lists above)
	BOTH_LK_S_S_S_L_2,
	//lock if I'm using single vs. a single and other intitiated
	BOTH_LK_S_S_T_L_2,
	//lock if I'm using single vs. a single and other initiated
	BOTH_LK_DL_DL_S_L_2,
	//lock if I'm using dual vs. dual and other initiated
	BOTH_LK_DL_DL_T_L_2,
	//lock if I'm using dual vs. dual and other initiated
	BOTH_LK_ST_ST_S_L_2,
	//lock if I'm using staff vs. a staff and other initiated
	BOTH_LK_ST_ST_T_L_2,
	//lock if I'm using staff vs. a staff and other initiated
	//===End Saber locks==================================================================
	//old locks
	BOTH_BF2RETURN,
	//#
	BOTH_BF2BREAK,
	//#
	BOTH_BF2LOCK,
	//#
	BOTH_BF1RETURN,
	//#
	BOTH_BF1BREAK,
	//#
	BOTH_BF1LOCK,
	//#
	BOTH_CWCIRCLE_R2__R_S1,
	//#
	BOTH_CCWCIRCLE_R2__L_S1,
	//#
	BOTH_CWCIRCLE_A2__L__R,
	//#
	BOTH_CCWCIRCLE_A2__R__L,
	//#
	BOTH_CWCIRCLEBREAK,
	//#
	BOTH_CCWCIRCLEBREAK,
	//#
	BOTH_CWCIRCLELOCK,
	//#
	BOTH_CCWCIRCLELOCK,
	//#
	//other saber anims
	//* #sep BOTH_ SABER MISC ANIMS
	BOTH_SABERDUAL_STANCE_ALT,
	BOTH_SABERSTAFF_STANCE_ALT,
	BOTH_SABERBACKHAND_STANCE,
	BOTH_SABERYODA_STANCE,
	BOTH_SABERFAST_STANCE,
	BOTH_SABERFAST_STANCE_JKA,
	BOTH_SABERSLOW_STANCE,
	BOTH_SABERSLOW_STANCE_JKA,
	BOTH_SABERDUAL_STANCE,
	BOTH_SABERDUAL_STANCE_JKA,
	BOTH_SABERDUAL_STANCE_IDLE,
	BOTH_SABERSTAFF_STANCE,
	BOTH_SABERSTAFF_STANCE_JKA,
	BOTH_SABERSTAFF_STANCE_IDLE,
	BOTH_SABERSTANCE_STANCE_ALT,
	BOTH_A2_STABBACK1,
	//# Stab saber backward
	BOTH_A2_STABBACK1B,
	//# Stab backhandsaber backward
	BOTH_ATTACK_BACK,
	//# Swing around backwards and attack
	BOTH_JUMPFLIPSLASHDOWN1,
	//#
	BOTH_JUMPFLIPSTABDOWN,
	//#
	BOTH_FORCELEAP2_T__B_,
	//#
	BOTH_FORCELEAP_PALP,
	//#
	BOTH_LUNGE2_B__T_,
	//#
	BOTH_CROUCHATTACKBACK1,
	//#
	//New specials for JKA:
	BOTH_JUMPATTACK6,
	//#
	BOTH_JUMPATTACK7,
	//#
	BOTH_SPINATTACK6,
	//#
	BOTH_SPINATTACK7,
	//#
	BOTH_S1_S6,
	//#	From stand1 to saberdual stance - turning on your dual sabers
	BOTH_S6_S1,
	//#	From dualstaff stance to stand1 - turning off your dual sabers
	BOTH_S1_S7,
	//#	From stand1 to saberstaff stance - turning on your saberstaff
	BOTH_S7_S1,
	//#	From saberstaff stance to stand1 - turning off your saberstaff
	BOTH_FORCELONGLEAP_START,
	BOTH_FORCELONGLEAP_ATTACK,
	BOTH_FORCELONGLEAP_LAND,
	BOTH_FORCEWALLRUNFLIP_START,
	BOTH_FORCEWALLRUNFLIP_END,
	BOTH_FORCEWALLRUNFLIP_ALT,
	BOTH_FORCEWALLREBOUND_FORWARD,
	BOTH_FORCEWALLREBOUND_LEFT,
	BOTH_FORCEWALLREBOUND_BACK,
	BOTH_FORCEWALLREBOUND_RIGHT,
	BOTH_FORCEWALLHOLD_FORWARD,
	BOTH_FORCEWALLHOLD_LEFT,
	BOTH_FORCEWALLHOLD_BACK,
	BOTH_FORCEWALLHOLD_RIGHT,
	BOTH_FORCEWALLRELEASE_FORWARD,
	BOTH_FORCEWALLRELEASE_LEFT,
	BOTH_FORCEWALLRELEASE_BACK,
	BOTH_FORCEWALLRELEASE_RIGHT,
	BOTH_A7_KICK_F,
	BOTH_A7_KICK_B,
	BOTH_A7_KICK_R,
	BOTH_A7_KICK_L,
	BOTH_A7_KICK_S,
	BOTH_A7_KICK_BF,
	BOTH_A7_KICK_BF_STOP,
	BOTH_A7_KICK_RL,
	BOTH_A7_KICK_F_AIR,
	BOTH_A7_KICK_F_AIR2,
	BOTH_A7_KICK_B_AIR,
	BOTH_A7_KICK_R_AIR,
	BOTH_A7_KICK_L_AIR,
	BOTH_FLIP_ATTACK7,
	BOTH_FLIP_HOLD7,
	BOTH_FLIP_LAND,
	BOTH_PULL_IMPALE_STAB,
	BOTH_PULL_IMPALE_SWING,
	BOTH_PULLED_INAIR_B,
	BOTH_PULLED_INAIR_F,
	BOTH_STABDOWN,
	BOTH_STABDOWN_BACKHAND,
	BOTH_STABDOWN_STAFF,
	BOTH_STABDOWN_DUAL,
	BOTH_A6_SABERPROTECT,
	BOTH_A7_SOULCAL,
	BOTH_YODA_SPECIAL,

	BOTH_A1_SPECIAL,
	BOTH_A2_SPECIAL,
	BOTH_A3_SPECIAL,

	BOTH_ROLL_STAB,

	//# #sep BOTH_ STANDING
	BOTH_STAND1,
	//# Standing idle, no weapon, hands down
	BOTH_STAND1IDLE1,
	//# Random standing idle
	BOTH_STAND2,
	//# Standing idle with a saber
	BOTH_STAND2_JKA,
	//# Standing idle with a saber
	BOTH_STAND2IDLE1,
	//# Random standing idle
	BOTH_STAND2IDLE2,
	//# Random standing idle
	BOTH_STAND3,
	//# Standing idle with 2-handed weapon
	BOTH_STAND3IDLE1,
	//# Random standing idle
	BOTH_STAND4,
	//# hands clasp behind back
	BOTH_STAND5,
	//# standing idle, no weapon, hand down, back straight
	BOTH_STAND5IDLE1,
	//# Random standing idle
	BOTH_STAND6,
	//# one handed, gun at side, relaxed stand
	BOTH_STAND8,
	//# both hands on hips (male)
	BOTH_DOOKU_FULLDRAW,
	//# Transition from stand1 to stand2 ALT
	BOTH_DOOKU_SMALLDRAW,
	//# Transition from stand1 to stand2 ALT
	BOTH_STAND1TO2_ALT,
	//# Transition from stand1 to stand2 ALT
	BOTH_STAND1TO3_ALT,
	//# Transition from stand1 to stand3 ALT
	BOTH_STAND1TO2,
	//# Transition from stand1 to stand2
	BOTH_STAND2TO1,
	//# Transition from stand2 to stand1
	BOTH_STAND2TO4,
	//# Transition from stand2 to stand4
	BOTH_STAND4TO2,
	//# Transition from stand4 to stand2
	BOTH_STAND4TOATTACK2,
	//# relaxed stand to 1-handed pistol ready
	BOTH_STANDUP2,
	//# Luke standing up from his meditation platform (cin # 37)
	BOTH_STAND5TOSIT3,
	//# transition from stand 5 to sit 3
	BOTH_STAND1TOSTAND5,
	//# Transition from stand1 to stand5
	BOTH_STAND5TOSTAND1,
	//# Transition from stand5 to stand1
	BOTH_STAND5TOAIM,
	//# Transition of Kye aiming his gun at Desann (cin #9)
	BOTH_STAND5STARTLEDLOOKLEFT,
	//# Kyle turning to watch the bridge drop (cin #9)
	BOTH_STARTLEDLOOKLEFTTOSTAND5,
	//# Kyle returning to stand 5 from watching the bridge drop (cin #9)
	BOTH_STAND5TOSTAND8,
	//# Transition from stand5 to stand8
	BOTH_STAND7TOSTAND8,
	//# Tavion putting hands on back of chair (cin #11)
	BOTH_STAND8TOSTAND5,
	//# Transition from stand8 to stand5
	BOTH_STAND9,
	//# Kyle's standing idle, no weapon, hands down
	BOTH_STAND9IDLE1,
	//# Kyle's random standing idle
	BOTH_STAND5SHIFTWEIGHT,
	//# Weightshift from stand5 to side and back to stand5
	BOTH_STAND5SHIFTWEIGHTSTART,
	//# From stand5 to side
	BOTH_STAND5SHIFTWEIGHTSTOP,
	//# From side to stand5
	BOTH_STAND5TURNLEFTSTART,
	//# Start turning left from stand5
	BOTH_STAND5TURNLEFTSTOP,
	//# Stop turning left from stand5
	BOTH_STAND5TURNRIGHTSTART,
	//# Start turning right from stand5
	BOTH_STAND5TURNRIGHTSTOP,
	//# Stop turning right from stand5
	BOTH_STAND5LOOK180LEFTSTART,
	//# Start looking over left shoulder (cin #17)
	BOTH_STAND5LOOK180LEFTSTOP,
	//# Stop looking over left shoulder (cin #17)

	BOTH_CONSOLE1START,
	//# typing at a console
	BOTH_CONSOLE1,
	//# typing at a console
	BOTH_CONSOLE1STOP,
	//# typing at a console
	BOTH_CONSOLE2START,
	//# typing at a console with comm link in hand (cin #5)
	BOTH_CONSOLE2,
	//# typing at a console with comm link in hand (cin #5)
	BOTH_CONSOLE2STOP,
	//# typing at a console with comm link in hand (cin #5)
	BOTH_CONSOLE2HOLDCOMSTART,
	//# lean in to type at console while holding comm link in hand (cin #5)
	BOTH_CONSOLE2HOLDCOMSTOP,
	//# lean away after typing at console while holding comm link in hand (cin #5)

	BOTH_GUARD_LOOKAROUND1,
	//# Cradling weapon and looking around
	BOTH_GUARD_IDLE1,
	//# Cradling weapon and standing
	BOTH_GESTURE1,
	//# Generic gesture, non-specific
	BOTH_GESTURE2,
	//# Generic gesture, non-specific
	BOTH_WALK1TALKCOMM1,
	//# Talking into coom link while walking
	BOTH_TALK1,
	//# Generic talk anim
	BOTH_TALK2,
	//# Generic talk anim
	BOTH_TALKCOMM1START,
	//# Start talking into a comm link
	BOTH_TALKCOMM1,
	//# Talking into a comm link
	BOTH_TALKCOMM1STOP,
	//# Stop talking into a comm link
	BOTH_TALKGESTURE1,
	//# Generic talk anim

	BOTH_HEADTILTLSTART,
	//# Head tilt to left
	BOTH_HEADTILTLSTOP,
	//# Head tilt to left
	BOTH_HEADTILTRSTART,
	//# Head tilt to right
	BOTH_HEADTILTRSTOP,
	//# Head tilt to right
	BOTH_HEADNOD,
	//# Head shake YES
	BOTH_HEADSHAKE,
	//# Head shake NO
	BOTH_SIT2HEADTILTLSTART,
	//# Head tilt to left from seated position 2
	BOTH_SIT2HEADTILTLSTOP,
	//# Head tilt to left from seated position 2

	BOTH_REACH1START,
	//# Monmothma reaching for crystal
	BOTH_REACH1STOP,
	//# Monmothma reaching for crystal

	BOTH_COME_ON1,
	//# Jan gesturing to Kyle (cin #32a)
	BOTH_STEADYSELF1,
	//# Jan trying to keep footing (cin #32a)
	BOTH_STEADYSELF1END,
	//# Return hands to side from STEADSELF1 Kyle (cin#5)
	BOTH_SILENCEGESTURE1,
	//# Luke silencing Kyle with a raised hand (cin #37)
	BOTH_REACHFORSABER1,
	//# Luke holding hand out for Kyle's saber (cin #37)
	BOTH_SABERKILLER1,
	//# Tavion about to strike Jan with saber (cin #9)
	BOTH_SABERKILLEE1,
	//# Jan about to be struck by Tavion with saber (cin #9)
	BOTH_HUGGER1,
	//# Kyle hugging Jan (cin #29)
	BOTH_HUGGERSTOP1,
	//# Kyle stop hugging Jan but don't let her go (cin #29)
	BOTH_HUGGEE1,
	//# Jan being hugged (cin #29)
	BOTH_HUGGEESTOP1,
	//# Jan stop being hugged but don't let go (cin #29)

	BOTH_SABERTHROW1START,
	//# Desann throwing his light saber (cin #26)
	BOTH_SABERTHROW1STOP,
	//# Desann throwing his light saber (cin #26)
	BOTH_SABERTHROW2START,
	//# Kyle throwing his light saber (cin #32)
	BOTH_SABERTHROW2STOP,
	//# Kyle throwing his light saber (cin #32)

	//# #sep BOTH_ SITTING/CROUCHING
	BOTH_SIT1,
	//# Normal chair sit.
	BOTH_SIT2,
	//# Lotus position.
	BOTH_SIT3,
	//# Sitting in tired position, elbows on knees

	BOTH_SIT2TOSTAND5,
	//# Transition from sit 2 to stand 5
	BOTH_STAND5TOSIT2,
	//# Transition from stand 5 to sit 2
	BOTH_SIT2TOSIT4,
	//# Trans from sit2 to sit4 (cin #12) Luke leaning back from lotus position.
	BOTH_SIT3TOSTAND5,
	//# transition from sit 3 to stand 5

	BOTH_CROUCH1,
	//# Transition from standing to crouch
	BOTH_CROUCH1IDLE,
	//# Crouching idle
	BOTH_CROUCH1WALK,
	//# Walking while crouched
	BOTH_CROUCH1WALKBACK,
	//# Walking while crouched
	BOTH_UNCROUCH1,
	//# Transition from crouch to standing
	BOTH_CROUCH2TOSTAND1,
	//# going from crouch2 to stand1
	BOTH_CROUCH3,
	//# Desann crouching down to Kyle (cin 9)
	BOTH_UNCROUCH3,
	//# Desann uncrouching down to Kyle (cin 9)
	BOTH_CROUCH4,
	//# Slower version of crouch1 for cinematics
	BOTH_UNCROUCH4,
	//# Slower version of uncrouch1 for cinematics

	BOTH_CROUCHDODGE,
	//# Transition from standing to crouch

	BOTH_GUNSIT1,
	//# sitting on an emplaced gun.

	// Swoop Vehicle animations.
	//* #sep BOTH_ SWOOP ANIMS
	BOTH_VS_MOUNT_L,
	//# Mount from left
	BOTH_VS_DISMOUNT_L,
	//# Dismount to left
	BOTH_VS_MOUNT_R,
	//# Mount from  right (symmetry)
	BOTH_VS_DISMOUNT_R,
	//# DISMOUNT TO  RIGHT (SYMMETRY)

	BOTH_VS_MOUNTJUMP_L,
	//#
	BOTH_VS_MOUNTTHROW,
	//# Land on an occupied vehicle & throw off current pilot
	BOTH_VS_MOUNTTHROW_L,
	//# Land on an occupied vehicle & throw off current pilot
	BOTH_VS_MOUNTTHROW_R,
	//# Land on an occupied vehicle & throw off current pilot
	BOTH_VS_MOUNTTHROWEE,
	//# Current pilot getting thrown off by another guy

	BOTH_VS_LOOKLEFT,
	//# Turn & Look behind and to the left (no weapon)
	BOTH_VS_LOOKRIGHT,
	//# Turn & Look behind and to the right (no weapon)

	BOTH_VS_TURBO,
	//# Hit The Turbo Button

	BOTH_VS_REV,
	//# Player looks back as swoop reverses

	BOTH_VS_AIR,
	//# Player stands up when swoop is airborn
	BOTH_VS_AIR_G,
	//# "" with Gun
	BOTH_VS_AIR_SL,
	//# "" with Saber Left
	BOTH_VS_AIR_SR,
	//# "" with Saber Right

	BOTH_VS_LAND,
	//# Player bounces down when swoop lands
	BOTH_VS_LAND_G,
	//#  "" with Gun
	BOTH_VS_LAND_SL,
	//#  "" with Saber Left
	BOTH_VS_LAND_SR,
	//#  "" with Saber Right

	BOTH_VS_IDLE,
	//# Sit
	BOTH_VS_IDLE_G,
	//# Sit (gun)
	BOTH_VS_IDLE_SL,
	//# Sit (saber left)
	BOTH_VS_IDLE_SR,
	//# Sit (saber right)

	BOTH_VS_LEANL,
	//# Lean left
	BOTH_VS_LEANL_G,
	//# Lean left (gun)
	BOTH_VS_LEANL_SL,
	//# Lean left (saber left)
	BOTH_VS_LEANL_SR,
	//# Lean left (saber right)

	BOTH_VS_LEANR,
	//# Lean right
	BOTH_VS_LEANR_G,
	//# Lean right (gun)
	BOTH_VS_LEANR_SL,
	//# Lean right (saber left)
	BOTH_VS_LEANR_SR,
	//# Lean right (saber right)

	BOTH_VS_ATL_S,
	//# Attack left with saber
	BOTH_VS_ATR_S,
	//# Attack right with saber
	BOTH_VS_ATR_TO_L_S,
	//# Attack toss saber from right to left hand
	BOTH_VS_ATL_TO_R_S,
	//# Attack toss saber from left to right hand
	BOTH_VS_ATR_G,
	//# Attack right with gun (90)
	BOTH_VS_ATL_G,
	//# Attack left with gun (90)
	BOTH_VS_ATF_G,
	//# Attack forward with gun

	BOTH_VS_PAIN1,
	//# Pain

	// Added 12/04/02 by Aurelio.
	//* #sep BOTH_ TAUNTAUN ANIMS
	BOTH_VT_MOUNT_L,
	//# Mount from left
	BOTH_VT_MOUNT_R,
	//# Mount from right
	BOTH_VT_MOUNT_B,
	//# Mount from air, behind
	BOTH_VT_DISMOUNT,
	//# Dismount for tauntaun
	BOTH_VT_DISMOUNT_L,
	//# Dismount to tauntauns left
	BOTH_VT_DISMOUNT_R,
	//# Dismount to tauntauns right (symmetry)

	BOTH_VT_WALK_FWD,
	//# Walk forward
	BOTH_VT_WALK_REV,
	//# Walk backward
	BOTH_VT_WALK_FWD_L,
	//# walk lean left
	BOTH_VT_WALK_FWD_R,
	//# Walk lean right
	BOTH_VT_RUN_FWD,
	//# Run forward
	BOTH_VT_RUN_REV,
	//# Look backwards while running (not weapon specific)
	BOTH_VT_RUN_FWD_L,
	//# Run lean left
	BOTH_VT_RUN_FWD_R,
	//# Run lean right

	BOTH_VT_SLIDEF,
	//# Tauntaun slides forward with abrupt stop
	BOTH_VT_AIR,
	//# Tauntaun jump
	BOTH_VT_ATB,
	//# Tauntaun tail swipe
	BOTH_VT_PAIN1,
	//# Pain
	BOTH_VT_DEATH1,
	//# Die
	BOTH_VT_STAND,
	//# Stand still and breath
	BOTH_VT_BUCK,
	//# Tauntaun bucking loop animation

	BOTH_VT_LAND,
	//# Player bounces down when tauntaun lands
	BOTH_VT_TURBO,
	//# Hit The Turbo Button
	BOTH_VT_IDLE_SL,
	//# Sit (saber left)
	BOTH_VT_IDLE_SR,
	//# Sit (saber right)

	BOTH_VT_IDLE,
	//# Sit with no weapon selected
	BOTH_VT_IDLE1,
	//# Sit with no weapon selected
	BOTH_VT_IDLE_S,
	//# Sit with saber selected
	BOTH_VT_IDLE_G,
	//# Sit with gun selected
	BOTH_VT_IDLE_T,
	//# Sit with thermal grenade selected

	BOTH_VT_ATL_S,
	//# Attack left with saber
	BOTH_VT_ATR_S,
	//# Attack right with saber
	BOTH_VT_ATR_TO_L_S,
	//# Attack toss saber from right to left hand
	BOTH_VT_ATL_TO_R_S,
	//# Attack toss saber from left to right hand
	BOTH_VT_ATR_G,
	//# Attack right with gun (90)
	BOTH_VT_ATL_G,
	//# Attack left with gun (90)
	BOTH_VT_ATF_G,
	//# Attack forward with gun

	// Added 2/26/02 by Aurelio.
	//* #sep BOTH_ FIGHTER ANIMS
	BOTH_GEARS_OPEN,
	BOTH_GEARS_CLOSE,
	BOTH_WINGS_OPEN,
	BOTH_WINGS_CLOSE,

	BOTH_DEATH14_UNGRIP,
	//# Desann's end death (cin #35)
	BOTH_DEATH14_SITUP,
	//# Tavion sitting up after having been thrown (cin #23)
	BOTH_KNEES1,
	//# Tavion on her knees
	BOTH_KNEES2,
	//# Tavion on her knees looking down
	BOTH_KNEES2TO1,
	//# Transition of KNEES2 to KNEES1

	//# #sep BOTH_ MOVING
	BOTH_WALK1,
	//# Normal walk
	BOTH_WALK2,
	//# Normal walk
	BOTH_WALK_STAFF,
	//# Walk with saberstaff turned on
	BOTH_WALK_STAFF_AMD,
	//# Walk with saberstaff turned on
	BOTH_WALKBACK_STAFF,
	//# Walk backwards with saberstaff turned on
	BOTH_WALK_DUAL,
	BOTH_WALK_DUAL_AMD,
	//# Walk with dual turned on
	BOTH_WALKBACK_DUAL,
	//# Walk backwards with dual turned on
	BOTH_WALK5,
	//# Tavion taunting Kyle (cin 22)
	BOTH_WALK6,
	//# Slow walk for Luke (cin 12)
	BOTH_WALK7,
	//# Fast walk
	BOTH_RUN1,
	//# Full run
	BOTH_RUN1START,
	//# Start into full run1
	BOTH_RUN1STOP,
	//# Stop from full run1
	BOTH_RUN2,
	//# Full run
	BOTH_RUN1TORUN2,
	//# Wampa run anim transition
	BOTH_RUN2TORUN1,
	//# Wampa run anim transition
	BOTH_RUN4,
	//# Jawa Run
	BOTH_RUN_STAFF,
	//# Run with saberstaff turned on
	BOTH_RUNBACK_STAFF,
	//# Run backwards with saberstaff turned on
	BOTH_RUN_DUAL,
	//# Run with dual turned on
	BOTH_RUNBACK_DUAL,
	//# Run backwards with dual turned on
	BOTH_STRAFE_LEFT1,
	//# Sidestep left, should loop
	BOTH_STRAFE_RIGHT1,
	//# Sidestep right, should loop
	BOTH_RUNSTRAFE_LEFT1,
	//# Sidestep left, should loop
	BOTH_RUNSTRAFE_RIGHT1,
	//# Sidestep right, should loop
	BOTH_TURN_LEFT1,
	//# Turn left, should loop
	BOTH_TURN_RIGHT1,
	//# Turn right, should loop
	BOTH_TURNSTAND1,
	//# Turn from STAND1 position
	BOTH_TURNSTAND2,
	//# Turn from STAND2 position
	BOTH_TURNSTAND3,
	//# Turn from STAND3 position
	BOTH_TURNSTAND4,
	//# Turn from STAND4 position
	BOTH_TURNSTAND5,
	//# Turn from STAND5 position
	BOTH_TURNCROUCH1,
	//# Turn from CROUCH1 position

	BOTH_WALKBACK1,
	//# Walk1 backwards
	BOTH_WALKBACK2,
	//# Walk2 backwards
	BOTH_RUNBACK1,
	//# Run1 backwards
	BOTH_RUNBACK2,
	//# Run1 backwards
	BOTH_WALKBACK1_BLASTER,

	//# #sep BOTH_ JUMPING
	BOTH_JUMP1,
	//# Jump - wind-up and leave ground
	BOTH_JUMP2,
	//# Jump - wind-up and leave ground
	BOTH_INAIR1,
	//# In air loop (from jump)
	BOTH_LAND1,
	//# Landing (from in air loop)
	BOTH_LAND2,
	//# Landing Hard (from a great height)

	BOTH_JUMPBACK1,
	//# Jump backwards - wind-up and leave ground
	BOTH_INAIRBACK1,
	//# In air loop (from jump back)
	BOTH_LANDBACK1,
	//# Landing backwards(from in air loop)

	BOTH_JUMPLEFT1,
	//# Jump left - wind-up and leave ground
	BOTH_INAIRLEFT1,
	//# In air loop (from jump left)
	BOTH_LANDLEFT1,
	//# Landing left(from in air loop)

	BOTH_JUMPRIGHT1,
	//# Jump right - wind-up and leave ground
	BOTH_INAIRRIGHT1,
	//# In air loop (from jump right)
	BOTH_LANDRIGHT1,
	//# Landing right(from in air loop)

	BOTH_FORCEJUMP1,
	//# Jump - wind-up and leave ground
	BOTH_FORCEJUMP2,
	//# Jump - wind-up and leave ground
	BOTH_FORCEINAIR1,
	//# In air loop (from jump)
	BOTH_FORCELAND1,
	//# Landing (from in air loop)

	BOTH_FORCEJUMPBACK1,
	//# Jump backwards - wind-up and leave ground
	BOTH_FORCEINAIRBACK1,
	//# In air loop (from jump back)
	BOTH_FORCELANDBACK1,
	//# Landing backwards(from in air loop)

	BOTH_FORCEJUMPLEFT1,
	//# Jump left - wind-up and leave ground
	BOTH_FORCEINAIRLEFT1,
	//# In air loop (from jump left)
	BOTH_FORCELANDLEFT1,
	//# Landing left(from in air loop)

	BOTH_FORCEJUMPRIGHT1,
	//# Jump right - wind-up and leave ground
	BOTH_FORCEINAIRRIGHT1,
	//# In air loop (from jump right)
	BOTH_FORCELANDRIGHT1,
	//# Landing right(from in air loop)
	//# #sep BOTH_ ACROBATICS
	BOTH_FLIP_F,
	//# Flip forward
	BOTH_FLIP_B,
	//# Flip backwards
	BOTH_FLIP_L,
	//# Flip left
	BOTH_FLIP_R,
	//# Flip right

	BOTH_ROLL_F,
	//# Roll forward
	BOTH_ROLL_B,
	//# Roll backward
	BOTH_ROLL_L,
	//# Roll left
	BOTH_ROLL_R,
	//# Roll right

	BOTH_HOP_F,
	//# quickstep forward
	BOTH_HOP_B,
	//# quickstep backwards
	BOTH_HOP_L,
	//# quickstep left
	BOTH_HOP_R,
	//# quickstep right

	BOTH_DODGE_FL,
	//# lean-dodge forward left
	BOTH_DODGE_FR,
	//# lean-dodge forward right
	BOTH_DODGE_BL,
	//# lean-dodge backwards left
	BOTH_DODGE_BR,
	//# lean-dodge backwards right
	BOTH_DODGE_L,
	//# lean-dodge left
	BOTH_DODGE_R,
	//# lean-dodge right
	BOTH_DODGE_HOLD_FL,
	//# lean-dodge pose forward left
	BOTH_DODGE_HOLD_FR,
	//# lean-dodge pose forward right
	BOTH_DODGE_HOLD_BL,
	//# lean-dodge pose backwards left
	BOTH_DODGE_HOLD_BR,
	//# lean-dodge pose backwards right
	BOTH_DODGE_HOLD_L,
	//# lean-dodge pose left
	BOTH_DODGE_HOLD_R,
	//# lean-dodge pose right

	BOTH_BLOCK_FL,
	//# lean-dodge forward left
	BOTH_BLOCK_FR,
	//# lean-dodge forward right
	BOTH_BLOCK_BL,
	//# lean-dodge backwards left
	BOTH_BLOCK_BR,
	//# lean-dodge backwards right
	BOTH_BLOCK_L,
	//# lean-dodge left
	BOTH_BLOCK_R,
	//# lean-dodge right
	BOTH_BLOCK_HOLD_FL,
	//# lean-dodge pose forward left
	BOTH_BLOCK_HOLD_FR,
	//# lean-dodge pose forward right
	BOTH_BLOCK_HOLD_BL,
	//# lean-dodge pose backwards left
	BOTH_BLOCK_HOLD_BR,
	//# lean-dodge pose backwards right
	BOTH_BLOCK_HOLD_L,
	//# lean-dodge pose left
	BOTH_BLOCK_HOLD_R,
	//# lean-dodge pose right

	BOTH_BLOCK_L_DUAL,
	BOTH_BLOCK_R_DUAL,
	BOTH_BLOCK_HOLD_L_DUAL,
	BOTH_BLOCK_HOLD_R_DUAL,

	BOTH_BLOCK_L_STAFF,
	BOTH_BLOCK_R_STAFF,
	BOTH_BLOCK_HOLD_L_STAFF,
	BOTH_BLOCK_HOLD_R_STAFF,

	BOTH_BLOCK_BACK_R,
	BOTH_BLOCK_BACK_L,
	BOTH_BLOCK_BACK_HOLD_R,
	BOTH_BLOCK_BACK_HOLD_L,

	BOTH_BLOCKATTACK_LEFT,
	BOTH_BLOCKATTACK_RIGHT,

	//MP taunt anims
	BOTH_ENGAGETAUNT,
	BOTH_BOW,
	BOTH_MEDITATE,
	BOTH_MEDITATE_END,
	BOTH_SHOWOFF_FAST,
	BOTH_SHOWOFF_MEDIUM,
	BOTH_SHOWOFF_STRONG,
	BOTH_SHOWOFF_DUAL,
	BOTH_SHOWOFF_STAFF,
	BOTH_VICTORY_FAST,
	BOTH_VICTORY_MEDIUM,
	BOTH_VICTORY_STRONG,
	BOTH_VICTORY_DUAL,
	BOTH_VICTORY_STAFF,
	//other saber/acro anims
	BOTH_ARIAL_LEFT,
	//#
	BOTH_ARIAL_RIGHT,
	//#
	BOTH_CARTWHEEL_LEFT,
	//#
	BOTH_CARTWHEEL_RIGHT,
	//#
	BOTH_FLIP_LEFT,
	//#
	BOTH_FLIP_BACK1,
	//#
	BOTH_FLIP_BACK2,
	//#
	BOTH_FLIP_BACK3,
	//#
	BOTH_BUTTERFLY_LEFT,
	//#
	BOTH_BUTTERFLY_RIGHT,
	//#
	BOTH_WALL_RUN_RIGHT,
	//#
	BOTH_WALL_RUN_RIGHT_FLIP,
	//#
	BOTH_WALL_RUN_RIGHT_STOP,
	//#
	BOTH_WALL_RUN_LEFT,
	//#
	BOTH_WALL_RUN_LEFT_FLIP,
	//#
	BOTH_WALL_RUN_LEFT_STOP,
	//#
	BOTH_WALL_FLIP_RIGHT,
	//#
	BOTH_WALL_FLIP_LEFT,
	//#
	BOTH_KNOCKDOWN1,
	//# knocked backwards
	BOTH_KNOCKDOWN2,
	//# knocked backwards hard
	BOTH_KNOCKDOWN3,
	//#	knocked forwards
	BOTH_KNOCKDOWN4,
	//# knocked backwards from crouch
	BOTH_KNOCKDOWN5,
	//# dupe of 3 - will be removed
	BOTH_GETUP1,
	//#
	BOTH_GETUP2,
	//#
	BOTH_GETUP3,
	//#
	BOTH_GETUP4,
	//#
	BOTH_GETUP5,
	//#
	BOTH_GETUP_CROUCH_F1,
	//#
	BOTH_GETUP_CROUCH_B1,
	//#
	BOTH_FORCE_GETUP_F1,
	//#
	BOTH_FORCE_GETUP_F2,
	//#
	BOTH_FORCE_GETUP_B1,
	//#
	BOTH_FORCE_GETUP_B2,
	//#
	BOTH_FORCE_GETUP_B3,
	//#
	BOTH_FORCE_GETUP_B4,
	//#
	BOTH_FORCE_GETUP_B5,
	//#
	BOTH_FORCE_GETUP_B6,
	//#
	BOTH_GETUP_BROLL_B,
	//#
	BOTH_GETUP_BROLL_F,
	//#
	BOTH_GETUP_BROLL_L,
	//#
	BOTH_GETUP_BROLL_R,
	//#
	BOTH_GETUP_FROLL_B,
	//#
	BOTH_GETUP_FROLL_F,
	//#
	BOTH_GETUP_FROLL_L,
	//#
	BOTH_GETUP_FROLL_R,
	//#
	BOTH_WALL_FLIP_BACK1,
	//#
	BOTH_WALL_FLIP_BACK2,
	//#
	BOTH_SPIN1,
	//#
	BOTH_CEILING_CLING,
	//# clinging to ceiling
	BOTH_CEILING_DROP,
	//# dropping from ceiling cling

	//TESTING
	BOTH_FJSS_TR_BL,
	//# jump spin slash tr to bl
	BOTH_FJSS_TL_BR,
	//# jump spin slash bl to tr
	BOTH_RIGHTHANDCHOPPEDOFF,
	//#
	BOTH_DEFLECTSLASH__R__L_FIN,
	//#
	BOTH_BASHED1,
	//#
	BOTH_ARIAL_F1,
	//#
	BOTH_BUTTERFLY_FR1,
	//#
	BOTH_BUTTERFLY_FL1,
	//#

	//NEW SABER/JEDI/FORCE ANIMS
	BOTH_BACK_FLIP_UP,
	//# back flip up Bonus Animation!!!!
	BOTH_LOSE_SABER,
	//# player losing saber (pulled from hand by force pull 4 - Kyle?)
	BOTH_STAFF_TAUNT,
	//# taunt saberstaff
	BOTH_DUAL_TAUNT,
	//# taunt dual
	BOTH_A6_FB,
	//# dual attack front/back
	BOTH_A6_LR,
	//# dual attack left/right
	BOTH_A7_HILT,
	//# saber knock (alt + stand still)
	//Alora
	BOTH_ALORA_SPIN_MD2,
	//#jump spin attack	death ballet
	BOTH_ALORA_FLIP_1_MD2,
	//# gymnast move 1
	BOTH_ALORA_FLIP_2_MD2,
	//# gymnast move 2
	BOTH_ALORA_FLIP_3_MD2,
	//# gymnast move3
	BOTH_ALORA_FLIP_B_MD2,
	//# gymnast move back
	BOTH_ALORA_SPIN_THROW_MD2,
	//# dual saber throw
	BOTH_ALORA_SPIN_SLASH_MD2,
	//# spin slash	special bonus animation!! :)
	BOTH_ALORA_TAUNT_MD2,
	//# special taunt
	BOTH_ALORA_SPIN,
	//#jump spin attack	death ballet
	BOTH_ALORA_FLIP_1,
	//# gymnast move 1
	BOTH_ALORA_FLIP_2,
	//# gymnast move 2
	BOTH_ALORA_FLIP_3,
	//# gymnast move3
	BOTH_ALORA_FLIP_B,
	//# gymnast move back
	BOTH_ALORA_SPIN_THROW,
	//# dual saber throw
	BOTH_ALORA_SPIN_SLASH,
	//# spin slash	special bonus animation!! :)
	BOTH_ALORA_TAUNT,
	//# special taunt
	//Rosh (Kothos battle)
	BOTH_ROSH_PAIN,
	//# hurt animation (exhausted)
	BOTH_ROSH_HEAL,
	//# healed/rejuvenated
	//Tavion
	BOTH_TAVION_SCEPTERGROUND,
	//# stabbing ground with sith sword shoots electricity everywhere
	BOTH_TAVION_SWORDPOWER,
	//# Tavion doing the He-Man(tm) thing
	BOTH_SCEPTER_START,
	//#Point scepter and attack start
	BOTH_SCEPTER_HOLD,
	//#Point scepter and attack hold
	BOTH_SCEPTER_STOP,
	//#Point scepter and attack stop
	//Kyle Boss
	BOTH_KYLE_GRAB,
	//# grab
	BOTH_KYLE_MISS,
	//# miss
	BOTH_KYLE_PA_1,
	//# hold 1
	BOTH_PLAYER_PA_1,
	//# player getting held 1
	BOTH_KYLE_PA_2,
	//# hold 2
	BOTH_PLAYER_PA_2,
	//# player getting held 2
	BOTH_PLAYER_PA_FLY,
	//# player getting knocked back from punch at end of hold 1
	BOTH_KYLE_PA_3,
	//# hold 3
	BOTH_PLAYER_PA_3,
	//# player getting held 3
	BOTH_PLAYER_PA_3_FLY,
	//# player getting thrown at end of hold 3
	//Rancor
	BOTH_BUCK_RIDER,
	//# Rancor bucks when someone is on him
	//WAMPA Grabbing enemy
	BOTH_HOLD_START,
	//#
	BOTH_HOLD_MISS,
	//#
	BOTH_HOLD_IDLE,
	//#
	BOTH_HOLD_END,
	//#
	BOTH_HOLD_ATTACK,
	//#
	BOTH_HOLD_SNIFF,
	//# Sniff the guy you're holding
	BOTH_HOLD_DROP,
	//# just drop 'em
	//BEING GRABBED BY WAMPA
	BOTH_GRABBED,
	//#
	BOTH_RELEASED,
	//#
	BOTH_HANG_IDLE,
	//#
	BOTH_HANG_ATTACK,
	//#
	BOTH_HANG_PAIN,
	//#

	//# #sep BOTH_ MISC MOVEMENT
	BOTH_HIT1,
	//# Kyle hit by crate in cin #9
	BOTH_LADDER_UP1,
	//# Climbing up a ladder with rungs at 16 unit intervals
	BOTH_LADDER_DWN1,
	//# Climbing down a ladder with rungs at 16 unit intervals
	BOTH_LADDER_IDLE,
	//#	Just sitting on the ladder

	//# #sep BOTH_ FLYING IDLE
	BOTH_FLY_SHIELDED,
	//# For sentry droid, shields in

	//# #sep BOTH_ SWIMMING
	BOTH_SWIM_IDLE1,
	//# Swimming Idle 1
	BOTH_SWIMFORWARD,
	//# Swim forward loop
	BOTH_SWIMBACKWARD,
	//# Swim backward loop

	//# #sep BOTH_ LYING
	BOTH_SLEEP1,
	//# laying on back-rknee up-rhand on torso
	BOTH_SLEEP6START,
	//# Kyle leaning back to sleep (cin 20)
	BOTH_SLEEP6STOP,
	//# Kyle waking up and shaking his head (cin 21)
	BOTH_SLEEP1GETUP,
	//# alarmed and getting up out of sleep1 pose to stand
	BOTH_SLEEP1GETUP2,
	//#

	BOTH_CHOKE1START,
	//# tavion in force grip choke
	BOTH_CHOKE1STARTHOLD,
	//# loop of tavion in force grip choke
	BOTH_CHOKE1,
	//# tavion in force grip choke

	BOTH_CHOKE2,
	//# tavion recovering from force grip choke
	BOTH_CHOKE3,
	//# left-handed choke (for people still holding a weapon)

	//# #sep BOTH_ HUNTER-SEEKER BOT-SPECIFIC
	BOTH_POWERUP1,
	//# Wakes up

	BOTH_TURNON,
	//# Protocol Droid wakes up
	BOTH_TURNOFF,
	//# Protocol Droid shuts off

	BOTH_BUTTON1,
	//# Single button push with right hand
	BOTH_BUTTON2,
	//# Single button push with left finger
	BOTH_BUTTON_HOLD,
	//# Single button hold with left hand
	BOTH_BUTTON_RELEASE,
	//# Single button release with left hand

	//# JEDI-SPECIFIC
	//# #sep BOTH_ FORCE ANIMS
	BOTH_RESISTPUSH,
	//# plant yourself to resist force push/pulls.
	BOTH_FORCEPUSH,
	//# Use off-hand to do force power.
	BOTH_FORCEPULL,
	//# Use off-hand to do force power.
	BOTH_MINDTRICK1,
	//# Use off-hand to do mind trick
	BOTH_MINDTRICK2,
	//# Use off-hand to do distraction
	BOTH_FORCELIGHTNING,
	//# Use off-hand to do lightning
	BOTH_FORCELIGHTNING_START,
	//# Use off-hand to do lightning - start
	BOTH_FORCELIGHTNING_HOLD,
	//# Use off-hand to do lightning - hold
	BOTH_FORCELIGHTNING_RELEASE,
	//# Use off-hand to do lightning - release
	BOTH_FORCEHEAL_START,
	//# Healing meditation pose start
	BOTH_FORCEHEAL_STOP,
	//# Healing meditation pose end
	BOTH_FORCEHEAL_QUICK,
	//# Healing meditation gesture
	BOTH_SABERPULL,
	//# Use off-hand to do force power.
	BOTH_FORCEGRIP1,
	//# force-gripping (no anim?)
	BOTH_FORCEGRIP3,
	//# force-gripping (right hand)
	BOTH_FORCEGRIP3THROW,
	//# throwing while force-gripping (right hand)
	BOTH_FORCEGRIP_HOLD,
	//# Use off-hand to do grip - hold
	BOTH_FORCEGRIP_RELEASE,
	//# Use off-hand to do grip - release
	BOTH_TOSS1,
	//# throwing to left after force gripping
	BOTH_TOSS2,
	//# throwing to right after force gripping
	//NEW force anims for JKA:
	BOTH_FORCE_RAGE,
	BOTH_FORCE_2HANDEDLIGHTNING,
	BOTH_FORCE_2HANDEDLIGHTNING_START,
	BOTH_FORCE_2HANDEDLIGHTNING_HOLD,
	BOTH_FORCE_2HANDEDLIGHTNING_RELEASE,
	BOTH_FORCE_DRAIN,
	BOTH_FORCE_DRAIN_START,
	BOTH_FORCE_DRAIN_HOLD,
	BOTH_FORCE_DRAIN_RELEASE,
	BOTH_FORCE_DRAIN_GRAB_START,
	BOTH_FORCE_DRAIN_GRAB_HOLD,
	BOTH_FORCE_DRAIN_GRAB_HOLD_OLD,
	BOTH_FORCE_DRAIN_GRAB_END,
	BOTH_FORCE_DRAIN_GRABBED,
	BOTH_FORCE_ABSORB,
	BOTH_FORCE_ABSORB_START,
	BOTH_FORCE_ABSORB_END,
	BOTH_FORCE_PROTECT,
	BOTH_FORCE_PROTECT_FAST,

	BOTH_WIND,

	BOTH_STAND_TO_KNEEL,
	BOTH_KNEEL_TO_STAND,
	BOTH_KNEELATTACK,

	BOTH_TUSKENATTACK1,
	BOTH_TUSKENATTACK2,
	BOTH_TUSKENATTACK3,
	BOTH_TUSKENLUNGE1,
	BOTH_TUSKENTAUNT1,

	BOTH_COWER1_START,
	//# cower start
	BOTH_COWER1,
	//# cower loop
	BOTH_COWER1_STOP,
	//# cower stop
	BOTH_SONICPAIN_START,
	BOTH_SONICPAIN_HOLD,
	BOTH_SONICPAIN_END,

	//new anim slots per Jarrod's request
	BOTH_STAND10,
	BOTH_STAND10_TALK1,
	BOTH_STAND10_TALK2,
	BOTH_STAND10TOSTAND1,

	BOTH_STAND1_TALK1,
	BOTH_STAND1_TALK2,
	BOTH_STAND1_TALK3,

	BOTH_SIT4,
	BOTH_SIT5,
	BOTH_SIT5_TALK1,
	BOTH_SIT5_TALK2,
	BOTH_SIT5_TALK3,

	BOTH_SIT6,
	BOTH_SIT7,

	//=================================================
	//ANIMS IN WHICH ONLY THE UPPER OBJECTS ARE IN MD3
	//=================================================
	//# #sep TORSO_ WEAPON-RELATED
	TORSO_DROPWEAP1,
	//# Put weapon away
	TORSO_DROPWEAP4,
	//# Put weapon away
	TORSO_RAISEWEAP1,
	//# Draw Weapon
	TORSO_RAISEWEAP4,
	//# Draw Weapon
	TORSO_WEAPONREADY1,
	//# Ready to fire stun baton
	TORSO_WEAPONREADY2,
	//# Ready to fire one-handed blaster pistol
	TORSO_WEAPONREADY3,
	//# Ready to fire blaster rifle
	TORSO_WEAPONREADY4,
	//# Ready to fire sniper rifle
	TORSO_WEAPONREADY10,
	//# Ready to fire thermal det
	TORSO_WEAPONIDLE2,
	//# Holding one-handed blaster
	TORSO_WEAPONIDLE3,
	//# Holding blaster rifle
	TORSO_WEAPONIDLE4,
	//# Holding sniper rifle
	TORSO_WEAPONIDLE10,
	//# Holding thermal det

	//# #sep TORSO_ MISC
	TORSO_SURRENDER_START,
	//# arms up
	TORSO_SURRENDER_STOP,
	//# arms back down

	TORSO_CHOKING1,
	//# TEMP

	TORSO_HANDSIGNAL1,
	TORSO_HANDSIGNAL2,
	TORSO_HANDSIGNAL3,
	TORSO_HANDSIGNAL4,
	TORSO_HANDSIGNAL5,

	//=================================================
	//ANIMS IN WHICH ONLY THE LOWER OBJECTS ARE IN MD3
	//=================================================
	//# #sep Legs-only anims
	LEGS_TURN1,
	//# What legs do when you turn your lower body to match your upper body facing
	LEGS_TURN2,
	//# Leg turning from stand2
	LEGS_LEAN_LEFT1,
	//# Lean left
	LEGS_LEAN_RIGHT1,
	//# Lean Right
	LEGS_CHOKING1,
	//# TEMP
	LEGS_LEFTUP1,
	//# On a slope with left foot 4 higher than right
	LEGS_LEFTUP2,
	//# On a slope with left foot 8 higher than right
	LEGS_LEFTUP3,
	//# On a slope with left foot 12 higher than right
	LEGS_LEFTUP4,
	//# On a slope with left foot 16 higher than right
	LEGS_LEFTUP5,
	//# On a slope with left foot 20 higher than right
	LEGS_RIGHTUP1,
	//# On a slope with RIGHT foot 4 higher than left
	LEGS_RIGHTUP2,
	//# On a slope with RIGHT foot 8 higher than left
	LEGS_RIGHTUP3,
	//# On a slope with RIGHT foot 12 higher than left
	LEGS_RIGHTUP4,
	//# On a slope with RIGHT foot 16 higher than left
	LEGS_RIGHTUP5,
	//# On a slope with RIGHT foot 20 higher than left
	LEGS_S1_LUP1,
	LEGS_S1_LUP2,
	LEGS_S1_LUP3,
	LEGS_S1_LUP4,
	LEGS_S1_LUP5,
	LEGS_S1_RUP1,
	LEGS_S1_RUP2,
	LEGS_S1_RUP3,
	LEGS_S1_RUP4,
	LEGS_S1_RUP5,
	LEGS_S3_LUP1,
	LEGS_S3_LUP2,
	LEGS_S3_LUP3,
	LEGS_S3_LUP4,
	LEGS_S3_LUP5,
	LEGS_S3_RUP1,
	LEGS_S3_RUP2,
	LEGS_S3_RUP3,
	LEGS_S3_RUP4,
	LEGS_S3_RUP5,
	LEGS_S4_LUP1,
	LEGS_S4_LUP2,
	LEGS_S4_LUP3,
	LEGS_S4_LUP4,
	LEGS_S4_LUP5,
	LEGS_S4_RUP1,
	LEGS_S4_RUP2,
	LEGS_S4_RUP3,
	LEGS_S4_RUP4,
	LEGS_S4_RUP5,
	LEGS_S5_LUP1,
	LEGS_S5_LUP2,
	LEGS_S5_LUP3,
	LEGS_S5_LUP4,
	LEGS_S5_LUP5,
	LEGS_S5_RUP1,
	LEGS_S5_RUP2,
	LEGS_S5_RUP3,
	LEGS_S5_RUP4,
	LEGS_S5_RUP5,
	LEGS_S6_LUP1,
	LEGS_S6_LUP2,
	LEGS_S6_LUP3,
	LEGS_S6_LUP4,
	LEGS_S6_LUP5,
	LEGS_S6_RUP1,
	LEGS_S6_RUP2,
	LEGS_S6_RUP3,
	LEGS_S6_RUP4,
	LEGS_S6_RUP5,
	LEGS_S7_LUP1,
	LEGS_S7_LUP2,
	LEGS_S7_LUP3,
	LEGS_S7_LUP4,
	LEGS_S7_LUP5,
	LEGS_S7_RUP1,
	LEGS_S7_RUP2,
	LEGS_S7_RUP3,
	LEGS_S7_RUP4,
	LEGS_S7_RUP5,

	//New anim as per Jarrod's request
	LEGS_TURN180,

	//======================================================
	//cinematic anims
	//======================================================
	BOTH_CIN_1,
	//# Level specific cinematic 1
	BOTH_CIN_2,
	//# Level specific cinematic 2
	BOTH_CIN_3,
	//# Level specific cinematic 3
	BOTH_CIN_4,
	//# Level specific cinematic 4
	BOTH_CIN_5,
	//# Level specific cinematic 5
	BOTH_CIN_6,
	//# Level specific cinematic 6
	BOTH_CIN_7,
	//# Level specific cinematic 7
	BOTH_CIN_8,
	//# Level specific cinematic 8
	BOTH_CIN_9,
	//# Level specific cinematic 9
	BOTH_CIN_10,
	//# Level specific cinematic 10
	BOTH_CIN_11,
	//# Level specific cinematic 11
	BOTH_CIN_12,
	//# Level specific cinematic 12
	BOTH_CIN_13,
	//# Level specific cinematic 13
	BOTH_CIN_14,
	//# Level specific cinematic 14
	BOTH_CIN_15,
	//# Level specific cinematic 15
	BOTH_CIN_16,
	//# Level specific cinematic 16
	BOTH_CIN_17,
	//# Level specific cinematic 17
	BOTH_CIN_18,
	//# Level specific cinematic 18
	BOTH_CIN_19,
	//# Level specific cinematic 19
	BOTH_CIN_20,
	//# Level specific cinematic 20
	BOTH_CIN_21,
	//# Level specific cinematic 21
	BOTH_CIN_22,
	//# Level specific cinematic 22
	BOTH_CIN_23,
	//# Level specific cinematic 23
	BOTH_CIN_24,
	//# Level specific cinematic 24
	BOTH_CIN_25,
	//# Level specific cinematic 25
	BOTH_CIN_26,
	//# Level specific cinematic
	BOTH_CIN_27,
	//# Level specific cinematic
	BOTH_CIN_28,
	//# Level specific cinematic
	BOTH_CIN_29,
	//# Level specific cinematic
	BOTH_CIN_30,
	//# Level specific cinematic
	BOTH_CIN_31,
	//# Level specific cinematic
	BOTH_CIN_32,
	//# Level specific cinematic
	BOTH_CIN_33,
	//# Level specific cinematic
	BOTH_CIN_34,
	//# Level specific cinematic
	BOTH_CIN_35,
	//# Level specific cinematic
	BOTH_CIN_36,
	//# Level specific cinematic
	BOTH_CIN_37,
	//# Level specific cinematic
	BOTH_CIN_38,
	//# Level specific cinematic
	BOTH_CIN_39,
	//# Level specific cinematic
	BOTH_CIN_40,
	//# Level specific cinematic
	BOTH_CIN_41,
	//# Level specific cinematic
	BOTH_CIN_42,
	//# Level specific cinematic
	BOTH_CIN_43,
	//# Level specific cinematic
	BOTH_CIN_44,
	//# Level specific cinematic
	BOTH_CIN_45,
	//# Level specific cinematic
	BOTH_CIN_46,
	//# Level specific cinematic
	BOTH_CIN_47,
	//# Level specific cinematic
	BOTH_CIN_48,
	//# Level specific cinematic
	BOTH_CIN_49,
	//# Level specific cinematic
	BOTH_CIN_50,
	//# Level specific cinematic
	BOTH_CIN_51,
	//# Level specific cinematic
	BOTH_CIN_52,
	//# Level specific cinematic
	BOTH_CIN_53,
	//# Level specific cinematic
	BOTH_CIN_54,
	//# Level specific cinematic
	BOTH_CIN_55,
	//# Level specific cinematic
	BOTH_CIN_56,
	//# Level specific cinematic
	BOTH_CIN_57,
	//# Level specific cinematic
	BOTH_CIN_58,
	//# Level specific cinematic
	BOTH_CIN_59,
	//# Level specific cinematic
	BOTH_CIN_60,
	//# Level specific cinematic
	BOTH_CIN_61,
	//# Level specific cinematic
	BOTH_CIN_62,
	//# Level specific cinematic
	BOTH_CIN_63,
	//# Level specific cinematic
	BOTH_CIN_64,
	//# Level specific cinematic
	BOTH_CIN_65,
	//# Level specific cinematic
	BOTH_CIN_66,
	//# Level specific cinematic
	BOTH_CIN_67,
	//# Level specific cinematic
	BOTH_CIN_68,
	//# Level specific cinematic
	BOTH_CIN_69,
	//# Level specific cinematic
	BOTH_CIN_70,
	//# Level specific cinematic
	BOTH_CIN_71,
	//# Level specific cinematic
	BOTH_CIN_72,
	//# Level specific cinematic
	BOTH_CIN_73,
	//# Level specific cinematic
	BOTH_CIN_74,
	//# Level specific cinematic
	BOTH_CIN_75,
	//# Level specific cinematic
	BOTH_CIN_76,
	//# Level specific cinematic
	BOTH_CIN_77,
	//# Level specific cinematic
	BOTH_CIN_78,
	//# Level specific cinematic
	BOTH_CIN_79,
	//# Level specific cinematic
	BOTH_CIN_80,
	//# Level specific cinematic
	BOTH_CIN_81,
	//# Level specific cinematic
	BOTH_CIN_82,
	//# Level specific cinematic
	BOTH_CIN_83,
	//# Level specific cinematic
	BOTH_CIN_84,
	//# Level specific cinematic
	BOTH_CIN_85,
	//# Level specific cinematic
	BOTH_CIN_86,
	//# Level specific cinematic
	BOTH_CIN_87,
	//# Level specific cinematic
	BOTH_CIN_88,
	//# Level specific cinematic
	BOTH_CIN_89,
	//# Level specific cinematic
	BOTH_CIN_90,
	//# Level specific cinematic
	BOTH_CIN_91,
	//# Level specific cinematic
	BOTH_CIN_92,
	//# Level specific cinematic
	BOTH_CIN_93,
	//# Level specific cinematic
	BOTH_CIN_94,
	//# Level specific cinematic
	BOTH_CIN_95,
	//# Level specific cinematic
	BOTH_CIN_96,
	//# Level specific cinematic
	BOTH_CIN_97,
	//# Level specific cinematic
	BOTH_CIN_98,
	//# Level specific cinematic
	BOTH_CIN_99,
	//# Level specific cinematic
	BOTH_CIN_100,
	//# Level specific cinematic
	BOTH_CIN_101,
	//# Level specific cinematic
	BOTH_CIN_102,
	//# Level specific cinematic
	BOTH_CIN_103,
	//# Level specific cinematic
	BOTH_CIN_104,
	//# Level specific cinematic
	BOTH_CIN_105,
	//# Level specific cinematic
	BOTH_CIN_106,
	//# Level specific cinematic
	BOTH_CIN_107,
	//# Level specific cinematic
	BOTH_CIN_108,
	//# Level specific cinematic
	BOTH_CIN_109,
	//# Level specific cinematic
	BOTH_CIN_110,
	//# Level specific cinematic
	BOTH_CIN_111,
	//# Level specific cinematic
	BOTH_CIN_112,
	//# Level specific cinematic
	BOTH_CIN_113,
	//# Level specific cinematic
	BOTH_CIN_114,
	//# Level specific cinematic
	BOTH_CIN_115,
	//# Level specific cinematic
	BOTH_CIN_116,
	//# Level specific cinematic
	BOTH_CIN_117,
	//# Level specific cinematic
	BOTH_CIN_118,
	//# Level specific cinematic
	BOTH_CIN_119,
	//# Level specific cinematic
	BOTH_CIN_120,
	//# Level specific cinematic
	BOTH_CIN_121,
	//# Level specific cinematic
	BOTH_CIN_122,
	//# Level specific cinematic
	BOTH_CIN_123,
	//# Level specific cinematic
	BOTH_CIN_124,
	//# Level specific cinematic
	BOTH_CIN_125,
	//# Level specific cinematic

	//==========================================

	//======================================================
	//MD cinematic anims
	//======================================================
	BOTH_MD_CIN_1,
	//# Level specific cinematic 1
	BOTH_MD_CIN_2,
	//# Level specific cinematic 2
	BOTH_MD_CIN_3,
	//# Level specific cinematic 3
	BOTH_MD_CIN_4,
	//# Level specific cinematic 4
	BOTH_MD_CIN_5,
	//# Level specific cinematic 5
	BOTH_MD_CIN_6,
	//# Level specific cinematic 6
	BOTH_MD_CIN_7,
	//# Level specific cinematic 7
	BOTH_MD_CIN_8,
	//# Level specific cinematic 8
	BOTH_MD_CIN_9,
	//# Level specific cinematic 9
	BOTH_MD_CIN_10,
	//# Level specific cinematic 10
	BOTH_MD_CIN_11,
	//# Level specific cinematic 11
	BOTH_MD_CIN_12,
	//# Level specific cinematic 12
	BOTH_MD_CIN_13,
	//# Level specific cinematic 13
	BOTH_MD_CIN_14,
	//# Level specific cinematic 14
	BOTH_MD_CIN_15,
	//# Level specific cinematic 15
	BOTH_MD_CIN_16,
	//# Level specific cinematic 16
	BOTH_MD_CIN_17,
	//# Level specific cinematic 17
	BOTH_MD_CIN_18,
	//# Level specific cinematic 18
	BOTH_MD_CIN_19,
	//# Level specific cinematic 19
	BOTH_MD_CIN_20,
	//# Level specific cinematic 20
	BOTH_MD_CIN_21,
	//# Level specific cinematic 21
	BOTH_MD_CIN_22,
	//# Level specific cinematic 22
	BOTH_MD_CIN_23,
	//# Level specific cinematic 23
	BOTH_MD_CIN_24,
	//# Level specific cinematic 24
	BOTH_MD_CIN_25,
	//# Level specific cinematic 25
	BOTH_MD_CIN_26,
	//# Level specific cinematic
	BOTH_MD_CIN_27,
	//# Level specific cinematic
	BOTH_MD_CIN_28,
	//# Level specific cinematic
	BOTH_MD_CIN_29,
	//# Level specific cinematic
	BOTH_MD_CIN_30,
	//# Level specific cinematic
	BOTH_MD_CIN_31,
	//# Level specific cinematic
	BOTH_MD_CIN_32,
	//# Level specific cinematic
	BOTH_MD_CIN_33,
	//# Level specific cinematic
	BOTH_MD_CIN_34,
	//# Level specific cinematic
	BOTH_MD_CIN_35,
	//# Level specific cinematic
	BOTH_MD_CIN_36,
	//# Level specific cinematic
	BOTH_MD_CIN_37,
	//# Level specific cinematic
	BOTH_MD_CIN_38,
	//# Level specific cinematic
	BOTH_MD_CIN_39,
	//# Level specific cinematic
	BOTH_MD_CIN_40,
	//# Level specific cinematic
	BOTH_MD_CIN_41,
	//# Level specific cinematic
	BOTH_MD_CIN_42,
	//# Level specific cinematic
	BOTH_MD_CIN_43,
	//# Level specific cinematic
	BOTH_MD_CIN_44,
	//# Level specific cinematic
	BOTH_MD_CIN_45,
	//# Level specific cinematic
	BOTH_MD_CIN_46,
	//# Level specific cinematic
	BOTH_MD_CIN_47,
	//# Level specific cinematic
	BOTH_MD_CIN_48,
	//# Level specific cinematic
	BOTH_MD_CIN_49,
	//# Level specific cinematic
	BOTH_MD_CIN_50,
	//# Level specific cinematic
	BOTH_MD_CIN_51,
	//# Level specific cinematic
	BOTH_MD_CIN_52,
	//# Level specific cinematic
	BOTH_MD_CIN_53,
	//# Level specific cinematic
	BOTH_MD_CIN_54,
	//# Level specific cinematic
	BOTH_MD_CIN_55,
	//# Level specific cinematic
	BOTH_MD_CIN_56,
	//# Level specific cinematic
	BOTH_MD_CIN_57,
	//# Level specific cinematic
	BOTH_MD_CIN_58,
	//# Level specific cinematic
	BOTH_MD_CIN_59,
	//# Level specific cinematic
	BOTH_MD_CIN_60,
	//# Level specific cinematic
	BOTH_MD_CIN_61,
	//# Level specific cinematic
	BOTH_MD_CIN_62,
	//# Level specific cinematic
	BOTH_MD_CIN_63,
	//# Level specific cinematic
	BOTH_MD_CIN_64,
	//# Level specific cinematic
	BOTH_MD_CIN_65,
	//# Level specific cinematic
	BOTH_MD_CIN_66,
	//# Level specific cinematic
	BOTH_MD_CIN_67,
	//# Level specific cinematic
	BOTH_MD_CIN_68,
	//# Level specific cinematic
	BOTH_MD_CIN_69,
	//# Level specific cinematic
	BOTH_MD_CIN_70,
	//# Level specific cinematic
	BOTH_MD_CIN_71,
	//# Level specific cinematic
	BOTH_MD_CIN_72,
	//# Level specific cinematic
	BOTH_MD_CIN_73,
	//# Level specific cinematic
	BOTH_MD_CIN_74,
	//# Level specific cinematic
	BOTH_MD_CIN_75,
	//# Level specific cinematic
	BOTH_MD_CIN_76,
	//# Level specific cinematic
	BOTH_MD_CIN_77,
	//# Level specific cinematic
	BOTH_MD_CIN_78,
	//# Level specific cinematic
	BOTH_MD_CIN_79,
	//# Level specific cinematic
	BOTH_MD_CIN_80,
	//# Level specific cinematic
	BOTH_MD_CIN_81,
	//# Level specific cinematic
	BOTH_MD_CIN_82,
	//# Level specific cinematic
	BOTH_MD_CIN_83,
	//# Level specific cinematic
	BOTH_MD_CIN_84,
	//# Level specific cinematic
	BOTH_MD_CIN_85,
	//# Level specific cinematic
	BOTH_MD_CIN_86,
	//# Level specific cinematic
	BOTH_MD_CIN_87,
	//# Level specific cinematic
	BOTH_MD_CIN_88,
	//# Level specific cinematic
	BOTH_MD_CIN_89,
	//# Level specific cinematic
	BOTH_MD_CIN_90,
	//# Level specific cinematic
	BOTH_MD_CIN_91,
	//# Level specific cinematic
	BOTH_MD_CIN_92,
	//# Level specific cinematic
	BOTH_MD_CIN_93,
	//# Level specific cinematic
	BOTH_MD_CIN_94,
	//# Level specific cinematic
	BOTH_MD_CIN_95,
	//# Level specific cinematic
	BOTH_MD_CIN_96,
	//# Level specific cinematic
	BOTH_MD_CIN_97,
	//# Level specific cinematic
	BOTH_MD_CIN_98,
	//# Level specific cinematic
	BOTH_MD_CIN_99,
	//# Level specific cinematic
	BOTH_MD_CIN_100,
	//# Level specific cinematic

	//==========================================

	BOTH_LEDGE_GRAB,
	//grabbing ledge animation
	BOTH_LEDGE_HOLD,
	//Idle ledge hold frame
	BOTH_LEDGE_LEFT,
	//Ledge shimmy left
	BOTH_LEDGE_RIGHT,
	//Ledge shimmy right
	BOTH_LEDGE_MERCPULL,
	//Ledge merc pull up
	BOTH_LEDGE_JEDIPULL,
	//Ledge merc jedi up

	BOTH_KISSEE,
	BOTH_KISSER,
	BOTH_KISSER1STOP,

	BOTH_P1_S1_T1_,
	//# Block shot/saber top

	BOTH_P1_S1_B_,
	//[backblock]sp
	BOTH_P6_S1_B_,
	//[backblock]sp
	BOTH_P7_S1_B_,
	//[backblock]sp

	BOTH_P1_S1_B1_,
	//[backblock]mp
	BOTH_P6_S1_B1_,
	//[backblock]mp
	BOTH_P7_S1_B1_,
	//[backblock]mp

	BOTH_GRIEVOUS_SPIN,
	BOTH_FLAMETHROWER,
	//[MAND_FLAME]
	BOTH_WOOKIE_SLAP,
	//[wookie meele]
	BOTH_FORCE_2HANDEDLIGHTNING_OLD,
	//LEVEL 1 LIGHTNING //OLD ORIGONAL
	BOTH_FORCE_2HANDEDLIGHTNING_NEW,
	//LEVEL 1 LIGHTNING //OLD ORIGONAL
	BOTH_2HANDPUSH,
	//
	BOTH_WALKBACK_OLD2,
	//
	BOTH_FORCEGRIP_OLD,
	//
	//SBD ANIMS
	SBD_WALK_NORMAL,
	//SBD ANIMS
	SBD_WALKBACK_NORMAL,
	SBD_WALK_WEAPON,
	SBD_RUNBACK_NORMAL,
	SBD_RUNING_WEAPON,
	SBD_RUNBACK_WEAPON,
	SBD_WEAPON_STANDING,
	SBD_WEAPON_OUT_STANDING,
	SBD_WALKBACK_WEAPON,
	SBD_DEATH,
	SBD_DEAD,
	SBD_PAIN,

	BOTH_DODGE_MANUAL_BL,
	BOTH_DODGE_MANUAL_BR,
	BOTH_DODGE_MANUAL_FL,
	BOTH_DODGE_MANUAL_FR,
	BOTH_DODGE_MANUAL_L,
	BOTH_DODGE_MANUAL_R,

	BOTH_MANUAL_BL,
	BOTH_MANUAL_BR,
	BOTH_MANUAL_FL,
	BOTH_MANUAL_FR,
	BOTH_MANUAL_L,
	BOTH_MANUAL_R,
	//[/MLDODGE]
	BOTH_ROLL_F1,
	//shortroll
	BOTH_ROLL_F2,
	//baseroll
	BOTH_DODGE_B,
	BOTH_MEDITATE1,
	BOTH_MEDITATE_END1,

	BOTH_FORCELONGLEAP_ATTACK2,
	//slower version for mp
	BOTH_FORCELONGLEAP_LAND2,
	//faster for mp

	BOTH_DUELPISTOL_FIRE,
	BOTH_DUELPISTOL_STAND,

	MELEE_STANCE_HOLD_T,
	MELEE_STANCE_HOLD_LT,
	MELEE_STANCE_HOLD_RT,
	MELEE_STANCE_HOLD_BR,
	MELEE_STANCE_HOLD_BL,
	MELEE_STANCE_HOLD_B,

	MELEE_STANCE_T,
	MELEE_STANCE_LT,
	MELEE_STANCE_RT,
	MELEE_STANCE_BR,
	MELEE_STANCE_BL,
	MELEE_STANCE_B,

	//galak_mech
	BOTH_ALERT1,
	TORSO_WEAPONIDLE1,
	TORSO_WEAPONREADY5,
	TORSO_WEAPONIDLE5,
	TORSO_WEAPONREADY6,
	TORSO_WEAPONIDLE6,
	TORSO_WEAPONREADY7,
	TORSO_WEAPONIDLE7,
	BOTH_RADIO_ONOFF,
	BOTH_TRIUMPHANT1START,
	BOTH_TRIUMPHANT1STOP,
	BOTH_TRIUMPHANT1STARTGESTURE,

	TORSO_DROPWEAP2,
	TORSO_DROPWEAP3,
	TORSO_RAISEWEAP2,
	TORSO_RAISEWEAP3,

	//dedicated stance animations for the hidden styles
	BOTH_SABERTAVION_STANCE,
	BOTH_SABERTAVION_STANCE_JKA,
	BOTH_SABERDESANN_STANCE,
	BOTH_SABERDESANN_STANCE_JKA,
	BOTH_SABERSTANCE_STANCE,

	BOTH_A7_KICK_B2,
	BOTH_A7_KICK_B3,
	BOTH_MELEE_L,
	BOTH_MELEE_R,

	BOTH_A4_SPECIAL,
	//palpatine attack
	BOTH_A5_SPECIAL,
	//parrytest attack

	BOTH_WALK2B,
	//# Normal walk
	BOTH_SPRINT,
	//# Full gunners sprint

	BOTH_DOWNTOPRONE,
	//Prone down
	BOTH_STANDFROMPRONE,
	//Prone up
	BOTH_PRONEIDLE,
	//Prone idle
	BOTH_FIREPRONE,
	//Prone fire

	BOTH_LEOPARDCRAWL,
	//leopard crawl
	BOTH_LEOPARDCRAWLBACK,
	//leopard crawl
	BOTH_LEOPARDCRAWLLEFT,
	//leopard crawl
	BOTH_LEOPARDCRAWLRIGHT,
	//leopard crawl

	BOTH_STANDMELEE,
	//# Standing idle, WITH MELEE

	BOTH_ATTACK12,
	//# "Attack" prone
	BOTH_FLIP_F2,
	//# Flip forward
	BOTH_LAND3,
	//# Landing Hard (from a great height)
	BOTH_A7_KICK_F2,
	BOTH_RESISTPUSH2,
	//# plant yourself to resist force push/pulls.
	BOTH_CROUCH2,
	//# Transition from standing to crouch with melee
	BOTH_WALK8,
	//# pistolwalk
	BOTH_WALK9,
	//# riflewalk
	BOTH_WALK10,
	//# grenadewalk
	BOTH_WALK25,
	//# Galak_walk
	BOTH_RUN3,
	//# Full riflerun
	BOTH_RUN5,
	//# pistol Run
	BOTH_RUN6,
	//# Thermal run
	BOTH_RUN7,
	//# Low health run
	BOTH_RUN8,
	//# near death single and staff run
	BOTH_RUN9,
	//# near death SABER run
	BOTH_RUN10,
	//# near death dual run

	BOTH_MELEEUP,
	//# THIRED melee attack

	BOTH_LIE_DOWN1,
	//# From a stand position, get down on ground, face down
	BOTH_LIE_DOWN2,
	//# From a stand position, get down on ground, face up
	BOTH_LIE_DOWN3,
	//# reaction to local disnode being destroyed
	BOTH_PAIN2WRITHE1,
	//# Transition from upright position to writhing on ground anim
	BOTH_PRONE2RLEG,
	//# Lying on ground reach to grab right leg
	BOTH_PRONE2LLEG,
	//# Lying on ground reach to grab left leg
	BOTH_WRITHING1,
	//# Lying on ground on back writhing in pain
	BOTH_WRITHING1RLEG,
	//# Lying on ground writhing in pain, holding right leg
	BOTH_WRITHING1LLEG,
	//# Lying on ground writhing in pain, holding left leg
	BOTH_WRITHING2,
	//# Lying on ground on front writhing in pain
	BOTH_INJURED1,
	//# Lying down, against wall - can also be sleeping against wall
	BOTH_INJURED2,
	//# Injured pose 2
	BOTH_INJURED3,
	//# Injured pose 3
	BOTH_INJURED6,
	//# Injured pose 6
	BOTH_INJURED6ATTACKSTART,
	//# Start attack while in injured 6 pose
	BOTH_INJURED6ATTACKSTOP,
	//# End attack while in injured 6 pose
	BOTH_INJURED6COMBADGE,
	//# Hit combadge while in injured 6 pose
	BOTH_INJURED6POINT,
	//# Chang points to door while in injured state
	BOTH_INJUREDTOSTAND1,
	//# Runinjured to stand1

	BOTH_PROPUP1,
	//# Kyle getting up from having been knocked down (cin #9 end)
	BOTH_CRAWLBACK1,
	//# Lying on back), crawling backwards with elbows
	BOTH_SITWALL1,
	//# Sitting against a wall
	BOTH_SLEEP2,
	//# on floor-back against wall-arms crossed
	BOTH_SLEEP3,
	//# Sleeping in a chair
	BOTH_SLEEP4,
	//# Sleeping slumped over table
	BOTH_SLEEP5,
	//# Laying on side sleeping on flat sufrace
	BOTH_SLEEP2GETUP,
	//# alarmed and getting up out of sleep2 pose to stand
	BOTH_SLEEP3GETUP,
	//# alarmed and getting up out of sleep3 pose to stand
	BOTH_SLEEP3DEATH,
	//# death in chair), from sleep3 idle
	BOTH_SLEEP3DEAD,
	//# death in chair), from sleep3 idle

	BOTH_SLEEP_IDLE1,
	//# rub face and nose while asleep from sleep pose 1
	BOTH_SLEEP_IDLE2,
	//# shift position while asleep - stays in sleep2
	BOTH_SLEEP_IDLE3,
	//# Idle anim from sleep pose 3
	BOTH_SLEEP_IDLE4,
	//# Idle anim from sleep pose 4
	BOTH_SLEEP1_NOSE,
	//# Scratch nose from SLEEP1 pose
	BOTH_SLEEP2_SHIFT,
	//# Shift in sleep from SLEEP2 pose
	BOTH_RESTRAINED1,
	//# Telsia tied to medical table
	BOTH_RESTRAINED1POINT,
	//# Telsia tied to medical table pointing at Munro
	BOTH_LIFTED1,
	//# Fits with ENUM2STRING(BOTH_LIFT1), lifted on shoulder
	BOTH_CARRIED1,
	//# Fits with ENUM2STRING(TORSO_CARRY1), carried over shoulder
	BOTH_CARRIED2,
	//# Laying over object

	BOTH_SUPERPUSH,
	BOTH_MELEE3,
	//# FOURTH melee attack

	GLIDER_FLY,

	BOTH_DEADFLOP3,
	//# React to being shot from Third Death finished pose
	BOTH_DEADFLOP4,
	//# React to being shot from Fourth Death finished pose
	BOTH_DEADFLOP5,
	//# React to being shot from Fifth Death finished pose
	BOTH_DEADFORWARD1_FLOP,
	//# React to being shot First thrown forward death finished pose
	BOTH_DEADFORWARD2_FLOP,
	//# React to being shot Second thrown forward death finished pose
	BOTH_DEADBACKWARD1_FLOP,
	//# React to being shot First thrown backward death finished pose
	BOTH_DEADBACKWARD2_FLOP,
	//# React to being shot Second thrown backward death finished pose
	BOTH_LYINGDEAD1_FLOP,
	//# React to being shot Killed lying down death finished pose
	BOTH_STUMBLEDEAD1_FLOP,
	//# React to being shot Stumble forward death finished pose
	BOTH_FALLDEAD1_FLOP,
	//# React to being shot Fall forward and splat death finished pose

	BOTH_PAIN19,
	//#
	BOTH_PAIN20,
	//# GETTING SHOCKED

	BOTH_ATTACK8,
	//# Attack with ???
	BOTH_ATTACK9,
	//# Attack with rocket launcher

	BOTH_MELEE4,
	//# Fourth melee attack
	BOTH_MELEE5,
	//# Fifth melee attack
	BOTH_MELEE6,
	//# Sixth melee attack

	BOTH_STAND7,
	//# both hands on hips (female)

	BOTH_TALKGESTURE2,
	//# Generic talk anim
	BOTH_TALKGESTURE3,
	//# Generic talk anim
	BOTH_TALKGESTURE4START,
	//# Beginning talk anim 4
	BOTH_TALKGESTURE4,
	//# Talk gesture 4
	BOTH_TALKGESTURE4STOP,
	//# Ending talk anim 4
	BOTH_TALKGESTURE5START,
	//# Start hand on chin
	BOTH_TALKGESTURE5,
	//# Hand on chin
	BOTH_TALKGESTURE5STOP,
	//# Stop hand on chin
	BOTH_TALKGESTURE6START,
	//# Starting Motions to self
	BOTH_TALKGESTURE6,
	//# Pointing at self
	BOTH_TALKGESTURE6STOP,
	//# Ending Motions to self
	BOTH_TALKGESTURE7START,
	//# Start touches Kyle on shoulder
	BOTH_TALKGESTURE7,
	//# Hold touches Kyle on shoulder
	BOTH_TALKGESTURE7STOP,
	//# Ending touches Kyle on shoulder
	BOTH_TALKGESTURE8START,
	//# Lando's chin hold
	BOTH_TALKGESTURE8,
	//# Lando's chin hold
	BOTH_TALKGESTURE8STOP,
	//# Lando's chin hold
	BOTH_TALKGESTURE9,
	//# Same as gesture 2 but with the right hand
	BOTH_TALKGESTURE10,
	//# Shoulder shrug
	BOTH_TALKGESTURE11START,
	//# Arms folded across chest
	BOTH_TALKGESTURE11STOP,
	//# Arms folded across chest
	BOTH_TALKGESTURE12,
	//# Tavion taunting Kyle
	BOTH_TALKGESTURE13START,
	//# Luke warning Kyle
	BOTH_TALKGESTURE13,
	//# Luke warning Kyle
	BOTH_TALKGESTURE13STOP,
	//# Luke warning Kyle
	BOTH_TALKGESTURE14,
	//# Luke gesturing to Kyle
	BOTH_TALKGESTURE15START,
	//# Desann taunting Kyle
	BOTH_TALKGESTURE15,
	//# Desann taunting Kyle
	BOTH_TALKGESTURE15STOP,
	//# Desann taunting Kyle
	BOTH_TALKGESTURE16,
	//# Bartender gesture cin #15
	BOTH_TALKGESTURE17,
	//# Bartender gesture cin #15
	BOTH_TALKGESTURE18,
	//# Bartender gesture cin #15
	BOTH_TALKGESTURE19START,
	//# Desann lifting his arm "Join me" (cin #34)
	BOTH_TALKGESTURE19STOP,
	//# Desann lifting his arm "Join me" (cin #34)
	BOTH_TALKGESTURE20START,
	//# Kyle lifting his arm "Join us" (cin #34)
	BOTH_TALKGESTURE21,
	//# generic talk gesture from stand3
	BOTH_TALKGESTURE22,
	//# generic talk gesture from stand3
	BOTH_TALKGESTURE23,
	//# generic talk gesture from stand3
	BOTH_PAUSE1START,
	//# Luke pauses to warn Kyle (cin #24) start
	BOTH_PAUSE1STOP,
	//# Luke pauses to warn Kyle (cin #24) stop

	BOTH_HEADSHAKE1_REELO,
	//# Head shake NO for Reelo
	BOTH_SITHEADTILTLSTART,
	//# Head tilt to left from seated position
	BOTH_SITHEADTILTLSTOP,
	//# Head tilt to left from seated position
	BOTH_SITHEADTILTRSTART,
	//# Head tilt to right from seated position
	BOTH_SITHEADTILTRSTOP,
	//# Head tilt to right from seated position
	BOTH_SITHEADNOD,
	//# Head shake YES from seated position
	BOTH_SITHEADSHAKE,
	//# Head shake NO from seated position

	BOTH_EXAMINE1START,
	//# Start Mon Mothma examining crystal
	BOTH_EXAMINE1,
	//# Mon Mothma examining crystal
	BOTH_EXAMINE1STOP,
	//# Stop Mon Mothma examining crystal
	BOTH_EXAMINE2START,
	//# Start Kyle tossing crystal
	BOTH_EXAMINE2,
	//# Hold Kyle tossing crystal
	BOTH_EXAMINE2STOP,
	//# End Kyle tossing crystal
	BOTH_EXAMINE3START,
	//# Start Lando looking around corner
	BOTH_EXAMINE3,
	//# Hold Lando looking around corner
	BOTH_EXAMINE3STOP,
	//# End Lando looking around corner

	BOTH_LEANLEFT2START,
	//# Start leaning left in chair
	BOTH_LEANLEFT2STOP,
	//# Stop leaning left in chair
	BOTH_LEANRIGHT3START,
	//# Start Lando leaning on wall
	BOTH_LEANRIGHT3,
	//# Lando leaning on wall
	BOTH_LEANRIGHT3STOP,
	//# Stop Lando leaning on wall

	BOTH_FORCEFOUNTAIN1_START,
	//# Kyle being lifted into the Force Fountain (cin #10)
	BOTH_FORCEFOUNTAIN1_MIDDLE,
	//# Kyle changing to looping position in the Force Fountain (cin #10)
	BOTH_FORCEFOUNTAIN1_LOOP,
	//# Kyle being spun in the Force Fountain (cin #10)
	BOTH_FORCEFOUNTAIN1_STOP,
	//# Kyle being set down out of the Force Fountain (cin #10)
	BOTH_THUMBING1,
	//# Lando gesturing with thumb over his shoulder (cin #19)

	BOTH_PUNCHER1,
	//# Jan punching Kyle in the shoulder (cin #37)
	BOTH_CONSTRAINER1HOLD,
	//# Static pose of starting Tavion constraining Jan (cin #9)
	BOTH_CONSTRAINEE1HOLD,
	//# Static pose of starting Jan being constrained by Tavion (cin #9)
	BOTH_CONSTRAINER1STAND,
	//# Tavion constraining Jan in a stand pose (cin #9)
	BOTH_CONSTRAINEE1STAND,
	//# Jan being constrained in a stand pose (cin #9)
	BOTH_CONSTRAINER1WALK,
	//# Tavion shoving jan forward (cin #9)
	BOTH_CONSTRAINEE1WALK,
	//# Jan being shoved forward by Tavion (cin #9)
	BOTH_CONSTRAINER1LOOP,
	//# Tavion walking with Jan in a loop (cin #9)
	BOTH_CONSTRAINEE1LOOP,
	//# Jan walking with Tavion in a loop (cin #9)
	BOTH_HANDSHAKER1START,
	//# Luke shaking Kyle's hand (cin #37)
	BOTH_HANDSHAKER1LOOP,
	//# Luke shaking Kyle's hand (cin #37)
	BOTH_HANDSHAKEE1START,
	//# Kyle shaking Luke's hand (cin #37)
	BOTH_HANDSHAKEE1LOOP,
	//# Kyle shaking Luke's hand (cin #37)
	BOTH_LAUGH1START,
	//# Reelo leaning forward before laughing (cin #18)
	BOTH_LAUGH1STOP,
	//# Reelo laughing (cin #18)
	BOTH_ESCAPEPOD_LEAVE1,
	//# Kyle leaving escape pod (cin #33)
	BOTH_ESCAPEPOD_LEAVE2,
	//# Jan leaving escape pod (cin #33)
	BOTH_HUGGERSTOP2,
	//# Kyle let go of Jan and step back (cin #29)
	BOTH_HUGGEESTOP2,
	//# Jan released from hug (cin #29)
	BOTH_KISSER1,
	//# Temp until the Kiss anim gets split up
	BOTH_KISSER1START1,
	//# Kyle start kissing Jan
	BOTH_KISSER1START2,
	//# Kyle start kissing Jan
	BOTH_KISSER1LOOP,
	//# Kyle loop kissing Jan
	BOTH_KISSER1STOP1,
	//# Kyle stop kissing but don't let go
	BOTH_KISSER1STOP2,
	//# Kyle step back from Jan
	BOTH_KISSEE1,
	//# Temp until the Kiss anim gets split up
	BOTH_KISSEE1START1,
	//# Jan start being kissed
	BOTH_KISSEE1START2,
	//# Jan start2 being kissed
	BOTH_KISSEE1LOOP,
	//# Jan loop being kissed
	BOTH_KISSEE1STOP,
	//# Temp until the Kiss anim gets split up
	BOTH_KISSEE1STOP1,
	//# Jan stop being kissed but don't let go
	BOTH_KISSEE1STOP2,
	//# Jan wait for Kyle to step back
	BOTH_BARTENDER_IDLE1,
	//# Bartender idle in cin #15
	BOTH_BARTENDER_THROW1,
	//# Bartender throws glass in cin #15
	BOTH_BARTENDER_COWERSTART,
	//# Start of Bartender raising both hands up in surrender (cin #16)
	BOTH_BARTENDER_COWERLOOP,
	//# Loop of Bartender waving both hands in surrender (cin #16)
	BOTH_BARTENDER_COWER,
	//# Single frame of Bartender waving both hands in surrender (cin #16)
	BOTH_THREATEN1_START,
	//# First frame of Kyle threatening Bartender with lightsaber (cin #16)
	BOTH_THREATEN1,
	//# Kyle threatening Bartender with lightsaber (cin #16)

	BOTH_INJURED4,
	//# Injured pose 4
	BOTH_INJURED4TO5,
	//# Transition from INJURED4 to INJURED5
	BOTH_INJURED5,
	//# Injured pose 5

	BOTH_COCKPIT_SIT,
	//# sit in a cockpit.
	BOTH_COCKPIT_TALKR1START,
	//# turn head from straight forward to looking full right
	BOTH_COCKPIT_TALKR1STARTTOMID,
	//# from TALKR1START to looking at hologram (cin #1)
	BOTH_COCKPIT_TALKR1MIDTOSTART,
	//# from looking at hologram to TALKR1START (cin #1)
	BOTH_COCKPIT_TALKR1STOP,
	//# return head to straight forward from BOTH_COCKPIT_TALKR1
	BOTH_COCKPIT_TALKR1STOPTOMID,
	//# from TALKR1STOP to TALKR1MID
	BOTH_COCKPIT_TALKR1MIDTOSTOP,
	//# from looking at hologram to TALKR1STOP (cin #1)
	BOTH_COCKPIT_TALKR1,
	//# talk to right side

	BOTH_COCKPIT_TALKL1START,
	//# turn head from straight forward to looking full left
	BOTH_COCKPIT_TALKL1STARTTOMID,
	//# from TALKL1START to looking at hologram (cin #1)
	BOTH_COCKPIT_TALKL1MIDTOSTART,
	//# from looking at hologram to TALKL1START (cin #1)
	BOTH_COCKPIT_TALKL1STOP,
	//# return head to straight forward from BOTH_COCKPIT_TALKL1
	BOTH_COCKPIT_TALKL1STOPTOMID,
	//# from TALKL1STOP to TALKL1MID
	BOTH_COCKPIT_TALKL1MIDTOSTOP,
	//# from looking at hologram to TALKL1STOP (cin #1)
	BOTH_COCKPIT_TALKL1,
	//# talk to left side

	BOTH_COCKPIT_CONSOLE1,
	//# type at controls
	BOTH_COCKPIT_CONSOLE2,
	//# type at controls
	BOTH_COCKPIT_CONSOLE2_PARTIAL,
	//# last part of console2 anim (cin #1) used by Jan

	BOTH_COCKPIT_HEADNOD,
	//# nod head yes while sitting
	BOTH_COCKPIT_HEADSHAKE,
	//# shake head no while sitting

	BOTH_COCKPIT_HEADTILTLSTART,
	//# start tilt head left while sitting
	BOTH_COCKPIT_HEADTILTLSTOP,
	//# stop tilt head left while sitting
	BOTH_COCKPIT_HEADTILTRSTART,
	//# start tilt head right while sitting
	BOTH_COCKPIT_HEADTILTRSTOP,
	//# stop tilt head right while sitting

	BOTH_COCKPIT_TALKGESTURE7START,
	//# Lando's supporting hand to Kyle (cin #21)
	BOTH_COCKPIT_TALKGESTURE7STOP,
	//# Lando's supporting hand away from Kyle (cin #21)
	BOTH_COCKPIT_TALKGESTURE8START,
	//# Hand to Lando's chin (cin #21)
	BOTH_COCKPIT_TALKGESTURE8STOP,
	//# hand away from Lando's chin *cin #21)
	BOTH_COCKPIT_TALKGESTURE11START,
	//#
	BOTH_COCKPIT_TALKGESTURE11STOP,
	//#

	BOTH_COCKPIT_SLEEP6START,
	//#
	BOTH_COCKPIT_SLEEP6STOP,
	//#

	TORSO_HANDGESTURE1,
	//# gestures to left one hand
	TORSO_HANDGESTURE2,
	//# gestures to right one hand
	TORSO_HANDGESTURE3,
	//# gestures to the left both hands
	TORSO_HANDGESTURE4,
	//# gestures to the right both hands

	TORSO_HANDEXTEND1,
	//# doctor reaching for hypospray in scav5
	TORSO_HANDRETRACT1,
	//# doctor taking hypospray from player in scav5

	TORSO_DROPHELMET1,
	//# Drop the helmet to the waist
	TORSO_RAISEHELMET1,
	//# Bring the helmet to the head
	TORSO_REACHHELMET1,
	//# reaching for helmet off of 60 tall cabinet
	TORSO_GRABLBACKL,
	//# reach to lower back with left hand
	TORSO_GRABUBACKL,
	//# reach to upper back with left hand
	TORSO_GRABLBACKR,
	//# reach to lower back with right hand
	TORSO_GRABUBACKR,
	//# reach to upper back with right hand

	LEGS_WALKBACK1,
	//# Walk1 backwards
	LEGS_WALKBACK2,
	//# Walk2 backwards
	LEGS_RUNBACK1,
	//# Run1 backwards
	LEGS_RUNBACK2,
	//# Run2 backwards
	LEGS_KNEELDOWN1,
	//# Get down on one knee?
	LEGS_KNEELUP1,
	//# Get up from one knee?
	LEGS_CRLEAN_LEFT1,
	//# Crouch Lean left
	LEGS_CRLEAN_RIGHT1,
	//# Crouch Lean Right

	BOTH_ATTACK2IDLE1,
	//# Idle with one-handed pistol

	BOTH_STAND4IDLE1,
	//# Random standing idle
	BOTH_STAND1TO3,
	//# Transition from stand1 to stand3
	BOTH_STAND3TO1,
	//# Transition from stand3 to stand1
	BOTH_STANDTOWALK1,
	//# Transition from stand1 to walk1
	BOTH_STANDUP1,
	//# standing up and stumbling
	BOTH_STAND1_REELO,
	//# Reelo in his stand1 position (cin #18)
	BOTH_STAND5_REELO,
	//# Reelo in his stand5 position (cin #18)
	BOTH_GESTURE3,
	//# Generic gesture), non-specific

	BOTH_COVERUP1_LOOP,
	//# animation of getting in line of friendly fire
	BOTH_COVERUP1_START,
	//# transitions from stand to coverup1_loop
	BOTH_COVERUP1_END,
	//# transitions from coverup1_loop to stand

	//# #sep ENUM2STRING(BOTH_ SITTING/CROUCHING
	BOTH_SIT1STAND,
	//# Stand up from First sitting anim
	BOTH_SIT2TO3,
	//# Trans from sit2 to sit3?
	BOTH_SIT3TO1,
	//# Trans from sit3 to sit1?
	BOTH_SIT3TO2,
	//# Trans from sit3 to sit2?

	BOTH_SIT4TO5,
	//# Trans from sit4 to sit5
	BOTH_SIT4TO6,
	//# Trans from sit4 to sit6
	BOTH_SIT5TO4,
	//# Trans from sit5 to sit4
	BOTH_SIT5TO6,
	//# Trans from sit5 to sit6
	BOTH_SIT6TO4,
	//# Trans from sit6 to sit4
	BOTH_SIT6TO5,
	//# Trans from sit6 to sit5
	BOTH_SIT7TOSTAND1,
	//# getting up from sit7 into stand1
	BOTH_CROUCH2IDLE,
	//# crouch and resting on back righ heel), no weapon
	BOTH_GET_UP1,
	//# Get up from the ground), face down
	BOTH_GET_UP2,
	//# Get up from the ground), face up

	BOTH_RUMMAGE1START,
	//# Kyle rummaging for crystal (cin 2)
	BOTH_RUMMAGE1,
	//# Kyle rummaging for crystal (cin 2)
	BOTH_RUMMAGE1STOP,
	//# Kyle rummaging for crystal (cin 2)

	BOTH_HOLDGLASS1,
	//# Bartender holds glass (cin# 14)
	BOTH_SLIDEGLASS1,
	//# Bartender slides glass (cin# 14)
	BOTH_SLAMSABERDOWN,
	//# Kyle slamming his saber on the bar top (cin# 14)
	BOTH_WALK3,
	//# Goes with stand3
	BOTH_WALK4,
	//# Walk cycle goes to a stand4
	BOTH_WALKTORUN1,
	//# transition from walk to run
	BOTH_RUNINJURED1,
	//# Run with injured left leg
	BOTH_RUNAWAY1,
	//# Running scared
	BOTH_SWIM1,
	//# Swimming
	BOTH_ROLL_FR,
	//# Roll forward right
	BOTH_ROLL_FL,
	//# Roll forward left
	BOTH_ROLL_BR,
	//# Roll back right
	BOTH_ROLL_BL,
	//# Roll back left

	BOTH_DIVE1,
	//# Dive!
	BOTH_WALL_FLIP_FWD,
	//#
	BOTH_DEATHFROMBACKSLASH,
	//#
	BOTH_ONLADDER_BOT1,
	//# Getting on the ladder at the bottom
	BOTH_OFFLADDER_BOT1,
	//# Getting off the ladder at the bottom
	BOTH_ONLADDER_TOP1,
	//# Getting on the ladder at the top
	BOTH_OFFLADDER_TOP1,
	//# Getting off the ladder at the top
	BOTH_LIFT1,
	//# Lifting someone/thing over their shoulder
	BOTH_STEP1,
	//# telsia checking out lake cinematic9.2
	BOTH_HITWALL1,
	//# cin.18), Kenn hit by borg into wall 56 units away
	BOTH_AMBUSHLAND1,
	//# landing from fall on victim
	BOTH_BIRTH1,
	//# birth from jumping through walls

	//# #sep ENUM2STRING(BOTH_ FLYING IDLE
	BOTH_FLY_IDLE1,
	//# Flying Idle 1
	BOTH_FLY_IDLE2,
	//# Flying Idle 2

	//# #sep ENUM2STRING(BOTH_ FLYING MOVING
	BOTH_FLY_START1,
	//# Start flying
	BOTH_FLY_STOP1,
	//# Stop flying
	BOTH_FLY_LOOP1,
	//# Normal flying), should loop
	BOTH_FLOAT1,
	//# Crew floating through space 1
	BOTH_FLOAT2,
	//# Crew floating through space 2
	BOTH_FLOATCONSOLE1,
	//# Crew floating and working on console
	TORSO_WEAPONREADY8,
	//# Ready to fire ???
	TORSO_WEAPONREADY9,
	//# Ready to fire rocket launcher
	TORSO_WEAPONREADY11,
	//# Ready to fire laser trap
	TORSO_WEAPONREADY12,
	//# Ready to fire detpack
	TORSO_WEAPONIDLE8,
	//# Holding ???
	TORSO_WEAPONIDLE9,
	//# Holding rocket launcher
	TORSO_WEAPONIDLE11,
	//# Holding laser trap
	TORSO_WEAPONIDLE12,
	//# Holding detpack

	TORSO_HANDSIGNAL6,
	TORSO_HANDSIGNAL7,
	TORSO_HANDSIGNAL8,
	TORSO_HANDSIGNAL9,
	TORSO_HANDSIGNAL10,
	TORSO_HANDSIGNAL11,
	TORSO_HANDSIGNAL12,
	TORSO_HANDSIGNAL13,
	TORSO_SALUTE,
	TORSO_2PISTOLATTACK,
	BOTH_2PISTOLREADY,

	BOTH_2PISTOLSTANCE,
	TORSO_ROCKETATTACK,
	TORSO_ROCKETSTANCE,

	BOTH_ROCKETWALK,
	BOTH_2PISTOLWALK,
	BOTH_PISTOLWALK,
	BOTH_RIFLEWALK,
	BOTH_ROCKETWALKBACK,
	BOTH_2PISTOLWALKBACK,
	BOTH_PISTOLWALKBACK,
	BOTH_RIFLEWALKBACK,

	BOTH_FEMALEEWALK,
	BOTH_FEMALEEWALKBACK,

	BOTH_PISTOLRUN,
	BOTH_RIFLERUN,
	BOTH_ROCKETRUN,

	BOTH_RIFLECROUCHING,
	BOTH_RIFLECROUCHBACK,
	BOTH_PISTOLCROUCHING,
	BOTH_PISTOLCROUCHBACK,

	BOTH_RIFLEJUMP1,
	BOTHRIFLELAND1,

	BOTH_HURDLE,
	BOTH_PISTOLHURDLE,
	BOTH_RIFLEHURDLE,

	BOTH_FALLDEATH2,
	BOTH_FALLDEATH2INAIR,
	BOTH_FALLDEATH2LAND,
	BOTH_FALLDEAD2LAND,
	BOTH_FALLDEATH3,
	BOTH_FALLDEATH3INAIR,
	BOTH_FALLDEATH3LAND,
	BOTH_FALLDEAD3LAND,

	BOTH_PLANTBOMBSTART,
	BOTH_PLANTBOMBIDLE,
	BOTH_PLANTBOMBFINISH,
	BOTH_TOSSITEM,

	BOTH_WRISTCHAT,
	BOTH_WRISTCHATIDLE,
	BOTH_WRISTCHATEND,
	BOTH_HOLOMESSEGE,
	BOTH_HOLOMESSEGEIDLE,
	BOTH_HOLOMESSEGEEND,

	BOTH_USEMED,

	BOTH_FORCEDEADSIGHT,
	BOTH_FORCEDEADSIGHTIDLE,
	BOTH_FORCEDEADSIGHTRELEASE,

	BOTH_FORCELIGHTNINGBIG,
	BOTH_FORCELIGHTNINGBIGIDLE,
	BOTH_FORCELIGHTNINGBIGEND,

	BOTH_FORCESHELL,
	BOTH_FORCESHELLIDLE,
	BOTH_FORCESHELLRELEASE,

	BOTH_FORCEREVIVE,
	BOTH_FORCEREVIVEIDLE,
	BOTH_FORCEREVIVEDONE,

	BOTH_FORCEFLIGHT,
	BOTH_FORCEFLIGHTIDLE,

	BOTH_FORCEABSORBSTART,
	BOTH_FORCEABSORBIDLE,
	BOTH_FORCEABSORBFINISH,

	BOTH_FORCEORB,
	BOTH_FORCEDESTRUCTION,

	BOTH_FORCEBARRIER,
	BOTH_FORCEBARRIERIDLE,
	BOTH_FORCEBARRIERRELEASE,

	BOTH_FORCEHEAL,
	BOTH_FORCEHEALIDLE,
	BOTH_FORCEHEALRELEASE,

	BOTH_FORCEREPULSE,

	BOTH_FORCELIFT,
	BOTH_FORCELEVITATE,
	BOTH_FORCELEVITATEIDLE,
	BOTH_FORCELEVITATEDONE,
	BOTH_FORCELEVITATEWAVE,

	BOTH_FORCELEVITATED,
	BOTH_FORCELEVITATEDIDLE,
	BOTH_FORCELEVITATEDLAND,

	BOTH_FORCE_DRAIN_GRABBEDHOLD,
	BOTH_FORCE_DRAIN_GRABBEDEND,
	BOTH_FEMALERUN,

	BOTH_BASE_PISTOLSTANCE,
	BOTH_BASE_PISTOLSHOOT,
	BOTH_BASE_RIFLESTANCE,
	BOTH_BASE_RIFLESHOOT,

	BOTH_AXE1,
	//AXE TOP RIGHT TO BOTTOM LEFT
	BOTH_AXE2,
	//AXE RIGHT TO LEFT

	BOTH_AXE3,
	//AXE TOP LEFT TO BOTTOM RIGHT
	BOTH_AXE4,
	//AXE LEFT TO RIGHT

	BOTH_A7_SLAP_L,
	BOTH_A7_SLAP_R,

	BOTH_LASER_CANNON_ATTACK1,
	BOTH_LASER_CANNON_ATTACK2,

	BOTH_PONTUS,

	LASER_CANNON_ROOT,

	BOTH_DUALFIRE,
	BOTH_LEFTFIRESTART,
	BOTH_LEFTFIRESTOP,
	BOTH_SHUTDOWN,
	BOTH_STARTUP,
	BOTH_ATTACK4_LAUNCHERS,
	BOTH_1CRUFTFORGIL,

	//Saber attack anims - power level 8
	BOTH_BACKHAND_T__B_,
	//# Fast weak vertical attack top to bottom
	BOTH_BACKHAND__R__L,
	//# Fast weak horizontal attack right to left
	BOTH_BACKHAND_BR_TL,
	//# Fast weak diagonal attack top left to botom right
	BOTH_BACKHAND_TR_BL,
	//# Fast weak diagonal attack bottom left to right
	BOTH_SABERDUAL_BHSABERS_STANCE,
	//# dual backhand saber stance
	BOTH_BLOCK_BACK_HAND,
	//# backhand saber block

	BOTH_SABER_IGNITION,
	//# basic saber ignition
	BOTH_SABER_IGNITION_JFA,
	//# Jedi fallen Order saber ignition
	BOTH_YODA_RESISTFORCE,
	//#
	BOTH_SABERPULL_ALT,
	//#
	BOTH_SABER_BACKHAND_IGNITION,
	//#

	BOTH_CHOKE4,

	BOTH_VADERTAUNT,
	BOTH_VADERRUN1,
	BOTH_VADERWALK1,
	BOTH_VADERRUN2,
	BOTH_VADERWALK2,

	BOTH_DASH_F,
	BOTH_DASH_B,
	BOTH_DASH_L,
	BOTH_DASH_R,

	BOTH_SHOWOFF_OBI,
	BOTH_SABEROBI_STANCE,
	BOTH_SABEREADY_STANCE,
	BOTH_SABER_REY_STANCE,
	BOTH_KENOBI_LIGHTNINGBLOCK,

	BOTH_GRIEVOUS_PROTECT,
	BOTH_P6_S6_TG_,
	//Grievous top block
	BOTH_SPINATTACKGRIEVOUS,
	BOTH_GRIEVOUS_SABERON,
	BOTH_GRIEVOUS_LUNGE,

	BOTH_SABERDUAL_STANCE_GRIEVOUS,

	BOTH_YODA_CIN,

	BOTH_SLAPDOWNRIGHT,
	BOTH_SLAPDOWNLEFT,

	BOTH_FACEPROTECT,

	BOTH_K1_S1_TL_ALT,
	BOTH_K1_S1_TR_ALT,

	BOTH_K1_S1_TL_OLD,
	BOTH_K1_S1_TR_OLD,

	BOTH_SMACK_R,
	BOTH_SMACK_L,

	BOTH_K1_S1_TR_PB,
	BOTH_K1_S1_TL_PB,

	BOTH_SABERSINGLECROUCH,
	BOTH_SABERDUALCROUCH,
	BOTH_SABERSTAFFCROUCH,

	BOTH_SABER_BLOCKBOLT,
	BOTH_PARRY_WALK,

	BOTH_MENUIDLE1,

	//Saber parry anims MD Mode
	BOTH_P1_S1_BL_MD,
	//# Block shot/saber bottom left
	BOTH_P1_S1_BR_MD,
	//# Block shot/saber bottom right
	BOTH_P1_S1_TL_MD,
	//# Block shot/saber top left
	BOTH_P1_S1_TR_MD,
	//# Block shot/saber top right
	BOTH_P1_S1_T__MD,
	//# Block shot/saber top
	//Dual Saber parry anims MD Mode
	BOTH_P6_S6_BL_MD,
	//# Block shot/saber bottom left
	BOTH_P6_S6_BR_MD,
	//# Block shot/saber bottom right
	BOTH_P6_S6_TL_MD,
	//# Block shot/saber top left
	BOTH_P6_S6_TR_MD,
	//# Block shot/saber top right
	BOTH_P6_S6_T__MD,
	//# Block shot/saber top
	//SaberStaff parry anims MD Mode
	BOTH_P7_S7_BL_MD,
	//# Block shot/saber bottom left
	BOTH_P7_S7_BR_MD,
	//# Block shot/saber bottom right
	BOTH_P7_S7_TL_MD,
	//# Block shot/saber top left
	BOTH_P7_S7_TR_MD,
	//# Block shot/saber top right
	BOTH_P7_S7_T__MD,
	//# Block shot/saber top

	BOTH_K1_S1_TL_MD,
	//# knockaway saber top left
	BOTH_K1_S1_TR_MD,
	//# knockaway saber top right

	BOTH_SLAP_R,
	BOTH_SLAP_L,

	BOTH_FORCE_REPULSE,

	BOTH_MEDITATE_SABER,
	BOTH_MEDITATE_SABER_END,

	BOTH_SWEEP_KICK,
	BOTH_FLYING_KICK,
	BOTH_KICK_F_MD,

	BOTH_DUAL_PUSH,

	// Getting rid of the debug error by using UN registered animations
	BOTH_STAREUP,
	BOTH_STAREDOWN,
	BOTH_SABERPULLOUT1,
	BOTH_SABERPULLOUT2,
	BOTH_BACKFLIP_FAR,
	BOTH_HANGING,
	BOTH_DEFLECTING,
	BOTH_SABERPULL_HOLD,
	//# Use off-hand to do force power.

	BOTH_SABERSTAFF_WALK_STANCE,

	BOTH_SABER_IDLE_STANCE,
	BOTH_SABER_IDLE_STANCE_STAFF,
	BOTH_SABER_IDLE_STANCE_DUAL,

	PLAYER_SURRENDER_START,
	//# arms up
	PLAYER_SURRENDER_STOP,
	//# arms back down

	BOTH_WALK1_STICK,
	//# Normal yoda walk

	//New Bolt block anims

	// One Hand Backsaber Style / staff replacement for starkiller

	BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_LEFT,
	BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_RIGHT,
	BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_LEFT,
	BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_RIGHT,
	BOTH_BOLT_BLOCK_BACKHAND_TOP_LEFT,
	BOTH_BOLT_BLOCK_BACKHAND_TOP_MIDDLE,
	BOTH_BOLT_BLOCK_BACKHAND_TOP_RIGHT,

	// Dual Lightsaber Style

	BOTH_BOLT_BLOCK_DUAL_BOTTOM_LEFT,
	BOTH_BOLT_BLOCK_DUAL_BOTTOM_RIGHT,
	BOTH_BOLT_BLOCK_DUAL_MIDDLE_LEFT,
	BOTH_BOLT_BLOCK_DUAL_MIDDLE_RIGHT,
	BOTH_BOLT_BLOCK_DUAL_TOP_LEFT,
	BOTH_BOLT_BLOCK_DUAL_TOP_MIDDLE,
	BOTH_BOLT_BLOCK_DUAL_TOP_RIGHT,

	// Staff Saber Style

	BOTH_BOLT_BLOCK_STAFF_BOTTOM_LEFT,
	BOTH_BOLT_BLOCK_STAFF_BOTTOM_RIGHT,
	BOTH_BOLT_BLOCK_STAFF_MIDDLE_LEFT,
	BOTH_BOLT_BLOCK_STAFF_MIDDLE_RIGHT,
	BOTH_BOLT_BLOCK_STAFF_TOP_LEFT,
	BOTH_BOLT_BLOCK_STAFF_TOP_MIDDLE,
	BOTH_BOLT_BLOCK_STAFF_TOP_RIGHT,

	// One Saber and one Hand Style

	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT,
	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT,

	// One Saber and two Hands Style

	BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT,
	BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT,
	BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT,
	BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT,
	BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT,
	BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE,
	BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT,

	//command anims
	BOTH_ATTACK_COMMAND,
	BOTH_ORDER_RECIVED,

	BOTH_SPRINT_BAZOOKA,
	BOTH_SPRINT_BLASTER,
	BOTH_SPRINT_DOUBLE_PISTOL,
	BOTH_SPRINT_GRENADE,
	BOTH_SPRINT_HEAVY,
	BOTH_SPRINT_MINIGUN,
	BOTH_SPRINT_PISTOL,

	BOTH_SPRINT_SINGLE_LIGHTSABER,
	BOTH_SPRINT_STAFF_LIGHTSABER,
	BOTH_SPRINT_DUAL_LIGHTSABER,

	BOTH_WALK1_MDA,

	BOTH_JOG_BAZOOKA,
	BOTH_JOG_BLASTER,
	BOTH_JOG_DOUBLE_PISTOL,
	BOTH_JOG_GRENADE,
	BOTH_JOG_HEAVY,
	BOTH_JOG_MINIGUN,
	BOTH_JOG_PISTOL,

	BOTH_WALK_BAZOOKA,
	BOTH_WALK_BLASTER,
	BOTH_WALK_DOUBLE_PISTOL,
	BOTH_WALK_GRENADE,
	BOTH_WALK_HEAVY,
	BOTH_WALK_MINIGUN,
	BOTH_WALK_PISTOL,

	BOTH_STANDYODA_STICK,
	BOTH_STANDYODAIDLE_STICK,

	BOTH_RELOAD,
	BOTH_RECHARGE,
	BOTH_RELOADFAIL,

	BOTH_RECHARGE_BAZOOKA,
	BOTH_RECHARGE_BLASTER,
	BOTH_RECHARGE_DOUBLE_PISTOL,
	BOTH_RECHARGE_HEAVY,
	BOTH_RECHARGE_MINIGUN,
	BOTH_RECHARGE_PISTOL,

	BOTH_RELOAD_BAZOOKA,
	BOTH_RELOAD_BLASTER,
	BOTH_RELOAD_DOUBLE_PISTOL,
	BOTH_RELOAD_HEAVY,
	BOTH_RELOAD_MINIGUN,
	BOTH_RELOAD_PISTOL,

	BOTH_RELOAD_FAIL_BAZOOKA,
	BOTH_RELOAD_FAIL_BLASTER,
	BOTH_RELOAD_FAIL_DOUBLE_PISTOL,
	BOTH_RELOAD_FAIL_HEAVY,
	BOTH_RELOAD_FAIL_MINIGUN,
	BOTH_RELOAD_FAIL_PISTOL,

	BOTH_STANCE_BAZOOKA,
	BOTH_STANCE_BAZOOKA_IDLE,
	BOTH_STANCE_BLASTER,
	BOTH_STANCE_BLASTER_IDLE,
	BOTH_STANCE_DOUBLE_PISTOL,
	BOTH_STANCE_DOUBLE_PISTOL_IDLE,
	BOTH_STANCE_GRENADE,
	BOTH_STANCE_GRENADE_IDLE,
	BOTH_STANCE_HEAVY,
	BOTH_STANCE_HEAVY_IDLE,
	BOTH_STANCE_MINIGUN,
	BOTH_STANCE_MINIGUN_IDLE,
	BOTH_STANCE_PISTOL,
	BOTH_STANCE_PISTOL_IDLE,

	BOTH_STANCE_READY_BAZOOKA,
	BOTH_STANCE_READY_BAZOOKA_IDLE,
	BOTH_STANCE_READY_BLASTER,
	BOTH_STANCE_READY_BLASTER_IDLE,
	BOTH_STANCE_READY_DOUBLE_PISTOL,
	BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE,
	BOTH_STANCE_READY_GRENADE,
	BOTH_STANCE_READY_GRENADE_IDLE,
	BOTH_STANCE_READY_HEAVY,
	BOTH_STANCE_READY_HEAVY_IDLE,
	BOTH_STANCE_READY_MINIGUN,
	BOTH_STANCE_READY_MINIGUN_IDLE,
	BOTH_STANCE_READY_PISTOL,
	BOTH_STANCE_READY_PISTOL_IDLE,

	BOTH_THERMAL_THROW_HEAVY,
	BOTH_THERMAL_THROW_WEAK,

	BOTH_ATTACK_BAZOOKA,
	BOTH_ATTACK_BLASTER,
	BOTH_ATTACK_DOUBLE_PISTOL_LEFT,
	BOTH_ATTACK_DOUBLE_PISTOL_RIGHT,
	BOTH_ATTACK_HEAVY,
	BOTH_ATTACK_MINIGUN,
	BOTH_ATTACK_PISTOL,

	BOTH_LEDGE_BIG_GRAB,
	BOTH_LEDGE_HOLD_IDLE,
	BOTH_STANDYODA_STICK_IDLE,

	BOTH_RIFLERELOAD,
	BOTH_RIFLERECHARGE,
	BOTH_RIFLEFAIL,

	BOTH_ROCKETRELOAD,
	BOTH_ROCKETCHARGE,
	BOTH_ROCKETFAIL,

	BOTH_PISTOLRELOAD,
	BOTH_PISTOLCHARGE,
	BOTH_PISTOLFAIL,

	TORSO_WEAPONREST2,
	TORSO_WEAPONREST3,
	TORSO_WEAPONREST4,

	BOTH_ATTACK_DUAL,
	BOTH_ATTACK_FP,
	BOTH_PF_GRENADE,

	BOTH_WALKBACK_PISTOL,
	BOTH_WALKBACK_BLASTER,
	BOTH_WALKBACK_HEAVY,
	BOTH_WALKBACK_GRENADE,

	BOTH_RUNBACK_PISTOL,
	BOTH_RUNBACK_BLASTER,
	BOTH_RUNBACK_HEAVY,
	BOTH_RUNBACK_GRENADE,

	BOTH_WALKBACK_DUALPISTOL,
	BOTH_RUNBACK_DUALPISTOL,

	BOTH_READY_DUAL,

	BOTH_2PISTOLCHARGE,
	BOTH_2PISTOLFAIL,
	BOTH_2PISTOLRELOAD,

	BOTH_WEAPONREST2P,
	TORSO_WEAPONIDLE2P,

	BOTH_GRAPPLE_FIRE,
	BOTH_GRAPPLE_PULL,

	BOTH_STAND_SABER_ON,
	BOTH_STAND_SABER_ON_IDLE,
	BOTH_STAND_SABER_ON_DUELS,
	BOTH_STAND_SABER_ON_IDLE_DUELS,
	BOTH_STAND_SABER_ON_STAFF,
	BOTH_STAND_SABER_ON_IDLE_STAFF,

	BOTH_STAND_BLOCKING_ON,
	BOTH_STAND_BLOCKING_ON_DUAL,
	BOTH_STAND_BLOCKING_ON_STAFF,

	BOTH_STAND_SABER_OFF_IDLE,
	BOTH_STAND_SABER_OFF,

	BOTH_S1_S7_AMD,
	//#	From stand1 to saberstaff stance - turning on your saberstaff

	BOTH_STAND_BLOCKING_ON_FORWARD,
	BOTH_STAND_BLOCKING_ON_BACK,
	BOTH_STAND_BLOCKING_ON_RIGHT,
	BOTH_STAND_BLOCKING_ON_LEFT,

	BOTH_STAND_BLOCKING_ON_DUAL_FORWARD,
	BOTH_STAND_BLOCKING_ON_DUAL_BACK,
	BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,
	BOTH_STAND_BLOCKING_ON_DUAL_LEFT,

	BOTH_STAND_BLOCKING_ON_STAFF_FORWARD,
	BOTH_STAND_BLOCKING_ON_STAFF_BACK,
	BOTH_STAND_BLOCKING_ON_STAFF_RIGHT,
	BOTH_STAND_BLOCKING_ON_STAFF_LEFT,

	BOTH_RELOAD_DEKA,

	//  NEW KATA ANIMS FOR ANIMATION SYSTEM
	///////////////////////////////////////
	BOTH_A6_SABERPROTECT_GRIEV,
	///////////////////////////////////////////
	BOTH_STABDOWN_WINDU,
	BOTH_SMASHDOWN_DUAL,
	BOTH_SMASHDOWN_SINGLE,
	BOTH_SMASHDOWN_STAFF,
	//////////////////////////////////////////
		// ANAKIN CS_ANAKIN
	BOTH_A2_SPECIAL_ANI,
	BOTH_WALK1_ANI,
	BOTH_WALK2_ANI,
	BOTH_WALK_DUAL_ANI,
	BOTH_RUN1_ANI,
	BOTH_RUN2_ANI,
	BOTH_RUN_DUAL_ANI,
	BOTH_RUN_STAFF_ANI,
	BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,
	BOTH_SPRINT_STAFF_LIGHTSABER_ANI,
	BOTH_STAND2IDLE1_ANI,
	BOTH_STAND9IDLE1_ANI,
	BOTH_STAND_BLOCKING_ON_ANI,
	BOTH_STAND_BLOCKING_ON_LEFT_ANI,
	BOTH_STAND_BLOCKING_ON_RIGHT_ANI,
	BOTH_STAND_BLOCKING_ON_FORWARD_ANI,
	BOTH_STAND_BLOCKING_ON_BACK_ANI,
	BOTH_STAND_BLOCKING_ON_DUAL_ANI,
	BOTH_SABERFAST_STANCE_JKA_ANI,
	BOTH_SABERDESANN_STANCE_JKA_ANI,
	BOTH_SABERSINGLECROUCH_ANI,
	BOTH_SABERSLOW_STANCE_JKA_ANI,
	BOTH_FLIP_B_ANI,
	BOTH_FLIP_F_ANI,
	BOTH_FLIP_L_ANI,
	BOTH_FLIP_R_ANI,
	BOTH_FORCEGRIP_RELEASE_ANI,
	BOTH_FORCEGRIP1_ANI,
	BOTH_INAIR1_ANI,
	BOTH_JUMP1_ANI,
	BOTH_LAND1_ANI,
	BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT_ANI,
	BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT_ANI,
	BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT_ANI,
	BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT_ANI,
	BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT_ANI,
	BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE_ANI,
	BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT_ANI,
	//////////////////////////////////////////
		// BATTLEDROID CS_BATTLEDROID
	BOTH_ATTACK3_BDROID,
	BOTH_ATTACK4_BDROID,
	BOTH_GUARD_IDLE1_BDROID,
	BOTH_RIFLEFAIL_BDROID,
	BOTH_RIFLERECHARGE_BDROID,
	BOTH_RIFLERELOAD_BDROID,
	BOTH_RUN_DUAL_BDROID,
	BOTH_RUN_STAFF_BDROID,
	BOTH_RUN1_BDROID,
	BOTH_RUN2_BDROID,
	BOTH_SABERSTAFF_STANCE_JKA_BDROID,
	BOTH_SABERSTAFF_WALK_STANCE_BDROID,
	BOTH_SABERSTAFFCROUCH_BDROID,
	BOTH_SPRINT_BAZOOKA_BDROID,
	BOTH_SPRINT_BDROID,
	BOTH_SPRINT_BLASTER_BDROID,
	BOTH_SPRINT_DOUBLE_PISTOL_BDROID,
	BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,
	BOTH_SPRINT_GRENADE_BDROID,
	BOTH_SPRINT_HEAVY_BDROID,
	BOTH_SPRINT_MINIGUN_BDROID,
	BOTH_SPRINT_PISTOL_BDROID,
	BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID,
	BOTH_SPRINT_STAFF_LIGHTSABER_BDROID,
	BOTH_STAND1_BDROID,
	BOTH_STAND1IDLE1_BDROID,
	BOTH_STAND3_BDROID,
	BOTH_STAND3IDLE1_BDROID,
	BOTH_WALK_BAZOOKA_BDROID,
	BOTH_WALK_BLASTER_BDROID,
	BOTH_WALK_DOUBLE_PISTOL_BDROID,
	BOTH_WALK_DUAL_BDROID,
	BOTH_WALK_GRENADE_BDROID,
	BOTH_WALK_HEAVY_BDROID,
	BOTH_WALK_MINIGUN_BDROID,
	BOTH_WALK_PISTOL_BDROID,
	BOTH_WALK1_BDROID,
	BOTH_WALK1_MDA_BDROID,
	BOTH_WALK2_BDROID,
	BOTH_WEAPONIDLE3_BDROID,
	TORSO_WEAPONIDLE3_BDROID,
	TORSO_WEAPONIDLE4_BDROID,
	TORSO_WEAPONREADY3_BDROID,
	TORSO_WEAPONREADY4_BDROID,
	TORSO_WEAPONREST3_BDROID,
	TORSO_WEAPONREST4_BDROID,

	//////////////////////////////////////////
		// BEN CS_BENKENOBI
	BOTH_RUN1_BEN,
	BOTH_RUN2_BEN,
	BOTH_WALK1_BEN,
	BOTH_WALK2_BEN,
	BOTH_STAND_BLOCKING_ON_BEN,
	BOTH_SHOWOFF_FAST_BEN,
	BOTH_SABERFAST_STANCE_JKA_BEN,
	BOTH_SABERTAVION_STANCE_JKA_BEN,
	BOTH_SABERSLOW_STANCE_JKA_BEN,
	BOTH_SABERSTAFF_STANCE_BEN,
	BOTH_SPRINT_BEN,
	BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,
	BOTH_SPRINT_DUAL_LIGHTSABER_BEN,
	BOTH_STAND_BLOCKING_ON_BACK_BEN,
	BOTH_WALK_STAFF_BEN,
	BOTH_PISTOLCHARGE_BEN,
	BOTH_RUN_DUAL_BEN,
	BOTH_RUN_STAFF_BEN,
	BOTH_STAND2IDLE1_BEN,
	BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,
	BOTH_STAND_BLOCKING_ON_DUAL_BEN,
	BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN,
	BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,
	BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,
	BOTH_STAND_BLOCKING_ON_FORWARD_BEN,
	BOTH_STAND_BLOCKING_ON_LEFT_BEN,
	BOTH_STAND_BLOCKING_ON_RIGHT_BEN,
	BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN,
	BOTH_STAND_BLOCKING_ON_STAFF_BEN,
	BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN,
	BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN,
	BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN,
	//////////////////////////////////////////
	//////////////////////////////////////////
		// CAL KESTIS CS_CAL_KESTIS
	BOTH_FORCEPULL_CAL,
	BOTH_FORCEPUSH_CAL,
	BOTH_MINDTRICK1_CAL,
	BOTH_MINDTRICK2_CAL,
	BOTH_RUN2_CAL,
	BOTH_S1_S7_CAL,
	BOTH_SABER_IDLE_STANCE_CAL,
	BOTH_SABERDESANN_STANCE_JKA_CAL,
	BOTH_SABERDUAL_STANCE_JKA_CAL,
	BOTH_SABERFAST_STANCE_JKA_CAL,
	BOTH_SABERSTAFF_STANCE_JKA_CAL,
	BOTH_SABERSTAFF_WALK_STANCE_CAL,
	BOTH_SPRINT_SINGLE_LIGHTSABER_CAL,
	BOTH_SPRINT_STAFF_LIGHTSABER_CAL,
	BOTH_STAND_BLOCKING_ON_BACK_CAL,
	BOTH_STAND_BLOCKING_ON_CAL,
	BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL,
	BOTH_STAND_BLOCKING_ON_DUAL_CAL,
	BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL,
	BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL,
	BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL,
	BOTH_STAND_BLOCKING_ON_FORWARD_CAL,
	BOTH_STAND_BLOCKING_ON_LEFT_CAL,
	BOTH_STAND_BLOCKING_ON_RIGHT_CAL,
	BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL,
	BOTH_STAND_BLOCKING_ON_STAFF_CAL,
	BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL,
	BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL,
	BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL,
	BOTH_STAND1IDLE1_CAL,
	BOTH_STAND1TO2_CAL,
	BOTH_STAND2IDLE1_CAL,
	BOTH_STAND2TO1_CAL,
	BOTH_WALK1_CAL,
	BOTH_WALK2_CAL,
	//////////////////////////////////////////
		// CLONE TROOPER CS_CLONETROOPER
	BOTH_ATTACK2_CLO,
	TORSO_WEAPONIDLE2_CLO,
	TORSO_WEAPONREADY2_CLO,
	TORSO_WEAPONREST2_CLO,
	//////////////////////////////////////////
		// DARK FORCES 2 CS_DARKFORCES2
	BOTH_FORCEPULL_DF2,
	BOTH_FORCEPUSH_DF2,
	BOTH_SABERDESANN_STANCE_JKA_DF2,
	BOTH_SABERDUAL_STANCE_JKA_DF2,
	BOTH_SABERDUALCROUCH_DF2,
	BOTH_SABERFAST_STANCE_JKA_DF2,
	BOTH_SABERSINGLECROUCH_DF2,
	BOTH_SABERSLOW_STANCE_JKA_DF2,
	BOTH_SABERSTAFF_STANCE_JKA_DF2,
	BOTH_SABERTAVION_STANCE_JKA_DF2,
	BOTH_STAND2IDLE1_DF2,
	//////////////////////////////////////////
		// COUNT DOOKU CS_COUNT_DOOKU
	BOTH_ATTACK_MIDDLE_RIGHT_TO_MIDDLE_LEFT_DOOKU,
	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_DOOKU,
	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_DOOKU,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_DOOKU,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_DOOKU,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_DOOKU,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_DOOKU,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_DOOKU,
	BOTH_ENGAGETAUNT_DOOKU,
	BOTH_FORCEGRIP1_DOOKU,
	BOTH_FORCELIGHTNING_DOOKU,
	BOTH_FORCELIGHTNING_HOLD_DOOKU,
	BOTH_FORCELIGHTNING_RELEASE_DOOKU,
	BOTH_FORCEPULL_DOOKU,
	BOTH_FORCEPUSH_DOOKU,
	BOTH_MINDTRICK2_DOOKU,
	BOTH_RUN2_DOOKU,
	BOTH_SABERDESANN_STANCE_JKA_DOOKU,
	BOTH_SABERFAST_STANCE_JKA_DOOKU,
	BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU,
	BOTH_STAND_BLOCKING_ON_BACK_DOOKU,
	BOTH_STAND_BLOCKING_ON_DOOKU,
	BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU,
	BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,
	BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,
	BOTH_STAND1TO2_DOOKU,
	BOTH_STAND2TO1_DOOKU,
	BOTH_TOP_LEFT_BOTTOM_RIGHT_DOOKU,
	BOTH_WALK1_DOOKU,
	BOTH_WALK2_DOOKU,
	//////////////////////////////////////////
		// GALEN MAREK CS_GALEN_MAREK
	BOTH_A7__L__R_GALEN,
	BOTH_A7__R__L_GALEN,
	BOTH_A7_BL_TR_GALEN,
	BOTH_A7_BR_TL_GALEN,
	BOTH_A7_SLAP_L_GALEN,
	BOTH_A7_SLAP_R_GALEN,
	BOTH_A7_T__B__GALEN,
	BOTH_A7_TL_BR_GALEN,
	BOTH_A7_TR_BL_GALEN,
	BOTH_ATTACK_COMMAND_GALEN,
	BOTH_BLOCK_L_STAFF_GALEN,
	BOTH_BLOCK_R_STAFF_GALEN,
	BOTH_DASH_B_GALEN,
	BOTH_DASH_F_GALEN,
	BOTH_DASH_L_GALEN,
	BOTH_DASH_R_GALEN,
	BOTH_DUAL_PUSH_GALEN,
	BOTH_FLAMETHROWER_GALEN,
	BOTH_FLIP_B_GALEN,
	BOTH_FLIP_F_GALEN,
	BOTH_FLIP_L_GALEN,
	BOTH_FLIP_R_GALEN,
	BOTH_FLYING_KICK_GALEN,
	BOTH_FORCE_2HANDEDLIGHTNING_GALEN,
	BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN,
	BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN,
	BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN,
	BOTH_FORCE_REPULSE_GALEN,
	BOTH_FORCEGRIP_RELEASE_GALEN,
	BOTH_FORCEGRIP1_GALEN,
	BOTH_FORCELIGHTNING_GALEN,
	BOTH_FORCELIGHTNING_HOLD_GALEN,
	BOTH_FORCELIGHTNING_RELEASE_GALEN,
	BOTH_FORCEPULL_GALEN,
	BOTH_FORCEPUSH_GALEN,
	BOTH_GRAPPLE_FIRE_GALEN,
	BOTH_GRAPPLE_PULL_GALEN,
	BOTH_INAIR1_GALEN,
	BOTH_INAIRLEFT1_GALEN,
	BOTH_INAIRRIGHT1_GALEN,
	BOTH_JOG_BAZOOKA_GALEN,
	BOTH_JOG_BLASTER_GALEN,
	BOTH_JOG_DOUBLE_PISTOL_GALEN,
	BOTH_JOG_GRENADE_GALEN,
	BOTH_JOG_HEAVY_GALEN,
	BOTH_JOG_MINIGUN_GALEN,
	BOTH_JOG_PISTOL_GALEN,
	BOTH_JUMP1_GALEN,
	BOTH_K1_S1_TL_MD_GALEN,
	BOTH_K1_S1_TR_MD_GALEN,
	BOTH_KICK_F_MD_GALEN,
	BOTH_LAND1_GALEN,
	BOTH_LEDGE_BIG_GRAB_GALEN,
	BOTH_LEDGE_GRAB_GALEN,
	BOTH_LEDGE_HOLD_GALEN,
	BOTH_LEDGE_HOLD_IDLE_GALEN,
	BOTH_LEDGE_JEDIPULL_GALEN,
	BOTH_LEDGE_LEFT_GALEN,
	BOTH_LEDGE_MERCPULL_GALEN,
	BOTH_LEDGE_RIGHT_GALEN,
	BOTH_ORDER_RECIVED_GALEN,
	BOTH_P1_S1_B__GALEN,
	BOTH_P6_S1_B__GALEN,
	BOTH_P7_S1_B__GALEN,
	BOTH_P7_S7_BL_MD_GALEN,
	BOTH_P7_S7_BR_MD_GALEN,
	BOTH_P7_S7_T__MD_GALEN,
	BOTH_P7_S7_TL_MD_GALEN,
	BOTH_P7_S7_TR_MD_GALEN,
	BOTH_R7__L_S7_GALEN,
	BOTH_R7__R_S7_GALEN,
	BOTH_R7_B__S7_GALEN,
	BOTH_R7_BL_S7_GALEN,
	BOTH_R7_BR_S7_GALEN,
	BOTH_R7_TL_S7_GALEN,
	BOTH_R7_TR_S7_GALEN,
	BOTH_RUN_DUAL_GALEN,
	BOTH_RUN2_GALEN,
	BOTH_RUNBACK_DUAL_GALEN,
	BOTH_RUNBACK2_GALEN,
	BOTH_S1_S6_GALEN,
	BOTH_S1_S7_GALEN,
	BOTH_S6_S1_GALEN,
	BOTH_S7_S1_GALEN,
	BOTH_S7_S7__L_GALEN,
	BOTH_S7_S7__R_GALEN,
	BOTH_S7_S7_BL_GALEN,
	BOTH_S7_S7_BR_GALEN,
	BOTH_S7_S7_T__GALEN,
	BOTH_S7_S7_TL_GALEN,
	BOTH_S7_S7_TR_GALEN,
	BOTH_SABER_IDLE_STANCE_GALEN,
	BOTH_SABERDUAL_STANCE_JKA_GALEN,
	BOTH_SABERDUALCROUCH_GALEN,
	BOTH_SABERPULL_GALEN,
	BOTH_SABERSLOW_STANCE_JKA_GALEN,
	BOTH_SABERSTAFF_STANCE_JKA_GALEN,
	BOTH_SABERSTAFF_WALK_STANCE_GALEN,
	BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,
	BOTH_SPRINT_GALEN,
	BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN,
	BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,
	BOTH_STAND_BLOCKING_ON_BACK_GALEN,
	BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN,
	BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN,
	BOTH_STAND_BLOCKING_ON_DUAL_GALEN,
	BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN,
	BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN,
	BOTH_STAND_BLOCKING_ON_FORWARD_GALEN,
	BOTH_STAND_BLOCKING_ON_GALEN,
	BOTH_STAND_BLOCKING_ON_LEFT_GALEN,
	BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,
	BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN,
	BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN,
	BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN,
	BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN,
	BOTH_STAND1IDLE1_GALEN,
	BOTH_STAND1TO2_GALEN,
	BOTH_STAND2IDLE1_GALEN,
	BOTH_STAND2TO1_GALEN,
	BOTH_SWEEP_KICK_GALEN,
	BOTH_WALK_DUAL_GALEN,
	BOTH_WALK1_GALEN,
	BOTH_WALK2_GALEN,
	BOTH_WALKBACK_DUAL_GALEN,
	//////////////////////////////////////////
		// QUI-GON JINN CS_QUI_GON_JINN
	BOTH_SABERSLOW_STANCE_JKA_GON,
	BOTH_STAND2IDLE1_GON,
	//////////////////////////////////////////
		// GRIEVOUS CS_GRIEVOUS
	BOTH_JUMPATTACK6_GRIEV,
	BOTH_RUN1_GRIEV,
	BOTH_RUN2_GRIEV,
	BOTH_RUNBACK2_GRIEV,
	BOTH_S1_S6_GRIEV,
	BOTH_S1_S7_GRIEV,
	BOTH_SABER_IDLE_STANCE_GRIEV,
	BOTH_SABERDUAL_STANCE_JKA_GRIEV,
	BOTH_SABERFAST_STANCE_JKA_GRIEV,
	BOTH_SABERSTAFF_WALK_STANCE_GRIEV,
	BOTH_SPINATTACK6_GRIEV,
	BOTH_SPRINT_GRIEV,
	BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV,
	BOTH_STAND_BLOCKING_ON_BACK_GRIEV,
	BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV,
	BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV,
	BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,
	BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV,
	BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV,
	BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV,
	BOTH_STAND_BLOCKING_ON_GRIEV,
	BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,
	BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,
	BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,
	BOTH_STAND_SABER_ON_IDLE_GRIEV,
	BOTH_STAND1_TALK3_GRIEV,
	BOTH_STAND1IDLE1_GRIEV,
	BOTH_STAND1TO2_GRIEV,
	BOTH_WALK1_GRIEV,
	BOTH_WALK2_GRIEV,
	BOTH_WALKBACK1_GRIEV,
	BOTH_WALKBACK2_GRIEV,
	//////////////////////////////////////////
		// JANGO FETT CS_JANGO
	BOTH_2PISTOLCHARGE_JANGO,
	BOTH_2PISTOLFAIL_JANGO,
	BOTH_2PISTOLRELOAD_JANGO,
	BOTH_ATTACK_DUAL_JANGO,
	BOTH_ATTACK_FP_JANGO,
	BOTH_ATTACK2_JANGO,
	BOTH_FLAMETHROWER_JANGO,
	BOTH_GUARD_IDLE1_JANGO,
	BOTH_PISTOLCHARGE_JANGO,
	BOTH_PISTOLFAIL_JANGO,
	BOTH_PISTOLRELOAD_JANGO,
	BOTH_READY_DUAL_JANGO,
	BOTH_SABER_IDLE_STANCE_JANGO,
	BOTH_STAND_BLOCKING_ON_BACK_JANGO,
	BOTH_STAND_BLOCKING_ON_DUAL_JANGO,
	BOTH_STAND_BLOCKING_ON_JANGO,
	BOTH_STAND1IDLE1_JANGO,
	BOTH_STAND3IDLE1_JANGO,
	BOTH_WALK1_JANGO,
	BOTH_WALK2_JANGO,
	BOTH_WEAPONREST2P_JANGO,
	TORSO_WEAPONIDLE2_JANGO,
	TORSO_WEAPONIDLE2P_JANGO,
	TORSO_WEAPONREADY2_JANGO,
	TORSO_WEAPONREST2_JANGO,
	TORSO_WEAPONREST3_JANGO,
	TORSO_WEAPONREST4_JANGO,
	//////////////////////////////////////////
		// KOTOR CS_KOTOR
	BOTH_SABERDUAL_STANCE_JKA_KOTOR,
	BOTH_SABERDUALCROUCH_KOTOR,
	BOTH_SABERFAST_STANCE_JKA_KOTOR,
	BOTH_SABERSLOW_STANCE_JKA_KOTOR,
	BOTH_SABERSTAFF_STANCE_JKA_KOTOR,
	BOTH_SABERSTAFFCROUCH_KOTOR,
	BOTH_STAND2IDLE1_KOTOR,
	//////////////////////////////////////////
		// LUKE SKYWALKER CS_LUKE_SKYWALKER
	BOTH_SABERFAST_STANCE_JKA_LUKE,
	BOTH_SABERSLOW_STANCE_JKA_LUKE,
	BOTH_STAND2IDLE1_LUKE,
	//////////////////////////////////////////
		// MACE WINDU CS_MACE_WINDU
	BOTH_SABERDESANN_STANCE_JKA_MACE,
	BOTH_SABERFAST_STANCE_JKA_MACE,
	BOTH_SABERTAVION_STANCE_JKA_MACE,
	BOTH_STAND2IDLE1_MACE,
	//////////////////////////////////////////
		// MAUL CS_MAUL
	BOTH_FORCEGRIP_RELEASE_MAUL,
	BOTH_FORCEGRIP1_MAUL,
	BOTH_FORCEPULL_MAUL,
	BOTH_FORCEPUSH_MAUL,
	BOTH_INAIR1_MAUL,
	BOTH_JUMP1_MAUL,
	BOTH_LAND1_MAUL,
	BOTH_RUN_STAFF_MAUL,
	BOTH_RUN1_MAUL,
	BOTH_RUNBACK_STAFF_MAUL,
	BOTH_S1_S6_MAUL,
	BOTH_S1_S7_MAUL,
	BOTH_S6_S1_MAUL,
	BOTH_S7_S1_MAUL,
	BOTH_SABER_IDLE_STANCE_MAUL,
	BOTH_SABERDUAL_STANCE_JKA_MAUL,
	BOTH_SABERFAST_STANCE_JKA_MAUL,
	BOTH_SABERPULL_MAUL,
	BOTH_SABERSLOW_STANCE_JKA_MAUL,
	BOTH_SABERSTAFF_STANCE_JKA_MAUL,
	BOTH_SABERSTAFF_WALK_STANCE_MAUL,
	BOTH_SABERTAVION_STANCE_JKA_MAUL,
	BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,
	BOTH_SPRINT_MAUL,
	BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,
	BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,
	BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL,
	BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL,
	BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL,
	BOTH_STAND_BLOCKING_ON_STAFF_MAUL,
	BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL,
	BOTH_STAND1IDLE1_MAUL,
	BOTH_STAND1TO2_MAUL,
	BOTH_STAND2TO1_MAUL,
	BOTH_WALK_DUAL_MAUL,
	BOTH_WALK_STAFF_MAUL,
	BOTH_WALK1_MAUL,
	BOTH_WALK2_MAUL,
	BOTH_WALKBACK_DUAL_MAUL,
	BOTH_WALKBACK_STAFF_MAUL,
	//////////////////////////////////////////
		// MOVIEDUELS CS_MOVIEDUELS
	BOTH_SABERDUAL_STANCE_JKA_MD,
	BOTH_SABERSTAFF_STANCE_JKA_MD,
	BOTH_STAND_SABER_ON_IDLE_MD,
	BOTH_STAND2IDLE1_MD,
	BOTH_STAND9IDLE1_MD,
	//////////////////////////////////////////
		// OBI-WAN CS_OBIWAN
	BOTH_SABERFAST_STANCE_JKA_OBI,
	BOTH_SABERSINGLECROUCH_OBI,
	BOTH_SABERSLOW_STANCE_JKA_OBI,
	BOTH_STAND2IDLE1_OBI,
	//////////////////////////////////////////
		// OBI-WAN EP3 CS_OBIWAN_EP3
	BOTH_FORCEPULL_OBI3,
	BOTH_FORCEPUSH_OBI3,
	BOTH_MINDTRICK1_OBI3,
	BOTH_MINDTRICK2_OBI3,
	BOTH_RUN1_OBI3,
	BOTH_RUN2_OBI3,
	BOTH_SABERFAST_STANCE_JKA_OBI3,
	BOTH_SABERSINGLECROUCH_OBI3,
	BOTH_SABERSLOW_STANCE_JKA_OBI3,
	BOTH_SABERTAVION_STANCE_JKA_OBI3,
	BOTH_SHOWOFF_FAST_OBI3,
	BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,
	BOTH_STAND2IDLE1_OBI3,
	BOTH_WALK1_OBI3,
	BOTH_WALK2_OBI3,
	//////////////////////////////////////////
		// PALPATINE CS_PALPATINE
	BOTH_CEILING_DROP_PAL,
	BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL,
	BOTH_FORCE_2HANDEDLIGHTNING_PAL,
	BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL,
	BOTH_FORCE_2HANDEDLIGHTNING_START_PAL,
	BOTH_FORCEGRIP1_PAL,
	BOTH_FORCEJUMP1_PAL,
	BOTH_FORCELAND1_PAL,
	BOTH_FORCELEAP2_T__B__PAL,
	BOTH_FORCELIGHTNING_PAL,
	BOTH_FORCEPULL_PAL,
	BOTH_FORCEPUSH_PAL,
	BOTH_MINDTRICK2_PAL,
	BOTH_RUN1_PAL,
	BOTH_S1_S6_PAL,
	BOTH_S6_S1_PAL,
	BOTH_SABER_IDLE_STANCE_PAL,
	BOTH_SABERDUAL_STANCE_JKA_PAL,
	BOTH_SABERFAST_STANCE_JKA_PAL,
	BOTH_SABERSLOW_STANCE_JKA_PAL,
	BOTH_SPRINT_DUAL_LIGHTSABER_PAL,
	BOTH_SPRINT_PAL,
	BOTH_SPRINT_SINGLE_LIGHTSABER_PAL,
	BOTH_SPRINT_STAFF_LIGHTSABER_PAL,
	BOTH_STAND1IDLE1_PAL,
	BOTH_STAND1TO2_PAL,
	BOTH_STAND2IDLE1_PAL,
	BOTH_STAND2TO1_PAL,
	BOTH_WALK_STAFF_PAL,
	BOTH_WALK1_MDA_PAL,
	BOTH_WALK1_PAL,
	BOTH_WALK2_PAL,
	//////////////////////////////////////////
		// REBELS CS_REBELS
	BOTH_ATTACK2_REB,
	TORSO_WEAPONIDLE2_REB,
	TORSO_WEAPONREADY2_REB,
	TORSO_WEAPONREST2_REB,
	//////////////////////////////////////////
		// KYLO REN CS_KYLO_REN
	BOTH_FORCEGRIP1_REN,
	BOTH_FORCEPULL_REN,
	BOTH_FORCEPUSH_REN,
	BOTH_RUN2_REN,
	BOTH_SABERFAST_STANCE_JKA_REN,
	BOTH_SABERSINGLECROUCH_REN,
	BOTH_SABERSLOW_STANCE_JKA_REN,
	BOTH_SABERTAVION_STANCE_JKA_REN,
	BOTH_SHOWOFF_FAST_REN,
	BOTH_SPRINT_SINGLE_LIGHTSABER_REN,
	BOTH_STAND1TO2_REN,
	BOTH_STAND2IDLE1_REN,
	BOTH_STAND2TO1_REN,
	BOTH_WALK1_REN,
	BOTH_WALK2_REN,
	//////////////////////////////////////////
		// REY CS_REY
	BOTH_RUN_DUAL_REY,
	BOTH_RUN_STAFF_REY,
	BOTH_RUN1_REY,
	BOTH_RUN2_REY,
	BOTH_SABERFAST_STANCE_JKA_REY,
	BOTH_SABERSINGLECROUCH_REY,
	BOTH_SABERSLOW_STANCE_JKA_REY,
	BOTH_SPRINT_SINGLE_LIGHTSABER_REY,
	BOTH_STAND_BLOCKING_ON_BACK_REY,
	BOTH_STAND_BLOCKING_ON_FORWARD_REY,
	BOTH_STAND_BLOCKING_ON_LEFT_REY,
	BOTH_STAND_BLOCKING_ON_REY,
	BOTH_STAND_BLOCKING_ON_RIGHT_REY,
	BOTH_STAND2IDLE1_REY,
	BOTH_WALK1_REY,
	BOTH_WALK2_REY,
	//
		// Darth Vader CS_VADER
	BOTH_RUN1_VADER,
	BOTH_WALK1_VADER,
	BOTH_WALK2_VADER,
	BOTH_SPRINT_VADER,
	BOTH_SPRINT_SINGLE_LIGHTSABER_VADER,
	BOTH_SABER_IDLE_STANCE_VADER,
	BOTH_SABERFAST_STANCE_JKA_VADER,
	BOTH_SABERSLOW_STANCE_JKA_VADER,
	BOTH_SABERTAVION_STANCE_JKA_VADER,
	BOTH_STAND_BLOCKING_ON_VADER,
	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_VADER,
	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_VADER,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_VADER,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_VADER,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_VADER,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_VADER,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_VADER,
	BOTH_CEILING_DROP_VADER,
	BOTH_FORCEGRIP1_VADER,
	BOTH_FORCEGRIP3THROW_VADER,
	BOTH_FORCEJUMP1_VADER,
	BOTH_FORCELAND1_VADER,
	BOTH_FORCEPULL_VADER,
	BOTH_FORCEPUSH_VADER,
	BOTH_INAIR1_VADER,
	BOTH_JUMP1_VADER,
	BOTH_LAND1_VADER,
	BOTH_RUNBACK1_VADER,
	BOTH_RUNBACK2_VADER,
	BOTH_SABERPULL_VADER,
	BOTH_SABERSINGLECROUCH_VADER,
	BOTH_STAND_BLOCKING_ON_BACK_VADER,
	BOTH_STAND_BLOCKING_ON_FORWARD_VADER,
	BOTH_STAND_BLOCKING_ON_LEFT_VADER,
	BOTH_STAND_BLOCKING_ON_RIGHT_VADER,
	BOTH_STAND1IDLE1_VADER,
	BOTH_STAND1TO2_VADER,
	BOTH_STAND2IDLE1_VADER,
	BOTH_STAND2TO1_VADER,
	BOTH_WALKBACK1_VADER,
	//////////////////////////////////////////
		// YODA CS_YODA
	BOTH_A1_SPECIAL_YODA,
	BOTH_A5__L__R_YODA,
	BOTH_A5__R__L_YODA,
	BOTH_A5_BL_TR_YODA,
	BOTH_A5_BR_TL_YODA,
	BOTH_A5_T__B__YODA,
	BOTH_A5_TL_BR_YODA,
	BOTH_A5_TR_BL_YODA,
	BOTH_T5__L__R_YODA,
	BOTH_T5__R__L_YODA,
	BOTH_T5_BL__R_YODA,
	BOTH_T5_BL_TR_YODA,
	BOTH_T5_BR_TL_YODA,
	BOTH_T5_TL_BR_YODA,
	BOTH_CIN_103_YODA,
	BOTH_FORCEPULL_YODA,
	BOTH_FORCEPUSH_YODA,
	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_YODA,
	BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_YODA,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_YODA,
	BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_YODA,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_YODA,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_YODA,
	BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_YODA,
	BOTH_INAIR1_YODA,
	BOTH_JUMP1_YODA,
	BOTH_LAND1_YODA,
	BOTH_MINDTRICK1_YODA,
	BOTH_MINDTRICK2_YODA,
	BOTH_RUN1_YODA,
	BOTH_RUN2_YODA,
	BOTH_RUNBACK2_YODA,
	BOTH_SABER_IDLE_STANCE_YODA,
	BOTH_SABERPULL_YODA,
	BOTH_SABERTAVION_STANCE_JKA_YODA,
	BOTH_STAND_BLOCKING_ON_YODA,
	BOTH_SPRINT_SINGLE_LIGHTSABER_YODA,
	BOTH_SPRINT_YODA,
	BOTH_STAND_BLOCKING_ON_BACK_YODA,
	BOTH_STAND_BLOCKING_ON_FORWARD_YODA,
	BOTH_STAND_BLOCKING_ON_RIGHT_YODA,
	BOTH_STAND_BLOCKING_ON_LEFT_YODA,
	BOTH_STAND1IDLE1_YODA,
	BOTH_STAND1TO2_YODA,
	BOTH_STAND2TO1_YODA,
	BOTH_WALK1_YODA,
	BOTH_WALK2_YODA,
	BOTH_WALKBACK2_YODA,
	BOTH_STANDYODAIDLE_STICK_YODA,
	BOTH_WALK1_STICK_YODA,
	//////////////////////////////////////////
	BOTH_FORCEJUMPDASH_START,
	BOTH_FORCEJUMPDASH_ATTACK,
	BOTH_FORCEJUMPDASH_LAND,

	//# #eol
	MAX_ANIMATIONS,
	MAX_TOTALANIMATIONS,
};
// --- Namen der Aufzaehlung mit BOTH_STAND1: anims.h:27-5698
static const struct { const char* name; int wert; } kAnimNamen[] = {
	{"FACE_TALK0", FACE_TALK0},
	{"FACE_TALK1", FACE_TALK1},
	{"FACE_TALK2", FACE_TALK2},
	{"FACE_TALK3", FACE_TALK3},
	{"FACE_TALK4", FACE_TALK4},
	{"FACE_ALERT", FACE_ALERT},
	{"FACE_SMILE", FACE_SMILE},
	{"FACE_FROWN", FACE_FROWN},
	{"FACE_DEAD", FACE_DEAD},
	{"BOTH_DEATH1", BOTH_DEATH1},
	{"BOTH_DEATH2", BOTH_DEATH2},
	{"BOTH_DEATH3", BOTH_DEATH3},
	{"BOTH_DEATH4", BOTH_DEATH4},
	{"BOTH_DEATH5", BOTH_DEATH5},
	{"BOTH_DEATH6", BOTH_DEATH6},
	{"BOTH_DEATH7", BOTH_DEATH7},
	{"BOTH_DEATH8", BOTH_DEATH8},
	{"BOTH_DEATH9", BOTH_DEATH9},
	{"BOTH_DEATH10", BOTH_DEATH10},
	{"BOTH_DEATH11", BOTH_DEATH11},
	{"BOTH_DEATH12", BOTH_DEATH12},
	{"BOTH_DEATH13", BOTH_DEATH13},
	{"BOTH_DEATH14", BOTH_DEATH14},
	{"BOTH_DEATH15", BOTH_DEATH15},
	{"BOTH_DEATH16", BOTH_DEATH16},
	{"BOTH_DEATH17", BOTH_DEATH17},
	{"BOTH_DEATH18", BOTH_DEATH18},
	{"BOTH_DEATH19", BOTH_DEATH19},
	{"BOTH_DEATH20", BOTH_DEATH20},
	{"BOTH_DEATH21", BOTH_DEATH21},
	{"BOTH_DEATH22", BOTH_DEATH22},
	{"BOTH_DEATH23", BOTH_DEATH23},
	{"BOTH_DEATH24", BOTH_DEATH24},
	{"BOTH_DEATH25", BOTH_DEATH25},
	{"BOTH_DEATHFORWARD1", BOTH_DEATHFORWARD1},
	{"BOTH_DEATHFORWARD2", BOTH_DEATHFORWARD2},
	{"BOTH_DEATHFORWARD3", BOTH_DEATHFORWARD3},
	{"BOTH_DEATHBACKWARD1", BOTH_DEATHBACKWARD1},
	{"BOTH_DEATHBACKWARD2", BOTH_DEATHBACKWARD2},
	{"BOTH_DEATHBACKWARD3", BOTH_DEATHBACKWARD3},
	{"BOTH_DEATH1IDLE", BOTH_DEATH1IDLE},
	{"BOTH_LYINGDEATH1", BOTH_LYINGDEATH1},
	{"BOTH_STUMBLEDEATH1", BOTH_STUMBLEDEATH1},
	{"BOTH_FALLDEATH1", BOTH_FALLDEATH1},
	{"BOTH_FALLDEATH1INAIR", BOTH_FALLDEATH1INAIR},
	{"BOTH_FALLDEATH1LAND", BOTH_FALLDEATH1LAND},
	{"BOTH_DEATH_ROLL", BOTH_DEATH_ROLL},
	{"BOTH_DEATH_FLIP", BOTH_DEATH_FLIP},
	{"BOTH_DEATH_SPIN_90_R", BOTH_DEATH_SPIN_90_R},
	{"BOTH_DEATH_SPIN_90_L", BOTH_DEATH_SPIN_90_L},
	{"BOTH_DEATH_SPIN_180", BOTH_DEATH_SPIN_180},
	{"BOTH_DEATH_LYING_UP", BOTH_DEATH_LYING_UP},
	{"BOTH_DEATH_LYING_DN", BOTH_DEATH_LYING_DN},
	{"BOTH_DEATH_FALLING_DN", BOTH_DEATH_FALLING_DN},
	{"BOTH_DEATH_FALLING_UP", BOTH_DEATH_FALLING_UP},
	{"BOTH_DEATH_CROUCHED", BOTH_DEATH_CROUCHED},
	{"BOTH_DEAD1", BOTH_DEAD1},
	{"BOTH_DEAD2", BOTH_DEAD2},
	{"BOTH_DEAD3", BOTH_DEAD3},
	{"BOTH_DEAD4", BOTH_DEAD4},
	{"BOTH_DEAD5", BOTH_DEAD5},
	{"BOTH_DEAD6", BOTH_DEAD6},
	{"BOTH_DEAD7", BOTH_DEAD7},
	{"BOTH_DEAD8", BOTH_DEAD8},
	{"BOTH_DEAD9", BOTH_DEAD9},
	{"BOTH_DEAD10", BOTH_DEAD10},
	{"BOTH_DEAD11", BOTH_DEAD11},
	{"BOTH_DEAD12", BOTH_DEAD12},
	{"BOTH_DEAD13", BOTH_DEAD13},
	{"BOTH_DEAD14", BOTH_DEAD14},
	{"BOTH_DEAD15", BOTH_DEAD15},
	{"BOTH_DEAD16", BOTH_DEAD16},
	{"BOTH_DEAD17", BOTH_DEAD17},
	{"BOTH_DEAD18", BOTH_DEAD18},
	{"BOTH_DEAD19", BOTH_DEAD19},
	{"BOTH_DEAD20", BOTH_DEAD20},
	{"BOTH_DEAD21", BOTH_DEAD21},
	{"BOTH_DEAD22", BOTH_DEAD22},
	{"BOTH_DEAD23", BOTH_DEAD23},
	{"BOTH_DEAD24", BOTH_DEAD24},
	{"BOTH_DEAD25", BOTH_DEAD25},
	{"BOTH_DEADFORWARD1", BOTH_DEADFORWARD1},
	{"BOTH_DEADFORWARD2", BOTH_DEADFORWARD2},
	{"BOTH_DEADBACKWARD1", BOTH_DEADBACKWARD1},
	{"BOTH_DEADBACKWARD2", BOTH_DEADBACKWARD2},
	{"BOTH_LYINGDEAD1", BOTH_LYINGDEAD1},
	{"BOTH_STUMBLEDEAD1", BOTH_STUMBLEDEAD1},
	{"BOTH_FALLDEAD1LAND", BOTH_FALLDEAD1LAND},
	{"BOTH_DEADFLOP1", BOTH_DEADFLOP1},
	{"BOTH_DEADFLOP2", BOTH_DEADFLOP2},
	{"BOTH_DISMEMBER_HEAD1", BOTH_DISMEMBER_HEAD1},
	{"BOTH_DISMEMBER_TORSO1", BOTH_DISMEMBER_TORSO1},
	{"BOTH_DISMEMBER_LLEG", BOTH_DISMEMBER_LLEG},
	{"BOTH_DISMEMBER_RLEG", BOTH_DISMEMBER_RLEG},
	{"BOTH_DISMEMBER_RARM", BOTH_DISMEMBER_RARM},
	{"BOTH_DISMEMBER_LARM", BOTH_DISMEMBER_LARM},
	{"BOTH_PAIN1", BOTH_PAIN1},
	{"BOTH_PAIN2", BOTH_PAIN2},
	{"BOTH_PAIN3", BOTH_PAIN3},
	{"BOTH_PAIN4", BOTH_PAIN4},
	{"BOTH_PAIN5", BOTH_PAIN5},
	{"BOTH_PAIN6", BOTH_PAIN6},
	{"BOTH_PAIN7", BOTH_PAIN7},
	{"BOTH_PAIN8", BOTH_PAIN8},
	{"BOTH_PAIN9", BOTH_PAIN9},
	{"BOTH_PAIN10", BOTH_PAIN10},
	{"BOTH_PAIN11", BOTH_PAIN11},
	{"BOTH_PAIN12", BOTH_PAIN12},
	{"BOTH_PAIN13", BOTH_PAIN13},
	{"BOTH_PAIN14", BOTH_PAIN14},
	{"BOTH_PAIN15", BOTH_PAIN15},
	{"BOTH_PAIN16", BOTH_PAIN16},
	{"BOTH_PAIN17", BOTH_PAIN17},
	{"BOTH_PAIN18", BOTH_PAIN18},
	{"BOTH_ATTACK1", BOTH_ATTACK1},
	{"BOTH_ATTACK2", BOTH_ATTACK2},
	{"BOTH_ATTACK3", BOTH_ATTACK3},
	{"BOTH_ATTACK4", BOTH_ATTACK4},
	{"BOTH_ATTACK5", BOTH_ATTACK5},
	{"BOTH_ATTACK6", BOTH_ATTACK6},
	{"BOTH_ATTACK7", BOTH_ATTACK7},
	{"BOTH_ATTACK10", BOTH_ATTACK10},
	{"BOTH_ATTACK11", BOTH_ATTACK11},
	{"BOTH_ATTACKJANGO", BOTH_ATTACKJANGO},
	{"BOTH_MELEE1", BOTH_MELEE1},
	{"BOTH_MELEE2", BOTH_MELEE2},
	{"BOTH_THERMAL_READY", BOTH_THERMAL_READY},
	{"BOTH_THERMAL_THROW", BOTH_THERMAL_THROW},
	{"BOTH_A1_T__B_", BOTH_A1_T__B_},
	{"BOTH_A1__L__R", BOTH_A1__L__R},
	{"BOTH_A1__R__L", BOTH_A1__R__L},
	{"BOTH_A1_TL_BR", BOTH_A1_TL_BR},
	{"BOTH_A1_BR_TL", BOTH_A1_BR_TL},
	{"BOTH_A1_BL_TR", BOTH_A1_BL_TR},
	{"BOTH_A1_TR_BL", BOTH_A1_TR_BL},
	{"BOTH_T1_BR__R", BOTH_T1_BR__R},
	{"BOTH_T1_BR_TL", BOTH_T1_BR_TL},
	{"BOTH_T1_BR__L", BOTH_T1_BR__L},
	{"BOTH_T1_BR_BL", BOTH_T1_BR_BL},
	{"BOTH_T1__R_TR", BOTH_T1__R_TR},
	{"BOTH_T1__R_TL", BOTH_T1__R_TL},
	{"BOTH_T1__R__L", BOTH_T1__R__L},
	{"BOTH_T1__R_BL", BOTH_T1__R_BL},
	{"BOTH_T1_TR_BR", BOTH_T1_TR_BR},
	{"BOTH_T1_TR_TL", BOTH_T1_TR_TL},
	{"BOTH_T1_TR__L", BOTH_T1_TR__L},
	{"BOTH_T1_TR_BL", BOTH_T1_TR_BL},
	{"BOTH_T1_T__BR", BOTH_T1_T__BR},
	{"BOTH_T1_T___R", BOTH_T1_T___R},
	{"BOTH_T1_T__TR", BOTH_T1_T__TR},
	{"BOTH_T1_T__TL", BOTH_T1_T__TL},
	{"BOTH_T1_T___L", BOTH_T1_T___L},
	{"BOTH_T1_T__BL", BOTH_T1_T__BL},
	{"BOTH_T1_TL_BR", BOTH_T1_TL_BR},
	{"BOTH_T1_TL_BL", BOTH_T1_TL_BL},
	{"BOTH_T1__L_BR", BOTH_T1__L_BR},
	{"BOTH_T1__L__R", BOTH_T1__L__R},
	{"BOTH_T1__L_TL", BOTH_T1__L_TL},
	{"BOTH_T1_BL_BR", BOTH_T1_BL_BR},
	{"BOTH_T1_BL__R", BOTH_T1_BL__R},
	{"BOTH_T1_BL_TR", BOTH_T1_BL_TR},
	{"BOTH_T1_BL__L", BOTH_T1_BL__L},
	{"BOTH_T1_BR_TR", BOTH_T1_BR_TR},
	{"BOTH_T1_BR_T_", BOTH_T1_BR_T_},
	{"BOTH_T1__R_BR", BOTH_T1__R_BR},
	{"BOTH_T1__R_T_", BOTH_T1__R_T_},
	{"BOTH_T1_TR__R", BOTH_T1_TR__R},
	{"BOTH_T1_TR_T_", BOTH_T1_TR_T_},
	{"BOTH_T1_TL__R", BOTH_T1_TL__R},
	{"BOTH_T1_TL_TR", BOTH_T1_TL_TR},
	{"BOTH_T1_TL_T_", BOTH_T1_TL_T_},
	{"BOTH_T1_TL__L", BOTH_T1_TL__L},
	{"BOTH_T1__L_TR", BOTH_T1__L_TR},
	{"BOTH_T1__L_T_", BOTH_T1__L_T_},
	{"BOTH_T1__L_BL", BOTH_T1__L_BL},
	{"BOTH_T1_BL_T_", BOTH_T1_BL_T_},
	{"BOTH_T1_BL_TL", BOTH_T1_BL_TL},
	{"BOTH_S1_S1_T_", BOTH_S1_S1_T_},
	{"BOTH_S1_S1__L", BOTH_S1_S1__L},
	{"BOTH_S1_S1__R", BOTH_S1_S1__R},
	{"BOTH_S1_S1_TL", BOTH_S1_S1_TL},
	{"BOTH_S1_S1_BR", BOTH_S1_S1_BR},
	{"BOTH_S1_S1_BL", BOTH_S1_S1_BL},
	{"BOTH_S1_S1_TR", BOTH_S1_S1_TR},
	{"BOTH_R1_B__S1", BOTH_R1_B__S1},
	{"BOTH_R1__L_S1", BOTH_R1__L_S1},
	{"BOTH_R1__R_S1", BOTH_R1__R_S1},
	{"BOTH_R1_TL_S1", BOTH_R1_TL_S1},
	{"BOTH_R1_BR_S1", BOTH_R1_BR_S1},
	{"BOTH_R1_BL_S1", BOTH_R1_BL_S1},
	{"BOTH_R1_TR_S1", BOTH_R1_TR_S1},
	{"BOTH_B1_BR___", BOTH_B1_BR___},
	{"BOTH_B1__R___", BOTH_B1__R___},
	{"BOTH_B1_TR___", BOTH_B1_TR___},
	{"BOTH_B1_T____", BOTH_B1_T____},
	{"BOTH_B1_TL___", BOTH_B1_TL___},
	{"BOTH_B1__L___", BOTH_B1__L___},
	{"BOTH_B1_BL___", BOTH_B1_BL___},
	{"BOTH_D1_BR___", BOTH_D1_BR___},
	{"BOTH_D1__R___", BOTH_D1__R___},
	{"BOTH_D1_TR___", BOTH_D1_TR___},
	{"BOTH_D1_TL___", BOTH_D1_TL___},
	{"BOTH_D1__L___", BOTH_D1__L___},
	{"BOTH_D1_BL___", BOTH_D1_BL___},
	{"BOTH_D1_B____", BOTH_D1_B____},
	{"BOTH_A2_T__B_", BOTH_A2_T__B_},
	{"BOTH_A2__L__R", BOTH_A2__L__R},
	{"BOTH_A2__R__L", BOTH_A2__R__L},
	{"BOTH_A2_TL_BR", BOTH_A2_TL_BR},
	{"BOTH_A2_BR_TL", BOTH_A2_BR_TL},
	{"BOTH_A2_BL_TR", BOTH_A2_BL_TR},
	{"BOTH_A2_TR_BL", BOTH_A2_TR_BL},
	{"BOTH_T2_BR__R", BOTH_T2_BR__R},
	{"BOTH_T2_BR_TL", BOTH_T2_BR_TL},
	{"BOTH_T2_BR__L", BOTH_T2_BR__L},
	{"BOTH_T2_BR_BL", BOTH_T2_BR_BL},
	{"BOTH_T2__R_TR", BOTH_T2__R_TR},
	{"BOTH_T2__R_TL", BOTH_T2__R_TL},
	{"BOTH_T2__R__L", BOTH_T2__R__L},
	{"BOTH_T2__R_BL", BOTH_T2__R_BL},
	{"BOTH_T2_TR_BR", BOTH_T2_TR_BR},
	{"BOTH_T2_TR_TL", BOTH_T2_TR_TL},
	{"BOTH_T2_TR__L", BOTH_T2_TR__L},
	{"BOTH_T2_TR_BL", BOTH_T2_TR_BL},
	{"BOTH_T2_T__BR", BOTH_T2_T__BR},
	{"BOTH_T2_T___R", BOTH_T2_T___R},
	{"BOTH_T2_T__TR", BOTH_T2_T__TR},
	{"BOTH_T2_T__TL", BOTH_T2_T__TL},
	{"BOTH_T2_T___L", BOTH_T2_T___L},
	{"BOTH_T2_T__BL", BOTH_T2_T__BL},
	{"BOTH_T2_TL_BR", BOTH_T2_TL_BR},
	{"BOTH_T2_TL_BL", BOTH_T2_TL_BL},
	{"BOTH_T2__L_BR", BOTH_T2__L_BR},
	{"BOTH_T2__L__R", BOTH_T2__L__R},
	{"BOTH_T2__L_TL", BOTH_T2__L_TL},
	{"BOTH_T2_BL_BR", BOTH_T2_BL_BR},
	{"BOTH_T2_BL__R", BOTH_T2_BL__R},
	{"BOTH_T2_BL_TR", BOTH_T2_BL_TR},
	{"BOTH_T2_BL__L", BOTH_T2_BL__L},
	{"BOTH_T2_BR_TR", BOTH_T2_BR_TR},
	{"BOTH_T2_BR_T_", BOTH_T2_BR_T_},
	{"BOTH_T2__R_BR", BOTH_T2__R_BR},
	{"BOTH_T2__R_T_", BOTH_T2__R_T_},
	{"BOTH_T2_TR__R", BOTH_T2_TR__R},
	{"BOTH_T2_TR_T_", BOTH_T2_TR_T_},
	{"BOTH_T2_TL__R", BOTH_T2_TL__R},
	{"BOTH_T2_TL_TR", BOTH_T2_TL_TR},
	{"BOTH_T2_TL_T_", BOTH_T2_TL_T_},
	{"BOTH_T2_TL__L", BOTH_T2_TL__L},
	{"BOTH_T2__L_TR", BOTH_T2__L_TR},
	{"BOTH_T2__L_T_", BOTH_T2__L_T_},
	{"BOTH_T2__L_BL", BOTH_T2__L_BL},
	{"BOTH_T2_BL_T_", BOTH_T2_BL_T_},
	{"BOTH_T2_BL_TL", BOTH_T2_BL_TL},
	{"BOTH_S2_S1_T_", BOTH_S2_S1_T_},
	{"BOTH_S2_S1__L", BOTH_S2_S1__L},
	{"BOTH_S2_S1__R", BOTH_S2_S1__R},
	{"BOTH_S2_S1_TL", BOTH_S2_S1_TL},
	{"BOTH_S2_S1_BR", BOTH_S2_S1_BR},
	{"BOTH_S2_S1_BL", BOTH_S2_S1_BL},
	{"BOTH_S2_S1_TR", BOTH_S2_S1_TR},
	{"BOTH_R2_B__S1", BOTH_R2_B__S1},
	{"BOTH_R2__L_S1", BOTH_R2__L_S1},
	{"BOTH_R2__R_S1", BOTH_R2__R_S1},
	{"BOTH_R2_TL_S1", BOTH_R2_TL_S1},
	{"BOTH_R2_BR_S1", BOTH_R2_BR_S1},
	{"BOTH_R2_BL_S1", BOTH_R2_BL_S1},
	{"BOTH_R2_TR_S1", BOTH_R2_TR_S1},
	{"BOTH_B2_BR___", BOTH_B2_BR___},
	{"BOTH_B2__R___", BOTH_B2__R___},
	{"BOTH_B2_TR___", BOTH_B2_TR___},
	{"BOTH_B2_T____", BOTH_B2_T____},
	{"BOTH_B2_TL___", BOTH_B2_TL___},
	{"BOTH_B2__L___", BOTH_B2__L___},
	{"BOTH_B2_BL___", BOTH_B2_BL___},
	{"BOTH_D2_BR___", BOTH_D2_BR___},
	{"BOTH_D2__R___", BOTH_D2__R___},
	{"BOTH_D2_TR___", BOTH_D2_TR___},
	{"BOTH_D2_TL___", BOTH_D2_TL___},
	{"BOTH_D2__L___", BOTH_D2__L___},
	{"BOTH_D2_BL___", BOTH_D2_BL___},
	{"BOTH_D2_B____", BOTH_D2_B____},
	{"BOTH_A3_T__B_", BOTH_A3_T__B_},
	{"BOTH_A3__L__R", BOTH_A3__L__R},
	{"BOTH_A3__R__L", BOTH_A3__R__L},
	{"BOTH_A3_TL_BR", BOTH_A3_TL_BR},
	{"BOTH_A3_BR_TL", BOTH_A3_BR_TL},
	{"BOTH_A3_BL_TR", BOTH_A3_BL_TR},
	{"BOTH_A3_TR_BL", BOTH_A3_TR_BL},
	{"BOTH_T3_BR__R", BOTH_T3_BR__R},
	{"BOTH_T3_BR_TL", BOTH_T3_BR_TL},
	{"BOTH_T3_BR__L", BOTH_T3_BR__L},
	{"BOTH_T3_BR_BL", BOTH_T3_BR_BL},
	{"BOTH_T3__R_TR", BOTH_T3__R_TR},
	{"BOTH_T3__R_TL", BOTH_T3__R_TL},
	{"BOTH_T3__R__L", BOTH_T3__R__L},
	{"BOTH_T3__R_BL", BOTH_T3__R_BL},
	{"BOTH_T3_TR_BR", BOTH_T3_TR_BR},
	{"BOTH_T3_TR_TL", BOTH_T3_TR_TL},
	{"BOTH_T3_TR__L", BOTH_T3_TR__L},
	{"BOTH_T3_TR_BL", BOTH_T3_TR_BL},
	{"BOTH_T3_T__BR", BOTH_T3_T__BR},
	{"BOTH_T3_T___R", BOTH_T3_T___R},
	{"BOTH_T3_T__TR", BOTH_T3_T__TR},
	{"BOTH_T3_T__TL", BOTH_T3_T__TL},
	{"BOTH_T3_T___L", BOTH_T3_T___L},
	{"BOTH_T3_T__BL", BOTH_T3_T__BL},
	{"BOTH_T3_TL_BR", BOTH_T3_TL_BR},
	{"BOTH_T3_TL_BL", BOTH_T3_TL_BL},
	{"BOTH_T3__L_BR", BOTH_T3__L_BR},
	{"BOTH_T3__L__R", BOTH_T3__L__R},
	{"BOTH_T3__L_TL", BOTH_T3__L_TL},
	{"BOTH_T3_BL_BR", BOTH_T3_BL_BR},
	{"BOTH_T3_BL__R", BOTH_T3_BL__R},
	{"BOTH_T3_BL_TR", BOTH_T3_BL_TR},
	{"BOTH_T3_BL__L", BOTH_T3_BL__L},
	{"BOTH_T3_BR_TR", BOTH_T3_BR_TR},
	{"BOTH_T3_BR_T_", BOTH_T3_BR_T_},
	{"BOTH_T3__R_BR", BOTH_T3__R_BR},
	{"BOTH_T3__R_T_", BOTH_T3__R_T_},
	{"BOTH_T3_TR__R", BOTH_T3_TR__R},
	{"BOTH_T3_TR_T_", BOTH_T3_TR_T_},
	{"BOTH_T3_TL__R", BOTH_T3_TL__R},
	{"BOTH_T3_TL_TR", BOTH_T3_TL_TR},
	{"BOTH_T3_TL_T_", BOTH_T3_TL_T_},
	{"BOTH_T3_TL__L", BOTH_T3_TL__L},
	{"BOTH_T3__L_TR", BOTH_T3__L_TR},
	{"BOTH_T3__L_T_", BOTH_T3__L_T_},
	{"BOTH_T3__L_BL", BOTH_T3__L_BL},
	{"BOTH_T3_BL_T_", BOTH_T3_BL_T_},
	{"BOTH_T3_BL_TL", BOTH_T3_BL_TL},
	{"BOTH_S3_S1_T_", BOTH_S3_S1_T_},
	{"BOTH_S3_S1__L", BOTH_S3_S1__L},
	{"BOTH_S3_S1__R", BOTH_S3_S1__R},
	{"BOTH_S3_S1_TL", BOTH_S3_S1_TL},
	{"BOTH_S3_S1_BR", BOTH_S3_S1_BR},
	{"BOTH_S3_S1_BL", BOTH_S3_S1_BL},
	{"BOTH_S3_S1_TR", BOTH_S3_S1_TR},
	{"BOTH_R3_B__S1", BOTH_R3_B__S1},
	{"BOTH_R3__L_S1", BOTH_R3__L_S1},
	{"BOTH_R3__R_S1", BOTH_R3__R_S1},
	{"BOTH_R3_TL_S1", BOTH_R3_TL_S1},
	{"BOTH_R3_BR_S1", BOTH_R3_BR_S1},
	{"BOTH_R3_BL_S1", BOTH_R3_BL_S1},
	{"BOTH_R3_TR_S1", BOTH_R3_TR_S1},
	{"BOTH_B3_BR___", BOTH_B3_BR___},
	{"BOTH_B3__R___", BOTH_B3__R___},
	{"BOTH_B3_TR___", BOTH_B3_TR___},
	{"BOTH_B3_T____", BOTH_B3_T____},
	{"BOTH_B3_TL___", BOTH_B3_TL___},
	{"BOTH_B3__L___", BOTH_B3__L___},
	{"BOTH_B3_BL___", BOTH_B3_BL___},
	{"BOTH_D3_BR___", BOTH_D3_BR___},
	{"BOTH_D3__R___", BOTH_D3__R___},
	{"BOTH_D3_TR___", BOTH_D3_TR___},
	{"BOTH_D3_TL___", BOTH_D3_TL___},
	{"BOTH_D3__L___", BOTH_D3__L___},
	{"BOTH_D3_BL___", BOTH_D3_BL___},
	{"BOTH_D3_B____", BOTH_D3_B____},
	{"BOTH_A4_T__B_", BOTH_A4_T__B_},
	{"BOTH_A4__L__R", BOTH_A4__L__R},
	{"BOTH_A4__R__L", BOTH_A4__R__L},
	{"BOTH_A4_TL_BR", BOTH_A4_TL_BR},
	{"BOTH_A4_BR_TL", BOTH_A4_BR_TL},
	{"BOTH_A4_BL_TR", BOTH_A4_BL_TR},
	{"BOTH_A4_TR_BL", BOTH_A4_TR_BL},
	{"BOTH_T4_BR__R", BOTH_T4_BR__R},
	{"BOTH_T4_BR_TL", BOTH_T4_BR_TL},
	{"BOTH_T4_BR__L", BOTH_T4_BR__L},
	{"BOTH_T4_BR_BL", BOTH_T4_BR_BL},
	{"BOTH_T4__R_TR", BOTH_T4__R_TR},
	{"BOTH_T4__R_TL", BOTH_T4__R_TL},
	{"BOTH_T4__R__L", BOTH_T4__R__L},
	{"BOTH_T4__R_BL", BOTH_T4__R_BL},
	{"BOTH_T4_TR_BR", BOTH_T4_TR_BR},
	{"BOTH_T4_TR_TL", BOTH_T4_TR_TL},
	{"BOTH_T4_TR__L", BOTH_T4_TR__L},
	{"BOTH_T4_TR_BL", BOTH_T4_TR_BL},
	{"BOTH_T4_T__BR", BOTH_T4_T__BR},
	{"BOTH_T4_T___R", BOTH_T4_T___R},
	{"BOTH_T4_T__TR", BOTH_T4_T__TR},
	{"BOTH_T4_T__TL", BOTH_T4_T__TL},
	{"BOTH_T4_T___L", BOTH_T4_T___L},
	{"BOTH_T4_T__BL", BOTH_T4_T__BL},
	{"BOTH_T4_TL_BR", BOTH_T4_TL_BR},
	{"BOTH_T4_TL_BL", BOTH_T4_TL_BL},
	{"BOTH_T4__L_BR", BOTH_T4__L_BR},
	{"BOTH_T4__L__R", BOTH_T4__L__R},
	{"BOTH_T4__L_TL", BOTH_T4__L_TL},
	{"BOTH_T4_BL_BR", BOTH_T4_BL_BR},
	{"BOTH_T4_BL__R", BOTH_T4_BL__R},
	{"BOTH_T4_BL_TR", BOTH_T4_BL_TR},
	{"BOTH_T4_BL__L", BOTH_T4_BL__L},
	{"BOTH_T4_BR_TR", BOTH_T4_BR_TR},
	{"BOTH_T4_BR_T_", BOTH_T4_BR_T_},
	{"BOTH_T4__R_BR", BOTH_T4__R_BR},
	{"BOTH_T4__R_T_", BOTH_T4__R_T_},
	{"BOTH_T4_TR__R", BOTH_T4_TR__R},
	{"BOTH_T4_TR_T_", BOTH_T4_TR_T_},
	{"BOTH_T4_TL__R", BOTH_T4_TL__R},
	{"BOTH_T4_TL_TR", BOTH_T4_TL_TR},
	{"BOTH_T4_TL_T_", BOTH_T4_TL_T_},
	{"BOTH_T4_TL__L", BOTH_T4_TL__L},
	{"BOTH_T4__L_TR", BOTH_T4__L_TR},
	{"BOTH_T4__L_T_", BOTH_T4__L_T_},
	{"BOTH_T4__L_BL", BOTH_T4__L_BL},
	{"BOTH_T4_BL_T_", BOTH_T4_BL_T_},
	{"BOTH_T4_BL_TL", BOTH_T4_BL_TL},
	{"BOTH_S4_S1_T_", BOTH_S4_S1_T_},
	{"BOTH_S4_S1__L", BOTH_S4_S1__L},
	{"BOTH_S4_S1__R", BOTH_S4_S1__R},
	{"BOTH_S4_S1_TL", BOTH_S4_S1_TL},
	{"BOTH_S4_S1_BR", BOTH_S4_S1_BR},
	{"BOTH_S4_S1_BL", BOTH_S4_S1_BL},
	{"BOTH_S4_S1_TR", BOTH_S4_S1_TR},
	{"BOTH_R4_B__S1", BOTH_R4_B__S1},
	{"BOTH_R4__L_S1", BOTH_R4__L_S1},
	{"BOTH_R4__R_S1", BOTH_R4__R_S1},
	{"BOTH_R4_TL_S1", BOTH_R4_TL_S1},
	{"BOTH_R4_BR_S1", BOTH_R4_BR_S1},
	{"BOTH_R4_BL_S1", BOTH_R4_BL_S1},
	{"BOTH_R4_TR_S1", BOTH_R4_TR_S1},
	{"BOTH_B4_BR___", BOTH_B4_BR___},
	{"BOTH_B4__R___", BOTH_B4__R___},
	{"BOTH_B4_TR___", BOTH_B4_TR___},
	{"BOTH_B4_T____", BOTH_B4_T____},
	{"BOTH_B4_TL___", BOTH_B4_TL___},
	{"BOTH_B4__L___", BOTH_B4__L___},
	{"BOTH_B4_BL___", BOTH_B4_BL___},
	{"BOTH_D4_BR___", BOTH_D4_BR___},
	{"BOTH_D4__R___", BOTH_D4__R___},
	{"BOTH_D4_TR___", BOTH_D4_TR___},
	{"BOTH_D4_TL___", BOTH_D4_TL___},
	{"BOTH_D4__L___", BOTH_D4__L___},
	{"BOTH_D4_BL___", BOTH_D4_BL___},
	{"BOTH_D4_B____", BOTH_D4_B____},
	{"BOTH_A5_T__B_", BOTH_A5_T__B_},
	{"BOTH_A5__L__R", BOTH_A5__L__R},
	{"BOTH_A5__R__L", BOTH_A5__R__L},
	{"BOTH_A5_TL_BR", BOTH_A5_TL_BR},
	{"BOTH_A5_BR_TL", BOTH_A5_BR_TL},
	{"BOTH_A5_BL_TR", BOTH_A5_BL_TR},
	{"BOTH_A5_TR_BL", BOTH_A5_TR_BL},
	{"BOTH_T5_BR__R", BOTH_T5_BR__R},
	{"BOTH_T5_BR_TL", BOTH_T5_BR_TL},
	{"BOTH_T5_BR__L", BOTH_T5_BR__L},
	{"BOTH_T5_BR_BL", BOTH_T5_BR_BL},
	{"BOTH_T5__R_TR", BOTH_T5__R_TR},
	{"BOTH_T5__R_TL", BOTH_T5__R_TL},
	{"BOTH_T5__R__L", BOTH_T5__R__L},
	{"BOTH_T5__R_BL", BOTH_T5__R_BL},
	{"BOTH_T5_TR_BR", BOTH_T5_TR_BR},
	{"BOTH_T5_TR_TL", BOTH_T5_TR_TL},
	{"BOTH_T5_TR__L", BOTH_T5_TR__L},
	{"BOTH_T5_TR_BL", BOTH_T5_TR_BL},
	{"BOTH_T5_T__BR", BOTH_T5_T__BR},
	{"BOTH_T5_T___R", BOTH_T5_T___R},
	{"BOTH_T5_T__TR", BOTH_T5_T__TR},
	{"BOTH_T5_T__TL", BOTH_T5_T__TL},
	{"BOTH_T5_T___L", BOTH_T5_T___L},
	{"BOTH_T5_T__BL", BOTH_T5_T__BL},
	{"BOTH_T5_TL_BR", BOTH_T5_TL_BR},
	{"BOTH_T5_TL_BL", BOTH_T5_TL_BL},
	{"BOTH_T5__L_BR", BOTH_T5__L_BR},
	{"BOTH_T5__L__R", BOTH_T5__L__R},
	{"BOTH_T5__L_TL", BOTH_T5__L_TL},
	{"BOTH_T5_BL_BR", BOTH_T5_BL_BR},
	{"BOTH_T5_BL__R", BOTH_T5_BL__R},
	{"BOTH_T5_BL_TR", BOTH_T5_BL_TR},
	{"BOTH_T5_BL__L", BOTH_T5_BL__L},
	{"BOTH_T5_BR_TR", BOTH_T5_BR_TR},
	{"BOTH_T5_BR_T_", BOTH_T5_BR_T_},
	{"BOTH_T5__R_BR", BOTH_T5__R_BR},
	{"BOTH_T5__R_T_", BOTH_T5__R_T_},
	{"BOTH_T5_TR__R", BOTH_T5_TR__R},
	{"BOTH_T5_TR_T_", BOTH_T5_TR_T_},
	{"BOTH_T5_TL__R", BOTH_T5_TL__R},
	{"BOTH_T5_TL_TR", BOTH_T5_TL_TR},
	{"BOTH_T5_TL_T_", BOTH_T5_TL_T_},
	{"BOTH_T5_TL__L", BOTH_T5_TL__L},
	{"BOTH_T5__L_TR", BOTH_T5__L_TR},
	{"BOTH_T5__L_T_", BOTH_T5__L_T_},
	{"BOTH_T5__L_BL", BOTH_T5__L_BL},
	{"BOTH_T5_BL_T_", BOTH_T5_BL_T_},
	{"BOTH_T5_BL_TL", BOTH_T5_BL_TL},
	{"BOTH_S5_S1_T_", BOTH_S5_S1_T_},
	{"BOTH_S5_S1__L", BOTH_S5_S1__L},
	{"BOTH_S5_S1__R", BOTH_S5_S1__R},
	{"BOTH_S5_S1_TL", BOTH_S5_S1_TL},
	{"BOTH_S5_S1_BR", BOTH_S5_S1_BR},
	{"BOTH_S5_S1_BL", BOTH_S5_S1_BL},
	{"BOTH_S5_S1_TR", BOTH_S5_S1_TR},
	{"BOTH_R5_B__S1", BOTH_R5_B__S1},
	{"BOTH_R5__L_S1", BOTH_R5__L_S1},
	{"BOTH_R5__R_S1", BOTH_R5__R_S1},
	{"BOTH_R5_TL_S1", BOTH_R5_TL_S1},
	{"BOTH_R5_BR_S1", BOTH_R5_BR_S1},
	{"BOTH_R5_BL_S1", BOTH_R5_BL_S1},
	{"BOTH_R5_TR_S1", BOTH_R5_TR_S1},
	{"BOTH_B5_BR___", BOTH_B5_BR___},
	{"BOTH_B5__R___", BOTH_B5__R___},
	{"BOTH_B5_TR___", BOTH_B5_TR___},
	{"BOTH_B5_T____", BOTH_B5_T____},
	{"BOTH_B5_TL___", BOTH_B5_TL___},
	{"BOTH_B5__L___", BOTH_B5__L___},
	{"BOTH_B5_BL___", BOTH_B5_BL___},
	{"BOTH_D5_BR___", BOTH_D5_BR___},
	{"BOTH_D5__R___", BOTH_D5__R___},
	{"BOTH_D5_TR___", BOTH_D5_TR___},
	{"BOTH_D5_TL___", BOTH_D5_TL___},
	{"BOTH_D5__L___", BOTH_D5__L___},
	{"BOTH_D5_BL___", BOTH_D5_BL___},
	{"BOTH_D5_B____", BOTH_D5_B____},
	{"BOTH_A6_T__B_", BOTH_A6_T__B_},
	{"BOTH_A6__L__R", BOTH_A6__L__R},
	{"BOTH_A6__R__L", BOTH_A6__R__L},
	{"BOTH_A6_TL_BR", BOTH_A6_TL_BR},
	{"BOTH_A6_BR_TL", BOTH_A6_BR_TL},
	{"BOTH_A6_BL_TR", BOTH_A6_BL_TR},
	{"BOTH_A6_TR_BL", BOTH_A6_TR_BL},
	{"BOTH_T6_BR__R", BOTH_T6_BR__R},
	{"BOTH_T6_BR_TL", BOTH_T6_BR_TL},
	{"BOTH_T6_BR__L", BOTH_T6_BR__L},
	{"BOTH_T6_BR_BL", BOTH_T6_BR_BL},
	{"BOTH_T6__R_TR", BOTH_T6__R_TR},
	{"BOTH_T6__R_TL", BOTH_T6__R_TL},
	{"BOTH_T6__R__L", BOTH_T6__R__L},
	{"BOTH_T6__R_BL", BOTH_T6__R_BL},
	{"BOTH_T6_TR_BR", BOTH_T6_TR_BR},
	{"BOTH_T6_TR_TL", BOTH_T6_TR_TL},
	{"BOTH_T6_TR__L", BOTH_T6_TR__L},
	{"BOTH_T6_TR_BL", BOTH_T6_TR_BL},
	{"BOTH_T6_T__BR", BOTH_T6_T__BR},
	{"BOTH_T6_T___R", BOTH_T6_T___R},
	{"BOTH_T6_T__TR", BOTH_T6_T__TR},
	{"BOTH_T6_T__TL", BOTH_T6_T__TL},
	{"BOTH_T6_T___L", BOTH_T6_T___L},
	{"BOTH_T6_T__BL", BOTH_T6_T__BL},
	{"BOTH_T6_TL_BR", BOTH_T6_TL_BR},
	{"BOTH_T6_TL_BL", BOTH_T6_TL_BL},
	{"BOTH_T6__L_BR", BOTH_T6__L_BR},
	{"BOTH_T6__L__R", BOTH_T6__L__R},
	{"BOTH_T6__L_TL", BOTH_T6__L_TL},
	{"BOTH_T6_BL_BR", BOTH_T6_BL_BR},
	{"BOTH_T6_BL__R", BOTH_T6_BL__R},
	{"BOTH_T6_BL_TR", BOTH_T6_BL_TR},
	{"BOTH_T6_BL__L", BOTH_T6_BL__L},
	{"BOTH_T6_BR_TR", BOTH_T6_BR_TR},
	{"BOTH_T6_BR_T_", BOTH_T6_BR_T_},
	{"BOTH_T6__R_BR", BOTH_T6__R_BR},
	{"BOTH_T6__R_T_", BOTH_T6__R_T_},
	{"BOTH_T6_TR__R", BOTH_T6_TR__R},
	{"BOTH_T6_TR_T_", BOTH_T6_TR_T_},
	{"BOTH_T6_TL__R", BOTH_T6_TL__R},
	{"BOTH_T6_TL_TR", BOTH_T6_TL_TR},
	{"BOTH_T6_TL_T_", BOTH_T6_TL_T_},
	{"BOTH_T6_TL__L", BOTH_T6_TL__L},
	{"BOTH_T6__L_TR", BOTH_T6__L_TR},
	{"BOTH_T6__L_T_", BOTH_T6__L_T_},
	{"BOTH_T6__L_BL", BOTH_T6__L_BL},
	{"BOTH_T6_BL_T_", BOTH_T6_BL_T_},
	{"BOTH_T6_BL_TL", BOTH_T6_BL_TL},
	{"BOTH_S6_S6_T_", BOTH_S6_S6_T_},
	{"BOTH_S6_S6__L", BOTH_S6_S6__L},
	{"BOTH_S6_S6__R", BOTH_S6_S6__R},
	{"BOTH_S6_S6_TL", BOTH_S6_S6_TL},
	{"BOTH_S6_S6_BR", BOTH_S6_S6_BR},
	{"BOTH_S6_S6_BL", BOTH_S6_S6_BL},
	{"BOTH_S6_S6_TR", BOTH_S6_S6_TR},
	{"BOTH_R6_B__S6", BOTH_R6_B__S6},
	{"BOTH_R6__L_S6", BOTH_R6__L_S6},
	{"BOTH_R6__R_S6", BOTH_R6__R_S6},
	{"BOTH_R6_TL_S6", BOTH_R6_TL_S6},
	{"BOTH_R6_BR_S6", BOTH_R6_BR_S6},
	{"BOTH_R6_BL_S6", BOTH_R6_BL_S6},
	{"BOTH_R6_TR_S6", BOTH_R6_TR_S6},
	{"BOTH_B6_BR___", BOTH_B6_BR___},
	{"BOTH_B6__R___", BOTH_B6__R___},
	{"BOTH_B6_TR___", BOTH_B6_TR___},
	{"BOTH_B6_T____", BOTH_B6_T____},
	{"BOTH_B6_TL___", BOTH_B6_TL___},
	{"BOTH_B6__L___", BOTH_B6__L___},
	{"BOTH_B6_BL___", BOTH_B6_BL___},
	{"BOTH_D6_BR___", BOTH_D6_BR___},
	{"BOTH_D6__R___", BOTH_D6__R___},
	{"BOTH_D6_TR___", BOTH_D6_TR___},
	{"BOTH_D6_TL___", BOTH_D6_TL___},
	{"BOTH_D6__L___", BOTH_D6__L___},
	{"BOTH_D6_BL___", BOTH_D6_BL___},
	{"BOTH_D6_B____", BOTH_D6_B____},
	{"BOTH_A7_T__B_", BOTH_A7_T__B_},
	{"BOTH_A7__L__R", BOTH_A7__L__R},
	{"BOTH_A7__R__L", BOTH_A7__R__L},
	{"BOTH_A7_TL_BR", BOTH_A7_TL_BR},
	{"BOTH_A7_BR_TL", BOTH_A7_BR_TL},
	{"BOTH_A7_BL_TR", BOTH_A7_BL_TR},
	{"BOTH_A7_TR_BL", BOTH_A7_TR_BL},
	{"BOTH_T7_BR__R", BOTH_T7_BR__R},
	{"BOTH_T7_BR_TL", BOTH_T7_BR_TL},
	{"BOTH_T7_BR__L", BOTH_T7_BR__L},
	{"BOTH_T7_BR_BL", BOTH_T7_BR_BL},
	{"BOTH_T7__R_TR", BOTH_T7__R_TR},
	{"BOTH_T7__R_TL", BOTH_T7__R_TL},
	{"BOTH_T7__R__L", BOTH_T7__R__L},
	{"BOTH_T7__R_BL", BOTH_T7__R_BL},
	{"BOTH_T7_TR_BR", BOTH_T7_TR_BR},
	{"BOTH_T7_TR_TL", BOTH_T7_TR_TL},
	{"BOTH_T7_TR__L", BOTH_T7_TR__L},
	{"BOTH_T7_TR_BL", BOTH_T7_TR_BL},
	{"BOTH_T7_T__BR", BOTH_T7_T__BR},
	{"BOTH_T7_T___R", BOTH_T7_T___R},
	{"BOTH_T7_T__TR", BOTH_T7_T__TR},
	{"BOTH_T7_T__TL", BOTH_T7_T__TL},
	{"BOTH_T7_T___L", BOTH_T7_T___L},
	{"BOTH_T7_T__BL", BOTH_T7_T__BL},
	{"BOTH_T7_TL_BR", BOTH_T7_TL_BR},
	{"BOTH_T7_TL_BL", BOTH_T7_TL_BL},
	{"BOTH_T7__L_BR", BOTH_T7__L_BR},
	{"BOTH_T7__L__R", BOTH_T7__L__R},
	{"BOTH_T7__L_TL", BOTH_T7__L_TL},
	{"BOTH_T7_BL_BR", BOTH_T7_BL_BR},
	{"BOTH_T7_BL__R", BOTH_T7_BL__R},
	{"BOTH_T7_BL_TR", BOTH_T7_BL_TR},
	{"BOTH_T7_BL__L", BOTH_T7_BL__L},
	{"BOTH_T7_BR_TR", BOTH_T7_BR_TR},
	{"BOTH_T7_BR_T_", BOTH_T7_BR_T_},
	{"BOTH_T7__R_BR", BOTH_T7__R_BR},
	{"BOTH_T7__R_T_", BOTH_T7__R_T_},
	{"BOTH_T7_TR__R", BOTH_T7_TR__R},
	{"BOTH_T7_TR_T_", BOTH_T7_TR_T_},
	{"BOTH_T7_TL__R", BOTH_T7_TL__R},
	{"BOTH_T7_TL_TR", BOTH_T7_TL_TR},
	{"BOTH_T7_TL_T_", BOTH_T7_TL_T_},
	{"BOTH_T7_TL__L", BOTH_T7_TL__L},
	{"BOTH_T7__L_TR", BOTH_T7__L_TR},
	{"BOTH_T7__L_T_", BOTH_T7__L_T_},
	{"BOTH_T7__L_BL", BOTH_T7__L_BL},
	{"BOTH_T7_BL_T_", BOTH_T7_BL_T_},
	{"BOTH_T7_BL_TL", BOTH_T7_BL_TL},
	{"BOTH_S7_S7_T_", BOTH_S7_S7_T_},
	{"BOTH_S7_S7__L", BOTH_S7_S7__L},
	{"BOTH_S7_S7__R", BOTH_S7_S7__R},
	{"BOTH_S7_S7_TL", BOTH_S7_S7_TL},
	{"BOTH_S7_S7_BR", BOTH_S7_S7_BR},
	{"BOTH_S7_S7_BL", BOTH_S7_S7_BL},
	{"BOTH_S7_S7_TR", BOTH_S7_S7_TR},
	{"BOTH_R7_B__S7", BOTH_R7_B__S7},
	{"BOTH_R7__L_S7", BOTH_R7__L_S7},
	{"BOTH_R7__R_S7", BOTH_R7__R_S7},
	{"BOTH_R7_TL_S7", BOTH_R7_TL_S7},
	{"BOTH_R7_BR_S7", BOTH_R7_BR_S7},
	{"BOTH_R7_BL_S7", BOTH_R7_BL_S7},
	{"BOTH_R7_TR_S7", BOTH_R7_TR_S7},
	{"BOTH_B7_BR___", BOTH_B7_BR___},
	{"BOTH_B7__R___", BOTH_B7__R___},
	{"BOTH_B7_TR___", BOTH_B7_TR___},
	{"BOTH_B7_T____", BOTH_B7_T____},
	{"BOTH_B7_TL___", BOTH_B7_TL___},
	{"BOTH_B7__L___", BOTH_B7__L___},
	{"BOTH_B7_BL___", BOTH_B7_BL___},
	{"BOTH_D7_BR___", BOTH_D7_BR___},
	{"BOTH_D7__R___", BOTH_D7__R___},
	{"BOTH_D7_TR___", BOTH_D7_TR___},
	{"BOTH_D7_TL___", BOTH_D7_TL___},
	{"BOTH_D7__L___", BOTH_D7__L___},
	{"BOTH_D7_BL___", BOTH_D7_BL___},
	{"BOTH_D7_B____", BOTH_D7_B____},
	{"BOTH_P1_S1_T_", BOTH_P1_S1_T_},
	{"BOTH_P1_S1_TR", BOTH_P1_S1_TR},
	{"BOTH_P1_S1_TL", BOTH_P1_S1_TL},
	{"BOTH_P1_S1_BL", BOTH_P1_S1_BL},
	{"BOTH_P1_S1_BR", BOTH_P1_S1_BR},
	{"BOTH_K1_S1_T_", BOTH_K1_S1_T_},
	{"BOTH_K1_S1_TR", BOTH_K1_S1_TR},
	{"BOTH_K1_S1_TL", BOTH_K1_S1_TL},
	{"BOTH_K1_S1_BL", BOTH_K1_S1_BL},
	{"BOTH_K1_S1_B_", BOTH_K1_S1_B_},
	{"BOTH_K1_S1_BR", BOTH_K1_S1_BR},
	{"BOTH_V1_BR_S1", BOTH_V1_BR_S1},
	{"BOTH_V1__R_S1", BOTH_V1__R_S1},
	{"BOTH_V1_TR_S1", BOTH_V1_TR_S1},
	{"BOTH_V1_T__S1", BOTH_V1_T__S1},
	{"BOTH_V1_TL_S1", BOTH_V1_TL_S1},
	{"BOTH_V1__L_S1", BOTH_V1__L_S1},
	{"BOTH_V1_BL_S1", BOTH_V1_BL_S1},
	{"BOTH_V1_B__S1", BOTH_V1_B__S1},
	{"BOTH_H1_S1_T_", BOTH_H1_S1_T_},
	{"BOTH_H1_S1_TR", BOTH_H1_S1_TR},
	{"BOTH_H1_S1_TL", BOTH_H1_S1_TL},
	{"BOTH_H1_S1_BL", BOTH_H1_S1_BL},
	{"BOTH_H1_S1_B_", BOTH_H1_S1_B_},
	{"BOTH_H1_S1_BR", BOTH_H1_S1_BR},
	{"BOTH_P6_S6_T_", BOTH_P6_S6_T_},
	{"BOTH_P6_S6_TR", BOTH_P6_S6_TR},
	{"BOTH_P6_S6_TL", BOTH_P6_S6_TL},
	{"BOTH_P6_S6_BL", BOTH_P6_S6_BL},
	{"BOTH_P6_S6_BR", BOTH_P6_S6_BR},
	{"BOTH_K6_S6_T_", BOTH_K6_S6_T_},
	{"BOTH_K6_S6_TR", BOTH_K6_S6_TR},
	{"BOTH_K6_S6_TL", BOTH_K6_S6_TL},
	{"BOTH_K6_S6_BL", BOTH_K6_S6_BL},
	{"BOTH_K6_S6_B_", BOTH_K6_S6_B_},
	{"BOTH_K6_S6_BR", BOTH_K6_S6_BR},
	{"BOTH_V6_BR_S6", BOTH_V6_BR_S6},
	{"BOTH_V6__R_S6", BOTH_V6__R_S6},
	{"BOTH_V6_TR_S6", BOTH_V6_TR_S6},
	{"BOTH_V6_T__S6", BOTH_V6_T__S6},
	{"BOTH_V6_TL_S6", BOTH_V6_TL_S6},
	{"BOTH_V6__L_S6", BOTH_V6__L_S6},
	{"BOTH_V6_BL_S6", BOTH_V6_BL_S6},
	{"BOTH_V6_B__S6", BOTH_V6_B__S6},
	{"BOTH_H6_S6_T_", BOTH_H6_S6_T_},
	{"BOTH_H6_S6_TR", BOTH_H6_S6_TR},
	{"BOTH_H6_S6_TL", BOTH_H6_S6_TL},
	{"BOTH_H6_S6_BL", BOTH_H6_S6_BL},
	{"BOTH_H6_S6_B_", BOTH_H6_S6_B_},
	{"BOTH_H6_S6_BR", BOTH_H6_S6_BR},
	{"BOTH_P7_S7_T_", BOTH_P7_S7_T_},
	{"BOTH_P7_S7_TR", BOTH_P7_S7_TR},
	{"BOTH_P7_S7_TL", BOTH_P7_S7_TL},
	{"BOTH_P7_S7_BL", BOTH_P7_S7_BL},
	{"BOTH_P7_S7_BR", BOTH_P7_S7_BR},
	{"BOTH_K7_S7_T_", BOTH_K7_S7_T_},
	{"BOTH_K7_S7_TR", BOTH_K7_S7_TR},
	{"BOTH_K7_S7_TL", BOTH_K7_S7_TL},
	{"BOTH_K7_S7_BL", BOTH_K7_S7_BL},
	{"BOTH_K7_S7_B_", BOTH_K7_S7_B_},
	{"BOTH_K7_S7_BR", BOTH_K7_S7_BR},
	{"BOTH_V7_BR_S7", BOTH_V7_BR_S7},
	{"BOTH_V7__R_S7", BOTH_V7__R_S7},
	{"BOTH_V7_TR_S7", BOTH_V7_TR_S7},
	{"BOTH_V7_T__S7", BOTH_V7_T__S7},
	{"BOTH_V7_TL_S7", BOTH_V7_TL_S7},
	{"BOTH_V7__L_S7", BOTH_V7__L_S7},
	{"BOTH_V7_BL_S7", BOTH_V7_BL_S7},
	{"BOTH_V7_B__S7", BOTH_V7_B__S7},
	{"BOTH_H7_S7_T_", BOTH_H7_S7_T_},
	{"BOTH_H7_S7_TR", BOTH_H7_S7_TR},
	{"BOTH_H7_S7_TL", BOTH_H7_S7_TL},
	{"BOTH_H7_S7_BL", BOTH_H7_S7_BL},
	{"BOTH_H7_S7_B_", BOTH_H7_S7_B_},
	{"BOTH_H7_S7_BR", BOTH_H7_S7_BR},
	{"BOTH_LK_S_DL_S_B_1_L", BOTH_LK_S_DL_S_B_1_L},
	{"BOTH_LK_S_DL_S_B_1_W", BOTH_LK_S_DL_S_B_1_W},
	{"BOTH_LK_S_DL_S_L_1", BOTH_LK_S_DL_S_L_1},
	{"BOTH_LK_S_DL_S_SB_1_L", BOTH_LK_S_DL_S_SB_1_L},
	{"BOTH_LK_S_DL_S_SB_1_W", BOTH_LK_S_DL_S_SB_1_W},
	{"BOTH_LK_S_DL_T_B_1_L", BOTH_LK_S_DL_T_B_1_L},
	{"BOTH_LK_S_DL_T_B_1_W", BOTH_LK_S_DL_T_B_1_W},
	{"BOTH_LK_S_DL_T_L_1", BOTH_LK_S_DL_T_L_1},
	{"BOTH_LK_S_DL_T_SB_1_L", BOTH_LK_S_DL_T_SB_1_L},
	{"BOTH_LK_S_DL_T_SB_1_W", BOTH_LK_S_DL_T_SB_1_W},
	{"BOTH_LK_S_ST_S_B_1_L", BOTH_LK_S_ST_S_B_1_L},
	{"BOTH_LK_S_ST_S_B_1_W", BOTH_LK_S_ST_S_B_1_W},
	{"BOTH_LK_S_ST_S_L_1", BOTH_LK_S_ST_S_L_1},
	{"BOTH_LK_S_ST_S_SB_1_L", BOTH_LK_S_ST_S_SB_1_L},
	{"BOTH_LK_S_ST_S_SB_1_W", BOTH_LK_S_ST_S_SB_1_W},
	{"BOTH_LK_S_ST_T_B_1_L", BOTH_LK_S_ST_T_B_1_L},
	{"BOTH_LK_S_ST_T_B_1_W", BOTH_LK_S_ST_T_B_1_W},
	{"BOTH_LK_S_ST_T_L_1", BOTH_LK_S_ST_T_L_1},
	{"BOTH_LK_S_ST_T_SB_1_L", BOTH_LK_S_ST_T_SB_1_L},
	{"BOTH_LK_S_ST_T_SB_1_W", BOTH_LK_S_ST_T_SB_1_W},
	{"BOTH_LK_S_S_S_B_1_L", BOTH_LK_S_S_S_B_1_L},
	{"BOTH_LK_S_S_S_B_1_W", BOTH_LK_S_S_S_B_1_W},
	{"BOTH_LK_S_S_S_L_1", BOTH_LK_S_S_S_L_1},
	{"BOTH_LK_S_S_S_SB_1_L", BOTH_LK_S_S_S_SB_1_L},
	{"BOTH_LK_S_S_S_SB_1_W", BOTH_LK_S_S_S_SB_1_W},
	{"BOTH_LK_S_S_T_B_1_L", BOTH_LK_S_S_T_B_1_L},
	{"BOTH_LK_S_S_T_B_1_W", BOTH_LK_S_S_T_B_1_W},
	{"BOTH_LK_S_S_T_L_1", BOTH_LK_S_S_T_L_1},
	{"BOTH_LK_S_S_T_SB_1_L", BOTH_LK_S_S_T_SB_1_L},
	{"BOTH_LK_S_S_T_SB_1_W", BOTH_LK_S_S_T_SB_1_W},
	{"BOTH_LK_DL_DL_S_B_1_L", BOTH_LK_DL_DL_S_B_1_L},
	{"BOTH_LK_DL_DL_S_B_1_W", BOTH_LK_DL_DL_S_B_1_W},
	{"BOTH_LK_DL_DL_S_L_1", BOTH_LK_DL_DL_S_L_1},
	{"BOTH_LK_DL_DL_S_SB_1_L", BOTH_LK_DL_DL_S_SB_1_L},
	{"BOTH_LK_DL_DL_S_SB_1_W", BOTH_LK_DL_DL_S_SB_1_W},
	{"BOTH_LK_DL_DL_T_B_1_L", BOTH_LK_DL_DL_T_B_1_L},
	{"BOTH_LK_DL_DL_T_B_1_W", BOTH_LK_DL_DL_T_B_1_W},
	{"BOTH_LK_DL_DL_T_L_1", BOTH_LK_DL_DL_T_L_1},
	{"BOTH_LK_DL_DL_T_SB_1_L", BOTH_LK_DL_DL_T_SB_1_L},
	{"BOTH_LK_DL_DL_T_SB_1_W", BOTH_LK_DL_DL_T_SB_1_W},
	{"BOTH_LK_DL_ST_S_B_1_L", BOTH_LK_DL_ST_S_B_1_L},
	{"BOTH_LK_DL_ST_S_B_1_W", BOTH_LK_DL_ST_S_B_1_W},
	{"BOTH_LK_DL_ST_S_L_1", BOTH_LK_DL_ST_S_L_1},
	{"BOTH_LK_DL_ST_S_SB_1_L", BOTH_LK_DL_ST_S_SB_1_L},
	{"BOTH_LK_DL_ST_S_SB_1_W", BOTH_LK_DL_ST_S_SB_1_W},
	{"BOTH_LK_DL_ST_T_B_1_L", BOTH_LK_DL_ST_T_B_1_L},
	{"BOTH_LK_DL_ST_T_B_1_W", BOTH_LK_DL_ST_T_B_1_W},
	{"BOTH_LK_DL_ST_T_L_1", BOTH_LK_DL_ST_T_L_1},
	{"BOTH_LK_DL_ST_T_SB_1_L", BOTH_LK_DL_ST_T_SB_1_L},
	{"BOTH_LK_DL_ST_T_SB_1_W", BOTH_LK_DL_ST_T_SB_1_W},
	{"BOTH_LK_DL_S_S_B_1_L", BOTH_LK_DL_S_S_B_1_L},
	{"BOTH_LK_DL_S_S_B_1_W", BOTH_LK_DL_S_S_B_1_W},
	{"BOTH_LK_DL_S_S_L_1", BOTH_LK_DL_S_S_L_1},
	{"BOTH_LK_DL_S_S_SB_1_L", BOTH_LK_DL_S_S_SB_1_L},
	{"BOTH_LK_DL_S_S_SB_1_W", BOTH_LK_DL_S_S_SB_1_W},
	{"BOTH_LK_DL_S_T_B_1_L", BOTH_LK_DL_S_T_B_1_L},
	{"BOTH_LK_DL_S_T_B_1_W", BOTH_LK_DL_S_T_B_1_W},
	{"BOTH_LK_DL_S_T_L_1", BOTH_LK_DL_S_T_L_1},
	{"BOTH_LK_DL_S_T_SB_1_L", BOTH_LK_DL_S_T_SB_1_L},
	{"BOTH_LK_DL_S_T_SB_1_W", BOTH_LK_DL_S_T_SB_1_W},
	{"BOTH_LK_ST_DL_S_B_1_L", BOTH_LK_ST_DL_S_B_1_L},
	{"BOTH_LK_ST_DL_S_B_1_W", BOTH_LK_ST_DL_S_B_1_W},
	{"BOTH_LK_ST_DL_S_L_1", BOTH_LK_ST_DL_S_L_1},
	{"BOTH_LK_ST_DL_S_SB_1_L", BOTH_LK_ST_DL_S_SB_1_L},
	{"BOTH_LK_ST_DL_S_SB_1_W", BOTH_LK_ST_DL_S_SB_1_W},
	{"BOTH_LK_ST_DL_T_B_1_L", BOTH_LK_ST_DL_T_B_1_L},
	{"BOTH_LK_ST_DL_T_B_1_W", BOTH_LK_ST_DL_T_B_1_W},
	{"BOTH_LK_ST_DL_T_L_1", BOTH_LK_ST_DL_T_L_1},
	{"BOTH_LK_ST_DL_T_SB_1_L", BOTH_LK_ST_DL_T_SB_1_L},
	{"BOTH_LK_ST_DL_T_SB_1_W", BOTH_LK_ST_DL_T_SB_1_W},
	{"BOTH_LK_ST_ST_S_B_1_L", BOTH_LK_ST_ST_S_B_1_L},
	{"BOTH_LK_ST_ST_S_B_1_W", BOTH_LK_ST_ST_S_B_1_W},
	{"BOTH_LK_ST_ST_S_L_1", BOTH_LK_ST_ST_S_L_1},
	{"BOTH_LK_ST_ST_S_SB_1_L", BOTH_LK_ST_ST_S_SB_1_L},
	{"BOTH_LK_ST_ST_S_SB_1_W", BOTH_LK_ST_ST_S_SB_1_W},
	{"BOTH_LK_ST_ST_T_B_1_L", BOTH_LK_ST_ST_T_B_1_L},
	{"BOTH_LK_ST_ST_T_B_1_W", BOTH_LK_ST_ST_T_B_1_W},
	{"BOTH_LK_ST_ST_T_L_1", BOTH_LK_ST_ST_T_L_1},
	{"BOTH_LK_ST_ST_T_SB_1_L", BOTH_LK_ST_ST_T_SB_1_L},
	{"BOTH_LK_ST_ST_T_SB_1_W", BOTH_LK_ST_ST_T_SB_1_W},
	{"BOTH_LK_ST_S_S_B_1_L", BOTH_LK_ST_S_S_B_1_L},
	{"BOTH_LK_ST_S_S_B_1_W", BOTH_LK_ST_S_S_B_1_W},
	{"BOTH_LK_ST_S_S_L_1", BOTH_LK_ST_S_S_L_1},
	{"BOTH_LK_ST_S_S_SB_1_L", BOTH_LK_ST_S_S_SB_1_L},
	{"BOTH_LK_ST_S_S_SB_1_W", BOTH_LK_ST_S_S_SB_1_W},
	{"BOTH_LK_ST_S_T_B_1_L", BOTH_LK_ST_S_T_B_1_L},
	{"BOTH_LK_ST_S_T_B_1_W", BOTH_LK_ST_S_T_B_1_W},
	{"BOTH_LK_ST_S_T_L_1", BOTH_LK_ST_S_T_L_1},
	{"BOTH_LK_ST_S_T_SB_1_L", BOTH_LK_ST_S_T_SB_1_L},
	{"BOTH_LK_ST_S_T_SB_1_W", BOTH_LK_ST_S_T_SB_1_W},
	{"BOTH_LK_S_S_S_L_2", BOTH_LK_S_S_S_L_2},
	{"BOTH_LK_S_S_T_L_2", BOTH_LK_S_S_T_L_2},
	{"BOTH_LK_DL_DL_S_L_2", BOTH_LK_DL_DL_S_L_2},
	{"BOTH_LK_DL_DL_T_L_2", BOTH_LK_DL_DL_T_L_2},
	{"BOTH_LK_ST_ST_S_L_2", BOTH_LK_ST_ST_S_L_2},
	{"BOTH_LK_ST_ST_T_L_2", BOTH_LK_ST_ST_T_L_2},
	{"BOTH_BF2RETURN", BOTH_BF2RETURN},
	{"BOTH_BF2BREAK", BOTH_BF2BREAK},
	{"BOTH_BF2LOCK", BOTH_BF2LOCK},
	{"BOTH_BF1RETURN", BOTH_BF1RETURN},
	{"BOTH_BF1BREAK", BOTH_BF1BREAK},
	{"BOTH_BF1LOCK", BOTH_BF1LOCK},
	{"BOTH_CWCIRCLE_R2__R_S1", BOTH_CWCIRCLE_R2__R_S1},
	{"BOTH_CCWCIRCLE_R2__L_S1", BOTH_CCWCIRCLE_R2__L_S1},
	{"BOTH_CWCIRCLE_A2__L__R", BOTH_CWCIRCLE_A2__L__R},
	{"BOTH_CCWCIRCLE_A2__R__L", BOTH_CCWCIRCLE_A2__R__L},
	{"BOTH_CWCIRCLEBREAK", BOTH_CWCIRCLEBREAK},
	{"BOTH_CCWCIRCLEBREAK", BOTH_CCWCIRCLEBREAK},
	{"BOTH_CWCIRCLELOCK", BOTH_CWCIRCLELOCK},
	{"BOTH_CCWCIRCLELOCK", BOTH_CCWCIRCLELOCK},
	{"BOTH_SABERDUAL_STANCE_ALT", BOTH_SABERDUAL_STANCE_ALT},
	{"BOTH_SABERSTAFF_STANCE_ALT", BOTH_SABERSTAFF_STANCE_ALT},
	{"BOTH_SABERBACKHAND_STANCE", BOTH_SABERBACKHAND_STANCE},
	{"BOTH_SABERYODA_STANCE", BOTH_SABERYODA_STANCE},
	{"BOTH_SABERFAST_STANCE", BOTH_SABERFAST_STANCE},
	{"BOTH_SABERFAST_STANCE_JKA", BOTH_SABERFAST_STANCE_JKA},
	{"BOTH_SABERSLOW_STANCE", BOTH_SABERSLOW_STANCE},
	{"BOTH_SABERSLOW_STANCE_JKA", BOTH_SABERSLOW_STANCE_JKA},
	{"BOTH_SABERDUAL_STANCE", BOTH_SABERDUAL_STANCE},
	{"BOTH_SABERDUAL_STANCE_JKA", BOTH_SABERDUAL_STANCE_JKA},
	{"BOTH_SABERDUAL_STANCE_IDLE", BOTH_SABERDUAL_STANCE_IDLE},
	{"BOTH_SABERSTAFF_STANCE", BOTH_SABERSTAFF_STANCE},
	{"BOTH_SABERSTAFF_STANCE_JKA", BOTH_SABERSTAFF_STANCE_JKA},
	{"BOTH_SABERSTAFF_STANCE_IDLE", BOTH_SABERSTAFF_STANCE_IDLE},
	{"BOTH_SABERSTANCE_STANCE_ALT", BOTH_SABERSTANCE_STANCE_ALT},
	{"BOTH_A2_STABBACK1", BOTH_A2_STABBACK1},
	{"BOTH_A2_STABBACK1B", BOTH_A2_STABBACK1B},
	{"BOTH_ATTACK_BACK", BOTH_ATTACK_BACK},
	{"BOTH_JUMPFLIPSLASHDOWN1", BOTH_JUMPFLIPSLASHDOWN1},
	{"BOTH_JUMPFLIPSTABDOWN", BOTH_JUMPFLIPSTABDOWN},
	{"BOTH_FORCELEAP2_T__B_", BOTH_FORCELEAP2_T__B_},
	{"BOTH_FORCELEAP_PALP", BOTH_FORCELEAP_PALP},
	{"BOTH_LUNGE2_B__T_", BOTH_LUNGE2_B__T_},
	{"BOTH_CROUCHATTACKBACK1", BOTH_CROUCHATTACKBACK1},
	{"BOTH_JUMPATTACK6", BOTH_JUMPATTACK6},
	{"BOTH_JUMPATTACK7", BOTH_JUMPATTACK7},
	{"BOTH_SPINATTACK6", BOTH_SPINATTACK6},
	{"BOTH_SPINATTACK7", BOTH_SPINATTACK7},
	{"BOTH_S1_S6", BOTH_S1_S6},
	{"BOTH_S6_S1", BOTH_S6_S1},
	{"BOTH_S1_S7", BOTH_S1_S7},
	{"BOTH_S7_S1", BOTH_S7_S1},
	{"BOTH_FORCELONGLEAP_START", BOTH_FORCELONGLEAP_START},
	{"BOTH_FORCELONGLEAP_ATTACK", BOTH_FORCELONGLEAP_ATTACK},
	{"BOTH_FORCELONGLEAP_LAND", BOTH_FORCELONGLEAP_LAND},
	{"BOTH_FORCEWALLRUNFLIP_START", BOTH_FORCEWALLRUNFLIP_START},
	{"BOTH_FORCEWALLRUNFLIP_END", BOTH_FORCEWALLRUNFLIP_END},
	{"BOTH_FORCEWALLRUNFLIP_ALT", BOTH_FORCEWALLRUNFLIP_ALT},
	{"BOTH_FORCEWALLREBOUND_FORWARD", BOTH_FORCEWALLREBOUND_FORWARD},
	{"BOTH_FORCEWALLREBOUND_LEFT", BOTH_FORCEWALLREBOUND_LEFT},
	{"BOTH_FORCEWALLREBOUND_BACK", BOTH_FORCEWALLREBOUND_BACK},
	{"BOTH_FORCEWALLREBOUND_RIGHT", BOTH_FORCEWALLREBOUND_RIGHT},
	{"BOTH_FORCEWALLHOLD_FORWARD", BOTH_FORCEWALLHOLD_FORWARD},
	{"BOTH_FORCEWALLHOLD_LEFT", BOTH_FORCEWALLHOLD_LEFT},
	{"BOTH_FORCEWALLHOLD_BACK", BOTH_FORCEWALLHOLD_BACK},
	{"BOTH_FORCEWALLHOLD_RIGHT", BOTH_FORCEWALLHOLD_RIGHT},
	{"BOTH_FORCEWALLRELEASE_FORWARD", BOTH_FORCEWALLRELEASE_FORWARD},
	{"BOTH_FORCEWALLRELEASE_LEFT", BOTH_FORCEWALLRELEASE_LEFT},
	{"BOTH_FORCEWALLRELEASE_BACK", BOTH_FORCEWALLRELEASE_BACK},
	{"BOTH_FORCEWALLRELEASE_RIGHT", BOTH_FORCEWALLRELEASE_RIGHT},
	{"BOTH_A7_KICK_F", BOTH_A7_KICK_F},
	{"BOTH_A7_KICK_B", BOTH_A7_KICK_B},
	{"BOTH_A7_KICK_R", BOTH_A7_KICK_R},
	{"BOTH_A7_KICK_L", BOTH_A7_KICK_L},
	{"BOTH_A7_KICK_S", BOTH_A7_KICK_S},
	{"BOTH_A7_KICK_BF", BOTH_A7_KICK_BF},
	{"BOTH_A7_KICK_BF_STOP", BOTH_A7_KICK_BF_STOP},
	{"BOTH_A7_KICK_RL", BOTH_A7_KICK_RL},
	{"BOTH_A7_KICK_F_AIR", BOTH_A7_KICK_F_AIR},
	{"BOTH_A7_KICK_F_AIR2", BOTH_A7_KICK_F_AIR2},
	{"BOTH_A7_KICK_B_AIR", BOTH_A7_KICK_B_AIR},
	{"BOTH_A7_KICK_R_AIR", BOTH_A7_KICK_R_AIR},
	{"BOTH_A7_KICK_L_AIR", BOTH_A7_KICK_L_AIR},
	{"BOTH_FLIP_ATTACK7", BOTH_FLIP_ATTACK7},
	{"BOTH_FLIP_HOLD7", BOTH_FLIP_HOLD7},
	{"BOTH_FLIP_LAND", BOTH_FLIP_LAND},
	{"BOTH_PULL_IMPALE_STAB", BOTH_PULL_IMPALE_STAB},
	{"BOTH_PULL_IMPALE_SWING", BOTH_PULL_IMPALE_SWING},
	{"BOTH_PULLED_INAIR_B", BOTH_PULLED_INAIR_B},
	{"BOTH_PULLED_INAIR_F", BOTH_PULLED_INAIR_F},
	{"BOTH_STABDOWN", BOTH_STABDOWN},
	{"BOTH_STABDOWN_BACKHAND", BOTH_STABDOWN_BACKHAND},
	{"BOTH_STABDOWN_STAFF", BOTH_STABDOWN_STAFF},
	{"BOTH_STABDOWN_DUAL", BOTH_STABDOWN_DUAL},
	{"BOTH_A6_SABERPROTECT", BOTH_A6_SABERPROTECT},
	{"BOTH_A7_SOULCAL", BOTH_A7_SOULCAL},
	{"BOTH_YODA_SPECIAL", BOTH_YODA_SPECIAL},
	{"BOTH_A1_SPECIAL", BOTH_A1_SPECIAL},
	{"BOTH_A2_SPECIAL", BOTH_A2_SPECIAL},
	{"BOTH_A3_SPECIAL", BOTH_A3_SPECIAL},
	{"BOTH_ROLL_STAB", BOTH_ROLL_STAB},
	{"BOTH_STAND1", BOTH_STAND1},
	{"BOTH_STAND1IDLE1", BOTH_STAND1IDLE1},
	{"BOTH_STAND2", BOTH_STAND2},
	{"BOTH_STAND2_JKA", BOTH_STAND2_JKA},
	{"BOTH_STAND2IDLE1", BOTH_STAND2IDLE1},
	{"BOTH_STAND2IDLE2", BOTH_STAND2IDLE2},
	{"BOTH_STAND3", BOTH_STAND3},
	{"BOTH_STAND3IDLE1", BOTH_STAND3IDLE1},
	{"BOTH_STAND4", BOTH_STAND4},
	{"BOTH_STAND5", BOTH_STAND5},
	{"BOTH_STAND5IDLE1", BOTH_STAND5IDLE1},
	{"BOTH_STAND6", BOTH_STAND6},
	{"BOTH_STAND8", BOTH_STAND8},
	{"BOTH_DOOKU_FULLDRAW", BOTH_DOOKU_FULLDRAW},
	{"BOTH_DOOKU_SMALLDRAW", BOTH_DOOKU_SMALLDRAW},
	{"BOTH_STAND1TO2_ALT", BOTH_STAND1TO2_ALT},
	{"BOTH_STAND1TO3_ALT", BOTH_STAND1TO3_ALT},
	{"BOTH_STAND1TO2", BOTH_STAND1TO2},
	{"BOTH_STAND2TO1", BOTH_STAND2TO1},
	{"BOTH_STAND2TO4", BOTH_STAND2TO4},
	{"BOTH_STAND4TO2", BOTH_STAND4TO2},
	{"BOTH_STAND4TOATTACK2", BOTH_STAND4TOATTACK2},
	{"BOTH_STANDUP2", BOTH_STANDUP2},
	{"BOTH_STAND5TOSIT3", BOTH_STAND5TOSIT3},
	{"BOTH_STAND1TOSTAND5", BOTH_STAND1TOSTAND5},
	{"BOTH_STAND5TOSTAND1", BOTH_STAND5TOSTAND1},
	{"BOTH_STAND5TOAIM", BOTH_STAND5TOAIM},
	{"BOTH_STAND5STARTLEDLOOKLEFT", BOTH_STAND5STARTLEDLOOKLEFT},
	{"BOTH_STARTLEDLOOKLEFTTOSTAND5", BOTH_STARTLEDLOOKLEFTTOSTAND5},
	{"BOTH_STAND5TOSTAND8", BOTH_STAND5TOSTAND8},
	{"BOTH_STAND7TOSTAND8", BOTH_STAND7TOSTAND8},
	{"BOTH_STAND8TOSTAND5", BOTH_STAND8TOSTAND5},
	{"BOTH_STAND9", BOTH_STAND9},
	{"BOTH_STAND9IDLE1", BOTH_STAND9IDLE1},
	{"BOTH_STAND5SHIFTWEIGHT", BOTH_STAND5SHIFTWEIGHT},
	{"BOTH_STAND5SHIFTWEIGHTSTART", BOTH_STAND5SHIFTWEIGHTSTART},
	{"BOTH_STAND5SHIFTWEIGHTSTOP", BOTH_STAND5SHIFTWEIGHTSTOP},
	{"BOTH_STAND5TURNLEFTSTART", BOTH_STAND5TURNLEFTSTART},
	{"BOTH_STAND5TURNLEFTSTOP", BOTH_STAND5TURNLEFTSTOP},
	{"BOTH_STAND5TURNRIGHTSTART", BOTH_STAND5TURNRIGHTSTART},
	{"BOTH_STAND5TURNRIGHTSTOP", BOTH_STAND5TURNRIGHTSTOP},
	{"BOTH_STAND5LOOK180LEFTSTART", BOTH_STAND5LOOK180LEFTSTART},
	{"BOTH_STAND5LOOK180LEFTSTOP", BOTH_STAND5LOOK180LEFTSTOP},
	{"BOTH_CONSOLE1START", BOTH_CONSOLE1START},
	{"BOTH_CONSOLE1", BOTH_CONSOLE1},
	{"BOTH_CONSOLE1STOP", BOTH_CONSOLE1STOP},
	{"BOTH_CONSOLE2START", BOTH_CONSOLE2START},
	{"BOTH_CONSOLE2", BOTH_CONSOLE2},
	{"BOTH_CONSOLE2STOP", BOTH_CONSOLE2STOP},
	{"BOTH_CONSOLE2HOLDCOMSTART", BOTH_CONSOLE2HOLDCOMSTART},
	{"BOTH_CONSOLE2HOLDCOMSTOP", BOTH_CONSOLE2HOLDCOMSTOP},
	{"BOTH_GUARD_LOOKAROUND1", BOTH_GUARD_LOOKAROUND1},
	{"BOTH_GUARD_IDLE1", BOTH_GUARD_IDLE1},
	{"BOTH_GESTURE1", BOTH_GESTURE1},
	{"BOTH_GESTURE2", BOTH_GESTURE2},
	{"BOTH_WALK1TALKCOMM1", BOTH_WALK1TALKCOMM1},
	{"BOTH_TALK1", BOTH_TALK1},
	{"BOTH_TALK2", BOTH_TALK2},
	{"BOTH_TALKCOMM1START", BOTH_TALKCOMM1START},
	{"BOTH_TALKCOMM1", BOTH_TALKCOMM1},
	{"BOTH_TALKCOMM1STOP", BOTH_TALKCOMM1STOP},
	{"BOTH_TALKGESTURE1", BOTH_TALKGESTURE1},
	{"BOTH_HEADTILTLSTART", BOTH_HEADTILTLSTART},
	{"BOTH_HEADTILTLSTOP", BOTH_HEADTILTLSTOP},
	{"BOTH_HEADTILTRSTART", BOTH_HEADTILTRSTART},
	{"BOTH_HEADTILTRSTOP", BOTH_HEADTILTRSTOP},
	{"BOTH_HEADNOD", BOTH_HEADNOD},
	{"BOTH_HEADSHAKE", BOTH_HEADSHAKE},
	{"BOTH_SIT2HEADTILTLSTART", BOTH_SIT2HEADTILTLSTART},
	{"BOTH_SIT2HEADTILTLSTOP", BOTH_SIT2HEADTILTLSTOP},
	{"BOTH_REACH1START", BOTH_REACH1START},
	{"BOTH_REACH1STOP", BOTH_REACH1STOP},
	{"BOTH_COME_ON1", BOTH_COME_ON1},
	{"BOTH_STEADYSELF1", BOTH_STEADYSELF1},
	{"BOTH_STEADYSELF1END", BOTH_STEADYSELF1END},
	{"BOTH_SILENCEGESTURE1", BOTH_SILENCEGESTURE1},
	{"BOTH_REACHFORSABER1", BOTH_REACHFORSABER1},
	{"BOTH_SABERKILLER1", BOTH_SABERKILLER1},
	{"BOTH_SABERKILLEE1", BOTH_SABERKILLEE1},
	{"BOTH_HUGGER1", BOTH_HUGGER1},
	{"BOTH_HUGGERSTOP1", BOTH_HUGGERSTOP1},
	{"BOTH_HUGGEE1", BOTH_HUGGEE1},
	{"BOTH_HUGGEESTOP1", BOTH_HUGGEESTOP1},
	{"BOTH_SABERTHROW1START", BOTH_SABERTHROW1START},
	{"BOTH_SABERTHROW1STOP", BOTH_SABERTHROW1STOP},
	{"BOTH_SABERTHROW2START", BOTH_SABERTHROW2START},
	{"BOTH_SABERTHROW2STOP", BOTH_SABERTHROW2STOP},
	{"BOTH_SIT1", BOTH_SIT1},
	{"BOTH_SIT2", BOTH_SIT2},
	{"BOTH_SIT3", BOTH_SIT3},
	{"BOTH_SIT2TOSTAND5", BOTH_SIT2TOSTAND5},
	{"BOTH_STAND5TOSIT2", BOTH_STAND5TOSIT2},
	{"BOTH_SIT2TOSIT4", BOTH_SIT2TOSIT4},
	{"BOTH_SIT3TOSTAND5", BOTH_SIT3TOSTAND5},
	{"BOTH_CROUCH1", BOTH_CROUCH1},
	{"BOTH_CROUCH1IDLE", BOTH_CROUCH1IDLE},
	{"BOTH_CROUCH1WALK", BOTH_CROUCH1WALK},
	{"BOTH_CROUCH1WALKBACK", BOTH_CROUCH1WALKBACK},
	{"BOTH_UNCROUCH1", BOTH_UNCROUCH1},
	{"BOTH_CROUCH2TOSTAND1", BOTH_CROUCH2TOSTAND1},
	{"BOTH_CROUCH3", BOTH_CROUCH3},
	{"BOTH_UNCROUCH3", BOTH_UNCROUCH3},
	{"BOTH_CROUCH4", BOTH_CROUCH4},
	{"BOTH_UNCROUCH4", BOTH_UNCROUCH4},
	{"BOTH_CROUCHDODGE", BOTH_CROUCHDODGE},
	{"BOTH_GUNSIT1", BOTH_GUNSIT1},
	{"BOTH_VS_MOUNT_L", BOTH_VS_MOUNT_L},
	{"BOTH_VS_DISMOUNT_L", BOTH_VS_DISMOUNT_L},
	{"BOTH_VS_MOUNT_R", BOTH_VS_MOUNT_R},
	{"BOTH_VS_DISMOUNT_R", BOTH_VS_DISMOUNT_R},
	{"BOTH_VS_MOUNTJUMP_L", BOTH_VS_MOUNTJUMP_L},
	{"BOTH_VS_MOUNTTHROW", BOTH_VS_MOUNTTHROW},
	{"BOTH_VS_MOUNTTHROW_L", BOTH_VS_MOUNTTHROW_L},
	{"BOTH_VS_MOUNTTHROW_R", BOTH_VS_MOUNTTHROW_R},
	{"BOTH_VS_MOUNTTHROWEE", BOTH_VS_MOUNTTHROWEE},
	{"BOTH_VS_LOOKLEFT", BOTH_VS_LOOKLEFT},
	{"BOTH_VS_LOOKRIGHT", BOTH_VS_LOOKRIGHT},
	{"BOTH_VS_TURBO", BOTH_VS_TURBO},
	{"BOTH_VS_REV", BOTH_VS_REV},
	{"BOTH_VS_AIR", BOTH_VS_AIR},
	{"BOTH_VS_AIR_G", BOTH_VS_AIR_G},
	{"BOTH_VS_AIR_SL", BOTH_VS_AIR_SL},
	{"BOTH_VS_AIR_SR", BOTH_VS_AIR_SR},
	{"BOTH_VS_LAND", BOTH_VS_LAND},
	{"BOTH_VS_LAND_G", BOTH_VS_LAND_G},
	{"BOTH_VS_LAND_SL", BOTH_VS_LAND_SL},
	{"BOTH_VS_LAND_SR", BOTH_VS_LAND_SR},
	{"BOTH_VS_IDLE", BOTH_VS_IDLE},
	{"BOTH_VS_IDLE_G", BOTH_VS_IDLE_G},
	{"BOTH_VS_IDLE_SL", BOTH_VS_IDLE_SL},
	{"BOTH_VS_IDLE_SR", BOTH_VS_IDLE_SR},
	{"BOTH_VS_LEANL", BOTH_VS_LEANL},
	{"BOTH_VS_LEANL_G", BOTH_VS_LEANL_G},
	{"BOTH_VS_LEANL_SL", BOTH_VS_LEANL_SL},
	{"BOTH_VS_LEANL_SR", BOTH_VS_LEANL_SR},
	{"BOTH_VS_LEANR", BOTH_VS_LEANR},
	{"BOTH_VS_LEANR_G", BOTH_VS_LEANR_G},
	{"BOTH_VS_LEANR_SL", BOTH_VS_LEANR_SL},
	{"BOTH_VS_LEANR_SR", BOTH_VS_LEANR_SR},
	{"BOTH_VS_ATL_S", BOTH_VS_ATL_S},
	{"BOTH_VS_ATR_S", BOTH_VS_ATR_S},
	{"BOTH_VS_ATR_TO_L_S", BOTH_VS_ATR_TO_L_S},
	{"BOTH_VS_ATL_TO_R_S", BOTH_VS_ATL_TO_R_S},
	{"BOTH_VS_ATR_G", BOTH_VS_ATR_G},
	{"BOTH_VS_ATL_G", BOTH_VS_ATL_G},
	{"BOTH_VS_ATF_G", BOTH_VS_ATF_G},
	{"BOTH_VS_PAIN1", BOTH_VS_PAIN1},
	{"BOTH_VT_MOUNT_L", BOTH_VT_MOUNT_L},
	{"BOTH_VT_MOUNT_R", BOTH_VT_MOUNT_R},
	{"BOTH_VT_MOUNT_B", BOTH_VT_MOUNT_B},
	{"BOTH_VT_DISMOUNT", BOTH_VT_DISMOUNT},
	{"BOTH_VT_DISMOUNT_L", BOTH_VT_DISMOUNT_L},
	{"BOTH_VT_DISMOUNT_R", BOTH_VT_DISMOUNT_R},
	{"BOTH_VT_WALK_FWD", BOTH_VT_WALK_FWD},
	{"BOTH_VT_WALK_REV", BOTH_VT_WALK_REV},
	{"BOTH_VT_WALK_FWD_L", BOTH_VT_WALK_FWD_L},
	{"BOTH_VT_WALK_FWD_R", BOTH_VT_WALK_FWD_R},
	{"BOTH_VT_RUN_FWD", BOTH_VT_RUN_FWD},
	{"BOTH_VT_RUN_REV", BOTH_VT_RUN_REV},
	{"BOTH_VT_RUN_FWD_L", BOTH_VT_RUN_FWD_L},
	{"BOTH_VT_RUN_FWD_R", BOTH_VT_RUN_FWD_R},
	{"BOTH_VT_SLIDEF", BOTH_VT_SLIDEF},
	{"BOTH_VT_AIR", BOTH_VT_AIR},
	{"BOTH_VT_ATB", BOTH_VT_ATB},
	{"BOTH_VT_PAIN1", BOTH_VT_PAIN1},
	{"BOTH_VT_DEATH1", BOTH_VT_DEATH1},
	{"BOTH_VT_STAND", BOTH_VT_STAND},
	{"BOTH_VT_BUCK", BOTH_VT_BUCK},
	{"BOTH_VT_LAND", BOTH_VT_LAND},
	{"BOTH_VT_TURBO", BOTH_VT_TURBO},
	{"BOTH_VT_IDLE_SL", BOTH_VT_IDLE_SL},
	{"BOTH_VT_IDLE_SR", BOTH_VT_IDLE_SR},
	{"BOTH_VT_IDLE", BOTH_VT_IDLE},
	{"BOTH_VT_IDLE1", BOTH_VT_IDLE1},
	{"BOTH_VT_IDLE_S", BOTH_VT_IDLE_S},
	{"BOTH_VT_IDLE_G", BOTH_VT_IDLE_G},
	{"BOTH_VT_IDLE_T", BOTH_VT_IDLE_T},
	{"BOTH_VT_ATL_S", BOTH_VT_ATL_S},
	{"BOTH_VT_ATR_S", BOTH_VT_ATR_S},
	{"BOTH_VT_ATR_TO_L_S", BOTH_VT_ATR_TO_L_S},
	{"BOTH_VT_ATL_TO_R_S", BOTH_VT_ATL_TO_R_S},
	{"BOTH_VT_ATR_G", BOTH_VT_ATR_G},
	{"BOTH_VT_ATL_G", BOTH_VT_ATL_G},
	{"BOTH_VT_ATF_G", BOTH_VT_ATF_G},
	{"BOTH_GEARS_OPEN", BOTH_GEARS_OPEN},
	{"BOTH_GEARS_CLOSE", BOTH_GEARS_CLOSE},
	{"BOTH_WINGS_OPEN", BOTH_WINGS_OPEN},
	{"BOTH_WINGS_CLOSE", BOTH_WINGS_CLOSE},
	{"BOTH_DEATH14_UNGRIP", BOTH_DEATH14_UNGRIP},
	{"BOTH_DEATH14_SITUP", BOTH_DEATH14_SITUP},
	{"BOTH_KNEES1", BOTH_KNEES1},
	{"BOTH_KNEES2", BOTH_KNEES2},
	{"BOTH_KNEES2TO1", BOTH_KNEES2TO1},
	{"BOTH_WALK1", BOTH_WALK1},
	{"BOTH_WALK2", BOTH_WALK2},
	{"BOTH_WALK_STAFF", BOTH_WALK_STAFF},
	{"BOTH_WALK_STAFF_AMD", BOTH_WALK_STAFF_AMD},
	{"BOTH_WALKBACK_STAFF", BOTH_WALKBACK_STAFF},
	{"BOTH_WALK_DUAL", BOTH_WALK_DUAL},
	{"BOTH_WALK_DUAL_AMD", BOTH_WALK_DUAL_AMD},
	{"BOTH_WALKBACK_DUAL", BOTH_WALKBACK_DUAL},
	{"BOTH_WALK5", BOTH_WALK5},
	{"BOTH_WALK6", BOTH_WALK6},
	{"BOTH_WALK7", BOTH_WALK7},
	{"BOTH_RUN1", BOTH_RUN1},
	{"BOTH_RUN1START", BOTH_RUN1START},
	{"BOTH_RUN1STOP", BOTH_RUN1STOP},
	{"BOTH_RUN2", BOTH_RUN2},
	{"BOTH_RUN1TORUN2", BOTH_RUN1TORUN2},
	{"BOTH_RUN2TORUN1", BOTH_RUN2TORUN1},
	{"BOTH_RUN4", BOTH_RUN4},
	{"BOTH_RUN_STAFF", BOTH_RUN_STAFF},
	{"BOTH_RUNBACK_STAFF", BOTH_RUNBACK_STAFF},
	{"BOTH_RUN_DUAL", BOTH_RUN_DUAL},
	{"BOTH_RUNBACK_DUAL", BOTH_RUNBACK_DUAL},
	{"BOTH_STRAFE_LEFT1", BOTH_STRAFE_LEFT1},
	{"BOTH_STRAFE_RIGHT1", BOTH_STRAFE_RIGHT1},
	{"BOTH_RUNSTRAFE_LEFT1", BOTH_RUNSTRAFE_LEFT1},
	{"BOTH_RUNSTRAFE_RIGHT1", BOTH_RUNSTRAFE_RIGHT1},
	{"BOTH_TURN_LEFT1", BOTH_TURN_LEFT1},
	{"BOTH_TURN_RIGHT1", BOTH_TURN_RIGHT1},
	{"BOTH_TURNSTAND1", BOTH_TURNSTAND1},
	{"BOTH_TURNSTAND2", BOTH_TURNSTAND2},
	{"BOTH_TURNSTAND3", BOTH_TURNSTAND3},
	{"BOTH_TURNSTAND4", BOTH_TURNSTAND4},
	{"BOTH_TURNSTAND5", BOTH_TURNSTAND5},
	{"BOTH_TURNCROUCH1", BOTH_TURNCROUCH1},
	{"BOTH_WALKBACK1", BOTH_WALKBACK1},
	{"BOTH_WALKBACK2", BOTH_WALKBACK2},
	{"BOTH_RUNBACK1", BOTH_RUNBACK1},
	{"BOTH_RUNBACK2", BOTH_RUNBACK2},
	{"BOTH_WALKBACK1_BLASTER", BOTH_WALKBACK1_BLASTER},
	{"BOTH_JUMP1", BOTH_JUMP1},
	{"BOTH_JUMP2", BOTH_JUMP2},
	{"BOTH_INAIR1", BOTH_INAIR1},
	{"BOTH_LAND1", BOTH_LAND1},
	{"BOTH_LAND2", BOTH_LAND2},
	{"BOTH_JUMPBACK1", BOTH_JUMPBACK1},
	{"BOTH_INAIRBACK1", BOTH_INAIRBACK1},
	{"BOTH_LANDBACK1", BOTH_LANDBACK1},
	{"BOTH_JUMPLEFT1", BOTH_JUMPLEFT1},
	{"BOTH_INAIRLEFT1", BOTH_INAIRLEFT1},
	{"BOTH_LANDLEFT1", BOTH_LANDLEFT1},
	{"BOTH_JUMPRIGHT1", BOTH_JUMPRIGHT1},
	{"BOTH_INAIRRIGHT1", BOTH_INAIRRIGHT1},
	{"BOTH_LANDRIGHT1", BOTH_LANDRIGHT1},
	{"BOTH_FORCEJUMP1", BOTH_FORCEJUMP1},
	{"BOTH_FORCEJUMP2", BOTH_FORCEJUMP2},
	{"BOTH_FORCEINAIR1", BOTH_FORCEINAIR1},
	{"BOTH_FORCELAND1", BOTH_FORCELAND1},
	{"BOTH_FORCEJUMPBACK1", BOTH_FORCEJUMPBACK1},
	{"BOTH_FORCEINAIRBACK1", BOTH_FORCEINAIRBACK1},
	{"BOTH_FORCELANDBACK1", BOTH_FORCELANDBACK1},
	{"BOTH_FORCEJUMPLEFT1", BOTH_FORCEJUMPLEFT1},
	{"BOTH_FORCEINAIRLEFT1", BOTH_FORCEINAIRLEFT1},
	{"BOTH_FORCELANDLEFT1", BOTH_FORCELANDLEFT1},
	{"BOTH_FORCEJUMPRIGHT1", BOTH_FORCEJUMPRIGHT1},
	{"BOTH_FORCEINAIRRIGHT1", BOTH_FORCEINAIRRIGHT1},
	{"BOTH_FORCELANDRIGHT1", BOTH_FORCELANDRIGHT1},
	{"BOTH_FLIP_F", BOTH_FLIP_F},
	{"BOTH_FLIP_B", BOTH_FLIP_B},
	{"BOTH_FLIP_L", BOTH_FLIP_L},
	{"BOTH_FLIP_R", BOTH_FLIP_R},
	{"BOTH_ROLL_F", BOTH_ROLL_F},
	{"BOTH_ROLL_B", BOTH_ROLL_B},
	{"BOTH_ROLL_L", BOTH_ROLL_L},
	{"BOTH_ROLL_R", BOTH_ROLL_R},
	{"BOTH_HOP_F", BOTH_HOP_F},
	{"BOTH_HOP_B", BOTH_HOP_B},
	{"BOTH_HOP_L", BOTH_HOP_L},
	{"BOTH_HOP_R", BOTH_HOP_R},
	{"BOTH_DODGE_FL", BOTH_DODGE_FL},
	{"BOTH_DODGE_FR", BOTH_DODGE_FR},
	{"BOTH_DODGE_BL", BOTH_DODGE_BL},
	{"BOTH_DODGE_BR", BOTH_DODGE_BR},
	{"BOTH_DODGE_L", BOTH_DODGE_L},
	{"BOTH_DODGE_R", BOTH_DODGE_R},
	{"BOTH_DODGE_HOLD_FL", BOTH_DODGE_HOLD_FL},
	{"BOTH_DODGE_HOLD_FR", BOTH_DODGE_HOLD_FR},
	{"BOTH_DODGE_HOLD_BL", BOTH_DODGE_HOLD_BL},
	{"BOTH_DODGE_HOLD_BR", BOTH_DODGE_HOLD_BR},
	{"BOTH_DODGE_HOLD_L", BOTH_DODGE_HOLD_L},
	{"BOTH_DODGE_HOLD_R", BOTH_DODGE_HOLD_R},
	{"BOTH_BLOCK_FL", BOTH_BLOCK_FL},
	{"BOTH_BLOCK_FR", BOTH_BLOCK_FR},
	{"BOTH_BLOCK_BL", BOTH_BLOCK_BL},
	{"BOTH_BLOCK_BR", BOTH_BLOCK_BR},
	{"BOTH_BLOCK_L", BOTH_BLOCK_L},
	{"BOTH_BLOCK_R", BOTH_BLOCK_R},
	{"BOTH_BLOCK_HOLD_FL", BOTH_BLOCK_HOLD_FL},
	{"BOTH_BLOCK_HOLD_FR", BOTH_BLOCK_HOLD_FR},
	{"BOTH_BLOCK_HOLD_BL", BOTH_BLOCK_HOLD_BL},
	{"BOTH_BLOCK_HOLD_BR", BOTH_BLOCK_HOLD_BR},
	{"BOTH_BLOCK_HOLD_L", BOTH_BLOCK_HOLD_L},
	{"BOTH_BLOCK_HOLD_R", BOTH_BLOCK_HOLD_R},
	{"BOTH_BLOCK_L_DUAL", BOTH_BLOCK_L_DUAL},
	{"BOTH_BLOCK_R_DUAL", BOTH_BLOCK_R_DUAL},
	{"BOTH_BLOCK_HOLD_L_DUAL", BOTH_BLOCK_HOLD_L_DUAL},
	{"BOTH_BLOCK_HOLD_R_DUAL", BOTH_BLOCK_HOLD_R_DUAL},
	{"BOTH_BLOCK_L_STAFF", BOTH_BLOCK_L_STAFF},
	{"BOTH_BLOCK_R_STAFF", BOTH_BLOCK_R_STAFF},
	{"BOTH_BLOCK_HOLD_L_STAFF", BOTH_BLOCK_HOLD_L_STAFF},
	{"BOTH_BLOCK_HOLD_R_STAFF", BOTH_BLOCK_HOLD_R_STAFF},
	{"BOTH_BLOCK_BACK_R", BOTH_BLOCK_BACK_R},
	{"BOTH_BLOCK_BACK_L", BOTH_BLOCK_BACK_L},
	{"BOTH_BLOCK_BACK_HOLD_R", BOTH_BLOCK_BACK_HOLD_R},
	{"BOTH_BLOCK_BACK_HOLD_L", BOTH_BLOCK_BACK_HOLD_L},
	{"BOTH_BLOCKATTACK_LEFT", BOTH_BLOCKATTACK_LEFT},
	{"BOTH_BLOCKATTACK_RIGHT", BOTH_BLOCKATTACK_RIGHT},
	{"BOTH_ENGAGETAUNT", BOTH_ENGAGETAUNT},
	{"BOTH_BOW", BOTH_BOW},
	{"BOTH_MEDITATE", BOTH_MEDITATE},
	{"BOTH_MEDITATE_END", BOTH_MEDITATE_END},
	{"BOTH_SHOWOFF_FAST", BOTH_SHOWOFF_FAST},
	{"BOTH_SHOWOFF_MEDIUM", BOTH_SHOWOFF_MEDIUM},
	{"BOTH_SHOWOFF_STRONG", BOTH_SHOWOFF_STRONG},
	{"BOTH_SHOWOFF_DUAL", BOTH_SHOWOFF_DUAL},
	{"BOTH_SHOWOFF_STAFF", BOTH_SHOWOFF_STAFF},
	{"BOTH_VICTORY_FAST", BOTH_VICTORY_FAST},
	{"BOTH_VICTORY_MEDIUM", BOTH_VICTORY_MEDIUM},
	{"BOTH_VICTORY_STRONG", BOTH_VICTORY_STRONG},
	{"BOTH_VICTORY_DUAL", BOTH_VICTORY_DUAL},
	{"BOTH_VICTORY_STAFF", BOTH_VICTORY_STAFF},
	{"BOTH_ARIAL_LEFT", BOTH_ARIAL_LEFT},
	{"BOTH_ARIAL_RIGHT", BOTH_ARIAL_RIGHT},
	{"BOTH_CARTWHEEL_LEFT", BOTH_CARTWHEEL_LEFT},
	{"BOTH_CARTWHEEL_RIGHT", BOTH_CARTWHEEL_RIGHT},
	{"BOTH_FLIP_LEFT", BOTH_FLIP_LEFT},
	{"BOTH_FLIP_BACK1", BOTH_FLIP_BACK1},
	{"BOTH_FLIP_BACK2", BOTH_FLIP_BACK2},
	{"BOTH_FLIP_BACK3", BOTH_FLIP_BACK3},
	{"BOTH_BUTTERFLY_LEFT", BOTH_BUTTERFLY_LEFT},
	{"BOTH_BUTTERFLY_RIGHT", BOTH_BUTTERFLY_RIGHT},
	{"BOTH_WALL_RUN_RIGHT", BOTH_WALL_RUN_RIGHT},
	{"BOTH_WALL_RUN_RIGHT_FLIP", BOTH_WALL_RUN_RIGHT_FLIP},
	{"BOTH_WALL_RUN_RIGHT_STOP", BOTH_WALL_RUN_RIGHT_STOP},
	{"BOTH_WALL_RUN_LEFT", BOTH_WALL_RUN_LEFT},
	{"BOTH_WALL_RUN_LEFT_FLIP", BOTH_WALL_RUN_LEFT_FLIP},
	{"BOTH_WALL_RUN_LEFT_STOP", BOTH_WALL_RUN_LEFT_STOP},
	{"BOTH_WALL_FLIP_RIGHT", BOTH_WALL_FLIP_RIGHT},
	{"BOTH_WALL_FLIP_LEFT", BOTH_WALL_FLIP_LEFT},
	{"BOTH_KNOCKDOWN1", BOTH_KNOCKDOWN1},
	{"BOTH_KNOCKDOWN2", BOTH_KNOCKDOWN2},
	{"BOTH_KNOCKDOWN3", BOTH_KNOCKDOWN3},
	{"BOTH_KNOCKDOWN4", BOTH_KNOCKDOWN4},
	{"BOTH_KNOCKDOWN5", BOTH_KNOCKDOWN5},
	{"BOTH_GETUP1", BOTH_GETUP1},
	{"BOTH_GETUP2", BOTH_GETUP2},
	{"BOTH_GETUP3", BOTH_GETUP3},
	{"BOTH_GETUP4", BOTH_GETUP4},
	{"BOTH_GETUP5", BOTH_GETUP5},
	{"BOTH_GETUP_CROUCH_F1", BOTH_GETUP_CROUCH_F1},
	{"BOTH_GETUP_CROUCH_B1", BOTH_GETUP_CROUCH_B1},
	{"BOTH_FORCE_GETUP_F1", BOTH_FORCE_GETUP_F1},
	{"BOTH_FORCE_GETUP_F2", BOTH_FORCE_GETUP_F2},
	{"BOTH_FORCE_GETUP_B1", BOTH_FORCE_GETUP_B1},
	{"BOTH_FORCE_GETUP_B2", BOTH_FORCE_GETUP_B2},
	{"BOTH_FORCE_GETUP_B3", BOTH_FORCE_GETUP_B3},
	{"BOTH_FORCE_GETUP_B4", BOTH_FORCE_GETUP_B4},
	{"BOTH_FORCE_GETUP_B5", BOTH_FORCE_GETUP_B5},
	{"BOTH_FORCE_GETUP_B6", BOTH_FORCE_GETUP_B6},
	{"BOTH_GETUP_BROLL_B", BOTH_GETUP_BROLL_B},
	{"BOTH_GETUP_BROLL_F", BOTH_GETUP_BROLL_F},
	{"BOTH_GETUP_BROLL_L", BOTH_GETUP_BROLL_L},
	{"BOTH_GETUP_BROLL_R", BOTH_GETUP_BROLL_R},
	{"BOTH_GETUP_FROLL_B", BOTH_GETUP_FROLL_B},
	{"BOTH_GETUP_FROLL_F", BOTH_GETUP_FROLL_F},
	{"BOTH_GETUP_FROLL_L", BOTH_GETUP_FROLL_L},
	{"BOTH_GETUP_FROLL_R", BOTH_GETUP_FROLL_R},
	{"BOTH_WALL_FLIP_BACK1", BOTH_WALL_FLIP_BACK1},
	{"BOTH_WALL_FLIP_BACK2", BOTH_WALL_FLIP_BACK2},
	{"BOTH_SPIN1", BOTH_SPIN1},
	{"BOTH_CEILING_CLING", BOTH_CEILING_CLING},
	{"BOTH_CEILING_DROP", BOTH_CEILING_DROP},
	{"BOTH_FJSS_TR_BL", BOTH_FJSS_TR_BL},
	{"BOTH_FJSS_TL_BR", BOTH_FJSS_TL_BR},
	{"BOTH_RIGHTHANDCHOPPEDOFF", BOTH_RIGHTHANDCHOPPEDOFF},
	{"BOTH_DEFLECTSLASH__R__L_FIN", BOTH_DEFLECTSLASH__R__L_FIN},
	{"BOTH_BASHED1", BOTH_BASHED1},
	{"BOTH_ARIAL_F1", BOTH_ARIAL_F1},
	{"BOTH_BUTTERFLY_FR1", BOTH_BUTTERFLY_FR1},
	{"BOTH_BUTTERFLY_FL1", BOTH_BUTTERFLY_FL1},
	{"BOTH_BACK_FLIP_UP", BOTH_BACK_FLIP_UP},
	{"BOTH_LOSE_SABER", BOTH_LOSE_SABER},
	{"BOTH_STAFF_TAUNT", BOTH_STAFF_TAUNT},
	{"BOTH_DUAL_TAUNT", BOTH_DUAL_TAUNT},
	{"BOTH_A6_FB", BOTH_A6_FB},
	{"BOTH_A6_LR", BOTH_A6_LR},
	{"BOTH_A7_HILT", BOTH_A7_HILT},
	{"BOTH_ALORA_SPIN_MD2", BOTH_ALORA_SPIN_MD2},
	{"BOTH_ALORA_FLIP_1_MD2", BOTH_ALORA_FLIP_1_MD2},
	{"BOTH_ALORA_FLIP_2_MD2", BOTH_ALORA_FLIP_2_MD2},
	{"BOTH_ALORA_FLIP_3_MD2", BOTH_ALORA_FLIP_3_MD2},
	{"BOTH_ALORA_FLIP_B_MD2", BOTH_ALORA_FLIP_B_MD2},
	{"BOTH_ALORA_SPIN_THROW_MD2", BOTH_ALORA_SPIN_THROW_MD2},
	{"BOTH_ALORA_SPIN_SLASH_MD2", BOTH_ALORA_SPIN_SLASH_MD2},
	{"BOTH_ALORA_TAUNT_MD2", BOTH_ALORA_TAUNT_MD2},
	{"BOTH_ALORA_SPIN", BOTH_ALORA_SPIN},
	{"BOTH_ALORA_FLIP_1", BOTH_ALORA_FLIP_1},
	{"BOTH_ALORA_FLIP_2", BOTH_ALORA_FLIP_2},
	{"BOTH_ALORA_FLIP_3", BOTH_ALORA_FLIP_3},
	{"BOTH_ALORA_FLIP_B", BOTH_ALORA_FLIP_B},
	{"BOTH_ALORA_SPIN_THROW", BOTH_ALORA_SPIN_THROW},
	{"BOTH_ALORA_SPIN_SLASH", BOTH_ALORA_SPIN_SLASH},
	{"BOTH_ALORA_TAUNT", BOTH_ALORA_TAUNT},
	{"BOTH_ROSH_PAIN", BOTH_ROSH_PAIN},
	{"BOTH_ROSH_HEAL", BOTH_ROSH_HEAL},
	{"BOTH_TAVION_SCEPTERGROUND", BOTH_TAVION_SCEPTERGROUND},
	{"BOTH_TAVION_SWORDPOWER", BOTH_TAVION_SWORDPOWER},
	{"BOTH_SCEPTER_START", BOTH_SCEPTER_START},
	{"BOTH_SCEPTER_HOLD", BOTH_SCEPTER_HOLD},
	{"BOTH_SCEPTER_STOP", BOTH_SCEPTER_STOP},
	{"BOTH_KYLE_GRAB", BOTH_KYLE_GRAB},
	{"BOTH_KYLE_MISS", BOTH_KYLE_MISS},
	{"BOTH_KYLE_PA_1", BOTH_KYLE_PA_1},
	{"BOTH_PLAYER_PA_1", BOTH_PLAYER_PA_1},
	{"BOTH_KYLE_PA_2", BOTH_KYLE_PA_2},
	{"BOTH_PLAYER_PA_2", BOTH_PLAYER_PA_2},
	{"BOTH_PLAYER_PA_FLY", BOTH_PLAYER_PA_FLY},
	{"BOTH_KYLE_PA_3", BOTH_KYLE_PA_3},
	{"BOTH_PLAYER_PA_3", BOTH_PLAYER_PA_3},
	{"BOTH_PLAYER_PA_3_FLY", BOTH_PLAYER_PA_3_FLY},
	{"BOTH_BUCK_RIDER", BOTH_BUCK_RIDER},
	{"BOTH_HOLD_START", BOTH_HOLD_START},
	{"BOTH_HOLD_MISS", BOTH_HOLD_MISS},
	{"BOTH_HOLD_IDLE", BOTH_HOLD_IDLE},
	{"BOTH_HOLD_END", BOTH_HOLD_END},
	{"BOTH_HOLD_ATTACK", BOTH_HOLD_ATTACK},
	{"BOTH_HOLD_SNIFF", BOTH_HOLD_SNIFF},
	{"BOTH_HOLD_DROP", BOTH_HOLD_DROP},
	{"BOTH_GRABBED", BOTH_GRABBED},
	{"BOTH_RELEASED", BOTH_RELEASED},
	{"BOTH_HANG_IDLE", BOTH_HANG_IDLE},
	{"BOTH_HANG_ATTACK", BOTH_HANG_ATTACK},
	{"BOTH_HANG_PAIN", BOTH_HANG_PAIN},
	{"BOTH_HIT1", BOTH_HIT1},
	{"BOTH_LADDER_UP1", BOTH_LADDER_UP1},
	{"BOTH_LADDER_DWN1", BOTH_LADDER_DWN1},
	{"BOTH_LADDER_IDLE", BOTH_LADDER_IDLE},
	{"BOTH_FLY_SHIELDED", BOTH_FLY_SHIELDED},
	{"BOTH_SWIM_IDLE1", BOTH_SWIM_IDLE1},
	{"BOTH_SWIMFORWARD", BOTH_SWIMFORWARD},
	{"BOTH_SWIMBACKWARD", BOTH_SWIMBACKWARD},
	{"BOTH_SLEEP1", BOTH_SLEEP1},
	{"BOTH_SLEEP6START", BOTH_SLEEP6START},
	{"BOTH_SLEEP6STOP", BOTH_SLEEP6STOP},
	{"BOTH_SLEEP1GETUP", BOTH_SLEEP1GETUP},
	{"BOTH_SLEEP1GETUP2", BOTH_SLEEP1GETUP2},
	{"BOTH_CHOKE1START", BOTH_CHOKE1START},
	{"BOTH_CHOKE1STARTHOLD", BOTH_CHOKE1STARTHOLD},
	{"BOTH_CHOKE1", BOTH_CHOKE1},
	{"BOTH_CHOKE2", BOTH_CHOKE2},
	{"BOTH_CHOKE3", BOTH_CHOKE3},
	{"BOTH_POWERUP1", BOTH_POWERUP1},
	{"BOTH_TURNON", BOTH_TURNON},
	{"BOTH_TURNOFF", BOTH_TURNOFF},
	{"BOTH_BUTTON1", BOTH_BUTTON1},
	{"BOTH_BUTTON2", BOTH_BUTTON2},
	{"BOTH_BUTTON_HOLD", BOTH_BUTTON_HOLD},
	{"BOTH_BUTTON_RELEASE", BOTH_BUTTON_RELEASE},
	{"BOTH_RESISTPUSH", BOTH_RESISTPUSH},
	{"BOTH_FORCEPUSH", BOTH_FORCEPUSH},
	{"BOTH_FORCEPULL", BOTH_FORCEPULL},
	{"BOTH_MINDTRICK1", BOTH_MINDTRICK1},
	{"BOTH_MINDTRICK2", BOTH_MINDTRICK2},
	{"BOTH_FORCELIGHTNING", BOTH_FORCELIGHTNING},
	{"BOTH_FORCELIGHTNING_START", BOTH_FORCELIGHTNING_START},
	{"BOTH_FORCELIGHTNING_HOLD", BOTH_FORCELIGHTNING_HOLD},
	{"BOTH_FORCELIGHTNING_RELEASE", BOTH_FORCELIGHTNING_RELEASE},
	{"BOTH_FORCEHEAL_START", BOTH_FORCEHEAL_START},
	{"BOTH_FORCEHEAL_STOP", BOTH_FORCEHEAL_STOP},
	{"BOTH_FORCEHEAL_QUICK", BOTH_FORCEHEAL_QUICK},
	{"BOTH_SABERPULL", BOTH_SABERPULL},
	{"BOTH_FORCEGRIP1", BOTH_FORCEGRIP1},
	{"BOTH_FORCEGRIP3", BOTH_FORCEGRIP3},
	{"BOTH_FORCEGRIP3THROW", BOTH_FORCEGRIP3THROW},
	{"BOTH_FORCEGRIP_HOLD", BOTH_FORCEGRIP_HOLD},
	{"BOTH_FORCEGRIP_RELEASE", BOTH_FORCEGRIP_RELEASE},
	{"BOTH_TOSS1", BOTH_TOSS1},
	{"BOTH_TOSS2", BOTH_TOSS2},
	{"BOTH_FORCE_RAGE", BOTH_FORCE_RAGE},
	{"BOTH_FORCE_2HANDEDLIGHTNING", BOTH_FORCE_2HANDEDLIGHTNING},
	{"BOTH_FORCE_2HANDEDLIGHTNING_START", BOTH_FORCE_2HANDEDLIGHTNING_START},
	{"BOTH_FORCE_2HANDEDLIGHTNING_HOLD", BOTH_FORCE_2HANDEDLIGHTNING_HOLD},
	{"BOTH_FORCE_2HANDEDLIGHTNING_RELEASE", BOTH_FORCE_2HANDEDLIGHTNING_RELEASE},
	{"BOTH_FORCE_DRAIN", BOTH_FORCE_DRAIN},
	{"BOTH_FORCE_DRAIN_START", BOTH_FORCE_DRAIN_START},
	{"BOTH_FORCE_DRAIN_HOLD", BOTH_FORCE_DRAIN_HOLD},
	{"BOTH_FORCE_DRAIN_RELEASE", BOTH_FORCE_DRAIN_RELEASE},
	{"BOTH_FORCE_DRAIN_GRAB_START", BOTH_FORCE_DRAIN_GRAB_START},
	{"BOTH_FORCE_DRAIN_GRAB_HOLD", BOTH_FORCE_DRAIN_GRAB_HOLD},
	{"BOTH_FORCE_DRAIN_GRAB_HOLD_OLD", BOTH_FORCE_DRAIN_GRAB_HOLD_OLD},
	{"BOTH_FORCE_DRAIN_GRAB_END", BOTH_FORCE_DRAIN_GRAB_END},
	{"BOTH_FORCE_DRAIN_GRABBED", BOTH_FORCE_DRAIN_GRABBED},
	{"BOTH_FORCE_ABSORB", BOTH_FORCE_ABSORB},
	{"BOTH_FORCE_ABSORB_START", BOTH_FORCE_ABSORB_START},
	{"BOTH_FORCE_ABSORB_END", BOTH_FORCE_ABSORB_END},
	{"BOTH_FORCE_PROTECT", BOTH_FORCE_PROTECT},
	{"BOTH_FORCE_PROTECT_FAST", BOTH_FORCE_PROTECT_FAST},
	{"BOTH_WIND", BOTH_WIND},
	{"BOTH_STAND_TO_KNEEL", BOTH_STAND_TO_KNEEL},
	{"BOTH_KNEEL_TO_STAND", BOTH_KNEEL_TO_STAND},
	{"BOTH_KNEELATTACK", BOTH_KNEELATTACK},
	{"BOTH_TUSKENATTACK1", BOTH_TUSKENATTACK1},
	{"BOTH_TUSKENATTACK2", BOTH_TUSKENATTACK2},
	{"BOTH_TUSKENATTACK3", BOTH_TUSKENATTACK3},
	{"BOTH_TUSKENLUNGE1", BOTH_TUSKENLUNGE1},
	{"BOTH_TUSKENTAUNT1", BOTH_TUSKENTAUNT1},
	{"BOTH_COWER1_START", BOTH_COWER1_START},
	{"BOTH_COWER1", BOTH_COWER1},
	{"BOTH_COWER1_STOP", BOTH_COWER1_STOP},
	{"BOTH_SONICPAIN_START", BOTH_SONICPAIN_START},
	{"BOTH_SONICPAIN_HOLD", BOTH_SONICPAIN_HOLD},
	{"BOTH_SONICPAIN_END", BOTH_SONICPAIN_END},
	{"BOTH_STAND10", BOTH_STAND10},
	{"BOTH_STAND10_TALK1", BOTH_STAND10_TALK1},
	{"BOTH_STAND10_TALK2", BOTH_STAND10_TALK2},
	{"BOTH_STAND10TOSTAND1", BOTH_STAND10TOSTAND1},
	{"BOTH_STAND1_TALK1", BOTH_STAND1_TALK1},
	{"BOTH_STAND1_TALK2", BOTH_STAND1_TALK2},
	{"BOTH_STAND1_TALK3", BOTH_STAND1_TALK3},
	{"BOTH_SIT4", BOTH_SIT4},
	{"BOTH_SIT5", BOTH_SIT5},
	{"BOTH_SIT5_TALK1", BOTH_SIT5_TALK1},
	{"BOTH_SIT5_TALK2", BOTH_SIT5_TALK2},
	{"BOTH_SIT5_TALK3", BOTH_SIT5_TALK3},
	{"BOTH_SIT6", BOTH_SIT6},
	{"BOTH_SIT7", BOTH_SIT7},
	{"TORSO_DROPWEAP1", TORSO_DROPWEAP1},
	{"TORSO_DROPWEAP4", TORSO_DROPWEAP4},
	{"TORSO_RAISEWEAP1", TORSO_RAISEWEAP1},
	{"TORSO_RAISEWEAP4", TORSO_RAISEWEAP4},
	{"TORSO_WEAPONREADY1", TORSO_WEAPONREADY1},
	{"TORSO_WEAPONREADY2", TORSO_WEAPONREADY2},
	{"TORSO_WEAPONREADY3", TORSO_WEAPONREADY3},
	{"TORSO_WEAPONREADY4", TORSO_WEAPONREADY4},
	{"TORSO_WEAPONREADY10", TORSO_WEAPONREADY10},
	{"TORSO_WEAPONIDLE2", TORSO_WEAPONIDLE2},
	{"TORSO_WEAPONIDLE3", TORSO_WEAPONIDLE3},
	{"TORSO_WEAPONIDLE4", TORSO_WEAPONIDLE4},
	{"TORSO_WEAPONIDLE10", TORSO_WEAPONIDLE10},
	{"TORSO_SURRENDER_START", TORSO_SURRENDER_START},
	{"TORSO_SURRENDER_STOP", TORSO_SURRENDER_STOP},
	{"TORSO_CHOKING1", TORSO_CHOKING1},
	{"TORSO_HANDSIGNAL1", TORSO_HANDSIGNAL1},
	{"TORSO_HANDSIGNAL2", TORSO_HANDSIGNAL2},
	{"TORSO_HANDSIGNAL3", TORSO_HANDSIGNAL3},
	{"TORSO_HANDSIGNAL4", TORSO_HANDSIGNAL4},
	{"TORSO_HANDSIGNAL5", TORSO_HANDSIGNAL5},
	{"LEGS_TURN1", LEGS_TURN1},
	{"LEGS_TURN2", LEGS_TURN2},
	{"LEGS_LEAN_LEFT1", LEGS_LEAN_LEFT1},
	{"LEGS_LEAN_RIGHT1", LEGS_LEAN_RIGHT1},
	{"LEGS_CHOKING1", LEGS_CHOKING1},
	{"LEGS_LEFTUP1", LEGS_LEFTUP1},
	{"LEGS_LEFTUP2", LEGS_LEFTUP2},
	{"LEGS_LEFTUP3", LEGS_LEFTUP3},
	{"LEGS_LEFTUP4", LEGS_LEFTUP4},
	{"LEGS_LEFTUP5", LEGS_LEFTUP5},
	{"LEGS_RIGHTUP1", LEGS_RIGHTUP1},
	{"LEGS_RIGHTUP2", LEGS_RIGHTUP2},
	{"LEGS_RIGHTUP3", LEGS_RIGHTUP3},
	{"LEGS_RIGHTUP4", LEGS_RIGHTUP4},
	{"LEGS_RIGHTUP5", LEGS_RIGHTUP5},
	{"LEGS_S1_LUP1", LEGS_S1_LUP1},
	{"LEGS_S1_LUP2", LEGS_S1_LUP2},
	{"LEGS_S1_LUP3", LEGS_S1_LUP3},
	{"LEGS_S1_LUP4", LEGS_S1_LUP4},
	{"LEGS_S1_LUP5", LEGS_S1_LUP5},
	{"LEGS_S1_RUP1", LEGS_S1_RUP1},
	{"LEGS_S1_RUP2", LEGS_S1_RUP2},
	{"LEGS_S1_RUP3", LEGS_S1_RUP3},
	{"LEGS_S1_RUP4", LEGS_S1_RUP4},
	{"LEGS_S1_RUP5", LEGS_S1_RUP5},
	{"LEGS_S3_LUP1", LEGS_S3_LUP1},
	{"LEGS_S3_LUP2", LEGS_S3_LUP2},
	{"LEGS_S3_LUP3", LEGS_S3_LUP3},
	{"LEGS_S3_LUP4", LEGS_S3_LUP4},
	{"LEGS_S3_LUP5", LEGS_S3_LUP5},
	{"LEGS_S3_RUP1", LEGS_S3_RUP1},
	{"LEGS_S3_RUP2", LEGS_S3_RUP2},
	{"LEGS_S3_RUP3", LEGS_S3_RUP3},
	{"LEGS_S3_RUP4", LEGS_S3_RUP4},
	{"LEGS_S3_RUP5", LEGS_S3_RUP5},
	{"LEGS_S4_LUP1", LEGS_S4_LUP1},
	{"LEGS_S4_LUP2", LEGS_S4_LUP2},
	{"LEGS_S4_LUP3", LEGS_S4_LUP3},
	{"LEGS_S4_LUP4", LEGS_S4_LUP4},
	{"LEGS_S4_LUP5", LEGS_S4_LUP5},
	{"LEGS_S4_RUP1", LEGS_S4_RUP1},
	{"LEGS_S4_RUP2", LEGS_S4_RUP2},
	{"LEGS_S4_RUP3", LEGS_S4_RUP3},
	{"LEGS_S4_RUP4", LEGS_S4_RUP4},
	{"LEGS_S4_RUP5", LEGS_S4_RUP5},
	{"LEGS_S5_LUP1", LEGS_S5_LUP1},
	{"LEGS_S5_LUP2", LEGS_S5_LUP2},
	{"LEGS_S5_LUP3", LEGS_S5_LUP3},
	{"LEGS_S5_LUP4", LEGS_S5_LUP4},
	{"LEGS_S5_LUP5", LEGS_S5_LUP5},
	{"LEGS_S5_RUP1", LEGS_S5_RUP1},
	{"LEGS_S5_RUP2", LEGS_S5_RUP2},
	{"LEGS_S5_RUP3", LEGS_S5_RUP3},
	{"LEGS_S5_RUP4", LEGS_S5_RUP4},
	{"LEGS_S5_RUP5", LEGS_S5_RUP5},
	{"LEGS_S6_LUP1", LEGS_S6_LUP1},
	{"LEGS_S6_LUP2", LEGS_S6_LUP2},
	{"LEGS_S6_LUP3", LEGS_S6_LUP3},
	{"LEGS_S6_LUP4", LEGS_S6_LUP4},
	{"LEGS_S6_LUP5", LEGS_S6_LUP5},
	{"LEGS_S6_RUP1", LEGS_S6_RUP1},
	{"LEGS_S6_RUP2", LEGS_S6_RUP2},
	{"LEGS_S6_RUP3", LEGS_S6_RUP3},
	{"LEGS_S6_RUP4", LEGS_S6_RUP4},
	{"LEGS_S6_RUP5", LEGS_S6_RUP5},
	{"LEGS_S7_LUP1", LEGS_S7_LUP1},
	{"LEGS_S7_LUP2", LEGS_S7_LUP2},
	{"LEGS_S7_LUP3", LEGS_S7_LUP3},
	{"LEGS_S7_LUP4", LEGS_S7_LUP4},
	{"LEGS_S7_LUP5", LEGS_S7_LUP5},
	{"LEGS_S7_RUP1", LEGS_S7_RUP1},
	{"LEGS_S7_RUP2", LEGS_S7_RUP2},
	{"LEGS_S7_RUP3", LEGS_S7_RUP3},
	{"LEGS_S7_RUP4", LEGS_S7_RUP4},
	{"LEGS_S7_RUP5", LEGS_S7_RUP5},
	{"LEGS_TURN180", LEGS_TURN180},
	{"BOTH_CIN_1", BOTH_CIN_1},
	{"BOTH_CIN_2", BOTH_CIN_2},
	{"BOTH_CIN_3", BOTH_CIN_3},
	{"BOTH_CIN_4", BOTH_CIN_4},
	{"BOTH_CIN_5", BOTH_CIN_5},
	{"BOTH_CIN_6", BOTH_CIN_6},
	{"BOTH_CIN_7", BOTH_CIN_7},
	{"BOTH_CIN_8", BOTH_CIN_8},
	{"BOTH_CIN_9", BOTH_CIN_9},
	{"BOTH_CIN_10", BOTH_CIN_10},
	{"BOTH_CIN_11", BOTH_CIN_11},
	{"BOTH_CIN_12", BOTH_CIN_12},
	{"BOTH_CIN_13", BOTH_CIN_13},
	{"BOTH_CIN_14", BOTH_CIN_14},
	{"BOTH_CIN_15", BOTH_CIN_15},
	{"BOTH_CIN_16", BOTH_CIN_16},
	{"BOTH_CIN_17", BOTH_CIN_17},
	{"BOTH_CIN_18", BOTH_CIN_18},
	{"BOTH_CIN_19", BOTH_CIN_19},
	{"BOTH_CIN_20", BOTH_CIN_20},
	{"BOTH_CIN_21", BOTH_CIN_21},
	{"BOTH_CIN_22", BOTH_CIN_22},
	{"BOTH_CIN_23", BOTH_CIN_23},
	{"BOTH_CIN_24", BOTH_CIN_24},
	{"BOTH_CIN_25", BOTH_CIN_25},
	{"BOTH_CIN_26", BOTH_CIN_26},
	{"BOTH_CIN_27", BOTH_CIN_27},
	{"BOTH_CIN_28", BOTH_CIN_28},
	{"BOTH_CIN_29", BOTH_CIN_29},
	{"BOTH_CIN_30", BOTH_CIN_30},
	{"BOTH_CIN_31", BOTH_CIN_31},
	{"BOTH_CIN_32", BOTH_CIN_32},
	{"BOTH_CIN_33", BOTH_CIN_33},
	{"BOTH_CIN_34", BOTH_CIN_34},
	{"BOTH_CIN_35", BOTH_CIN_35},
	{"BOTH_CIN_36", BOTH_CIN_36},
	{"BOTH_CIN_37", BOTH_CIN_37},
	{"BOTH_CIN_38", BOTH_CIN_38},
	{"BOTH_CIN_39", BOTH_CIN_39},
	{"BOTH_CIN_40", BOTH_CIN_40},
	{"BOTH_CIN_41", BOTH_CIN_41},
	{"BOTH_CIN_42", BOTH_CIN_42},
	{"BOTH_CIN_43", BOTH_CIN_43},
	{"BOTH_CIN_44", BOTH_CIN_44},
	{"BOTH_CIN_45", BOTH_CIN_45},
	{"BOTH_CIN_46", BOTH_CIN_46},
	{"BOTH_CIN_47", BOTH_CIN_47},
	{"BOTH_CIN_48", BOTH_CIN_48},
	{"BOTH_CIN_49", BOTH_CIN_49},
	{"BOTH_CIN_50", BOTH_CIN_50},
	{"BOTH_CIN_51", BOTH_CIN_51},
	{"BOTH_CIN_52", BOTH_CIN_52},
	{"BOTH_CIN_53", BOTH_CIN_53},
	{"BOTH_CIN_54", BOTH_CIN_54},
	{"BOTH_CIN_55", BOTH_CIN_55},
	{"BOTH_CIN_56", BOTH_CIN_56},
	{"BOTH_CIN_57", BOTH_CIN_57},
	{"BOTH_CIN_58", BOTH_CIN_58},
	{"BOTH_CIN_59", BOTH_CIN_59},
	{"BOTH_CIN_60", BOTH_CIN_60},
	{"BOTH_CIN_61", BOTH_CIN_61},
	{"BOTH_CIN_62", BOTH_CIN_62},
	{"BOTH_CIN_63", BOTH_CIN_63},
	{"BOTH_CIN_64", BOTH_CIN_64},
	{"BOTH_CIN_65", BOTH_CIN_65},
	{"BOTH_CIN_66", BOTH_CIN_66},
	{"BOTH_CIN_67", BOTH_CIN_67},
	{"BOTH_CIN_68", BOTH_CIN_68},
	{"BOTH_CIN_69", BOTH_CIN_69},
	{"BOTH_CIN_70", BOTH_CIN_70},
	{"BOTH_CIN_71", BOTH_CIN_71},
	{"BOTH_CIN_72", BOTH_CIN_72},
	{"BOTH_CIN_73", BOTH_CIN_73},
	{"BOTH_CIN_74", BOTH_CIN_74},
	{"BOTH_CIN_75", BOTH_CIN_75},
	{"BOTH_CIN_76", BOTH_CIN_76},
	{"BOTH_CIN_77", BOTH_CIN_77},
	{"BOTH_CIN_78", BOTH_CIN_78},
	{"BOTH_CIN_79", BOTH_CIN_79},
	{"BOTH_CIN_80", BOTH_CIN_80},
	{"BOTH_CIN_81", BOTH_CIN_81},
	{"BOTH_CIN_82", BOTH_CIN_82},
	{"BOTH_CIN_83", BOTH_CIN_83},
	{"BOTH_CIN_84", BOTH_CIN_84},
	{"BOTH_CIN_85", BOTH_CIN_85},
	{"BOTH_CIN_86", BOTH_CIN_86},
	{"BOTH_CIN_87", BOTH_CIN_87},
	{"BOTH_CIN_88", BOTH_CIN_88},
	{"BOTH_CIN_89", BOTH_CIN_89},
	{"BOTH_CIN_90", BOTH_CIN_90},
	{"BOTH_CIN_91", BOTH_CIN_91},
	{"BOTH_CIN_92", BOTH_CIN_92},
	{"BOTH_CIN_93", BOTH_CIN_93},
	{"BOTH_CIN_94", BOTH_CIN_94},
	{"BOTH_CIN_95", BOTH_CIN_95},
	{"BOTH_CIN_96", BOTH_CIN_96},
	{"BOTH_CIN_97", BOTH_CIN_97},
	{"BOTH_CIN_98", BOTH_CIN_98},
	{"BOTH_CIN_99", BOTH_CIN_99},
	{"BOTH_CIN_100", BOTH_CIN_100},
	{"BOTH_CIN_101", BOTH_CIN_101},
	{"BOTH_CIN_102", BOTH_CIN_102},
	{"BOTH_CIN_103", BOTH_CIN_103},
	{"BOTH_CIN_104", BOTH_CIN_104},
	{"BOTH_CIN_105", BOTH_CIN_105},
	{"BOTH_CIN_106", BOTH_CIN_106},
	{"BOTH_CIN_107", BOTH_CIN_107},
	{"BOTH_CIN_108", BOTH_CIN_108},
	{"BOTH_CIN_109", BOTH_CIN_109},
	{"BOTH_CIN_110", BOTH_CIN_110},
	{"BOTH_CIN_111", BOTH_CIN_111},
	{"BOTH_CIN_112", BOTH_CIN_112},
	{"BOTH_CIN_113", BOTH_CIN_113},
	{"BOTH_CIN_114", BOTH_CIN_114},
	{"BOTH_CIN_115", BOTH_CIN_115},
	{"BOTH_CIN_116", BOTH_CIN_116},
	{"BOTH_CIN_117", BOTH_CIN_117},
	{"BOTH_CIN_118", BOTH_CIN_118},
	{"BOTH_CIN_119", BOTH_CIN_119},
	{"BOTH_CIN_120", BOTH_CIN_120},
	{"BOTH_CIN_121", BOTH_CIN_121},
	{"BOTH_CIN_122", BOTH_CIN_122},
	{"BOTH_CIN_123", BOTH_CIN_123},
	{"BOTH_CIN_124", BOTH_CIN_124},
	{"BOTH_CIN_125", BOTH_CIN_125},
	{"BOTH_MD_CIN_1", BOTH_MD_CIN_1},
	{"BOTH_MD_CIN_2", BOTH_MD_CIN_2},
	{"BOTH_MD_CIN_3", BOTH_MD_CIN_3},
	{"BOTH_MD_CIN_4", BOTH_MD_CIN_4},
	{"BOTH_MD_CIN_5", BOTH_MD_CIN_5},
	{"BOTH_MD_CIN_6", BOTH_MD_CIN_6},
	{"BOTH_MD_CIN_7", BOTH_MD_CIN_7},
	{"BOTH_MD_CIN_8", BOTH_MD_CIN_8},
	{"BOTH_MD_CIN_9", BOTH_MD_CIN_9},
	{"BOTH_MD_CIN_10", BOTH_MD_CIN_10},
	{"BOTH_MD_CIN_11", BOTH_MD_CIN_11},
	{"BOTH_MD_CIN_12", BOTH_MD_CIN_12},
	{"BOTH_MD_CIN_13", BOTH_MD_CIN_13},
	{"BOTH_MD_CIN_14", BOTH_MD_CIN_14},
	{"BOTH_MD_CIN_15", BOTH_MD_CIN_15},
	{"BOTH_MD_CIN_16", BOTH_MD_CIN_16},
	{"BOTH_MD_CIN_17", BOTH_MD_CIN_17},
	{"BOTH_MD_CIN_18", BOTH_MD_CIN_18},
	{"BOTH_MD_CIN_19", BOTH_MD_CIN_19},
	{"BOTH_MD_CIN_20", BOTH_MD_CIN_20},
	{"BOTH_MD_CIN_21", BOTH_MD_CIN_21},
	{"BOTH_MD_CIN_22", BOTH_MD_CIN_22},
	{"BOTH_MD_CIN_23", BOTH_MD_CIN_23},
	{"BOTH_MD_CIN_24", BOTH_MD_CIN_24},
	{"BOTH_MD_CIN_25", BOTH_MD_CIN_25},
	{"BOTH_MD_CIN_26", BOTH_MD_CIN_26},
	{"BOTH_MD_CIN_27", BOTH_MD_CIN_27},
	{"BOTH_MD_CIN_28", BOTH_MD_CIN_28},
	{"BOTH_MD_CIN_29", BOTH_MD_CIN_29},
	{"BOTH_MD_CIN_30", BOTH_MD_CIN_30},
	{"BOTH_MD_CIN_31", BOTH_MD_CIN_31},
	{"BOTH_MD_CIN_32", BOTH_MD_CIN_32},
	{"BOTH_MD_CIN_33", BOTH_MD_CIN_33},
	{"BOTH_MD_CIN_34", BOTH_MD_CIN_34},
	{"BOTH_MD_CIN_35", BOTH_MD_CIN_35},
	{"BOTH_MD_CIN_36", BOTH_MD_CIN_36},
	{"BOTH_MD_CIN_37", BOTH_MD_CIN_37},
	{"BOTH_MD_CIN_38", BOTH_MD_CIN_38},
	{"BOTH_MD_CIN_39", BOTH_MD_CIN_39},
	{"BOTH_MD_CIN_40", BOTH_MD_CIN_40},
	{"BOTH_MD_CIN_41", BOTH_MD_CIN_41},
	{"BOTH_MD_CIN_42", BOTH_MD_CIN_42},
	{"BOTH_MD_CIN_43", BOTH_MD_CIN_43},
	{"BOTH_MD_CIN_44", BOTH_MD_CIN_44},
	{"BOTH_MD_CIN_45", BOTH_MD_CIN_45},
	{"BOTH_MD_CIN_46", BOTH_MD_CIN_46},
	{"BOTH_MD_CIN_47", BOTH_MD_CIN_47},
	{"BOTH_MD_CIN_48", BOTH_MD_CIN_48},
	{"BOTH_MD_CIN_49", BOTH_MD_CIN_49},
	{"BOTH_MD_CIN_50", BOTH_MD_CIN_50},
	{"BOTH_MD_CIN_51", BOTH_MD_CIN_51},
	{"BOTH_MD_CIN_52", BOTH_MD_CIN_52},
	{"BOTH_MD_CIN_53", BOTH_MD_CIN_53},
	{"BOTH_MD_CIN_54", BOTH_MD_CIN_54},
	{"BOTH_MD_CIN_55", BOTH_MD_CIN_55},
	{"BOTH_MD_CIN_56", BOTH_MD_CIN_56},
	{"BOTH_MD_CIN_57", BOTH_MD_CIN_57},
	{"BOTH_MD_CIN_58", BOTH_MD_CIN_58},
	{"BOTH_MD_CIN_59", BOTH_MD_CIN_59},
	{"BOTH_MD_CIN_60", BOTH_MD_CIN_60},
	{"BOTH_MD_CIN_61", BOTH_MD_CIN_61},
	{"BOTH_MD_CIN_62", BOTH_MD_CIN_62},
	{"BOTH_MD_CIN_63", BOTH_MD_CIN_63},
	{"BOTH_MD_CIN_64", BOTH_MD_CIN_64},
	{"BOTH_MD_CIN_65", BOTH_MD_CIN_65},
	{"BOTH_MD_CIN_66", BOTH_MD_CIN_66},
	{"BOTH_MD_CIN_67", BOTH_MD_CIN_67},
	{"BOTH_MD_CIN_68", BOTH_MD_CIN_68},
	{"BOTH_MD_CIN_69", BOTH_MD_CIN_69},
	{"BOTH_MD_CIN_70", BOTH_MD_CIN_70},
	{"BOTH_MD_CIN_71", BOTH_MD_CIN_71},
	{"BOTH_MD_CIN_72", BOTH_MD_CIN_72},
	{"BOTH_MD_CIN_73", BOTH_MD_CIN_73},
	{"BOTH_MD_CIN_74", BOTH_MD_CIN_74},
	{"BOTH_MD_CIN_75", BOTH_MD_CIN_75},
	{"BOTH_MD_CIN_76", BOTH_MD_CIN_76},
	{"BOTH_MD_CIN_77", BOTH_MD_CIN_77},
	{"BOTH_MD_CIN_78", BOTH_MD_CIN_78},
	{"BOTH_MD_CIN_79", BOTH_MD_CIN_79},
	{"BOTH_MD_CIN_80", BOTH_MD_CIN_80},
	{"BOTH_MD_CIN_81", BOTH_MD_CIN_81},
	{"BOTH_MD_CIN_82", BOTH_MD_CIN_82},
	{"BOTH_MD_CIN_83", BOTH_MD_CIN_83},
	{"BOTH_MD_CIN_84", BOTH_MD_CIN_84},
	{"BOTH_MD_CIN_85", BOTH_MD_CIN_85},
	{"BOTH_MD_CIN_86", BOTH_MD_CIN_86},
	{"BOTH_MD_CIN_87", BOTH_MD_CIN_87},
	{"BOTH_MD_CIN_88", BOTH_MD_CIN_88},
	{"BOTH_MD_CIN_89", BOTH_MD_CIN_89},
	{"BOTH_MD_CIN_90", BOTH_MD_CIN_90},
	{"BOTH_MD_CIN_91", BOTH_MD_CIN_91},
	{"BOTH_MD_CIN_92", BOTH_MD_CIN_92},
	{"BOTH_MD_CIN_93", BOTH_MD_CIN_93},
	{"BOTH_MD_CIN_94", BOTH_MD_CIN_94},
	{"BOTH_MD_CIN_95", BOTH_MD_CIN_95},
	{"BOTH_MD_CIN_96", BOTH_MD_CIN_96},
	{"BOTH_MD_CIN_97", BOTH_MD_CIN_97},
	{"BOTH_MD_CIN_98", BOTH_MD_CIN_98},
	{"BOTH_MD_CIN_99", BOTH_MD_CIN_99},
	{"BOTH_MD_CIN_100", BOTH_MD_CIN_100},
	{"BOTH_LEDGE_GRAB", BOTH_LEDGE_GRAB},
	{"BOTH_LEDGE_HOLD", BOTH_LEDGE_HOLD},
	{"BOTH_LEDGE_LEFT", BOTH_LEDGE_LEFT},
	{"BOTH_LEDGE_RIGHT", BOTH_LEDGE_RIGHT},
	{"BOTH_LEDGE_MERCPULL", BOTH_LEDGE_MERCPULL},
	{"BOTH_LEDGE_JEDIPULL", BOTH_LEDGE_JEDIPULL},
	{"BOTH_KISSEE", BOTH_KISSEE},
	{"BOTH_KISSER", BOTH_KISSER},
	{"BOTH_KISSER1STOP", BOTH_KISSER1STOP},
	{"BOTH_P1_S1_T1_", BOTH_P1_S1_T1_},
	{"BOTH_P1_S1_B_", BOTH_P1_S1_B_},
	{"BOTH_P6_S1_B_", BOTH_P6_S1_B_},
	{"BOTH_P7_S1_B_", BOTH_P7_S1_B_},
	{"BOTH_P1_S1_B1_", BOTH_P1_S1_B1_},
	{"BOTH_P6_S1_B1_", BOTH_P6_S1_B1_},
	{"BOTH_P7_S1_B1_", BOTH_P7_S1_B1_},
	{"BOTH_GRIEVOUS_SPIN", BOTH_GRIEVOUS_SPIN},
	{"BOTH_FLAMETHROWER", BOTH_FLAMETHROWER},
	{"BOTH_WOOKIE_SLAP", BOTH_WOOKIE_SLAP},
	{"BOTH_FORCE_2HANDEDLIGHTNING_OLD", BOTH_FORCE_2HANDEDLIGHTNING_OLD},
	{"BOTH_FORCE_2HANDEDLIGHTNING_NEW", BOTH_FORCE_2HANDEDLIGHTNING_NEW},
	{"BOTH_2HANDPUSH", BOTH_2HANDPUSH},
	{"BOTH_WALKBACK_OLD2", BOTH_WALKBACK_OLD2},
	{"BOTH_FORCEGRIP_OLD", BOTH_FORCEGRIP_OLD},
	{"SBD_WALK_NORMAL", SBD_WALK_NORMAL},
	{"SBD_WALKBACK_NORMAL", SBD_WALKBACK_NORMAL},
	{"SBD_WALK_WEAPON", SBD_WALK_WEAPON},
	{"SBD_RUNBACK_NORMAL", SBD_RUNBACK_NORMAL},
	{"SBD_RUNING_WEAPON", SBD_RUNING_WEAPON},
	{"SBD_RUNBACK_WEAPON", SBD_RUNBACK_WEAPON},
	{"SBD_WEAPON_STANDING", SBD_WEAPON_STANDING},
	{"SBD_WEAPON_OUT_STANDING", SBD_WEAPON_OUT_STANDING},
	{"SBD_WALKBACK_WEAPON", SBD_WALKBACK_WEAPON},
	{"SBD_DEATH", SBD_DEATH},
	{"SBD_DEAD", SBD_DEAD},
	{"SBD_PAIN", SBD_PAIN},
	{"BOTH_DODGE_MANUAL_BL", BOTH_DODGE_MANUAL_BL},
	{"BOTH_DODGE_MANUAL_BR", BOTH_DODGE_MANUAL_BR},
	{"BOTH_DODGE_MANUAL_FL", BOTH_DODGE_MANUAL_FL},
	{"BOTH_DODGE_MANUAL_FR", BOTH_DODGE_MANUAL_FR},
	{"BOTH_DODGE_MANUAL_L", BOTH_DODGE_MANUAL_L},
	{"BOTH_DODGE_MANUAL_R", BOTH_DODGE_MANUAL_R},
	{"BOTH_MANUAL_BL", BOTH_MANUAL_BL},
	{"BOTH_MANUAL_BR", BOTH_MANUAL_BR},
	{"BOTH_MANUAL_FL", BOTH_MANUAL_FL},
	{"BOTH_MANUAL_FR", BOTH_MANUAL_FR},
	{"BOTH_MANUAL_L", BOTH_MANUAL_L},
	{"BOTH_MANUAL_R", BOTH_MANUAL_R},
	{"BOTH_ROLL_F1", BOTH_ROLL_F1},
	{"BOTH_ROLL_F2", BOTH_ROLL_F2},
	{"BOTH_DODGE_B", BOTH_DODGE_B},
	{"BOTH_MEDITATE1", BOTH_MEDITATE1},
	{"BOTH_MEDITATE_END1", BOTH_MEDITATE_END1},
	{"BOTH_FORCELONGLEAP_ATTACK2", BOTH_FORCELONGLEAP_ATTACK2},
	{"BOTH_FORCELONGLEAP_LAND2", BOTH_FORCELONGLEAP_LAND2},
	{"BOTH_DUELPISTOL_FIRE", BOTH_DUELPISTOL_FIRE},
	{"BOTH_DUELPISTOL_STAND", BOTH_DUELPISTOL_STAND},
	{"MELEE_STANCE_HOLD_T", MELEE_STANCE_HOLD_T},
	{"MELEE_STANCE_HOLD_LT", MELEE_STANCE_HOLD_LT},
	{"MELEE_STANCE_HOLD_RT", MELEE_STANCE_HOLD_RT},
	{"MELEE_STANCE_HOLD_BR", MELEE_STANCE_HOLD_BR},
	{"MELEE_STANCE_HOLD_BL", MELEE_STANCE_HOLD_BL},
	{"MELEE_STANCE_HOLD_B", MELEE_STANCE_HOLD_B},
	{"MELEE_STANCE_T", MELEE_STANCE_T},
	{"MELEE_STANCE_LT", MELEE_STANCE_LT},
	{"MELEE_STANCE_RT", MELEE_STANCE_RT},
	{"MELEE_STANCE_BR", MELEE_STANCE_BR},
	{"MELEE_STANCE_BL", MELEE_STANCE_BL},
	{"MELEE_STANCE_B", MELEE_STANCE_B},
	{"BOTH_ALERT1", BOTH_ALERT1},
	{"TORSO_WEAPONIDLE1", TORSO_WEAPONIDLE1},
	{"TORSO_WEAPONREADY5", TORSO_WEAPONREADY5},
	{"TORSO_WEAPONIDLE5", TORSO_WEAPONIDLE5},
	{"TORSO_WEAPONREADY6", TORSO_WEAPONREADY6},
	{"TORSO_WEAPONIDLE6", TORSO_WEAPONIDLE6},
	{"TORSO_WEAPONREADY7", TORSO_WEAPONREADY7},
	{"TORSO_WEAPONIDLE7", TORSO_WEAPONIDLE7},
	{"BOTH_RADIO_ONOFF", BOTH_RADIO_ONOFF},
	{"BOTH_TRIUMPHANT1START", BOTH_TRIUMPHANT1START},
	{"BOTH_TRIUMPHANT1STOP", BOTH_TRIUMPHANT1STOP},
	{"BOTH_TRIUMPHANT1STARTGESTURE", BOTH_TRIUMPHANT1STARTGESTURE},
	{"TORSO_DROPWEAP2", TORSO_DROPWEAP2},
	{"TORSO_DROPWEAP3", TORSO_DROPWEAP3},
	{"TORSO_RAISEWEAP2", TORSO_RAISEWEAP2},
	{"TORSO_RAISEWEAP3", TORSO_RAISEWEAP3},
	{"BOTH_SABERTAVION_STANCE", BOTH_SABERTAVION_STANCE},
	{"BOTH_SABERTAVION_STANCE_JKA", BOTH_SABERTAVION_STANCE_JKA},
	{"BOTH_SABERDESANN_STANCE", BOTH_SABERDESANN_STANCE},
	{"BOTH_SABERDESANN_STANCE_JKA", BOTH_SABERDESANN_STANCE_JKA},
	{"BOTH_SABERSTANCE_STANCE", BOTH_SABERSTANCE_STANCE},
	{"BOTH_A7_KICK_B2", BOTH_A7_KICK_B2},
	{"BOTH_A7_KICK_B3", BOTH_A7_KICK_B3},
	{"BOTH_MELEE_L", BOTH_MELEE_L},
	{"BOTH_MELEE_R", BOTH_MELEE_R},
	{"BOTH_A4_SPECIAL", BOTH_A4_SPECIAL},
	{"BOTH_A5_SPECIAL", BOTH_A5_SPECIAL},
	{"BOTH_WALK2B", BOTH_WALK2B},
	{"BOTH_SPRINT", BOTH_SPRINT},
	{"BOTH_DOWNTOPRONE", BOTH_DOWNTOPRONE},
	{"BOTH_STANDFROMPRONE", BOTH_STANDFROMPRONE},
	{"BOTH_PRONEIDLE", BOTH_PRONEIDLE},
	{"BOTH_FIREPRONE", BOTH_FIREPRONE},
	{"BOTH_LEOPARDCRAWL", BOTH_LEOPARDCRAWL},
	{"BOTH_LEOPARDCRAWLBACK", BOTH_LEOPARDCRAWLBACK},
	{"BOTH_LEOPARDCRAWLLEFT", BOTH_LEOPARDCRAWLLEFT},
	{"BOTH_LEOPARDCRAWLRIGHT", BOTH_LEOPARDCRAWLRIGHT},
	{"BOTH_STANDMELEE", BOTH_STANDMELEE},
	{"BOTH_ATTACK12", BOTH_ATTACK12},
	{"BOTH_FLIP_F2", BOTH_FLIP_F2},
	{"BOTH_LAND3", BOTH_LAND3},
	{"BOTH_A7_KICK_F2", BOTH_A7_KICK_F2},
	{"BOTH_RESISTPUSH2", BOTH_RESISTPUSH2},
	{"BOTH_CROUCH2", BOTH_CROUCH2},
	{"BOTH_WALK8", BOTH_WALK8},
	{"BOTH_WALK9", BOTH_WALK9},
	{"BOTH_WALK10", BOTH_WALK10},
	{"BOTH_WALK25", BOTH_WALK25},
	{"BOTH_RUN3", BOTH_RUN3},
	{"BOTH_RUN5", BOTH_RUN5},
	{"BOTH_RUN6", BOTH_RUN6},
	{"BOTH_RUN7", BOTH_RUN7},
	{"BOTH_RUN8", BOTH_RUN8},
	{"BOTH_RUN9", BOTH_RUN9},
	{"BOTH_RUN10", BOTH_RUN10},
	{"BOTH_MELEEUP", BOTH_MELEEUP},
	{"BOTH_LIE_DOWN1", BOTH_LIE_DOWN1},
	{"BOTH_LIE_DOWN2", BOTH_LIE_DOWN2},
	{"BOTH_LIE_DOWN3", BOTH_LIE_DOWN3},
	{"BOTH_PAIN2WRITHE1", BOTH_PAIN2WRITHE1},
	{"BOTH_PRONE2RLEG", BOTH_PRONE2RLEG},
	{"BOTH_PRONE2LLEG", BOTH_PRONE2LLEG},
	{"BOTH_WRITHING1", BOTH_WRITHING1},
	{"BOTH_WRITHING1RLEG", BOTH_WRITHING1RLEG},
	{"BOTH_WRITHING1LLEG", BOTH_WRITHING1LLEG},
	{"BOTH_WRITHING2", BOTH_WRITHING2},
	{"BOTH_INJURED1", BOTH_INJURED1},
	{"BOTH_INJURED2", BOTH_INJURED2},
	{"BOTH_INJURED3", BOTH_INJURED3},
	{"BOTH_INJURED6", BOTH_INJURED6},
	{"BOTH_INJURED6ATTACKSTART", BOTH_INJURED6ATTACKSTART},
	{"BOTH_INJURED6ATTACKSTOP", BOTH_INJURED6ATTACKSTOP},
	{"BOTH_INJURED6COMBADGE", BOTH_INJURED6COMBADGE},
	{"BOTH_INJURED6POINT", BOTH_INJURED6POINT},
	{"BOTH_INJUREDTOSTAND1", BOTH_INJUREDTOSTAND1},
	{"BOTH_PROPUP1", BOTH_PROPUP1},
	{"BOTH_CRAWLBACK1", BOTH_CRAWLBACK1},
	{"BOTH_SITWALL1", BOTH_SITWALL1},
	{"BOTH_SLEEP2", BOTH_SLEEP2},
	{"BOTH_SLEEP3", BOTH_SLEEP3},
	{"BOTH_SLEEP4", BOTH_SLEEP4},
	{"BOTH_SLEEP5", BOTH_SLEEP5},
	{"BOTH_SLEEP2GETUP", BOTH_SLEEP2GETUP},
	{"BOTH_SLEEP3GETUP", BOTH_SLEEP3GETUP},
	{"BOTH_SLEEP3DEATH", BOTH_SLEEP3DEATH},
	{"BOTH_SLEEP3DEAD", BOTH_SLEEP3DEAD},
	{"BOTH_SLEEP_IDLE1", BOTH_SLEEP_IDLE1},
	{"BOTH_SLEEP_IDLE2", BOTH_SLEEP_IDLE2},
	{"BOTH_SLEEP_IDLE3", BOTH_SLEEP_IDLE3},
	{"BOTH_SLEEP_IDLE4", BOTH_SLEEP_IDLE4},
	{"BOTH_SLEEP1_NOSE", BOTH_SLEEP1_NOSE},
	{"BOTH_SLEEP2_SHIFT", BOTH_SLEEP2_SHIFT},
	{"BOTH_RESTRAINED1", BOTH_RESTRAINED1},
	{"BOTH_RESTRAINED1POINT", BOTH_RESTRAINED1POINT},
	{"BOTH_LIFTED1", BOTH_LIFTED1},
	{"BOTH_CARRIED1", BOTH_CARRIED1},
	{"BOTH_CARRIED2", BOTH_CARRIED2},
	{"BOTH_SUPERPUSH", BOTH_SUPERPUSH},
	{"BOTH_MELEE3", BOTH_MELEE3},
	{"GLIDER_FLY", GLIDER_FLY},
	{"BOTH_DEADFLOP3", BOTH_DEADFLOP3},
	{"BOTH_DEADFLOP4", BOTH_DEADFLOP4},
	{"BOTH_DEADFLOP5", BOTH_DEADFLOP5},
	{"BOTH_DEADFORWARD1_FLOP", BOTH_DEADFORWARD1_FLOP},
	{"BOTH_DEADFORWARD2_FLOP", BOTH_DEADFORWARD2_FLOP},
	{"BOTH_DEADBACKWARD1_FLOP", BOTH_DEADBACKWARD1_FLOP},
	{"BOTH_DEADBACKWARD2_FLOP", BOTH_DEADBACKWARD2_FLOP},
	{"BOTH_LYINGDEAD1_FLOP", BOTH_LYINGDEAD1_FLOP},
	{"BOTH_STUMBLEDEAD1_FLOP", BOTH_STUMBLEDEAD1_FLOP},
	{"BOTH_FALLDEAD1_FLOP", BOTH_FALLDEAD1_FLOP},
	{"BOTH_PAIN19", BOTH_PAIN19},
	{"BOTH_PAIN20", BOTH_PAIN20},
	{"BOTH_ATTACK8", BOTH_ATTACK8},
	{"BOTH_ATTACK9", BOTH_ATTACK9},
	{"BOTH_MELEE4", BOTH_MELEE4},
	{"BOTH_MELEE5", BOTH_MELEE5},
	{"BOTH_MELEE6", BOTH_MELEE6},
	{"BOTH_STAND7", BOTH_STAND7},
	{"BOTH_TALKGESTURE2", BOTH_TALKGESTURE2},
	{"BOTH_TALKGESTURE3", BOTH_TALKGESTURE3},
	{"BOTH_TALKGESTURE4START", BOTH_TALKGESTURE4START},
	{"BOTH_TALKGESTURE4", BOTH_TALKGESTURE4},
	{"BOTH_TALKGESTURE4STOP", BOTH_TALKGESTURE4STOP},
	{"BOTH_TALKGESTURE5START", BOTH_TALKGESTURE5START},
	{"BOTH_TALKGESTURE5", BOTH_TALKGESTURE5},
	{"BOTH_TALKGESTURE5STOP", BOTH_TALKGESTURE5STOP},
	{"BOTH_TALKGESTURE6START", BOTH_TALKGESTURE6START},
	{"BOTH_TALKGESTURE6", BOTH_TALKGESTURE6},
	{"BOTH_TALKGESTURE6STOP", BOTH_TALKGESTURE6STOP},
	{"BOTH_TALKGESTURE7START", BOTH_TALKGESTURE7START},
	{"BOTH_TALKGESTURE7", BOTH_TALKGESTURE7},
	{"BOTH_TALKGESTURE7STOP", BOTH_TALKGESTURE7STOP},
	{"BOTH_TALKGESTURE8START", BOTH_TALKGESTURE8START},
	{"BOTH_TALKGESTURE8", BOTH_TALKGESTURE8},
	{"BOTH_TALKGESTURE8STOP", BOTH_TALKGESTURE8STOP},
	{"BOTH_TALKGESTURE9", BOTH_TALKGESTURE9},
	{"BOTH_TALKGESTURE10", BOTH_TALKGESTURE10},
	{"BOTH_TALKGESTURE11START", BOTH_TALKGESTURE11START},
	{"BOTH_TALKGESTURE11STOP", BOTH_TALKGESTURE11STOP},
	{"BOTH_TALKGESTURE12", BOTH_TALKGESTURE12},
	{"BOTH_TALKGESTURE13START", BOTH_TALKGESTURE13START},
	{"BOTH_TALKGESTURE13", BOTH_TALKGESTURE13},
	{"BOTH_TALKGESTURE13STOP", BOTH_TALKGESTURE13STOP},
	{"BOTH_TALKGESTURE14", BOTH_TALKGESTURE14},
	{"BOTH_TALKGESTURE15START", BOTH_TALKGESTURE15START},
	{"BOTH_TALKGESTURE15", BOTH_TALKGESTURE15},
	{"BOTH_TALKGESTURE15STOP", BOTH_TALKGESTURE15STOP},
	{"BOTH_TALKGESTURE16", BOTH_TALKGESTURE16},
	{"BOTH_TALKGESTURE17", BOTH_TALKGESTURE17},
	{"BOTH_TALKGESTURE18", BOTH_TALKGESTURE18},
	{"BOTH_TALKGESTURE19START", BOTH_TALKGESTURE19START},
	{"BOTH_TALKGESTURE19STOP", BOTH_TALKGESTURE19STOP},
	{"BOTH_TALKGESTURE20START", BOTH_TALKGESTURE20START},
	{"BOTH_TALKGESTURE21", BOTH_TALKGESTURE21},
	{"BOTH_TALKGESTURE22", BOTH_TALKGESTURE22},
	{"BOTH_TALKGESTURE23", BOTH_TALKGESTURE23},
	{"BOTH_PAUSE1START", BOTH_PAUSE1START},
	{"BOTH_PAUSE1STOP", BOTH_PAUSE1STOP},
	{"BOTH_HEADSHAKE1_REELO", BOTH_HEADSHAKE1_REELO},
	{"BOTH_SITHEADTILTLSTART", BOTH_SITHEADTILTLSTART},
	{"BOTH_SITHEADTILTLSTOP", BOTH_SITHEADTILTLSTOP},
	{"BOTH_SITHEADTILTRSTART", BOTH_SITHEADTILTRSTART},
	{"BOTH_SITHEADTILTRSTOP", BOTH_SITHEADTILTRSTOP},
	{"BOTH_SITHEADNOD", BOTH_SITHEADNOD},
	{"BOTH_SITHEADSHAKE", BOTH_SITHEADSHAKE},
	{"BOTH_EXAMINE1START", BOTH_EXAMINE1START},
	{"BOTH_EXAMINE1", BOTH_EXAMINE1},
	{"BOTH_EXAMINE1STOP", BOTH_EXAMINE1STOP},
	{"BOTH_EXAMINE2START", BOTH_EXAMINE2START},
	{"BOTH_EXAMINE2", BOTH_EXAMINE2},
	{"BOTH_EXAMINE2STOP", BOTH_EXAMINE2STOP},
	{"BOTH_EXAMINE3START", BOTH_EXAMINE3START},
	{"BOTH_EXAMINE3", BOTH_EXAMINE3},
	{"BOTH_EXAMINE3STOP", BOTH_EXAMINE3STOP},
	{"BOTH_LEANLEFT2START", BOTH_LEANLEFT2START},
	{"BOTH_LEANLEFT2STOP", BOTH_LEANLEFT2STOP},
	{"BOTH_LEANRIGHT3START", BOTH_LEANRIGHT3START},
	{"BOTH_LEANRIGHT3", BOTH_LEANRIGHT3},
	{"BOTH_LEANRIGHT3STOP", BOTH_LEANRIGHT3STOP},
	{"BOTH_FORCEFOUNTAIN1_START", BOTH_FORCEFOUNTAIN1_START},
	{"BOTH_FORCEFOUNTAIN1_MIDDLE", BOTH_FORCEFOUNTAIN1_MIDDLE},
	{"BOTH_FORCEFOUNTAIN1_LOOP", BOTH_FORCEFOUNTAIN1_LOOP},
	{"BOTH_FORCEFOUNTAIN1_STOP", BOTH_FORCEFOUNTAIN1_STOP},
	{"BOTH_THUMBING1", BOTH_THUMBING1},
	{"BOTH_PUNCHER1", BOTH_PUNCHER1},
	{"BOTH_CONSTRAINER1HOLD", BOTH_CONSTRAINER1HOLD},
	{"BOTH_CONSTRAINEE1HOLD", BOTH_CONSTRAINEE1HOLD},
	{"BOTH_CONSTRAINER1STAND", BOTH_CONSTRAINER1STAND},
	{"BOTH_CONSTRAINEE1STAND", BOTH_CONSTRAINEE1STAND},
	{"BOTH_CONSTRAINER1WALK", BOTH_CONSTRAINER1WALK},
	{"BOTH_CONSTRAINEE1WALK", BOTH_CONSTRAINEE1WALK},
	{"BOTH_CONSTRAINER1LOOP", BOTH_CONSTRAINER1LOOP},
	{"BOTH_CONSTRAINEE1LOOP", BOTH_CONSTRAINEE1LOOP},
	{"BOTH_HANDSHAKER1START", BOTH_HANDSHAKER1START},
	{"BOTH_HANDSHAKER1LOOP", BOTH_HANDSHAKER1LOOP},
	{"BOTH_HANDSHAKEE1START", BOTH_HANDSHAKEE1START},
	{"BOTH_HANDSHAKEE1LOOP", BOTH_HANDSHAKEE1LOOP},
	{"BOTH_LAUGH1START", BOTH_LAUGH1START},
	{"BOTH_LAUGH1STOP", BOTH_LAUGH1STOP},
	{"BOTH_ESCAPEPOD_LEAVE1", BOTH_ESCAPEPOD_LEAVE1},
	{"BOTH_ESCAPEPOD_LEAVE2", BOTH_ESCAPEPOD_LEAVE2},
	{"BOTH_HUGGERSTOP2", BOTH_HUGGERSTOP2},
	{"BOTH_HUGGEESTOP2", BOTH_HUGGEESTOP2},
	{"BOTH_KISSER1", BOTH_KISSER1},
	{"BOTH_KISSER1START1", BOTH_KISSER1START1},
	{"BOTH_KISSER1START2", BOTH_KISSER1START2},
	{"BOTH_KISSER1LOOP", BOTH_KISSER1LOOP},
	{"BOTH_KISSER1STOP1", BOTH_KISSER1STOP1},
	{"BOTH_KISSER1STOP2", BOTH_KISSER1STOP2},
	{"BOTH_KISSEE1", BOTH_KISSEE1},
	{"BOTH_KISSEE1START1", BOTH_KISSEE1START1},
	{"BOTH_KISSEE1START2", BOTH_KISSEE1START2},
	{"BOTH_KISSEE1LOOP", BOTH_KISSEE1LOOP},
	{"BOTH_KISSEE1STOP", BOTH_KISSEE1STOP},
	{"BOTH_KISSEE1STOP1", BOTH_KISSEE1STOP1},
	{"BOTH_KISSEE1STOP2", BOTH_KISSEE1STOP2},
	{"BOTH_BARTENDER_IDLE1", BOTH_BARTENDER_IDLE1},
	{"BOTH_BARTENDER_THROW1", BOTH_BARTENDER_THROW1},
	{"BOTH_BARTENDER_COWERSTART", BOTH_BARTENDER_COWERSTART},
	{"BOTH_BARTENDER_COWERLOOP", BOTH_BARTENDER_COWERLOOP},
	{"BOTH_BARTENDER_COWER", BOTH_BARTENDER_COWER},
	{"BOTH_THREATEN1_START", BOTH_THREATEN1_START},
	{"BOTH_THREATEN1", BOTH_THREATEN1},
	{"BOTH_INJURED4", BOTH_INJURED4},
	{"BOTH_INJURED4TO5", BOTH_INJURED4TO5},
	{"BOTH_INJURED5", BOTH_INJURED5},
	{"BOTH_COCKPIT_SIT", BOTH_COCKPIT_SIT},
	{"BOTH_COCKPIT_TALKR1START", BOTH_COCKPIT_TALKR1START},
	{"BOTH_COCKPIT_TALKR1STARTTOMID", BOTH_COCKPIT_TALKR1STARTTOMID},
	{"BOTH_COCKPIT_TALKR1MIDTOSTART", BOTH_COCKPIT_TALKR1MIDTOSTART},
	{"BOTH_COCKPIT_TALKR1STOP", BOTH_COCKPIT_TALKR1STOP},
	{"BOTH_COCKPIT_TALKR1STOPTOMID", BOTH_COCKPIT_TALKR1STOPTOMID},
	{"BOTH_COCKPIT_TALKR1MIDTOSTOP", BOTH_COCKPIT_TALKR1MIDTOSTOP},
	{"BOTH_COCKPIT_TALKR1", BOTH_COCKPIT_TALKR1},
	{"BOTH_COCKPIT_TALKL1START", BOTH_COCKPIT_TALKL1START},
	{"BOTH_COCKPIT_TALKL1STARTTOMID", BOTH_COCKPIT_TALKL1STARTTOMID},
	{"BOTH_COCKPIT_TALKL1MIDTOSTART", BOTH_COCKPIT_TALKL1MIDTOSTART},
	{"BOTH_COCKPIT_TALKL1STOP", BOTH_COCKPIT_TALKL1STOP},
	{"BOTH_COCKPIT_TALKL1STOPTOMID", BOTH_COCKPIT_TALKL1STOPTOMID},
	{"BOTH_COCKPIT_TALKL1MIDTOSTOP", BOTH_COCKPIT_TALKL1MIDTOSTOP},
	{"BOTH_COCKPIT_TALKL1", BOTH_COCKPIT_TALKL1},
	{"BOTH_COCKPIT_CONSOLE1", BOTH_COCKPIT_CONSOLE1},
	{"BOTH_COCKPIT_CONSOLE2", BOTH_COCKPIT_CONSOLE2},
	{"BOTH_COCKPIT_CONSOLE2_PARTIAL", BOTH_COCKPIT_CONSOLE2_PARTIAL},
	{"BOTH_COCKPIT_HEADNOD", BOTH_COCKPIT_HEADNOD},
	{"BOTH_COCKPIT_HEADSHAKE", BOTH_COCKPIT_HEADSHAKE},
	{"BOTH_COCKPIT_HEADTILTLSTART", BOTH_COCKPIT_HEADTILTLSTART},
	{"BOTH_COCKPIT_HEADTILTLSTOP", BOTH_COCKPIT_HEADTILTLSTOP},
	{"BOTH_COCKPIT_HEADTILTRSTART", BOTH_COCKPIT_HEADTILTRSTART},
	{"BOTH_COCKPIT_HEADTILTRSTOP", BOTH_COCKPIT_HEADTILTRSTOP},
	{"BOTH_COCKPIT_TALKGESTURE7START", BOTH_COCKPIT_TALKGESTURE7START},
	{"BOTH_COCKPIT_TALKGESTURE7STOP", BOTH_COCKPIT_TALKGESTURE7STOP},
	{"BOTH_COCKPIT_TALKGESTURE8START", BOTH_COCKPIT_TALKGESTURE8START},
	{"BOTH_COCKPIT_TALKGESTURE8STOP", BOTH_COCKPIT_TALKGESTURE8STOP},
	{"BOTH_COCKPIT_TALKGESTURE11START", BOTH_COCKPIT_TALKGESTURE11START},
	{"BOTH_COCKPIT_TALKGESTURE11STOP", BOTH_COCKPIT_TALKGESTURE11STOP},
	{"BOTH_COCKPIT_SLEEP6START", BOTH_COCKPIT_SLEEP6START},
	{"BOTH_COCKPIT_SLEEP6STOP", BOTH_COCKPIT_SLEEP6STOP},
	{"TORSO_HANDGESTURE1", TORSO_HANDGESTURE1},
	{"TORSO_HANDGESTURE2", TORSO_HANDGESTURE2},
	{"TORSO_HANDGESTURE3", TORSO_HANDGESTURE3},
	{"TORSO_HANDGESTURE4", TORSO_HANDGESTURE4},
	{"TORSO_HANDEXTEND1", TORSO_HANDEXTEND1},
	{"TORSO_HANDRETRACT1", TORSO_HANDRETRACT1},
	{"TORSO_DROPHELMET1", TORSO_DROPHELMET1},
	{"TORSO_RAISEHELMET1", TORSO_RAISEHELMET1},
	{"TORSO_REACHHELMET1", TORSO_REACHHELMET1},
	{"TORSO_GRABLBACKL", TORSO_GRABLBACKL},
	{"TORSO_GRABUBACKL", TORSO_GRABUBACKL},
	{"TORSO_GRABLBACKR", TORSO_GRABLBACKR},
	{"TORSO_GRABUBACKR", TORSO_GRABUBACKR},
	{"LEGS_WALKBACK1", LEGS_WALKBACK1},
	{"LEGS_WALKBACK2", LEGS_WALKBACK2},
	{"LEGS_RUNBACK1", LEGS_RUNBACK1},
	{"LEGS_RUNBACK2", LEGS_RUNBACK2},
	{"LEGS_KNEELDOWN1", LEGS_KNEELDOWN1},
	{"LEGS_KNEELUP1", LEGS_KNEELUP1},
	{"LEGS_CRLEAN_LEFT1", LEGS_CRLEAN_LEFT1},
	{"LEGS_CRLEAN_RIGHT1", LEGS_CRLEAN_RIGHT1},
	{"BOTH_ATTACK2IDLE1", BOTH_ATTACK2IDLE1},
	{"BOTH_STAND4IDLE1", BOTH_STAND4IDLE1},
	{"BOTH_STAND1TO3", BOTH_STAND1TO3},
	{"BOTH_STAND3TO1", BOTH_STAND3TO1},
	{"BOTH_STANDTOWALK1", BOTH_STANDTOWALK1},
	{"BOTH_STANDUP1", BOTH_STANDUP1},
	{"BOTH_STAND1_REELO", BOTH_STAND1_REELO},
	{"BOTH_STAND5_REELO", BOTH_STAND5_REELO},
	{"BOTH_GESTURE3", BOTH_GESTURE3},
	{"BOTH_COVERUP1_LOOP", BOTH_COVERUP1_LOOP},
	{"BOTH_COVERUP1_START", BOTH_COVERUP1_START},
	{"BOTH_COVERUP1_END", BOTH_COVERUP1_END},
	{"BOTH_SIT1STAND", BOTH_SIT1STAND},
	{"BOTH_SIT2TO3", BOTH_SIT2TO3},
	{"BOTH_SIT3TO1", BOTH_SIT3TO1},
	{"BOTH_SIT3TO2", BOTH_SIT3TO2},
	{"BOTH_SIT4TO5", BOTH_SIT4TO5},
	{"BOTH_SIT4TO6", BOTH_SIT4TO6},
	{"BOTH_SIT5TO4", BOTH_SIT5TO4},
	{"BOTH_SIT5TO6", BOTH_SIT5TO6},
	{"BOTH_SIT6TO4", BOTH_SIT6TO4},
	{"BOTH_SIT6TO5", BOTH_SIT6TO5},
	{"BOTH_SIT7TOSTAND1", BOTH_SIT7TOSTAND1},
	{"BOTH_CROUCH2IDLE", BOTH_CROUCH2IDLE},
	{"BOTH_GET_UP1", BOTH_GET_UP1},
	{"BOTH_GET_UP2", BOTH_GET_UP2},
	{"BOTH_RUMMAGE1START", BOTH_RUMMAGE1START},
	{"BOTH_RUMMAGE1", BOTH_RUMMAGE1},
	{"BOTH_RUMMAGE1STOP", BOTH_RUMMAGE1STOP},
	{"BOTH_HOLDGLASS1", BOTH_HOLDGLASS1},
	{"BOTH_SLIDEGLASS1", BOTH_SLIDEGLASS1},
	{"BOTH_SLAMSABERDOWN", BOTH_SLAMSABERDOWN},
	{"BOTH_WALK3", BOTH_WALK3},
	{"BOTH_WALK4", BOTH_WALK4},
	{"BOTH_WALKTORUN1", BOTH_WALKTORUN1},
	{"BOTH_RUNINJURED1", BOTH_RUNINJURED1},
	{"BOTH_RUNAWAY1", BOTH_RUNAWAY1},
	{"BOTH_SWIM1", BOTH_SWIM1},
	{"BOTH_ROLL_FR", BOTH_ROLL_FR},
	{"BOTH_ROLL_FL", BOTH_ROLL_FL},
	{"BOTH_ROLL_BR", BOTH_ROLL_BR},
	{"BOTH_ROLL_BL", BOTH_ROLL_BL},
	{"BOTH_DIVE1", BOTH_DIVE1},
	{"BOTH_WALL_FLIP_FWD", BOTH_WALL_FLIP_FWD},
	{"BOTH_DEATHFROMBACKSLASH", BOTH_DEATHFROMBACKSLASH},
	{"BOTH_ONLADDER_BOT1", BOTH_ONLADDER_BOT1},
	{"BOTH_OFFLADDER_BOT1", BOTH_OFFLADDER_BOT1},
	{"BOTH_ONLADDER_TOP1", BOTH_ONLADDER_TOP1},
	{"BOTH_OFFLADDER_TOP1", BOTH_OFFLADDER_TOP1},
	{"BOTH_LIFT1", BOTH_LIFT1},
	{"BOTH_STEP1", BOTH_STEP1},
	{"BOTH_HITWALL1", BOTH_HITWALL1},
	{"BOTH_AMBUSHLAND1", BOTH_AMBUSHLAND1},
	{"BOTH_BIRTH1", BOTH_BIRTH1},
	{"BOTH_FLY_IDLE1", BOTH_FLY_IDLE1},
	{"BOTH_FLY_IDLE2", BOTH_FLY_IDLE2},
	{"BOTH_FLY_START1", BOTH_FLY_START1},
	{"BOTH_FLY_STOP1", BOTH_FLY_STOP1},
	{"BOTH_FLY_LOOP1", BOTH_FLY_LOOP1},
	{"BOTH_FLOAT1", BOTH_FLOAT1},
	{"BOTH_FLOAT2", BOTH_FLOAT2},
	{"BOTH_FLOATCONSOLE1", BOTH_FLOATCONSOLE1},
	{"TORSO_WEAPONREADY8", TORSO_WEAPONREADY8},
	{"TORSO_WEAPONREADY9", TORSO_WEAPONREADY9},
	{"TORSO_WEAPONREADY11", TORSO_WEAPONREADY11},
	{"TORSO_WEAPONREADY12", TORSO_WEAPONREADY12},
	{"TORSO_WEAPONIDLE8", TORSO_WEAPONIDLE8},
	{"TORSO_WEAPONIDLE9", TORSO_WEAPONIDLE9},
	{"TORSO_WEAPONIDLE11", TORSO_WEAPONIDLE11},
	{"TORSO_WEAPONIDLE12", TORSO_WEAPONIDLE12},
	{"TORSO_HANDSIGNAL6", TORSO_HANDSIGNAL6},
	{"TORSO_HANDSIGNAL7", TORSO_HANDSIGNAL7},
	{"TORSO_HANDSIGNAL8", TORSO_HANDSIGNAL8},
	{"TORSO_HANDSIGNAL9", TORSO_HANDSIGNAL9},
	{"TORSO_HANDSIGNAL10", TORSO_HANDSIGNAL10},
	{"TORSO_HANDSIGNAL11", TORSO_HANDSIGNAL11},
	{"TORSO_HANDSIGNAL12", TORSO_HANDSIGNAL12},
	{"TORSO_HANDSIGNAL13", TORSO_HANDSIGNAL13},
	{"TORSO_SALUTE", TORSO_SALUTE},
	{"TORSO_2PISTOLATTACK", TORSO_2PISTOLATTACK},
	{"BOTH_2PISTOLREADY", BOTH_2PISTOLREADY},
	{"BOTH_2PISTOLSTANCE", BOTH_2PISTOLSTANCE},
	{"TORSO_ROCKETATTACK", TORSO_ROCKETATTACK},
	{"TORSO_ROCKETSTANCE", TORSO_ROCKETSTANCE},
	{"BOTH_ROCKETWALK", BOTH_ROCKETWALK},
	{"BOTH_2PISTOLWALK", BOTH_2PISTOLWALK},
	{"BOTH_PISTOLWALK", BOTH_PISTOLWALK},
	{"BOTH_RIFLEWALK", BOTH_RIFLEWALK},
	{"BOTH_ROCKETWALKBACK", BOTH_ROCKETWALKBACK},
	{"BOTH_2PISTOLWALKBACK", BOTH_2PISTOLWALKBACK},
	{"BOTH_PISTOLWALKBACK", BOTH_PISTOLWALKBACK},
	{"BOTH_RIFLEWALKBACK", BOTH_RIFLEWALKBACK},
	{"BOTH_FEMALEEWALK", BOTH_FEMALEEWALK},
	{"BOTH_FEMALEEWALKBACK", BOTH_FEMALEEWALKBACK},
	{"BOTH_PISTOLRUN", BOTH_PISTOLRUN},
	{"BOTH_RIFLERUN", BOTH_RIFLERUN},
	{"BOTH_ROCKETRUN", BOTH_ROCKETRUN},
	{"BOTH_RIFLECROUCHING", BOTH_RIFLECROUCHING},
	{"BOTH_RIFLECROUCHBACK", BOTH_RIFLECROUCHBACK},
	{"BOTH_PISTOLCROUCHING", BOTH_PISTOLCROUCHING},
	{"BOTH_PISTOLCROUCHBACK", BOTH_PISTOLCROUCHBACK},
	{"BOTH_RIFLEJUMP1", BOTH_RIFLEJUMP1},
	{"BOTHRIFLELAND1", BOTHRIFLELAND1},
	{"BOTH_HURDLE", BOTH_HURDLE},
	{"BOTH_PISTOLHURDLE", BOTH_PISTOLHURDLE},
	{"BOTH_RIFLEHURDLE", BOTH_RIFLEHURDLE},
	{"BOTH_FALLDEATH2", BOTH_FALLDEATH2},
	{"BOTH_FALLDEATH2INAIR", BOTH_FALLDEATH2INAIR},
	{"BOTH_FALLDEATH2LAND", BOTH_FALLDEATH2LAND},
	{"BOTH_FALLDEAD2LAND", BOTH_FALLDEAD2LAND},
	{"BOTH_FALLDEATH3", BOTH_FALLDEATH3},
	{"BOTH_FALLDEATH3INAIR", BOTH_FALLDEATH3INAIR},
	{"BOTH_FALLDEATH3LAND", BOTH_FALLDEATH3LAND},
	{"BOTH_FALLDEAD3LAND", BOTH_FALLDEAD3LAND},
	{"BOTH_PLANTBOMBSTART", BOTH_PLANTBOMBSTART},
	{"BOTH_PLANTBOMBIDLE", BOTH_PLANTBOMBIDLE},
	{"BOTH_PLANTBOMBFINISH", BOTH_PLANTBOMBFINISH},
	{"BOTH_TOSSITEM", BOTH_TOSSITEM},
	{"BOTH_WRISTCHAT", BOTH_WRISTCHAT},
	{"BOTH_WRISTCHATIDLE", BOTH_WRISTCHATIDLE},
	{"BOTH_WRISTCHATEND", BOTH_WRISTCHATEND},
	{"BOTH_HOLOMESSEGE", BOTH_HOLOMESSEGE},
	{"BOTH_HOLOMESSEGEIDLE", BOTH_HOLOMESSEGEIDLE},
	{"BOTH_HOLOMESSEGEEND", BOTH_HOLOMESSEGEEND},
	{"BOTH_USEMED", BOTH_USEMED},
	{"BOTH_FORCEDEADSIGHT", BOTH_FORCEDEADSIGHT},
	{"BOTH_FORCEDEADSIGHTIDLE", BOTH_FORCEDEADSIGHTIDLE},
	{"BOTH_FORCEDEADSIGHTRELEASE", BOTH_FORCEDEADSIGHTRELEASE},
	{"BOTH_FORCELIGHTNINGBIG", BOTH_FORCELIGHTNINGBIG},
	{"BOTH_FORCELIGHTNINGBIGIDLE", BOTH_FORCELIGHTNINGBIGIDLE},
	{"BOTH_FORCELIGHTNINGBIGEND", BOTH_FORCELIGHTNINGBIGEND},
	{"BOTH_FORCESHELL", BOTH_FORCESHELL},
	{"BOTH_FORCESHELLIDLE", BOTH_FORCESHELLIDLE},
	{"BOTH_FORCESHELLRELEASE", BOTH_FORCESHELLRELEASE},
	{"BOTH_FORCEREVIVE", BOTH_FORCEREVIVE},
	{"BOTH_FORCEREVIVEIDLE", BOTH_FORCEREVIVEIDLE},
	{"BOTH_FORCEREVIVEDONE", BOTH_FORCEREVIVEDONE},
	{"BOTH_FORCEFLIGHT", BOTH_FORCEFLIGHT},
	{"BOTH_FORCEFLIGHTIDLE", BOTH_FORCEFLIGHTIDLE},
	{"BOTH_FORCEABSORBSTART", BOTH_FORCEABSORBSTART},
	{"BOTH_FORCEABSORBIDLE", BOTH_FORCEABSORBIDLE},
	{"BOTH_FORCEABSORBFINISH", BOTH_FORCEABSORBFINISH},
	{"BOTH_FORCEORB", BOTH_FORCEORB},
	{"BOTH_FORCEDESTRUCTION", BOTH_FORCEDESTRUCTION},
	{"BOTH_FORCEBARRIER", BOTH_FORCEBARRIER},
	{"BOTH_FORCEBARRIERIDLE", BOTH_FORCEBARRIERIDLE},
	{"BOTH_FORCEBARRIERRELEASE", BOTH_FORCEBARRIERRELEASE},
	{"BOTH_FORCEHEAL", BOTH_FORCEHEAL},
	{"BOTH_FORCEHEALIDLE", BOTH_FORCEHEALIDLE},
	{"BOTH_FORCEHEALRELEASE", BOTH_FORCEHEALRELEASE},
	{"BOTH_FORCEREPULSE", BOTH_FORCEREPULSE},
	{"BOTH_FORCELIFT", BOTH_FORCELIFT},
	{"BOTH_FORCELEVITATE", BOTH_FORCELEVITATE},
	{"BOTH_FORCELEVITATEIDLE", BOTH_FORCELEVITATEIDLE},
	{"BOTH_FORCELEVITATEDONE", BOTH_FORCELEVITATEDONE},
	{"BOTH_FORCELEVITATEWAVE", BOTH_FORCELEVITATEWAVE},
	{"BOTH_FORCELEVITATED", BOTH_FORCELEVITATED},
	{"BOTH_FORCELEVITATEDIDLE", BOTH_FORCELEVITATEDIDLE},
	{"BOTH_FORCELEVITATEDLAND", BOTH_FORCELEVITATEDLAND},
	{"BOTH_FORCE_DRAIN_GRABBEDHOLD", BOTH_FORCE_DRAIN_GRABBEDHOLD},
	{"BOTH_FORCE_DRAIN_GRABBEDEND", BOTH_FORCE_DRAIN_GRABBEDEND},
	{"BOTH_FEMALERUN", BOTH_FEMALERUN},
	{"BOTH_BASE_PISTOLSTANCE", BOTH_BASE_PISTOLSTANCE},
	{"BOTH_BASE_PISTOLSHOOT", BOTH_BASE_PISTOLSHOOT},
	{"BOTH_BASE_RIFLESTANCE", BOTH_BASE_RIFLESTANCE},
	{"BOTH_BASE_RIFLESHOOT", BOTH_BASE_RIFLESHOOT},
	{"BOTH_AXE1", BOTH_AXE1},
	{"BOTH_AXE2", BOTH_AXE2},
	{"BOTH_AXE3", BOTH_AXE3},
	{"BOTH_AXE4", BOTH_AXE4},
	{"BOTH_A7_SLAP_L", BOTH_A7_SLAP_L},
	{"BOTH_A7_SLAP_R", BOTH_A7_SLAP_R},
	{"BOTH_LASER_CANNON_ATTACK1", BOTH_LASER_CANNON_ATTACK1},
	{"BOTH_LASER_CANNON_ATTACK2", BOTH_LASER_CANNON_ATTACK2},
	{"BOTH_PONTUS", BOTH_PONTUS},
	{"LASER_CANNON_ROOT", LASER_CANNON_ROOT},
	{"BOTH_DUALFIRE", BOTH_DUALFIRE},
	{"BOTH_LEFTFIRESTART", BOTH_LEFTFIRESTART},
	{"BOTH_LEFTFIRESTOP", BOTH_LEFTFIRESTOP},
	{"BOTH_SHUTDOWN", BOTH_SHUTDOWN},
	{"BOTH_STARTUP", BOTH_STARTUP},
	{"BOTH_ATTACK4_LAUNCHERS", BOTH_ATTACK4_LAUNCHERS},
	{"BOTH_1CRUFTFORGIL", BOTH_1CRUFTFORGIL},
	{"BOTH_BACKHAND_T__B_", BOTH_BACKHAND_T__B_},
	{"BOTH_BACKHAND__R__L", BOTH_BACKHAND__R__L},
	{"BOTH_BACKHAND_BR_TL", BOTH_BACKHAND_BR_TL},
	{"BOTH_BACKHAND_TR_BL", BOTH_BACKHAND_TR_BL},
	{"BOTH_SABERDUAL_BHSABERS_STANCE", BOTH_SABERDUAL_BHSABERS_STANCE},
	{"BOTH_BLOCK_BACK_HAND", BOTH_BLOCK_BACK_HAND},
	{"BOTH_SABER_IGNITION", BOTH_SABER_IGNITION},
	{"BOTH_SABER_IGNITION_JFA", BOTH_SABER_IGNITION_JFA},
	{"BOTH_YODA_RESISTFORCE", BOTH_YODA_RESISTFORCE},
	{"BOTH_SABERPULL_ALT", BOTH_SABERPULL_ALT},
	{"BOTH_SABER_BACKHAND_IGNITION", BOTH_SABER_BACKHAND_IGNITION},
	{"BOTH_CHOKE4", BOTH_CHOKE4},
	{"BOTH_VADERTAUNT", BOTH_VADERTAUNT},
	{"BOTH_VADERRUN1", BOTH_VADERRUN1},
	{"BOTH_VADERWALK1", BOTH_VADERWALK1},
	{"BOTH_VADERRUN2", BOTH_VADERRUN2},
	{"BOTH_VADERWALK2", BOTH_VADERWALK2},
	{"BOTH_DASH_F", BOTH_DASH_F},
	{"BOTH_DASH_B", BOTH_DASH_B},
	{"BOTH_DASH_L", BOTH_DASH_L},
	{"BOTH_DASH_R", BOTH_DASH_R},
	{"BOTH_SHOWOFF_OBI", BOTH_SHOWOFF_OBI},
	{"BOTH_SABEROBI_STANCE", BOTH_SABEROBI_STANCE},
	{"BOTH_SABEREADY_STANCE", BOTH_SABEREADY_STANCE},
	{"BOTH_SABER_REY_STANCE", BOTH_SABER_REY_STANCE},
	{"BOTH_KENOBI_LIGHTNINGBLOCK", BOTH_KENOBI_LIGHTNINGBLOCK},
	{"BOTH_GRIEVOUS_PROTECT", BOTH_GRIEVOUS_PROTECT},
	{"BOTH_P6_S6_TG_", BOTH_P6_S6_TG_},
	{"BOTH_SPINATTACKGRIEVOUS", BOTH_SPINATTACKGRIEVOUS},
	{"BOTH_GRIEVOUS_SABERON", BOTH_GRIEVOUS_SABERON},
	{"BOTH_GRIEVOUS_LUNGE", BOTH_GRIEVOUS_LUNGE},
	{"BOTH_SABERDUAL_STANCE_GRIEVOUS", BOTH_SABERDUAL_STANCE_GRIEVOUS},
	{"BOTH_YODA_CIN", BOTH_YODA_CIN},
	{"BOTH_SLAPDOWNRIGHT", BOTH_SLAPDOWNRIGHT},
	{"BOTH_SLAPDOWNLEFT", BOTH_SLAPDOWNLEFT},
	{"BOTH_FACEPROTECT", BOTH_FACEPROTECT},
	{"BOTH_K1_S1_TL_ALT", BOTH_K1_S1_TL_ALT},
	{"BOTH_K1_S1_TR_ALT", BOTH_K1_S1_TR_ALT},
	{"BOTH_K1_S1_TL_OLD", BOTH_K1_S1_TL_OLD},
	{"BOTH_K1_S1_TR_OLD", BOTH_K1_S1_TR_OLD},
	{"BOTH_SMACK_R", BOTH_SMACK_R},
	{"BOTH_SMACK_L", BOTH_SMACK_L},
	{"BOTH_K1_S1_TR_PB", BOTH_K1_S1_TR_PB},
	{"BOTH_K1_S1_TL_PB", BOTH_K1_S1_TL_PB},
	{"BOTH_SABERSINGLECROUCH", BOTH_SABERSINGLECROUCH},
	{"BOTH_SABERDUALCROUCH", BOTH_SABERDUALCROUCH},
	{"BOTH_SABERSTAFFCROUCH", BOTH_SABERSTAFFCROUCH},
	{"BOTH_SABER_BLOCKBOLT", BOTH_SABER_BLOCKBOLT},
	{"BOTH_PARRY_WALK", BOTH_PARRY_WALK},
	{"BOTH_MENUIDLE1", BOTH_MENUIDLE1},
	{"BOTH_P1_S1_BL_MD", BOTH_P1_S1_BL_MD},
	{"BOTH_P1_S1_BR_MD", BOTH_P1_S1_BR_MD},
	{"BOTH_P1_S1_TL_MD", BOTH_P1_S1_TL_MD},
	{"BOTH_P1_S1_TR_MD", BOTH_P1_S1_TR_MD},
	{"BOTH_P1_S1_T__MD", BOTH_P1_S1_T__MD},
	{"BOTH_P6_S6_BL_MD", BOTH_P6_S6_BL_MD},
	{"BOTH_P6_S6_BR_MD", BOTH_P6_S6_BR_MD},
	{"BOTH_P6_S6_TL_MD", BOTH_P6_S6_TL_MD},
	{"BOTH_P6_S6_TR_MD", BOTH_P6_S6_TR_MD},
	{"BOTH_P6_S6_T__MD", BOTH_P6_S6_T__MD},
	{"BOTH_P7_S7_BL_MD", BOTH_P7_S7_BL_MD},
	{"BOTH_P7_S7_BR_MD", BOTH_P7_S7_BR_MD},
	{"BOTH_P7_S7_TL_MD", BOTH_P7_S7_TL_MD},
	{"BOTH_P7_S7_TR_MD", BOTH_P7_S7_TR_MD},
	{"BOTH_P7_S7_T__MD", BOTH_P7_S7_T__MD},
	{"BOTH_K1_S1_TL_MD", BOTH_K1_S1_TL_MD},
	{"BOTH_K1_S1_TR_MD", BOTH_K1_S1_TR_MD},
	{"BOTH_SLAP_R", BOTH_SLAP_R},
	{"BOTH_SLAP_L", BOTH_SLAP_L},
	{"BOTH_FORCE_REPULSE", BOTH_FORCE_REPULSE},
	{"BOTH_MEDITATE_SABER", BOTH_MEDITATE_SABER},
	{"BOTH_MEDITATE_SABER_END", BOTH_MEDITATE_SABER_END},
	{"BOTH_SWEEP_KICK", BOTH_SWEEP_KICK},
	{"BOTH_FLYING_KICK", BOTH_FLYING_KICK},
	{"BOTH_KICK_F_MD", BOTH_KICK_F_MD},
	{"BOTH_DUAL_PUSH", BOTH_DUAL_PUSH},
	{"BOTH_STAREUP", BOTH_STAREUP},
	{"BOTH_STAREDOWN", BOTH_STAREDOWN},
	{"BOTH_SABERPULLOUT1", BOTH_SABERPULLOUT1},
	{"BOTH_SABERPULLOUT2", BOTH_SABERPULLOUT2},
	{"BOTH_BACKFLIP_FAR", BOTH_BACKFLIP_FAR},
	{"BOTH_HANGING", BOTH_HANGING},
	{"BOTH_DEFLECTING", BOTH_DEFLECTING},
	{"BOTH_SABERPULL_HOLD", BOTH_SABERPULL_HOLD},
	{"BOTH_SABERSTAFF_WALK_STANCE", BOTH_SABERSTAFF_WALK_STANCE},
	{"BOTH_SABER_IDLE_STANCE", BOTH_SABER_IDLE_STANCE},
	{"BOTH_SABER_IDLE_STANCE_STAFF", BOTH_SABER_IDLE_STANCE_STAFF},
	{"BOTH_SABER_IDLE_STANCE_DUAL", BOTH_SABER_IDLE_STANCE_DUAL},
	{"PLAYER_SURRENDER_START", PLAYER_SURRENDER_START},
	{"PLAYER_SURRENDER_STOP", PLAYER_SURRENDER_STOP},
	{"BOTH_WALK1_STICK", BOTH_WALK1_STICK},
	{"BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_LEFT", BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_LEFT},
	{"BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_RIGHT", BOTH_BOLT_BLOCK_BACKHAND_BOTTOM_RIGHT},
	{"BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_LEFT", BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_LEFT},
	{"BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_RIGHT", BOTH_BOLT_BLOCK_BACKHAND_MIDDLE_RIGHT},
	{"BOTH_BOLT_BLOCK_BACKHAND_TOP_LEFT", BOTH_BOLT_BLOCK_BACKHAND_TOP_LEFT},
	{"BOTH_BOLT_BLOCK_BACKHAND_TOP_MIDDLE", BOTH_BOLT_BLOCK_BACKHAND_TOP_MIDDLE},
	{"BOTH_BOLT_BLOCK_BACKHAND_TOP_RIGHT", BOTH_BOLT_BLOCK_BACKHAND_TOP_RIGHT},
	{"BOTH_BOLT_BLOCK_DUAL_BOTTOM_LEFT", BOTH_BOLT_BLOCK_DUAL_BOTTOM_LEFT},
	{"BOTH_BOLT_BLOCK_DUAL_BOTTOM_RIGHT", BOTH_BOLT_BLOCK_DUAL_BOTTOM_RIGHT},
	{"BOTH_BOLT_BLOCK_DUAL_MIDDLE_LEFT", BOTH_BOLT_BLOCK_DUAL_MIDDLE_LEFT},
	{"BOTH_BOLT_BLOCK_DUAL_MIDDLE_RIGHT", BOTH_BOLT_BLOCK_DUAL_MIDDLE_RIGHT},
	{"BOTH_BOLT_BLOCK_DUAL_TOP_LEFT", BOTH_BOLT_BLOCK_DUAL_TOP_LEFT},
	{"BOTH_BOLT_BLOCK_DUAL_TOP_MIDDLE", BOTH_BOLT_BLOCK_DUAL_TOP_MIDDLE},
	{"BOTH_BOLT_BLOCK_DUAL_TOP_RIGHT", BOTH_BOLT_BLOCK_DUAL_TOP_RIGHT},
	{"BOTH_BOLT_BLOCK_STAFF_BOTTOM_LEFT", BOTH_BOLT_BLOCK_STAFF_BOTTOM_LEFT},
	{"BOTH_BOLT_BLOCK_STAFF_BOTTOM_RIGHT", BOTH_BOLT_BLOCK_STAFF_BOTTOM_RIGHT},
	{"BOTH_BOLT_BLOCK_STAFF_MIDDLE_LEFT", BOTH_BOLT_BLOCK_STAFF_MIDDLE_LEFT},
	{"BOTH_BOLT_BLOCK_STAFF_MIDDLE_RIGHT", BOTH_BOLT_BLOCK_STAFF_MIDDLE_RIGHT},
	{"BOTH_BOLT_BLOCK_STAFF_TOP_LEFT", BOTH_BOLT_BLOCK_STAFF_TOP_LEFT},
	{"BOTH_BOLT_BLOCK_STAFF_TOP_MIDDLE", BOTH_BOLT_BLOCK_STAFF_TOP_MIDDLE},
	{"BOTH_BOLT_BLOCK_STAFF_TOP_RIGHT", BOTH_BOLT_BLOCK_STAFF_TOP_RIGHT},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT},
	{"BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT", BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT},
	{"BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT", BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT},
	{"BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT", BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT},
	{"BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT", BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT},
	{"BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT", BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT},
	{"BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE", BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE},
	{"BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT", BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT},
	{"BOTH_ATTACK_COMMAND", BOTH_ATTACK_COMMAND},
	{"BOTH_ORDER_RECIVED", BOTH_ORDER_RECIVED},
	{"BOTH_SPRINT_BAZOOKA", BOTH_SPRINT_BAZOOKA},
	{"BOTH_SPRINT_BLASTER", BOTH_SPRINT_BLASTER},
	{"BOTH_SPRINT_DOUBLE_PISTOL", BOTH_SPRINT_DOUBLE_PISTOL},
	{"BOTH_SPRINT_GRENADE", BOTH_SPRINT_GRENADE},
	{"BOTH_SPRINT_HEAVY", BOTH_SPRINT_HEAVY},
	{"BOTH_SPRINT_MINIGUN", BOTH_SPRINT_MINIGUN},
	{"BOTH_SPRINT_PISTOL", BOTH_SPRINT_PISTOL},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER", BOTH_SPRINT_SINGLE_LIGHTSABER},
	{"BOTH_SPRINT_STAFF_LIGHTSABER", BOTH_SPRINT_STAFF_LIGHTSABER},
	{"BOTH_SPRINT_DUAL_LIGHTSABER", BOTH_SPRINT_DUAL_LIGHTSABER},
	{"BOTH_WALK1_MDA", BOTH_WALK1_MDA},
	{"BOTH_JOG_BAZOOKA", BOTH_JOG_BAZOOKA},
	{"BOTH_JOG_BLASTER", BOTH_JOG_BLASTER},
	{"BOTH_JOG_DOUBLE_PISTOL", BOTH_JOG_DOUBLE_PISTOL},
	{"BOTH_JOG_GRENADE", BOTH_JOG_GRENADE},
	{"BOTH_JOG_HEAVY", BOTH_JOG_HEAVY},
	{"BOTH_JOG_MINIGUN", BOTH_JOG_MINIGUN},
	{"BOTH_JOG_PISTOL", BOTH_JOG_PISTOL},
	{"BOTH_WALK_BAZOOKA", BOTH_WALK_BAZOOKA},
	{"BOTH_WALK_BLASTER", BOTH_WALK_BLASTER},
	{"BOTH_WALK_DOUBLE_PISTOL", BOTH_WALK_DOUBLE_PISTOL},
	{"BOTH_WALK_GRENADE", BOTH_WALK_GRENADE},
	{"BOTH_WALK_HEAVY", BOTH_WALK_HEAVY},
	{"BOTH_WALK_MINIGUN", BOTH_WALK_MINIGUN},
	{"BOTH_WALK_PISTOL", BOTH_WALK_PISTOL},
	{"BOTH_STANDYODA_STICK", BOTH_STANDYODA_STICK},
	{"BOTH_STANDYODAIDLE_STICK", BOTH_STANDYODAIDLE_STICK},
	{"BOTH_RELOAD", BOTH_RELOAD},
	{"BOTH_RECHARGE", BOTH_RECHARGE},
	{"BOTH_RELOADFAIL", BOTH_RELOADFAIL},
	{"BOTH_RECHARGE_BAZOOKA", BOTH_RECHARGE_BAZOOKA},
	{"BOTH_RECHARGE_BLASTER", BOTH_RECHARGE_BLASTER},
	{"BOTH_RECHARGE_DOUBLE_PISTOL", BOTH_RECHARGE_DOUBLE_PISTOL},
	{"BOTH_RECHARGE_HEAVY", BOTH_RECHARGE_HEAVY},
	{"BOTH_RECHARGE_MINIGUN", BOTH_RECHARGE_MINIGUN},
	{"BOTH_RECHARGE_PISTOL", BOTH_RECHARGE_PISTOL},
	{"BOTH_RELOAD_BAZOOKA", BOTH_RELOAD_BAZOOKA},
	{"BOTH_RELOAD_BLASTER", BOTH_RELOAD_BLASTER},
	{"BOTH_RELOAD_DOUBLE_PISTOL", BOTH_RELOAD_DOUBLE_PISTOL},
	{"BOTH_RELOAD_HEAVY", BOTH_RELOAD_HEAVY},
	{"BOTH_RELOAD_MINIGUN", BOTH_RELOAD_MINIGUN},
	{"BOTH_RELOAD_PISTOL", BOTH_RELOAD_PISTOL},
	{"BOTH_RELOAD_FAIL_BAZOOKA", BOTH_RELOAD_FAIL_BAZOOKA},
	{"BOTH_RELOAD_FAIL_BLASTER", BOTH_RELOAD_FAIL_BLASTER},
	{"BOTH_RELOAD_FAIL_DOUBLE_PISTOL", BOTH_RELOAD_FAIL_DOUBLE_PISTOL},
	{"BOTH_RELOAD_FAIL_HEAVY", BOTH_RELOAD_FAIL_HEAVY},
	{"BOTH_RELOAD_FAIL_MINIGUN", BOTH_RELOAD_FAIL_MINIGUN},
	{"BOTH_RELOAD_FAIL_PISTOL", BOTH_RELOAD_FAIL_PISTOL},
	{"BOTH_STANCE_BAZOOKA", BOTH_STANCE_BAZOOKA},
	{"BOTH_STANCE_BAZOOKA_IDLE", BOTH_STANCE_BAZOOKA_IDLE},
	{"BOTH_STANCE_BLASTER", BOTH_STANCE_BLASTER},
	{"BOTH_STANCE_BLASTER_IDLE", BOTH_STANCE_BLASTER_IDLE},
	{"BOTH_STANCE_DOUBLE_PISTOL", BOTH_STANCE_DOUBLE_PISTOL},
	{"BOTH_STANCE_DOUBLE_PISTOL_IDLE", BOTH_STANCE_DOUBLE_PISTOL_IDLE},
	{"BOTH_STANCE_GRENADE", BOTH_STANCE_GRENADE},
	{"BOTH_STANCE_GRENADE_IDLE", BOTH_STANCE_GRENADE_IDLE},
	{"BOTH_STANCE_HEAVY", BOTH_STANCE_HEAVY},
	{"BOTH_STANCE_HEAVY_IDLE", BOTH_STANCE_HEAVY_IDLE},
	{"BOTH_STANCE_MINIGUN", BOTH_STANCE_MINIGUN},
	{"BOTH_STANCE_MINIGUN_IDLE", BOTH_STANCE_MINIGUN_IDLE},
	{"BOTH_STANCE_PISTOL", BOTH_STANCE_PISTOL},
	{"BOTH_STANCE_PISTOL_IDLE", BOTH_STANCE_PISTOL_IDLE},
	{"BOTH_STANCE_READY_BAZOOKA", BOTH_STANCE_READY_BAZOOKA},
	{"BOTH_STANCE_READY_BAZOOKA_IDLE", BOTH_STANCE_READY_BAZOOKA_IDLE},
	{"BOTH_STANCE_READY_BLASTER", BOTH_STANCE_READY_BLASTER},
	{"BOTH_STANCE_READY_BLASTER_IDLE", BOTH_STANCE_READY_BLASTER_IDLE},
	{"BOTH_STANCE_READY_DOUBLE_PISTOL", BOTH_STANCE_READY_DOUBLE_PISTOL},
	{"BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE", BOTH_STANCE_READY_DOUBLE_PISTOL_IDLE},
	{"BOTH_STANCE_READY_GRENADE", BOTH_STANCE_READY_GRENADE},
	{"BOTH_STANCE_READY_GRENADE_IDLE", BOTH_STANCE_READY_GRENADE_IDLE},
	{"BOTH_STANCE_READY_HEAVY", BOTH_STANCE_READY_HEAVY},
	{"BOTH_STANCE_READY_HEAVY_IDLE", BOTH_STANCE_READY_HEAVY_IDLE},
	{"BOTH_STANCE_READY_MINIGUN", BOTH_STANCE_READY_MINIGUN},
	{"BOTH_STANCE_READY_MINIGUN_IDLE", BOTH_STANCE_READY_MINIGUN_IDLE},
	{"BOTH_STANCE_READY_PISTOL", BOTH_STANCE_READY_PISTOL},
	{"BOTH_STANCE_READY_PISTOL_IDLE", BOTH_STANCE_READY_PISTOL_IDLE},
	{"BOTH_THERMAL_THROW_HEAVY", BOTH_THERMAL_THROW_HEAVY},
	{"BOTH_THERMAL_THROW_WEAK", BOTH_THERMAL_THROW_WEAK},
	{"BOTH_ATTACK_BAZOOKA", BOTH_ATTACK_BAZOOKA},
	{"BOTH_ATTACK_BLASTER", BOTH_ATTACK_BLASTER},
	{"BOTH_ATTACK_DOUBLE_PISTOL_LEFT", BOTH_ATTACK_DOUBLE_PISTOL_LEFT},
	{"BOTH_ATTACK_DOUBLE_PISTOL_RIGHT", BOTH_ATTACK_DOUBLE_PISTOL_RIGHT},
	{"BOTH_ATTACK_HEAVY", BOTH_ATTACK_HEAVY},
	{"BOTH_ATTACK_MINIGUN", BOTH_ATTACK_MINIGUN},
	{"BOTH_ATTACK_PISTOL", BOTH_ATTACK_PISTOL},
	{"BOTH_LEDGE_BIG_GRAB", BOTH_LEDGE_BIG_GRAB},
	{"BOTH_LEDGE_HOLD_IDLE", BOTH_LEDGE_HOLD_IDLE},
	{"BOTH_STANDYODA_STICK_IDLE", BOTH_STANDYODA_STICK_IDLE},
	{"BOTH_RIFLERELOAD", BOTH_RIFLERELOAD},
	{"BOTH_RIFLERECHARGE", BOTH_RIFLERECHARGE},
	{"BOTH_RIFLEFAIL", BOTH_RIFLEFAIL},
	{"BOTH_ROCKETRELOAD", BOTH_ROCKETRELOAD},
	{"BOTH_ROCKETCHARGE", BOTH_ROCKETCHARGE},
	{"BOTH_ROCKETFAIL", BOTH_ROCKETFAIL},
	{"BOTH_PISTOLRELOAD", BOTH_PISTOLRELOAD},
	{"BOTH_PISTOLCHARGE", BOTH_PISTOLCHARGE},
	{"BOTH_PISTOLFAIL", BOTH_PISTOLFAIL},
	{"TORSO_WEAPONREST2", TORSO_WEAPONREST2},
	{"TORSO_WEAPONREST3", TORSO_WEAPONREST3},
	{"TORSO_WEAPONREST4", TORSO_WEAPONREST4},
	{"BOTH_ATTACK_DUAL", BOTH_ATTACK_DUAL},
	{"BOTH_ATTACK_FP", BOTH_ATTACK_FP},
	{"BOTH_PF_GRENADE", BOTH_PF_GRENADE},
	{"BOTH_WALKBACK_PISTOL", BOTH_WALKBACK_PISTOL},
	{"BOTH_WALKBACK_BLASTER", BOTH_WALKBACK_BLASTER},
	{"BOTH_WALKBACK_HEAVY", BOTH_WALKBACK_HEAVY},
	{"BOTH_WALKBACK_GRENADE", BOTH_WALKBACK_GRENADE},
	{"BOTH_RUNBACK_PISTOL", BOTH_RUNBACK_PISTOL},
	{"BOTH_RUNBACK_BLASTER", BOTH_RUNBACK_BLASTER},
	{"BOTH_RUNBACK_HEAVY", BOTH_RUNBACK_HEAVY},
	{"BOTH_RUNBACK_GRENADE", BOTH_RUNBACK_GRENADE},
	{"BOTH_WALKBACK_DUALPISTOL", BOTH_WALKBACK_DUALPISTOL},
	{"BOTH_RUNBACK_DUALPISTOL", BOTH_RUNBACK_DUALPISTOL},
	{"BOTH_READY_DUAL", BOTH_READY_DUAL},
	{"BOTH_2PISTOLCHARGE", BOTH_2PISTOLCHARGE},
	{"BOTH_2PISTOLFAIL", BOTH_2PISTOLFAIL},
	{"BOTH_2PISTOLRELOAD", BOTH_2PISTOLRELOAD},
	{"BOTH_WEAPONREST2P", BOTH_WEAPONREST2P},
	{"TORSO_WEAPONIDLE2P", TORSO_WEAPONIDLE2P},
	{"BOTH_GRAPPLE_FIRE", BOTH_GRAPPLE_FIRE},
	{"BOTH_GRAPPLE_PULL", BOTH_GRAPPLE_PULL},
	{"BOTH_STAND_SABER_ON", BOTH_STAND_SABER_ON},
	{"BOTH_STAND_SABER_ON_IDLE", BOTH_STAND_SABER_ON_IDLE},
	{"BOTH_STAND_SABER_ON_DUELS", BOTH_STAND_SABER_ON_DUELS},
	{"BOTH_STAND_SABER_ON_IDLE_DUELS", BOTH_STAND_SABER_ON_IDLE_DUELS},
	{"BOTH_STAND_SABER_ON_STAFF", BOTH_STAND_SABER_ON_STAFF},
	{"BOTH_STAND_SABER_ON_IDLE_STAFF", BOTH_STAND_SABER_ON_IDLE_STAFF},
	{"BOTH_STAND_BLOCKING_ON", BOTH_STAND_BLOCKING_ON},
	{"BOTH_STAND_BLOCKING_ON_DUAL", BOTH_STAND_BLOCKING_ON_DUAL},
	{"BOTH_STAND_BLOCKING_ON_STAFF", BOTH_STAND_BLOCKING_ON_STAFF},
	{"BOTH_STAND_SABER_OFF_IDLE", BOTH_STAND_SABER_OFF_IDLE},
	{"BOTH_STAND_SABER_OFF", BOTH_STAND_SABER_OFF},
	{"BOTH_S1_S7_AMD", BOTH_S1_S7_AMD},
	{"BOTH_STAND_BLOCKING_ON_FORWARD", BOTH_STAND_BLOCKING_ON_FORWARD},
	{"BOTH_STAND_BLOCKING_ON_BACK", BOTH_STAND_BLOCKING_ON_BACK},
	{"BOTH_STAND_BLOCKING_ON_RIGHT", BOTH_STAND_BLOCKING_ON_RIGHT},
	{"BOTH_STAND_BLOCKING_ON_LEFT", BOTH_STAND_BLOCKING_ON_LEFT},
	{"BOTH_STAND_BLOCKING_ON_DUAL_FORWARD", BOTH_STAND_BLOCKING_ON_DUAL_FORWARD},
	{"BOTH_STAND_BLOCKING_ON_DUAL_BACK", BOTH_STAND_BLOCKING_ON_DUAL_BACK},
	{"BOTH_STAND_BLOCKING_ON_DUAL_RIGHT", BOTH_STAND_BLOCKING_ON_DUAL_RIGHT},
	{"BOTH_STAND_BLOCKING_ON_DUAL_LEFT", BOTH_STAND_BLOCKING_ON_DUAL_LEFT},
	{"BOTH_STAND_BLOCKING_ON_STAFF_FORWARD", BOTH_STAND_BLOCKING_ON_STAFF_FORWARD},
	{"BOTH_STAND_BLOCKING_ON_STAFF_BACK", BOTH_STAND_BLOCKING_ON_STAFF_BACK},
	{"BOTH_STAND_BLOCKING_ON_STAFF_RIGHT", BOTH_STAND_BLOCKING_ON_STAFF_RIGHT},
	{"BOTH_STAND_BLOCKING_ON_STAFF_LEFT", BOTH_STAND_BLOCKING_ON_STAFF_LEFT},
	{"BOTH_RELOAD_DEKA", BOTH_RELOAD_DEKA},
	{"BOTH_A6_SABERPROTECT_GRIEV", BOTH_A6_SABERPROTECT_GRIEV},
	{"BOTH_STABDOWN_WINDU", BOTH_STABDOWN_WINDU},
	{"BOTH_SMASHDOWN_DUAL", BOTH_SMASHDOWN_DUAL},
	{"BOTH_SMASHDOWN_SINGLE", BOTH_SMASHDOWN_SINGLE},
	{"BOTH_SMASHDOWN_STAFF", BOTH_SMASHDOWN_STAFF},
	{"BOTH_A2_SPECIAL_ANI", BOTH_A2_SPECIAL_ANI},
	{"BOTH_WALK1_ANI", BOTH_WALK1_ANI},
	{"BOTH_WALK2_ANI", BOTH_WALK2_ANI},
	{"BOTH_WALK_DUAL_ANI", BOTH_WALK_DUAL_ANI},
	{"BOTH_RUN1_ANI", BOTH_RUN1_ANI},
	{"BOTH_RUN2_ANI", BOTH_RUN2_ANI},
	{"BOTH_RUN_DUAL_ANI", BOTH_RUN_DUAL_ANI},
	{"BOTH_RUN_STAFF_ANI", BOTH_RUN_STAFF_ANI},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_ANI", BOTH_SPRINT_SINGLE_LIGHTSABER_ANI},
	{"BOTH_SPRINT_STAFF_LIGHTSABER_ANI", BOTH_SPRINT_STAFF_LIGHTSABER_ANI},
	{"BOTH_STAND2IDLE1_ANI", BOTH_STAND2IDLE1_ANI},
	{"BOTH_STAND9IDLE1_ANI", BOTH_STAND9IDLE1_ANI},
	{"BOTH_STAND_BLOCKING_ON_ANI", BOTH_STAND_BLOCKING_ON_ANI},
	{"BOTH_STAND_BLOCKING_ON_LEFT_ANI", BOTH_STAND_BLOCKING_ON_LEFT_ANI},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_ANI", BOTH_STAND_BLOCKING_ON_RIGHT_ANI},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_ANI", BOTH_STAND_BLOCKING_ON_FORWARD_ANI},
	{"BOTH_STAND_BLOCKING_ON_BACK_ANI", BOTH_STAND_BLOCKING_ON_BACK_ANI},
	{"BOTH_STAND_BLOCKING_ON_DUAL_ANI", BOTH_STAND_BLOCKING_ON_DUAL_ANI},
	{"BOTH_SABERFAST_STANCE_JKA_ANI", BOTH_SABERFAST_STANCE_JKA_ANI},
	{"BOTH_SABERDESANN_STANCE_JKA_ANI", BOTH_SABERDESANN_STANCE_JKA_ANI},
	{"BOTH_SABERSINGLECROUCH_ANI", BOTH_SABERSINGLECROUCH_ANI},
	{"BOTH_SABERSLOW_STANCE_JKA_ANI", BOTH_SABERSLOW_STANCE_JKA_ANI},
	{"BOTH_FLIP_B_ANI", BOTH_FLIP_B_ANI},
	{"BOTH_FLIP_F_ANI", BOTH_FLIP_F_ANI},
	{"BOTH_FLIP_L_ANI", BOTH_FLIP_L_ANI},
	{"BOTH_FLIP_R_ANI", BOTH_FLIP_R_ANI},
	{"BOTH_FORCEGRIP_RELEASE_ANI", BOTH_FORCEGRIP_RELEASE_ANI},
	{"BOTH_FORCEGRIP1_ANI", BOTH_FORCEGRIP1_ANI},
	{"BOTH_INAIR1_ANI", BOTH_INAIR1_ANI},
	{"BOTH_JUMP1_ANI", BOTH_JUMP1_ANI},
	{"BOTH_LAND1_ANI", BOTH_LAND1_ANI},
	{"BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT_ANI", BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_LEFT_ANI},
	{"BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT_ANI", BOTH_BOLT_BLOCK_TWO_HAND_BOTTOM_RIGHT_ANI},
	{"BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT_ANI", BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_LEFT_ANI},
	{"BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT_ANI", BOTH_BOLT_BLOCK_TWO_HAND_MIDDLE_RIGHT_ANI},
	{"BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT_ANI", BOTH_BOLT_BLOCK_TWO_HAND_TOP_LEFT_ANI},
	{"BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE_ANI", BOTH_BOLT_BLOCK_TWO_HAND_TOP_MIDDLE_ANI},
	{"BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT_ANI", BOTH_BOLT_BLOCK_TWO_HAND_TOP_RIGHT_ANI},
	{"BOTH_ATTACK3_BDROID", BOTH_ATTACK3_BDROID},
	{"BOTH_ATTACK4_BDROID", BOTH_ATTACK4_BDROID},
	{"BOTH_GUARD_IDLE1_BDROID", BOTH_GUARD_IDLE1_BDROID},
	{"BOTH_RIFLEFAIL_BDROID", BOTH_RIFLEFAIL_BDROID},
	{"BOTH_RIFLERECHARGE_BDROID", BOTH_RIFLERECHARGE_BDROID},
	{"BOTH_RIFLERELOAD_BDROID", BOTH_RIFLERELOAD_BDROID},
	{"BOTH_RUN_DUAL_BDROID", BOTH_RUN_DUAL_BDROID},
	{"BOTH_RUN_STAFF_BDROID", BOTH_RUN_STAFF_BDROID},
	{"BOTH_RUN1_BDROID", BOTH_RUN1_BDROID},
	{"BOTH_RUN2_BDROID", BOTH_RUN2_BDROID},
	{"BOTH_SABERSTAFF_STANCE_JKA_BDROID", BOTH_SABERSTAFF_STANCE_JKA_BDROID},
	{"BOTH_SABERSTAFF_WALK_STANCE_BDROID", BOTH_SABERSTAFF_WALK_STANCE_BDROID},
	{"BOTH_SABERSTAFFCROUCH_BDROID", BOTH_SABERSTAFFCROUCH_BDROID},
	{"BOTH_SPRINT_BAZOOKA_BDROID", BOTH_SPRINT_BAZOOKA_BDROID},
	{"BOTH_SPRINT_BDROID", BOTH_SPRINT_BDROID},
	{"BOTH_SPRINT_BLASTER_BDROID", BOTH_SPRINT_BLASTER_BDROID},
	{"BOTH_SPRINT_DOUBLE_PISTOL_BDROID", BOTH_SPRINT_DOUBLE_PISTOL_BDROID},
	{"BOTH_SPRINT_DUAL_LIGHTSABER_BDROID", BOTH_SPRINT_DUAL_LIGHTSABER_BDROID},
	{"BOTH_SPRINT_GRENADE_BDROID", BOTH_SPRINT_GRENADE_BDROID},
	{"BOTH_SPRINT_HEAVY_BDROID", BOTH_SPRINT_HEAVY_BDROID},
	{"BOTH_SPRINT_MINIGUN_BDROID", BOTH_SPRINT_MINIGUN_BDROID},
	{"BOTH_SPRINT_PISTOL_BDROID", BOTH_SPRINT_PISTOL_BDROID},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID", BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID},
	{"BOTH_SPRINT_STAFF_LIGHTSABER_BDROID", BOTH_SPRINT_STAFF_LIGHTSABER_BDROID},
	{"BOTH_STAND1_BDROID", BOTH_STAND1_BDROID},
	{"BOTH_STAND1IDLE1_BDROID", BOTH_STAND1IDLE1_BDROID},
	{"BOTH_STAND3_BDROID", BOTH_STAND3_BDROID},
	{"BOTH_STAND3IDLE1_BDROID", BOTH_STAND3IDLE1_BDROID},
	{"BOTH_WALK_BAZOOKA_BDROID", BOTH_WALK_BAZOOKA_BDROID},
	{"BOTH_WALK_BLASTER_BDROID", BOTH_WALK_BLASTER_BDROID},
	{"BOTH_WALK_DOUBLE_PISTOL_BDROID", BOTH_WALK_DOUBLE_PISTOL_BDROID},
	{"BOTH_WALK_DUAL_BDROID", BOTH_WALK_DUAL_BDROID},
	{"BOTH_WALK_GRENADE_BDROID", BOTH_WALK_GRENADE_BDROID},
	{"BOTH_WALK_HEAVY_BDROID", BOTH_WALK_HEAVY_BDROID},
	{"BOTH_WALK_MINIGUN_BDROID", BOTH_WALK_MINIGUN_BDROID},
	{"BOTH_WALK_PISTOL_BDROID", BOTH_WALK_PISTOL_BDROID},
	{"BOTH_WALK1_BDROID", BOTH_WALK1_BDROID},
	{"BOTH_WALK1_MDA_BDROID", BOTH_WALK1_MDA_BDROID},
	{"BOTH_WALK2_BDROID", BOTH_WALK2_BDROID},
	{"BOTH_WEAPONIDLE3_BDROID", BOTH_WEAPONIDLE3_BDROID},
	{"TORSO_WEAPONIDLE3_BDROID", TORSO_WEAPONIDLE3_BDROID},
	{"TORSO_WEAPONIDLE4_BDROID", TORSO_WEAPONIDLE4_BDROID},
	{"TORSO_WEAPONREADY3_BDROID", TORSO_WEAPONREADY3_BDROID},
	{"TORSO_WEAPONREADY4_BDROID", TORSO_WEAPONREADY4_BDROID},
	{"TORSO_WEAPONREST3_BDROID", TORSO_WEAPONREST3_BDROID},
	{"TORSO_WEAPONREST4_BDROID", TORSO_WEAPONREST4_BDROID},
	{"BOTH_RUN1_BEN", BOTH_RUN1_BEN},
	{"BOTH_RUN2_BEN", BOTH_RUN2_BEN},
	{"BOTH_WALK1_BEN", BOTH_WALK1_BEN},
	{"BOTH_WALK2_BEN", BOTH_WALK2_BEN},
	{"BOTH_STAND_BLOCKING_ON_BEN", BOTH_STAND_BLOCKING_ON_BEN},
	{"BOTH_SHOWOFF_FAST_BEN", BOTH_SHOWOFF_FAST_BEN},
	{"BOTH_SABERFAST_STANCE_JKA_BEN", BOTH_SABERFAST_STANCE_JKA_BEN},
	{"BOTH_SABERTAVION_STANCE_JKA_BEN", BOTH_SABERTAVION_STANCE_JKA_BEN},
	{"BOTH_SABERSLOW_STANCE_JKA_BEN", BOTH_SABERSLOW_STANCE_JKA_BEN},
	{"BOTH_SABERSTAFF_STANCE_BEN", BOTH_SABERSTAFF_STANCE_BEN},
	{"BOTH_SPRINT_BEN", BOTH_SPRINT_BEN},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_BEN", BOTH_SPRINT_SINGLE_LIGHTSABER_BEN},
	{"BOTH_SPRINT_DUAL_LIGHTSABER_BEN", BOTH_SPRINT_DUAL_LIGHTSABER_BEN},
	{"BOTH_STAND_BLOCKING_ON_BACK_BEN", BOTH_STAND_BLOCKING_ON_BACK_BEN},
	{"BOTH_WALK_STAFF_BEN", BOTH_WALK_STAFF_BEN},
	{"BOTH_PISTOLCHARGE_BEN", BOTH_PISTOLCHARGE_BEN},
	{"BOTH_RUN_DUAL_BEN", BOTH_RUN_DUAL_BEN},
	{"BOTH_RUN_STAFF_BEN", BOTH_RUN_STAFF_BEN},
	{"BOTH_STAND2IDLE1_BEN", BOTH_STAND2IDLE1_BEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN", BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_BEN", BOTH_STAND_BLOCKING_ON_DUAL_BEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN", BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN", BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN", BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_BEN", BOTH_STAND_BLOCKING_ON_FORWARD_BEN},
	{"BOTH_STAND_BLOCKING_ON_LEFT_BEN", BOTH_STAND_BLOCKING_ON_LEFT_BEN},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_BEN", BOTH_STAND_BLOCKING_ON_RIGHT_BEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN", BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_BEN", BOTH_STAND_BLOCKING_ON_STAFF_BEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN", BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN", BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN", BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN},
	{"BOTH_FORCEPULL_CAL", BOTH_FORCEPULL_CAL},
	{"BOTH_FORCEPUSH_CAL", BOTH_FORCEPUSH_CAL},
	{"BOTH_MINDTRICK1_CAL", BOTH_MINDTRICK1_CAL},
	{"BOTH_MINDTRICK2_CAL", BOTH_MINDTRICK2_CAL},
	{"BOTH_RUN2_CAL", BOTH_RUN2_CAL},
	{"BOTH_S1_S7_CAL", BOTH_S1_S7_CAL},
	{"BOTH_SABER_IDLE_STANCE_CAL", BOTH_SABER_IDLE_STANCE_CAL},
	{"BOTH_SABERDESANN_STANCE_JKA_CAL", BOTH_SABERDESANN_STANCE_JKA_CAL},
	{"BOTH_SABERDUAL_STANCE_JKA_CAL", BOTH_SABERDUAL_STANCE_JKA_CAL},
	{"BOTH_SABERFAST_STANCE_JKA_CAL", BOTH_SABERFAST_STANCE_JKA_CAL},
	{"BOTH_SABERSTAFF_STANCE_JKA_CAL", BOTH_SABERSTAFF_STANCE_JKA_CAL},
	{"BOTH_SABERSTAFF_WALK_STANCE_CAL", BOTH_SABERSTAFF_WALK_STANCE_CAL},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_CAL", BOTH_SPRINT_SINGLE_LIGHTSABER_CAL},
	{"BOTH_SPRINT_STAFF_LIGHTSABER_CAL", BOTH_SPRINT_STAFF_LIGHTSABER_CAL},
	{"BOTH_STAND_BLOCKING_ON_BACK_CAL", BOTH_STAND_BLOCKING_ON_BACK_CAL},
	{"BOTH_STAND_BLOCKING_ON_CAL", BOTH_STAND_BLOCKING_ON_CAL},
	{"BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL", BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL},
	{"BOTH_STAND_BLOCKING_ON_DUAL_CAL", BOTH_STAND_BLOCKING_ON_DUAL_CAL},
	{"BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL", BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL},
	{"BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL", BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL},
	{"BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL", BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_CAL", BOTH_STAND_BLOCKING_ON_FORWARD_CAL},
	{"BOTH_STAND_BLOCKING_ON_LEFT_CAL", BOTH_STAND_BLOCKING_ON_LEFT_CAL},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_CAL", BOTH_STAND_BLOCKING_ON_RIGHT_CAL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL", BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_CAL", BOTH_STAND_BLOCKING_ON_STAFF_CAL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL", BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL", BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL", BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL},
	{"BOTH_STAND1IDLE1_CAL", BOTH_STAND1IDLE1_CAL},
	{"BOTH_STAND1TO2_CAL", BOTH_STAND1TO2_CAL},
	{"BOTH_STAND2IDLE1_CAL", BOTH_STAND2IDLE1_CAL},
	{"BOTH_STAND2TO1_CAL", BOTH_STAND2TO1_CAL},
	{"BOTH_WALK1_CAL", BOTH_WALK1_CAL},
	{"BOTH_WALK2_CAL", BOTH_WALK2_CAL},
	{"BOTH_ATTACK2_CLO", BOTH_ATTACK2_CLO},
	{"TORSO_WEAPONIDLE2_CLO", TORSO_WEAPONIDLE2_CLO},
	{"TORSO_WEAPONREADY2_CLO", TORSO_WEAPONREADY2_CLO},
	{"TORSO_WEAPONREST2_CLO", TORSO_WEAPONREST2_CLO},
	{"BOTH_FORCEPULL_DF2", BOTH_FORCEPULL_DF2},
	{"BOTH_FORCEPUSH_DF2", BOTH_FORCEPUSH_DF2},
	{"BOTH_SABERDESANN_STANCE_JKA_DF2", BOTH_SABERDESANN_STANCE_JKA_DF2},
	{"BOTH_SABERDUAL_STANCE_JKA_DF2", BOTH_SABERDUAL_STANCE_JKA_DF2},
	{"BOTH_SABERDUALCROUCH_DF2", BOTH_SABERDUALCROUCH_DF2},
	{"BOTH_SABERFAST_STANCE_JKA_DF2", BOTH_SABERFAST_STANCE_JKA_DF2},
	{"BOTH_SABERSINGLECROUCH_DF2", BOTH_SABERSINGLECROUCH_DF2},
	{"BOTH_SABERSLOW_STANCE_JKA_DF2", BOTH_SABERSLOW_STANCE_JKA_DF2},
	{"BOTH_SABERSTAFF_STANCE_JKA_DF2", BOTH_SABERSTAFF_STANCE_JKA_DF2},
	{"BOTH_SABERTAVION_STANCE_JKA_DF2", BOTH_SABERTAVION_STANCE_JKA_DF2},
	{"BOTH_STAND2IDLE1_DF2", BOTH_STAND2IDLE1_DF2},
	{"BOTH_ATTACK_MIDDLE_RIGHT_TO_MIDDLE_LEFT_DOOKU", BOTH_ATTACK_MIDDLE_RIGHT_TO_MIDDLE_LEFT_DOOKU},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_DOOKU", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_DOOKU},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_DOOKU", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_DOOKU},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_DOOKU", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_DOOKU},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_DOOKU", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_DOOKU},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_DOOKU", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_DOOKU},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_DOOKU", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_DOOKU},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_DOOKU", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_DOOKU},
	{"BOTH_ENGAGETAUNT_DOOKU", BOTH_ENGAGETAUNT_DOOKU},
	{"BOTH_FORCEGRIP1_DOOKU", BOTH_FORCEGRIP1_DOOKU},
	{"BOTH_FORCELIGHTNING_DOOKU", BOTH_FORCELIGHTNING_DOOKU},
	{"BOTH_FORCELIGHTNING_HOLD_DOOKU", BOTH_FORCELIGHTNING_HOLD_DOOKU},
	{"BOTH_FORCELIGHTNING_RELEASE_DOOKU", BOTH_FORCELIGHTNING_RELEASE_DOOKU},
	{"BOTH_FORCEPULL_DOOKU", BOTH_FORCEPULL_DOOKU},
	{"BOTH_FORCEPUSH_DOOKU", BOTH_FORCEPUSH_DOOKU},
	{"BOTH_MINDTRICK2_DOOKU", BOTH_MINDTRICK2_DOOKU},
	{"BOTH_RUN2_DOOKU", BOTH_RUN2_DOOKU},
	{"BOTH_SABERDESANN_STANCE_JKA_DOOKU", BOTH_SABERDESANN_STANCE_JKA_DOOKU},
	{"BOTH_SABERFAST_STANCE_JKA_DOOKU", BOTH_SABERFAST_STANCE_JKA_DOOKU},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU", BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU},
	{"BOTH_STAND_BLOCKING_ON_BACK_DOOKU", BOTH_STAND_BLOCKING_ON_BACK_DOOKU},
	{"BOTH_STAND_BLOCKING_ON_DOOKU", BOTH_STAND_BLOCKING_ON_DOOKU},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU", BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU},
	{"BOTH_STAND_BLOCKING_ON_LEFT_DOOKU", BOTH_STAND_BLOCKING_ON_LEFT_DOOKU},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU", BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU},
	{"BOTH_STAND1TO2_DOOKU", BOTH_STAND1TO2_DOOKU},
	{"BOTH_STAND2TO1_DOOKU", BOTH_STAND2TO1_DOOKU},
	{"BOTH_TOP_LEFT_BOTTOM_RIGHT_DOOKU", BOTH_TOP_LEFT_BOTTOM_RIGHT_DOOKU},
	{"BOTH_WALK1_DOOKU", BOTH_WALK1_DOOKU},
	{"BOTH_WALK2_DOOKU", BOTH_WALK2_DOOKU},
	{"BOTH_A7__L__R_GALEN", BOTH_A7__L__R_GALEN},
	{"BOTH_A7__R__L_GALEN", BOTH_A7__R__L_GALEN},
	{"BOTH_A7_BL_TR_GALEN", BOTH_A7_BL_TR_GALEN},
	{"BOTH_A7_BR_TL_GALEN", BOTH_A7_BR_TL_GALEN},
	{"BOTH_A7_SLAP_L_GALEN", BOTH_A7_SLAP_L_GALEN},
	{"BOTH_A7_SLAP_R_GALEN", BOTH_A7_SLAP_R_GALEN},
	{"BOTH_A7_T__B__GALEN", BOTH_A7_T__B__GALEN},
	{"BOTH_A7_TL_BR_GALEN", BOTH_A7_TL_BR_GALEN},
	{"BOTH_A7_TR_BL_GALEN", BOTH_A7_TR_BL_GALEN},
	{"BOTH_ATTACK_COMMAND_GALEN", BOTH_ATTACK_COMMAND_GALEN},
	{"BOTH_BLOCK_L_STAFF_GALEN", BOTH_BLOCK_L_STAFF_GALEN},
	{"BOTH_BLOCK_R_STAFF_GALEN", BOTH_BLOCK_R_STAFF_GALEN},
	{"BOTH_DASH_B_GALEN", BOTH_DASH_B_GALEN},
	{"BOTH_DASH_F_GALEN", BOTH_DASH_F_GALEN},
	{"BOTH_DASH_L_GALEN", BOTH_DASH_L_GALEN},
	{"BOTH_DASH_R_GALEN", BOTH_DASH_R_GALEN},
	{"BOTH_DUAL_PUSH_GALEN", BOTH_DUAL_PUSH_GALEN},
	{"BOTH_FLAMETHROWER_GALEN", BOTH_FLAMETHROWER_GALEN},
	{"BOTH_FLIP_B_GALEN", BOTH_FLIP_B_GALEN},
	{"BOTH_FLIP_F_GALEN", BOTH_FLIP_F_GALEN},
	{"BOTH_FLIP_L_GALEN", BOTH_FLIP_L_GALEN},
	{"BOTH_FLIP_R_GALEN", BOTH_FLIP_R_GALEN},
	{"BOTH_FLYING_KICK_GALEN", BOTH_FLYING_KICK_GALEN},
	{"BOTH_FORCE_2HANDEDLIGHTNING_GALEN", BOTH_FORCE_2HANDEDLIGHTNING_GALEN},
	{"BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN", BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN},
	{"BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN", BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN},
	{"BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN", BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN},
	{"BOTH_FORCE_REPULSE_GALEN", BOTH_FORCE_REPULSE_GALEN},
	{"BOTH_FORCEGRIP_RELEASE_GALEN", BOTH_FORCEGRIP_RELEASE_GALEN},
	{"BOTH_FORCEGRIP1_GALEN", BOTH_FORCEGRIP1_GALEN},
	{"BOTH_FORCELIGHTNING_GALEN", BOTH_FORCELIGHTNING_GALEN},
	{"BOTH_FORCELIGHTNING_HOLD_GALEN", BOTH_FORCELIGHTNING_HOLD_GALEN},
	{"BOTH_FORCELIGHTNING_RELEASE_GALEN", BOTH_FORCELIGHTNING_RELEASE_GALEN},
	{"BOTH_FORCEPULL_GALEN", BOTH_FORCEPULL_GALEN},
	{"BOTH_FORCEPUSH_GALEN", BOTH_FORCEPUSH_GALEN},
	{"BOTH_GRAPPLE_FIRE_GALEN", BOTH_GRAPPLE_FIRE_GALEN},
	{"BOTH_GRAPPLE_PULL_GALEN", BOTH_GRAPPLE_PULL_GALEN},
	{"BOTH_INAIR1_GALEN", BOTH_INAIR1_GALEN},
	{"BOTH_INAIRLEFT1_GALEN", BOTH_INAIRLEFT1_GALEN},
	{"BOTH_INAIRRIGHT1_GALEN", BOTH_INAIRRIGHT1_GALEN},
	{"BOTH_JOG_BAZOOKA_GALEN", BOTH_JOG_BAZOOKA_GALEN},
	{"BOTH_JOG_BLASTER_GALEN", BOTH_JOG_BLASTER_GALEN},
	{"BOTH_JOG_DOUBLE_PISTOL_GALEN", BOTH_JOG_DOUBLE_PISTOL_GALEN},
	{"BOTH_JOG_GRENADE_GALEN", BOTH_JOG_GRENADE_GALEN},
	{"BOTH_JOG_HEAVY_GALEN", BOTH_JOG_HEAVY_GALEN},
	{"BOTH_JOG_MINIGUN_GALEN", BOTH_JOG_MINIGUN_GALEN},
	{"BOTH_JOG_PISTOL_GALEN", BOTH_JOG_PISTOL_GALEN},
	{"BOTH_JUMP1_GALEN", BOTH_JUMP1_GALEN},
	{"BOTH_K1_S1_TL_MD_GALEN", BOTH_K1_S1_TL_MD_GALEN},
	{"BOTH_K1_S1_TR_MD_GALEN", BOTH_K1_S1_TR_MD_GALEN},
	{"BOTH_KICK_F_MD_GALEN", BOTH_KICK_F_MD_GALEN},
	{"BOTH_LAND1_GALEN", BOTH_LAND1_GALEN},
	{"BOTH_LEDGE_BIG_GRAB_GALEN", BOTH_LEDGE_BIG_GRAB_GALEN},
	{"BOTH_LEDGE_GRAB_GALEN", BOTH_LEDGE_GRAB_GALEN},
	{"BOTH_LEDGE_HOLD_GALEN", BOTH_LEDGE_HOLD_GALEN},
	{"BOTH_LEDGE_HOLD_IDLE_GALEN", BOTH_LEDGE_HOLD_IDLE_GALEN},
	{"BOTH_LEDGE_JEDIPULL_GALEN", BOTH_LEDGE_JEDIPULL_GALEN},
	{"BOTH_LEDGE_LEFT_GALEN", BOTH_LEDGE_LEFT_GALEN},
	{"BOTH_LEDGE_MERCPULL_GALEN", BOTH_LEDGE_MERCPULL_GALEN},
	{"BOTH_LEDGE_RIGHT_GALEN", BOTH_LEDGE_RIGHT_GALEN},
	{"BOTH_ORDER_RECIVED_GALEN", BOTH_ORDER_RECIVED_GALEN},
	{"BOTH_P1_S1_B__GALEN", BOTH_P1_S1_B__GALEN},
	{"BOTH_P6_S1_B__GALEN", BOTH_P6_S1_B__GALEN},
	{"BOTH_P7_S1_B__GALEN", BOTH_P7_S1_B__GALEN},
	{"BOTH_P7_S7_BL_MD_GALEN", BOTH_P7_S7_BL_MD_GALEN},
	{"BOTH_P7_S7_BR_MD_GALEN", BOTH_P7_S7_BR_MD_GALEN},
	{"BOTH_P7_S7_T__MD_GALEN", BOTH_P7_S7_T__MD_GALEN},
	{"BOTH_P7_S7_TL_MD_GALEN", BOTH_P7_S7_TL_MD_GALEN},
	{"BOTH_P7_S7_TR_MD_GALEN", BOTH_P7_S7_TR_MD_GALEN},
	{"BOTH_R7__L_S7_GALEN", BOTH_R7__L_S7_GALEN},
	{"BOTH_R7__R_S7_GALEN", BOTH_R7__R_S7_GALEN},
	{"BOTH_R7_B__S7_GALEN", BOTH_R7_B__S7_GALEN},
	{"BOTH_R7_BL_S7_GALEN", BOTH_R7_BL_S7_GALEN},
	{"BOTH_R7_BR_S7_GALEN", BOTH_R7_BR_S7_GALEN},
	{"BOTH_R7_TL_S7_GALEN", BOTH_R7_TL_S7_GALEN},
	{"BOTH_R7_TR_S7_GALEN", BOTH_R7_TR_S7_GALEN},
	{"BOTH_RUN_DUAL_GALEN", BOTH_RUN_DUAL_GALEN},
	{"BOTH_RUN2_GALEN", BOTH_RUN2_GALEN},
	{"BOTH_RUNBACK_DUAL_GALEN", BOTH_RUNBACK_DUAL_GALEN},
	{"BOTH_RUNBACK2_GALEN", BOTH_RUNBACK2_GALEN},
	{"BOTH_S1_S6_GALEN", BOTH_S1_S6_GALEN},
	{"BOTH_S1_S7_GALEN", BOTH_S1_S7_GALEN},
	{"BOTH_S6_S1_GALEN", BOTH_S6_S1_GALEN},
	{"BOTH_S7_S1_GALEN", BOTH_S7_S1_GALEN},
	{"BOTH_S7_S7__L_GALEN", BOTH_S7_S7__L_GALEN},
	{"BOTH_S7_S7__R_GALEN", BOTH_S7_S7__R_GALEN},
	{"BOTH_S7_S7_BL_GALEN", BOTH_S7_S7_BL_GALEN},
	{"BOTH_S7_S7_BR_GALEN", BOTH_S7_S7_BR_GALEN},
	{"BOTH_S7_S7_T__GALEN", BOTH_S7_S7_T__GALEN},
	{"BOTH_S7_S7_TL_GALEN", BOTH_S7_S7_TL_GALEN},
	{"BOTH_S7_S7_TR_GALEN", BOTH_S7_S7_TR_GALEN},
	{"BOTH_SABER_IDLE_STANCE_GALEN", BOTH_SABER_IDLE_STANCE_GALEN},
	{"BOTH_SABERDUAL_STANCE_JKA_GALEN", BOTH_SABERDUAL_STANCE_JKA_GALEN},
	{"BOTH_SABERDUALCROUCH_GALEN", BOTH_SABERDUALCROUCH_GALEN},
	{"BOTH_SABERPULL_GALEN", BOTH_SABERPULL_GALEN},
	{"BOTH_SABERSLOW_STANCE_JKA_GALEN", BOTH_SABERSLOW_STANCE_JKA_GALEN},
	{"BOTH_SABERSTAFF_STANCE_JKA_GALEN", BOTH_SABERSTAFF_STANCE_JKA_GALEN},
	{"BOTH_SABERSTAFF_WALK_STANCE_GALEN", BOTH_SABERSTAFF_WALK_STANCE_GALEN},
	{"BOTH_SPRINT_DUAL_LIGHTSABER_GALEN", BOTH_SPRINT_DUAL_LIGHTSABER_GALEN},
	{"BOTH_SPRINT_GALEN", BOTH_SPRINT_GALEN},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN", BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN},
	{"BOTH_SPRINT_STAFF_LIGHTSABER_GALEN", BOTH_SPRINT_STAFF_LIGHTSABER_GALEN},
	{"BOTH_STAND_BLOCKING_ON_BACK_GALEN", BOTH_STAND_BLOCKING_ON_BACK_GALEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN", BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN", BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_GALEN", BOTH_STAND_BLOCKING_ON_DUAL_GALEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN", BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN},
	{"BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN", BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_GALEN", BOTH_STAND_BLOCKING_ON_FORWARD_GALEN},
	{"BOTH_STAND_BLOCKING_ON_GALEN", BOTH_STAND_BLOCKING_ON_GALEN},
	{"BOTH_STAND_BLOCKING_ON_LEFT_GALEN", BOTH_STAND_BLOCKING_ON_LEFT_GALEN},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_GALEN", BOTH_STAND_BLOCKING_ON_RIGHT_GALEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN", BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN", BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN", BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN},
	{"BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN", BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN},
	{"BOTH_STAND1IDLE1_GALEN", BOTH_STAND1IDLE1_GALEN},
	{"BOTH_STAND1TO2_GALEN", BOTH_STAND1TO2_GALEN},
	{"BOTH_STAND2IDLE1_GALEN", BOTH_STAND2IDLE1_GALEN},
	{"BOTH_STAND2TO1_GALEN", BOTH_STAND2TO1_GALEN},
	{"BOTH_SWEEP_KICK_GALEN", BOTH_SWEEP_KICK_GALEN},
	{"BOTH_WALK_DUAL_GALEN", BOTH_WALK_DUAL_GALEN},
	{"BOTH_WALK1_GALEN", BOTH_WALK1_GALEN},
	{"BOTH_WALK2_GALEN", BOTH_WALK2_GALEN},
	{"BOTH_WALKBACK_DUAL_GALEN", BOTH_WALKBACK_DUAL_GALEN},
	{"BOTH_SABERSLOW_STANCE_JKA_GON", BOTH_SABERSLOW_STANCE_JKA_GON},
	{"BOTH_STAND2IDLE1_GON", BOTH_STAND2IDLE1_GON},
	{"BOTH_JUMPATTACK6_GRIEV", BOTH_JUMPATTACK6_GRIEV},
	{"BOTH_RUN1_GRIEV", BOTH_RUN1_GRIEV},
	{"BOTH_RUN2_GRIEV", BOTH_RUN2_GRIEV},
	{"BOTH_RUNBACK2_GRIEV", BOTH_RUNBACK2_GRIEV},
	{"BOTH_S1_S6_GRIEV", BOTH_S1_S6_GRIEV},
	{"BOTH_S1_S7_GRIEV", BOTH_S1_S7_GRIEV},
	{"BOTH_SABER_IDLE_STANCE_GRIEV", BOTH_SABER_IDLE_STANCE_GRIEV},
	{"BOTH_SABERDUAL_STANCE_JKA_GRIEV", BOTH_SABERDUAL_STANCE_JKA_GRIEV},
	{"BOTH_SABERFAST_STANCE_JKA_GRIEV", BOTH_SABERFAST_STANCE_JKA_GRIEV},
	{"BOTH_SABERSTAFF_WALK_STANCE_GRIEV", BOTH_SABERSTAFF_WALK_STANCE_GRIEV},
	{"BOTH_SPINATTACK6_GRIEV", BOTH_SPINATTACK6_GRIEV},
	{"BOTH_SPRINT_GRIEV", BOTH_SPRINT_GRIEV},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV", BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_BACK_GRIEV", BOTH_STAND_BLOCKING_ON_BACK_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV", BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV", BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_DUAL_GRIEV", BOTH_STAND_BLOCKING_ON_DUAL_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV", BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV", BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV", BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_GRIEV", BOTH_STAND_BLOCKING_ON_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_LEFT_GRIEV", BOTH_STAND_BLOCKING_ON_LEFT_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV", BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV},
	{"BOTH_STAND_BLOCKING_ON_STAFF_GRIEV", BOTH_STAND_BLOCKING_ON_STAFF_GRIEV},
	{"BOTH_STAND_SABER_ON_IDLE_GRIEV", BOTH_STAND_SABER_ON_IDLE_GRIEV},
	{"BOTH_STAND1_TALK3_GRIEV", BOTH_STAND1_TALK3_GRIEV},
	{"BOTH_STAND1IDLE1_GRIEV", BOTH_STAND1IDLE1_GRIEV},
	{"BOTH_STAND1TO2_GRIEV", BOTH_STAND1TO2_GRIEV},
	{"BOTH_WALK1_GRIEV", BOTH_WALK1_GRIEV},
	{"BOTH_WALK2_GRIEV", BOTH_WALK2_GRIEV},
	{"BOTH_WALKBACK1_GRIEV", BOTH_WALKBACK1_GRIEV},
	{"BOTH_WALKBACK2_GRIEV", BOTH_WALKBACK2_GRIEV},
	{"BOTH_2PISTOLCHARGE_JANGO", BOTH_2PISTOLCHARGE_JANGO},
	{"BOTH_2PISTOLFAIL_JANGO", BOTH_2PISTOLFAIL_JANGO},
	{"BOTH_2PISTOLRELOAD_JANGO", BOTH_2PISTOLRELOAD_JANGO},
	{"BOTH_ATTACK_DUAL_JANGO", BOTH_ATTACK_DUAL_JANGO},
	{"BOTH_ATTACK_FP_JANGO", BOTH_ATTACK_FP_JANGO},
	{"BOTH_ATTACK2_JANGO", BOTH_ATTACK2_JANGO},
	{"BOTH_FLAMETHROWER_JANGO", BOTH_FLAMETHROWER_JANGO},
	{"BOTH_GUARD_IDLE1_JANGO", BOTH_GUARD_IDLE1_JANGO},
	{"BOTH_PISTOLCHARGE_JANGO", BOTH_PISTOLCHARGE_JANGO},
	{"BOTH_PISTOLFAIL_JANGO", BOTH_PISTOLFAIL_JANGO},
	{"BOTH_PISTOLRELOAD_JANGO", BOTH_PISTOLRELOAD_JANGO},
	{"BOTH_READY_DUAL_JANGO", BOTH_READY_DUAL_JANGO},
	{"BOTH_SABER_IDLE_STANCE_JANGO", BOTH_SABER_IDLE_STANCE_JANGO},
	{"BOTH_STAND_BLOCKING_ON_BACK_JANGO", BOTH_STAND_BLOCKING_ON_BACK_JANGO},
	{"BOTH_STAND_BLOCKING_ON_DUAL_JANGO", BOTH_STAND_BLOCKING_ON_DUAL_JANGO},
	{"BOTH_STAND_BLOCKING_ON_JANGO", BOTH_STAND_BLOCKING_ON_JANGO},
	{"BOTH_STAND1IDLE1_JANGO", BOTH_STAND1IDLE1_JANGO},
	{"BOTH_STAND3IDLE1_JANGO", BOTH_STAND3IDLE1_JANGO},
	{"BOTH_WALK1_JANGO", BOTH_WALK1_JANGO},
	{"BOTH_WALK2_JANGO", BOTH_WALK2_JANGO},
	{"BOTH_WEAPONREST2P_JANGO", BOTH_WEAPONREST2P_JANGO},
	{"TORSO_WEAPONIDLE2_JANGO", TORSO_WEAPONIDLE2_JANGO},
	{"TORSO_WEAPONIDLE2P_JANGO", TORSO_WEAPONIDLE2P_JANGO},
	{"TORSO_WEAPONREADY2_JANGO", TORSO_WEAPONREADY2_JANGO},
	{"TORSO_WEAPONREST2_JANGO", TORSO_WEAPONREST2_JANGO},
	{"TORSO_WEAPONREST3_JANGO", TORSO_WEAPONREST3_JANGO},
	{"TORSO_WEAPONREST4_JANGO", TORSO_WEAPONREST4_JANGO},
	{"BOTH_SABERDUAL_STANCE_JKA_KOTOR", BOTH_SABERDUAL_STANCE_JKA_KOTOR},
	{"BOTH_SABERDUALCROUCH_KOTOR", BOTH_SABERDUALCROUCH_KOTOR},
	{"BOTH_SABERFAST_STANCE_JKA_KOTOR", BOTH_SABERFAST_STANCE_JKA_KOTOR},
	{"BOTH_SABERSLOW_STANCE_JKA_KOTOR", BOTH_SABERSLOW_STANCE_JKA_KOTOR},
	{"BOTH_SABERSTAFF_STANCE_JKA_KOTOR", BOTH_SABERSTAFF_STANCE_JKA_KOTOR},
	{"BOTH_SABERSTAFFCROUCH_KOTOR", BOTH_SABERSTAFFCROUCH_KOTOR},
	{"BOTH_STAND2IDLE1_KOTOR", BOTH_STAND2IDLE1_KOTOR},
	{"BOTH_SABERFAST_STANCE_JKA_LUKE", BOTH_SABERFAST_STANCE_JKA_LUKE},
	{"BOTH_SABERSLOW_STANCE_JKA_LUKE", BOTH_SABERSLOW_STANCE_JKA_LUKE},
	{"BOTH_STAND2IDLE1_LUKE", BOTH_STAND2IDLE1_LUKE},
	{"BOTH_SABERDESANN_STANCE_JKA_MACE", BOTH_SABERDESANN_STANCE_JKA_MACE},
	{"BOTH_SABERFAST_STANCE_JKA_MACE", BOTH_SABERFAST_STANCE_JKA_MACE},
	{"BOTH_SABERTAVION_STANCE_JKA_MACE", BOTH_SABERTAVION_STANCE_JKA_MACE},
	{"BOTH_STAND2IDLE1_MACE", BOTH_STAND2IDLE1_MACE},
	{"BOTH_FORCEGRIP_RELEASE_MAUL", BOTH_FORCEGRIP_RELEASE_MAUL},
	{"BOTH_FORCEGRIP1_MAUL", BOTH_FORCEGRIP1_MAUL},
	{"BOTH_FORCEPULL_MAUL", BOTH_FORCEPULL_MAUL},
	{"BOTH_FORCEPUSH_MAUL", BOTH_FORCEPUSH_MAUL},
	{"BOTH_INAIR1_MAUL", BOTH_INAIR1_MAUL},
	{"BOTH_JUMP1_MAUL", BOTH_JUMP1_MAUL},
	{"BOTH_LAND1_MAUL", BOTH_LAND1_MAUL},
	{"BOTH_RUN_STAFF_MAUL", BOTH_RUN_STAFF_MAUL},
	{"BOTH_RUN1_MAUL", BOTH_RUN1_MAUL},
	{"BOTH_RUNBACK_STAFF_MAUL", BOTH_RUNBACK_STAFF_MAUL},
	{"BOTH_S1_S6_MAUL", BOTH_S1_S6_MAUL},
	{"BOTH_S1_S7_MAUL", BOTH_S1_S7_MAUL},
	{"BOTH_S6_S1_MAUL", BOTH_S6_S1_MAUL},
	{"BOTH_S7_S1_MAUL", BOTH_S7_S1_MAUL},
	{"BOTH_SABER_IDLE_STANCE_MAUL", BOTH_SABER_IDLE_STANCE_MAUL},
	{"BOTH_SABERDUAL_STANCE_JKA_MAUL", BOTH_SABERDUAL_STANCE_JKA_MAUL},
	{"BOTH_SABERFAST_STANCE_JKA_MAUL", BOTH_SABERFAST_STANCE_JKA_MAUL},
	{"BOTH_SABERPULL_MAUL", BOTH_SABERPULL_MAUL},
	{"BOTH_SABERSLOW_STANCE_JKA_MAUL", BOTH_SABERSLOW_STANCE_JKA_MAUL},
	{"BOTH_SABERSTAFF_STANCE_JKA_MAUL", BOTH_SABERSTAFF_STANCE_JKA_MAUL},
	{"BOTH_SABERSTAFF_WALK_STANCE_MAUL", BOTH_SABERSTAFF_WALK_STANCE_MAUL},
	{"BOTH_SABERTAVION_STANCE_JKA_MAUL", BOTH_SABERTAVION_STANCE_JKA_MAUL},
	{"BOTH_SPRINT_DUAL_LIGHTSABER_MAUL", BOTH_SPRINT_DUAL_LIGHTSABER_MAUL},
	{"BOTH_SPRINT_MAUL", BOTH_SPRINT_MAUL},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL", BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL},
	{"BOTH_SPRINT_STAFF_LIGHTSABER_MAUL", BOTH_SPRINT_STAFF_LIGHTSABER_MAUL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL", BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL", BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL", BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_MAUL", BOTH_STAND_BLOCKING_ON_STAFF_MAUL},
	{"BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL", BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL},
	{"BOTH_STAND1IDLE1_MAUL", BOTH_STAND1IDLE1_MAUL},
	{"BOTH_STAND1TO2_MAUL", BOTH_STAND1TO2_MAUL},
	{"BOTH_STAND2TO1_MAUL", BOTH_STAND2TO1_MAUL},
	{"BOTH_WALK_DUAL_MAUL", BOTH_WALK_DUAL_MAUL},
	{"BOTH_WALK_STAFF_MAUL", BOTH_WALK_STAFF_MAUL},
	{"BOTH_WALK1_MAUL", BOTH_WALK1_MAUL},
	{"BOTH_WALK2_MAUL", BOTH_WALK2_MAUL},
	{"BOTH_WALKBACK_DUAL_MAUL", BOTH_WALKBACK_DUAL_MAUL},
	{"BOTH_WALKBACK_STAFF_MAUL", BOTH_WALKBACK_STAFF_MAUL},
	{"BOTH_SABERDUAL_STANCE_JKA_MD", BOTH_SABERDUAL_STANCE_JKA_MD},
	{"BOTH_SABERSTAFF_STANCE_JKA_MD", BOTH_SABERSTAFF_STANCE_JKA_MD},
	{"BOTH_STAND_SABER_ON_IDLE_MD", BOTH_STAND_SABER_ON_IDLE_MD},
	{"BOTH_STAND2IDLE1_MD", BOTH_STAND2IDLE1_MD},
	{"BOTH_STAND9IDLE1_MD", BOTH_STAND9IDLE1_MD},
	{"BOTH_SABERFAST_STANCE_JKA_OBI", BOTH_SABERFAST_STANCE_JKA_OBI},
	{"BOTH_SABERSINGLECROUCH_OBI", BOTH_SABERSINGLECROUCH_OBI},
	{"BOTH_SABERSLOW_STANCE_JKA_OBI", BOTH_SABERSLOW_STANCE_JKA_OBI},
	{"BOTH_STAND2IDLE1_OBI", BOTH_STAND2IDLE1_OBI},
	{"BOTH_FORCEPULL_OBI3", BOTH_FORCEPULL_OBI3},
	{"BOTH_FORCEPUSH_OBI3", BOTH_FORCEPUSH_OBI3},
	{"BOTH_MINDTRICK1_OBI3", BOTH_MINDTRICK1_OBI3},
	{"BOTH_MINDTRICK2_OBI3", BOTH_MINDTRICK2_OBI3},
	{"BOTH_RUN1_OBI3", BOTH_RUN1_OBI3},
	{"BOTH_RUN2_OBI3", BOTH_RUN2_OBI3},
	{"BOTH_SABERFAST_STANCE_JKA_OBI3", BOTH_SABERFAST_STANCE_JKA_OBI3},
	{"BOTH_SABERSINGLECROUCH_OBI3", BOTH_SABERSINGLECROUCH_OBI3},
	{"BOTH_SABERSLOW_STANCE_JKA_OBI3", BOTH_SABERSLOW_STANCE_JKA_OBI3},
	{"BOTH_SABERTAVION_STANCE_JKA_OBI3", BOTH_SABERTAVION_STANCE_JKA_OBI3},
	{"BOTH_SHOWOFF_FAST_OBI3", BOTH_SHOWOFF_FAST_OBI3},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3", BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3},
	{"BOTH_STAND2IDLE1_OBI3", BOTH_STAND2IDLE1_OBI3},
	{"BOTH_WALK1_OBI3", BOTH_WALK1_OBI3},
	{"BOTH_WALK2_OBI3", BOTH_WALK2_OBI3},
	{"BOTH_CEILING_DROP_PAL", BOTH_CEILING_DROP_PAL},
	{"BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL", BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL},
	{"BOTH_FORCE_2HANDEDLIGHTNING_PAL", BOTH_FORCE_2HANDEDLIGHTNING_PAL},
	{"BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL", BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL},
	{"BOTH_FORCE_2HANDEDLIGHTNING_START_PAL", BOTH_FORCE_2HANDEDLIGHTNING_START_PAL},
	{"BOTH_FORCEGRIP1_PAL", BOTH_FORCEGRIP1_PAL},
	{"BOTH_FORCEJUMP1_PAL", BOTH_FORCEJUMP1_PAL},
	{"BOTH_FORCELAND1_PAL", BOTH_FORCELAND1_PAL},
	{"BOTH_FORCELEAP2_T__B__PAL", BOTH_FORCELEAP2_T__B__PAL},
	{"BOTH_FORCELIGHTNING_PAL", BOTH_FORCELIGHTNING_PAL},
	{"BOTH_FORCEPULL_PAL", BOTH_FORCEPULL_PAL},
	{"BOTH_FORCEPUSH_PAL", BOTH_FORCEPUSH_PAL},
	{"BOTH_MINDTRICK2_PAL", BOTH_MINDTRICK2_PAL},
	{"BOTH_RUN1_PAL", BOTH_RUN1_PAL},
	{"BOTH_S1_S6_PAL", BOTH_S1_S6_PAL},
	{"BOTH_S6_S1_PAL", BOTH_S6_S1_PAL},
	{"BOTH_SABER_IDLE_STANCE_PAL", BOTH_SABER_IDLE_STANCE_PAL},
	{"BOTH_SABERDUAL_STANCE_JKA_PAL", BOTH_SABERDUAL_STANCE_JKA_PAL},
	{"BOTH_SABERFAST_STANCE_JKA_PAL", BOTH_SABERFAST_STANCE_JKA_PAL},
	{"BOTH_SABERSLOW_STANCE_JKA_PAL", BOTH_SABERSLOW_STANCE_JKA_PAL},
	{"BOTH_SPRINT_DUAL_LIGHTSABER_PAL", BOTH_SPRINT_DUAL_LIGHTSABER_PAL},
	{"BOTH_SPRINT_PAL", BOTH_SPRINT_PAL},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_PAL", BOTH_SPRINT_SINGLE_LIGHTSABER_PAL},
	{"BOTH_SPRINT_STAFF_LIGHTSABER_PAL", BOTH_SPRINT_STAFF_LIGHTSABER_PAL},
	{"BOTH_STAND1IDLE1_PAL", BOTH_STAND1IDLE1_PAL},
	{"BOTH_STAND1TO2_PAL", BOTH_STAND1TO2_PAL},
	{"BOTH_STAND2IDLE1_PAL", BOTH_STAND2IDLE1_PAL},
	{"BOTH_STAND2TO1_PAL", BOTH_STAND2TO1_PAL},
	{"BOTH_WALK_STAFF_PAL", BOTH_WALK_STAFF_PAL},
	{"BOTH_WALK1_MDA_PAL", BOTH_WALK1_MDA_PAL},
	{"BOTH_WALK1_PAL", BOTH_WALK1_PAL},
	{"BOTH_WALK2_PAL", BOTH_WALK2_PAL},
	{"BOTH_ATTACK2_REB", BOTH_ATTACK2_REB},
	{"TORSO_WEAPONIDLE2_REB", TORSO_WEAPONIDLE2_REB},
	{"TORSO_WEAPONREADY2_REB", TORSO_WEAPONREADY2_REB},
	{"TORSO_WEAPONREST2_REB", TORSO_WEAPONREST2_REB},
	{"BOTH_FORCEGRIP1_REN", BOTH_FORCEGRIP1_REN},
	{"BOTH_FORCEPULL_REN", BOTH_FORCEPULL_REN},
	{"BOTH_FORCEPUSH_REN", BOTH_FORCEPUSH_REN},
	{"BOTH_RUN2_REN", BOTH_RUN2_REN},
	{"BOTH_SABERFAST_STANCE_JKA_REN", BOTH_SABERFAST_STANCE_JKA_REN},
	{"BOTH_SABERSINGLECROUCH_REN", BOTH_SABERSINGLECROUCH_REN},
	{"BOTH_SABERSLOW_STANCE_JKA_REN", BOTH_SABERSLOW_STANCE_JKA_REN},
	{"BOTH_SABERTAVION_STANCE_JKA_REN", BOTH_SABERTAVION_STANCE_JKA_REN},
	{"BOTH_SHOWOFF_FAST_REN", BOTH_SHOWOFF_FAST_REN},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_REN", BOTH_SPRINT_SINGLE_LIGHTSABER_REN},
	{"BOTH_STAND1TO2_REN", BOTH_STAND1TO2_REN},
	{"BOTH_STAND2IDLE1_REN", BOTH_STAND2IDLE1_REN},
	{"BOTH_STAND2TO1_REN", BOTH_STAND2TO1_REN},
	{"BOTH_WALK1_REN", BOTH_WALK1_REN},
	{"BOTH_WALK2_REN", BOTH_WALK2_REN},
	{"BOTH_RUN_DUAL_REY", BOTH_RUN_DUAL_REY},
	{"BOTH_RUN_STAFF_REY", BOTH_RUN_STAFF_REY},
	{"BOTH_RUN1_REY", BOTH_RUN1_REY},
	{"BOTH_RUN2_REY", BOTH_RUN2_REY},
	{"BOTH_SABERFAST_STANCE_JKA_REY", BOTH_SABERFAST_STANCE_JKA_REY},
	{"BOTH_SABERSINGLECROUCH_REY", BOTH_SABERSINGLECROUCH_REY},
	{"BOTH_SABERSLOW_STANCE_JKA_REY", BOTH_SABERSLOW_STANCE_JKA_REY},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_REY", BOTH_SPRINT_SINGLE_LIGHTSABER_REY},
	{"BOTH_STAND_BLOCKING_ON_BACK_REY", BOTH_STAND_BLOCKING_ON_BACK_REY},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_REY", BOTH_STAND_BLOCKING_ON_FORWARD_REY},
	{"BOTH_STAND_BLOCKING_ON_LEFT_REY", BOTH_STAND_BLOCKING_ON_LEFT_REY},
	{"BOTH_STAND_BLOCKING_ON_REY", BOTH_STAND_BLOCKING_ON_REY},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_REY", BOTH_STAND_BLOCKING_ON_RIGHT_REY},
	{"BOTH_STAND2IDLE1_REY", BOTH_STAND2IDLE1_REY},
	{"BOTH_WALK1_REY", BOTH_WALK1_REY},
	{"BOTH_WALK2_REY", BOTH_WALK2_REY},
	{"BOTH_RUN1_VADER", BOTH_RUN1_VADER},
	{"BOTH_WALK1_VADER", BOTH_WALK1_VADER},
	{"BOTH_WALK2_VADER", BOTH_WALK2_VADER},
	{"BOTH_SPRINT_VADER", BOTH_SPRINT_VADER},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_VADER", BOTH_SPRINT_SINGLE_LIGHTSABER_VADER},
	{"BOTH_SABER_IDLE_STANCE_VADER", BOTH_SABER_IDLE_STANCE_VADER},
	{"BOTH_SABERFAST_STANCE_JKA_VADER", BOTH_SABERFAST_STANCE_JKA_VADER},
	{"BOTH_SABERSLOW_STANCE_JKA_VADER", BOTH_SABERSLOW_STANCE_JKA_VADER},
	{"BOTH_SABERTAVION_STANCE_JKA_VADER", BOTH_SABERTAVION_STANCE_JKA_VADER},
	{"BOTH_STAND_BLOCKING_ON_VADER", BOTH_STAND_BLOCKING_ON_VADER},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_VADER", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_VADER},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_VADER", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_VADER},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_VADER", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_VADER},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_VADER", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_VADER},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_VADER", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_VADER},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_VADER", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_VADER},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_VADER", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_VADER},
	{"BOTH_CEILING_DROP_VADER", BOTH_CEILING_DROP_VADER},
	{"BOTH_FORCEGRIP1_VADER", BOTH_FORCEGRIP1_VADER},
	{"BOTH_FORCEGRIP3THROW_VADER", BOTH_FORCEGRIP3THROW_VADER},
	{"BOTH_FORCEJUMP1_VADER", BOTH_FORCEJUMP1_VADER},
	{"BOTH_FORCELAND1_VADER", BOTH_FORCELAND1_VADER},
	{"BOTH_FORCEPULL_VADER", BOTH_FORCEPULL_VADER},
	{"BOTH_FORCEPUSH_VADER", BOTH_FORCEPUSH_VADER},
	{"BOTH_INAIR1_VADER", BOTH_INAIR1_VADER},
	{"BOTH_JUMP1_VADER", BOTH_JUMP1_VADER},
	{"BOTH_LAND1_VADER", BOTH_LAND1_VADER},
	{"BOTH_RUNBACK1_VADER", BOTH_RUNBACK1_VADER},
	{"BOTH_RUNBACK2_VADER", BOTH_RUNBACK2_VADER},
	{"BOTH_SABERPULL_VADER", BOTH_SABERPULL_VADER},
	{"BOTH_SABERSINGLECROUCH_VADER", BOTH_SABERSINGLECROUCH_VADER},
	{"BOTH_STAND_BLOCKING_ON_BACK_VADER", BOTH_STAND_BLOCKING_ON_BACK_VADER},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_VADER", BOTH_STAND_BLOCKING_ON_FORWARD_VADER},
	{"BOTH_STAND_BLOCKING_ON_LEFT_VADER", BOTH_STAND_BLOCKING_ON_LEFT_VADER},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_VADER", BOTH_STAND_BLOCKING_ON_RIGHT_VADER},
	{"BOTH_STAND1IDLE1_VADER", BOTH_STAND1IDLE1_VADER},
	{"BOTH_STAND1TO2_VADER", BOTH_STAND1TO2_VADER},
	{"BOTH_STAND2IDLE1_VADER", BOTH_STAND2IDLE1_VADER},
	{"BOTH_STAND2TO1_VADER", BOTH_STAND2TO1_VADER},
	{"BOTH_WALKBACK1_VADER", BOTH_WALKBACK1_VADER},
	{"BOTH_A1_SPECIAL_YODA", BOTH_A1_SPECIAL_YODA},
	{"BOTH_A5__L__R_YODA", BOTH_A5__L__R_YODA},
	{"BOTH_A5__R__L_YODA", BOTH_A5__R__L_YODA},
	{"BOTH_A5_BL_TR_YODA", BOTH_A5_BL_TR_YODA},
	{"BOTH_A5_BR_TL_YODA", BOTH_A5_BR_TL_YODA},
	{"BOTH_A5_T__B__YODA", BOTH_A5_T__B__YODA},
	{"BOTH_A5_TL_BR_YODA", BOTH_A5_TL_BR_YODA},
	{"BOTH_A5_TR_BL_YODA", BOTH_A5_TR_BL_YODA},
	{"BOTH_T5__L__R_YODA", BOTH_T5__L__R_YODA},
	{"BOTH_T5__R__L_YODA", BOTH_T5__R__L_YODA},
	{"BOTH_T5_BL__R_YODA", BOTH_T5_BL__R_YODA},
	{"BOTH_T5_BL_TR_YODA", BOTH_T5_BL_TR_YODA},
	{"BOTH_T5_BR_TL_YODA", BOTH_T5_BR_TL_YODA},
	{"BOTH_T5_TL_BR_YODA", BOTH_T5_TL_BR_YODA},
	{"BOTH_CIN_103_YODA", BOTH_CIN_103_YODA},
	{"BOTH_FORCEPULL_YODA", BOTH_FORCEPULL_YODA},
	{"BOTH_FORCEPUSH_YODA", BOTH_FORCEPUSH_YODA},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_YODA", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_LEFT_YODA},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_YODA", BOTH_BOLT_BLOCK_SINGLE_HAND_BOTTOM_RIGHT_YODA},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_YODA", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_LEFT_YODA},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_YODA", BOTH_BOLT_BLOCK_SINGLE_HAND_MIDDLE_RIGHT_YODA},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_YODA", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_LEFT_YODA},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_YODA", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_MIDDLE_YODA},
	{"BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_YODA", BOTH_BOLT_BLOCK_SINGLE_HAND_TOP_RIGHT_YODA},
	{"BOTH_INAIR1_YODA", BOTH_INAIR1_YODA},
	{"BOTH_JUMP1_YODA", BOTH_JUMP1_YODA},
	{"BOTH_LAND1_YODA", BOTH_LAND1_YODA},
	{"BOTH_MINDTRICK1_YODA", BOTH_MINDTRICK1_YODA},
	{"BOTH_MINDTRICK2_YODA", BOTH_MINDTRICK2_YODA},
	{"BOTH_RUN1_YODA", BOTH_RUN1_YODA},
	{"BOTH_RUN2_YODA", BOTH_RUN2_YODA},
	{"BOTH_RUNBACK2_YODA", BOTH_RUNBACK2_YODA},
	{"BOTH_SABER_IDLE_STANCE_YODA", BOTH_SABER_IDLE_STANCE_YODA},
	{"BOTH_SABERPULL_YODA", BOTH_SABERPULL_YODA},
	{"BOTH_SABERTAVION_STANCE_JKA_YODA", BOTH_SABERTAVION_STANCE_JKA_YODA},
	{"BOTH_STAND_BLOCKING_ON_YODA", BOTH_STAND_BLOCKING_ON_YODA},
	{"BOTH_SPRINT_SINGLE_LIGHTSABER_YODA", BOTH_SPRINT_SINGLE_LIGHTSABER_YODA},
	{"BOTH_SPRINT_YODA", BOTH_SPRINT_YODA},
	{"BOTH_STAND_BLOCKING_ON_BACK_YODA", BOTH_STAND_BLOCKING_ON_BACK_YODA},
	{"BOTH_STAND_BLOCKING_ON_FORWARD_YODA", BOTH_STAND_BLOCKING_ON_FORWARD_YODA},
	{"BOTH_STAND_BLOCKING_ON_RIGHT_YODA", BOTH_STAND_BLOCKING_ON_RIGHT_YODA},
	{"BOTH_STAND_BLOCKING_ON_LEFT_YODA", BOTH_STAND_BLOCKING_ON_LEFT_YODA},
	{"BOTH_STAND1IDLE1_YODA", BOTH_STAND1IDLE1_YODA},
	{"BOTH_STAND1TO2_YODA", BOTH_STAND1TO2_YODA},
	{"BOTH_STAND2TO1_YODA", BOTH_STAND2TO1_YODA},
	{"BOTH_WALK1_YODA", BOTH_WALK1_YODA},
	{"BOTH_WALK2_YODA", BOTH_WALK2_YODA},
	{"BOTH_WALKBACK2_YODA", BOTH_WALKBACK2_YODA},
	{"BOTH_STANDYODAIDLE_STICK_YODA", BOTH_STANDYODAIDLE_STICK_YODA},
	{"BOTH_WALK1_STICK_YODA", BOTH_WALK1_STICK_YODA},
	{"BOTH_FORCEJUMPDASH_START", BOTH_FORCEJUMPDASH_START},
	{"BOTH_FORCEJUMPDASH_ATTACK", BOTH_FORCEJUMPDASH_ATTACK},
	{"BOTH_FORCEJUMPDASH_LAND", BOTH_FORCEJUMPDASH_LAND},
	{"MAX_ANIMATIONS", MAX_ANIMATIONS},
	{"MAX_TOTALANIMATIONS", MAX_TOTALANIMATIONS},
};
// --- #define SABER_ANIM_GROUP_SIZE: anims.h:5700
#define SABER_ANIM_GROUP_SIZE (BOTH_A2_T__B_ - BOTH_A1_T__B_)
// --- enum mit LS_NONE: wp_saber.h:339-593
using saberMoveName_t = enum saberMoveName_t
{
	// Invalid, or saber not armed
	LS_INVALID = -1,
	LS_NONE = 0,

	// General movements with saber
	LS_READY,
	LS_DRAW,
	LS_DRAW_YODA,
	LS_DRAW_VADER,
	LS_DRAW_GALEN,
	LS_DRAW_MAUL,
	LS_DRAW_DOOKU,
	LS_DRAW_PAL,
	LS_DRAW_GRIEV,
	LS_DRAW_CAL,
	LS_DRAW_REN,
	LS_PUTAWAY,
	LS_PUTAWAY_VADER,
	LS_PUTAWAY_GALEN,
	LS_PUTAWAY_MAUL,
	LS_PUTAWAY_DOOKU,
	LS_PUTAWAY_PAL,
	LS_PUTAWAY_GRIEV,
	LS_PUTAWAY_CAL,
	LS_PUTAWAY_REN,
	LS_PUTAWAY_YODA, // keep last of the draw/putaway moves: code uses "> LS_PUTAWAY_YODA" for "past them"

	// Attacks
	LS_A_TL2BR,
	//4
	LS_A_L2R,
	LS_A_BL2TR,
	LS_A_BR2TL,
	LS_A_R2L,
	LS_A_TR2BL,
	LS_A_T2B,
	LS_A_BACKSTAB,
	LS_A_BACK,
	LS_A_BACK_CR,
	LS_ROLL_STAB,
	LS_A_LUNGE,
	LS_A_JUMP_T__B_,
	LS_A_FLIP_STAB,
	LS_A_FLIP_SLASH,
	LS_JUMPATTACK_DUAL,
	LS_JUMPATTACK_ARIAL_LEFT,
	LS_JUMPATTACK_ARIAL_RIGHT,
	LS_JUMPATTACK_CART_LEFT,
	LS_JUMPATTACK_CART_RIGHT,
	LS_JUMPATTACK_STAFF_LEFT,
	LS_JUMPATTACK_STAFF_RIGHT,
	LS_BUTTERFLY_LEFT,
	LS_BUTTERFLY_RIGHT,
	LS_A_BACKFLIP_ATK,
	LS_SPINATTACK_DUAL,
	LS_SPINATTACK,
	LS_LEAP_ATTACK,
	LS_SWOOP_ATTACK_RIGHT,
	LS_SWOOP_ATTACK_LEFT,
	LS_TAUNTAUN_ATTACK_RIGHT,
	LS_TAUNTAUN_ATTACK_LEFT,
	LS_KICK_F,
	LS_KICK_F_MD,
	LS_KICK_B,
	LS_KICK_SWEEP,
	LS_KICK_R,
	LS_SMACK_R,
	LS_KICK_L,
	LS_SMACK_L,
	LS_KICK_S,
	LS_KICK_BF,
	LS_KICK_RL,
	LS_KICK_F_AIR,
	LS_FLYING_KICK,
	LS_KICK_B_AIR,
	LS_KICK_R_AIR,
	LS_KICK_L_AIR,
	LS_STABDOWN,
	LS_STABDOWN_STAFF,
	LS_STABDOWN_DUAL,
	LS_DUAL_SPIN_PROTECT,
	LS_STAFF_SOULCAL,

	LS_A1_SPECIAL,
	LS_A2_SPECIAL,
	LS_A3_SPECIAL,

	//  NEW KATA ANIMS FOR ANIMATION SYSTEM
	///////////////////////////////////////
	LS_A1_SPECIAL_YODA,
	LS_A2_SPECIAL_ANAKIN,
	LS_DUAL_SPIN_PROTECT_GRIEVOUS,
	LS_STABDOWN_WINDU,
	///////////////////////////////////////////
	LS_SMASHDOWN_DUAL,
	LS_SMASHDOWN_SINGLE,
	LS_SMASHDOWN_STAFF,
	//////////////////////////////////////////

	LS_UPSIDE_DOWN_ATTACK,
	LS_PULL_ATTACK_STAB,
	LS_GRAPPLE_FIRE,
	LS_PULL_ATTACK_SWING,
	LS_SPINATTACK_ALORA,
	LS_DUAL_FB,
	LS_DUAL_LR,
	LS_HILT_BASH,
	LS_SLAP_R,
	LS_SLAP_L,

	//starts
	LS_S_TL2BR,
	//26
	LS_S_L2R,
	LS_S_BL2TR,
	//# Start of attack chaining to SLASH LR2UL
	LS_S_BR2TL,
	//# Start of attack chaining to SLASH LR2UL
	LS_S_R2L,
	LS_S_TR2BL,
	LS_S_T2B,

	//returns
	LS_R_TL2BR,
	//33
	LS_R_L2R,
	LS_R_BL2TR,
	LS_R_BR2TL,
	LS_R_R2L,
	LS_R_TR2BL,
	LS_R_T2B,

	//transitions
	LS_T1_BR__R,
	//40
	LS_T1_BR_TR,
	LS_T1_BR_T_,
	LS_T1_BR_TL,
	LS_T1_BR__L,
	LS_T1_BR_BL,
	LS_T1__R_BR,
	//46
	LS_T1__R_TR,
	LS_T1__R_T_,
	LS_T1__R_TL,
	LS_T1__R__L,
	LS_T1__R_BL,
	LS_T1_TR_BR,
	//52
	LS_T1_TR__R,
	LS_T1_TR_T_,
	LS_T1_TR_TL,
	LS_T1_TR__L,
	LS_T1_TR_BL,
	LS_T1_T__BR,
	//58
	LS_T1_T___R,
	LS_T1_T__TR,
	LS_T1_T__TL,
	LS_T1_T___L,
	LS_T1_T__BL,
	LS_T1_TL_BR,
	//64
	LS_T1_TL__R,
	LS_T1_TL_TR,
	LS_T1_TL_T_,
	LS_T1_TL__L,
	LS_T1_TL_BL,
	LS_T1__L_BR,
	//70
	LS_T1__L__R,
	LS_T1__L_TR,
	LS_T1__L_T_,
	LS_T1__L_TL,
	LS_T1__L_BL,
	LS_T1_BL_BR,
	//76
	LS_T1_BL__R,
	LS_T1_BL_TR,
	LS_T1_BL_T_,
	LS_T1_BL_TL,
	LS_T1_BL__L,

	//Bounces
	LS_B1_BR,
	LS_B1__R,
	LS_B1_TR,
	LS_B1_T_,
	LS_B1_TL,
	LS_B1__L,
	LS_B1_BL,

	//Deflected attacks
	LS_D1_BR,
	LS_D1__R,
	LS_D1_TR,
	LS_D1_T_,
	LS_D1_TL,
	LS_D1__L,
	LS_D1_BL,
	LS_D1_B_,

	//Reflected attacks
	LS_V1_BR,
	LS_V1__R,
	LS_V1_TR,
	LS_V1_T_,
	LS_V1_TL,
	LS_V1__L,
	LS_V1_BL,
	LS_V1_B_,

	// Broken parries
	LS_H1_T_,
	//
	LS_H1_TR,
	LS_H1_TL,
	LS_H1_BR,
	LS_H1_B_,
	LS_H1_BL,

	// Knockaways
	LS_K1_T_,
	//
	LS_K1_TR,
	LS_K1_TR_MD,
	LS_K1_TR_PB,
	LS_K1_TL,
	LS_K1_TL_MD,
	LS_K1_TL_PB,
	LS_K1_BR,
	LS_K1_BL,

	// Parries
	LS_PARRY_UP,
	LS_PARRY_UR,
	LS_PARRY_UL,
	LS_PARRY_LR,
	LS_PARRY_LL,
	LS_PARRY_B,

	// Projectile Reflections
	LS_REFLECT_UP,
	LS_REFLECT_UR,
	LS_REFLECT_UL,
	LS_REFLECT_LR,
	LS_REFLECT_LL,
	LS_REFLECT_B,

	LS_JUMPDASH_ATTACK, // the force jump dash's attack (BOTH_FORCEJUMPDASH_ATTACK)

	LS_MOVE_MAX //
};
// --- Namen der Aufzaehlung mit LS_NONE: wp_saber.h:339-593
static const struct { const char* name; int wert; } kZugNamen[] = {
	{"LS_INVALID", LS_INVALID},
	{"LS_NONE", LS_NONE},
	{"LS_READY", LS_READY},
	{"LS_DRAW", LS_DRAW},
	{"LS_DRAW_YODA", LS_DRAW_YODA},
	{"LS_DRAW_VADER", LS_DRAW_VADER},
	{"LS_DRAW_GALEN", LS_DRAW_GALEN},
	{"LS_DRAW_MAUL", LS_DRAW_MAUL},
	{"LS_DRAW_DOOKU", LS_DRAW_DOOKU},
	{"LS_DRAW_PAL", LS_DRAW_PAL},
	{"LS_DRAW_GRIEV", LS_DRAW_GRIEV},
	{"LS_DRAW_CAL", LS_DRAW_CAL},
	{"LS_DRAW_REN", LS_DRAW_REN},
	{"LS_PUTAWAY", LS_PUTAWAY},
	{"LS_PUTAWAY_VADER", LS_PUTAWAY_VADER},
	{"LS_PUTAWAY_GALEN", LS_PUTAWAY_GALEN},
	{"LS_PUTAWAY_MAUL", LS_PUTAWAY_MAUL},
	{"LS_PUTAWAY_DOOKU", LS_PUTAWAY_DOOKU},
	{"LS_PUTAWAY_PAL", LS_PUTAWAY_PAL},
	{"LS_PUTAWAY_GRIEV", LS_PUTAWAY_GRIEV},
	{"LS_PUTAWAY_CAL", LS_PUTAWAY_CAL},
	{"LS_PUTAWAY_REN", LS_PUTAWAY_REN},
	{"LS_PUTAWAY_YODA", LS_PUTAWAY_YODA},
	{"LS_A_TL2BR", LS_A_TL2BR},
	{"LS_A_L2R", LS_A_L2R},
	{"LS_A_BL2TR", LS_A_BL2TR},
	{"LS_A_BR2TL", LS_A_BR2TL},
	{"LS_A_R2L", LS_A_R2L},
	{"LS_A_TR2BL", LS_A_TR2BL},
	{"LS_A_T2B", LS_A_T2B},
	{"LS_A_BACKSTAB", LS_A_BACKSTAB},
	{"LS_A_BACK", LS_A_BACK},
	{"LS_A_BACK_CR", LS_A_BACK_CR},
	{"LS_ROLL_STAB", LS_ROLL_STAB},
	{"LS_A_LUNGE", LS_A_LUNGE},
	{"LS_A_JUMP_T__B_", LS_A_JUMP_T__B_},
	{"LS_A_FLIP_STAB", LS_A_FLIP_STAB},
	{"LS_A_FLIP_SLASH", LS_A_FLIP_SLASH},
	{"LS_JUMPATTACK_DUAL", LS_JUMPATTACK_DUAL},
	{"LS_JUMPATTACK_ARIAL_LEFT", LS_JUMPATTACK_ARIAL_LEFT},
	{"LS_JUMPATTACK_ARIAL_RIGHT", LS_JUMPATTACK_ARIAL_RIGHT},
	{"LS_JUMPATTACK_CART_LEFT", LS_JUMPATTACK_CART_LEFT},
	{"LS_JUMPATTACK_CART_RIGHT", LS_JUMPATTACK_CART_RIGHT},
	{"LS_JUMPATTACK_STAFF_LEFT", LS_JUMPATTACK_STAFF_LEFT},
	{"LS_JUMPATTACK_STAFF_RIGHT", LS_JUMPATTACK_STAFF_RIGHT},
	{"LS_BUTTERFLY_LEFT", LS_BUTTERFLY_LEFT},
	{"LS_BUTTERFLY_RIGHT", LS_BUTTERFLY_RIGHT},
	{"LS_A_BACKFLIP_ATK", LS_A_BACKFLIP_ATK},
	{"LS_SPINATTACK_DUAL", LS_SPINATTACK_DUAL},
	{"LS_SPINATTACK", LS_SPINATTACK},
	{"LS_LEAP_ATTACK", LS_LEAP_ATTACK},
	{"LS_SWOOP_ATTACK_RIGHT", LS_SWOOP_ATTACK_RIGHT},
	{"LS_SWOOP_ATTACK_LEFT", LS_SWOOP_ATTACK_LEFT},
	{"LS_TAUNTAUN_ATTACK_RIGHT", LS_TAUNTAUN_ATTACK_RIGHT},
	{"LS_TAUNTAUN_ATTACK_LEFT", LS_TAUNTAUN_ATTACK_LEFT},
	{"LS_KICK_F", LS_KICK_F},
	{"LS_KICK_F_MD", LS_KICK_F_MD},
	{"LS_KICK_B", LS_KICK_B},
	{"LS_KICK_SWEEP", LS_KICK_SWEEP},
	{"LS_KICK_R", LS_KICK_R},
	{"LS_SMACK_R", LS_SMACK_R},
	{"LS_KICK_L", LS_KICK_L},
	{"LS_SMACK_L", LS_SMACK_L},
	{"LS_KICK_S", LS_KICK_S},
	{"LS_KICK_BF", LS_KICK_BF},
	{"LS_KICK_RL", LS_KICK_RL},
	{"LS_KICK_F_AIR", LS_KICK_F_AIR},
	{"LS_FLYING_KICK", LS_FLYING_KICK},
	{"LS_KICK_B_AIR", LS_KICK_B_AIR},
	{"LS_KICK_R_AIR", LS_KICK_R_AIR},
	{"LS_KICK_L_AIR", LS_KICK_L_AIR},
	{"LS_STABDOWN", LS_STABDOWN},
	{"LS_STABDOWN_STAFF", LS_STABDOWN_STAFF},
	{"LS_STABDOWN_DUAL", LS_STABDOWN_DUAL},
	{"LS_DUAL_SPIN_PROTECT", LS_DUAL_SPIN_PROTECT},
	{"LS_STAFF_SOULCAL", LS_STAFF_SOULCAL},
	{"LS_A1_SPECIAL", LS_A1_SPECIAL},
	{"LS_A2_SPECIAL", LS_A2_SPECIAL},
	{"LS_A3_SPECIAL", LS_A3_SPECIAL},
	{"LS_A1_SPECIAL_YODA", LS_A1_SPECIAL_YODA},
	{"LS_A2_SPECIAL_ANAKIN", LS_A2_SPECIAL_ANAKIN},
	{"LS_DUAL_SPIN_PROTECT_GRIEVOUS", LS_DUAL_SPIN_PROTECT_GRIEVOUS},
	{"LS_STABDOWN_WINDU", LS_STABDOWN_WINDU},
	{"LS_SMASHDOWN_DUAL", LS_SMASHDOWN_DUAL},
	{"LS_SMASHDOWN_SINGLE", LS_SMASHDOWN_SINGLE},
	{"LS_SMASHDOWN_STAFF", LS_SMASHDOWN_STAFF},
	{"LS_UPSIDE_DOWN_ATTACK", LS_UPSIDE_DOWN_ATTACK},
	{"LS_PULL_ATTACK_STAB", LS_PULL_ATTACK_STAB},
	{"LS_GRAPPLE_FIRE", LS_GRAPPLE_FIRE},
	{"LS_PULL_ATTACK_SWING", LS_PULL_ATTACK_SWING},
	{"LS_SPINATTACK_ALORA", LS_SPINATTACK_ALORA},
	{"LS_DUAL_FB", LS_DUAL_FB},
	{"LS_DUAL_LR", LS_DUAL_LR},
	{"LS_HILT_BASH", LS_HILT_BASH},
	{"LS_SLAP_R", LS_SLAP_R},
	{"LS_SLAP_L", LS_SLAP_L},
	{"LS_S_TL2BR", LS_S_TL2BR},
	{"LS_S_L2R", LS_S_L2R},
	{"LS_S_BL2TR", LS_S_BL2TR},
	{"LS_S_BR2TL", LS_S_BR2TL},
	{"LS_S_R2L", LS_S_R2L},
	{"LS_S_TR2BL", LS_S_TR2BL},
	{"LS_S_T2B", LS_S_T2B},
	{"LS_R_TL2BR", LS_R_TL2BR},
	{"LS_R_L2R", LS_R_L2R},
	{"LS_R_BL2TR", LS_R_BL2TR},
	{"LS_R_BR2TL", LS_R_BR2TL},
	{"LS_R_R2L", LS_R_R2L},
	{"LS_R_TR2BL", LS_R_TR2BL},
	{"LS_R_T2B", LS_R_T2B},
	{"LS_T1_BR__R", LS_T1_BR__R},
	{"LS_T1_BR_TR", LS_T1_BR_TR},
	{"LS_T1_BR_T_", LS_T1_BR_T_},
	{"LS_T1_BR_TL", LS_T1_BR_TL},
	{"LS_T1_BR__L", LS_T1_BR__L},
	{"LS_T1_BR_BL", LS_T1_BR_BL},
	{"LS_T1__R_BR", LS_T1__R_BR},
	{"LS_T1__R_TR", LS_T1__R_TR},
	{"LS_T1__R_T_", LS_T1__R_T_},
	{"LS_T1__R_TL", LS_T1__R_TL},
	{"LS_T1__R__L", LS_T1__R__L},
	{"LS_T1__R_BL", LS_T1__R_BL},
	{"LS_T1_TR_BR", LS_T1_TR_BR},
	{"LS_T1_TR__R", LS_T1_TR__R},
	{"LS_T1_TR_T_", LS_T1_TR_T_},
	{"LS_T1_TR_TL", LS_T1_TR_TL},
	{"LS_T1_TR__L", LS_T1_TR__L},
	{"LS_T1_TR_BL", LS_T1_TR_BL},
	{"LS_T1_T__BR", LS_T1_T__BR},
	{"LS_T1_T___R", LS_T1_T___R},
	{"LS_T1_T__TR", LS_T1_T__TR},
	{"LS_T1_T__TL", LS_T1_T__TL},
	{"LS_T1_T___L", LS_T1_T___L},
	{"LS_T1_T__BL", LS_T1_T__BL},
	{"LS_T1_TL_BR", LS_T1_TL_BR},
	{"LS_T1_TL__R", LS_T1_TL__R},
	{"LS_T1_TL_TR", LS_T1_TL_TR},
	{"LS_T1_TL_T_", LS_T1_TL_T_},
	{"LS_T1_TL__L", LS_T1_TL__L},
	{"LS_T1_TL_BL", LS_T1_TL_BL},
	{"LS_T1__L_BR", LS_T1__L_BR},
	{"LS_T1__L__R", LS_T1__L__R},
	{"LS_T1__L_TR", LS_T1__L_TR},
	{"LS_T1__L_T_", LS_T1__L_T_},
	{"LS_T1__L_TL", LS_T1__L_TL},
	{"LS_T1__L_BL", LS_T1__L_BL},
	{"LS_T1_BL_BR", LS_T1_BL_BR},
	{"LS_T1_BL__R", LS_T1_BL__R},
	{"LS_T1_BL_TR", LS_T1_BL_TR},
	{"LS_T1_BL_T_", LS_T1_BL_T_},
	{"LS_T1_BL_TL", LS_T1_BL_TL},
	{"LS_T1_BL__L", LS_T1_BL__L},
	{"LS_B1_BR", LS_B1_BR},
	{"LS_B1__R", LS_B1__R},
	{"LS_B1_TR", LS_B1_TR},
	{"LS_B1_T_", LS_B1_T_},
	{"LS_B1_TL", LS_B1_TL},
	{"LS_B1__L", LS_B1__L},
	{"LS_B1_BL", LS_B1_BL},
	{"LS_D1_BR", LS_D1_BR},
	{"LS_D1__R", LS_D1__R},
	{"LS_D1_TR", LS_D1_TR},
	{"LS_D1_T_", LS_D1_T_},
	{"LS_D1_TL", LS_D1_TL},
	{"LS_D1__L", LS_D1__L},
	{"LS_D1_BL", LS_D1_BL},
	{"LS_D1_B_", LS_D1_B_},
	{"LS_V1_BR", LS_V1_BR},
	{"LS_V1__R", LS_V1__R},
	{"LS_V1_TR", LS_V1_TR},
	{"LS_V1_T_", LS_V1_T_},
	{"LS_V1_TL", LS_V1_TL},
	{"LS_V1__L", LS_V1__L},
	{"LS_V1_BL", LS_V1_BL},
	{"LS_V1_B_", LS_V1_B_},
	{"LS_H1_T_", LS_H1_T_},
	{"LS_H1_TR", LS_H1_TR},
	{"LS_H1_TL", LS_H1_TL},
	{"LS_H1_BR", LS_H1_BR},
	{"LS_H1_B_", LS_H1_B_},
	{"LS_H1_BL", LS_H1_BL},
	{"LS_K1_T_", LS_K1_T_},
	{"LS_K1_TR", LS_K1_TR},
	{"LS_K1_TR_MD", LS_K1_TR_MD},
	{"LS_K1_TR_PB", LS_K1_TR_PB},
	{"LS_K1_TL", LS_K1_TL},
	{"LS_K1_TL_MD", LS_K1_TL_MD},
	{"LS_K1_TL_PB", LS_K1_TL_PB},
	{"LS_K1_BR", LS_K1_BR},
	{"LS_K1_BL", LS_K1_BL},
	{"LS_PARRY_UP", LS_PARRY_UP},
	{"LS_PARRY_UR", LS_PARRY_UR},
	{"LS_PARRY_UL", LS_PARRY_UL},
	{"LS_PARRY_LR", LS_PARRY_LR},
	{"LS_PARRY_LL", LS_PARRY_LL},
	{"LS_PARRY_B", LS_PARRY_B},
	{"LS_REFLECT_UP", LS_REFLECT_UP},
	{"LS_REFLECT_UR", LS_REFLECT_UR},
	{"LS_REFLECT_UL", LS_REFLECT_UL},
	{"LS_REFLECT_LR", LS_REFLECT_LR},
	{"LS_REFLECT_LL", LS_REFLECT_LL},
	{"LS_REFLECT_B", LS_REFLECT_B},
	{"LS_JUMPDASH_ATTACK", LS_JUMPDASH_ATTACK},
	{"LS_MOVE_MAX", LS_MOVE_MAX},
};
// --- enum mit Q_BR: wp_saber.h:597-608
using saberQuadrant_t = enum
{
	Q_BR,
	Q_R,
	Q_TR,
	Q_T,
	Q_TL,
	Q_L,
	Q_BL,
	Q_B,
	Q_NUM_QUADS
};
// --- #define SETANIM_FLAG_HOLD: bg_public.h:331
constexpr auto SETANIM_FLAG_HOLD = 2; //Set the new timer;
// --- #define SETANIM_FLAG_OVERRIDE: bg_public.h:330
constexpr auto SETANIM_FLAG_OVERRIDE = 1; //Override previous;
// --- #define SETANIM_FLAG_HOLDLESS: bg_public.h:333
constexpr auto SETANIM_FLAG_HOLDLESS = 8; //Set the new timer;
// --- #define AFLAG_ACTIVE: bg_panimate.cpp:206
#define AFLAG_ACTIVE (SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD | SETANIM_FLAG_HOLDLESS)
// --- #define AFLAG_FINISH: bg_panimate.cpp:208
#define AFLAG_FINISH (SETANIM_FLAG_HOLD)
// --- #define SETANIM_FLAG_NORMAL: bg_public.h:329
constexpr auto SETANIM_FLAG_NORMAL = 0; //Only set if timer is 0;
// --- #define AFLAG_IDLE: bg_panimate.cpp:205
#define AFLAG_IDLE	(SETANIM_FLAG_NORMAL)
// --- #define BLASTERMISHAPLEVEL_MAX: bg_public.h:150
constexpr auto BLASTERMISHAPLEVEL_MAX = 16;
// --- #define BLASTERMISHAPLEVEL_NONE: bg_public.h:164
constexpr auto BLASTERMISHAPLEVEL_NONE = 0;
// --- #define BLOCKPOINTS_TEN: bg_public.h:195
constexpr auto BLOCKPOINTS_TEN = 10;
// --- #define BLOCK_POINTS_MAX: bg_public.h:184
constexpr auto BLOCK_POINTS_MAX = 100;
// --- #define BLOCK_POINTS_MIN: bg_public.h:201
constexpr auto BLOCK_POINTS_MIN = 1;
// --- #define BUTTON_ALT_ATTACK: q_shared.h:2882
constexpr auto BUTTON_ALT_ATTACK = 128;
// --- #define BUTTON_ATTACK: q_shared.h:2870
constexpr auto BUTTON_ATTACK = 1;
// --- #define BUTTON_DASH: q_shared.h:2892
constexpr auto BUTTON_DASH = 32768; //+button15;
// --- #define BUTTON_FORCE_FOCUS: q_shared.h:2884
constexpr auto BUTTON_FORCE_FOCUS = 256; // any key whatsoever;
// --- #define BUTTON_KICK: q_shared.h:2890
constexpr auto BUTTON_KICK = 8192; //+button13;
// --- #define BUTTON_USE: q_shared.h:2880
constexpr auto BUTTON_USE = 32; // the ol' use key returns!;
// --- #define BUTTON_WALKING: q_shared.h:2876
constexpr auto BUTTON_WALKING = 16;
// --- #define CONTENTS_WATER: surfaceflags.h:35
#define	CONTENTS_WATER			(0x00000004u)	//
// --- #define EF_ALT_FIRING: bg_public.h:394
constexpr auto EF_ALT_FIRING = 0x00000200; // for alt-fires, mostly for lightning guns though;
// --- #define EF_FIRING: bg_public.h:393
constexpr auto EF_FIRING = 0x00000100; // for lightning gun;
// --- #define EF_HELD_BY_WAMPA: bg_public.h:401
constexpr auto EF_HELD_BY_WAMPA = 0x00010000; // being held by the Wampa;
// --- #define GENTITYNUM_BITS: q_shared.h:668
constexpr auto GENTITYNUM_BITS = 12; // don't need to send any more
// --- #define MAX_GENTITIES: q_shared.h:669
#define	MAX_GENTITIES		(1<<GENTITYNUM_BITS)
// --- #define ENTITYNUM_NONE: q_shared.h:674
#define	ENTITYNUM_NONE		(MAX_GENTITIES-1)
// --- #define ENTITYNUM_WORLD: q_shared.h:675
#define	ENTITYNUM_WORLD		(MAX_GENTITIES-2)
// --- #define FLAG_ATTACKFAKE: bg_public.h:126
constexpr auto FLAG_ATTACKFAKE = 3;
// --- #define FLAG_ATTACKFATIGUE: bg_public.h:139
constexpr auto FLAG_ATTACKFATIGUE = 16; //unused
// --- #define FLAG_BLOCKDRAINED: bg_public.h:135
constexpr auto FLAG_BLOCKDRAINED = 12;
// --- #define FLAG_BLOCKED: bg_public.h:133
constexpr auto FLAG_BLOCKED = 10;
// --- #define FLAG_BLOCKING: bg_public.h:134
constexpr auto FLAG_BLOCKING = 11;
// --- #define FLAG_MBLOCKBOUNCE: bg_public.h:141
constexpr auto FLAG_MBLOCKBOUNCE = 18;
// --- #define FLAG_OLDSLOWBOUNCE: bg_public.h:128
constexpr auto FLAG_OLDSLOWBOUNCE = 5;
// --- #define FLAG_PARRIED: bg_public.h:131
constexpr auto FLAG_PARRIED = 8;
// --- #define FLAG_PREBLOCK: bg_public.h:132
constexpr auto FLAG_PREBLOCK = 9;
// --- #define FLAG_SLOWBOUNCE: bg_public.h:127
constexpr auto FLAG_SLOWBOUNCE = 4;
// --- #define MAX_CLIENTS: q_shared.h:665
constexpr auto MAX_CLIENTS = 1; // 128		// absolute limit;
// --- #define MISHAPLEVEL_HUDFLASH: bg_public.h:170
constexpr auto MISHAPLEVEL_HUDFLASH = 12;
// --- #define MISHAPLEVEL_MAX: bg_public.h:167
constexpr auto MISHAPLEVEL_MAX = 15;
// --- #define MISHAPLEVEL_NONE: bg_public.h:182
constexpr auto MISHAPLEVEL_NONE = 0;
// --- #define MISHAPLEVEL_OVERLOAD: bg_public.h:166
constexpr auto MISHAPLEVEL_OVERLOAD = 16;
// --- #define MISHAPLEVEL_TEN: bg_public.h:172
constexpr auto MISHAPLEVEL_TEN = 10;
// --- #define MISHAPLEVEL_THIRTEEN: bg_public.h:169
constexpr auto MISHAPLEVEL_THIRTEEN = 13;
// --- #define PMF_DUCKED: bg_public.h:252
constexpr auto PMF_DUCKED = 1 << 0; //1;
// --- #define PMF_JUMPING: bg_public.h:254
constexpr auto PMF_JUMPING = 1 << 2;
// --- #define PMF_RESPAWNED: bg_public.h:262
constexpr auto PMF_RESPAWNED = 1 << 9; //512		// clear after attack and jump buttons come up;
// --- #define PMF_SLOW_MO_FALL: bg_public.h:268
constexpr auto PMF_SLOW_MO_FALL = 1 << 14; //16384	// Fall slower until hit ground;
// --- #define SABER_ALT_ATTACK_POWER_FB: wp_saber.h:196
constexpr auto SABER_ALT_ATTACK_POWER_FB = 25; //30/50?;
// --- #define SEF_INWATER: wp_saber.h:39
constexpr auto SEF_INWATER = 0x80; //Saber is in water;
// --- #define SETANIM_LEGS: bg_public.h:326
constexpr auto SETANIM_LEGS = 2;
// --- #define SETANIM_TORSO: bg_public.h:325
constexpr auto SETANIM_TORSO = 1;
// --- #define SETANIM_BOTH: bg_public.h:327
constexpr auto SETANIM_BOTH = SETANIM_TORSO | SETANIM_LEGS; //3
// --- #define SETANIM_FLAG_RESTART: bg_public.h:332
constexpr auto SETANIM_FLAG_RESTART = 4; //Allow restarting the anim if playing the same one (weapon fires);
// --- enum mit BLK_NO: g_shared.h:697-703
using saberBlockType_t = enum
{
	BLK_NO,
	BLK_TIGHT,
	// Block only attacks and shots around the saber itself, a bbox of around 12x12x12
	BLK_WIDE // Block all attacks in an area around the player in a rough arc of 180 degrees
};
// --- enum mit BLOCKED_ATK_BOUNCE: g_shared.h:705-723
using saberBlockedType_t = enum
{
	BLOCKED_NONE,
	BLOCKED_BOUNCE_MOVE,
	BLOCKED_PARRY_BROKEN,
	BLOCKED_ATK_BOUNCE,
	//JKA Mode blocking
	BLOCKED_UPPER_RIGHT,
	BLOCKED_UPPER_LEFT,
	BLOCKED_LOWER_RIGHT,
	BLOCKED_LOWER_LEFT,
	BLOCKED_TOP,
	BLOCKED_UPPER_RIGHT_PROJ,
	BLOCKED_UPPER_LEFT_PROJ,
	BLOCKED_LOWER_RIGHT_PROJ,
	BLOCKED_LOWER_LEFT_PROJ,
	BLOCKED_TOP_PROJ,
	BLOCKED_BACK
};
// --- enum mit CF_KICKING: q_shared.h:3669-3683
using communicatingflags_e = enum communicatingflags_e2
{
	CF_RESPECTING,
	CF_GESTURING,
	CF_SURRENDERING,
	CF_DASHING,
	CF_STUNNING,
	CF_DESTRUCTING,
	CF_KICKING,
	CF_PROJECTING,
	CF_SABERLOCKING,
	CF_SABERLOCK_ADVANCE,
	CF_AIMINGGUN,
	CF_SABERSMASHING,
};
// --- enum mit CLASS_DROIDEKA: teams.h:123-227
using class_t = enum class_t
{
	CLASS_NONE,
	// hopefully this will never be used by an npc, just covering all bases
	CLASS_ATST,
	// technically droid...
	CLASS_BARTENDER,
	CLASS_BESPIN_COP,
	CLASS_CLAW,
	CLASS_COMMANDO,
	CLASS_DESANN,
	CLASS_FISH,
	CLASS_FLIER2,
	CLASS_GALAK,
	CLASS_GLIDER,
	CLASS_GONK,
	// droid
	CLASS_GRAN,
	CLASS_HOWLER,
	CLASS_RANCOR,
	CLASS_SAND_CREATURE,
	CLASS_WAMPA,
	CLASS_IMPERIAL,
	CLASS_IMPWORKER,
	CLASS_INTERROGATOR,
	// droid
	CLASS_JAN,
	CLASS_JEDI,
	CLASS_KYLE,
	CLASS_LANDO,
	CLASS_LIZARD,
	CLASS_LUKE,
	CLASS_MARK1,
	// droid
	CLASS_MARK2,
	// droid
	CLASS_GALAKMECH,
	// droid
	CLASS_MINEMONSTER,
	CLASS_MONMOTHA,
	CLASS_MORGANKATARN,
	CLASS_MOUSE,
	// droid
	CLASS_MURJJ,
	CLASS_PRISONER,
	CLASS_PROBE,
	// droid
	CLASS_PROTOCOL,
	// droid
	CLASS_R2D2,
	// droid
	CLASS_R5D2,
	// droid
	CLASS_REBEL,
	CLASS_REBORN,
	CLASS_REELO,
	CLASS_REMOTE,
	CLASS_RODIAN,
	CLASS_SEEKER,
	// droid
	CLASS_SENTRY,
	CLASS_SHADOWTROOPER,
	CLASS_SABOTEUR,
	CLASS_STORMTROOPER,
	CLASS_SWAMP,
	CLASS_SWAMPTROOPER,
	CLASS_NOGHRI,
	CLASS_TAVION,
	CLASS_ALORA,
	CLASS_TRANDOSHAN,
	CLASS_UGNAUGHT,
	CLASS_JAWA,
	CLASS_WEEQUAY,
	CLASS_TUSKEN,
	CLASS_BOBAFETT,
	CLASS_ROCKETTROOPER,
	CLASS_SABER_DROID,
	CLASS_ASSASSIN_DROID,
	CLASS_HAZARD_TROOPER,
	CLASS_PLAYER,
	CLASS_VEHICLE,
	CLASS_MANDALORIAN,
	CLASS_JANGO,
	CLASS_SBD,
	CLASS_BATTLEDROID,
	CLASS_DROIDEKA,
	CLASS_WOOKIE,
	CLASS_CLONETROOPER,
	CLASS_STORMCOMMANDO,
	CLASS_VADER,
	CLASS_SITHLORD,
	CLASS_GALEN,
	CLASS_GUARD,
	CLASS_YODA,
	CLASS_OBJECT,
	CLASS_AHSOKA,
	CLASS_JANGODUAL,
	CLASS_BOC,
	CLASS_PROJECTION,
	CLASS_JEDIMASTER,
	CLASS_GROGU,
	CLASS_CALONORD,

	CLASS_NUM_CLASSES
};
// --- enum mit DIR_BACK: wp_saber.h:142-148
enum
{
	DIR_RIGHT,
	DIR_LEFT,
	DIR_FRONT,
	DIR_BACK
};
// --- enum mit EV_ALT_FIRE: bg_public.h:497-717
using entity_event_t = enum
{
	EV_NONE,

	EV_FOOTSTEP,
	EV_FOOTSTEP_METAL,
	EV_FOOTSPLASH,
	EV_FOOTWADE,
	EV_SWIM,

	EV_STEP_4,
	EV_STEP_8,
	EV_STEP_12,
	EV_STEP_16,

	EV_FALL_SHORT,
	EV_FALL_MEDIUM,
	EV_FALL_FAR,

	EV_JUMP,
	EV_ROLL,
	EV_WATER_TOUCH,
	// foot touches
	EV_WATER_LEAVE,
	// foot leaves
	EV_WATER_UNDER,
	// head touches
	EV_WATER_CLEAR,
	// head leaves
	EV_WATER_GURP1,
	// need air 1
	EV_WATER_GURP2,
	// need air 2
	EV_WATER_DROWN,
	// drowned
	EV_LAVA_TOUCH,
	// foot touches
	EV_LAVA_LEAVE,
	// foot leaves
	EV_LAVA_UNDER,
	// head touches

	EV_ITEM_PICKUP,

	EV_NOAMMO,
	EV_CHANGE_WEAPON,
	EV_FIRE_WEAPON,
	EV_ALT_FIRE,
	EV_POWERUP_SEEKER_FIRE,
	EV_POWERUP_BATTLESUIT,
	EV_USE,

	EV_REPLICATOR,

	EV_BATTERIES_CHARGED,

	EV_GRENADE_BOUNCE,
	// eventParm will be the soundindex
	EV_MISSILE_STICK,
	// eventParm will be the soundindex

	EV_BMODEL_SOUND,
	EV_GENERAL_SOUND,
	EV_GLOBAL_SOUND,
	// no attenuation

	EV_PLAY_EFFECT,
	EV_PLAY_MUZZLE_EFFECT,
	EV_STOP_EFFECT,

	EV_TARGET_BEAM_DRAW,

	EV_DISRUPTOR_MAIN_SHOT,
	EV_DISRUPTOR_SNIPER_SHOT,
	EV_DISRUPTOR_SNIPER_MISS,

	EV_DEMP2_ALT_IMPACT,
	//NEW for JKA weapons:
	EV_CONC_ALT_SHOT,
	EV_CONC_ALT_MISS,
	//END JKA weapons
	EV_PAIN,
	EV_DEATH1,
	EV_DEATH2,
	EV_DEATH3,

	EV_MISSILE_HIT,
	EV_MISSILE_MISS,

	EV_DISINTEGRATION,

	EV_ANGER1,
	//Say when acquire an enemy when didn't have one before
	EV_ANGER2,
	EV_ANGER3,

	EV_VICTORY1,
	//Say when killed an enemy
	EV_VICTORY2,
	EV_VICTORY3,

	EV_CONFUSE1,
	//Say when confused
	EV_CONFUSE2,
	EV_CONFUSE3,

	EV_PUSHED1,
	//Say when pushed
	EV_PUSHED2,
	EV_PUSHED3,

	EV_CHOKE1,
	//Say when choking
	EV_CHOKE2,
	EV_CHOKE3,

	EV_FFWARN,
	//ffire founds
	EV_FFTURN,
	//extra sounds for ST
	EV_CHASE1,
	EV_CHASE2,
	EV_CHASE3,
	EV_COVER1,
	EV_COVER2,
	EV_COVER3,
	EV_COVER4,
	EV_COVER5,
	EV_DETECTED1,
	EV_DETECTED2,
	EV_DETECTED3,
	EV_DETECTED4,
	EV_DETECTED5,
	EV_LOST1,
	EV_OUTFLANK1,
	EV_OUTFLANK2,
	EV_ESCAPING1,
	EV_ESCAPING2,
	EV_ESCAPING3,
	EV_GIVEUP1,
	EV_GIVEUP2,
	EV_GIVEUP3,
	EV_GIVEUP4,
	EV_LOOK1,
	EV_LOOK2,
	EV_SIGHT1,
	EV_SIGHT2,
	EV_SIGHT3,
	EV_SOUND1,
	EV_SOUND2,
	EV_SOUND3,
	EV_SUSPICIOUS1,
	EV_SUSPICIOUS2,
	EV_SUSPICIOUS3,
	EV_SUSPICIOUS4,
	EV_SUSPICIOUS5,
	//extra sounds for Jedi
	EV_COMBAT1,
	EV_COMBAT2,
	EV_COMBAT3,
	EV_JDETECTED1,
	EV_JDETECTED2,
	EV_JDETECTED3,
	EV_TAUNT1,
	EV_TAUNT2,
	EV_TAUNT3,
	EV_TAUNT4,
	EV_TAUNT5,
	EV_JCHASE1,
	EV_JCHASE2,
	EV_JCHASE3,
	EV_JLOST1,
	EV_JLOST2,
	EV_JLOST3,
	EV_DEFLECT1,
	EV_DEFLECT2,
	EV_DEFLECT3,
	EV_GLOAT1,
	EV_GLOAT2,
	EV_GLOAT3,
	EV_PUSHFAIL,

	EV_USE_ITEM,

	EV_USE_INV_BINOCULARS,
	EV_USE_INV_BACTA,
	EV_USE_INV_SEEKER,
	EV_USE_INV_LIGHTAMP_GOGGLES,
	EV_USE_INV_SENTRY,
	EV_USE_INV_CLOAK,
	EV_USE_INV_BARRIER,
	EV_USE_INV_GRAPPLEHOOK,

	EV_USE_FORCE,

	EV_DRUGGED,
	// hit by an interrogator

	EV_DEBUG_LINE,
	EV_KOTHOS_BEAM,

	EV_STUNNED,

	EV_SHIELD_HIT,

	EV_GIB_PLAYER_HEADSHOT,

	EV_BODY_NOHEAD,

	EV_GIB_PLAYER,

	EV_LIGHTNING_STRIKE,

	EV_JEDISPAWN,

	EV_LOCALTIMER,

	EV_SLAMTIMER,

	EV_DASHTIMER,
};
// --- enum mit FORCE_LEVEL_1: wp_saber.h:252-259
enum
{
	FORCE_LEVEL_0,
	FORCE_LEVEL_1,
	FORCE_LEVEL_2,
	FORCE_LEVEL_3,
	NUM_FORCE_POWER_LEVELS
};
// --- enum mit FP_RAGE: q_shared.h:777-835
using forcePowers_t = enum forcePowers_e
{
	FP_FIRST = 0,
	//marker
	FP_HEAL = 0,
	//instant
	FP_LEVITATION,
	//hold/duration
	FP_SPEED,
	//duration
	FP_PUSH,
	//hold/duration
	FP_PULL,
	//hold/duration
	FP_TELEPATHY,
	//instant
	FP_GRIP,
	//hold/duration
	FP_LIGHTNING,
	//hold/duration
	FP_SABERTHROW,
	FP_SABER_DEFENSE,
	FP_SABER_OFFENSE,

#ifndef JK2_MODE
	//new Jedi Academy powers
	FP_RAGE,
	//duration - speed, invincibility and extra damage for short period, drains your health and leaves you weak and slow afterwards.
	FP_PROTECT,
	//duration - protect against physical/energy (level 1 stops blaster/energy bolts, level 2 stops projectiles, level 3 protects against explosions)
	FP_ABSORB,
	//duration - protect against dark force powers (grip, lightning, drain - maybe push/pull, too?)
	FP_DRAIN,
	//hold/duration - drain force power for health
	FP_SEE,
	//duration - detect/see hidden enemies

	FP_DESTRUCTION,
	//instant
	FP_STASIS,
	//duration + instant?

	FP_GRASP,
	//hold/duration
	FP_REPULSE,
	//hold/duration
	FP_LIGHTNING_STRIKE,
	FP_FEAR,
	FP_DEADLYSIGHT,
	//duration
	FP_PROJECTION,
	FP_BLAST,
	//Instant
	FP_DARK_STASIS,
	//duration
#endif // !JK2_MODE

	NUM_FORCE_POWERS
};
// --- enum mit HOLSTER_BACK: q_shared.h:348-377
using holster_locations_t = enum holster_locations_e
{
	HOLSTER_INVALID = -1,
	HOLSTER_NONE = 0,
	HOLSTER_RHIP,
	//right hip
	HOLSTER_RHIPF,
	//right hip front
	HOLSTER_RHIPB,
	//right hip back
	HOLSTER_LHIP,
	//left hip
	HOLSTER_LHIPF,
	//left hip front
	HOLSTER_LHIPB,
	//left hip back
	HOLSTER_BACKU,
	//upper back
	HOLSTER_BACKL,
	//lower back
	HOLSTER_LCHESTL,
	//left chest lower
	HOLSTER_RCHESTL,
	//right chest lower
	HOLSTER_LCHESTU,
	//left chest upper
	HOLSTER_RCHESTU,
	//right chest upper
	HOLSTER_BACK
};
// --- enum mit MBF_HOLDINGBLOCK: q_shared.h:3652-3667
using ManualBlockingFlag_e = enum ManualBlockingFlag_e2
{
	MBF_HOLDINGBLOCK,
	MBF_HOLDINGBLOCKANDATTACK,
	MBF_LIGHTNINGBLOCKING,
	MBF_NPCBLOCKING,
	MBF_PERFECTBLOCKING,
	MBF_JKAMODENPCBLOCKING,
	MBF_NPCKICKBLOCK,
	MBF_MELEEDODGE,
	MBF_BLOCKWALKING,
	MBF_ACCURATEMISSILEBLOCKING,
	MBF_NPCBLOCKSTANCE,
	MBF_MISSILESTASIS,
	MBF_MELEEBLOCK, // as SJE (melee block stance, PM_SetMeleeBlock)
};
// --- enum mit SABER_ARC: q_shared.h:837-904
using saberType_t = enum saberType_e
{
	SABER_NONE = 0,
	SABER_SINGLE, //Base Jka
	SABER_STAFF,  //Base Jka
	//Custom Jka Sabers
	SABER_DAGGER,
	SABER_BROAD,
	SABER_PRONG,
	SABER_ARC,
	SABER_SAI,
	SABER_CLAW,
	SABER_LANCE,
	SABER_STAR,
	SABER_TRIDENT,
	SABER_SITH_SWORD,// Tavion sword
	// custom Added sabers for specific animations
	SABER_SINGLE_ANAKIN,
	SABER_SINGLE_KENOBI,
	SABER_SINGLE_KESTIS,
	SABER_SINGLE_DARKFORCES,
	SABER_SINGLE_DOOKU,
	SABER_SINGLE_GALEN,
	SABER_SINGLE_QUIGON,
	SABER_DUAL_GRIE,
	SABER_DUAL_GRIE4,
	SABER_SINGLE_KOTOR,
	SABER_SINGLE_LUKE,
	SABER_SINGLE_WINDU,
	SABER_SINGLE_MAUL,
	SABER_STAFF_MAUL,
	SABER_SINGLE_MOVIEDUELS,
	SABER_SINGLE_OBIWAN,
	SABER_SINGLE_PALP,
	SABER_SINGLE_KYLO_REN,
	SABER_SINGLE_REY,
	SABER_SINGLE_VADER,
	SABER_SINGLE_YODA,
	// custom added sabers for specific models
	SABER_SINGLE_BACKHAND,
	SABER_SINGLE_ASBACKHAND,
	SABER_STAFF_ELECTROSTAFF,
	//Misc added sabers
	SABER_SINGLE_CLASSIC,
	SABER_UNSTABLE,
	SABER_STAFF_UNSTABLE,
	SABER_THIN,
	SABER_STAFF_THIN,
	SABER_SFX,
	SABER_STAFF_SFX,
	SABER_CUSTOMSFX,
	//Old saber names for compatibility with old saves
	SABER_BACKHAND,
	SABER_YODA,
	SABER_DOOKU,
	SABER_PALP,
	SABER_ANAKIN,
	SABER_GRIE,
	SABER_GRIE4,
	SABER_OBIWAN,
	SABER_ASBACKHAND,
	SABER_ELECTROSTAFF,
	SABER_WINDU,
	SABER_VADER,
	SABER_KENOBI,
	SABER_REY,
	NUM_SABERS
};
// --- enum mit SS_BLASTER: q_shared.h:1053-1065
using saber_styles_t = enum saber_styles_e
{
	SS_NONE = 0,
	SS_FAST,
	SS_MEDIUM,
	SS_STRONG,
	SS_DESANN,
	SS_TAVION,
	SS_DUAL,
	SS_STAFF,
	SS_BLASTER, // SS_BLASTER: saber right hand + bryar pistol left hand, appended so existing values do not shift
	SS_NUM_SABER_STYLES
};
// --- enum mit STAT_HEALTH: statindex.h:32-50
using statIndex_t = enum
{
	STAT_HEALTH,
	STAT_ITEMS,
	STAT_WEAPONS,
	// 16 bit fields
	STAT_ARMOR,
	STAT_DEAD_YAW,
	// look this direction when dead (FIXME: get rid of?)
	STAT_CLIENTS_READY,
	// bit mask of clients wishing to exit the intermission (FIXME: configstring?)
	STAT_MAX_HEALTH, // health / armor limit, changable by handicap
	STAT_SABER_WEAR,
	// breakable saber staff: wear 0-100 (100: breaks; 101: breaks from a heavy hit) - wp_saberblocking.cpp
	STAT_SABER_WEAR_TIMER,
	// ms until the wear starts to recover
	STAT_SABER_BREAK_SAFE
	// level.time until which saber damage is halved after a break (stagger / knockdown)
};
// --- enum mit SWING_FAST: wp_saber.h:324-329
using swingType_t = enum swingType_t
{
	SWING_FAST,
	SWING_MEDIUM,
	SWING_STRONG
};
// --- enum mit TR_STATIONARY: q_shared.h:2973-2985
using trType_t = enum trType_e
{
	// !!!!!!!!!!! LOADSAVE-affecting struct !!!!!!!!!!
	TR_STATIONARY,
	TR_INTERPOLATE,
	// non-parametric, but interpolate between snapshots
	TR_LINEAR,
	TR_LINEAR_STOP,
	TR_NONLINEAR_STOP,
	TR_SINE,
	// value = base + sin( time / duration ) * delta
	TR_GRAVITY
};
// --- enum mit WEAPON_CHARGING: bg_public.h:237-249
using weaponstate_t = enum
{
	WEAPON_READY,
	WEAPON_RAISING,
	WEAPON_DROPPING,
	WEAPON_FIRING,
	WEAPON_CHARGING,
	WEAPON_CHARGING_ALT,
	WEAPON_IDLE,
	//lowered
	WEAPON_RELOADING,
	// added for reloading weapon
};
// --- enum mit WP_SABER: weapons.h:34-126
using weapon_t = enum weapon_e //# weapon_e
{
	WP_NONE,

	// Player weapons
	WP_SABER,
	// player and NPC weapon
	WP_BLASTER_PISTOL,
	// player and NPC weapon               //pistol
	WP_BLASTER,
	// player and NPC weapon
	WP_DISRUPTOR,
	// player and NPC weapon
	WP_BOWCASTER,
	// NPC weapon - player can pick this up, but never starts with them
	WP_REPEATER,
	// NPC weapon - player can pick this up, but never starts with them
	WP_DEMP2,
	// NPC weapon - player can pick this up, but never starts with them
	WP_FLECHETTE,
	// NPC weapon - player can pick this up, but never starts with them
	WP_ROCKET_LAUNCHER,
	// NPC weapon - player can pick this up, but never starts with them
	WP_THERMAL,
	// player and NPC weapon
	WP_TRIP_MINE,
	// NPC weapon - player can pick this up, but never starts with them
	WP_DET_PACK,
	// NPC weapon - player can pick this up, but never starts with them
	WP_CONCUSSION,
	// NPC weapon - player can pick this up, but never starts with them

	//extras
	WP_MELEE,
	// player and NPC weapon - Any ol' melee attack

	//when in atst
	WP_ATST_MAIN,
	WP_ATST_SIDE,

	// These can never be gotten directly by the player
	WP_STUN_BATON,
	// stupid weapon, should remove

	//NPC weapons
	WP_BRYAR_PISTOL,
	// //pistol

	WP_EMPLACED_GUN,
	WP_DROIDEKA,
	WP_SBD_BLASTER,
	WP_WRIST_BLASTER,

	WP_DUAL_PISTOL,
	WP_DUAL_CLONEPISTOL,
	//pistol

	WP_BOT_LASER,
	// Probe droid	- Laser blast

	WP_TURRET,
	// turret guns

	WP_TIE_FIGHTER,

	WP_RAPID_FIRE_CONC,

	WP_JAWA,
	//pistol
	WP_TUSKEN_RIFLE,
	WP_TUSKEN_STAFF,
	WP_SCEPTER,
	WP_NOGHRI_STICK,
	WP_BATTLEDROID,
	WP_THEFIRSTORDER,
	WP_CLONECARBINE,
	WP_REBELBLASTER,
	//pistol
	WP_CLONERIFLE,
	WP_CLONECOMMANDO,
	WP_Z6_ROTARY_CANNON,
	WP_REBELRIFLE,
	WP_REY,
	//pistol
	WP_JANGO,
	//pistol
	WP_BOBA,
	WP_CLONEPISTOL,
	//pistol

	//# #eol
	WP_NUM_WEAPONS
};
// --- enum mit RANK_CREWMAN: ai.h:60-71
using rank_t = enum //# rank_e
{
	RANK_CIVILIAN,
	RANK_CREWMAN,
	RANK_ENSIGN,
	RANK_LT_JG,
	RANK_LT,
	RANK_LT_COMM,
	RANK_COMMANDER,
	RANK_CAPTAIN,
	RANK_MAX
};
// --- enum mit BS_CINEMATIC: bstate.h:27-64
using bState_t = enum bState_e //# bState_e
{
	//These take over only if script allows them to be autonomous
	BS_DEFAULT = 0,
	//# default behavior for that NPC
	BS_ADVANCE_FIGHT,
	//# Advance to captureGoal and shoot enemies if you can
	BS_SLEEP,
	//# Play awake script when startled by sound
	BS_FOLLOW_LEADER,
	//# Follow your leader and shoot any enemies you come across
	BS_JUMP,
	//# Face navgoal and jump to it.
	BS_SEARCH,
	//# Using current waypoint as a base, search the immediate branches of waypoints for enemies
	BS_WANDER,
	//# Wander down random waypoint paths
	BS_NOCLIP,
	//# Moves through walls, etc.
	BS_REMOVE,
	//# Waits for player to leave PVS then removes itself
	BS_CINEMATIC,
	//# Does nothing but face it's angles and move to a goal if it has one
	BS_FLEE,
	//# Run away!
	//# #eol
	//internal bStates only
	BS_WAIT,
	//# Does nothing but face it's angles
	BS_STAND_GUARD,
	BS_PATROL,
	BS_INVESTIGATE,
	//# head towards temp goal and look for enemies and listen for sounds
	BS_STAND_AND_SHOOT,
	BS_HUNT_AND_KILL,
	BS_FOLLOW_OVERRIDE,
	NUM_BSTATES
};
// --- enum mit CS_DEFAULT: teams.h:56-85
using Animationstyles_t = enum Animationstyles_t
{                      // g_AnimationStyle number list
	CS_DEFAULT,        // 0
	CS_ANAKIN,         // 1
	CS_BATTLEDROID,    // 2
	CS_BENKENOBI,      // 3
	CS_CAL_KESTIS,     // 4
	CS_CLONETROOPER,   // 5
	CS_DARKFORCES2,    // 6
	CS_COUNT_DOOKU,    // 7
	CS_GALEN_MAREK,    // 8
	CS_QUI_GON_JINN,   // 9
	CS_GRIEVOUS,       // 10
	CS_JANGO,          // 11
	CS_KOTOR,          // 12
	CS_LUKE_SKYWALKER, // 13
	CS_MACE_WINDU,     // 14
	CS_MAUL,           // 15
	CS_MOVIEDUELS,     // 16
	CS_OBIWAN,         // 17
	CS_OBIWAN_EP3,     // 18
	CS_PALPATINE,      // 19
	CS_REBELS,         // 20
	CS_KYLO_REN,       // 21
	CS_REY,            // 22
	CS_VADER,          // 23
	CS_YODA,           // 24

	CS_NUM_ANIMATION_STYLES
};
// --- #define FLAG_PERFECTBLOCK: bg_public.h:142
constexpr auto FLAG_PERFECTBLOCK = 19;
// --- #define MISHAPLEVEL_LIGHT: bg_public.h:177
constexpr auto MISHAPLEVEL_LIGHT = 5;
// --- #define MISHAPLEVEL_MIN: bg_public.h:181
constexpr auto MISHAPLEVEL_MIN = 1;
// --- #define MISHAPLEVEL_THREE: bg_public.h:179
constexpr auto MISHAPLEVEL_THREE = 3;
// --- #define MISHAPLEVEL_TWO: bg_public.h:180
constexpr auto MISHAPLEVEL_TWO = 2;
// --- #define SFL_NO_MIRROR_ATTACKS: q_shared.h:1096
#define SFL_NO_MIRROR_ATTACKS		(1<<20)//if set, cannot do the simultaneous attack left/right moves (only available in Dual Lightsaber Combat Style)
// --- #define JUMP_VELOCITY: bg_public.h:92
constexpr auto JUMP_VELOCITY = 225; // 270;
// --- #define PITCH: q_math.h:135
#define	PITCH	0		// up / down
// --- #define ROLL: q_math.h:137
#define	ROLL	2		// fall over
// --- #define SABER_ALT_ATTACK_POWER: wp_saber.h:194
constexpr auto SABER_ALT_ATTACK_POWER = 50; //75?;
// --- #define SABER_ALT_ATTACK_POWER_LR: wp_saber.h:195
constexpr auto SABER_ALT_ATTACK_POWER_LR = 10; //30?;
// --- #define SFL_NO_BACK_ATTACK: q_shared.h:1087
constexpr auto SFL_NO_BACK_ATTACK = 1 << 11; //if set, cannot do back-stab moves;
// --- #define SFL_NO_CARTWHEELS: q_shared.h:1094
#define SFL_NO_CARTWHEELS			(1<<18)//if set, cannot do cartwheels
// --- #define S_COLOR_MAGENTA: q_color.h:37
#define S_COLOR_MAGENTA	"^6"
// --- #define S_COLOR_RED: q_color.h:32
#define S_COLOR_RED		"^1"
// --- #define YAW: q_math.h:136
#define	YAW		1		// left / right
// --- enum mit PM_DEAD: bg_public.h:222-235
using pmtype_t = enum
{
	PM_NORMAL,
	// can accelerate and turn
	PM_NOCLIP,
	// noclip movement
	PM_SPECTATOR,
	// still run into walls
	PM_DEAD,
	// no acceleration or turning, but free falling
	PM_FREEZE,
	// stuck in place with no control
	PM_INTERMISSION // no movement or status bar
};
// --- #define BLOCKPOINTS_KNOCKAWAY: bg_public.h:187
constexpr auto BLOCKPOINTS_KNOCKAWAY = 65;
// --- #define BONE_ANIM_BLEND: ghoul2_shared.h:97
constexpr auto BONE_ANIM_BLEND = 0x0080; // Blends to and from previously played frame on same bone for given time;
// --- #define BONE_ANIM_OVERRIDE: ghoul2_shared.h:94
constexpr auto BONE_ANIM_OVERRIDE = 0x0008;
// --- #define BONE_ANIM_OVERRIDE_FREEZE: ghoul2_shared.h:96
#define BONE_ANIM_OVERRIDE_FREEZE	(0x0040 + BONE_ANIM_OVERRIDE)	// Causes Last Frame To Freeze And Not Loop To Beginning
// --- #define BONE_ANIM_OVERRIDE_LOOP: ghoul2_shared.h:95
constexpr auto BONE_ANIM_OVERRIDE_LOOP = 0x0010; // Causes Last Frame To Lerp to First Frame And Start Over;
// --- #define CONTENTS_BODY: surfaceflags.h:41
#define	CONTENTS_BODY			(0x00000100u)	// should never be on a brush, only in game
// --- #define CONTENTS_SOLID: surfaceflags.h:33
#define	CONTENTS_SOLID			(0x00000001u)	// Default setting. An eye is never valid in a solid
// --- #define ENTITYNUM_MAX_NORMAL: q_shared.h:676
#define	ENTITYNUM_MAX_NORMAL	(MAX_GENTITIES-2)
// --- #define FL_LOCK_PLAYER_WEAPONS: g_local.h:75
#define FL_LOCK_PLAYER_WEAPONS	0x00010000	// player can't switch weapons... ask james if there's a better spot for this
// --- #define CONTENTS_PLAYERCLIP: surfaceflags.h:37
#define	CONTENTS_PLAYERCLIP		(0x00000010u)	// Player physically blocked
// --- #define CONTENTS_TERRAIN: surfaceflags.h:45
#define CONTENTS_TERRAIN		(0x00001000u)	// volume contains terrain data
// --- #define MASK_PLAYERSOLID: bg_public.h:1008
#define	MASK_PLAYERSOLID		(CONTENTS_SOLID|CONTENTS_PLAYERCLIP|CONTENTS_BODY|CONTENTS_TERRAIN)
// --- #define CONTENTS_CORPSE: surfaceflags.h:42
#define	CONTENTS_CORPSE			(0x00000200u)	// should never be on a brush, only in game
// --- #define CONTENTS_SHOTCLIP: surfaceflags.h:40
#define CONTENTS_SHOTCLIP		(0x00000080u)	// shots physically blocked
// --- #define MASK_SHOT: bg_public.h:1016
#define	MASK_SHOT				(CONTENTS_SOLID|CONTENTS_BODY|CONTENTS_CORPSE|CONTENTS_SHOTCLIP|CONTENTS_TERRAIN)
// --- #define SFL_NO_STABDOWN: q_shared.h:1088
constexpr auto SFL_NO_STABDOWN = 1 << 12; //if set, cannot do stabdown move (when enemy is on ground);
// --- #define SPECIAL_ATTACK_DISTANCE: bg_panimate.cpp:4139
constexpr auto SPECIAL_ATTACK_DISTANCE = 128;
// --- #define S_COLOR_YELLOW: q_color.h:34
#define S_COLOR_YELLOW	"^3"
// --- enum mit CHAN_BODY: channels.h:28-56
using soundChannel_t = enum soundChannel_e // soundChannel_e
{
	CHAN_AUTO,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" # Auto-picks an empty channel to play sound on
	CHAN_LOCAL,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" # menu sounds, etc
	CHAN_WEAPON,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3"
	CHAN_VOICE,
	//## %s !!"W:\game\base\!!sound\voice\*.wav;*.mp3" # Voice sounds cause mouth animation
	CHAN_VOICE_ATTEN,
	//## %s !!"W:\game\base\!!sound\voice\*.wav;*.mp3" # Causes mouth animation but still use normal sound falloff
	CHAN_VOICE_GLOBAL,
	//## %s !!"W:\game\base\!!sound\voice\*.wav;*.mp3" # Causes mouth animation and is broadcast with no separation
	CHAN_ITEM,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3"
	CHAN_BODY,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3"
	CHAN_AMBIENT,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" # added for ambient sounds
	CHAN_LOCAL_SOUND,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #chat messages, etc
	CHAN_ANNOUNCER,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #announcer voices, etc
	CHAN_LESS_ATTEN,
	//## %s !!"W:\game\base\!!sound\*.wav;*.mp3" #attenuates similar to chan_voice, but uses empty channel auto-pick behaviour
	CHAN_MUSIC,
	//played as a looping sound - added by BTO (VV)
};
// --- enum mit TID_ANIM_BOTH: g_shared.h:39-64
using taskID_t = enum taskID_e //# taskID_e
{
	TID_CHAN_VOICE = 0,
	// Waiting for a voice sound to complete
	TID_ANIM_UPPER,
	// Waiting to finish a lower anim holdtime
	TID_ANIM_LOWER,
	// Waiting to finish a lower anim holdtime
	TID_ANIM_BOTH,
	// Waiting to finish lower and upper anim holdtimes or normal md3 animating
	TID_MOVE_NAV,
	// Trying to get to a navgoal or For ET_MOVERS
	TID_ANGLE_FACE,
	// Turning to an angle or facing
	TID_BSTATE,
	// Waiting for a certain b_state to finish
	TID_LOCATION,
	// Waiting for ent to enter a specific trigger_location
	//	TID_MISSIONSTATUS,	// Waiting for player to finish reading MISSION STATUS SCREEN
	TID_RESIZE,
	// Waiting for clear bbox to inflate size
	TID_SHOOT,
	// Waiting for fire event
	NUM_TIDS,
	// for def of taskID array
};
// --- #define SETANIM_BLEND_DEFAULT: bg_public.h:339
constexpr auto SETANIM_BLEND_DEFAULT = 100;
// --- #define FORCE_LEVEL_4: wp_saber.h:261
#define	FORCE_LEVEL_4 (FORCE_LEVEL_3+1)
// --- #define FORCE_LEVEL_5: wp_saber.h:262
#define	FORCE_LEVEL_5 (FORCE_LEVEL_4+1)
// --- #define SABERBLASTER_IMPALE_STAB_SPEED: bg_panimate.cpp:65
#define SABERBLASTER_IMPALE_STAB_SPEED	1.75f
// --- #define SABERBLASTER_SABER_ANIM_SPEED: bg_panimate.cpp:62
#define SABERBLASTER_SABER_ANIM_SPEED	1.3f
// --- #define WALL_RUN_ANIM_SCALE: bg_public.h:33
#define WALL_RUN_ANIM_SCALE	0.75f
// --- #define BUTTON_BLOCK: q_shared.h:2891
constexpr auto BUTTON_BLOCK = 16384; //+button14;
// --- #define EF_FORCE_DRAINED: bg_public.h:421
constexpr auto EF_FORCE_DRAINED = 0x40000000; // Force drained effect;
// --- #define EF_LOCKED_TO_WEAPON: bg_public.h:403
constexpr auto EF_LOCKED_TO_WEAPON = 0x00040000;
// --- #define FL_SHIELDED: g_local.h:64
#define	FL_SHIELDED				0x00000001	// protected from all damage except lightsabers
// --- #define NPCAI_BURST_WEAPON: b_public.h:36
#define NPCAI_BURST_WEAPON		0x00000002
// --- #define PMF_TIME_KNOCKBACK: bg_public.h:259
constexpr auto PMF_TIME_KNOCKBACK = 1 << 6; //64		// pm_time is an air-accelerate only time;
// --- #define PMF_TIME_LAND: bg_public.h:258
constexpr auto PMF_TIME_LAND = 1 << 5; //32		// pm_time is time before rejump;
// --- #define PMF_TIME_NOFRICTION: bg_public.h:260
constexpr auto PMF_TIME_NOFRICTION = 1 << 7; //128		// pm_time is a no-friction time;
// --- #define PMF_TIME_WATERJUMP: bg_public.h:261
constexpr auto PMF_TIME_WATERJUMP = 1 << 8; //256		// pm_time is waterjump;
// --- #define PMF_ALL_TIMES: bg_public.h:284
#define	PMF_ALL_TIMES	(PMF_TIME_WATERJUMP|PMF_TIME_LAND|PMF_TIME_KNOCKBACK|PMF_TIME_NOFRICTION)
// --- #define SCF_FORCED_MARCH: b_public.h:89
#define	SCF_FORCED_MARCH	0x00010000	//NPC that the player must aim at to make him walk
// --- #define SEF_HITWALL: wp_saber.h:33
constexpr auto SEF_HITWALL = 0x4; //Hit a wall;
// --- enum mit FACTION_NEUTRAL: teams.h:44-54
using faction_t = enum faction_t //# team_e
{
	FACTION_SOLO,
	FACTION_LIGHT,
	FACTION_DARK,
	FACTION_NEUTRAL,
	FACTION_KOTOR,

	//# #eol
	TEAM_NUM_FACTIONS
};
// --- enum mit PW_CLOAKED: bg_public.h:454-477
using powerup_t = enum
{
	PW_DISINT_2,
	PW_MEDITATE,
	PW_BATTLESUIT,
	PW_STUNNED,
	PW_CLOAKED,
	PW_UNCLOAKING,
	PW_DISRUPTION,
	PW_GALAK_SHIELD,
	PW_SEEKER,
	PW_SHOCKED,
	//electricity effect
	PW_DRAINED,
	//drain effect
	PW_FORCE_REPULSE,
	//ghost
	PW_INVINCIBLE,
	PW_FORCE_PUSH,
	PW_FORCE_PUSH_RHAND,
	PW_FORCE_PROJECTILE,

	PW_NUM_POWERUPS
};
// --- enum mit useF_emplaced_gun_use: g_functions.h:392-475
using useFunc_t = enum useFunc_t
{
	useF_NULL = 0,
	//
	useF_funcBBrushUse,
	useF_misc_model_use,
	useF_Use_Item,
	useF_Use_Shooter,
	useF_GoExplodeDeath,
	useF_Use_BinaryMover,
	useF_use_wall,
	useF_Use_Target_Give,
	useF_Use_Target_Delay,
	useF_Use_Target_Score,
	useF_Use_Target_Print,
	useF_Use_Target_Speaker,
	useF_target_laser_use,
	useF_target_relay_use,
	useF_target_kill_use,
	useF_target_counter_use,
	useF_target_random_use,
	useF_target_scriptrunner_use,
	useF_target_gravity_change_use,
	useF_target_friction_change_use,
	useF_target_teleporter_use,
	useF_Use_Multi,
	useF_Use_target_push,
	useF_hurt_use,
	useF_func_timer_use,
	useF_trigger_entdist_use,
	useF_func_usable_use,
	useF_target_activate_use,
	useF_target_deactivate_use,
	useF_NPC_Use,
	useF_NPC_Spawn,
	useF_misc_dlight_use,
	useF_health_use,
	useF_ammo_use,
	useF_mega_ammo_use,
	useF_target_level_change_use,
	useF_target_change_parm_use,
	useF_crew_beam_in_use,
	useF_turret_base_use,
	useF_laser_arm_use,
	useF_func_static_use,
	useF_target_play_music_use,
	useF_misc_model_useup,
	useF_misc_portal_use,
	useF_target_autosave_use,
	useF_switch_models,
	useF_misc_replicator_item_spawn,
	useF_misc_replicator_item_remove,
	useF_target_secret_use,
	useF_func_bobbing_use,
	useF_func_rotating_use,
	useF_fx_runner_use,
	useF_funcGlassUse,
	useF_TrainUse,
	useF_misc_trip_mine_activate,
	useF_emplaced_gun_use,
	useF_shield_power_converter_use,
	useF_ammo_power_converter_use,
	useF_bomb_planted_use,
	useF_beacon_use,
	useF_security_panel_use,
	useF_ion_cannon_use,
	useF_camera_use,
	useF_fx_explosion_trail_use,
	useF_fx_target_beam_use,
	useF_sentry_use,
	useF_spotlight_use,
	useF_misc_atst_use,
	useF_panel_turret_use,
	useF_welder_use,
	useF_jabba_cam_use,
	useF_misc_use,
	useF_pas_use,
	useF_item_spawn_use,
	useF_NPC_VehicleSpawnUse,
	useF_misc_weapon_shooter_use,
	useF_eweb_use,
	useF_TieFighterUse,
	useF_radar_icon_use,
};
// --- #define SCF_ALT_FIRE: b_public.h:78
#define	SCF_ALT_FIRE		0x00000040	//Force to use alt-fire when firing
// --- Namen der Aufzaehlung mit CLASS_NONE: teams.h:123-227
static const struct { const char* name; int wert; } kKlassenNamen[] = {
	{"CLASS_NONE", CLASS_NONE},
	{"CLASS_ATST", CLASS_ATST},
	{"CLASS_BARTENDER", CLASS_BARTENDER},
	{"CLASS_BESPIN_COP", CLASS_BESPIN_COP},
	{"CLASS_CLAW", CLASS_CLAW},
	{"CLASS_COMMANDO", CLASS_COMMANDO},
	{"CLASS_DESANN", CLASS_DESANN},
	{"CLASS_FISH", CLASS_FISH},
	{"CLASS_FLIER2", CLASS_FLIER2},
	{"CLASS_GALAK", CLASS_GALAK},
	{"CLASS_GLIDER", CLASS_GLIDER},
	{"CLASS_GONK", CLASS_GONK},
	{"CLASS_GRAN", CLASS_GRAN},
	{"CLASS_HOWLER", CLASS_HOWLER},
	{"CLASS_RANCOR", CLASS_RANCOR},
	{"CLASS_SAND_CREATURE", CLASS_SAND_CREATURE},
	{"CLASS_WAMPA", CLASS_WAMPA},
	{"CLASS_IMPERIAL", CLASS_IMPERIAL},
	{"CLASS_IMPWORKER", CLASS_IMPWORKER},
	{"CLASS_INTERROGATOR", CLASS_INTERROGATOR},
	{"CLASS_JAN", CLASS_JAN},
	{"CLASS_JEDI", CLASS_JEDI},
	{"CLASS_KYLE", CLASS_KYLE},
	{"CLASS_LANDO", CLASS_LANDO},
	{"CLASS_LIZARD", CLASS_LIZARD},
	{"CLASS_LUKE", CLASS_LUKE},
	{"CLASS_MARK1", CLASS_MARK1},
	{"CLASS_MARK2", CLASS_MARK2},
	{"CLASS_GALAKMECH", CLASS_GALAKMECH},
	{"CLASS_MINEMONSTER", CLASS_MINEMONSTER},
	{"CLASS_MONMOTHA", CLASS_MONMOTHA},
	{"CLASS_MORGANKATARN", CLASS_MORGANKATARN},
	{"CLASS_MOUSE", CLASS_MOUSE},
	{"CLASS_MURJJ", CLASS_MURJJ},
	{"CLASS_PRISONER", CLASS_PRISONER},
	{"CLASS_PROBE", CLASS_PROBE},
	{"CLASS_PROTOCOL", CLASS_PROTOCOL},
	{"CLASS_R2D2", CLASS_R2D2},
	{"CLASS_R5D2", CLASS_R5D2},
	{"CLASS_REBEL", CLASS_REBEL},
	{"CLASS_REBORN", CLASS_REBORN},
	{"CLASS_REELO", CLASS_REELO},
	{"CLASS_REMOTE", CLASS_REMOTE},
	{"CLASS_RODIAN", CLASS_RODIAN},
	{"CLASS_SEEKER", CLASS_SEEKER},
	{"CLASS_SENTRY", CLASS_SENTRY},
	{"CLASS_SHADOWTROOPER", CLASS_SHADOWTROOPER},
	{"CLASS_SABOTEUR", CLASS_SABOTEUR},
	{"CLASS_STORMTROOPER", CLASS_STORMTROOPER},
	{"CLASS_SWAMP", CLASS_SWAMP},
	{"CLASS_SWAMPTROOPER", CLASS_SWAMPTROOPER},
	{"CLASS_NOGHRI", CLASS_NOGHRI},
	{"CLASS_TAVION", CLASS_TAVION},
	{"CLASS_ALORA", CLASS_ALORA},
	{"CLASS_TRANDOSHAN", CLASS_TRANDOSHAN},
	{"CLASS_UGNAUGHT", CLASS_UGNAUGHT},
	{"CLASS_JAWA", CLASS_JAWA},
	{"CLASS_WEEQUAY", CLASS_WEEQUAY},
	{"CLASS_TUSKEN", CLASS_TUSKEN},
	{"CLASS_BOBAFETT", CLASS_BOBAFETT},
	{"CLASS_ROCKETTROOPER", CLASS_ROCKETTROOPER},
	{"CLASS_SABER_DROID", CLASS_SABER_DROID},
	{"CLASS_ASSASSIN_DROID", CLASS_ASSASSIN_DROID},
	{"CLASS_HAZARD_TROOPER", CLASS_HAZARD_TROOPER},
	{"CLASS_PLAYER", CLASS_PLAYER},
	{"CLASS_VEHICLE", CLASS_VEHICLE},
	{"CLASS_MANDALORIAN", CLASS_MANDALORIAN},
	{"CLASS_JANGO", CLASS_JANGO},
	{"CLASS_SBD", CLASS_SBD},
	{"CLASS_BATTLEDROID", CLASS_BATTLEDROID},
	{"CLASS_DROIDEKA", CLASS_DROIDEKA},
	{"CLASS_WOOKIE", CLASS_WOOKIE},
	{"CLASS_CLONETROOPER", CLASS_CLONETROOPER},
	{"CLASS_STORMCOMMANDO", CLASS_STORMCOMMANDO},
	{"CLASS_VADER", CLASS_VADER},
	{"CLASS_SITHLORD", CLASS_SITHLORD},
	{"CLASS_GALEN", CLASS_GALEN},
	{"CLASS_GUARD", CLASS_GUARD},
	{"CLASS_YODA", CLASS_YODA},
	{"CLASS_OBJECT", CLASS_OBJECT},
	{"CLASS_AHSOKA", CLASS_AHSOKA},
	{"CLASS_JANGODUAL", CLASS_JANGODUAL},
	{"CLASS_BOC", CLASS_BOC},
	{"CLASS_PROJECTION", CLASS_PROJECTION},
	{"CLASS_JEDIMASTER", CLASS_JEDIMASTER},
	{"CLASS_GROGU", CLASS_GROGU},
	{"CLASS_CALONORD", CLASS_CALONORD},
	{"CLASS_NUM_CLASSES", CLASS_NUM_CLASSES},
};
// --- Namen der Aufzaehlung mit CS_DEFAULT: teams.h:56-85
static const struct { const char* name; int wert; } kAnimStilNamen[] = {
	{"CS_DEFAULT", CS_DEFAULT},
	{"CS_ANAKIN", CS_ANAKIN},
	{"CS_BATTLEDROID", CS_BATTLEDROID},
	{"CS_BENKENOBI", CS_BENKENOBI},
	{"CS_CAL_KESTIS", CS_CAL_KESTIS},
	{"CS_CLONETROOPER", CS_CLONETROOPER},
	{"CS_DARKFORCES2", CS_DARKFORCES2},
	{"CS_COUNT_DOOKU", CS_COUNT_DOOKU},
	{"CS_GALEN_MAREK", CS_GALEN_MAREK},
	{"CS_QUI_GON_JINN", CS_QUI_GON_JINN},
	{"CS_GRIEVOUS", CS_GRIEVOUS},
	{"CS_JANGO", CS_JANGO},
	{"CS_KOTOR", CS_KOTOR},
	{"CS_LUKE_SKYWALKER", CS_LUKE_SKYWALKER},
	{"CS_MACE_WINDU", CS_MACE_WINDU},
	{"CS_MAUL", CS_MAUL},
	{"CS_MOVIEDUELS", CS_MOVIEDUELS},
	{"CS_OBIWAN", CS_OBIWAN},
	{"CS_OBIWAN_EP3", CS_OBIWAN_EP3},
	{"CS_PALPATINE", CS_PALPATINE},
	{"CS_REBELS", CS_REBELS},
	{"CS_KYLO_REN", CS_KYLO_REN},
	{"CS_REY", CS_REY},
	{"CS_VADER", CS_VADER},
	{"CS_YODA", CS_YODA},
	{"CS_NUM_ANIMATION_STYLES", CS_NUM_ANIMATION_STYLES},
};
// --- Namen der Aufzaehlung mit SABER_SINGLE: q_shared.h:837-904
static const struct { const char* name; int wert; } kSaberTypNamen[] = {
	{"SABER_NONE", SABER_NONE},
	{"SABER_SINGLE", SABER_SINGLE},
	{"SABER_STAFF", SABER_STAFF},
	{"SABER_DAGGER", SABER_DAGGER},
	{"SABER_BROAD", SABER_BROAD},
	{"SABER_PRONG", SABER_PRONG},
	{"SABER_ARC", SABER_ARC},
	{"SABER_SAI", SABER_SAI},
	{"SABER_CLAW", SABER_CLAW},
	{"SABER_LANCE", SABER_LANCE},
	{"SABER_STAR", SABER_STAR},
	{"SABER_TRIDENT", SABER_TRIDENT},
	{"SABER_SITH_SWORD", SABER_SITH_SWORD},
	{"SABER_SINGLE_ANAKIN", SABER_SINGLE_ANAKIN},
	{"SABER_SINGLE_KENOBI", SABER_SINGLE_KENOBI},
	{"SABER_SINGLE_KESTIS", SABER_SINGLE_KESTIS},
	{"SABER_SINGLE_DARKFORCES", SABER_SINGLE_DARKFORCES},
	{"SABER_SINGLE_DOOKU", SABER_SINGLE_DOOKU},
	{"SABER_SINGLE_GALEN", SABER_SINGLE_GALEN},
	{"SABER_SINGLE_QUIGON", SABER_SINGLE_QUIGON},
	{"SABER_DUAL_GRIE", SABER_DUAL_GRIE},
	{"SABER_DUAL_GRIE4", SABER_DUAL_GRIE4},
	{"SABER_SINGLE_KOTOR", SABER_SINGLE_KOTOR},
	{"SABER_SINGLE_LUKE", SABER_SINGLE_LUKE},
	{"SABER_SINGLE_WINDU", SABER_SINGLE_WINDU},
	{"SABER_SINGLE_MAUL", SABER_SINGLE_MAUL},
	{"SABER_STAFF_MAUL", SABER_STAFF_MAUL},
	{"SABER_SINGLE_MOVIEDUELS", SABER_SINGLE_MOVIEDUELS},
	{"SABER_SINGLE_OBIWAN", SABER_SINGLE_OBIWAN},
	{"SABER_SINGLE_PALP", SABER_SINGLE_PALP},
	{"SABER_SINGLE_KYLO_REN", SABER_SINGLE_KYLO_REN},
	{"SABER_SINGLE_REY", SABER_SINGLE_REY},
	{"SABER_SINGLE_VADER", SABER_SINGLE_VADER},
	{"SABER_SINGLE_YODA", SABER_SINGLE_YODA},
	{"SABER_SINGLE_BACKHAND", SABER_SINGLE_BACKHAND},
	{"SABER_SINGLE_ASBACKHAND", SABER_SINGLE_ASBACKHAND},
	{"SABER_STAFF_ELECTROSTAFF", SABER_STAFF_ELECTROSTAFF},
	{"SABER_SINGLE_CLASSIC", SABER_SINGLE_CLASSIC},
	{"SABER_UNSTABLE", SABER_UNSTABLE},
	{"SABER_STAFF_UNSTABLE", SABER_STAFF_UNSTABLE},
	{"SABER_THIN", SABER_THIN},
	{"SABER_STAFF_THIN", SABER_STAFF_THIN},
	{"SABER_SFX", SABER_SFX},
	{"SABER_STAFF_SFX", SABER_STAFF_SFX},
	{"SABER_CUSTOMSFX", SABER_CUSTOMSFX},
	{"SABER_BACKHAND", SABER_BACKHAND},
	{"SABER_YODA", SABER_YODA},
	{"SABER_DOOKU", SABER_DOOKU},
	{"SABER_PALP", SABER_PALP},
	{"SABER_ANAKIN", SABER_ANAKIN},
	{"SABER_GRIE", SABER_GRIE},
	{"SABER_GRIE4", SABER_GRIE4},
	{"SABER_OBIWAN", SABER_OBIWAN},
	{"SABER_ASBACKHAND", SABER_ASBACKHAND},
	{"SABER_ELECTROSTAFF", SABER_ELECTROSTAFF},
	{"SABER_WINDU", SABER_WINDU},
	{"SABER_VADER", SABER_VADER},
	{"SABER_KENOBI", SABER_KENOBI},
	{"SABER_REY", SABER_REY},
	{"NUM_SABERS", NUM_SABERS},
};
// --- #define SCF_FIRE_WEAPON: b_public.h:91
#define	SCF_FIRE_WEAPON		0x00040000	//NPC will fire his (her) weapon
// --- #define SFL_NO_PULL_ATTACK: q_shared.h:1086
constexpr auto SFL_NO_PULL_ATTACK = 1 << 10; //if set, cannot do pull+attack move (move not available in MP anyway);
// --- #define SFL_TWO_HANDED: q_shared.h:1074
constexpr auto SFL_TWO_HANDED = 1 << 4; //uses both hands;
// --- struct saber_moveData_t: wp_saber.h:610-622
using saber_moveData_t = struct saber_moveData_t
{
	const char* name;
	int animToUse;
	int startQuad;
	int endQuad;
	unsigned animSetFlags;
	int blend_time;
	int blocking;
	saberMoveName_t chain_idle; // What move to call if the attack button is not pressed at the end of this anim
	saberMoveName_t chain_attack; // What move to call if the attack button (and nothing else) is pressed
	int trailLength;
};
// --- struct animFlags_t: teams.h:87-114
typedef struct
{
	qboolean isDefault;
	qboolean isAnakin;
	qboolean isBattleDroid;
	qboolean isBenKenobi;
	qboolean isCalKestis;
	qboolean isCloneTrooper;
	qboolean isDarkForces2;
	qboolean isCountDooku;
	qboolean isGalenMarek;
	qboolean isQuiGonJinn;
	qboolean isGrievous;
	qboolean isJango;
	qboolean isKotor;
	qboolean isLukeSkywalker;
	qboolean isMaceWindu;
	qboolean isMaul;
	qboolean isMovieDuels;
	qboolean isObiWan;
	qboolean isObiWanEP3;
	qboolean isPalpatine;
	qboolean isRebels;
	qboolean isKyloRen;
	qboolean isRey;
	qboolean isVader;
	qboolean isYoda;
} animFlags_t;
// --- struct TorsoMapEntry: bg_panimate.cpp:7567-7575
struct TorsoMapEntry {
	int legsAnim;
	int torsoAnim;                    // -1 => don't set torso (saberMove-only)
	qboolean setSaberReady;           // set pm->ps->saberMove = LS_READY when matched
	qboolean saberReadyClientNonZero; // only set saberMove when clientNum != 0
	qboolean requireNoWeaponBusy;     // only apply when weaponBusy == qfalse
	qboolean onlyForLightsaber;       // true => apply only when called from lightsaber path
	int blendMs;                      // 0 = default; >0 passed as extra PM_SetAnim blend/time param
};
#endif
#ifdef KAMPF_SCHEIBE_TEIL_B   // Tabellen und Funktionen - nach der Umgebung
// --- Vorausdeklarationen der geschnittenen Funktionen
// bg_pmove.cpp:253
static animFlags_t PM_Animationstyletable(const pmove_t* pm);
// bg_pmove.cpp:29356
static void PM_WeaponLightsaber(void);
// bg_pmove.cpp:22823
void PM_SetSaberMove(saberMoveName_t new_move);
// bg_pmove.cpp:22547
static int PM_ApplySaberAnimOverride(int anim, saberMoveName_t new_move, const animFlags_t flags);
// bg_panimate.cpp:5908
saberMoveName_t PM_SaberAnimTransitionMove(const saberMoveName_t curmove, const saberMoveName_t newmove);
// bg_panimate.cpp:2978
qboolean PM_SaberKataDone(const int curmove = LS_NONE, const int newmove = LS_NONE);
// bg_pmove.cpp:19035
int PM_ReadyPoseForSaberAnimLevel(void);
// bg_pmove.cpp:27325
static void PM_CheckClearSaberBlock();
// bg_pmove.cpp:26316
static qboolean PM_CheckAltKickAttack();
// bg_pmove.cpp:22232
static qboolean PM_CanDoDualDoubleAttacks();
// bg_panimate.cpp:3521
qboolean PM_InSecondaryStyle();
// bg_pmove.cpp:34938
void PM_SaberFakeFlagUpdate(const int new_move);
// bg_pmove.cpp:34951
void PM_SaberPerfectBlockUpdate(const int new_move);
// bg_pmove.cpp:305
qboolean PM_ControlledByPlayer();
// bg_panimate.cpp:2379
qboolean PM_SaberInReflect(const int move);
// bg_panimate.cpp:2232
qboolean PM_SaberInReturn(const int move);
// bg_panimate.cpp:2223
qboolean PM_SaberInStart(const int move);
// bg_panimate.cpp:2214
qboolean PM_SaberInTransition(const int move);
// bg_panimate.cpp:2308
qboolean PM_SaberInBounce(const int move);
// bg_panimate.cpp:2321
qboolean PM_SaberInBrokenParry(const int move);
// bg_panimate.cpp:2343
qboolean PM_SaberInParry(const int move);
// bg_panimate.cpp:2359
qboolean PM_SaberInKnockaway(const int move);
// bg_panimate.cpp:1771
qboolean PM_SaberInIdle(const int move);
// bg_panimate.cpp:2388
qboolean PM_SaberInSpecial(const int move);
// bg_panimate.cpp:2108
qboolean PM_SaberInAttack(const int move);
// bg_panimate.cpp:1836
qboolean PM_SaberInSpecialAttack(const int anim);
// bg_pmove.cpp:10998
qboolean PM_SpinningSaberAnim(const int anim);
// bg_panimate.cpp:2472
qboolean PM_KickMove(const int move);
// bg_panimate.cpp:7335
void PM_SetAnim(const pmove_t* pm, int set_anim_parts, int anim, int set_anim_flags, int blend_time = SETANIM_BLEND_DEFAULT);
// bg_pmove.cpp:24429
static saberMoveName_t PM_NPCSaberAttackFromBlock(const int quad);
// bg_pmove.cpp:24519
saberMoveName_t PM_NPCSaberAttackFromQuad(const int quad);
// bg_panimate.cpp:5302
saberMoveName_t PM_SaberAttackForMovement(const int forwardmove, const int rightmove, const int curmove);
// bg_pmove.cpp:17745
static int PM_ReadyPoseForSaberAnimLevelNPC(void);
// bg_pmove.cpp:19468
int PM_ReadyPoseForSaberAnimLevelAMD(void);
// bg_pmove.cpp:17541
static int PM_ReadyPoseForSaberAnimLevelDucked(void);
// wp_saberLoad.cpp:562
qboolean WP_SaberStyleValidForSaber(const gentity_t* ent, const int saberAnimLevel);
// wp_saberLoad.cpp:494
qboolean WP_UseFirstValidSaberStyle(const gentity_t* ent, int* saberAnimLevel);
// bg_pmove.cpp:28393
int PM_ReturnforQuad(const int quad);
// bg_panimate.cpp:2969
static int PM_SaberAttackChainAngle(const int move1, const int move2);
// bg_panimate.cpp:2205
qboolean PM_SaberInAttackPure(const int move);
// bg_panimate.cpp:14122
qboolean PM_InCartwheel(const int anim);
// bg_pmove.cpp:9768
qboolean PM_InRoll(const playerState_t* ps);
// bg_pmove.cpp:10114
qboolean PM_DodgeAnim(const int anim);
// bg_panimate.cpp:14905
qboolean PM_SuperBreakLoseAnim(const int anim);
// bg_panimate.cpp:14933
qboolean PM_SuperBreakWinAnim(const int anim);
// bg_pmove.cpp:10027
qboolean PM_PainAnim(const int anim);
// bg_panimate.cpp:14863
qboolean PM_LockedAnim(const int anim);
// bg_pmove.cpp:8540
qboolean PM_InKnockDown(const playerState_t* ps);
// bg_pmove.cpp:10293
qboolean PM_JumpingAnim(const int anim);
// bg_panimate.cpp:14603
qboolean PM_KickingAnim(const int anim);
// bg_pmove.cpp:10364
qboolean PM_FlippingAnim(const int anim);
// bg_pmove.cpp:1213
qboolean PM_InSpecialJump(const int anim);
// bg_pmove.cpp:8953
qboolean PM_InKnockDownOnGround(playerState_t* ps);
// bg_pmove.cpp:11273
qboolean PM_InSlopeAnim(const int anim);
// bg_pmove.cpp:8203
qboolean PM_ForceAnim(const int anim);
// bg_pmove.cpp:8312
qboolean PM_SaberInMassiveBounce(const int move);
// bg_pmove.cpp:10532
qboolean PM_RunningAnim(const int anim);
// bg_pmove.cpp:11353
qboolean PM_SaberStanceAnim(const int anim);
// AI_Jedi.cpp:9716
qboolean Jedi_StabDownWanted(gentity_t* self);
// bg_panimate.cpp:4816
qboolean PM_NPCRandomDFAAllowed();
// bg_pmove.cpp:1199
static qboolean PM_InBackFlip(const int anim);
// bg_pmove.cpp:1087
qboolean PM_InReboundHold(const int anim);
// bg_pmove.cpp:1073
qboolean PM_InReboundJump(const int anim);
// bg_pmove.cpp:1101
static qboolean PM_InReboundRelease(const int anim);
// wp_saber.cpp:7742
qboolean G_TryingSpecial(const usercmd_t* cmd);
// bg_panimate.cpp:14587
qboolean PM_InAirKickingAnim(const int anim);
// wp_saber.cpp:7891
void G_DrainPowerForSpecialMove(const gentity_t* self, forcePowers_t fp, int cost, qboolean kata_move = qfalse);
// bg_pmove.cpp:10096
qboolean PM_DodgeHoldAnim(const int anim);
// wp_saber.cpp:7870
qboolean G_EnoughPowerForSpecialMove(int force_power, int cost, qboolean kata_move = qfalse, qboolean play_sound = qtrue);
// bg_panimate.cpp:7313
static int PM_MoveAnimFallback(const gentity_t* ent, const int anim);
// bg_panimate.cpp:2861
saberMoveName_t PM_AttackMoveForQuad(const int quad);
// bg_panimate.cpp:5275
static saberMoveName_t PM_CheckPlayerAttackFromParry(const int curmove);
// bg_pmove.cpp:10265
qboolean PM_ForceJumpingAnim(const int anim);
// bg_pmove.cpp:9738
qboolean PM_InRollIgnoreTimer(const playerState_t* ps);
// bg_pmove.cpp:8480
qboolean PM_InGetUp(const playerState_t* ps);
// bg_panimate.cpp:6353
void PM_SetLegsAnimTimer(gentity_t* ent, int* legs_anim_timer, const int time);
// bg_panimate.cpp:6390
void PM_SetTorsoAnimTimer(gentity_t* ent, int* torso_anim_timer, const int time);
// bg_panimate.cpp:4860
saberMoveName_t PM_SaberBackflipAttackMove();
// wp_saber.cpp:7703
qboolean G_TryingCartwheel(const gentity_t* self, const usercmd_t* cmd);
// bg_panimate.cpp:3145
static saberMoveName_t PM_PickBackStab();
// bg_panimate.cpp:3095
static qboolean PM_CheckEnemyInBack(const float back_check_dist);
// bg_panimate.cpp:4203
qboolean PM_Can_Do_Kill_Lunge_back(void);
// bg_panimate.cpp:4141
qboolean PM_Can_Do_Kill_Lunge(void);
// bg_panimate.cpp:4896
qboolean PM_CheckBackflipAttackMove();
// bg_panimate.cpp:3910
saberMoveName_t PM_SaberJumpForwardAttackMove();
// bg_pmove.cpp:17662
static qboolean PM_EnemyInFrontCloseRange(void);
// bg_panimate.cpp:3193
static saberMoveName_t PM_CheckStabDown();
// bg_panimate.cpp:3538
saberMoveName_t PM_SaberLungeAttackMove(const qboolean fallback_to_normal_lunge);
// bg_panimate.cpp:4553
saberMoveName_t PM_SaberFlipOverAttackMove();
// bg_panimate.cpp:4674
qboolean PM_CheckFlipOverAttackMove(const qboolean check_enemy);
// bg_panimate.cpp:3992
saberMoveName_t PM_NPC_Force_Leap_Attack();
// bg_panimate.cpp:3307
saberMoveName_t PM_AttackForEnemyPos(const qboolean allow_fb, const qboolean allow_stab_down);
// bg_panimate.cpp:3655
qboolean PM_CheckLungeAttackMove();
// bg_panimate.cpp:4264
static qboolean PM_CheckJumpForwardAttackMove();
// bg_panimate.cpp:6850
void PM_SetAnimFinal(int* torso_anim, int* legs_anim, int set_anim_parts, int anim, int set_anim_flags, int* torso_anim_timer, int* legs_anim_timer, gentity_t* gent, int blend_time = SETANIM_BLEND_DEFAULT);
// bg_pmove.cpp:324
qboolean BG_AllowThirdPersonSpecialMove(const playerState_t* ps);
// bg_panimate.cpp:6824
static bool PM_AnimSpeedUnchanged(const float playing, const float wanted);
// bg_panimate.cpp:4802
static qboolean PM_SmartDFAOn();
// bg_pmove.cpp:26470
qboolean PM_Can_Do_Kill_Move();
// NPC_senses.cpp:118
qboolean InFront(vec3_t spot, vec3_t from, vec3_t fromAngles, float threshHold = 0.0f);
// bg_panimate.cpp:2291
qboolean PM_SaberInTransitionAny(const int move);
// bg_panimate.cpp:6789
float pm_get_time_scale_mod(const gentity_t* gent);
// wp_saber.cpp:7622
qboolean G_TryingKataAttack(const usercmd_t* cmd);
// bg_pmove.cpp:9979
qboolean PM_CrouchAnim(const int anim);
// bg_pmove.cpp:8511
qboolean PM_InGetUpNoRoll(const playerState_t* ps);
// bg_pmove.cpp:8450
qboolean PM_InForceGetUp(const playerState_t* ps);
// wp_saber.cpp:7832
qboolean G_TryingLungeAttack(const gentity_t* self, const usercmd_t* cmd);
// wp_saber.cpp:7792
qboolean G_TryingJumpForwardAttack(const gentity_t* self, const usercmd_t* cmd);
// bg_pmove.cpp:10434
qboolean PM_WalkingAnim(const int anim);
// bg_panimate.cpp:6336
int PM_AnimLength(const int index, const animNumber_t anim);
// bg_panimate.cpp:6438
void PM_SaberStartTransAnim(const int saberAnimLevel, const int anim_in, float* animSpeed, const gentity_t* gent, const int fatigued);
// bg_panimate.cpp:1370
int PM_StyleSaberAnimToBase(const int anim);
// bg_panimate.cpp:1803
qboolean PM_BounceAnim(const int anim);
// bg_panimate.cpp:1820
qboolean PM_SaberReturnAnim(const int anim_in);
// bg_pmove.cpp:33691
static void PM_DropTimers();
// NPC_combat.cpp:1861
void WeaponThink();
// NPC_combat.cpp:1746
static void ShootThink();
// bg_panimate.cpp:10102
void PM_TorsoAnimation();
// bg_panimate.cpp:8265
static void PM_TorsoAnimLightsaber();
// bg_panimate.cpp:8246
static void PM_TorsoAnimFromLegs(pmove_t* pm, qboolean weaponBusy);
// bg_panimate.cpp:8240
static void PM_TorsoAnimLightsaberFromLegs(pmove_t* pm);
// bg_panimate.cpp:8173
static void PM_HoldTorsoAimPose(pmove_t* pm, const int anim);
// bg_pmove.cpp:31527
qboolean PM_DroidMelee(const int npc_class);
// bg_pmove.cpp:10968
qboolean PM_SwimmingAnim(const int anim);
// wp_saber.cpp:5266
qboolean G_InCinematicSaberAnim(const gentity_t* self);
// AI_Character.cpp:72
qboolean droideka_npc(const gentity_t* ent);
// bg_panimate.cpp:9972
static qboolean PM_IsPistoleer();
// wp_saber.cpp:17174
qboolean IsSurrendering(const gentity_t* self);
// bg_panimate.cpp:10043
static void PM_HandleGunnerAim(qboolean is_walking_and_blocking);
// bg_pmove.cpp:10338
qboolean PM_LandingAnim(const int anim);
// bg_panimate.cpp:10071
void PM_RemoveGunnerAimFlag(qboolean removeFlag);
// NPC_combat.cpp:2161
int NPC_AttackDebounceForWeapon();
// bg_panimate.cpp:154
static animFlags_t PA_Animationstyletable(const pmove_t* pm);
// bg_panimate.cpp:14151
qboolean PM_StandingAnim(const int anim);
// NPC_combat.cpp:1683
void NPC_ApplyWeaponFireDelay();
// bg_panimate.cpp:15391
qboolean BG_FullBodyEmoteAnim(const int anim);
// bg_panimate.cpp:10007
static qboolean PM_CanAimGun();
// bg_panimate.cpp:8185
static void PM_ApplyTorsoMap(pmove_t* pm, qboolean weaponBusy, qboolean setSaberReadyOverride);
// NPC.cpp:3085
void NPC_SetAnim(gentity_t* ent, int set_anim_parts, int anim, int set_anim_flags, int i_blend = SETANIM_BLEND_DEFAULT);
// bg_panimate.cpp:14009
static qboolean BG_InSpecialDeathAnim(const int anim);
// bg_panimate.cpp:14029
qboolean BG_InDeathAnim(const int anim);
// g_active.cpp:447 (Rumpf in der Umgebung)
qboolean G_ControlledByPlayer(const gentity_t* self);
// bg_pmove.cpp:298 (Rumpf in der Umgebung)
static Vehicle_t* PM_RidingVehicle();
// bg_pmove.cpp:335 (Rumpf in der Umgebung)
void PM_AddEvent(const int new_event);
// wp_saber.cpp:43274 (Rumpf in der Umgebung)
qboolean PlayerAffectedByStasis();
// bg_pmove.cpp:28365 (Rumpf in der Umgebung)
static qboolean PM_NPCCheckAttackRoll();
// bg_pmove.cpp:26451 (Rumpf in der Umgebung)
static qboolean PM_CanDoRollStab();
// bg_panimate.cpp:4828 (Rumpf in der Umgebung)
saberMoveName_t PM_NPCSmartDFAMove();
// bg_pmove.cpp:22262 (Rumpf in der Umgebung)
void PM_SetJumped(const float height, const qboolean force);
// bg_pmove.cpp:26406 (Rumpf in der Umgebung)
static qboolean PM_CanDoKata();
// bg_pmove.cpp:26328 (Rumpf in der Umgebung)
static qboolean PM_CheckUpsideDownAttack();
// bg_pmove.cpp:26486 (Rumpf in der Umgebung)
static void PM_SaberDroidWeapon();
// bg_pmove.cpp:28617 (Rumpf in der Umgebung)
saberMoveName_t PM_DoAI_Fake(const int curmove);
// bg_pmove.cpp:28502 (Rumpf in der Umgebung)
static saberMoveName_t PM_DoFake(const int curmove);
// bg_pmove.cpp:21983 (Rumpf in der Umgebung)
int PM_BlockingPoseForSaberAnimLevelDualMD();
// bg_pmove.cpp:22110 (Rumpf in der Umgebung)
int PM_BlockingPoseForSaberAnimLevelStaffMD(void);
// bg_pmove.cpp:21837 (Rumpf in der Umgebung)
int PM_BlockingPoseForSaberAnimLevelSingleMD(void);
// bg_pmove.cpp:21262 (Rumpf in der Umgebung)
int PM_BlockingPoseForSaberAnimLevelStaffAMD(void);
// bg_pmove.cpp:20596 (Rumpf in der Umgebung)
int PM_BlockingPoseForSaberAnimLevelDualAMD();
// bg_pmove.cpp:19530 (Rumpf in der Umgebung)
int PM_BlockingPoseForSaberAnimLevelSingleAMD(void);
// bg_panimate.cpp:5150 (Rumpf in der Umgebung)
saberMoveName_t PM_CheckPullAttack();
// bg_pmove.cpp:27102 (Rumpf in der Umgebung)
static void PM_MeleeMoveForConditions();
// bg_pmove.cpp:26646 (Rumpf in der Umgebung)
static void PM_CheckKick();
// bg_pmove.cpp:25549 (Rumpf in der Umgebung)
static qboolean PM_SaberLocked();
// bg_pmove.cpp:29008 (Rumpf in der Umgebung)
static void PM_KataAnimationStyle(void);
// bg_pmove.cpp:17033 (Rumpf in der Umgebung)
static void PM_FinishWeaponChange();
// bg_pmove.cpp:27360 (Rumpf in der Umgebung)
static qboolean PM_SaberBlocking();
// bg_panimate.cpp:6286 (Rumpf in der Umgebung)
qboolean PM_HasAnimation(const gentity_t* ent, const int animation);
// wp_saber.cpp:977 (Rumpf in der Umgebung)
qboolean SaberStaffWeapon(const gentity_t* ent);
// g_client.cpp:2414 (Rumpf in der Umgebung)
void G_RemoveHolsterModels(gentity_t* ent);
// wp_saber.cpp:1005 (Rumpf in der Umgebung)
qboolean DarthMaulHolster(const gentity_t* ent);
// wp_saber.cpp:45709 (Rumpf in der Umgebung)
void WP_ForcePowerDrain(const gentity_t* self, const forcePowers_t force_power, const int override_amt);
// wp_saber.cpp:2008 (Rumpf in der Umgebung)
void WP_SaberSwingSound(const gentity_t* ent, const int saberNum, const swingType_t swing_type);
// wp_saberblocking.cpp:949 (Rumpf in der Umgebung)
qboolean WP_SaberAIFeintWanted(gentity_t* npc);
// wp_saberblocking.cpp:1401 (Rumpf in der Umgebung)
void WP_SaberAIAdaptRecord(const gentity_t* ent, const int move);
// bg_pmove.cpp:22358 (Rumpf in der Umgebung)
static void PM_SaberFatigue(playerState_t* ps, const int new_move);
// bg_pmove.cpp:22413 (Rumpf in der Umgebung)
static void PM_NPCFatigue(playerState_t* ps, const int new_move);
// wp_saber.cpp:25744 (Rumpf in der Umgebung)
qboolean G_CheckEnemyPresence(const gentity_t* ent, int dir, float radius, float tolerance = 0.75f);
// wp_saber.cpp:845 (Rumpf in der Umgebung)
void WP_SaberAddG2SaberModels(gentity_t* ent, int specific_saber_num = -1);
// bg_pmove.cpp:16780 (Rumpf in der Umgebung)
static void PM_BeginWeaponChange(const int weapon);
// AI_Jedi.cpp:9858 (Rumpf in der Umgebung)
qboolean Jedi_DFAWanted(gentity_t* self);
// G_Timer.cpp:357 (Rumpf in der Umgebung)
qboolean TIMER_Done(const gentity_t* ent, const char* identifier);
// G_Timer.cpp:321 (Rumpf in der Umgebung)
void TIMER_Set(const gentity_t* ent, const char* identifier, const int duration);
// Q3_Interface.cpp:815 (Rumpf in der Umgebung)
qboolean Q3_TaskIDPending(const gentity_t* ent, const taskID_t taskType);
// Q3_Interface.cpp:840 (Rumpf in der Umgebung)
void Q3_TaskIDComplete(gentity_t* ent, const taskID_t taskType);
// g_utils.cpp:297 (Rumpf in der Umgebung)
void G_SoundOnEnt(const gentity_t* ent, const soundChannel_t channel, const char* sound_path);
// Q3_Interface.cpp:805 (Rumpf in der Umgebung)
void Q3_TaskIDClear(int* taskID);
// g_items.cpp:247 (Rumpf in der Umgebung)
void Add_Ammo(const gentity_t* ent, const int weapon, const int count);
// AI_AssassinDroid.cpp:45 (Rumpf in der Umgebung)
void BubbleShield_TurnOn();
// g_vehicles.cpp:117 (Rumpf in der Umgebung)
Vehicle_t* G_IsRidingVehicle(const gentity_t* pEnt);
// bg_panimate.cpp:7411 (Rumpf in der Umgebung)
static bool TorsoAgainstWindTest(gentity_t* ent);
// --- Tabelle saberMoveData: bg_panimate.cpp:211-536
saber_moveData_t saberMoveData[LS_MOVE_MAX] = {
	//							NB:randomized
	// name			anim(do all styles?)startQ	endQ	setanimflag		blend,	blocking	chain_idle		chain_attack	trailLen
	{ "None", BOTH_STAND1, Q_R, Q_R, AFLAG_IDLE, 350, BLK_NO, LS_NONE, LS_NONE, 0 }, // LS_NONE		= 0,

	// General movements with saber
	{ "Ready", BOTH_STAND2, Q_R, Q_R, AFLAG_IDLE, 350, BLK_WIDE, LS_READY, LS_S_R2L, 0 }, // LS_READY,
	{ "Draw", BOTH_STAND1TO2, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW,
	{ "Draw_YODA", BOTH_STAND1TO2_YODA, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_YODA,
	{ "Draw_VADER", BOTH_STAND1TO2_VADER, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_VADER,
	{ "Draw_GALEN", BOTH_STAND1TO2_GALEN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_GALEN,
	{ "Draw_MAUL", BOTH_STAND1TO2_MAUL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_MAUL,
	{ "Draw_DOOKU", BOTH_STAND1TO2_DOOKU, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_DOOKU,
	{ "Draw_PAL", BOTH_STAND1TO2_PAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_PAL,
	{ "Draw_GRIEV", BOTH_STAND1TO2_GRIEV, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_GRIEV,
	{ "Draw_CAL", BOTH_STAND1TO2_CAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_CAL,
	{ "Draw_REN", BOTH_STAND1TO2_REN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_DRAW_REN,
	{ "Putaway", BOTH_STAND2TO1, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY,
	{ "Putaway_VADER", BOTH_STAND2TO1_VADER, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_VADER,
	{ "Putaway_GALEN", BOTH_STAND2TO1_GALEN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_GALEN,
	{ "Putaway_MAUL", BOTH_STAND2TO1_MAUL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_MAUL,
	{ "Putaway_DOOKU", BOTH_STAND2TO1_DOOKU, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_DOOKU,
	{ "Putaway_PAL", BOTH_STAND2TO1_PAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_PAL,
	{ "Putaway_GRIEV", BOTH_STAND2TO1, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_GRIEV,
	{ "Putaway_CAL", BOTH_STAND2TO1_CAL, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_CAL,
	{ "Putaway_REN", BOTH_STAND2TO1_REN, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 },  // LS_PUTAWAY_REN,
	{ "Putaway_YODA", BOTH_STAND2TO1_YODA, Q_R, Q_R, AFLAG_FINISH, 350, BLK_NO, LS_READY, LS_S_R2L, 0 }, // LS_PUTAWAY_YODA,

	// Attacks
	//UL2LR
	{ "TL2BR Att", BOTH_A1_TL_BR, Q_TL, Q_BR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_TL2BR, LS_R_TL2BR, 200 }, // LS_A_TL2BR
	//SLASH LEFT
	{ "L2R Att", BOTH_A1__L__R, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_L2R, LS_R_L2R, 200 }, // LS_A_L2R
	//LL2UR
	{ "BL2TR Att", BOTH_A1_BL_TR, Q_BL, Q_TR, AFLAG_ACTIVE, 50, BLK_TIGHT, LS_R_BL2TR, LS_R_BL2TR, 200 }, // LS_A_BL2TR
	//LR2UL
	{ "BR2TL Att", BOTH_A1_BR_TL, Q_BR, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_BR2TL, LS_R_BR2TL, 200 }, // LS_A_BR2TL
	//SLASH RIGHT
	{ "R2L Att", BOTH_A1__R__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_R2L, LS_R_R2L, 200 }, // LS_A_R2L
	//UR2LL
	{ "TR2BL Att", BOTH_A1_TR_BL, Q_TR, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_TR2BL, LS_R_TR2BL, 200 }, // LS_A_TR2BL
	//SLASH DOWN
	{ "T2B Att", BOTH_A1_T__B_, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_R_T2B, LS_R_T2B, 200 }, // LS_A_T2B
	//special attacks
	{ "Back Stab", BOTH_A2_STABBACK1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_BACKSTAB
	{ "Back Att", BOTH_ATTACK_BACK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_BACK
	{ "CR Back Att", BOTH_CROUCHATTACKBACK1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_BACK_CR
	{ "RollStab", BOTH_ROLL_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_ROLL_STAB
	{ "Lunge Att", BOTH_LUNGE2_B__T_, Q_B, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_A_LUNGE
	{ "Jump Att", BOTH_FORCELEAP2_T__B_, Q_T, Q_B, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_A_JUMP_T__B_
	{ "Flip Stab", BOTH_JUMPFLIPSTABDOWN, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_T___R, 200 },
	// LS_A_FLIP_STAB
	{ "Flip Slash", BOTH_JUMPFLIPSLASHDOWN1, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R_T_, 200 },
	// LS_A_FLIP_SLASH
	{ "DualJump Atk", BOTH_JUMPATTACK6, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_BL_TR, 200 },
	// LS_JUMPATTACK_DUAL

	{ "DualJumpAtkL_A", BOTH_ARIAL_LEFT, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_A_TL2BR, 200 },
	// LS_JUMPATTACK_ARIAL_LEFT
	{ "DualJumpAtkR_A", BOTH_ARIAL_RIGHT, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_A_TR2BL, 200 },
	// LS_JUMPATTACK_ARIAL_RIGHT

	{ "DualJumpAtkL_A", BOTH_CARTWHEEL_LEFT, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_TL_BR, 200 },
	// LS_JUMPATTACK_CART_LEFT
	{ "DualJumpAtkR_A", BOTH_CARTWHEEL_RIGHT, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_TR_BL, 200 },
	// LS_JUMPATTACK_CART_RIGHT

	{ "DualJumpAtkLStaff", BOTH_BUTTERFLY_FL1, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__L__R, 200 },
	// LS_JUMPATTACK_STAFF_LEFT
	{ "DualJumpAtkRStaff", BOTH_BUTTERFLY_FR1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R__L, 200 },
	// LS_JUMPATTACK_STAFF_RIGHT

	{ "ButterflyLeft", BOTH_BUTTERFLY_LEFT, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__L__R, 200 },
	// LS_BUTTERFLY_LEFT
	{ "ButterflyRight", BOTH_BUTTERFLY_RIGHT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1__R__L, 200 },
	// LS_BUTTERFLY_RIGHT

	{ "BkFlip Atk", BOTH_JUMPATTACK7, Q_B, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_T1_T___R, 200 },
	// LS_A_BACKFLIP_ATK
	{ "DualSpinAtk", BOTH_SPINATTACK6, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_SPINATTACK_DUAL
	{ "StfSpinAtk", BOTH_SPINATTACK7, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_SPINATTACK
	{ "LngLeapAtk", BOTH_FORCELONGLEAP_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_LEAP_ATTACK
	{ "SwoopAtkR", BOTH_VS_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 200 }, // LS_SWOOP_ATTACK_RIGHT
	{ "SwoopAtkL", BOTH_VS_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 200 }, // LS_SWOOP_ATTACK_LEFT
	{ "TauntaunAtkR", BOTH_VT_ATR_S, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_RIGHT
	{ "TauntaunAtkL", BOTH_VT_ATL_S, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
	// LS_TAUNTAUN_ATTACK_LEFT
	{ "StfKickFwd", BOTH_A7_KICK_F, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F
	{ "StfKickFwd2", BOTH_KICK_F_MD, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_F_MD
	{ "StfKickBack", BOTH_A7_KICK_B, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_B
	{ "Sweepkick", BOTH_SWEEP_KICK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_SWEEP
	{ "StfKickRight", BOTH_A7_KICK_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_R
	{ "StfsmackRight", BOTH_A7_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMACK_R
	{ "StfKickLeft", BOTH_A7_KICK_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_KICK_L
	{ "StfsmackLeft", BOTH_A7_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SMACK_L
	{ "StfKickSpin", BOTH_A7_KICK_S, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_S
	{ "StfKickBkFwd", BOTH_A7_KICK_BF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_BF
	{ "StfKickSplit", BOTH_A7_KICK_RL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_S_R2L, 200 }, // LS_KICK_RL
	{ "StfKickFwdAir", BOTH_A7_KICK_F_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_F_AIR
	{ "StfKickFwdAir2", BOTH_FLYING_KICK, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_FLYING_KICK
	{ "StfKickBackAir", BOTH_A7_KICK_B_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_B_AIR
	{ "StfKickRightAir", BOTH_A7_KICK_R_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_R_AIR
	{ "StfKickLeftAir", BOTH_A7_KICK_L_AIR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },
	// LS_KICK_L_AIR
	{ "StabDown", BOTH_STABDOWN, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_STABDOWN
	{ "StabDownStf", BOTH_STABDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },// LS_STABDOWN_STAFF
	{ "StabDownDual", BOTH_STABDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },// LS_STABDOWN_DUAL

	{ "dualspinprot", BOTH_A6_SABERPROTECT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },// LS_DUAL_SPIN_PROTECT

	{ "StfSoulCal", BOTH_A7_SOULCAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 },
	// LS_STAFF_SOULCAL

	{ "specialfast", BOTH_A1_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A1_SPECIAL
	{ "specialmed", BOTH_A2_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A2_SPECIAL
	{ "specialstr", BOTH_A3_SPECIAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 }, // LS_A3_SPECIAL

	//  NEW KATA ANIMS FOR ANIMATION SYSTEM
	///////////////////////////////////////
	{ "specialyoda", BOTH_A1_SPECIAL_YODA, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },          // LS_A1_SPECIAL_YODA
	{ "specialanakin", BOTH_A2_SPECIAL_ANI, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },      // LS_A2_SPECIAL_ANAKIN
	{ "dualspinprot", BOTH_A6_SABERPROTECT_GRIEV, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 500 }, // LS_DUAL_SPIN_PROTECT_GRIEVOUS
	{ "StabDownWindu", BOTH_STABDOWN_WINDU, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 },          // LS_STABDOWN_WINDU
	///////////////////////////////////////////
   { "specialkotor", BOTH_SMASHDOWN_DUAL, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },          // LS_SMASHDOWN_DUAL
   { "specialkotor", BOTH_SMASHDOWN_SINGLE, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },        // LS_SMASHDOWN_SINGLE
   { "specialkotor", BOTH_SMASHDOWN_STAFF, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 2000 },         // LS_SMASHDOWN_STAFF
   //////////////////////////////////////////

   { "upsidedwnatk", BOTH_FLIP_ATTACK7, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },// LS_UPSIDE_DOWN_ATTACK
   { "pullatkstab", BOTH_PULL_IMPALE_STAB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_PULL_ATTACK_STAB
   { "grapplefire", BOTH_GRAPPLE_FIRE, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_GRAPPLE_FIRE
   { "pullatkswing", BOTH_PULL_IMPALE_SWING, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_PULL_ATTACK_SWING
   { "AloraSpinAtk", BOTH_ALORA_SPIN_SLASH, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 },
   // LS_SPINATTACK_ALORA
   { "Dual FB Atk", BOTH_A6_FB, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_FB
   { "Dual LR Atk", BOTH_A6_LR, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_DUAL_LR
   { "StfHiltBash", BOTH_A7_HILT, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_HILT_BASH
   { "StfslapRight", BOTH_SLAP_R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_R
   { "StfslapLeft", BOTH_SLAP_L, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_S_R2L, 200 }, // LS_SLAP_L

   //starts
   { "TL2BR St", BOTH_S1_S1_TL, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_TL2BR, LS_A_TL2BR, 200 }, // LS_S_TL2BR
   { "L2R St", BOTH_S1_S1__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_L2R, LS_A_L2R, 200 }, // LS_S_L2R
   { "BL2TR St", BOTH_S1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_BL2TR, LS_A_BL2TR, 200 }, // LS_S_BL2TR
   { "BR2TL St", BOTH_S1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_BR2TL, LS_A_BR2TL, 200 }, // LS_S_BR2TL
   { "R2L St", BOTH_S1_S1__R, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_R2L, LS_A_R2L, 200 }, // LS_S_R2L
   { "TR2BL St", BOTH_S1_S1_TR, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_TR2BL, LS_A_TR2BL, 200 }, // LS_S_TR2BL
   { "T2B St", BOTH_S1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_A_T2B, LS_A_T2B, 200 }, // LS_S_T2B

   //returns
   { "TL2BR Ret", BOTH_R1_BR_S1, Q_BR, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_TL2BR
   { "L2R Ret", BOTH_R1__R_S1, Q_R, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_L2R
   { "BL2TR Ret", BOTH_R1_TR_S1, Q_TR, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_BL2TR
   { "BR2TL Ret", BOTH_R1_TL_S1, Q_TL, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_BR2TL
   { "R2L Ret", BOTH_R1__L_S1, Q_L, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_R2L
   { "TR2BL Ret", BOTH_R1_BL_S1, Q_BL, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_TR2BL
   { "T2B Ret", BOTH_R1_B__S1, Q_B, Q_R, AFLAG_FINISH, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_R_T2B

   //Transitions
   { "BR2R Trans", BOTH_T1_BR__R, Q_BR, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc bottom right to right
   { "BR2TR Trans", BOTH_T1_BR_TR, Q_BR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc bottom right to top right		(use: BOTH_T1_TR_BR)
   { "BR2T Trans", BOTH_T1_BR_T_, Q_BR, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc bottom right to top			(use: BOTH_T1_T__BR)
   { "BR2TL Trans", BOTH_T1_BR_TL, Q_BR, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast weak spin bottom right to top left
   { "BR2L Trans", BOTH_T1_BR__L, Q_BR, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast weak spin bottom right to left
   { "BR2BL Trans", BOTH_T1_BR_BL, Q_BR, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast weak spin bottom right to bottom left
   { "R2BR Trans", BOTH_T1__R_BR, Q_R, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast arc right to bottom right			(use: BOTH_T1_BR__R)
   { "R2TR Trans", BOTH_T1__R_TR, Q_R, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc right to top right
   { "R2T Trans", BOTH_T1__R_T_, Q_R, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast ar right to top				(use: BOTH_T1_T___R)
   { "R2TL Trans", BOTH_T1__R_TL, Q_R, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc right to top left
   { "R2L Trans", BOTH_T1__R__L, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast weak spin right to left
   { "R2BL Trans", BOTH_T1__R_BL, Q_R, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast weak spin right to bottom left
   { "TR2BR Trans", BOTH_T1_TR_BR, Q_TR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast arc top right to bottom right
   { "TR2R Trans", BOTH_T1_TR__R, Q_TR, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc top right to right			(use: BOTH_T1__R_TR)
   { "TR2T Trans", BOTH_T1_TR_T_, Q_TR, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc top right to top				(use: BOTH_T1_T__TR)
   { "TR2TL Trans", BOTH_T1_TR_TL, Q_TR, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc top right to top left
   { "TR2L Trans", BOTH_T1_TR__L, Q_TR, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast arc top right to left
   { "TR2BL Trans", BOTH_T1_TR_BL, Q_TR, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast weak spin top right to bottom left
   { "T2BR Trans", BOTH_T1_T__BR, Q_T, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast arc top to bottom right
   { "T2R Trans", BOTH_T1_T___R, Q_T, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc top to right
   { "T2TR Trans", BOTH_T1_T__TR, Q_T, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc top to top right
   { "T2TL Trans", BOTH_T1_T__TL, Q_T, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc top to top left
   { "T2L Trans", BOTH_T1_T___L, Q_T, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 }, //# Fast arc top to left
   { "T2BL Trans", BOTH_T1_T__BL, Q_T, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast arc top to bottom left
   { "TL2BR Trans", BOTH_T1_TL_BR, Q_TL, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast weak spin top left to bottom right
   { "TL2R Trans", BOTH_T1_TL__R, Q_TL, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast arc top left to right			(use: BOTH_T1__R_TL)
   { "TL2TR Trans", BOTH_T1_TL_TR, Q_TL, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc top left to top right			(use: BOTH_T1_TR_TL)
   { "TL2T Trans", BOTH_T1_TL_T_, Q_TL, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc top left to top				(use: BOTH_T1_T__TL)
   { "TL2L Trans", BOTH_T1_TL__L, Q_TL, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast arc top left to left				(use: BOTH_T1__L_TL)
   { "TL2BL Trans", BOTH_T1_TL_BL, Q_TL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast arc top left to bottom left
   { "L2BR Trans", BOTH_T1__L_BR, Q_L, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast weak spin left to bottom right
   { "L2R Trans", BOTH_T1__L__R, Q_L, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast weak spin left to right
   { "L2TR Trans", BOTH_T1__L_TR, Q_L, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast arc left to top right			(use: BOTH_T1_TR__L)
   { "L2T Trans", BOTH_T1__L_T_, Q_L, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc left to top				(use: BOTH_T1_T___L)
   { "L2TL Trans", BOTH_T1__L_TL, Q_L, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc left to top left
   { "L2BL Trans", BOTH_T1__L_BL, Q_L, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_A_BL2TR, 150 },
   //# Fast arc left to bottom left			(use: BOTH_T1_BL__L)
   { "BL2BR Trans", BOTH_T1_BL_BR, Q_BL, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_A_BR2TL, 150 },
   //# Fast weak spin bottom left to bottom right
   { "BL2R Trans", BOTH_T1_BL__R, Q_BL, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_A_R2L, 150 },
   //# Fast weak spin bottom left to right
   { "BL2TR Trans", BOTH_T1_BL_TR, Q_BL, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_TR2BL, 150 },
   //# Fast weak spin bottom left to top right
   { "BL2T Trans", BOTH_T1_BL_T_, Q_BL, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_A_T2B, 150 },
   //# Fast arc bottom left to top			(use: BOTH_T1_T__BL)
   { "BL2TL Trans", BOTH_T1_BL_TL, Q_BL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_A_TL2BR, 150 },
   //# Fast arc bottom left to top left		(use: BOTH_T1_TL_BL)
   { "BL2L Trans", BOTH_T1_BL__L, Q_BL, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_A_L2R, 150 },
   //# Fast arc bottom left to left

   //Bounces
   { "Bounce BR", BOTH_B1_BR___, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_T1_BR_TR, 150 },
   { "Bounce R", BOTH_B1__R___, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_T1__R__L, 150 },
   { "Bounce TR", BOTH_B1_TR___, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_TR_TL, 150 },
   { "Bounce T", BOTH_B1_T____, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },
   { "Bounce TL", BOTH_B1_TL___, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_T1_TL_TR, 150 },
   { "Bounce L", BOTH_B1__L___, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_T1__L__R, 150 },
   { "Bounce BL", BOTH_B1_BL___, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_T1_BL_TR, 150 },

   //Deflected attacks (like bounces, but slide off enemy saber, not straight back)
   { "Deflect BR", BOTH_D1_BR___, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TL2BR, LS_T1_BR_TR, 150 },
   { "Deflect R", BOTH_D1__R___, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_R_L2R, LS_T1__R__L, 150 },
   { "Deflect TR", BOTH_D1_TR___, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_TR_TL, 150 },
   { "Deflect T", BOTH_B1_T____, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },
   { "Deflect TL", BOTH_D1_TL___, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BR2TL, LS_T1_TL_TR, 150 },
   { "Deflect L", BOTH_D1__L___, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_R_R2L, LS_T1__L__R, 150 },
   { "Deflect BL", BOTH_D1_BL___, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_R_TR2BL, LS_T1_BL_TR, 150 },
   { "Deflect B", BOTH_D1_B____, Q_B, Q_B, AFLAG_ACTIVE, 100, BLK_NO, LS_R_BL2TR, LS_T1_T__BL, 150 },

   //Reflected attacks
   { "Reflected BR", BOTH_V1_BR_S1, Q_BR, Q_BR, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_BR
   { "Reflected R", BOTH_V1__R_S1, Q_R, Q_R, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1__R
   { "Reflected TR", BOTH_V1_TR_S1, Q_TR, Q_TR, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_TR
   { "Reflected T", BOTH_V1_T__S1, Q_T, Q_T, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_T_
   { "Reflected TL", BOTH_V1_TL_S1, Q_TL, Q_TL, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_TL
   { "Reflected L", BOTH_V1__L_S1, Q_L, Q_L, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1__L
   { "Reflected BL", BOTH_V1_BL_S1, Q_BL, Q_BL, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_BL
   { "Reflected B", BOTH_V1_B__S1, Q_B, Q_B, AFLAG_ACTIVE, 100, BLK_NO, LS_READY, LS_READY, 150 }, //	LS_V1_B_

   // Broken parries
   { "BParry Top", BOTH_H1_S1_T_, Q_T, Q_B, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UP,
   { "BParry UR", BOTH_H1_S1_TR, Q_TR, Q_BL, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UR,
   { "BParry UL", BOTH_H1_S1_TL, Q_TL, Q_BR, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_UL,
   { "BParry LR", BOTH_H1_S1_BR, Q_BL, Q_TR, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LR,
   { "BParry Bot", BOTH_H1_S1_B_, Q_B, Q_T, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LL
   { "BParry LL", BOTH_H1_S1_BL, Q_BR, Q_TL, AFLAG_ACTIVE, 50, BLK_NO, LS_READY, LS_READY, 150 }, // LS_PARRY_LL

   // Knockaways
   { "Knock Top", BOTH_K1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_T__BR, 150 }, // LS_K1_T_,
   { "Knock UR", BOTH_K1_S1_TR, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 }, // LS_K1_TR,
   { "Knock UR_MD", BOTH_K1_S1_TR_MD, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 },
   // LS_K1_TR_MD,
   { "Knock UR_PB", BOTH_K1_S1_TR_PB, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_T1_TR__R, 150 },
   // LS_K1_TR_PB,
   { "Knock UL", BOTH_K1_S1_TL, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 }, // LS_K1_TL,
   { "Knock UL_MD", BOTH_K1_S1_TL_MD, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 },
   // LS_K1_TL_MD,
   { "Knock UL_PB", BOTH_K1_S1_TL_PB, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_T1_TL__L, 150 },
   // LS_K1_TL_PB,
   { "Knock LR", BOTH_K1_S1_BR, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_T1_BL_TL, 150 }, // LS_K1_BR,
   { "Knock LL", BOTH_K1_S1_BL, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_T1_BR_TR, 150 }, // LS_K1_BL

   // Parry
   { "Parry Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_UP,
   { "Parry UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
   { "Parry UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
   { "Parry LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
   { "Parry LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL
   { "parry B", BOTH_P1_S1_B_, Q_R, Q_B, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_R_T2B, 150 }, // LS_PARRY_B

   // Reflecting a missile
   { "Reflect Top", BOTH_P1_S1_T_, Q_R, Q_T, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_T2B, 150 }, // LS_PARRY_UP,
   { "Reflect UR", BOTH_P1_S1_TR, Q_R, Q_TL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BL2TR, LS_A_TR2BL, 150 }, // LS_PARRY_UR,
   { "Reflect UL", BOTH_P1_S1_TL, Q_R, Q_TR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_BR2TL, LS_A_TL2BR, 150 }, // LS_PARRY_UL,
   { "Reflect LR", BOTH_P1_S1_BR, Q_R, Q_BR, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TL2BR, LS_A_BR2TL, 150 }, // LS_PARRY_LR,
   { "Reflect LL", BOTH_P1_S1_BL, Q_R, Q_BL, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_A_BL2TR, 150 }, // LS_PARRY_LL
   { "Reflect B", BOTH_P1_S1_B_, Q_R, Q_B, AFLAG_ACTIVE, 50, BLK_WIDE, LS_R_TR2BL, LS_R_T2B, 150 }, // LS_PARRY_B

   { "JumpDashAtk", BOTH_FORCEJUMPDASH_ATTACK, Q_R, Q_L, AFLAG_ACTIVE, 100, BLK_TIGHT, LS_READY, LS_READY, 200 }, // LS_JUMPDASH_ATTACK (the force jump dash's attack, as LS_LEAP_ATTACK)
};
// --- Tabelle transitionMove: bg_panimate.cpp:538-620
saberMoveName_t transitionMove[Q_NUM_QUADS][Q_NUM_QUADS] =
{
	{
		LS_NONE, //Can't transition to same pos!
		LS_T1_BR__R, //40
		LS_T1_BR_TR,
		LS_T1_BR_T_,
		LS_T1_BR_TL,
		LS_T1_BR__L,
		LS_T1_BR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1__R_BR, //46
		LS_NONE, //Can't transition to same pos!
		LS_T1__R_TR,
		LS_T1__R_T_,
		LS_T1__R_TL,
		LS_T1__R__L,
		LS_T1__R_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_TR_BR, //52
		LS_T1_TR__R,
		LS_NONE, //Can't transition to same pos!
		LS_T1_TR_T_,
		LS_T1_TR_TL,
		LS_T1_TR__L,
		LS_T1_TR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_T__BR, //58
		LS_T1_T___R,
		LS_T1_T__TR,
		LS_NONE, //Can't transition to same pos!
		LS_T1_T__TL,
		LS_T1_T___L,
		LS_T1_T__BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_TL_BR, //64
		LS_T1_TL__R,
		LS_T1_TL_TR,
		LS_T1_TL_T_,
		LS_NONE, //Can't transition to same pos!
		LS_T1_TL__L,
		LS_T1_TL_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1__L_BR, //70
		LS_T1__L__R,
		LS_T1__L_TR,
		LS_T1__L_T_,
		LS_T1__L_TL,
		LS_NONE, //Can't transition to same pos!
		LS_T1__L_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_BL_BR, //76
		LS_T1_BL__R,
		LS_T1_BL_TR,
		LS_T1_BL_T_,
		LS_T1_BL_TL,
		LS_T1_BL__L,
		LS_NONE, //Can't transition to same pos!
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	},
	{
		LS_T1_BL_BR, //NOTE: there are no transitions from bottom, so re-use the bottom right transitions
		LS_T1_BR__R,
		LS_T1_BR_TR,
		LS_T1_BR_T_,
		LS_T1_BR_TL,
		LS_T1_BR__L,
		LS_T1_BR_BL,
		LS_NONE //No transitions to bottom, and no anims start there, so shouldn't need any
	}
};
// --- Tabelle saberMoveTransitionAngle: bg_panimate.cpp:2885-2967
int saberMoveTransitionAngle[Q_NUM_QUADS][Q_NUM_QUADS] =
{
	{
		0, //Q_BR,Q_BR,
		45, //Q_BR,Q_R,
		90, //Q_BR,Q_TR,
		135, //Q_BR,Q_T,
		180, //Q_BR,Q_TL,
		215, //Q_BR,Q_L,
		270, //Q_BR,Q_BL,
		45, //Q_BR,Q_B,
	},
	{
		45, //Q_R,Q_BR,
		0, //Q_R,Q_R,
		45, //Q_R,Q_TR,
		90, //Q_R,Q_T,
		135, //Q_R,Q_TL,
		180, //Q_R,Q_L,
		215, //Q_R,Q_BL,
		90, //Q_R,Q_B,
	},
	{
		90, //Q_TR,Q_BR,
		45, //Q_TR,Q_R,
		0, //Q_TR,Q_TR,
		45, //Q_TR,Q_T,
		90, //Q_TR,Q_TL,
		135, //Q_TR,Q_L,
		180, //Q_TR,Q_BL,
		135, //Q_TR,Q_B,
	},
	{
		135, //Q_T,Q_BR,
		90, //Q_T,Q_R,
		45, //Q_T,Q_TR,
		0, //Q_T,Q_T,
		45, //Q_T,Q_TL,
		90, //Q_T,Q_L,
		135, //Q_T,Q_BL,
		180, //Q_T,Q_B,
	},
	{
		180, //Q_TL,Q_BR,
		135, //Q_TL,Q_R,
		90, //Q_TL,Q_TR,
		45, //Q_TL,Q_T,
		0, //Q_TL,Q_TL,
		45, //Q_TL,Q_L,
		90, //Q_TL,Q_BL,
		135, //Q_TL,Q_B,
	},
	{
		215, //Q_L,Q_BR,
		180, //Q_L,Q_R,
		135, //Q_L,Q_TR,
		90, //Q_L,Q_T,
		45, //Q_L,Q_TL,
		0, //Q_L,Q_L,
		45, //Q_L,Q_BL,
		90, //Q_L,Q_B,
	},
	{
		270, //Q_BL,Q_BR,
		215, //Q_BL,Q_R,
		180, //Q_BL,Q_TR,
		135, //Q_BL,Q_T,
		90, //Q_BL,Q_TL,
		45, //Q_BL,Q_L,
		0, //Q_BL,Q_BL,
		45, //Q_BL,Q_B,
	},
	{
		45, //Q_B,Q_BR,
		90, //Q_B,Q_R,
		135, //Q_B,Q_TR,
		180, //Q_B,Q_T,
		135, //Q_B,Q_TL,
		90, //Q_B,Q_L,
		45, //Q_B,Q_BL,
		0 //Q_B,Q_B,
	}
};
// --- Tabelle g_torsoMap: bg_panimate.cpp:7579-8166
static const TorsoMapEntry g_torsoMap[] = {
	// -----------------------
	// Lightsaber-only entries (original PM_TorsoAnimLightsaberFromLegs)
	// setSaberReady = qtrue, onlyForLightsaber = qtrue
	// -----------------------
	{ BOTH_RUN1,                           BOTH_RUN1,                          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_ANI,                       BOTH_RUN1_ANI,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_BEN,                       BOTH_RUN1_BEN,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_YODA,                      BOTH_RUN1_YODA,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_VADER,                     BOTH_RUN1_VADER,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_PAL,                       BOTH_RUN1_PAL,                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_MAUL,                      BOTH_RUN1_MAUL,                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_OBI3,                      BOTH_RUN1_OBI3,                                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_REY,                       BOTH_RUN1_REY,                                                             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_BDROID,                    BOTH_RUN1_BDROID,                                                          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN1_GRIEV,                     BOTH_RUN1_GRIEV,                                                           qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_SPRINT_SINGLE_LIGHTSABER,       BOTH_SPRINT_SINGLE_LIGHTSABER,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,   BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,   BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_YODA,  BOTH_SPRINT_SINGLE_LIGHTSABER_YODA, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_VADER, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN, BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,  BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REN,   BOTH_SPRINT_SINGLE_LIGHTSABER_REN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REY,   BOTH_SPRINT_SINGLE_LIGHTSABER_REY, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID, BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_CAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_CAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_PAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_PAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU, BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,  BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_ANI,    BOTH_SPRINT_STAFF_LIGHTSABER_ANI,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,  BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_BDROID, BOTH_SPRINT_STAFF_LIGHTSABER_BDROID,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_CAL,    BOTH_SPRINT_STAFF_LIGHTSABER_CAL,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_PAL,    BOTH_SPRINT_STAFF_LIGHTSABER_PAL,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,   BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER,        BOTH_SPRINT_STAFF_LIGHTSABER,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER,         BOTH_SPRINT_DUAL_LIGHTSABER,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BEN,     BOTH_SPRINT_DUAL_LIGHTSABER_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,   BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,  BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_PAL,     BOTH_SPRINT_DUAL_LIGHTSABER_PAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,    BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,       qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_SPRINT,                         BOTH_SPRINT,                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BEN,                     BOTH_SPRINT_BEN,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_YODA,                    BOTH_SPRINT_YODA,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_VADER,                   BOTH_SPRINT_VADER,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GALEN,                   BOTH_SPRINT_GALEN,                                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BDROID,                  BOTH_SPRINT_BDROID,                                                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GRIEV,                   BOTH_SPRINT_GRIEV,                                                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_PAL,                     BOTH_SPRINT_PAL,                                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_MAUL,                    BOTH_SPRINT_MAUL,                                                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BAZOOKA,                 BOTH_SPRINT_BAZOOKA,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BAZOOKA_BDROID,                 BOTH_SPRINT_BAZOOKA_BDROID,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BLASTER,                 BOTH_SPRINT_BLASTER,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_BLASTER_BDROID,                 BOTH_SPRINT_BLASTER_BDROID,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL,           BOTH_SPRINT_DOUBLE_PISTOL,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL_BDROID,           BOTH_SPRINT_DOUBLE_PISTOL_BDROID,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GRENADE,                 BOTH_SPRINT_GRENADE,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_GRENADE_BDROID,                 BOTH_SPRINT_GRENADE_BDROID,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_HEAVY,                   BOTH_SPRINT_HEAVY,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_HEAVY_BDROID,                   BOTH_SPRINT_HEAVY_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_MINIGUN,                 BOTH_SPRINT_HEAVY,                  qtrue, qfalse, qfalse, qtrue, 0 }, // fallback preserved
	{ BOTH_SPRINT_MINIGUN_BDROID,                 BOTH_SPRINT_HEAVY_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 }, // fallback preserved
	{ BOTH_SPRINT_PISTOL,                  BOTH_SPRINT_PISTOL,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SPRINT_PISTOL_BDROID,                  BOTH_SPRINT_PISTOL_BDROID,                 qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_RUN2,                           BOTH_RUN2,                          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_ANI,                       BOTH_RUN2_ANI,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_GALEN,                     BOTH_RUN2_GALEN,                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_OBI3,                      BOTH_RUN2_OBI3,                                                             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_REN,                       BOTH_RUN2_REN,                                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_REY,                       BOTH_RUN2_REY,                                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_BDROID,                    BOTH_RUN2_BDROID,                                                           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_CAL,                       BOTH_RUN2_CAL,                                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_GRIEV,                     BOTH_RUN2_GRIEV,                                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_DOOKU,                     BOTH_RUN2_DOOKU,                                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_BEN,                       BOTH_RUN2_BEN,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN2_YODA,                      BOTH_RUN2_YODA,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN4,                           BOTH_RUN4,                          qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_RUN_STAFF,                      BOTH_RUN_STAFF,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_ANI,                  BOTH_RUN_STAFF_ANI,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_BEN,                  BOTH_RUN_STAFF_BEN,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_MAUL,                 BOTH_RUN_STAFF_MAUL,                                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_REY,                  BOTH_RUN_STAFF_REY,                                                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_STAFF_BDROID,               BOTH_RUN_STAFF_BDROID,                                             qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_RUN_DUAL,                       BOTH_RUN_DUAL,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_ANI,                   BOTH_RUN_DUAL_ANI,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_GALEN,                 BOTH_RUN_DUAL_GALEN,                                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_REY,                   BOTH_RUN_DUAL_REY,                                                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_BDROID,                BOTH_RUN_DUAL_BDROID,                                               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_RUN_DUAL_BEN,                   BOTH_RUN_DUAL_BEN,                  qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_JOG_BAZOOKA,                    BOTH_JOG_BAZOOKA,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_BAZOOKA_GALEN,                    BOTH_JOG_BAZOOKA_GALEN,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_BLASTER,                    BOTH_JOG_BLASTER,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_BLASTER_GALEN,                    BOTH_JOG_BLASTER_GALEN,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL,              BOTH_JOG_DOUBLE_PISTOL,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL_GALEN,              BOTH_JOG_DOUBLE_PISTOL_GALEN,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_GRENADE,                    BOTH_JOG_GRENADE,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_GRENADE_GALEN,                    BOTH_JOG_GRENADE_GALEN,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_HEAVY,                      BOTH_JOG_HEAVY,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_HEAVY_GALEN,                      BOTH_JOG_HEAVY_GALEN,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_MINIGUN,                    BOTH_JOG_HEAVY,                     qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_JOG_MINIGUN_GALEN,                    BOTH_JOG_HEAVY_GALEN,                     qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_JOG_PISTOL,                     BOTH_JOG_PISTOL,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JOG_PISTOL_GALEN,                     BOTH_JOG_PISTOL_GALEN,                    qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK1,                          BOTH_WALK1,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_ANI,                      BOTH_WALK1_ANI,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_BEN,                      BOTH_WALK1_BEN,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_YODA,                     BOTH_WALK1_YODA,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_VADER,                    BOTH_WALK1_VADER,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_GALEN,                    BOTH_WALK1_GALEN,                                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_OBI3,                     BOTH_WALK1_OBI3,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_REN,                      BOTH_WALK1_REN,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_REY,                      BOTH_WALK1_REY,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_JANGO,                    BOTH_WALK1_JANGO,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_BDROID,                   BOTH_WALK1_BDROID,                                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_CAL,                      BOTH_WALK1_CAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_GRIEV,                    BOTH_WALK1_GRIEV,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_PAL,                      BOTH_WALK1_PAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_DOOKU,                    BOTH_WALK1_DOOKU,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_MAUL,                     BOTH_WALK1_MAUL,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BAZOOKA,                   BOTH_WALK_BAZOOKA,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BAZOOKA_BDROID,                   BOTH_WALK_BAZOOKA_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BLASTER,                   BOTH_WALK_BLASTER,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_BLASTER_BDROID,                   BOTH_WALK_BLASTER_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL,             BOTH_WALK_DOUBLE_PISTOL,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL_BDROID,             BOTH_WALK_DOUBLE_PISTOL_BDROID,            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_GRENADE,                   BOTH_WALK_GRENADE,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_GRENADE_BDROID,                   BOTH_WALK_GRENADE_BDROID,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_HEAVY,                     BOTH_WALK_HEAVY,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_HEAVY_BDROID,                     BOTH_WALK_HEAVY_BDROID,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_MINIGUN,                   BOTH_WALK_HEAVY,                    qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_WALK_MINIGUN_BDROID,                   BOTH_WALK_HEAVY_BDROID,                    qtrue, qfalse, qfalse, qtrue, 0 }, // fallback
	{ BOTH_WALK_PISTOL,                    BOTH_WALK_PISTOL,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_PISTOL_BDROID,                    BOTH_WALK_PISTOL_BDROID,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_STICK,                    BOTH_WALK1_STICK,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK1_STICK_YODA,               BOTH_WALK1_STICK_YODA,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_MENUIDLE1,                      BOTH_MENUIDLE1,                     qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_SABER_ON,                 BOTH_STAND_SABER_ON,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_DUELS,          BOTH_STAND_SABER_ON_DUELS,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_STAFF,          BOTH_STAND_SABER_ON_STAFF,          qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE,           BOTH_STAND_SABER_ON_IDLE,           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_GRIEV,           BOTH_STAND_SABER_ON_IDLE_GRIEV,           qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_MD,         BOTH_STAND_SABER_ON_IDLE_MD,                  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_DUELS,     BOTH_STAND_SABER_ON_IDLE_DUELS,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_SABER_ON_IDLE_STAFF,     BOTH_STAND_SABER_ON_IDLE_STAFF,     qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_SABERSINGLECROUCH,              BOTH_SABERSINGLECROUCH,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_ANI,          BOTH_SABERSINGLECROUCH_ANI,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_VADER,        BOTH_SABERSINGLECROUCH_VADER,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_OBI,          BOTH_SABERSINGLECROUCH_OBI,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_DF2,          BOTH_SABERSINGLECROUCH_DF2,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_OBI3,         BOTH_SABERSINGLECROUCH_OBI3,                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_REN,          BOTH_SABERSINGLECROUCH_REN,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSINGLECROUCH_REY,          BOTH_SABERSINGLECROUCH_REY,                       qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON,              BOTH_STAND_BLOCKING_ON,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_ANI,          BOTH_STAND_BLOCKING_ON_ANI,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BEN,          BOTH_STAND_BLOCKING_ON_BEN,         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_YODA,         BOTH_STAND_BLOCKING_ON_YODA,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_VADER,        BOTH_STAND_BLOCKING_ON_VADER,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_GALEN,        BOTH_STAND_BLOCKING_ON_GALEN,             qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_REY,          BOTH_STAND_BLOCKING_ON_REY,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_JANGO,        BOTH_STAND_BLOCKING_ON_JANGO,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_CAL,          BOTH_STAND_BLOCKING_ON_CAL,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_GRIEV,        BOTH_STAND_BLOCKING_ON_GRIEV,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DOOKU,        BOTH_STAND_BLOCKING_ON_DOOKU,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL,         BOTH_STAND_BLOCKING_ON_DUAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BEN,     BOTH_STAND_BLOCKING_ON_DUAL_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_ANI,     BOTH_STAND_BLOCKING_ON_DUAL_ANI,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GALEN,   BOTH_STAND_BLOCKING_ON_DUAL_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_JANGO,   BOTH_STAND_BLOCKING_ON_DUAL_JANGO,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_CAL,     BOTH_STAND_BLOCKING_ON_DUAL_CAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,   BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,      qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_STAFF,        BOTH_STAND_BLOCKING_ON_STAFF,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_BEN,    BOTH_STAND_BLOCKING_ON_STAFF_BEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_MAUL,   BOTH_STAND_BLOCKING_ON_STAFF_MAUL,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_CAL,    BOTH_STAND_BLOCKING_ON_STAFF_CAL,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,  BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,    qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_FORWARD,      BOTH_STAND_BLOCKING_ON_FORWARD,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_BEN,  BOTH_STAND_BLOCKING_ON_FORWARD_BEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_ANI,  BOTH_STAND_BLOCKING_ON_FORWARD_ANI, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_YODA, BOTH_STAND_BLOCKING_ON_FORWARD_YODA, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_VADER, BOTH_STAND_BLOCKING_ON_FORWARD_VADER, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_REY,  BOTH_STAND_BLOCKING_ON_FORWARD_REY, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_CAL,  BOTH_STAND_BLOCKING_ON_FORWARD_CAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_BACK,         BOTH_STAND_BLOCKING_ON_BACK,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_BEN,     BOTH_STAND_BLOCKING_ON_BACK_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_ANI,     BOTH_STAND_BLOCKING_ON_BACK_ANI,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_YODA,    BOTH_STAND_BLOCKING_ON_BACK_YODA,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_VADER,   BOTH_STAND_BLOCKING_ON_BACK_VADER,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GALEN,   BOTH_STAND_BLOCKING_ON_BACK_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_REY,     BOTH_STAND_BLOCKING_ON_BACK_REY,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_JANGO,   BOTH_STAND_BLOCKING_ON_BACK_JANGO,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_CAL,     BOTH_STAND_BLOCKING_ON_BACK_CAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GRIEV,   BOTH_STAND_BLOCKING_ON_BACK_GRIEV,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_DOOKU,   BOTH_STAND_BLOCKING_ON_BACK_DOOKU,      qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_RIGHT,        BOTH_STAND_BLOCKING_ON_RIGHT,       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_BEN,    BOTH_STAND_BLOCKING_ON_RIGHT_BEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_YODA,    BOTH_STAND_BLOCKING_ON_RIGHT_YODA,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_VADER,  BOTH_STAND_BLOCKING_ON_RIGHT_VADER,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,  BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_REY,    BOTH_STAND_BLOCKING_ON_RIGHT_REY,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_CAL,    BOTH_STAND_BLOCKING_ON_RIGHT_CAL,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,  BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,  BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT,         BOTH_STAND_BLOCKING_ON_LEFT,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_BEN,     BOTH_STAND_BLOCKING_ON_LEFT_BEN,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_YODA,    BOTH_STAND_BLOCKING_ON_LEFT_YODA,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_VADER,   BOTH_STAND_BLOCKING_ON_LEFT_VADER,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GALEN,   BOTH_STAND_BLOCKING_ON_LEFT_GALEN,     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_REY,     BOTH_STAND_BLOCKING_ON_LEFT_REY,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_CAL,     BOTH_STAND_BLOCKING_ON_LEFT_CAL,        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,   BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,   BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,      qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_LEFT_ANI,     BOTH_STAND_BLOCKING_ON_LEFT_ANI,    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_ANI,    BOTH_STAND_BLOCKING_ON_RIGHT_ANI,   qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK,    BOTH_STAND_BLOCKING_ON_DUAL_BACK,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL, BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,   BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,  qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT,    BOTH_STAND_BLOCKING_ON_DUAL_LEFT,   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL,qtrue,qfalse,qfalse,qtrue,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV,qtrue,qfalse,qfalse,qtrue,0 },

	{ BOTH_SABERDUALCROUCH,                BOTH_SABERDUALCROUCH,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERDUALCROUCH_GALEN,                BOTH_SABERDUALCROUCH_GALEN,               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERDUALCROUCH_KOTOR,          BOTH_SABERDUALCROUCH_KOTOR,                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERDUALCROUCH_DF2,            BOTH_SABERDUALCROUCH_DF2,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSTAFFCROUCH,               BOTH_SABERSTAFFCROUCH,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSTAFFCROUCH_BDROID,               BOTH_SABERSTAFFCROUCH_BDROID,              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_SABERSTAFFCROUCH_KOTOR,         BOTH_SABERSTAFFCROUCH_KOTOR,                     qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK2,                          BOTH_WALK2,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_ANI,                      BOTH_WALK2_ANI,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_BEN,                      BOTH_WALK2_BEN,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_YODA,                     BOTH_WALK2_YODA,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_VADER,                    BOTH_WALK2_VADER,                   qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_GALEN,                    BOTH_WALK2_GALEN,                                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_OBI3,                     BOTH_WALK2_OBI3,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_REN,                      BOTH_WALK2_REN,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_REY,                      BOTH_WALK2_REY,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_JANGO,                    BOTH_WALK2_JANGO,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_BDROID,                   BOTH_WALK2_BDROID,                                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_CAL,                      BOTH_WALK2_CAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_GRIEV,                    BOTH_WALK2_GRIEV,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_PAL,                      BOTH_WALK2_PAL,                                                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_DOOKU,                    BOTH_WALK2_DOOKU,                                                       qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK2_MAUL,                     BOTH_WALK2_MAUL,                                                        qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK_STAFF,                     BOTH_WALK_STAFF,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_AMD,                 BOTH_WALK_STAFF_AMD,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_BEN,                 BOTH_WALK_STAFF_BEN,                qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_PAL,                 BOTH_WALK_STAFF_PAL,                               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_STAFF_MAUL,                BOTH_WALK_STAFF_MAUL,                              qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_WALK_DUAL,                      BOTH_WALK_DUAL,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_ANI,                  BOTH_WALK_DUAL_ANI,                 qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_GALEN,                BOTH_WALK_DUAL_GALEN,                               qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_BDROID,               BOTH_WALK_DUAL_BDROID,                                            qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_MAUL,                 BOTH_WALK_DUAL_MAUL,                                              qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_WALK_DUAL_AMD,                  BOTH_WALK_DUAL_AMD,                 qtrue, qfalse, qfalse, qtrue, 0 },

	{ BOTH_CROUCH1IDLE,                    -1,                                 qtrue, qtrue,  qfalse, qtrue, 0 }, // lightsaber path: only set saberMove if clientNum != 0

	{ BOTH_JUMP1,                          BOTH_JUMP1,                         qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_ANI,                      BOTH_JUMP1_ANI,                     qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_YODA,                     BOTH_JUMP1_YODA,                    qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_VADER,                    BOTH_JUMP1_VADER,                                      qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_GALEN,                    BOTH_JUMP1_GALEN,                                                        qtrue, qfalse, qfalse, qtrue, 0 },
	{ BOTH_JUMP1_MAUL,                     BOTH_JUMP1_MAUL,                                                                           qtrue, qfalse, qfalse, qtrue, 0 },

	// -----------------------
	// Weapon-aware-only entries (original PM_TorsoAnimFromLegs when !weaponBusy)
	// requireNoWeaponBusy = qtrue, onlyForLightsaber = qfalse
	// -----------------------
	{ BOTH_RUN1,                           BOTH_RUN1,                          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_ANI,                       BOTH_RUN1_ANI,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_BEN,                       BOTH_RUN1_BEN,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_YODA,                      BOTH_RUN1_YODA,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_VADER,                     BOTH_RUN1_VADER,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_PAL,                       BOTH_RUN1_PAL,                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_MAUL,                      BOTH_RUN1_MAUL,                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_OBI3,                      BOTH_RUN1_OBI3,                                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_REY,                       BOTH_RUN1_REY,                                                             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_BDROID,                    BOTH_RUN1_BDROID,                                                          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN1_GRIEV,                     BOTH_RUN1_GRIEV,                                                           qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_SPRINT_SINGLE_LIGHTSABER,       BOTH_SPRINT_SINGLE_LIGHTSABER,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,   BOTH_SPRINT_SINGLE_LIGHTSABER_ANI,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_ANI,    BOTH_SPRINT_STAFF_LIGHTSABER_ANI,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,  BOTH_SPRINT_STAFF_LIGHTSABER_GALEN,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_BDROID, BOTH_SPRINT_STAFF_LIGHTSABER_BDROID,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_CAL,    BOTH_SPRINT_STAFF_LIGHTSABER_CAL,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_PAL,    BOTH_SPRINT_STAFF_LIGHTSABER_PAL,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,   BOTH_SPRINT_STAFF_LIGHTSABER_MAUL,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,   BOTH_SPRINT_SINGLE_LIGHTSABER_BEN,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_YODA,  BOTH_SPRINT_SINGLE_LIGHTSABER_YODA, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_VADER, BOTH_SPRINT_SINGLE_LIGHTSABER_VADER,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN, BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,  BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REN,   BOTH_SPRINT_SINGLE_LIGHTSABER_REN, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_REY,   BOTH_SPRINT_SINGLE_LIGHTSABER_REY, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID, BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_CAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_CAL, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV, BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_PAL,   BOTH_SPRINT_SINGLE_LIGHTSABER_PAL, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU, BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,  BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL,qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_STAFF_LIGHTSABER,        BOTH_SPRINT_STAFF_LIGHTSABER,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER,         BOTH_SPRINT_DUAL_LIGHTSABER,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BEN,     BOTH_SPRINT_DUAL_LIGHTSABER_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,   BOTH_SPRINT_DUAL_LIGHTSABER_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,  BOTH_SPRINT_DUAL_LIGHTSABER_BDROID,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_PAL,     BOTH_SPRINT_DUAL_LIGHTSABER_PAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,    BOTH_SPRINT_DUAL_LIGHTSABER_MAUL,       qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_SPRINT,                         BOTH_SPRINT,                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BEN,                     BOTH_SPRINT_BEN,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_YODA,                    BOTH_SPRINT_YODA,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_VADER,                   BOTH_SPRINT_VADER,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GALEN,                   BOTH_SPRINT_GALEN,                                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BDROID,                  BOTH_SPRINT_BDROID,                                                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GRIEV,                   BOTH_SPRINT_GRIEV,                                                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_PAL,                     BOTH_SPRINT_PAL,                                                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_MAUL,                    BOTH_SPRINT_MAUL,                                                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BAZOOKA,                 BOTH_SPRINT_BAZOOKA,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BAZOOKA_BDROID,                 BOTH_SPRINT_BAZOOKA_BDROID,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BLASTER,                 BOTH_SPRINT_BLASTER,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_BLASTER_BDROID,                 BOTH_SPRINT_BLASTER_BDROID,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL,           BOTH_SPRINT_DOUBLE_PISTOL,          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_DOUBLE_PISTOL_BDROID,           BOTH_SPRINT_DOUBLE_PISTOL_BDROID,          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GRENADE,                 BOTH_SPRINT_GRENADE,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_GRENADE_BDROID,                 BOTH_SPRINT_GRENADE_BDROID,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_HEAVY,                   BOTH_SPRINT_HEAVY,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_HEAVY_BDROID,                   BOTH_SPRINT_HEAVY_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_MINIGUN,                 BOTH_SPRINT_HEAVY,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_MINIGUN_BDROID,                 BOTH_SPRINT_HEAVY_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_PISTOL,                  BOTH_SPRINT_PISTOL,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SPRINT_PISTOL_BDROID,                  BOTH_SPRINT_PISTOL_BDROID,                 qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_RUN2,                           BOTH_RUN2,                          qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_ANI,                       BOTH_RUN2_ANI,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_GALEN,                     BOTH_RUN2_GALEN,                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_OBI3,                      BOTH_RUN2_OBI3,                                                             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_REN,                       BOTH_RUN2_REN,                                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_REY,                       BOTH_RUN2_REY,                                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_BDROID,                    BOTH_RUN2_BDROID,                                                           qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_CAL,                       BOTH_RUN2_CAL,                                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_GRIEV,                     BOTH_RUN2_GRIEV,                                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_DOOKU,                     BOTH_RUN2_DOOKU,                                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_BEN,                       BOTH_RUN2_BEN,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN2_YODA,                      BOTH_RUN2_YODA,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN4,                           BOTH_RUN4,                          qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_RUN_STAFF,                      BOTH_RUN_STAFF,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_ANI,                  BOTH_RUN_STAFF_ANI,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_BEN,                  BOTH_RUN_STAFF_BEN,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_MAUL,                 BOTH_RUN_STAFF_MAUL,                                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_REY,                  BOTH_RUN_STAFF_REY,                                                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_STAFF_BDROID,               BOTH_RUN_STAFF_BDROID,                                             qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_RUN_DUAL,                       BOTH_RUN_DUAL,                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_ANI,                   BOTH_RUN_DUAL_ANI,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_GALEN,                 BOTH_RUN_DUAL_GALEN,                                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_REY,                   BOTH_RUN_DUAL_REY,                                                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_BDROID,                BOTH_RUN_DUAL_BDROID,                                               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_RUN_DUAL_BEN,                   BOTH_RUN_DUAL_BEN,                  qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_JOG_BAZOOKA,                    BOTH_JOG_BAZOOKA,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_BAZOOKA_GALEN,                    BOTH_JOG_BAZOOKA_GALEN,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_BLASTER,                    BOTH_JOG_BLASTER,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_BLASTER_GALEN,                    BOTH_JOG_BLASTER_GALEN,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL,              BOTH_JOG_DOUBLE_PISTOL,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_DOUBLE_PISTOL_GALEN,              BOTH_JOG_DOUBLE_PISTOL_GALEN,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_GRENADE,                    BOTH_JOG_GRENADE,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_GRENADE_GALEN,                    BOTH_JOG_GRENADE_GALEN,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_HEAVY,                      BOTH_JOG_HEAVY,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_HEAVY_GALEN,                      BOTH_JOG_HEAVY_GALEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_MINIGUN,                    BOTH_JOG_HEAVY,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_MINIGUN_GALEN,                    BOTH_JOG_HEAVY_GALEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_PISTOL,                     BOTH_JOG_PISTOL,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_JOG_PISTOL_GALEN,                     BOTH_JOG_PISTOL_GALEN,                    qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK1,                          BOTH_WALK1,                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_ANI,                      BOTH_WALK1_ANI,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_BEN,                      BOTH_WALK1_BEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_YODA,                     BOTH_WALK1_YODA,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_VADER,                    BOTH_WALK1_VADER,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_GALEN,                    BOTH_WALK1_GALEN,                                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_OBI3,                     BOTH_WALK1_OBI3,                                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_REN,                      BOTH_WALK1_REN,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_REY,                      BOTH_WALK1_REY,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_JANGO,                    BOTH_WALK1_JANGO,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_BDROID,                   BOTH_WALK1_BDROID,                                                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_CAL,                      BOTH_WALK1_CAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_GRIEV,                    BOTH_WALK1_GRIEV,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_PAL,                      BOTH_WALK1_PAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_DOOKU,                    BOTH_WALK1_DOOKU,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_MAUL,                     BOTH_WALK1_MAUL,                                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BAZOOKA,                   BOTH_WALK_BAZOOKA,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BAZOOKA_BDROID,                   BOTH_WALK_BAZOOKA_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BLASTER,                   BOTH_WALK_BLASTER,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_BLASTER_BDROID,                   BOTH_WALK_BLASTER_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL,             BOTH_WALK_DOUBLE_PISTOL,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DOUBLE_PISTOL_BDROID,             BOTH_WALK_DOUBLE_PISTOL_BDROID,            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_GRENADE,                   BOTH_WALK_GRENADE,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_GRENADE_BDROID,                   BOTH_WALK_GRENADE_BDROID,                  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_HEAVY,                     BOTH_WALK_HEAVY,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_HEAVY_BDROID,                     BOTH_WALK_HEAVY_BDROID,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_MINIGUN,                   BOTH_WALK_HEAVY,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_MINIGUN_BDROID,                   BOTH_WALK_HEAVY_BDROID,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_PISTOL,                    BOTH_WALK_PISTOL,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_PISTOL_BDROID,                    BOTH_WALK_PISTOL_BDROID,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_STICK,                    BOTH_WALK1_STICK,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK1_STICK_YODA,               BOTH_WALK1_STICK_YODA,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_MENUIDLE1,                      BOTH_MENUIDLE1,                     qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON,              BOTH_STAND_BLOCKING_ON,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_ANI,          BOTH_STAND_BLOCKING_ON_ANI,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BEN,          BOTH_STAND_BLOCKING_ON_BEN,         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_YODA,         BOTH_STAND_BLOCKING_ON_YODA,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_VADER,        BOTH_STAND_BLOCKING_ON_VADER,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_GALEN,        BOTH_STAND_BLOCKING_ON_GALEN,             qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_REY,          BOTH_STAND_BLOCKING_ON_REY,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_JANGO,        BOTH_STAND_BLOCKING_ON_JANGO,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_CAL,          BOTH_STAND_BLOCKING_ON_CAL,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_GRIEV,        BOTH_STAND_BLOCKING_ON_GRIEV,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DOOKU,        BOTH_STAND_BLOCKING_ON_DOOKU,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL,         BOTH_STAND_BLOCKING_ON_DUAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BEN,     BOTH_STAND_BLOCKING_ON_DUAL_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_ANI,     BOTH_STAND_BLOCKING_ON_DUAL_ANI,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GALEN,   BOTH_STAND_BLOCKING_ON_DUAL_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_JANGO,   BOTH_STAND_BLOCKING_ON_DUAL_JANGO,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_CAL,     BOTH_STAND_BLOCKING_ON_DUAL_CAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,   BOTH_STAND_BLOCKING_ON_DUAL_GRIEV,      qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_STAFF,        BOTH_STAND_BLOCKING_ON_STAFF,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_BEN,    BOTH_STAND_BLOCKING_ON_STAFF_BEN,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_MAUL,   BOTH_STAND_BLOCKING_ON_STAFF_MAUL,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_CAL,    BOTH_STAND_BLOCKING_ON_STAFF_CAL,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,  BOTH_STAND_BLOCKING_ON_STAFF_GRIEV,    qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_FORWARD,      BOTH_STAND_BLOCKING_ON_FORWARD,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_BEN,  BOTH_STAND_BLOCKING_ON_FORWARD_BEN, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_ANI,  BOTH_STAND_BLOCKING_ON_FORWARD_ANI, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_YODA, BOTH_STAND_BLOCKING_ON_FORWARD_YODA, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_VADER, BOTH_STAND_BLOCKING_ON_FORWARD_VADER, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_FORWARD_GALEN, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_REY,  BOTH_STAND_BLOCKING_ON_FORWARD_REY, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_CAL,  BOTH_STAND_BLOCKING_ON_FORWARD_CAL, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV, qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU, qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_BACK,         BOTH_STAND_BLOCKING_ON_BACK,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_BEN,     BOTH_STAND_BLOCKING_ON_BACK_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_ANI,     BOTH_STAND_BLOCKING_ON_BACK_ANI,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_YODA,    BOTH_STAND_BLOCKING_ON_BACK_YODA,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_VADER,   BOTH_STAND_BLOCKING_ON_BACK_VADER,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GALEN,   BOTH_STAND_BLOCKING_ON_BACK_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_REY,     BOTH_STAND_BLOCKING_ON_BACK_REY,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_JANGO,   BOTH_STAND_BLOCKING_ON_BACK_JANGO,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_CAL,     BOTH_STAND_BLOCKING_ON_BACK_CAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_GRIEV,   BOTH_STAND_BLOCKING_ON_BACK_GRIEV,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_BACK_DOOKU,   BOTH_STAND_BLOCKING_ON_BACK_DOOKU,      qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_RIGHT,        BOTH_STAND_BLOCKING_ON_RIGHT,       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_BEN,    BOTH_STAND_BLOCKING_ON_RIGHT_BEN,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_YODA,   BOTH_STAND_BLOCKING_ON_RIGHT_YODA,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_VADER,  BOTH_STAND_BLOCKING_ON_RIGHT_VADER,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,  BOTH_STAND_BLOCKING_ON_RIGHT_GALEN,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_REY,    BOTH_STAND_BLOCKING_ON_RIGHT_REY,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_CAL,    BOTH_STAND_BLOCKING_ON_RIGHT_CAL,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,  BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,  BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT,         BOTH_STAND_BLOCKING_ON_LEFT,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_BEN,     BOTH_STAND_BLOCKING_ON_LEFT_BEN,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_YODA,    BOTH_STAND_BLOCKING_ON_LEFT_YODA,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_VADER,   BOTH_STAND_BLOCKING_ON_LEFT_VADER,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GALEN,   BOTH_STAND_BLOCKING_ON_LEFT_GALEN,     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_REY,     BOTH_STAND_BLOCKING_ON_LEFT_REY,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_CAL,     BOTH_STAND_BLOCKING_ON_LEFT_CAL,        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,   BOTH_STAND_BLOCKING_ON_LEFT_GRIEV,      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,   BOTH_STAND_BLOCKING_ON_LEFT_DOOKU,      qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_LEFT_ANI,     BOTH_STAND_BLOCKING_ON_LEFT_ANI,    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_RIGHT_ANI,    BOTH_STAND_BLOCKING_ON_RIGHT_ANI,   qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV, qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK,    BOTH_STAND_BLOCKING_ON_DUAL_BACK,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL, BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,   BOTH_STAND_BLOCKING_ON_DUAL_RIGHT,  qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT,    BOTH_STAND_BLOCKING_ON_DUAL_LEFT,   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL,qfalse,qfalse,qtrue,qfalse,0 },
	{ BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV, BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV,qfalse,qfalse,qtrue,qfalse,0 },

	{ BOTH_SABERDUALCROUCH,                BOTH_SABERDUALCROUCH,               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERDUALCROUCH_GALEN,                BOTH_SABERDUALCROUCH_GALEN,               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERDUALCROUCH_KOTOR,          BOTH_SABERDUALCROUCH_KOTOR,                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERDUALCROUCH_DF2,            BOTH_SABERDUALCROUCH_DF2,                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERSTAFFCROUCH,               BOTH_SABERSTAFFCROUCH,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERSTAFFCROUCH_BDROID,               BOTH_SABERSTAFFCROUCH_BDROID,              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SABERSTAFFCROUCH_KOTOR,         BOTH_SABERSTAFFCROUCH_KOTOR,                     qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK2,                          BOTH_WALK2,                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_ANI,                      BOTH_WALK2_ANI,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_BEN,                      BOTH_WALK2_BEN,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_YODA,                     BOTH_WALK2_YODA,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_VADER,                    BOTH_WALK2_VADER,                   qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_GALEN,                    BOTH_WALK2_GALEN,                                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_OBI3,                     BOTH_WALK2_OBI3,                                                        qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_REN,                      BOTH_WALK2_REN,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_REY,                      BOTH_WALK2_REY,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_JANGO,                    BOTH_WALK2_JANGO,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_BDROID,                   BOTH_WALK2_BDROID,                                                      qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_CAL,                      BOTH_WALK2_CAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_GRIEV,                    BOTH_WALK2_GRIEV,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_PAL,                      BOTH_WALK2_PAL,                                                         qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_DOOKU,                    BOTH_WALK2_DOOKU,                                                       qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK2_MAUL,                     BOTH_WALK2_MAUL,                                                        qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK_STAFF,                     BOTH_WALK_STAFF,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_AMD,                 BOTH_WALK_STAFF_AMD,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_BEN,                 BOTH_WALK_STAFF_BEN,                qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_PAL,                 BOTH_WALK_STAFF_PAL,                               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_STAFF_MAUL,                BOTH_WALK_STAFF_MAUL,                              qfalse, qfalse, qtrue, qfalse, 0 },

	{ BOTH_WALK_DUAL,                      BOTH_WALK_DUAL,                     qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_ANI,                  BOTH_WALK_DUAL_ANI,                 qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_GALEN,                BOTH_WALK_DUAL_GALEN,                               qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_BDROID,               BOTH_WALK_DUAL_BDROID,                                            qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_MAUL,                 BOTH_WALK_DUAL_MAUL,                                              qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_WALK_DUAL_AMD,                  BOTH_WALK_DUAL_AMD,                 qfalse, qfalse, qtrue, qfalse, 0 },

	// Jumps/swim for weaponBusy path
	{ BOTH_JUMP1,                          BOTH_JUMP1,                         qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_ANI,                      BOTH_JUMP1_ANI,                     qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_YODA,                     BOTH_JUMP1_YODA,                    qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_VADER,                    BOTH_JUMP1_VADER,                                      qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_GALEN,                    BOTH_JUMP1_GALEN,                                                        qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_JUMP1_MAUL,                     BOTH_JUMP1_MAUL,                                                                           qfalse, qfalse, qtrue, qfalse, 100 },
	{ BOTH_SWIM_IDLE1,                     BOTH_SWIM_IDLE1,                    qfalse, qfalse, qtrue, qfalse, 0 },
	{ BOTH_SWIMFORWARD,                    BOTH_SWIMFORWARD,                   qfalse, qfalse, qtrue, qfalse, 0 },
};
// --- Funktion PM_Animationstyletable: bg_pmove.cpp:253-296
static animFlags_t PM_Animationstyletable(const pmove_t* pm)
{
	animFlags_t flags{};
	if (!pm || !pm->gent || !pm->gent->client)
	{
		Com_Printf("PM_Animationstyletable: pm or pm->gent->client is null\n");
		return flags;
	}

	const int style = pm->gent->client->animationstyle;

	// Helper macro: match either client style or cvar override
#define MATCH(s) (style == (s)) // the character's own style only: g_animationstyle no longer overrides it (DH 2026-11-02)

	if (MATCH(CS_DEFAULT))        flags.isDefault = qtrue;
	if (MATCH(CS_ANAKIN))         flags.isAnakin = qtrue;
	if (MATCH(CS_BATTLEDROID))    flags.isBattleDroid = qtrue;
	if (MATCH(CS_BENKENOBI))      flags.isBenKenobi = qtrue;
	if (MATCH(CS_CAL_KESTIS))     flags.isCalKestis = qtrue;
	if (MATCH(CS_CLONETROOPER))   flags.isCloneTrooper = qtrue;
	if (MATCH(CS_DARKFORCES2))    flags.isDarkForces2 = qtrue;
	if (MATCH(CS_COUNT_DOOKU))    flags.isCountDooku = qtrue;
	if (MATCH(CS_GALEN_MAREK))    flags.isGalenMarek = qtrue;
	if (MATCH(CS_QUI_GON_JINN))   flags.isQuiGonJinn = qtrue;
	if (MATCH(CS_GRIEVOUS))       flags.isGrievous = qtrue;
	if (MATCH(CS_JANGO))          flags.isJango = qtrue;
	if (MATCH(CS_KOTOR))          flags.isKotor = qtrue;
	if (MATCH(CS_LUKE_SKYWALKER)) flags.isLukeSkywalker = qtrue;
	if (MATCH(CS_MACE_WINDU))     flags.isMaceWindu = qtrue;
	if (MATCH(CS_MAUL))           flags.isMaul = qtrue;
	if (MATCH(CS_MOVIEDUELS))     flags.isMovieDuels = qtrue;
	if (MATCH(CS_OBIWAN))         flags.isObiWan = qtrue;
	if (MATCH(CS_OBIWAN_EP3))     flags.isObiWanEP3 = qtrue;
	if (MATCH(CS_PALPATINE))      flags.isPalpatine = qtrue;
	if (MATCH(CS_REBELS))         flags.isRebels = qtrue;
	if (MATCH(CS_KYLO_REN))       flags.isKyloRen = qtrue;
	if (MATCH(CS_REY))            flags.isRey = qtrue;
	if (MATCH(CS_VADER))          flags.isVader = qtrue;
	if (MATCH(CS_YODA))           flags.isYoda = qtrue;

#undef MATCH

	return flags;
}
// --- Funktion PM_WeaponLightsaber: bg_pmove.cpp:29356-31145
static void PM_WeaponLightsaber(void)
{
	// ----------------------------------------------------------------------
	// Local state and precomputed flags
	// ----------------------------------------------------------------------
	qboolean delayed_fire = qfalse;
	qboolean anim_level_overridden = qfalse;
	int      anim = -1;
	int      newmove = LS_NONE;

	animFlags_t flags = PM_Animationstyletable(pm);

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = (((pm->cmd.buttons & BUTTON_WALKING) != 0) && (is_holding_block_button)) ? qtrue : qfalse;

	// Defensive: ensure pm and pm->ps exist before any dereference.
	if (!pm || !pm->ps)
	{
		return;
	}

	// Defensive: ensure gent exists before any gent-based logic.
	if (!pm->gent)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Special NPC classes that use their own saber logic
	// ----------------------------------------------------------------------
	if (pm->gent
		&& pm->gent->client
		&& (pm->gent->client->NPC_class == CLASS_SABER_DROID || pm->gent->client->NPC_class == CLASS_SBD))
	{
		//Saber droid does it's own attack logic
		PM_SaberDroidWeapon();
		return;
	}

	// ----------------------------------------------------------------------
	// Don't allow attack until all buttons are up after respawn.
	// ----------------------------------------------------------------------
	if (pm->ps->pm_flags & PMF_RESPAWNED)
	{
		return;
	}

	// ----------------------------------------------------------------------
	// Camera / preblock interruption logic
	// ----------------------------------------------------------------------
	if (!in_camera)
	{
		if (g_SerenityJediEngineMode->integer >= 0)
		{
			// Preblocks can be interrupted by attack input.
			if (PM_SaberInParry(pm->ps->saberMove) &&
				(pm->ps->userInt3 & (1 << FLAG_PREBLOCK)) &&
				((pm->cmd.buttons & BUTTON_ALT_ATTACK) || (pm->cmd.buttons & BUTTON_ATTACK)))
			{
				// Interrupting a preblock.
				pm->ps->weaponTime = 0;
				pm->ps->torsoAnimTimer = 0;
			}
		}

		// NPCs: always return to ready when attack is released and not in special states.
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			if (!(pm->cmd.buttons & BUTTON_ATTACK) &&
				!PM_SaberInSpecial(pm->ps->saberMove) &&
				!PM_SaberInStart(pm->ps->saberMove) &&
				!PM_SaberInTransition(pm->ps->saberMove) &&
				!PM_SaberInAttack(pm->ps->saberMove) &&
				pm->ps->saberMove > LS_PUTAWAY_YODA)
			{
				// Always return to ready when attack is released...
				PM_SetSaberMove(LS_READY);
				return;
			}
		}
	}

	// ----------------------------------------------------------------------
	// Dead player: stop saber sounds and exit.
	// ----------------------------------------------------------------------
	if (pm->ps->stats[STAT_HEALTH] <= 0)
	{
		if (pm->gent)
		{
			pm->gent->s.loopSound = 0;
		}
		return;
	}

	// ----------------------------------------------------------------------
	// WeaponTime handling and special pull attack while busy.
	// ----------------------------------------------------------------------
	if (pm->ps->weaponTime > 0)
	{
		const saberMoveName_t pullmove = PM_CheckPullAttack();
		if (pullmove != LS_NONE)
		{
			pm->ps->weaponTime = 0;
			pm->ps->torsoAnimTimer = 0;
			pm->ps->legsAnimTimer = 0;

			pm->ps->weaponstate = WEAPON_READY;
			PM_SetSaberMove(pullmove);
			return;
		}

		pm->ps->weaponTime -= pml.msec;

		if (is_holding_block_button)
		{ // keep him in the blocking pose until he can attack again
			PM_SetAnim(pm, SETANIM_FLAG_NORMAL, saberMoveData[pm->ps->saberMove].animToUse, saberMoveData[pm->ps->saberMove].animSetFlags | SETANIM_FLAG_HOLD);
			return;
		}
	}
	else
	{
		// Allow kicks when weaponTime is clear.
		if ((pm->cmd.buttons & BUTTON_KICK) &&
			(pm->ps->communicatingflags & (1 << CF_KICKING)) &&
			pm->gent->client &&
			pm->gent->client->NPC_class != CLASS_DROIDEKA)
		{
			pm->ps->weaponTime = 0;
			PM_MeleeMoveForConditions();
			return;
		}

		pm->ps->weaponstate = WEAPON_READY;
	}

	// ----------------------------------------------------------------------
	// Saber style overrides based on weapons and saber configuration.
	// ----------------------------------------------------------------------
	if ((pm->ps->weapon == WP_SCEPTER) &&
		!pm->ps->dualSabers &&
		pm->gent &&
		pm->gent->weaponModel[1])
	{
		// Holding scepter in left hand, use dual style.
		pm->ps->saberAnimLevel = SS_DUAL;
		anim_level_overridden = qtrue;
	}
	else if (pm->ps->saber[0].singleBladeStyle != SS_NONE &&
		!pm->ps->dualSabers &&
		pm->ps->saber[0].blade[0].active &&
		!pm->ps->saber[0].blade[1].active)
	{
		// Single-blade staff: force specified single-blade style.
		pm->ps->saberAnimLevel = pm->ps->saber[0].singleBladeStyle;
		anim_level_overridden = qtrue;
	}
	else if (pm->gent
		&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) // bug fix 2026-11-10: cg.saberAnimLevelPending is the player's style; for NPCs it skipped the checks below, so a dual / staff NPC kept a single-saber style (e.g. fast) whenever the player used dual or staff
		&& cg.saberAnimLevelPending != pm->ps->saberAnimLevel
		&& WP_SaberStyleValidForSaber(pm->gent, cg.saberAnimLevelPending))
	{
		// Pending style is valid; do not treat as override.
		anim_level_overridden = qfalse;
	}
	else if (pm->gent
		&& (WP_SaberStyleValidForSaber(pm->gent, pm->ps->saberAnimLevel)
			|| WP_UseFirstValidSaberStyle(pm->gent, &pm->ps->saberAnimLevel)))
	{
		// Current style invalid; switched to a valid one.
		anim_level_overridden = qtrue;
	}
	else if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].Active())
		{
			//if second saber is on, must use dual style
			pm->ps->saberAnimLevel = SS_DUAL;
			anim_level_overridden = qtrue;
		}
		else if (pm->ps->saber[0].Active())
		{
			//with only one saber on, use fast style
			pm->ps->saberAnimLevel = SS_FAST;
			anim_level_overridden = qtrue;
		}
	}

	// ----------------------------------------------------------------------
	// Pending style changes from cgame (player-controlled only).
	// ----------------------------------------------------------------------
	if (!anim_level_overridden)
	{
		if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
			cg.saberAnimLevelPending > SS_NONE &&
			cg.saberAnimLevelPending != pm->ps->saberAnimLevel)
		{
			if (!PM_SaberInStart(pm->ps->saberMove) &&
				!PM_SaberInTransition(pm->ps->saberMove) &&
				!PM_SaberInAttack(pm->ps->saberMove))
			{
				//don't allow changes when in the middle of an attack set...(or delay the change until it's done)
				pm->ps->saberAnimLevel = cg.saberAnimLevelPending;
			}
		}
	}
	else if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		// Inform cgame of overridden saberAnimLevel.
		cg.saberAnimLevelPending = pm->ps->saberAnimLevel;
	}

	// ----------------------------------------------------------------------
	// Knockdown / roll logic and roll-stab.
	// ----------------------------------------------------------------------
	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		if ((pm->ps->legsAnim == BOTH_ROLL_F ||
			pm->ps->legsAnim == BOTH_ROLL_F1 ||
			pm->ps->legsAnim == BOTH_ROLL_F2) &&
			pm->ps->legsAnimTimer <= 250)
		{
			if ((pm->cmd.buttons & BUTTON_ATTACK) || PM_NPCCheckAttackRoll())
			{
				if (PM_CanDoRollStab())
				{
					//okay to do roll-stab
					PM_SetSaberMove(LS_ROLL_STAB);
					WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
				}
			}
		}
		return;
	}

	// ----------------------------------------------------------------------
	// Saber lock: clear move and exit.
	// ----------------------------------------------------------------------
	if (PM_SaberLocked())
	{
		pm->ps->saberMove = LS_NONE;
		return;
	}

	// ----------------------------------------------------------------------
	// Long jump / upside-down hold restrictions.
	// ----------------------------------------------------------------------
	if (pm->ps->torsoAnim == BOTH_FORCELONGLEAP_LAND ||
		pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_LAND ||
		(pm->ps->torsoAnim == BOTH_FORCELONGLEAP_START &&
			!(pm->cmd.buttons & BUTTON_ATTACK)) ||
		(pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START &&
			!(pm->cmd.buttons & BUTTON_ATTACK)))
	{
		//if you're in the long-jump and you're not attacking (or are landing), you're not doing anything
		if (pm->ps->torsoAnimTimer)
		{
			return;
		}
	}

	if (pm->ps->legsAnim == BOTH_FLIP_HOLD7 &&
		!(pm->cmd.buttons & BUTTON_ATTACK))
	{
		//if you're in the upside-down attack hold, don't do anything unless you're attacking
		return;
	}

	// ----------------------------------------------------------------------
	// Kicking anims: no interruptions until legsAnimTimer clears.
	// ----------------------------------------------------------------------
	if (PM_KickingAnim(pm->ps->legsAnim) ||
		PM_KickingAnim(pm->ps->torsoAnim))
	{
		if (pm->ps->legsAnimTimer > 0)
		{
			return;
		}

		pm->ps->saberMove = LS_READY;
		pm->ps->weaponTime = 0;
	}

	// ----------------------------------------------------------------------
	// Forced next saber move (saberMoveNext).
	// ----------------------------------------------------------------------
	if (pm->ps->saberMoveNext != LS_NONE &&
		(pm->ps->saberMove == LS_READY || pm->ps->saberMove == LS_NONE))
	{
		//something is forcing us to set a specific next saberMove
		PM_SetSaberMove(static_cast<saberMoveName_t>(pm->ps->saberMoveNext));
		pm->ps->saberMoveNext = LS_NONE;
		return;
	}

	// ----------------------------------------------------------------------
	// Saber in water: clear attack-related buttons.
	// ----------------------------------------------------------------------
	if (pm->ps->saberEventFlags & SEF_INWATER)
	{
		pm->cmd.buttons &= ~(BUTTON_ATTACK | BUTTON_ALT_ATTACK | BUTTON_FORCE_FOCUS | BUTTON_DASH);
	}

	// ----------------------------------------------------------------------
	// Saber-in-flight / guiding logic (pre-attack).
	// ----------------------------------------------------------------------
	qboolean saber_in_air = qtrue;

	if (!PM_SaberInBrokenParry(pm->ps->saberMove) &&
		pm->ps->saberBlocked != BLOCKED_PARRY_BROKEN &&
		!PM_DodgeAnim(pm->ps->torsoAnim) &&
		pm->ps->weaponstate != WEAPON_CHARGING_ALT &&
		pm->ps->weaponstate != WEAPON_CHARGING)
	{
		if (pm->ps->saberInFlight)
		{
			const int entNum = pm->ps->saberEntityNum;

			// Valid entity index (avoid world entity and invalid slots)
			if (entNum > 0 && entNum < ENTITYNUM_WORLD)
			{
				gentity_t* saberEnt = &g_entities[entNum];

				if (saberEnt->inuse &&
					saberEnt->s.pos.trType == TR_STATIONARY)
				{
					saber_in_air = qfalse;
				}
			}

			if (pm->ps->weaponTime <= 0 ||
				pm->ps->weaponstate != WEAPON_FIRING)
			{
				if (pm->ps->weapon != pm->cmd.weapon)
				{
					PM_BeginWeaponChange(pm->cmd.weapon);
				}
			}
			else if (pm->ps->weapon == WP_SABER &&
				(!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
			{
				if (saber_in_air)
				{
					if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
					{
						if (pm->ps->torsoAnim != BOTH_LOSE_SABER &&
							!PM_SaberInMassiveBounce(pm->ps->torsoAnim) ||
							!pm->ps->torsoAnimTimer)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isYoda == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isVader == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isGalenMarek == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isMaul == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
					}
				}
				return;
			}
		}
	}

	// ----------------------------------------------------------------------
	// Fire delay logic (delayed_fire flag).
	// ----------------------------------------------------------------------
	if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
	{
		pm->gent->client->fireDelay -= pml.msec;
		if (pm->gent->client->fireDelay <= 0)
		{
			//just finished delay timer
			pm->gent->client->fireDelay = 0;
			delayed_fire = qtrue;
		}
	}

	// ----------------------------------------------------------------------
	// Clear saber block state and check locked anims / blocking.
	// ----------------------------------------------------------------------
	PM_CheckClearSaberBlock();

	if (PM_LockedAnim(pm->ps->torsoAnim) &&
		pm->ps->torsoAnimTimer)
	{
		//can't interrupt these anims ever
		return;
	}

	if ((PM_SuperBreakLoseAnim(pm->ps->torsoAnim) ||
		PM_SuperBreakWinAnim(pm->ps->torsoAnim))
		&& pm->ps->torsoAnimTimer)
	{
		//don't interrupt these anims
		return;
	}

	if (PM_SaberBlocking())
	{
		//busy blocking, don't do attacks
		return;
	}

	// ----------------------------------------------------------------------
	// Weapon change logic (when not firing/charging).
	// ----------------------------------------------------------------------
	if (pm->ps->saberEntityNum)
	{ //only check if we have our saber with us
		if (pm->ps->weaponTime <= 0 && pm->ps->torsoAnimTimer <= 0)
		{
			if (pm->ps->weapon != pm->cmd.weapon)
			{
				PM_BeginWeaponChange(pm->cmd.weapon);
			}
		}
	}

	// ----------------------------------------------------------------------
	// WeaponTime > 0: special kick / pull-attack handling.
	// ----------------------------------------------------------------------
	if (pm->ps->weaponTime > 0)
	{
		if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
			PM_SaberInReturn(pm->ps->saberMove) &&
			pm->ps->saberBlocked == BLOCKED_NONE &&
			!(pm->cmd.buttons & BUTTON_ATTACK) &&
			(pm->cmd.forwardmove || pm->cmd.rightmove) &&
			(pm->ps->communicatingflags & (1 << CF_KICKING)))
		{
			if (PM_CheckAltKickAttack())
			{
				//allow them to do the kick now!
				pm->ps->weaponTime = 0;
				PM_CheckKick();
				return;
			}
		}
		else
		{
			if (!pm->cmd.rightmove &&
				!pm->cmd.forwardmove &&
				(pm->cmd.buttons & BUTTON_ATTACK))
			{
				if (!g_saberNewControlScheme->integer)
				{
					const saberMoveName_t pullAtk = PM_CheckPullAttack();
					if (pullAtk != LS_NONE)
					{
						PM_SetSaberMove(pullAtk);
						pm->ps->weaponstate = WEAPON_FIRING;
						return;
					}
				}
			}
			else
			{
				return;
			}
		}
	}

	// *********************************************************
	// WEAPON_DROPPING
	// *********************************************************

	// change weapon if time
	if (pm->ps->weaponstate == WEAPON_DROPPING)
	{
		PM_FinishWeaponChange();
		return;
	}

	// *********************************************************
	// WEAPON_RAISING
	// *********************************************************
	if (pm->ps->weaponstate == WEAPON_RAISING)
	{
		//Just selected the weapon
		pm->ps->weaponstate = WEAPON_IDLE;

		if (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent))
		{// player only
			if (!(is_holding_block_button))
			{
				switch (pm->ps->legsAnim)
				{
				case BOTH_WALK1:
				case BOTH_WALK1_YODA:
				case BOTH_WALK1_MDA:
				case BOTH_WALK1_MDA_PAL:
				case BOTH_WALK1_MDA_BDROID:
				case BOTH_WALK2:
				case BOTH_WALK2_YODA:
				case BOTH_WALK2_VADER:
				case BOTH_WALK2_GALEN:
				case BOTH_WALK2_OBI3:
				case BOTH_WALK2_REN:
				case BOTH_WALK2_REY:
				case BOTH_WALK2_JANGO:
				case BOTH_WALK2_BDROID:
				case BOTH_WALK2_CAL:
				case BOTH_WALK2_GRIEV:
				case BOTH_WALK2_PAL:
				case BOTH_WALK2_DOOKU:
				case BOTH_WALK2_MAUL:
				case BOTH_WALK1_VADER:
				case BOTH_WALK1_GALEN:
				case BOTH_WALK1_OBI3:
				case BOTH_WALK1_REN:
				case BOTH_WALK1_REY:
				case BOTH_WALK1_JANGO:
				case BOTH_WALK1_BDROID:
				case BOTH_WALK1_CAL:
				case BOTH_WALK1_GRIEV:
				case BOTH_WALK1_PAL:
				case BOTH_WALK1_DOOKU:
				case BOTH_WALK1_MAUL:
				case BOTH_WALK_STAFF:
				case BOTH_WALK_STAFF_BEN:
				case BOTH_WALK_STAFF_PAL:
				case BOTH_WALK_STAFF_MAUL:
				case BOTH_WALK_STAFF_AMD:
				case BOTH_WALK_DUAL:
				case BOTH_WALK_DUAL_AMD:
				case BOTH_WALKBACK1:
				case BOTH_WALKBACK1_VADER:
				case BOTH_WALKBACK1_GRIEV:
				case BOTH_WALKBACK_PISTOL:
				case BOTH_WALKBACK_BLASTER:
				case BOTH_WALKBACK_HEAVY:
				case BOTH_WALKBACK_GRENADE:
				case BOTH_WALKBACK2:
				case BOTH_WALKBACK2_YODA:
				case BOTH_WALKBACK2_GRIEV:
				case BOTH_WALKBACK_STAFF:
				case BOTH_WALKBACK_STAFF_MAUL:
				case BOTH_WALKBACK_DUAL:
				case BOTH_WALKBACK_DUAL_GALEN:
				case BOTH_WALKBACK_DUAL_MAUL:
				case BOTH_WALKBACK_DUALPISTOL:
				case BOTH_RUN1:
				case BOTH_RUN1_YODA:
				case BOTH_RUN1_VADER:
				case BOTH_RUN1_PAL:
				case BOTH_RUN1_MAUL:
				case BOTH_RUN1_OBI3:
				case BOTH_RUN1_REY:
				case BOTH_RUN1_BDROID:
				case BOTH_RUN1_GRIEV:
				case BOTH_SPRINT:
				case BOTH_SPRINT_BEN:
				case BOTH_SPRINT_YODA:
				case BOTH_SPRINT_VADER:
				case BOTH_SPRINT_GALEN:
				case BOTH_SPRINT_BDROID:
				case BOTH_SPRINT_GRIEV:
				case BOTH_SPRINT_PAL:
				case BOTH_SPRINT_MAUL:
				case BOTH_SPRINT_SINGLE_LIGHTSABER:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_BEN:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_REN:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_PAL:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL:
				case BOTH_SPRINT_STAFF_LIGHTSABER:
				case BOTH_SPRINT_DUAL_LIGHTSABER:
				case BOTH_SPRINT_DUAL_LIGHTSABER_BEN:
				case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
				case BOTH_SPRINT_DUAL_LIGHTSABER_BDROID:
				case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
				case BOTH_SPRINT_DUAL_LIGHTSABER_MAUL:
				case BOTH_RUN2:
				case BOTH_RUN2_YODA:
				case BOTH_RUN_STAFF:
				case BOTH_RUN_STAFF_BEN:
				case BOTH_RUN_STAFF_MAUL:
				case BOTH_RUN_STAFF_REY:
				case BOTH_RUN_STAFF_BDROID:
				case BOTH_RUN_DUAL:
				case BOTH_RUN_DUAL_BEN:
				case BOTH_RUNBACK1:
				case BOTH_RUNBACK1_VADER:
				case BOTH_RUNBACK2:
				case BOTH_RUNBACK2_YODA:
				case BOTH_RUNBACK2_VADER:
				case BOTH_RUNBACK2_GALEN:
				case BOTH_RUNBACK2_GRIEV:
				case BOTH_RUNBACK_DUAL_GALEN:
				case BOTH_RUNBACK_STAFF:
				case BOTH_RUNBACK_STAFF_MAUL:
				case BOTH_MENUIDLE1:
				case BOTH_SABERSINGLECROUCH:
				case BOTH_SABERSINGLECROUCH_ANI:
				case BOTH_SABERSINGLECROUCH_VADER:
				case BOTH_SABERSINGLECROUCH_OBI:
				case BOTH_SABERSINGLECROUCH_DF2:
				case BOTH_SABERSINGLECROUCH_OBI3:
				case BOTH_SABERSINGLECROUCH_REN:
				case BOTH_SABERSINGLECROUCH_REY:
				case BOTH_SABERDUALCROUCH:
				case BOTH_SABERDUALCROUCH_GALEN:
				case BOTH_SABERDUALCROUCH_KOTOR:
				case BOTH_SABERDUALCROUCH_DF2:
				case BOTH_SABERSTAFFCROUCH:
				case BOTH_SABERSTAFFCROUCH_BDROID:
				case BOTH_SABERSTAFFCROUCH_KOTOR:
				case BOTH_WALK1_STICK:
				case BOTH_WALK1_STICK_YODA:
					//////////////////////////////////////////
						// ANAKIN
				case BOTH_WALK1_ANI:
				case BOTH_WALK2_ANI:
				case BOTH_WALK_DUAL_ANI:
				case BOTH_WALK_DUAL_GALEN:
				case BOTH_WALK_DUAL_BDROID:
				case BOTH_WALK_DUAL_MAUL:
				case BOTH_RUN1_ANI:
				case BOTH_RUN2_ANI:
				case BOTH_RUN2_GALEN:
				case BOTH_RUN2_OBI3:
				case BOTH_RUN2_REN:
				case BOTH_RUN2_REY:
				case BOTH_RUN2_BDROID:
				case BOTH_RUN2_CAL:
				case BOTH_RUN2_GRIEV:
				case BOTH_RUN2_DOOKU:
				case BOTH_RUN_DUAL_ANI:
				case BOTH_RUN_DUAL_GALEN:
				case BOTH_RUN_DUAL_REY:
				case BOTH_RUN_DUAL_BDROID:
				case BOTH_RUN_STAFF_ANI:
				case BOTH_SPRINT_SINGLE_LIGHTSABER_ANI:
				case BOTH_SPRINT_STAFF_LIGHTSABER_ANI:
				case BOTH_SPRINT_STAFF_LIGHTSABER_GALEN:
				case BOTH_SPRINT_STAFF_LIGHTSABER_BDROID:
				case BOTH_SPRINT_STAFF_LIGHTSABER_CAL:
				case BOTH_SPRINT_STAFF_LIGHTSABER_PAL:
				case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
					//BENKENOBI
				case BOTH_RUN1_BEN:
				case BOTH_RUN2_BEN:
				case BOTH_WALK1_BEN:
				case BOTH_WALK2_BEN:
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					break;
				default:;
					anim = PM_ReadyPoseForSaberAnimLevel();
					if (anim != -1)
					{
						PM_SetAnim(pm, SETANIM_TORSO, anim, SETANIM_FLAG_NORMAL);
					}
					break;
				}
			}
			else
			{
				if (is_walking_and_blocking)
				{
					if (pm->ps->saberAnimLevel == SS_DUAL)
					{
						if (g_SerenityJediEngineMode->integer == 2)
						{
							anim = PM_BlockingPoseForSaberAnimLevelDualAMD();
						}
						else
						{
							anim = PM_BlockingPoseForSaberAnimLevelDualMD();
						}
					}
					else if (pm->ps->saberAnimLevel == SS_STAFF)
					{
						if (g_SerenityJediEngineMode->integer == 2)
						{
							anim = PM_BlockingPoseForSaberAnimLevelStaffAMD();
						}
						else
						{
							anim = PM_BlockingPoseForSaberAnimLevelStaffMD();
						}
					}
					else
					{
						if (g_SerenityJediEngineMode->integer == 2)
						{
							anim = PM_BlockingPoseForSaberAnimLevelSingleAMD();
						}
						else
						{
							anim = PM_BlockingPoseForSaberAnimLevelSingleMD();
						}
					}
				}
				// 2026-11-10 (audit): removed an "else PM_ReadyPoseForSaberAnimLevel();" here (it threw the pose away)
			}
		}
		else
		{
			qboolean in_air = qtrue;

			if (pm->ps->saberInFlight)
			{
				if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
					pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
					PM_DodgeAnim(pm->ps->torsoAnim))
				{
					in_air = qfalse;
				}

				const int entNum = pm->ps->saberEntityNum;

				if (entNum > 0 && entNum < ENTITYNUM_WORLD)
				{
					gentity_t* saberEnt = &g_entities[entNum];

					if (saberEnt->inuse &&
						saberEnt->s.pos.trType == TR_STATIONARY)
					{
						in_air = qfalse;
					}
				}
			}

			if (pm->ps->weapon == WP_SABER
				&& pm->ps->saberInFlight
				&& in_air
				&& (!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
			{
				//guiding saber
				if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
				{
					//don't interrupt a force power anim
					if (pm->ps->torsoAnim != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(pm->ps->torsoAnim)
						|| !pm->ps->torsoAnimTimer)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isYoda == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isVader == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isGalenMarek == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isMaul == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
			}
			else
			{
				PM_SetSaberMove(LS_READY);
			}
		}
		return;
	}

	// *********************************************************
	// Check for WEAPON ATTACK (Kata, kicks, upside-down attacks)
	// *********************************************************
	if (PM_CanDoKata())
	{
		PM_KataAnimationStyle();
	}

	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
		PM_CheckAltKickAttack() &&
		(pm->ps->communicatingflags & (1 << CF_KICKING)))
	{
		//trying to do a kick
		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			PM_SetSaberMove(LS_SPINATTACK);
			return;
		}

		PM_CheckKick();
		return;
	}

	if (PM_CheckUpsideDownAttack())
	{
		return;
	}

	// *********************************************************
	// Main saber attack logic (only if not in delayed-fire state)
	// *********************************************************
	if (!delayed_fire)
	{
		// Current saber move index (logical saber state).
		int curmove = 0;

		// Start with the current move, and cross-index it with the current control states.
		if (pm->ps->saberMove > LS_NONE && pm->ps->saberMove < LS_MOVE_MAX)
		{
			// Valid saber move in range, use it as our current move.
			curmove = static_cast<int>(pm->ps->saberMove);
		}
		else
		{
			// No valid saber move, default to ready stance.
			curmove = LS_READY;
		}

		// ----------------------------------------------------------------------
		// Special case: certain jump/leap attacks must always transition back to
		// a ready state when this block runs.
		// ----------------------------------------------------------------------
		if (curmove == LS_A_JUMP_T__B_ ||
			(pm->ps->torsoAnim == BOTH_FORCELEAP2_T__B_ || pm->ps->torsoAnim == BOTH_FORCELEAP2_T__B__PAL) ||
			pm->ps->torsoAnim == BOTH_FORCELEAP_PALP)
		{
			// Must transition back to ready from these animations.
			newmove = LS_R_T2B;
		}
		// ----------------------------------------------------------------------
		// Attack release / non-attacking logic:
		// This section dictates what happens when you stop holding down attack
		// or are blocking/walking-blocking instead of attacking.
		// ----------------------------------------------------------------------
		else if (!(pm->cmd.buttons & BUTTON_ATTACK) ||
			is_holding_block_button ||
			is_walking_and_blocking ||
			is_holding_block_button_and_attack)
		{
			// Not attacking: clear weaponTime so we can transition cleanly.
			pm->ps->weaponTime = 0;

			// keep the weapon in the firing state.
			if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
			{
				// Still firing.
				pm->ps->weaponstate = WEAPON_FIRING;
			}
			else if (pm->ps->weaponstate != WEAPON_READY)
			{
				// Not firing and not ready, so go to idle.
				pm->ps->weaponstate = WEAPON_IDLE;
			}

			// ------------------------------------------------------------------
			// Check for finishing an animation if necessary.
			// ------------------------------------------------------------------

			// g_SerenityJediEngineMode 0 = base JKA (2026-11-09, DH; as OpenJK): a tap of attack is a full swing, so when
			// the player lets go of attack (and isn't blocking) he follows through like an NPC in cases 1 and 3 below.
			// Modes 1 and 2 (hold to attack): letting go in the wind-up or a transition is an attack fake.
			const qboolean jka_follow_through = g_SerenityJediEngineMode->integer == 0
				&& !is_holding_block_button && !is_holding_block_button_and_attack ? qtrue : qfalse;

			// Case 1: We started a swing (LS_S_*), must continue from here.
			if (curmove >= LS_S_TL2BR && curmove <= LS_S_T2B)
			{
				// NPCs never do attack fakes, they always follow through.
				if ((pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) || jka_follow_through)
				{
					// NPC: convert start-swing to actual attack swing.
					newmove = LS_A_TL2BR + (curmove - LS_S_TL2BR);
				}
				else
				{
					// Player: perform an attack fake, returning to a block/ready quad.
					newmove = PM_ReturnforQuad(saberMoveData[curmove].endQuad);

					// 2026-11-10 (mode 2, as SJE): a feint (letting go of attack in the wind-up) costs 1 fatigue, as a swing does
					if (g_SerenityJediEngineMode->integer == 2 && pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
					{
						pm->ps->saberFatigueChainCount++;
					}
				}
			}
			// Case 2: We finished an attack (LS_A_*), must continue into a return move.
			else if (curmove >= LS_A_TL2BR && curmove <= LS_A_T2B)
			{
				// Finished an attack, must continue from here into the matching ready move.
				newmove = LS_R_TL2BR + (curmove - LS_A_TL2BR);
			}
			// Case 3: We are in a transition move.
			else if (PM_SaberInTransition(curmove))
			{
				// In a transition, must play sequential attack or exit.
				if ((pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) || jka_follow_through)
				{
					// NPCs never stop attacking mid-attack, just follow through.
					newmove = saberMoveData[curmove].chain_attack;
				}
				else
				{
					// Player: exit out of transition without attacking, return to quad.
					newmove = PM_ReturnforQuad(saberMoveData[curmove].endQuad);
				}
			}
			// Case 4: We are in a bounce state.
			else if (PM_SaberInBounce(curmove))
			{
				// In a bounce. 2026-11-10 (mode 2, as SJE; DH: NPCs must not swing spam): NPCs chained straight into
				// another attack here with no attack input; in mode 2 they follow their input as players do (their AI
				// holds the next swing until the blocker's block has finished, AI_Jedi.cpp).
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() && g_SerenityJediEngineMode->integer != 2)
				{
					// NPCs must play sequential attack from a bounce.
					if (PM_SaberKataDone(LS_NONE, LS_NONE))
					{
						// Done with this kata, must return to ready before attacking again.
						newmove = saberMoveData[curmove].chain_idle;
					}
					else
					{
						// Okay to chain to another attack.
						newmove = saberMoveData[curmove].chain_attack;

						// We assume they're attacking, even if input says otherwise.
						pm->ps->saberAttackChainCount++;

						if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
						{
							pm->ps->saberFatigueChainCount++;
						}
					}
				}
				else
				{
					// Player: bounce without chaining, return to idle.
					newmove = saberMoveData[curmove].chain_idle; // Not attacking, so don't chain.
				}
			}
			// Case 5: No special state, just return to ready and exit.
			else
			{
				// No valid continuation state, reset saber move to ready and exit.
				if (pm->ps->saberBlockingTime > cg.time)
				{
					PM_SetSaberMove(LS_READY);
				}
				return;
			}
		}
		// ----------------------------------------------------------------------
		// Saber NPCs (mode 2, g_saberAITactics 1, 2026-11-09, as SJE) sometimes feint when their wind-up ends and the
		// player turtles: WP_SaberAIFeintWanted (wp_saberblocking.cpp) rolls the chance and keeps the cooldown.
		// PM_DoFake refuses NPCs, so this uses the NPC fake (PM_DoAI_Fake).
		// ----------------------------------------------------------------------
		else if ((pm->cmd.buttons & BUTTON_ATTACK)
			&& curmove >= LS_S_TL2BR && curmove <= LS_S_T2B
			&& g_SerenityJediEngineMode->integer == 2
			&& pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()
			&& pm->gent && pm->gent->NPC
			&& WP_SaberAIFeintWanted(pm->gent))
		{
			if (pm->ps->weaponstate != WEAPON_READY)
			{
				pm->ps->weaponstate = WEAPON_IDLE;
			}
			newmove = PM_DoAI_Fake(curmove);
			if (newmove == LS_NONE)
			{
				// No fake movement available, just do the actual attack.
				newmove = LS_A_TL2BR + (curmove - LS_S_TL2BR);
			}
		}
		// ----------------------------------------------------------------------
		// Attack + Use: fancy faking logic (attack fakes while holding USE).
		// Only applies to players (clients) or controlled entities.
		// ----------------------------------------------------------------------
		else if ((pm->cmd.buttons & BUTTON_ATTACK) &&
			(pm->cmd.buttons & BUTTON_USE) &&
			(pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
		{
			// Do some fancy faking stuff.
			// If we are not in weapon-ready state, go to idle before faking.
			if (pm->ps->weaponstate != WEAPON_READY)
			{
				pm->ps->weaponstate = WEAPON_IDLE;
			}

			// Check for finishing an animation if necessary.

			// Case 1: Started a swing (LS_S_*), allow the player to fake into another transition.
			if (curmove >= LS_S_TL2BR && curmove <= LS_S_T2B)
			{
				// Attempt to fake from the current move.
				newmove = PM_DoFake(curmove);

				if (newmove == LS_NONE)
				{
					// No fake movement available, just do the actual attack.
					newmove = LS_A_TL2BR + (curmove - LS_S_TL2BR);
				}
			}
			// Case 2: Finished an attack (LS_A_*), let attack code handle the next step.
			else if (curmove >= LS_A_TL2BR && curmove <= LS_A_T2B)
			{
				// Finished attack, let the main attack code handle chaining/returns.
				// (No explicit newmove here.)
			}
			// Case 3: In a transition, allow faking or normal chain attack.
			else if (PM_SaberInTransition(curmove))
			{
				// In a transition, must play sequential attack or fake.
				newmove = PM_DoFake(curmove);

				if (newmove == LS_NONE)
				{
					// No fake movement, use the normal chain attack.
					newmove = saberMoveData[curmove].chain_attack;
				}
			}
			// Case 4: In a bounce, but attack+use faking does not change bounce here.
			else if (PM_SaberInBounce(curmove))
			{
				// In a bounce; faking logic does not alter bounce in this branch.
			}
			// Case 5: Likely returning from a parry; no special fake logic.
			else
			{
				// Returning from a parry or neutral state; no fake transition here.
			}
		}

		// -----------------------------------------------------
		// Saber-in-flight guiding logic during attack press.
		// -----------------------------------------------------
		qboolean in_air = qtrue;

		if (pm->ps->saberInFlight)
		{
			if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
				pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
				PM_DodgeAnim(pm->ps->torsoAnim))
			{
				in_air = qfalse;
			}

			const int entNum = pm->ps->saberEntityNum;

			if (entNum > 0 && entNum < ENTITYNUM_WORLD)
			{
				gentity_t* saberEnt = &g_entities[entNum];

				if (saberEnt->inuse &&
					saberEnt->s.pos.trType == TR_STATIONARY)
				{
					in_air = qfalse;
				}
			}
		}

		// If the saber is in flight and we are allowed to guide it, handle saber pull logic.
		if (pm->ps->weapon == WP_SABER
			&& pm->ps->saberInFlight
			&& in_air
			&& (!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
		{
			//guiding saber
			if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
			{
				//don't interrupt a force power anim
				if (pm->ps->torsoAnim != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(pm->ps->torsoAnim)
					|| !pm->ps->torsoAnimTimer)
				{
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isYoda == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (flags.isVader == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (flags.isGalenMarek == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (flags.isMaul == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
				}
			}
		}

		// ***************************************************
		// Pressing attack, so we must look up the proper attack move.
		// ***************************************************

		// If the previous attack is still in progress, keep firing and exit.
		else if (pm->ps->weaponTime > 0)
		{
			// Last attack is not yet complete; keep firing state and exit.
			pm->ps->weaponstate = WEAPON_FIRING;
			return;
		}
		else
		{
			// If true, we will apply the chosen anim to both torso and legs.
			qboolean both = qfalse;

			// ----------------------------------------------------------------------
			// Long-leap animations: restrict attacks during certain leap states.
			// ----------------------------------------------------------------------
			if (pm->ps->torsoAnim == BOTH_FORCELONGLEAP_ATTACK ||
				pm->ps->torsoAnim == BOTH_FORCELONGLEAP_ATTACK2 ||
				pm->ps->torsoAnim == BOTH_FORCELONGLEAP_LAND ||
				pm->ps->torsoAnim == BOTH_FORCELONGLEAP_LAND2 ||
				pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_ATTACK ||
				pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_LAND)
			{
				// Can't attack in these anims; exit early.
				return;
			}

			if (pm->ps->torsoAnim == BOTH_FORCELONGLEAP_START)
			{
				// Only one attack can be done from this anim, and only if timed correctly.
				if (pm->ps->torsoAnimTimer >= 200)
				{
					// Hit it early enough to do the leap attack.
					if (!pm->ps->SaberActive())
					{
						pm->ps->SaberActivate();
					}
					PM_SetSaberMove(LS_LEAP_ATTACK);
				}
				return;
			}

			if (pm->ps->torsoAnim == BOTH_FORCEJUMPDASH_START)
			{
				// The force jump dash: its own one attack, the same timing as the leap attack.
				if (pm->ps->torsoAnimTimer >= 200)
				{
					if (!pm->ps->SaberActive())
					{
						pm->ps->SaberActivate();
					}
					PM_SetSaberMove(LS_JUMPDASH_ATTACK);
				}
				return;
			}

			// ----------------------------------------------------------------------
			// From a parry or reflection, we can go directly into an attack.
			// ----------------------------------------------------------------------
			if (curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
			{
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					// NPCs: choose an attack based on the ending quad of the parry.
					newmove = PM_NPCSaberAttackFromBlock(saberMoveData[curmove].endQuad);
				}
				else
				{
					// Players: map the ending quad to a specific attack direction.
					switch (saberMoveData[curmove].endQuad)
					{
					case Q_T:
						newmove = LS_A_T2B;
						break;
					case Q_TR:
						newmove = LS_A_TR2BL;
						break;
					case Q_TL:
						newmove = LS_A_TL2BR;
						break;
					case Q_BR:
						newmove = LS_A_BR2TL;
						break;
					case Q_BL:
						newmove = LS_A_BL2TR;
						break;
					default:
						// Shouldn't be a parry that ends at L, R or B.
						break;
					}
				}
			}

			// If we already have a valid final LS_ move picked, try to get its anim.
			if (newmove != LS_NONE)
			{
				if (pm->gent && PM_HasAnimation(pm->gent, saberMoveData[newmove].animToUse))
				{
					anim = saberMoveData[newmove].animToUse;
				}
			}

			// ----------------------------------------------------------------------
			// If no anim has been chosen yet, determine the next move based on
			// current saber state, bounce/parry state, and movement input.
			// ----------------------------------------------------------------------
			if (anim == -1)
			{
				if (PM_SaberInTransition(curmove))
				{
					// In a transition, must play sequential attack.
					newmove = saberMoveData[curmove].chain_attack;
				}
				else if (curmove >= LS_S_TL2BR && curmove <= LS_S_T2B)
				{
					// Started a swing, must continue from here into the matching attack.
					newmove = LS_A_TL2BR + (curmove - LS_S_TL2BR);
				}
				else if (PM_SaberInBrokenParry(curmove))
				{
					// Broken parries must always return to ready.
					newmove = LS_READY;
				}
				else if (PM_SaberInBounce(curmove) && (pm->ps->userInt3 & (1 << FLAG_PARRIED)))
				{
					// Can't combo if we were parried; return to ready.
					newmove = LS_READY;
				}
				else
				{
					// ------------------------------------------------------------------
					// Get attack move from movement command and NPC/player logic.
					// ------------------------------------------------------------------
					const saberMoveName_t smart_dfa = PM_NPCSmartDFAMove(); // the AI chose a DFA (g_saberAIDFA, item 369)
					if (smart_dfa != LS_NONE)
					{
						newmove = smart_dfa;
					}
					else if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer() &&
						(Q_irand(0, pm->ps->forcePowerLevel[FP_SABER_OFFENSE] - 1) ||
							(pm->gent && pm->gent->enemy && pm->gent->enemy->client &&
								PM_InKnockDownOnGround(&pm->gent->enemy->client->ps)) ||
							(pm->ps->saberAnimLevel == SS_FAST && Q_irand(0, 1))))
					{
						// NPCs use more randomized attacks the more skilled they are.
						newmove = PM_NPCSaberAttackFromQuad(saberMoveData[curmove].endQuad);
					}
					else
					{
						// Players: choose attack based on movement input and current move.
						newmove = PM_SaberAttackForMovement(pm->cmd.forwardmove, pm->cmd.rightmove, curmove);

						// ------------------------------------------------------------------
						// Prevent repeating blocked attacks when fatigue is low.
						// ------------------------------------------------------------------
						if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_TEN)
						{
							if ((PM_SaberInBounce(curmove) || PM_SaberInBrokenParry(curmove)) &&
								saberMoveData[newmove].startQuad == saberMoveData[curmove].endQuad)
							{
								// This attack would repeat the last blocked direction; use default chain attack instead.
								newmove = saberMoveData[curmove].chain_attack;
							}
						}
						else
						{
							// ------------------------------------------------------------------
							// When fatigue is high, prevent similar attack directions to avoid
							// lightning-like bounce attacks.
							// ------------------------------------------------------------------
							if ((PM_SaberInBounce(curmove) || PM_SaberInParry(curmove)) &&
								newmove >= LS_A_TL2BR && newmove <= LS_A_T2B)
							{
								if (saberMoveData[newmove].startQuad == saberMoveData[curmove].endQuad)
								{
									// Can't attack in the same direction; force ready.
									newmove = LS_READY;
								}
							}
						}

						// Starting a new attack: remove the attack fake flag if set.
						if (pm && pm->ps && (pm->ps->userInt3 & (1 << FLAG_ATTACKFAKE)))
						{
							pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFAKE);
						}
					}

					// If kata is done, cannot chain this time; go to chain_idle.
					if (PM_SaberKataDone(curmove, newmove))
					{
						newmove = saberMoveData[curmove].chain_idle;
					}
				}

				// ----------------------------------------------------------------------
				// If we have a valid new move, possibly transition via a saber anim
				// transition move, unless we are cartwheeling.
				// ----------------------------------------------------------------------
				if (newmove != LS_NONE)
				{
					if (!PM_InCartwheel(pm->ps->legsAnim))
					{
						// Don't do transitions when cartwheeling - could make you spin!
						newmove = PM_SaberAnimTransitionMove(
							static_cast<saberMoveName_t>(curmove),
							static_cast<saberMoveName_t>(newmove));

						if (pm->gent && PM_HasAnimation(pm->gent, saberMoveData[newmove].animToUse))
						{
							anim = saberMoveData[newmove].animToUse;
						}
					}
				}
			}

			// ----------------------------------------------------------------------
			// If no anim has been chosen yet, pick a neutral attack anim based on
			// cartwheel state or default chain attack.
			// ----------------------------------------------------------------------
			if (anim == -1)
			{
				// Not side-stepping, pick neutral anim.
				if (PM_InCartwheel(pm->ps->legsAnim) && pm->ps->legsAnimTimer > 100)
				{
					// If in the middle of a cartwheel, the chain attack is just a normal attack.
					switch (pm->ps->legsAnim)
					{
					case BOTH_ARIAL_LEFT: // swing from L to R
					case BOTH_CARTWHEEL_LEFT:
						newmove = LS_A_L2R;
						break;

					case BOTH_ARIAL_RIGHT: // swing from R to L
					case BOTH_CARTWHEEL_RIGHT:
						newmove = LS_A_R2L;
						break;

					case BOTH_ARIAL_F1: // random L/R attack
						if (Q_irand(0, 1))
						{
							newmove = LS_A_L2R;
						}
						else
						{
							newmove = LS_A_R2L;
						}
						break;
					default:;
						// Other cartwheel/arial anims do not define a special chain attack.
						break;
					}
				}
				else
				{
					// Not cartwheeling: use the default chain attack from the current move.
					newmove = saberMoveData[curmove].chain_attack;
				}

				// If we have a valid new move, try to get its animation.
				if (newmove != LS_NONE)
				{
					if (pm->gent && PM_HasAnimation(pm->gent, saberMoveData[newmove].animToUse))
					{
						anim = saberMoveData[newmove].animToUse;
					}
				}

				// If the player is not moving at all and is on the ground, apply the anim to the whole body.
				if (!pm->cmd.forwardmove &&
					!pm->cmd.rightmove &&
					pm->cmd.upmove >= 0 &&
					pm->ps->groundEntityNum != ENTITYNUM_NONE)
				{
					// Not moving at all, so set the anim on entire body.
					both = qtrue;
				}
			}

			// ----------------------------------------------------------------------
			// If we still have no anim, fall back to using the current legs anim
			// or a blocking/idle pose based on block state and saber style.
			// ----------------------------------------------------------------------
			if (anim == -1)
			{
				if (!(is_holding_block_button))
				{
					switch (pm->ps->legsAnim)
					{
					case BOTH_WALK1:
					case BOTH_WALK1_YODA:
					case BOTH_WALK1_VADER:
					case BOTH_WALK1_GALEN:
					case BOTH_WALK1_OBI3:
					case BOTH_WALK1_REN:
					case BOTH_WALK1_REY:
					case BOTH_WALK1_JANGO:
					case BOTH_WALK1_BDROID:
					case BOTH_WALK1_CAL:
					case BOTH_WALK1_GRIEV:
					case BOTH_WALK1_PAL:
					case BOTH_WALK1_DOOKU:
					case BOTH_WALK1_MAUL:
					case BOTH_WALK1_MDA:
					case BOTH_WALK1_MDA_PAL:
					case BOTH_WALK1_MDA_BDROID:
					case BOTH_WALK2:
					case BOTH_WALK2_YODA:
					case BOTH_WALK2_VADER:
					case BOTH_WALK2_GALEN:
					case BOTH_WALK2_OBI3:
					case BOTH_WALK2_REN:
					case BOTH_WALK2_REY:
					case BOTH_WALK2_JANGO:
					case BOTH_WALK2_BDROID:
					case BOTH_WALK2_CAL:
					case BOTH_WALK2_GRIEV:
					case BOTH_WALK2_PAL:
					case BOTH_WALK2_DOOKU:
					case BOTH_WALK2_MAUL:
					case BOTH_WALK_STAFF:
					case BOTH_WALK_STAFF_AMD:
					case BOTH_WALK_STAFF_BEN: //# Normal walk with staff
					case BOTH_WALK_STAFF_PAL:
					case BOTH_WALK_STAFF_MAUL:
					case BOTH_WALK_DUAL:
					case BOTH_WALK_DUAL_AMD:
					case BOTH_WALKBACK1:
					case BOTH_WALKBACK1_VADER:
					case BOTH_WALKBACK1_GRIEV:
					case BOTH_WALKBACK_PISTOL:
					case BOTH_WALKBACK_BLASTER:
					case BOTH_WALKBACK_HEAVY:
					case BOTH_WALKBACK_GRENADE:
					case BOTH_WALKBACK2:
					case BOTH_WALKBACK2_YODA:
					case BOTH_WALKBACK2_GRIEV:
					case BOTH_WALKBACK_STAFF:
					case BOTH_WALKBACK_STAFF_MAUL:
					case BOTH_WALKBACK_DUAL:
					case BOTH_WALKBACK_DUAL_GALEN:
					case BOTH_WALKBACK_DUAL_MAUL:
					case BOTH_WALKBACK_DUALPISTOL:
					case BOTH_RUN1:
					case BOTH_RUN1_YODA:
					case BOTH_RUN1_VADER:
					case BOTH_RUN1_PAL:
					case BOTH_RUN1_MAUL:
					case BOTH_RUN1_OBI3:
					case BOTH_RUN1_REY:
					case BOTH_RUN1_BDROID:
					case BOTH_RUN1_GRIEV:
					case BOTH_SPRINT:
					case BOTH_SPRINT_SINGLE_LIGHTSABER:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
					case BOTH_SPRINT_STAFF_LIGHTSABER:
					case BOTH_SPRINT_DUAL_LIGHTSABER:
					case BOTH_SPRINT_VADER:
					case BOTH_SPRINT_GALEN:
					case BOTH_SPRINT_BDROID:
					case BOTH_SPRINT_GRIEV:
					case BOTH_SPRINT_PAL:
					case BOTH_SPRINT_MAUL:
					case BOTH_SPRINT_BEN:
					case BOTH_SPRINT_YODA:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_BEN:
					case BOTH_SPRINT_DUAL_LIGHTSABER_BEN:
					case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
					case BOTH_SPRINT_DUAL_LIGHTSABER_BDROID:
					case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
					case BOTH_SPRINT_DUAL_LIGHTSABER_MAUL:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_REN:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_PAL:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL:
					case BOTH_RUN2:
					case BOTH_RUN2_YODA:
					case BOTH_RUN_STAFF:
					case BOTH_RUN_STAFF_BEN:
					case BOTH_RUN_STAFF_MAUL:
					case BOTH_RUN_STAFF_REY:
					case BOTH_RUN_STAFF_BDROID:
					case BOTH_RUN_DUAL:
					case BOTH_RUN_DUAL_BEN:
					case BOTH_RUNBACK1:
					case BOTH_RUNBACK1_VADER:
					case BOTH_RUNBACK2:
					case BOTH_RUNBACK2_YODA:
					case BOTH_RUNBACK2_VADER:
					case BOTH_RUNBACK2_GALEN:
					case BOTH_RUNBACK2_GRIEV:
					case BOTH_RUNBACK_DUAL_GALEN:
					case BOTH_RUNBACK_STAFF:
					case BOTH_RUNBACK_STAFF_MAUL:
					case BOTH_MENUIDLE1:
					case BOTH_SABERSINGLECROUCH:
					case BOTH_SABERSINGLECROUCH_ANI:
					case BOTH_SABERSINGLECROUCH_VADER:
					case BOTH_SABERSINGLECROUCH_OBI:
					case BOTH_SABERSINGLECROUCH_DF2:
					case BOTH_SABERSINGLECROUCH_OBI3:
					case BOTH_SABERSINGLECROUCH_REN:
					case BOTH_SABERSINGLECROUCH_REY:
					case BOTH_SABERDUALCROUCH:
					case BOTH_SABERDUALCROUCH_GALEN:
					case BOTH_SABERDUALCROUCH_KOTOR:
					case BOTH_SABERDUALCROUCH_DF2:
					case BOTH_SABERSTAFFCROUCH:
					case BOTH_SABERSTAFFCROUCH_BDROID:
					case BOTH_SABERSTAFFCROUCH_KOTOR:
					case BOTH_WALK1_STICK:
					case BOTH_WALK1_STICK_YODA:
						//////////////////////////////////////////
							// ANAKIN
					case BOTH_WALK1_ANI:
					case BOTH_WALK2_ANI:
					case BOTH_WALK_DUAL_ANI:
					case BOTH_WALK_DUAL_GALEN:
					case BOTH_WALK_DUAL_BDROID:
					case BOTH_WALK_DUAL_MAUL:
					case BOTH_RUN1_ANI:
					case BOTH_RUN2_ANI:
					case BOTH_RUN2_GALEN:
					case BOTH_RUN2_OBI3:
					case BOTH_RUN2_REN:
					case BOTH_RUN2_REY:
					case BOTH_RUN2_BDROID:
					case BOTH_RUN2_CAL:
					case BOTH_RUN2_GRIEV:
					case BOTH_RUN2_DOOKU:
					case BOTH_RUN_DUAL_ANI:
					case BOTH_RUN_DUAL_GALEN:
					case BOTH_RUN_DUAL_REY:
					case BOTH_RUN_DUAL_BDROID:
					case BOTH_RUN_STAFF_ANI:
					case BOTH_SPRINT_SINGLE_LIGHTSABER_ANI:
					case BOTH_SPRINT_STAFF_LIGHTSABER_ANI:
					case BOTH_SPRINT_STAFF_LIGHTSABER_GALEN:
					case BOTH_SPRINT_STAFF_LIGHTSABER_BDROID:
					case BOTH_SPRINT_STAFF_LIGHTSABER_CAL:
					case BOTH_SPRINT_STAFF_LIGHTSABER_PAL:
					case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
						//BENKENOBI
					case BOTH_RUN1_BEN:
					case BOTH_RUN2_BEN:
					case BOTH_WALK1_BEN:
					case BOTH_WALK2_BEN:
						// Use the current legs anim as the attack anim.
						anim = pm->ps->legsAnim;
						break;
					default:;
						anim = PM_ReadyPoseForSaberAnimLevel();
						break;
					}
				}
				else
				{
					// 2026-11-10 (audit): holding block. The blocking code sets the pose. The calls that were here worked out a
					// blocking / ready pose and threw the result away.
				}

				newmove = LS_READY;
			}

			// ----------------------------------------------------------------------
			// Ensure the saber is active before performing the chosen move.
			// ----------------------------------------------------------------------
			if (!pm->ps->SaberActive() && pm->watertype != CONTENTS_WATER)
			{
				// Turn on the saber if it's not on and we are not underwater.
				pm->ps->SaberActivate();
			}

			// Set the final saber move state.
			PM_SetSaberMove(static_cast<saberMoveName_t>(newmove));

			// If we decided to apply the anim to both torso and legs, sync legs to torso.
			if (both && pm->ps->legsAnim != pm->ps->torsoAnim)
			{
				PM_SetAnim(pm, SETANIM_LEGS, pm->ps->torsoAnim,
					SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}

			// ----------------------------------------------------------------------
			// Set weaponTime based on the torso anim timer, unless we are in a
			// cartwheel where attacks are handled differently.
			// ----------------------------------------------------------------------
			if (!PM_InCartwheel(pm->ps->torsoAnim))
			{
				// Can still attack during a cartwheel/arial, but here we are not in one.
				// Don't fire again until the current torso anim is done.
				pm->ps->weaponTime = pm->ps->torsoAnimTimer;
			}
		}
	}

	// *********************************************************
	// WEAPON_FIRING
	// *********************************************************

	// We are in a firing state for the weapon.
	pm->ps->weaponstate = WEAPON_FIRING;

	if (g_SerenityJediEngineMode->integer == 2)
	{
		if (((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) || pm->gent->NPC) &&
			!is_holding_block_button && !is_walking_and_blocking && !is_holding_block_button_and_attack)
		{// player only
			if (g_HitTracking->integer && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
			{
				Com_Printf(S_COLOR_RED "Save the current torso anim as the saber attack sequence\n");
			}
			pm->ps->saberAttackSequence = pm->ps->torsoAnim; // Save the current torso anim as the saber attack sequence.
		}
	}

	// If this entity has a fireDelay, we are not actually firing yet.
	if (pm->gent && pm->gent->client && pm->gent->client->fireDelay > 0)
	{
		// Clear these out since we're not actually firing yet.
		pm->ps->eFlags &= ~EF_FIRING;
		pm->ps->eFlags &= ~EF_ALT_FIRING;
		return;
	}

	// ----------------------------------------------------------------------
	// Base additional time on current weaponTime.
	// ----------------------------------------------------------------------
	int add_time = pm->ps->weaponTime;

	// ----------------------------------------------------------------------
	// ALT FIRE: handle alt-fire timing and timescale/force-speed interactions.
	// ----------------------------------------------------------------------
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK)
	{
		// Generate alt-fire event.
		PM_AddEvent(EV_ALT_FIRE);

		if (!add_time)
		{
			// Use weapon's alt-fire time if we have no existing weaponTime.
			add_time = weaponData[pm->ps->weapon].altFireTime;

			// Timescale adjustment for Matrix-style slow motion and force speed.
			if (g_timescale != nullptr)
			{
				if (g_timescale->value < 1.0f)
				{
					if (!MatrixMode)
					{
						// Special test for Matrix Mode (tm).
						if (pm->ps->clientNum == 0 &&
							!player_locked &&
							!PlayerAffectedByStasis() &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Player always fires at normal speed while in force speed.
							add_time *= g_timescale->value;
						}
						else if (g_entities[pm->ps->clientNum].client &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Other clients with force speed also adjust fire time by timescale.
							add_time *= g_timescale->value;
						}
					}
				}
			}
		}
	}
	// ----------------------------------------------------------------------
	// PRIMARY FIRE: handle normal fire timing and timescale/force-speed interactions.
	// ----------------------------------------------------------------------
	else
	{
		// Generate primary fire event.
		PM_AddEvent(EV_FIRE_WEAPON);

		if (!add_time)
		{
			// Use weapon's primary fire time if we have no existing weaponTime.
			add_time = weaponData[pm->ps->weapon].fireTime;

			// Timescale adjustment for Matrix-style slow motion and force speed.
			if (g_timescale != nullptr)
			{
				if (g_timescale->value < 1.0f)
				{
					if (!MatrixMode)
					{
						// Special test for Matrix Mode (tm).
						if (pm->ps->clientNum == 0 &&
							!player_locked &&
							!PlayerAffectedByStasis() &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Player always fires at normal speed while in force speed.
							add_time *= g_timescale->value;
						}
						else if (g_entities[pm->ps->clientNum].client &&
							(pm->ps->forcePowersActive & (1 << FP_SPEED)))
						{
							// Other clients with force speed also adjust fire time by timescale.
							add_time *= g_timescale->value;
						}
					}
				}
			}
		}
	}

	if (pm->ps->forcePowersActive & 1 << FP_RAGE)
	{
		add_time *= 0.75;
	}
	else if (pm->ps->forceRageRecoveryTime > pm->cmd.serverTime)
	{
		add_time *= 1.5;
	}

	// ----------------------------------------------------------------------
	// NPC refire logic: NPCs may have their own refire handling and should
	// not use the standard player weaponTime logic.
	// ----------------------------------------------------------------------
	if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		if (pm->gent && pm->gent->NPC != nullptr)
		{
			// NPCs have their own refire logic; do not modify weaponTime here.
			return;
		}
	}

	// ----------------------------------------------------------------------
	// Finally, set weaponTime for the next refire, unless we are in a cartwheel
	// where attacks are handled differently.
	// ----------------------------------------------------------------------
	if (!PM_InCartwheel(pm->ps->torsoAnim))
	{
		// Can still attack during a cartwheel/arial, but here we are not in one.
		// Set weaponTime to the computed add_time.
		pm->ps->weaponTime = add_time;
	}
}
// --- Funktion PM_SetSaberMove: bg_pmove.cpp:22823-24384
void PM_SetSaberMove(saberMoveName_t new_move)
{
	// 2026-11-10 (audit): range check moved up, saberMoveData[new_move] was read before it
	if (new_move < LS_NONE || new_move >= LS_MOVE_MAX)
	{
		assert(0);
		return;
	}

	unsigned int setflags = saberMoveData[new_move].animSetFlags;
	int anim = saberMoveData[new_move].animToUse;
	int parts = SETANIM_TORSO;
	qboolean manual_blocking = qfalse;
	animFlags_t flags = PM_Animationstyletable(pm);

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (is_holding_block_button)) ? qtrue : qfalse;

	if (pm->ps->eFlags & EF_HELD_BY_WAMPA)
	{
		//no anim
		return;
	}

	if (cg_debugSaber.integer || cg_saberinfo.integer & 0x01 && new_move != LS_READY)
	{
		if (pm->ps->clientNum && !PM_ControlledByPlayer()) //npc only
		{
			Com_Printf("SetSaberMove:  From '%s' to '%s'\n", saberMoveData[pm->ps->saberMove].name,
				saberMoveData[new_move].name);
		}
	}

	/////////////////////////////////////////////////////// saber attack chain count /////////////////////////////////////////////////////////////////

	if (g_SerenityJediEngineMode->integer)
	{
		if (g_SerenityJediEngineMode->integer == 2)
		{
			if (pm->ps->blockPoints >= BLOCK_POINTS_MAX)
			{
				pm->ps->blockPoints = BLOCK_POINTS_MAX;
			}
			else if (pm->ps->blockPoints <= BLOCK_POINTS_MIN)
			{
				pm->ps->blockPoints = BLOCK_POINTS_MIN;
			}

			if (pm->ps->blockPoints < BLOCKPOINTS_TEN)
			{
				pm->ps->userInt3 |= 1 << FLAG_BLOCKDRAINED;
			}
			else if (pm->ps->blockPoints > BLOCKPOINTS_TEN)
			{
				pm->ps->userInt3 &= ~(1 << FLAG_BLOCKDRAINED);
			}
		}
	}

	if (new_move == LS_READY || new_move == LS_A_FLIP_STAB || new_move == LS_A_FLIP_SLASH)
	{
		//finished with a kata (or in a special move) reset attack counter
		pm->ps->saberAttackChainCount = 0;
	}
	else if (PM_SaberInAttack(new_move))
	{
		if (g_SerenityJediEngineMode->integer)
		{
			//continuing with a kata, increment attack counter
			pm->ps->saberAttackChainCount++;

			// 2026-11-10 (audit): "if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())" had the same code in both branches; kept one
			if (pm->ps->saberFatigueChainCount < MISHAPLEVEL_MAX)
			{
				pm->ps->saberFatigueChainCount++;
			}
		}
		else
		{
			//continuing with a kata, increment attack counter
			pm->ps->saberAttackChainCount++;
		}
	}

	if (g_SerenityJediEngineMode->integer == 2)
	{
		// Riposte (mode 2, g_saberPerfectParry, 2026-11-09, as SJE). saberRiposteTime > now: the 500 ms window after a
		// perfect parry is open (WP_SaberPerfectParryBonus, wp_saberblocking.cpp). The first attack started in it is
		// the riposte: saberRiposteTime becomes -(end time), the swing plays 15% faster (PM_SaberStartTransAnim,
		// bg_panimate.cpp) and can't be perfect-parried (sab_beh_attack_vs_block). The next move that is not that
		// attack ends it. This replaces a riposte that cut torsoAnimTimer to 87%, which only chopped the end off the swing.
		if (pm->ps->saberRiposteTime > 0)
		{
			if (pm->ps->saberRiposteTime <= level.time || !g_saberPerfectParry || !g_saberPerfectParry->integer)
			{
				pm->ps->saberRiposteTime = 0;
			}
			else if (PM_SaberInAttack(new_move))
			{
				pm->ps->saberRiposteTime = -(level.time + 1500);
			}
		}
		else if (pm->ps->saberRiposteTime < 0)
		{
			if (-pm->ps->saberRiposteTime <= level.time
				|| !PM_SaberInAttack(new_move)
				|| (new_move != pm->ps->saberMove && PM_SaberInAttack(pm->ps->saberMove)))
			{
				pm->ps->saberRiposteTime = 0;
			}
		}

		// Adaptive duel AI (mode 2, g_saberAIAdapt, 2026-11-09): saber NPCs remember the player's swing directions
		if (pm->gent && PM_SaberInAttack(new_move) && new_move != pm->ps->saberMove)
		{
			WP_SaberAIAdaptRecord(pm->gent, new_move);
		}
	}
	else
	{
		// Riposte speed boost: 1.15x faster counter-attack after perfect parry
		if (PM_SaberInAttack(new_move) && pm->ps->saberRiposteTime > pm->cmd.serverTime)
		{
			// 1.15x speed multiplier = reduce timer by ~13%
			int oldTimer = pm->ps->torsoAnimTimer;
			if (oldTimer > 50)
			{
				pm->ps->torsoAnimTimer = (int)(oldTimer * 0.87f);
			}
			pm->ps->saberRiposteTime = 0;
		}
	}

	if (pm->ps->BlasterAttackChainCount >= BLASTERMISHAPLEVEL_MAX)
	{
		pm->ps->BlasterAttackChainCount = BLASTERMISHAPLEVEL_MAX;
	}
	else if (pm->ps->BlasterAttackChainCount <= BLASTERMISHAPLEVEL_NONE)
	{
		pm->ps->BlasterAttackChainCount = BLASTERMISHAPLEVEL_NONE;
	}

	if (pm->ps->saberAttackChainCount >= MISHAPLEVEL_OVERLOAD)
	{
		pm->ps->saberAttackChainCount = MISHAPLEVEL_OVERLOAD;
	}
	else if (pm->ps->saberAttackChainCount <= MISHAPLEVEL_NONE)
	{
		pm->ps->saberAttackChainCount = MISHAPLEVEL_NONE;
	}

	if (pm->ps->saberFatigueChainCount >= MISHAPLEVEL_OVERLOAD)
	{
		pm->ps->saberFatigueChainCount = MISHAPLEVEL_OVERLOAD;
	}
	else if (pm->ps->saberFatigueChainCount <= MISHAPLEVEL_NONE)
	{
		pm->ps->saberFatigueChainCount = MISHAPLEVEL_NONE;
	}

	/* Only the second block mattered in original code */
	if (pm->ps->saberFatigueChainCount > MISHAPLEVEL_HUDFLASH)
	{
		pm->ps->userInt3 |= (1 << FLAG_ATTACKFATIGUE);
	}
	else
	{
		pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFATIGUE);
	}
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	if (new_move == LS_READY)
	{
		if (pm->ps->saberBlockingTime > cg.time)
		{
			manual_blocking = qtrue;

			if (!pm->ps->SaberActive())
			{
				//turn on all blades and sabers if none are currently on
				pm->ps->SaberActivate();
			}

			if (pm->ps->saber[0].type == SABER_CLAW || pm->ps->dualSabers && pm->ps->saber[1].Active()
				// Both sabers active duels
				|| (pm->ps->SaberStaff() && (!pm->ps->saber[0].singleBladeStyle || pm->ps->saber[0].blade[1].active)
					//saber staff with more than first blade active
					|| pm->ps->saber[0].type == SABER_ARC))
			{
				if (is_holding_block_button)
				{
					if (pm->ps->saberAnimLevel == SS_DUAL)
					{
						if (g_SerenityJediEngineMode->integer == 2)
						{
							anim = PM_BlockingPoseForSaberAnimLevelDualAMD();
						}
						else
						{
							anim = PM_BlockingPoseForSaberAnimLevelDualMD();
						}
					}
					else if (pm->ps->saberAnimLevel == SS_STAFF)
					{
						if (g_SerenityJediEngineMode->integer == 2)
						{
							anim = PM_BlockingPoseForSaberAnimLevelStaffAMD();
						}
						else
						{
							anim = PM_BlockingPoseForSaberAnimLevelStaffMD();
						}
					}
					else
					{
						if (g_SerenityJediEngineMode->integer == 2)
						{
							anim = PM_BlockingPoseForSaberAnimLevelSingleAMD();
						}
						else
						{
							anim = PM_BlockingPoseForSaberAnimLevelSingleMD();
						}
					}
				}
				else
				{
					anim = PM_ReadyPoseForSaberAnimLevel();
				}
			}
		}
		else if (pm->ps->saber[0].readyAnim != -1)
		{
			if (is_holding_block_button)
			{
				if (pm->ps->saberAnimLevel == SS_DUAL)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelDualAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelDualMD();
					}
				}
				else if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelStaffAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelStaffMD();
					}
				}
				else
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelSingleAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelSingleMD();
					}
				}
			}
			else
			{
				anim = pm->ps->saber[0].readyAnim;
			}
		}
		else if (pm->ps->dualSabers && pm->ps->saber[1].readyAnim != -1)
		{
			if (is_holding_block_button)
			{
				if (pm->ps->saberAnimLevel == SS_DUAL)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelDualAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelDualMD();
					}
				}
				else if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelStaffAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelStaffMD();
					}
				}
				else
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelSingleAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelSingleMD();
					}
				}
			}
			else
			{
				anim = pm->ps->saber[1].readyAnim;
			}
		}
		else // 2026-11-10 (audit): the "else if (pm->ps->saber[0].type == SABER_LANCE || pm->ps->saber[0].type == SABER_TRIDENT || (pm->...)" branch here was the same code; merged
		{
			if (is_holding_block_button)
			{
				if (pm->ps->saberAnimLevel == SS_DUAL)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelDualAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelDualMD();
					}
				}
				else if (pm->ps->saberAnimLevel == SS_STAFF)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelStaffAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelStaffMD();
					}
				}
				else
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						anim = PM_BlockingPoseForSaberAnimLevelSingleAMD();
					}
					else
					{
						anim = PM_BlockingPoseForSaberAnimLevelSingleMD();
					}
				}
			}
			else
			{
				anim = PM_ReadyPoseForSaberAnimLevel();
			}
		}
	}
	else if (new_move == LS_DRAW || new_move == LS_DRAW_YODA || new_move == LS_DRAW_VADER || new_move == LS_DRAW_GALEN || new_move == LS_DRAW_MAUL || new_move == LS_DRAW_DOOKU || new_move == LS_DRAW_PAL || new_move == LS_DRAW_GRIEV || new_move == LS_DRAW_CAL || new_move == LS_DRAW_REN)
	{
		if (PM_RunningAnim(pm->ps->torsoAnim))
		{
			pm->ps->saberMove = new_move;
			return;
		}

		if (pm->ps->saberAnimLevel == SS_BLASTER && !pm->ps->dualSabers)
		{
			anim = BOTH_STAND1TO2; // SS_BLASTER: draw anim placeholder
		}
		else if ((pm->ps->saber[0].holsterPlace == HOLSTER_LHIP
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPF
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPB)
			&& !pm->ps->dualSabers && pm->ps->saber[0].drawAnim == -1)
		{
			// anim = BOTH_S1_S6;
		}
		else if ((pm->ps->saber[0].holsterPlace == HOLSTER_LHIP
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPF
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPB) && pm->ps->dualSabers
			&& (pm->ps->saber[1].holsterPlace == HOLSTER_LHIP
				|| pm->ps->saber[1].holsterPlace == HOLSTER_LHIPF
				|| pm->ps->saber[1].holsterPlace == HOLSTER_LHIPB
				|| pm->ps->saber[1].holsterPlace == HOLSTER_RHIP
				|| pm->ps->saber[1].holsterPlace == HOLSTER_RHIPF
				|| pm->ps->saber[1].holsterPlace == HOLSTER_RHIPB)
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S1_S6_GALEN;
				}
				else if (flags.isGrievous == qtrue)
				{
					anim = BOTH_S1_S6_GRIEV;
				}
				else if (flags.isPalpatine == qtrue)
				{
					anim = BOTH_S1_S6_PAL;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S1_S6_MAUL;
				}
				else
				{
					anim = BOTH_S1_S6;
				}
			}
			else
			{
				anim = BOTH_S1_S6;
			}
		}
		else if (pm->ps->saber[0].drawAnim != -1)
		{
			anim = pm->ps->saber[0].drawAnim;
		}
		else if (pm->ps->dualSabers && pm->ps->saber[1].drawAnim != -1)
		{
			anim = pm->ps->saber[1].drawAnim;
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_BACKU
			|| pm->ps->saber[0].holsterPlace == HOLSTER_BACKL
			|| pm->ps->saber[0].holsterPlace == HOLSTER_BACK)
		{
			if (g_SerenityJediEngineMode->integer == 2)
			{
				if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_GALEN)
				{
					anim = BOTH_S1_S7;
				}
				else
				{
					anim = BOTH_S1_S7_AMD;
				}
			}
			else
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isGalenMarek == qtrue)
					{
						anim = BOTH_S1_S7_GALEN;
					}
					else if (flags.isCalKestis == qtrue)
					{
						anim = BOTH_S1_S7_CAL;
					}
					else if (flags.isGrievous == qtrue)
					{
						anim = BOTH_S1_S7_GRIEV;
					}
					else if (flags.isMaul == qtrue)
					{
						anim = BOTH_S1_S7_MAUL;
					}
					else
					{
						anim = BOTH_S1_S7;
					}
				}
				else
				{
					anim = BOTH_S1_S7;
				}
			}
		}
		else if (DarthMaulHolster(pm->gent))
		{
			if (g_SerenityJediEngineMode->integer == 2)
			{
				if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_GALEN)
				{
					anim = BOTH_S1_S7;
				}
				else
				{
					anim = BOTH_S1_S7_AMD;
				}
			}
			else
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isGalenMarek == qtrue)
					{
						anim = BOTH_S1_S7_GALEN;
					}
					else if (flags.isCalKestis == qtrue)
					{
						anim = BOTH_S1_S7_CAL;
					}
					else if (flags.isGrievous == qtrue)
					{
						anim = BOTH_S1_S7_GRIEV;
					}
					else if (flags.isMaul == qtrue)
					{
						anim = BOTH_S1_S7_MAUL;
					}
					else
					{
						anim = BOTH_S1_S7;
					}
				}
				else
				{
					anim = BOTH_S1_S7;
				}
			}
		}
		else if (pm->ps->saber[0].stylesLearned == 1 << SS_STAFF)
		{
			if (g_SerenityJediEngineMode->integer == 2)
			{
				if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_GALEN)
				{
					anim = BOTH_S1_S7;
				}
				else
				{
					anim = BOTH_S1_S7_AMD;
				}
			}
			else
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isGalenMarek == qtrue)
					{
						anim = BOTH_S1_S7_GALEN;
					}
					else if (flags.isCalKestis == qtrue)
					{
						anim = BOTH_S1_S7_CAL;
					}
					else if (flags.isGrievous == qtrue)
					{
						anim = BOTH_S1_S7_GRIEV;
					}
					else if (flags.isMaul == qtrue)
					{
						anim = BOTH_S1_S7_MAUL;
					}
					else
					{
						anim = BOTH_S1_S7;
					}
				}
				else
				{
					anim = BOTH_S1_S7;
				}
			}
		}
		else if (SaberStaffWeapon(pm->gent) && pm->ps->saber[0].holsterPlace == HOLSTER_RHIPB)
		{
			if (g_SerenityJediEngineMode->integer == 2)
			{
				if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_GALEN)
				{
					anim = BOTH_S1_S7;
				}
				else
				{
					anim = BOTH_S1_S7_AMD;
				}
			}
			else
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isGalenMarek == qtrue)
					{
						anim = BOTH_S1_S7_GALEN;
					}
					else if (flags.isCalKestis == qtrue)
					{
						anim = BOTH_S1_S7_CAL;
					}
					else if (flags.isGrievous == qtrue)
					{
						anim = BOTH_S1_S7_GRIEV;
					}
					else if (flags.isMaul == qtrue)
					{
						anim = BOTH_S1_S7_MAUL;
					}
					else
					{
						anim = BOTH_S1_S7;
					}
				}
				else
				{
					anim = BOTH_S1_S7;
				}
			}
		}
		else if (pm->ps->dualSabers
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S1_S6_GALEN;
				}
				else if (flags.isGrievous == qtrue)
				{
					anim = BOTH_S1_S6_GRIEV;
				}
				else if (flags.isPalpatine == qtrue)
				{
					anim = BOTH_S1_S6_PAL;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S1_S6_MAUL;
				}
				else
				{
					anim = BOTH_S1_S6;
				}
			}
			else
			{
				anim = BOTH_S1_S6;
			}
		}
		if (pm->ps->torsoAnim == BOTH_STAND1IDLE1
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_YODA
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_VADER
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_GALEN
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_JANGO
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_BDROID
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_CAL
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_GRIEV
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_PAL
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_MAUL
			|| pm->ps->torsoAnim == BOTH_STAND9IDLE1
			|| pm->ps->torsoAnim == BOTH_STAND9IDLE1_ANI
			|| pm->ps->torsoAnim == BOTH_STAND9IDLE1_MD
			|| pm->ps->torsoAnim == BOTH_STANDYODAIDLE_STICK
			|| pm->ps->torsoAnim == BOTH_STANDYODAIDLE_STICK_YODA
			|| (pm->ps->torsoAnim == BOTH_STAND_SABER_ON_IDLE || pm->ps->torsoAnim == BOTH_STAND_SABER_ON_IDLE_GRIEV || pm->ps->torsoAnim == BOTH_STAND_SABER_ON_IDLE_MD)
			|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON_IDLE_DUELS
			|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON_IDLE_STAFF)
		{
			setflags |= SETANIM_FLAG_OVERRIDE;
		}
	}
	else if (new_move == LS_PUTAWAY || new_move == LS_PUTAWAY_YODA || new_move == LS_PUTAWAY_VADER || new_move == LS_PUTAWAY_GALEN || new_move == LS_PUTAWAY_MAUL || new_move == LS_PUTAWAY_DOOKU || new_move == LS_PUTAWAY_PAL || new_move == LS_PUTAWAY_GRIEV || new_move == LS_PUTAWAY_CAL || new_move == LS_PUTAWAY_REN)
	{
		if (pm->ps->saberAnimLevel == SS_BLASTER && !pm->ps->dualSabers)
		{
			anim = BOTH_STAND2TO1; // SS_BLASTER: put-away anim placeholder
		}
		else if ((pm->ps->saber[0].holsterPlace == HOLSTER_LHIP
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPF
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPB)
			&& !pm->ps->dualSabers && pm->ps->saber[0].putawayAnim == -1)
		{
			// anim = BOTH_S6_S1;
		}
		else if ((pm->ps->saber[0].holsterPlace == HOLSTER_LHIP
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPF
			|| pm->ps->saber[0].holsterPlace == HOLSTER_LHIPB)
			&& pm->ps->dualSabers
			&& (pm->ps->saber[1].holsterPlace == HOLSTER_LHIP
				|| pm->ps->saber[1].holsterPlace == HOLSTER_LHIPF
				|| pm->ps->saber[1].holsterPlace == HOLSTER_LHIPB
				|| pm->ps->saber[1].holsterPlace == HOLSTER_RHIP
				|| pm->ps->saber[1].holsterPlace == HOLSTER_RHIPF
				|| pm->ps->saber[1].holsterPlace == HOLSTER_RHIPB)
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL)
			&& pm->ps->saber[1].Active())
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S6_S1_GALEN;
				}
				else if (flags.isPalpatine == qtrue)
				{
					anim = BOTH_S6_S1_PAL;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S6_S1_MAUL;
				}
				else
				{
					anim = BOTH_S6_S1;
				}
			}
			else
			{
				anim = BOTH_S6_S1;
			}
		}
		else if (pm->ps->saber[0].putawayAnim != -1)
		{
			anim = pm->ps->saber[0].putawayAnim;
		}
		else if (pm->ps->dualSabers && pm->ps->saber[1].putawayAnim != -1)
		{
			anim = pm->ps->saber[1].putawayAnim;
		}
		else if (pm->ps->saber[0].holsterPlace == HOLSTER_BACKU
			|| pm->ps->saber[0].holsterPlace == HOLSTER_BACKL
			|| pm->ps->saber[0].holsterPlace == HOLSTER_BACK)
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S7_S1_GALEN;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S7_S1_MAUL;
				}
				else
				{
					anim = BOTH_S7_S1;
				}
			}
			else
			{
				anim = BOTH_S7_S1;
			}
		}
		else if (DarthMaulHolster(pm->gent))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S7_S1_GALEN;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S7_S1_MAUL;
				}
				else
				{
					anim = BOTH_S7_S1;
				}
			}
			else
			{
				anim = BOTH_S7_S1;
			}
		}
		else if (SaberStaffWeapon(pm->gent)
			&& pm->ps->saber[0].holsterPlace == HOLSTER_RHIPB && !DarthMaulHolster(pm->gent))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S7_S1_GALEN;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S7_S1_MAUL;
				}
				else
				{
					anim = BOTH_S7_S1;
				}
			}
			else
			{
				anim = BOTH_S7_S1;
			}
		}
		else if (pm->ps->saber[0].stylesLearned == 1 << SS_STAFF && pm->ps->saber[0].blade[1].active)
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S7_S1_GALEN;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S7_S1_MAUL;
				}
				else
				{
					anim = BOTH_S7_S1;
				}
			}
			else
			{
				anim = BOTH_S7_S1;
			}
		}
		else if (pm->ps->dualSabers
			&& !(pm->ps->saber[0].stylesForbidden & 1 << SS_DUAL)
			&& !(pm->ps->saber[1].stylesForbidden & 1 << SS_DUAL)
			&& pm->ps->saber[1].Active())
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isGalenMarek == qtrue)
				{
					anim = BOTH_S6_S1_GALEN;
				}
				else if (flags.isPalpatine == qtrue)
				{
					anim = BOTH_S6_S1_PAL;
				}
				else if (flags.isMaul == qtrue)
				{
					anim = BOTH_S6_S1_MAUL;
				}
				else
				{
					anim = BOTH_S6_S1;
				}
			}
			else
			{
				anim = BOTH_S6_S1;
			}
		}
		if (pm->ps->torsoAnim == BOTH_STAND1IDLE1
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_YODA
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_VADER
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_GALEN
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_JANGO
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_BDROID
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_CAL
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_GRIEV
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_PAL
			|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_MAUL)
		{
			setflags |= SETANIM_FLAG_OVERRIDE;
		}
		if (PM_SaberStanceAnim(pm->ps->legsAnim)
			&& (pm->ps->legsAnim != BOTH_STAND1 && pm->ps->legsAnim != BOTH_STAND1_BDROID)
			&& pm->ps->legsAnim != BOTH_STAND9
			&& pm->ps->legsAnim != BOTH_STANDYODA_STICK
			&& pm->ps->legsAnim != BOTH_STAND_SABER_ON
			&& pm->ps->legsAnim != BOTH_STAND_SABER_ON_DUELS
			&& pm->ps->legsAnim != BOTH_STAND_SABER_ON_STAFF)
		{
			parts = SETANIM_BOTH;
		}
		else
		{
			if (PM_RunningAnim(pm->ps->torsoAnim))
			{
				pm->ps->saberMove = new_move;
				return;
			}
			if (pm->ps->torsoAnim == BOTH_STAND1IDLE1
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_YODA
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_VADER
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_GALEN
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_JANGO
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_BDROID
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_CAL
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_GRIEV
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_PAL
				|| pm->ps->torsoAnim == BOTH_STAND1IDLE1_MAUL)
			{
				parts = SETANIM_BOTH;
			}
			else
			{
				parts = SETANIM_TORSO;
			}
		}
	}
	else if (new_move == LS_A_JUMP_T__B_ && pm->ps->saberAnimLevel == SS_DESANN && g_SerenityJediEngineMode->integer)
	{
		anim = Q_irand(BOTH_FJSS_TR_BL, BOTH_FJSS_TL_BR);
	}
	else if (new_move == LS_A_JUMP_T__B_ && pm->ps->saberAnimLevel == SS_BLASTER) // SS_BLASTER
	{
		// SS_BLASTER (Jace 2026-10-31): the flip-over stab (BOTH_JUMPFLIPSTABDOWN) as its jump attack, launched as
		// PM_SaberFlipOverAttackMove launches LS_A_FLIP_STAB: up as well as forward. Setting only the forward velocity
		// wiped PM_SaberJumpAttackMove's upward one, so he dropped straight back down and stabbed the floor. Also
		// ent->angle = his facing: PM_AdjustAnglesForSpinningFlip (bg_pangles.cpp) turns him 180 from it during the
		// flip and pushes him along it, and it was left over from whatever set it last
		vec3_t fwdAngles, jumpFwd;

		VectorCopy(pm->ps->viewangles, fwdAngles);
		fwdAngles[PITCH] = fwdAngles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwdAngles, jumpFwd, nullptr, nullptr);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 250;
		pm->ps->forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
		pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;
		pm->cmd.upmove = 0;
		if (pm->gent)
		{
			pm->gent->angle = pm->ps->viewangles[YAW];
		}
		PM_AddEvent(EV_JUMP);
		anim = BOTH_JUMPFLIPSTABDOWN;
	}
	else if (pm->ps->saberAnimLevel == SS_BLASTER && new_move >= LS_V1_BR && new_move < LS_REFLECT_LL)
	{
		// SS_BLASTER: knockaways, parries, broken parries and reflects use the SS_DUAL set
		anim = BOTH_P6_S6_T_ + (anim - BOTH_P1_S1_T_);
	}
	else if (pm->ps->saberAnimLevel == SS_BLASTER
		&& !PM_SaberInIdle(new_move) && !PM_SaberInParry(new_move) && !PM_SaberInKnockaway(new_move)
		&& !PM_SaberInBrokenParry(new_move) && !PM_SaberInReflect(new_move) && !PM_SaberInSpecial(new_move))
	{
		// SS_BLASTER: the SS_DESANN anims, except the top-to-bottom attack, which uses the staff one
		anim += (SS_DESANN - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		if (anim == BOTH_A4_T__B_)
		{
			anim = BOTH_PULL_IMPALE_STAB;
		}
	}
	else if (pm->ps->saberAnimLevel == SS_STAFF && new_move >= LS_S_TL2BR && new_move < LS_REFLECT_LL)
	{
		//staff has an entirely new set of anims, besides special attacks
		if (new_move >= LS_V1_BR && new_move <= LS_REFLECT_LL)
		{
			//there aren't 1-7, just 1, 6 and 7, so just set it
			anim = BOTH_P7_S7_T_ + (anim - BOTH_P1_S1_T_); //shift it up to the proper set
		}
		else
		{
			//add the appropriate animLevel
			anim += (pm->ps->saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if ((pm->ps->saberAnimLevel == SS_DUAL
		|| pm->ps->dualSabers && pm->ps->saber[1].Active())
		&& new_move >= LS_S_TL2BR
		&& new_move < LS_REFLECT_LL)
	{
		//staff has an entirely new set of anims, besides special attacks
		if (new_move >= LS_V1_BR && new_move <= LS_REFLECT_LL)
		{
			//there aren't 1-7, just 1, 6 and 7, so just set it
			anim = BOTH_P6_S6_T_ + (anim - BOTH_P1_S1_T_); //shift it up to the proper set
		}
		else if ((new_move == LS_A_R2L || new_move == LS_S_R2L
			|| new_move == LS_A_L2R || new_move == LS_S_L2R)
			&& PM_CanDoDualDoubleAttacks()
			&& G_CheckEnemyPresence(pm->gent, DIR_RIGHT, 150.0f)
			&& G_CheckEnemyPresence(pm->gent, DIR_LEFT, 150.0f))
		{
			//enemy both on left and right
			new_move = LS_DUAL_LR;
			anim = saberMoveData[new_move].animToUse;
			//probably already moved, but...
			pm->cmd.rightmove = 0;
		}
		else if ((new_move == LS_A_T2B || new_move == LS_S_T2B
			|| new_move == LS_A_BACK || new_move == LS_A_BACK_CR)
			&& PM_CanDoDualDoubleAttacks()
			&& G_CheckEnemyPresence(pm->gent, DIR_FRONT, 150.0f)
			&& G_CheckEnemyPresence(pm->gent, DIR_BACK, 150.0f))
		{
			//enemy both in front and back
			new_move = LS_DUAL_FB;
			anim = saberMoveData[new_move].animToUse;
			//probably already moved, but...
			pm->cmd.forwardmove = 0;
		}
		else
		{
			//add the appropriate animLevel
			anim += (pm->ps->saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if (pm->ps->saberAnimLevel > FORCE_LEVEL_1
		&& !PM_SaberInIdle(new_move)
		&& !PM_SaberInParry(new_move)
		&& !PM_SaberInKnockaway(new_move)
		&& !PM_SaberInBrokenParry(new_move)
		&& !PM_SaberInReflect(new_move)
		&& !PM_SaberInSpecial(new_move))
	{
		//readies, parries and reflections have only 1 level
		if (pm->ps->saber[0].type == SABER_LANCE || pm->ps->saber[0].type == SABER_TRIDENT)
		{
			//FIXME: hack for now - these use the fast anims, but slowed down.  Should have own style
		}
		else
		{
			//increment the anim to the next level of saber anims
			anim += (pm->ps->saberAnimLevel - FORCE_LEVEL_1) * SABER_ANIM_GROUP_SIZE;
		}
	}
	else if (new_move == LS_KICK_F_AIR
		|| new_move == LS_KICK_B_AIR
		|| new_move == LS_KICK_R_AIR
		|| new_move == LS_KICK_L_AIR)
	{
		if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
		{
			PM_SetJumped(200, qtrue);
		}
	}

	if ((pm->ps->torsoAnim == anim || pm->ps->legsAnim == anim)
		&& new_move > LS_PUTAWAY_YODA)
	{
		setflags |= SETANIM_FLAG_RESTART;
	}

	if ((anim == BOTH_STAND1 || anim == BOTH_STAND1_BDROID) && (pm->ps->saber[0].type == SABER_ARC || pm->ps->dualSabers && pm->ps->saber[1].Active())
		|| anim == BOTH_STAND2
		|| anim == BOTH_SABERDUAL_STANCE
		|| anim == BOTH_SABERFAST_STANCE_JKA
		|| anim == BOTH_SABERFAST_STANCE_JKA_ANI
		|| anim == BOTH_SABERFAST_STANCE_JKA_BEN
		|| anim == BOTH_SABERFAST_STANCE_JKA_VADER
		|| anim == BOTH_SABERFAST_STANCE_JKA_PAL
		|| anim == BOTH_SABERFAST_STANCE_JKA_DOOKU
		|| anim == BOTH_SABERFAST_STANCE_JKA_MAUL
		|| anim == BOTH_SABERFAST_STANCE_JKA_LUKE
		|| anim == BOTH_SABERFAST_STANCE_JKA_MACE
		|| anim == BOTH_SABERFAST_STANCE_JKA_OBI
		|| anim == BOTH_SABERFAST_STANCE_JKA_KOTOR
		|| anim == BOTH_SABERFAST_STANCE_JKA_DF2
		|| anim == BOTH_SABERFAST_STANCE_JKA_OBI3
		|| anim == BOTH_SABERFAST_STANCE_JKA_REN
		|| anim == BOTH_SABERFAST_STANCE_JKA_REY
		|| anim == BOTH_SABERFAST_STANCE_JKA_CAL
		|| anim == BOTH_SABERFAST_STANCE_JKA_GRIEV
		|| anim == BOTH_SABERSLOW_STANCE
		|| anim == BOTH_SABERSLOW_STANCE_JKA
		|| anim == BOTH_SABERSLOW_STANCE_JKA_ANI
		|| anim == BOTH_SABERSLOW_STANCE_JKA_BEN
		|| anim == BOTH_SABERSLOW_STANCE_JKA_VADER
		|| anim == BOTH_SABERSLOW_STANCE_JKA_GALEN
		|| anim == BOTH_SABERSLOW_STANCE_JKA_LUKE
		|| anim == BOTH_SABERSLOW_STANCE_JKA_GON
		|| anim == BOTH_SABERSLOW_STANCE_JKA_OBI
		|| anim == BOTH_SABERSLOW_STANCE_JKA_KOTOR
		|| anim == BOTH_SABERSLOW_STANCE_JKA_DF2
		|| anim == BOTH_SABERSLOW_STANCE_JKA_OBI3
		|| anim == BOTH_SABERSLOW_STANCE_JKA_REN
		|| anim == BOTH_SABERSLOW_STANCE_JKA_REY
		|| anim == BOTH_SABERSLOW_STANCE_JKA_PAL
		|| anim == BOTH_SABERSLOW_STANCE_JKA_MAUL
		|| anim == BOTH_SABERTAVION_STANCE
		|| anim == BOTH_SABERTAVION_STANCE_JKA
		|| anim == BOTH_SABERTAVION_STANCE_JKA_BEN
		|| anim == BOTH_SABERTAVION_STANCE_JKA_YODA
		|| anim == BOTH_SABERTAVION_STANCE_JKA_VADER
		|| anim == BOTH_SABERTAVION_STANCE_JKA_MAUL
		|| anim == BOTH_SABERTAVION_STANCE_JKA_MACE
		|| anim == BOTH_SABERTAVION_STANCE_JKA_DF2
		|| anim == BOTH_SABERTAVION_STANCE_JKA_OBI3
		|| anim == BOTH_SABERTAVION_STANCE_JKA_REN
		|| anim == BOTH_SABERDESANN_STANCE
		|| anim == BOTH_SABERDESANN_STANCE_JKA
		|| anim == BOTH_SABERDESANN_STANCE_JKA_ANI
		|| anim == BOTH_SABERDESANN_STANCE_JKA_DOOKU
		|| anim == BOTH_SABERDESANN_STANCE_JKA_MACE
		|| anim == BOTH_SABERDESANN_STANCE_JKA_DF2
		|| anim == BOTH_SABERDESANN_STANCE_JKA_CAL)
	{
		//match torso anim to walk/run anim if newMove is just LS_READY
		//FIXME: play both_stand2_random1 when you've been idle for a while
		switch (pm->ps->legsAnim)
		{
		case BOTH_WALK1:
		case BOTH_WALK1_VADER:
		case BOTH_WALK1_GALEN:
		case BOTH_WALK1_OBI3:
		case BOTH_WALK1_REN:
		case BOTH_WALK1_REY:
		case BOTH_WALK1_JANGO:
		case BOTH_WALK1_BDROID:
		case BOTH_WALK1_CAL:
		case BOTH_WALK1_GRIEV:
		case BOTH_WALK1_PAL:
		case BOTH_WALK1_DOOKU:
		case BOTH_WALK1_MAUL:
		case BOTH_WALK1_YODA:
		case BOTH_WALK1_MDA:
		case BOTH_WALK1_MDA_PAL:
		case BOTH_WALK1_MDA_BDROID:
		case BOTH_WALK2:
		case BOTH_WALK2_VADER:
		case BOTH_WALK2_GALEN:
		case BOTH_WALK2_OBI3:
		case BOTH_WALK2_REN:
		case BOTH_WALK2_REY:
		case BOTH_WALK2_JANGO:
		case BOTH_WALK2_BDROID:
		case BOTH_WALK2_CAL:
		case BOTH_WALK2_GRIEV:
		case BOTH_WALK2_PAL:
		case BOTH_WALK2_DOOKU:
		case BOTH_WALK2_MAUL:
		case BOTH_WALK2_YODA:
		case BOTH_WALK_STAFF:
		case BOTH_WALK_STAFF_BEN: //# Normal walk with staff
		case BOTH_WALK_STAFF_PAL:
		case BOTH_WALK_STAFF_MAUL:
		case BOTH_WALK_STAFF_AMD:
		case BOTH_WALK_DUAL:
		case BOTH_WALK_DUAL_AMD:
		case BOTH_WALKBACK1:
		case BOTH_WALKBACK1_VADER:
		case BOTH_WALKBACK1_GRIEV:
		case BOTH_WALKBACK_PISTOL:
		case BOTH_WALKBACK_BLASTER:
		case BOTH_WALKBACK_HEAVY:
		case BOTH_WALKBACK_GRENADE:
		case BOTH_WALKBACK2:
		case BOTH_WALKBACK2_YODA:
		case BOTH_WALKBACK2_GRIEV:
		case BOTH_WALKBACK_STAFF:
		case BOTH_WALKBACK_STAFF_MAUL:
		case BOTH_WALKBACK_DUAL:
		case BOTH_WALKBACK_DUAL_GALEN:
		case BOTH_WALKBACK_DUAL_MAUL:
		case BOTH_WALKBACK_DUALPISTOL:
		case BOTH_RUN1:
		case BOTH_RUN1_YODA:
		case BOTH_RUN1_VADER:
		case BOTH_RUN1_PAL:
		case BOTH_RUN1_MAUL:
		case BOTH_RUN1_OBI3:
		case BOTH_RUN1_REY:
		case BOTH_RUN1_BDROID:
		case BOTH_RUN1_GRIEV:
		case BOTH_SPRINT:
		case BOTH_SPRINT_BEN:
		case BOTH_SPRINT_YODA:
		case BOTH_SPRINT_VADER:
		case BOTH_SPRINT_GALEN:
		case BOTH_SPRINT_BDROID:
		case BOTH_SPRINT_GRIEV:
		case BOTH_SPRINT_PAL:
		case BOTH_SPRINT_MAUL:
		case BOTH_SPRINT_SINGLE_LIGHTSABER:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_BEN:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_REN:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_PAL:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL:
		case BOTH_SPRINT_STAFF_LIGHTSABER:
		case BOTH_SPRINT_DUAL_LIGHTSABER:
		case BOTH_SPRINT_DUAL_LIGHTSABER_BEN:
		case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
		case BOTH_SPRINT_DUAL_LIGHTSABER_BDROID:
		case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
		case BOTH_SPRINT_DUAL_LIGHTSABER_MAUL:
		case BOTH_RUN2:
		case BOTH_RUN2_YODA:
		case BOTH_RUN_STAFF:
		case BOTH_RUN_STAFF_BEN:
		case BOTH_RUN_STAFF_MAUL:
		case BOTH_RUN_STAFF_REY:
		case BOTH_RUN_STAFF_BDROID:
		case BOTH_RUN_DUAL:
		case BOTH_RUN_DUAL_BEN:
		case BOTH_RUNBACK1:
		case BOTH_RUNBACK1_VADER:
		case BOTH_RUNBACK2:
		case BOTH_RUNBACK2_YODA:
		case BOTH_RUNBACK2_VADER:
		case BOTH_RUNBACK2_GALEN:
		case BOTH_RUNBACK2_GRIEV:
		case BOTH_RUNBACK_DUAL_GALEN:
		case BOTH_RUNBACK_STAFF:
		case BOTH_RUNBACK_STAFF_MAUL:
		case BOTH_MENUIDLE1:
		case BOTH_SABERSINGLECROUCH:
		case BOTH_SABERSINGLECROUCH_ANI:
		case BOTH_SABERSINGLECROUCH_VADER:
		case BOTH_SABERSINGLECROUCH_OBI:
		case BOTH_SABERSINGLECROUCH_DF2:
		case BOTH_SABERSINGLECROUCH_OBI3:
		case BOTH_SABERSINGLECROUCH_REN:
		case BOTH_SABERSINGLECROUCH_REY:
		case BOTH_SABERDUALCROUCH:
		case BOTH_SABERDUALCROUCH_GALEN:
		case BOTH_SABERDUALCROUCH_KOTOR:
		case BOTH_SABERDUALCROUCH_DF2:
		case BOTH_SABERSTAFFCROUCH:
		case BOTH_SABERSTAFFCROUCH_BDROID:
		case BOTH_SABERSTAFFCROUCH_KOTOR:
		case BOTH_WALK1_STICK:
		case BOTH_WALK1_STICK_YODA:
			//////////////////////////////////////////
				// ANAKIN
		case BOTH_WALK1_ANI:
		case BOTH_WALK2_ANI:
		case BOTH_WALK_DUAL_ANI:
		case BOTH_WALK_DUAL_GALEN:
		case BOTH_WALK_DUAL_BDROID:
		case BOTH_WALK_DUAL_MAUL:
		case BOTH_RUN1_ANI:
		case BOTH_RUN2_ANI:
		case BOTH_RUN2_GALEN:
		case BOTH_RUN2_OBI3:
		case BOTH_RUN2_REN:
		case BOTH_RUN2_REY:
		case BOTH_RUN2_BDROID:
		case BOTH_RUN2_CAL:
		case BOTH_RUN2_GRIEV:
		case BOTH_RUN2_DOOKU:
		case BOTH_RUN_DUAL_ANI:
		case BOTH_RUN_DUAL_GALEN:
		case BOTH_RUN_DUAL_REY:
		case BOTH_RUN_DUAL_BDROID:
		case BOTH_RUN_STAFF_ANI:
		case BOTH_SPRINT_SINGLE_LIGHTSABER_ANI:
		case BOTH_SPRINT_STAFF_LIGHTSABER_ANI:
		case BOTH_SPRINT_STAFF_LIGHTSABER_GALEN:
		case BOTH_SPRINT_STAFF_LIGHTSABER_BDROID:
		case BOTH_SPRINT_STAFF_LIGHTSABER_CAL:
		case BOTH_SPRINT_STAFF_LIGHTSABER_PAL:
		case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
			///////////////////////////////////////////
				//BENKENOBI
		case BOTH_RUN1_BEN:
		case BOTH_RUN2_BEN:
		case BOTH_WALK1_BEN:
		case BOTH_WALK2_BEN:
			anim = pm->ps->legsAnim;
			break;
		default:;
		}
	}

	if (!PM_RidingVehicle())
	{
		if (!manual_blocking)
		{
			if (new_move == LS_A_LUNGE
				|| new_move == LS_A_JUMP_T__B_
				|| new_move == LS_A_BACKSTAB
				|| new_move == LS_A_BACK
				|| new_move == LS_A_BACK_CR
				|| new_move == LS_ROLL_STAB
				|| new_move == LS_A_FLIP_STAB
				|| new_move == LS_A_FLIP_SLASH
				|| new_move == LS_JUMPATTACK_DUAL
				|| new_move == LS_JUMPATTACK_ARIAL_LEFT
				|| new_move == LS_JUMPATTACK_ARIAL_RIGHT
				|| new_move == LS_JUMPATTACK_CART_LEFT
				|| new_move == LS_JUMPATTACK_CART_RIGHT
				|| new_move == LS_JUMPATTACK_STAFF_LEFT
				|| new_move == LS_JUMPATTACK_STAFF_RIGHT
				|| new_move == LS_BUTTERFLY_LEFT
				|| new_move == LS_BUTTERFLY_RIGHT
				|| new_move == LS_A_BACKFLIP_ATK
				|| new_move == LS_STABDOWN
				|| new_move == LS_STABDOWN_STAFF
				|| new_move == LS_STABDOWN_DUAL
				|| new_move == LS_DUAL_SPIN_PROTECT
				|| new_move == LS_STAFF_SOULCAL

				|| new_move == LS_A1_SPECIAL
				|| new_move == LS_A2_SPECIAL
				|| new_move == LS_A3_SPECIAL

				//  NEW KATA ANIMS FOR ANIMATION SYSTEM
				///////////////////////////////////////
				|| new_move == LS_A1_SPECIAL_YODA
				|| new_move == LS_A2_SPECIAL_ANAKIN
				|| new_move == LS_DUAL_SPIN_PROTECT_GRIEVOUS
				|| new_move == LS_STABDOWN_WINDU
				///////////////////////////////////////////
				|| new_move == LS_SMASHDOWN_DUAL
				|| new_move == LS_SMASHDOWN_SINGLE
				|| new_move == LS_SMASHDOWN_STAFF
				//////////////////////////////////////////

				|| new_move == LS_UPSIDE_DOWN_ATTACK
				|| new_move == LS_PULL_ATTACK_STAB
				|| new_move == LS_GRAPPLE_FIRE
				|| new_move == LS_PULL_ATTACK_SWING
				|| PM_KickMove(new_move))
			{
				parts = SETANIM_BOTH;
			}
			else if (PM_SpinningSaberAnim(anim))
			{
				//spins must be played on entire body
				parts = SETANIM_BOTH;
			}
			else if (PM_SpinningSaberAnim(pm->ps->legsAnim))
			{
				//spins must be played on entire body
				parts = SETANIM_BOTH;
				pm->ps->legsAnimTimer = pm->ps->torsoAnimTimer = 0;
			}
			else if (!pm->cmd.forwardmove && !pm->cmd.rightmove && !pm->cmd.upmove || pm->ps->speed == 0)
			{
				//not trying to run, duck or jump
				if (!PM_FlippingAnim(pm->ps->legsAnim) &&
					!PM_InRoll(pm->ps) &&
					!PM_InKnockDown(pm->ps) &&
					!PM_JumpingAnim(pm->ps->legsAnim) &&
					!PM_PainAnim(pm->ps->legsAnim) &&
					!PM_InSpecialJump(pm->ps->legsAnim) &&
					!PM_InSlopeAnim(pm->ps->legsAnim) &&
					!(pm->ps->pm_flags & PMF_DUCKED) &&
					new_move != LS_PUTAWAY &&
					new_move != LS_PUTAWAY_YODA && new_move != LS_PUTAWAY_VADER && new_move != LS_PUTAWAY_GALEN && new_move != LS_PUTAWAY_MAUL && new_move != LS_PUTAWAY_DOOKU && new_move != LS_PUTAWAY_PAL && new_move != LS_PUTAWAY_GRIEV && new_move != LS_PUTAWAY_CAL && new_move != LS_PUTAWAY_REN)
				{
					parts = SETANIM_BOTH;
				}
				else if (!(pm->ps->pm_flags & PMF_DUCKED)
					&& (new_move == LS_SPINATTACK_DUAL || new_move == LS_SPINATTACK))
				{
					parts = SETANIM_BOTH;
				}
			}
		}
	}
	else
	{
		if (!pm->ps->saberBlocked)
		{
			parts = SETANIM_BOTH;
			setflags &= ~SETANIM_FLAG_RESTART;
		}
	}

	//////////////////////////////////////////
	if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
	{
		// Apply Anim override BEFORE setting the animation
		anim = PM_ApplySaberAnimOverride(anim, new_move, flags);
	}
	////////////////////////////////////////////////////

	if (anim != -1)
	{
		PM_SetAnim(pm, parts, anim, setflags, saberMoveData[new_move].blend_time);
	}

	if (pm->ps->torsoAnim == anim)
	{
		//successfully changed anims
		if (pm->gent && pm->ps->SaberLength() > 1)
		{// saber is on.
			if (g_SerenityJediEngineMode->integer)
			{
				if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
				{
					PM_SaberFatigue(pm->ps, new_move); //drain blockpoints low cost
				}
				else
				{
					PM_NPCFatigue(pm->ps, new_move); //drainblockpoints low cost
				}
			}
			//update the attack fake flag
			PM_SaberFakeFlagUpdate(new_move);

			PM_SaberPerfectBlockUpdate(new_move);

			if (!PM_SaberInBounce(new_move) && !PM_SaberInReturn(new_move))
			{
				//switched away from a slow bounce move, remove the flags.
				pm->ps->userInt3 &= ~(1 << FLAG_SLOWBOUNCE);
				pm->ps->userInt3 &= ~(1 << FLAG_OLDSLOWBOUNCE);
				pm->ps->userInt3 &= ~(1 << FLAG_PARRIED);
				pm->ps->userInt3 &= ~(1 << FLAG_BLOCKING);
				pm->ps->userInt3 &= ~(1 << FLAG_BLOCKED);
				//cancel out Mblock flag
				pm->ps->userInt3 &= ~(1 << FLAG_MBLOCKBOUNCE);
			}

			if (PM_SaberInAttack(new_move) && pm->ps->saberFatigueChainCount < MISHAPLEVEL_THIRTEEN)
			{
				pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFATIGUE);
			}

			if (!PM_SaberInParry(new_move))
			{//cancel out pre-block flag
				pm->ps->userInt3 &= ~(1 << FLAG_PREBLOCK);
			}
			if (PM_SaberInAttack(new_move) || PM_SaberInSpecialAttack(anim))
			{
				//playing an attack
				if (pm->ps->saberMove != new_move)
				{
					//wasn't playing that attack before
					if (PM_SaberInSpecialAttack(anim))
					{
						WP_SaberSwingSound(pm->gent, 0, SWING_FAST);
						if (!PM_InCartwheel(pm->ps->torsoAnim))
						{
							//can still attack during a cartwheel/arial
							pm->ps->weaponTime = pm->ps->torsoAnimTimer; //so we know our weapon is busy
						}
					}
					else
					{
						switch (pm->ps->saberAnimLevel)
						{
						case SS_DESANN:
						case SS_BLASTER: // SS_BLASTER
						case SS_STRONG:
							WP_SaberSwingSound(pm->gent, 0, SWING_STRONG);
							break;
						case SS_MEDIUM:
						case SS_DUAL:
						case SS_STAFF:
							WP_SaberSwingSound(pm->gent, 0, SWING_MEDIUM);
							break;
						case SS_TAVION:
						case SS_FAST:
							WP_SaberSwingSound(pm->gent, 0, SWING_FAST);
							break;
						default:;
						}
					}
				}
				else if (setflags & SETANIM_FLAG_RESTART && PM_SaberInSpecialAttack(anim))
				{
					//sigh, if restarted a special, then set the weaponTime *again*
					if (!PM_InCartwheel(pm->ps->torsoAnim))
					{
						//can still attack during a cartwheel/arial
						pm->ps->weaponTime = pm->ps->torsoAnimTimer; //so we know our weapon is busy
					}
				}
			}
			else if (PM_SaberInStart(new_move))
			{// 2026-11-10 (audit, harmless): removed the "start anim damage delay" stub here. It worked out a delay and then
				// threw it away (the line that used it, saberDamageDebounceTime, was already commented out in base JKA).
				if (pm->ps->saberAnimLevel == SS_STRONG)
				{
					WP_SaberSwingSound(pm->gent, 0, SWING_FAST);
				}
			}
		}

		//Some special attacks can be started when sabers are off, make sure we turn them on, first!
		switch (new_move)
		{//make sure the saber is on!
		case LS_A_LUNGE:
		case LS_ROLL_STAB:
			if (PM_InSecondaryStyle())
			{//staff as medium or dual as fast
				if (pm->ps->dualSabers)
				{//only force on the first saber
					pm->ps->saber[0].Activate();
				}
				else if (pm->ps->saber[0].numBlades > 1)
				{//only force on the first saber's first blade
					pm->ps->SaberBladeActivate(0, 0);
				}
			}
			else
			{//turn on all blades on all sabers
				pm->ps->SaberActivate();
			}
			break;
		case LS_SPINATTACK_ALORA:
		case LS_SPINATTACK_DUAL:
		case LS_SPINATTACK:

		case LS_A1_SPECIAL:
		case LS_A2_SPECIAL:
		case LS_A3_SPECIAL:

			//  NEW KATA ANIMS FOR ANIMATION SYSTEM
			///////////////////////////////////////
		case LS_A1_SPECIAL_YODA:
		case LS_A2_SPECIAL_ANAKIN:
		case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
		case LS_STABDOWN_WINDU:
			///////////////////////////////////////////
		case LS_SMASHDOWN_DUAL:
		case LS_SMASHDOWN_SINGLE:
		case LS_SMASHDOWN_STAFF:
			//////////////////////////////////////////

		case LS_DUAL_SPIN_PROTECT:
		case LS_STAFF_SOULCAL:
			//FIXME: probably more...
			pm->ps->SaberActivate();
			if (pm->ps->dualSabers && pm->gent->weaponModel[1] == -1)
			{
				G_RemoveHolsterModels(pm->gent);
				WP_SaberAddG2SaberModels(pm->gent, qtrue);
			}
			break;
		default:
			break;
		}

		pm->ps->saberMove = new_move;
		pm->ps->saberBlocking = saberMoveData[new_move].blocking;

		if (pm->ps->clientNum == 0 || PM_ControlledByPlayer())
		{
			if (pm->ps->saberBlocked >= BLOCKED_UPPER_RIGHT_PROJ && pm->ps->saberBlocked <= BLOCKED_TOP_PROJ
				&& new_move >= LS_REFLECT_UP && new_move <= LS_REFLECT_LL)
			{
				//don't clear it when blocking projectiles
			}
			else
			{
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
		}
		else if (pm->ps->saberBlocked <= BLOCKED_ATK_BOUNCE ||
			!pm->ps->SaberActive() ||
			(new_move < LS_PARRY_UR || new_move > LS_REFLECT_LL))
		{
			//NPCs only clear blocked if not blocking?
			pm->ps->saberBlocked = BLOCKED_NONE;
		}

		if (pm->gent && pm->gent->client)
		{
			if (saberMoveData[new_move].trailLength > 0)
			{
				pm->gent->client->ps.SaberActivateTrail(saberMoveData[new_move].trailLength);
				// saber trail lasts for 75ms...feel free to change this if you want it longer or shorter
			}
			else
			{
				pm->gent->client->ps.SaberDeactivateTrail(0);
			}
		}
	}
}
// --- Funktion PM_ApplySaberAnimOverride: bg_pmove.cpp:22547-22817
static int PM_ApplySaberAnimOverride(int anim, saberMoveName_t new_move, const animFlags_t flags)
{
	if (!g_ActivateAnimationStyle || g_ActivateAnimationStyle->integer != 1)
	{
		return anim;
	}

	// PALPATINE OVERRIDES: his jump attack (a saber move, "Jump Att")
	if (flags.isPalpatine)
	{
		if (anim == BOTH_FORCELEAP2_T__B_ && PM_HasAnimation(pm->gent, BOTH_FORCELEAP2_T__B__PAL))
		{
			return BOTH_FORCELEAP2_T__B__PAL;
		}

		if (d_attackinfo->integer)
		{
			Com_Printf("PM_SetSaberMove: after  Palpatine swap anim=%d isPalpatine=%d\n", anim, flags.isPalpatine);
		}
	}

	// YODA OVERRIDES
	if (flags.isYoda)
	{
		if (anim == BOTH_A5__L__R && PM_HasAnimation(pm->gent, BOTH_A5__L__R_YODA))
		{
			return BOTH_A5__L__R_YODA;
		}
		if (anim == BOTH_A5__R__L && PM_HasAnimation(pm->gent, BOTH_A5__R__L_YODA))
		{
			return BOTH_A5__R__L_YODA;
		}
		if (anim == BOTH_A5_BL_TR && PM_HasAnimation(pm->gent, BOTH_A5_BL_TR_YODA))
		{
			return BOTH_A5_BL_TR_YODA;
		}
		if (anim == BOTH_A5_BR_TL && PM_HasAnimation(pm->gent, BOTH_A5_BR_TL_YODA))
		{
			return BOTH_A5_BR_TL_YODA;
		}
		if (anim == BOTH_A5_T__B_ && PM_HasAnimation(pm->gent, BOTH_A5_T__B__YODA))
		{
			return BOTH_A5_T__B__YODA;
		}
		if (anim == BOTH_A5_TL_BR && PM_HasAnimation(pm->gent, BOTH_A5_TL_BR_YODA))
		{
			return BOTH_A5_TL_BR_YODA;
		}
		if (anim == BOTH_A5_TR_BL && PM_HasAnimation(pm->gent, BOTH_A5_TR_BL_YODA))
		{
			return BOTH_A5_TR_BL_YODA;
		}
		if (anim == BOTH_T5__L__R && PM_HasAnimation(pm->gent, BOTH_T5__L__R_YODA))
		{
			return BOTH_T5__L__R_YODA;
		}
		if (anim == BOTH_T5__R__L && PM_HasAnimation(pm->gent, BOTH_T5__R__L_YODA))
		{
			return BOTH_T5__R__L_YODA;
		}
		if (anim == BOTH_T5_BL__R && PM_HasAnimation(pm->gent, BOTH_T5_BL__R_YODA))
		{
			return BOTH_T5_BL__R_YODA;
		}
		if (anim == BOTH_T5_BL_TR && PM_HasAnimation(pm->gent, BOTH_T5_BL_TR_YODA))
		{
			return BOTH_T5_BL_TR_YODA;
		}
		if (anim == BOTH_T5_BR_TL && PM_HasAnimation(pm->gent, BOTH_T5_BR_TL_YODA))
		{
			return BOTH_T5_BR_TL_YODA;
		}
		if (anim == BOTH_T5_TL_BR && PM_HasAnimation(pm->gent, BOTH_T5_TL_BR_YODA))
		{
			return BOTH_T5_TL_BR_YODA;
		}

		if (d_attackinfo->integer)
		{
			Com_Printf("PM_SetSaberMove: after  YODA swap anim=%d isYoda=%d\n", anim, flags.isYoda);
		}
	}

	// GALEN OVERRIDES: staff attacks/starts/returns, parries, knockaways, kicks, grapple (saber moves)
	if (flags.isGalenMarek)
	{
		if (anim == BOTH_A7_BL_TR && PM_HasAnimation(pm->gent, BOTH_A7_BL_TR_GALEN))
		{
			return BOTH_A7_BL_TR_GALEN;
		}
		if (anim == BOTH_A7_BR_TL && PM_HasAnimation(pm->gent, BOTH_A7_BR_TL_GALEN))
		{
			return BOTH_A7_BR_TL_GALEN;
		}
		if (anim == BOTH_A7_SLAP_L && PM_HasAnimation(pm->gent, BOTH_A7_SLAP_L_GALEN))
		{
			return BOTH_A7_SLAP_L_GALEN;
		}
		if (anim == BOTH_A7_SLAP_R && PM_HasAnimation(pm->gent, BOTH_A7_SLAP_R_GALEN))
		{
			return BOTH_A7_SLAP_R_GALEN;
		}
		if (anim == BOTH_A7_TL_BR && PM_HasAnimation(pm->gent, BOTH_A7_TL_BR_GALEN))
		{
			return BOTH_A7_TL_BR_GALEN;
		}
		if (anim == BOTH_A7_TR_BL && PM_HasAnimation(pm->gent, BOTH_A7_TR_BL_GALEN))
		{
			return BOTH_A7_TR_BL_GALEN;
		}
		if (anim == BOTH_A7_T__B_ && PM_HasAnimation(pm->gent, BOTH_A7_T__B__GALEN))
		{
			return BOTH_A7_T__B__GALEN;
		}
		if (anim == BOTH_A7__L__R && PM_HasAnimation(pm->gent, BOTH_A7__L__R_GALEN))
		{
			return BOTH_A7__L__R_GALEN;
		}
		if (anim == BOTH_A7__R__L && PM_HasAnimation(pm->gent, BOTH_A7__R__L_GALEN))
		{
			return BOTH_A7__R__L_GALEN;
		}
		if (anim == BOTH_S7_S7_BL && PM_HasAnimation(pm->gent, BOTH_S7_S7_BL_GALEN))
		{
			return BOTH_S7_S7_BL_GALEN;
		}
		if (anim == BOTH_S7_S7_BR && PM_HasAnimation(pm->gent, BOTH_S7_S7_BR_GALEN))
		{
			return BOTH_S7_S7_BR_GALEN;
		}
		if (anim == BOTH_S7_S7_TL && PM_HasAnimation(pm->gent, BOTH_S7_S7_TL_GALEN))
		{
			return BOTH_S7_S7_TL_GALEN;
		}
		if (anim == BOTH_S7_S7_TR && PM_HasAnimation(pm->gent, BOTH_S7_S7_TR_GALEN))
		{
			return BOTH_S7_S7_TR_GALEN;
		}
		if (anim == BOTH_S7_S7_T_ && PM_HasAnimation(pm->gent, BOTH_S7_S7_T__GALEN))
		{
			return BOTH_S7_S7_T__GALEN;
		}
		if (anim == BOTH_S7_S7__L && PM_HasAnimation(pm->gent, BOTH_S7_S7__L_GALEN))
		{
			return BOTH_S7_S7__L_GALEN;
		}
		if (anim == BOTH_S7_S7__R && PM_HasAnimation(pm->gent, BOTH_S7_S7__R_GALEN))
		{
			return BOTH_S7_S7__R_GALEN;
		}
		if (anim == BOTH_R7_BL_S7 && PM_HasAnimation(pm->gent, BOTH_R7_BL_S7_GALEN))
		{
			return BOTH_R7_BL_S7_GALEN;
		}
		if (anim == BOTH_R7_BR_S7 && PM_HasAnimation(pm->gent, BOTH_R7_BR_S7_GALEN))
		{
			return BOTH_R7_BR_S7_GALEN;
		}
		if (anim == BOTH_R7_B__S7 && PM_HasAnimation(pm->gent, BOTH_R7_B__S7_GALEN))
		{
			return BOTH_R7_B__S7_GALEN;
		}
		if (anim == BOTH_R7_TL_S7 && PM_HasAnimation(pm->gent, BOTH_R7_TL_S7_GALEN))
		{
			return BOTH_R7_TL_S7_GALEN;
		}
		if (anim == BOTH_R7_TR_S7 && PM_HasAnimation(pm->gent, BOTH_R7_TR_S7_GALEN))
		{
			return BOTH_R7_TR_S7_GALEN;
		}
		if (anim == BOTH_R7__L_S7 && PM_HasAnimation(pm->gent, BOTH_R7__L_S7_GALEN))
		{
			return BOTH_R7__L_S7_GALEN;
		}
		if (anim == BOTH_R7__R_S7 && PM_HasAnimation(pm->gent, BOTH_R7__R_S7_GALEN))
		{
			return BOTH_R7__R_S7_GALEN;
		}
		if (anim == BOTH_P1_S1_B_ && PM_HasAnimation(pm->gent, BOTH_P1_S1_B__GALEN))
		{
			return BOTH_P1_S1_B__GALEN;
		}
		if (anim == BOTH_P6_S1_B_ && PM_HasAnimation(pm->gent, BOTH_P6_S1_B__GALEN))
		{
			return BOTH_P6_S1_B__GALEN;
		}
		if (anim == BOTH_P7_S1_B_ && PM_HasAnimation(pm->gent, BOTH_P7_S1_B__GALEN))
		{
			return BOTH_P7_S1_B__GALEN;
		}
		if (anim == BOTH_P7_S7_BL_MD && PM_HasAnimation(pm->gent, BOTH_P7_S7_BL_MD_GALEN))
		{
			return BOTH_P7_S7_BL_MD_GALEN;
		}
		if (anim == BOTH_P7_S7_BR_MD && PM_HasAnimation(pm->gent, BOTH_P7_S7_BR_MD_GALEN))
		{
			return BOTH_P7_S7_BR_MD_GALEN;
		}
		if (anim == BOTH_P7_S7_TL_MD && PM_HasAnimation(pm->gent, BOTH_P7_S7_TL_MD_GALEN))
		{
			return BOTH_P7_S7_TL_MD_GALEN;
		}
		if (anim == BOTH_P7_S7_TR_MD && PM_HasAnimation(pm->gent, BOTH_P7_S7_TR_MD_GALEN))
		{
			return BOTH_P7_S7_TR_MD_GALEN;
		}
		if (anim == BOTH_P7_S7_T__MD && PM_HasAnimation(pm->gent, BOTH_P7_S7_T__MD_GALEN))
		{
			return BOTH_P7_S7_T__MD_GALEN;
		}
		if (anim == BOTH_K1_S1_TL_MD && PM_HasAnimation(pm->gent, BOTH_K1_S1_TL_MD_GALEN))
		{
			return BOTH_K1_S1_TL_MD_GALEN;
		}
		if (anim == BOTH_K1_S1_TR_MD && PM_HasAnimation(pm->gent, BOTH_K1_S1_TR_MD_GALEN))
		{
			return BOTH_K1_S1_TR_MD_GALEN;
		}
		if (anim == BOTH_KICK_F_MD && PM_HasAnimation(pm->gent, BOTH_KICK_F_MD_GALEN))
		{
			return BOTH_KICK_F_MD_GALEN;
		}
		if (anim == BOTH_SWEEP_KICK && PM_HasAnimation(pm->gent, BOTH_SWEEP_KICK_GALEN))
		{
			return BOTH_SWEEP_KICK_GALEN;
		}
		if (anim == BOTH_FLYING_KICK && PM_HasAnimation(pm->gent, BOTH_FLYING_KICK_GALEN))
		{
			return BOTH_FLYING_KICK_GALEN;
		}
		if (anim == BOTH_GRAPPLE_FIRE && PM_HasAnimation(pm->gent, BOTH_GRAPPLE_FIRE_GALEN))
		{
			return BOTH_GRAPPLE_FIRE_GALEN;
		}

		if (d_attackinfo->integer)
		{
			Com_Printf("PM_SetSaberMove: after  GALEN swap anim=%d isGalenMarek=%d\n", anim, flags.isGalenMarek);
		}
	}

	// GRIEVOUS OVERRIDES: his dual jump attack and dual spin attack (saber moves "DualJump Atk" / "DualSpinAtk")
	if (flags.isGrievous)
	{
		if (anim == BOTH_JUMPATTACK6 && PM_HasAnimation(pm->gent, BOTH_JUMPATTACK6_GRIEV))
		{
			return BOTH_JUMPATTACK6_GRIEV;
		}
		if (anim == BOTH_SPINATTACK6 && PM_HasAnimation(pm->gent, BOTH_SPINATTACK6_GRIEV))
		{
			return BOTH_SPINATTACK6_GRIEV;
		}
	}

	// DOOKU OVERRIDES: his two attacks stand in for the right-to-left and top-left-to-bottom-right swings of his
	// styles (desann and tavion, the styles his NPCs use). They are longer than those swings, by design.
	if (flags.isCountDooku)
	{
		if ((anim == BOTH_A4__R__L || anim == BOTH_A5__R__L)
			&& PM_HasAnimation(pm->gent, BOTH_ATTACK_MIDDLE_RIGHT_TO_MIDDLE_LEFT_DOOKU))
		{
			return BOTH_ATTACK_MIDDLE_RIGHT_TO_MIDDLE_LEFT_DOOKU;
		}
		if ((anim == BOTH_A4_TL_BR || anim == BOTH_A5_TL_BR) && PM_HasAnimation(pm->gent, BOTH_TOP_LEFT_BOTTOM_RIGHT_DOOKU))
		{
			return BOTH_TOP_LEFT_BOTTOM_RIGHT_DOOKU;
		}
	}

	return anim;
}
// --- Funktion PM_SaberAnimTransitionMove: bg_panimate.cpp:5908-6120
saberMoveName_t PM_SaberAnimTransitionMove(const saberMoveName_t curmove, const saberMoveName_t newmove)
{
	int retmove = newmove;

	if (curmove == LS_READY)
	{
		//just standing there
		switch (newmove)
		{
		case LS_A_TL2BR:
		case LS_A_L2R:
		case LS_A_BL2TR:
		case LS_A_BR2TL:
		case LS_A_R2L:
		case LS_A_TR2BL:
		case LS_A_T2B:
			//transition is the start
			retmove = LS_S_TL2BR + (newmove - LS_A_TL2BR);
			break;
		default:
			break;
		}
	}
	else
	{
		switch (newmove)
		{
			//transitioning to ready pose
		case LS_READY:
			switch (curmove)
			{
				//transitioning from an attack
			case LS_A_TL2BR:
			case LS_A_L2R:
			case LS_A_BL2TR:
			case LS_A_BR2TL:
			case LS_A_R2L:
			case LS_A_TR2BL:
			case LS_A_T2B:
				//transition is the return
				retmove = LS_R_TL2BR + (newmove - LS_A_TL2BR);
				break;
			case LS_B1_BR:
			case LS_B1__R:
			case LS_B1_TR:
			case LS_B1_T_:
			case LS_B1_TL:
			case LS_B1__L:
			case LS_B1_BL:
				//transitioning from a parry/reflection/knockaway/broken parry
			case LS_PARRY_UP:
			case LS_PARRY_UR:
			case LS_PARRY_UL:
			case LS_PARRY_LR:
			case LS_PARRY_LL:
			case LS_PARRY_B:
			case LS_REFLECT_UP:
			case LS_REFLECT_UR:
			case LS_REFLECT_UL:
			case LS_REFLECT_LR:
			case LS_REFLECT_LL:
			case LS_REFLECT_B:
			case LS_K1_T_:
			case LS_K1_TR:
			case LS_K1_TR_MD:
			case LS_K1_TR_PB:
			case LS_K1_TL:
			case LS_K1_TL_MD:
			case LS_K1_TL_PB:
			case LS_K1_BR:
			case LS_K1_BL:
			case LS_V1_BR:
			case LS_V1__R:
			case LS_V1_TR:
			case LS_V1_T_:
			case LS_V1_TL:
			case LS_V1__L:
			case LS_V1_BL:
			case LS_V1_B_:
			case LS_H1_T_:
			case LS_H1_TR:
			case LS_H1_TL:
			case LS_H1_BR:
			case LS_H1_BL:
				retmove = PM_ReturnforQuad(saberMoveData[curmove].endQuad);
				break;
			default:;
			}
			break;
			//transitioning to an attack
		case LS_A_TL2BR:
		case LS_A_L2R:
		case LS_A_BL2TR:
		case LS_A_BR2TL:
		case LS_A_R2L:
		case LS_A_TR2BL:
		case LS_A_T2B:
			if (newmove == curmove)
			{
				if (PM_SaberKataDone(curmove, newmove))
				{
					//done with this kata, must return to ready before attack again
					retmove = LS_R_TL2BR + (newmove - LS_A_TL2BR);
				}
				else
				{
					//okay to chain to another attack
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
				}
			}
			else if (saberMoveData[curmove].endQuad == saberMoveData[newmove].startQuad)
			{
				//new move starts from same quadrant
				retmove = newmove;
			}
			else
			{
				switch (curmove)
				{
					//transitioning from an attack
				case LS_A_TL2BR:
				case LS_A_L2R:
				case LS_A_BL2TR:
				case LS_A_BR2TL:
				case LS_A_R2L:
				case LS_A_TR2BL:
				case LS_A_T2B:
				case LS_D1_BR:
				case LS_D1__R:
				case LS_D1_TR:
				case LS_D1_T_:
				case LS_D1_TL:
				case LS_D1__L:
				case LS_D1_BL:
				case LS_D1_B_:
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
					break;
					//transitioning from a return
				case LS_R_TL2BR:
				case LS_R_L2R:
				case LS_R_BL2TR:
				case LS_R_BR2TL:
				case LS_R_R2L:
				case LS_R_TR2BL:
				case LS_R_T2B:
					//transition is the start
					retmove = LS_S_TL2BR + (newmove - LS_A_TL2BR);
					break;
					//transitioning from a bounce
					//bounces should transition to transitions before attacks.
				case LS_B1_BR:
				case LS_B1__R:
				case LS_B1_TR:
				case LS_B1_T_:
				case LS_B1_TL:
				case LS_B1__L:
				case LS_B1_BL:
					//transitioning from a parry/reflection/knockaway/broken parry
				case LS_PARRY_UP:
				case LS_PARRY_UR:
				case LS_PARRY_UL:
				case LS_PARRY_LR:
				case LS_PARRY_LL:
				case LS_PARRY_B:
				case LS_REFLECT_UP:
				case LS_REFLECT_UR:
				case LS_REFLECT_UL:
				case LS_REFLECT_LR:
				case LS_REFLECT_LL:
				case LS_REFLECT_B:
				case LS_K1_T_:
				case LS_K1_TR:
				case LS_K1_TR_MD:
				case LS_K1_TR_PB:
				case LS_K1_TL:
				case LS_K1_TL_MD:
				case LS_K1_TL_PB:
				case LS_K1_BR:
				case LS_K1_BL:
				case LS_V1_BR:
				case LS_V1__R:
				case LS_V1_TR:
				case LS_V1_T_:
				case LS_V1_TL:
				case LS_V1__L:
				case LS_V1_BL:
				case LS_V1_B_:
				case LS_H1_T_:
				case LS_H1_TR:
				case LS_H1_TL:
				case LS_H1_BR:
				case LS_H1_BL:
					retmove = transitionMove[saberMoveData[curmove].endQuad][saberMoveData[newmove].startQuad];
					break;
					//NB: transitioning from transitions is fine
				default:
					break;
				}
			}
			break;
			//transitioning to any other anim is not supported
		default:
			break;
		}
	}

	if (retmove == LS_NONE)
	{
		return newmove;
	}

	return static_cast<saberMoveName_t>(retmove);
}
// --- Funktion PM_SaberKataDone: bg_panimate.cpp:2978-3093
qboolean PM_SaberKataDone(const int curmove, const int newmove)
{
	if (pm->ps->forceRageRecoveryTime > level.time)
	{
		//rage recovery, only 1 swing at a time (tired)
		if (pm->ps->saberAttackChainCount > MISHAPLEVEL_NONE)
		{
			//swung once
			return qtrue;
		}
		//allow one attack
		return qfalse;
	}
	else if (pm->ps->forcePowersActive & 1 << FP_RAGE)
	{
		//infinite chaining when raged
		return qfalse;
	}
	else if (pm->ps->saber[0].maxChain == -1)
	{
		return qfalse;
	}
	else if (pm->ps->saber[0].maxChain != 0)
	{
		if (pm->ps->saberAttackChainCount >= pm->ps->saber[0].maxChain)
		{
			return qtrue;
		}
		return qfalse;
	}

	if (pm->ps->saberAnimLevel == SS_DESANN || pm->ps->saberAnimLevel == SS_BLASTER || pm->ps->saberAnimLevel == SS_TAVION)
	{
		//desann and tavion can link up as many attacks as they want
		return qfalse;
	}
	if (pm->ps->saberAnimLevel == SS_STAFF)
	{
		return qfalse;
	}
	else if (pm->ps->saberAnimLevel == SS_DUAL)
	{
		return qfalse;
	}
	else if (pm->ps->saberAnimLevel == FORCE_LEVEL_3)
	{
		if (curmove == LS_NONE || newmove == LS_NONE)
		{
			if (pm->ps->saberAnimLevel >= FORCE_LEVEL_3 && pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_NONE, MISHAPLEVEL_MIN))
			{
				return qtrue;
			}
		}
		else if (pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_TWO, MISHAPLEVEL_THREE))
		{
			return qtrue;
		}
		else if (pm->ps->saberAttackChainCount > MISHAPLEVEL_NONE)
		{
			const int chain_angle = PM_SaberAttackChainAngle(curmove, newmove);
			if (chain_angle < 135 || chain_angle > 215)
			{
				//if trying to chain to a move that doesn't continue the momentum
				return qtrue;
			}
			if (chain_angle == 180)
			{
				//continues the momentum perfectly, allow it to chain 66% of the time
				if (pm->ps->saberAttackChainCount > MISHAPLEVEL_MIN)
				{
					return qtrue;
				}
			}
			else
			{
				//would continue the movement somewhat, 50% chance of continuing
				if (pm->ps->saberAttackChainCount > MISHAPLEVEL_TWO)
				{
					return qtrue;
				}
			}
		}
	}
	else
	{
		if (newmove == LS_A_TL2BR ||
			newmove == LS_A_L2R ||
			newmove == LS_A_BL2TR ||
			newmove == LS_A_BR2TL ||
			newmove == LS_A_R2L ||
			newmove == LS_A_TR2BL)
		{ //lower chaining tolerance for spinning saber anims
			int chainTolerance = 0;

			if (pm->ps->saberAnimLevel == FORCE_LEVEL_1)
			{
				chainTolerance = 5;
			}
			else
			{
				chainTolerance = 3;
			}

			if (pm->ps->saberAttackChainCount >= chainTolerance && Q_irand(MISHAPLEVEL_MIN, pm->ps->saberAttackChainCount) > chainTolerance)
			{
				return qtrue;
			}
		}
		if ((pm->ps->saberAnimLevel == FORCE_LEVEL_2 || pm->ps->saberAnimLevel == SS_DUAL)
			&& pm->ps->saberAttackChainCount > Q_irand(MISHAPLEVEL_TWO, MISHAPLEVEL_LIGHT))
		{
			return qtrue;
		}
	}
	return qfalse;
}
// --- Funktion PM_ReadyPoseForSaberAnimLevel: bg_pmove.cpp:19035-19454
int PM_ReadyPoseForSaberAnimLevel(void)
{
	int anim = 0;

	animFlags_t flags = PM_Animationstyletable(pm);

	// Riding a vehicle â no saber ready pose
	if (PM_RidingVehicle())
	{
		return -1;
	}

	// NPCs (nonâplayer controlled) use their own ready pose logic
	if (pm->ps->clientNum && PM_ControlledByPlayer() == qfalse)
	{
		anim = PM_ReadyPoseForSaberAnimLevelNPC();
		return anim;
	}

	// Ducking overrides everything else
	if ((pm->ps->pm_flags & PMF_DUCKED) != 0)
	{
		anim = PM_ReadyPoseForSaberAnimLevelDucked();
		return anim;
	}

	// Serenity Jedi Engine mode 2 overrides JKA stance table
	if (g_SerenityJediEngineMode->integer == 2)
	{
		if (g_RealisticBlockingMode->integer != 0)
		{
			// Cosmetic mode OFF:
			//  - Sith Lords use BOTH_STAND9
			//  - Everyone else uses BOTH_STAND1
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_SITHLORD)
				{
					anim = BOTH_STAND9;
				}
				else if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_GALEN)
				{
					anim = BOTH_STAND2IDLE2;
				}
				else if (flags.isBattleDroid == qtrue)
				{
					anim = BOTH_STAND1_BDROID;
				}
				else
				{
					anim = BOTH_STAND1;
				}
			}
			else
			{
				if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_SITHLORD)
				{
					anim = BOTH_STAND9;
				}
				else if (pm->gent != NULL &&
					pm->gent->client != NULL &&
					pm->gent->client->NPC_class == CLASS_GALEN)
				{
					anim = BOTH_STAND2IDLE2;
				}
				else
				{
					anim = BOTH_STAND1;
				}
			}
		}
		else
		{
			// Cosmetic mode ON:
			//  Use AMD helper stance (may place block box differently)
			anim = PM_ReadyPoseForSaberAnimLevelAMD();
		}

		return anim;
	}

	// JKA fallback stance table (nonâSJE2)
	switch (pm->ps->saberAnimLevel)
	{
	case SS_DUAL:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isGalenMarek == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_GALEN;
			}
			else if (flags.isMovieDuels == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_MD;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_KOTOR;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_DF2;
			}
			else if (flags.isCalKestis == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_CAL;
			}
			else if (flags.isGrievous == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_GRIEV;
			}
			else if (flags.isPalpatine == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_PAL;
			}
			else if (flags.isMaul == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_MAUL;
			}
			else
			{
				anim = BOTH_SABERDUAL_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERDUAL_STANCE_JKA;
		}
		break;

	case SS_STAFF:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isGalenMarek == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_GALEN;
			}
			else if (flags.isMovieDuels == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_MD;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_KOTOR;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_DF2;
			}
			else if (flags.isBattleDroid == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_BDROID;
			}
			else if (flags.isCalKestis == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_CAL;
			}
			else if (flags.isMaul == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_MAUL;
			}
			else
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERSTAFF_STANCE_JKA;
		}
		break;

	case SS_FAST:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isAnakin == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_ANI;
			}
			else if (flags.isBenKenobi == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_BEN;
			}
			else if (flags.isVader == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_VADER;
			}
			else if (flags.isPalpatine == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_PAL;
			}
			else if (flags.isCountDooku == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_DOOKU;
			}
			else if (flags.isMaul == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_MAUL;
			}
			else if (flags.isLukeSkywalker == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_LUKE;
			}
			else if (flags.isMaceWindu == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_MACE;
			}
			else if (flags.isObiWan == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_OBI;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_KOTOR;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_DF2;
			}
			else if (flags.isObiWanEP3 == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_OBI3;
			}
			else if (flags.isKyloRen == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_REN;
			}
			else if (flags.isRey == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_REY;
			}
			else if (flags.isCalKestis == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_CAL;
			}
			else if (flags.isGrievous == qtrue)
			{
				anim = BOTH_SABERFAST_STANCE_JKA_GRIEV;
			}
			else
			{
				anim = BOTH_SABERFAST_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERFAST_STANCE_JKA;
		}
		break;

	case SS_TAVION:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isBenKenobi == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_BEN;
			}
			else if (flags.isYoda == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_YODA;
			}
			else if (flags.isVader == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_VADER;
			}
			else if (flags.isMaul == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_MAUL;
			}
			else if (flags.isMaceWindu == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_MACE;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_DF2;
			}
			else if (flags.isObiWanEP3 == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_OBI3;
			}
			else if (flags.isKyloRen == qtrue)
			{
				anim = BOTH_SABERTAVION_STANCE_JKA_REN;
			}
			else
			{
				anim = BOTH_SABERTAVION_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERTAVION_STANCE_JKA;
		}
		break;

	case SS_STRONG:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isAnakin == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_ANI;
			}
			else if (flags.isBenKenobi == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_BEN;
			}
			else if (flags.isVader == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_VADER;
			}
			else if (flags.isGalenMarek == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_GALEN;
			}
			else if (flags.isLukeSkywalker == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_LUKE;
			}
			else if (flags.isQuiGonJinn == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_GON;
			}
			else if (flags.isObiWan == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_OBI;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_KOTOR;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_DF2;
			}
			else if (flags.isObiWanEP3 == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_OBI3;
			}
			else if (flags.isKyloRen == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_REN;
			}
			else if (flags.isRey == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_REY;
			}
			else if (flags.isPalpatine == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_PAL;
			}
			else if (flags.isMaul == qtrue)
			{
				anim = BOTH_SABERSLOW_STANCE_JKA_MAUL;
			}
			else
			{
				anim = BOTH_SABERSLOW_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERSLOW_STANCE_JKA;
		}
		break;

	case SS_DESANN:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isAnakin == qtrue)
			{
				anim = BOTH_SABERDESANN_STANCE_JKA_ANI;
			}
			else if (flags.isCountDooku == qtrue)
			{
				anim = BOTH_SABERDESANN_STANCE_JKA_DOOKU;
			}
			else if (flags.isMaceWindu == qtrue)
			{
				anim = BOTH_SABERDESANN_STANCE_JKA_MACE;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERDESANN_STANCE_JKA_DF2;
			}
			else if (flags.isCalKestis == qtrue)
			{
				anim = BOTH_SABERDESANN_STANCE_JKA_CAL;
			}
			else
			{
				anim = BOTH_SABERDESANN_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERDESANN_STANCE_JKA;
		}
		break;

	case SS_MEDIUM:
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
		// 2026-11-10 (audit): "if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)" had the same code in both branches; kept one
		anim = BOTH_STAND2;
		break;

	case SS_NONE:
	default:
		anim = BOTH_STAND2;
		break;
	}

	return anim;
}
// --- Funktion PM_CheckClearSaberBlock: bg_pmove.cpp:27325-27347
static void PM_CheckClearSaberBlock()
{
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		if (pm->ps->saberBlocked >= BLOCKED_UPPER_RIGHT_PROJ && pm->ps->saberBlocked <= BLOCKED_TOP_PROJ)
		{
			//blocking a projectile
			if (pm->ps->forcePowerDebounce[FP_SABER_DEFENSE] < level.time)
			{
				//block is done or breaking out of it with an attack
				pm->ps->weaponTime = 0;
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
			else if (pm->cmd.buttons & BUTTON_ATTACK && !(pm->ps->ManualBlockingFlags & 1 << MBF_HOLDINGBLOCK))
			{
				//block is done or breaking out of it with an attack
				pm->ps->weaponTime = 0;
				pm->ps->saberBlocked = BLOCKED_NONE;
			}
		}
	}
}
// --- Funktion PM_CheckAltKickAttack: bg_pmove.cpp:26316-26326
static qboolean PM_CheckAltKickAttack()
{
	if (pm->cmd.buttons & BUTTON_ALT_ATTACK || pm->cmd.buttons & BUTTON_KICK
		&& !(pm->cmd.buttons & BUTTON_DASH)
		&& pm->gent->client->NPC_class != CLASS_DROIDEKA
		&& (!PM_FlippingAnim(pm->ps->legsAnim) || pm->ps->legsAnimTimer <= 250))
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_CanDoDualDoubleAttacks: bg_pmove.cpp:22232-22260
static qboolean PM_CanDoDualDoubleAttacks()
{
	if (pm->ps->saber[0].saberFlags & SFL_NO_MIRROR_ATTACKS)
	{
		return qfalse;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_MIRROR_ATTACKS)
	{
		return qfalse;
	}
	//NOTE: assumes you're using SS_DUAL style and have both sabers on...
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		return qtrue;
	}
	if (pm->gent && pm->gent->NPC && pm->gent->NPC->rank >= Q_irand(RANK_LT_COMM, RANK_CAPTAIN + 2))
	{
		//high-rank NPC
		return qtrue;
	}
	if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_ALORA)
	{
		//Alora
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_InSecondaryStyle: bg_panimate.cpp:3521-3536
qboolean PM_InSecondaryStyle()
{
	if (pm->ps->saber[0].numBlades > 1
		&& pm->ps->saber[0].singleBladeStyle
		&& pm->ps->saber[0].stylesForbidden & 1 << pm->ps->saber[0].singleBladeStyle
		&& pm->ps->saberAnimLevel == pm->ps->saber[0].singleBladeStyle)
	{
		return qtrue;
	}

	if (pm->ps->dualSabers && !pm->ps->saber[1].Active())
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SaberFakeFlagUpdate: bg_pmove.cpp:34938-34949
void PM_SaberFakeFlagUpdate(const int new_move)
{
	//checks to see if the attack fake flag needs to be removed.
	if (!PM_SaberInTransition(new_move) && !PM_SaberInStart(new_move) && !PM_SaberInAttackPure(new_move))
	{
		//not going into an attack move, clear the flag
		if (pm && pm->ps && pm->ps->userInt3 & 1 << FLAG_ATTACKFAKE)
		{
			pm->ps->userInt3 &= ~(1 << FLAG_ATTACKFAKE);
		}
	}
}
// --- Funktion PM_SaberPerfectBlockUpdate: bg_pmove.cpp:34951-34964
void PM_SaberPerfectBlockUpdate(const int new_move)
{
	// This is the manual blocking state.
	const qboolean is_manual_blocking = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;

	// Conditions that cancel perfect block
	if (is_manual_blocking == qfalse ||
		PM_SaberInBounce(new_move) == qtrue ||
		PM_SaberInMassiveBounce(pm->ps->torsoAnim) == qtrue ||
		PM_SaberInAttack(new_move) == qtrue)
	{
		pm->ps->userInt3 &= ~(1 << FLAG_PERFECTBLOCK); // Clear perfect block flag
	}
}
// --- Funktion PM_ControlledByPlayer: bg_pmove.cpp:305-308
qboolean PM_ControlledByPlayer()
{
	return G_ControlledByPlayer(pm->gent);
}
// --- Funktion PM_SaberInReflect: bg_panimate.cpp:2379-2386
qboolean PM_SaberInReflect(const int move)
{
	if (move >= LS_REFLECT_UP && move <= LS_REFLECT_LL)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SaberInReturn: bg_panimate.cpp:2232-2239
qboolean PM_SaberInReturn(const int move)
{
	if (move >= LS_R_TL2BR && move <= LS_R_T2B)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SaberInStart: bg_panimate.cpp:2223-2230
qboolean PM_SaberInStart(const int move)
{
	if (move >= LS_S_TL2BR && move <= LS_S_T2B)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SaberInTransition: bg_panimate.cpp:2214-2221
qboolean PM_SaberInTransition(const int move)
{
	if (move >= LS_T1_BR__R && move <= LS_T1_BL__L)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SaberInBounce: bg_panimate.cpp:2308-2319
qboolean PM_SaberInBounce(const int move)
{
	if (move >= LS_B1_BR && move <= LS_B1_BL)
	{
		return qtrue;
	}
	if (move >= LS_D1_BR && move <= LS_D1_BL)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SaberInBrokenParry: bg_panimate.cpp:2321-2332
qboolean PM_SaberInBrokenParry(const int move)
{
	if (move >= LS_V1_BR && move <= LS_V1_B_)
	{
		return qtrue;
	}
	if (move >= LS_H1_T_ && move <= LS_H1_BL)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SaberInParry: bg_panimate.cpp:2343-2357
qboolean PM_SaberInParry(const int move)
{
	switch (move)
	{
	case LS_PARRY_UP:
	case LS_PARRY_UR:
	case LS_PARRY_UL:
	case LS_PARRY_LR:
	case LS_PARRY_LL:
	case LS_PARRY_B:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SaberInKnockaway: bg_panimate.cpp:2359-2377
qboolean PM_SaberInKnockaway(const int move)
{
	switch (move)
	{
	case LS_K1_T_:
	case LS_K1_TR:
	case LS_K1_TR_MD:
	case LS_K1_TR_PB:
	case LS_K1_TL:
	case LS_K1_TL_MD:
	case LS_K1_TL_PB:
	case LS_K1_BR:
	case LS_K1_BL:
		//
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SaberInIdle: bg_panimate.cpp:1771-1801
qboolean PM_SaberInIdle(const int move)
{
	switch (move)
	{
	case LS_NONE:
	case LS_READY:
	case LS_DRAW:
	case LS_DRAW_YODA:
	case LS_DRAW_VADER:
	case LS_DRAW_GALEN:
	case LS_DRAW_MAUL:
	case LS_DRAW_DOOKU:
	case LS_DRAW_PAL:
	case LS_DRAW_GRIEV:
	case LS_DRAW_CAL:
	case LS_DRAW_REN:
	case LS_PUTAWAY:
	case LS_PUTAWAY_YODA:
	case LS_PUTAWAY_VADER:
	case LS_PUTAWAY_GALEN:
	case LS_PUTAWAY_MAUL:
	case LS_PUTAWAY_DOOKU:
	case LS_PUTAWAY_PAL:
	case LS_PUTAWAY_GRIEV:
	case LS_PUTAWAY_CAL:
	case LS_PUTAWAY_REN:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SaberInSpecial: bg_panimate.cpp:2388-2470
qboolean PM_SaberInSpecial(const int move)
{
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_KICK_F:
	case LS_KICK_F_MD:
	case LS_KICK_B:
	case LS_KICK_SWEEP:
	case LS_KICK_R:
	case LS_SMACK_R:
	case LS_KICK_L:
	case LS_SMACK_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_KICK_F_AIR:
	case LS_FLYING_KICK:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
	case LS_STABDOWN:
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_STAFF_SOULCAL:

	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:

		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case LS_A1_SPECIAL_YODA:
	case LS_A2_SPECIAL_ANAKIN:
	case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
		//////////////////////////////////////////

	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_GRAPPLE_FIRE:
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SLAP_R:
	case LS_SLAP_L:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SaberInAttack: bg_panimate.cpp:2108-2194
qboolean PM_SaberInAttack(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	switch (move)
	{
	case LS_A_BACK:
	case LS_A_BACK_CR:
	case LS_A_BACKSTAB:
	case LS_ROLL_STAB:
	case LS_A_LUNGE:
	case LS_A_JUMP_T__B_:
	case LS_A_FLIP_STAB:
	case LS_A_FLIP_SLASH:
	case LS_JUMPATTACK_DUAL:
	case LS_JUMPATTACK_ARIAL_LEFT:
	case LS_JUMPATTACK_ARIAL_RIGHT:
	case LS_JUMPATTACK_CART_LEFT:
	case LS_JUMPATTACK_CART_RIGHT:
	case LS_JUMPATTACK_STAFF_LEFT:
	case LS_JUMPATTACK_STAFF_RIGHT:
	case LS_BUTTERFLY_LEFT:
	case LS_BUTTERFLY_RIGHT:
	case LS_A_BACKFLIP_ATK:
	case LS_SPINATTACK_DUAL:
	case LS_SPINATTACK:
	case LS_LEAP_ATTACK:
	case LS_JUMPDASH_ATTACK:
	case LS_SWOOP_ATTACK_RIGHT:
	case LS_SWOOP_ATTACK_LEFT:
	case LS_TAUNTAUN_ATTACK_RIGHT:
	case LS_TAUNTAUN_ATTACK_LEFT:
	case LS_KICK_F:
	case LS_KICK_F_MD:
	case LS_KICK_B:
	case LS_KICK_SWEEP:
	case LS_KICK_R:
	case LS_SMACK_R:
	case LS_KICK_L:
	case LS_SMACK_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_KICK_F_AIR:
	case LS_FLYING_KICK:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
	case LS_STABDOWN:
	case LS_STABDOWN_STAFF:
	case LS_STABDOWN_DUAL:
	case LS_DUAL_SPIN_PROTECT:
	case LS_STAFF_SOULCAL:

	case LS_A1_SPECIAL:
	case LS_A2_SPECIAL:
	case LS_A3_SPECIAL:

		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case LS_A1_SPECIAL_YODA:
	case LS_A2_SPECIAL_ANAKIN:
	case LS_DUAL_SPIN_PROTECT_GRIEVOUS:
	case LS_STABDOWN_WINDU:
		///////////////////////////////////////////
	case LS_SMASHDOWN_DUAL:
	case LS_SMASHDOWN_SINGLE:
	case LS_SMASHDOWN_STAFF:
		//////////////////////////////////////////

	case LS_UPSIDE_DOWN_ATTACK:
	case LS_PULL_ATTACK_STAB:
	case LS_GRAPPLE_FIRE:
	case LS_PULL_ATTACK_SWING:
	case LS_SPINATTACK_ALORA:
	case LS_DUAL_FB:
	case LS_DUAL_LR:
	case LS_HILT_BASH:
	case LS_SLAP_R:
	case LS_SLAP_L:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SaberInSpecialAttack: bg_panimate.cpp:1836-1944
qboolean PM_SaberInSpecialAttack(const int anim)
{
	switch (anim)
	{
	case BOTH_A2_STABBACK1:
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_ROLL_STAB:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_LUNGE2_B__T_:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK6_GRIEV:
	case BOTH_JUMPATTACK7:
	case BOTH_SPINATTACK6:
	case BOTH_SPINATTACK6_GRIEV:
	case BOTH_SPINATTACK7:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_VS_ATR_S:
	case BOTH_VS_ATL_S:
	case BOTH_VT_ATR_S:
	case BOTH_VT_ATL_S:
	case BOTH_A7_KICK_F:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_A7_KICK_B:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_A7_KICK_R:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
	case BOTH_A7_KICK_F_AIR:
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
	case BOTH_STABDOWN:
	case BOTH_STABDOWN_STAFF:
	case BOTH_STABDOWN_DUAL:
	case BOTH_A6_SABERPROTECT:
	case BOTH_A7_SOULCAL:

	case BOTH_A1_SPECIAL:
	case BOTH_A2_SPECIAL:
	case BOTH_A3_SPECIAL:

		//  NEW KATA ANIMS FOR ANIMATION SYSTEM
		///////////////////////////////////////
	case BOTH_A1_SPECIAL_YODA:
	case BOTH_A2_SPECIAL_ANI:
	case BOTH_A6_SABERPROTECT_GRIEV:
	case BOTH_STABDOWN_WINDU:
		///////////////////////////////////////////
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_SMASHDOWN_SINGLE:
	case BOTH_SMASHDOWN_STAFF:
		//////////////////////////////////////////

	case BOTH_FLIP_ATTACK7:
	case BOTH_PULL_IMPALE_STAB:
	case BOTH_PULL_IMPALE_SWING:
	case BOTH_ALORA_SPIN_SLASH:
	case BOTH_A6_FB:
	case BOTH_A6_LR:
	case BOTH_A7_HILT:
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_SLAP_L_GALEN:
	case BOTH_LK_S_DL_S_SB_1_W:
	case BOTH_LK_S_DL_T_SB_1_W:
	case BOTH_LK_S_ST_S_SB_1_W:
	case BOTH_LK_S_ST_T_SB_1_W:
	case BOTH_LK_S_S_S_SB_1_W:
	case BOTH_LK_S_S_T_SB_1_W:
	case BOTH_LK_DL_DL_S_SB_1_W:
	case BOTH_LK_DL_DL_T_SB_1_W:
	case BOTH_LK_DL_ST_S_SB_1_W:
	case BOTH_LK_DL_ST_T_SB_1_W:
	case BOTH_LK_DL_S_S_SB_1_W:
	case BOTH_LK_DL_S_T_SB_1_W:
	case BOTH_LK_ST_DL_S_SB_1_W:
	case BOTH_LK_ST_DL_T_SB_1_W:
	case BOTH_LK_ST_ST_S_SB_1_W:
	case BOTH_LK_ST_ST_T_SB_1_W:
	case BOTH_LK_ST_S_S_SB_1_W:
	case BOTH_LK_ST_S_T_SB_1_W:
	case BOTH_HANG_ATTACK:
	case BOTH_GRAPPLE_FIRE:
	case BOTH_GRAPPLE_FIRE_GALEN:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SpinningSaberAnim: bg_pmove.cpp:10998-11110
qboolean PM_SpinningSaberAnim(const int anim)
{
	switch (anim)
	{
		//level 1 - FIXME: level 1 will have *no* spins
	case BOTH_T1_BR_BL:
	case BOTH_T1__R__L:
	case BOTH_T1__R_BL:
	case BOTH_T1_TR_BL:
	case BOTH_T1_BR_TL:
	case BOTH_T1_BR__L:
	case BOTH_T1_TL_BR:
	case BOTH_T1__L_BR:
	case BOTH_T1__L__R:
	case BOTH_T1_BL_BR:
	case BOTH_T1_BL__R:
	case BOTH_T1_BL_TR:
		//level 2
	case BOTH_T2_BR__L:
	case BOTH_T2_BR_BL:
	case BOTH_T2__R_BL:
	case BOTH_T2__L_BR:
	case BOTH_T2_BL_BR:
	case BOTH_T2_BL__R:
		//level 3
	case BOTH_T3_BR__L:
	case BOTH_T3_BR_BL:
	case BOTH_T3__R_BL:
	case BOTH_T3__L_BR:
	case BOTH_T3_BL_BR:
	case BOTH_T3_BL__R:
		//level 4
	case BOTH_T4_BR__L:
	case BOTH_T4_BR_BL:
	case BOTH_T4__R_BL:
	case BOTH_T4__L_BR:
	case BOTH_T4_BL_BR:
	case BOTH_T4_BL__R:
		//level 5
	case BOTH_T5_BR_BL:
	case BOTH_T5__R__L:
	case BOTH_T5__R__L_YODA:
	case BOTH_T5__R_BL:
	case BOTH_T5_TR_BL:
	case BOTH_T5_BR_TL:
	case BOTH_T5_BR_TL_YODA:
	case BOTH_T5_BR__L:
	case BOTH_T5_TL_BR:
	case BOTH_T5_TL_BR_YODA:
	case BOTH_T5__L_BR:
	case BOTH_T5__L__R:
	case BOTH_T5__L__R_YODA:
	case BOTH_T5_BL_BR:
	case BOTH_T5_BL__R:
	case BOTH_T5_BL__R_YODA:
	case BOTH_T5_BL_TR:
	case BOTH_T5_BL_TR_YODA:
		//level 6
	case BOTH_T6_BR_TL:
	case BOTH_T6__R_TL:
	case BOTH_T6__R__L:
	case BOTH_T6__R_BL:
	case BOTH_T6_TR_TL:
	case BOTH_T6_TR__L:
	case BOTH_T6_TR_BL:
	case BOTH_T6_T__TL:
	case BOTH_T6_T__BL:
	case BOTH_T6_TL_BR:
	case BOTH_T6__L_BR:
	case BOTH_T6__L__R:
	case BOTH_T6_TL__R:
	case BOTH_T6_TL_TR:
	case BOTH_T6__L_TR:
	case BOTH_T6__L_T_:
	case BOTH_T6_BL_T_:
	case BOTH_T6_BR__L:
	case BOTH_T6_BR_BL:
	case BOTH_T6_BL_BR:
	case BOTH_T6_BL__R:
	case BOTH_T6_BL_TR:
		//level 7
	case BOTH_T7_BR_TL:
	case BOTH_T7_BR__L:
	case BOTH_T7_BR_BL:
	case BOTH_T7__R__L:
	case BOTH_T7__R_BL:
	case BOTH_T7_TR__L:
	case BOTH_T7_T___R:
	case BOTH_T7_TL_BR:
	case BOTH_T7__L_BR:
	case BOTH_T7__L__R:
	case BOTH_T7_BL_BR:
	case BOTH_T7_BL__R:
	case BOTH_T7_BL_TR:
	case BOTH_T7_TL_TR:
	case BOTH_T7_T__BR:
	case BOTH_T7__L_TR:
	case BOTH_V7_BL_S7:
		//special
		//case BOTH_A2_STABBACK1:
	case BOTH_ATTACK_BACK:
	case BOTH_CROUCHATTACKBACK1:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_KickMove: bg_panimate.cpp:2472-2499
qboolean PM_KickMove(const int move)
{
	switch (move)
	{
	case LS_KICK_F:
	case LS_KICK_F_MD:
	case LS_KICK_B:
	case LS_KICK_SWEEP:
	case LS_KICK_R:
	case LS_SMACK_R:
	case LS_KICK_L:
	case LS_SMACK_L:
	case LS_KICK_S:
	case LS_KICK_BF:
	case LS_KICK_RL:
	case LS_HILT_BASH:
	case LS_SLAP_R:
	case LS_SLAP_L:
	case LS_KICK_F_AIR:
	case LS_FLYING_KICK:
	case LS_KICK_B_AIR:
	case LS_KICK_R_AIR:
	case LS_KICK_L_AIR:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SetAnim: bg_panimate.cpp:7335-7409
void PM_SetAnim(const pmove_t* pm, int set_anim_parts, int anim, const int set_anim_flags, const int blend_time)
{
	// FIXME : once torsoAnim and legsAnim are in the same structure for NPC and Players
	// rename PM_SetAnimFinal to PM_SetAnim and have both NPC and Players call PM_SetAnim

	anim = PM_MoveAnimFallback(pm->gent, anim);

	if (pm->ps->pm_type >= PM_DEAD)
	{
		//FIXME: sometimes we'll want to set anims when your dead... twitches, impacts, etc.
		return;
	}

	if (pm->gent == nullptr)
	{
		return;
	}

	if (pm->ps->stasisTime > level.time)
	{
		return;
	}

	if (pm->ps->stasisJediTime > level.time)
	{
		return;
	}

	if (!pm->gent || pm->gent->health > 0)
	{
		//don't lock anims if the guy is dead
		if (pm->ps->torsoAnimTimer
			&& PM_LockedAnim(pm->ps->torsoAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_TORSO;
		}

		if (pm->ps->legsAnimTimer
			&& PM_LockedAnim(pm->ps->legsAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_LEGS;
		}
	}

	if (!set_anim_parts)
	{
		return;
	}

	if (set_anim_flags & SETANIM_FLAG_OVERRIDE)
	{
		if (set_anim_parts & SETANIM_TORSO)
		{
			if (set_anim_flags & SETANIM_FLAG_RESTART || pm->ps->torsoAnim != anim)
			{
				PM_SetTorsoAnimTimer(pm->gent, &pm->ps->torsoAnimTimer, 0);
			}
		}
		if (set_anim_parts & SETANIM_LEGS)
		{
			if (set_anim_flags & SETANIM_FLAG_RESTART || pm->ps->legsAnim != anim)
			{
				PM_SetLegsAnimTimer(pm->gent, &pm->ps->legsAnimTimer, 0);
			}
		}
	}

	PM_SetAnimFinal(&pm->ps->torsoAnim, &pm->ps->legsAnim, set_anim_parts, anim, set_anim_flags,
		&pm->ps->torsoAnimTimer,
		&pm->ps->legsAnimTimer, &g_entities[pm->ps->clientNum], blend_time); //was pm->gent
}
// --- Funktion PM_NPCSaberAttackFromBlock: bg_pmove.cpp:24429-24512
static saberMoveName_t PM_NPCSaberAttackFromBlock(const int quad)
{
	saberMoveName_t auto_move = LS_NONE;

	if (pm->gent &&
		pm->gent->NPC &&
		pm->gent->client &&
		(pm->gent->client->NPC_class == CLASS_TAVION ||
			pm->gent->client->NPC_class == CLASS_ALORA))
	{
		auto_move = PM_AttackForEnemyPos(qtrue, qtrue);
	}

	if (auto_move != LS_NONE && PM_SaberInSpecial(auto_move))
	{
		//if have opportunity to do a special attack, do one
		return auto_move;
	}
	//pick another one
	saberMoveName_t newmove = LS_NONE;

	// Default quadrantâbased selection
	switch (quad)
	{
	case Q_T:
		return Q_irand(0, 1) ? LS_A_T2B : LS_A_TR2BL;

	case Q_TR:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_R2L;
		case 1: return LS_A_TR2BL;
		default: return LS_T1_TR_BR;
		}

	case Q_TL:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_L2R;
		case 1: return LS_A_TL2BR;
		default: return LS_T1_TL_BL;
		}

	case Q_BR:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_BR2TL;
		case 1: return LS_T1_BR_TR;
		default: return LS_A_R2L;
		}

	case Q_BL:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_BL2TR;
		case 1: return LS_T1_BL_TL;
		default: return LS_A_L2R;
		}

	case Q_L:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_L2R;
		case 1: return LS_T1__L_T_;
		default: return LS_A_R2L;
		}

	case Q_R:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_R2L;
		case 1: return LS_T1__R_T_;
		default: return LS_A_L2R;
		}

	case Q_B:
		return PM_SaberLungeAttackMove(qtrue);

	default:
		return LS_NONE;
	}

	return newmove;
}
// --- Funktion PM_NPCSaberAttackFromQuad: bg_pmove.cpp:24519-24785
saberMoveName_t PM_NPCSaberAttackFromQuad(const int quad)
{
	saberMoveName_t auto_move = LS_NONE;

	if (pm->gent &&
		(pm->gent->NPC &&
			pm->gent->NPC->rank != RANK_ENSIGN &&
			pm->gent->NPC->rank != RANK_CIVILIAN ||
			Jedi_StabDownWanted(pm->gent) || // going for a ground stab on purpose (item 367)
			pm->gent->client &&
			(pm->gent->client->NPC_class == CLASS_TAVION || pm->gent->client->NPC_class == CLASS_ALORA)))
	{
		auto_move = PM_AttackForEnemyPos(qtrue, qtrue);
	}

	if (auto_move != LS_NONE && PM_SaberInSpecial(auto_move))
	{
		//if have opportunity to do a special attack, do one
		return auto_move;
	}
	//pick another one
	saberMoveName_t newmove = LS_NONE;

	// Default quadrantâbased selection
	switch (quad)
	{
	case Q_T:
		return Q_irand(0, 1) ? LS_A_T2B : LS_A_TR2BL;

	case Q_TR:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_R2L;
		case 1: return LS_A_TR2BL;
		default: return LS_T1_TR_BR;
		}

	case Q_TL:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_L2R;
		case 1: return LS_A_TL2BR;
		default: return LS_T1_TL_BL;
		}

	case Q_BR:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_BR2TL;
		case 1: return LS_T1_BR_TR;
		default: return LS_A_R2L;
		}

	case Q_BL:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_BL2TR;
		case 1: return LS_T1_BL_TL;
		default: return LS_A_L2R;
		}

	case Q_L:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_L2R;
		case 1: return LS_T1__L_T_;
		default: return LS_A_R2L;
		}

	case Q_R:
		switch (Q_irand(0, 2))
		{
		case 0: return LS_A_R2L;
		case 1: return LS_T1__R_T_;
		default: return LS_A_L2R;
		}

	case Q_B:
		return PM_SaberLungeAttackMove(qtrue);

	default:
		return LS_NONE;
	}

	if ((g_SerenityJediEngineMode->integer > 1) && (g_npc_is_smart != nullptr && g_npc_is_smart->integer != 0) &&
		G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER, qtrue) &&
		!pm->ps->forcePowersActive &&
		!in_camera &&
		(pm->gent->client->NPC_class != CLASS_VADER))
	{
		// Some special bot stuff.
		if (Next_Kill_Attack_Move_Check[pm->ps->clientNum] <= level.time
			&& g_attackskill->integer >= 0)
		{
			int check_val = 0; // Times 500 for next check interval.

			if (PM_Can_Do_Kill_Lunge_back())
			{ //BACKSTAB
				if ((pm->ps->pm_flags & PMF_DUCKED) || pm->cmd.upmove < 0)
				{
					newmove = LS_A_BACK_CR;
				}
				else
				{
					int choice = rand() % 3;

					if (choice == 1)
					{
						newmove = LS_A_BACK;
					}
					else if (choice == 2)
					{
						newmove = PM_SaberBackflipAttackMove();
					}
					else if (choice == 3)
					{
						newmove = LS_A_BACKFLIP_ATK;
					}
					else
					{
						newmove = LS_A_BACKSTAB;
					}
				}
			}
			else if (PM_Can_Do_Kill_Lunge())
			{
				if (pm->ps->pm_flags & PMF_DUCKED)
				{
					newmove = PM_SaberLungeAttackMove(qtrue);

					if (d_attackinfo->integer)
					{
						gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 0\n");
					}
				}
				else
				{
					const int choice = rand() % 9;

					switch (choice)
					{
					case 0:
						newmove = pm->ps->saberAnimLevel == SS_DUAL || pm->ps->saberAnimLevel == SS_STAFF || PM_NPCRandomDFAAllowed() ? PM_NPC_Force_Leap_Attack() : LS_A_T2B; // item 369: DFAs only when the AI chose one

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 1\n");
						}
						break;
					case 1:
						newmove = PM_DoAI_Fake(pm->ps->saberMove); // bug fix 2026-11-09: was PM_DoAI_Fake(qtrue), i.e. move 1

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 2\n");
						}
						break;
					case 2:
						newmove = LS_A1_SPECIAL;

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 3\n");
						}
						break;
					case 3:
						newmove = LS_A2_SPECIAL;

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 4\n");
						}
						break;
					case 4:
						newmove = LS_A3_SPECIAL;

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 5\n");
						}
						break;
					case 5:
						newmove = LS_JUMPATTACK_STAFF_RIGHT;

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 6\n");
						}
						break;
					case 6:
						newmove = LS_JUMPATTACK_STAFF_LEFT;

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 7\n");
						}
						break;
					case 7:
						if (pm->ps->saberAnimLevel == SS_DUAL)
						{
							newmove = LS_DUAL_SPIN_PROTECT;
						}
						else if (pm->ps->saberAnimLevel == SS_STAFF)
						{
							newmove = LS_STAFF_SOULCAL;
						}
						else
						{
							newmove = PM_NPCRandomDFAAllowed() ? LS_A_JUMP_T__B_ : LS_A_T2B; // item 369
						}

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 8\n");
						}
						break;
					case 8:
						if (pm->ps->saberAnimLevel == SS_DUAL)
						{
							newmove = LS_JUMPATTACK_DUAL;
						}
						else if (pm->ps->saberAnimLevel == SS_STAFF)
						{
							newmove = LS_JUMPATTACK_STAFF_RIGHT;
						}
						else
						{
							newmove = LS_SPINATTACK;
						}

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 9\n");
						}
						break;
					default:
						newmove = PM_NPCRandomDFAAllowed() ? PM_SaberFlipOverAttackMove() : LS_A_T2B; // item 369

						if (d_attackinfo->integer)
						{
							gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check 10\n");
						}
						break;
					}
				}
				pm->ps->weaponstate = WEAPON_FIRING;
				WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
			}

			check_val = g_attackskill->integer;

			if (check_val <= 0)
			{
				check_val = 1;
			}

			Next_Kill_Attack_Move_Check[pm->ps->clientNum] = level.time + (40000 / check_val);

			if (d_attackinfo->integer)
			{
				gi.Printf(S_COLOR_MAGENTA"Next_Kill_Attack_Move_Check %d\n", Next_Kill_Attack_Move_Check[pm->ps->clientNum]);
			}
		}
	}

	return newmove;
}
// --- Funktion PM_SaberAttackForMovement: bg_panimate.cpp:5302-5904
saberMoveName_t PM_SaberAttackForMovement(const int forwardmove, const int rightmove, const int curmove)
{
	qboolean no_specials = qfalse;
	saberMoveName_t newmove = LS_NONE;

	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		no_specials = qtrue;
	}

	saberMoveName_t overrideJumpRightAttackMove = LS_INVALID;
	if (pm->ps->saber[0].jumpAtkRightMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkRightMove != LS_NONE)
		{
			//actually overriding
			overrideJumpRightAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkRightMove);
		}
		else if (pm->ps->dualSabers
			&& pm->ps->saber[1].jumpAtkRightMove > LS_NONE)
		{
			//would be cancelling it, but check the second saber, too
			overrideJumpRightAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkRightMove);
		}
		else
		{
			//nope, just cancel it
			overrideJumpRightAttackMove = LS_NONE;
		}
	}
	else if (pm->ps->dualSabers
		&& pm->ps->saber[1].jumpAtkRightMove != LS_INVALID)
	{
		//first saber not overridden, check second
		overrideJumpRightAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkRightMove);
	}

	saberMoveName_t overrideJumpLeftAttackMove = LS_INVALID;
	if (pm->ps->saber[0].jumpAtkLeftMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkLeftMove != LS_NONE)
		{
			//actually overriding
			overrideJumpLeftAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkLeftMove);
		}
		else if (pm->ps->dualSabers
			&& pm->ps->saber[1].jumpAtkLeftMove > LS_NONE)
		{
			//would be cancelling it, but check the second saber, too
			overrideJumpLeftAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkLeftMove);
		}
		else
		{
			//nope, just cancel it
			overrideJumpLeftAttackMove = LS_NONE;
		}
	}
	else if (pm->ps->dualSabers
		&& pm->ps->saber[1].jumpAtkLeftMove != LS_INVALID)
	{
		//first saber not overridden, check second
		overrideJumpLeftAttackMove = static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkLeftMove);
	}

	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;
	if (rightmove > 0)
	{
		//moving right
		if (!no_specials
			&& overrideJumpRightAttackMove != LS_NONE
			&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250)
			//on ground or just jumped
			&& pm->cmd.buttons & BUTTON_ATTACK //hitting attack
			&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //have force jump 1 at least
			&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_LR, qfalse, isPlayer) //have enough power
			&& ((!isPlayer && pm->cmd.upmove > 0) //jumping NPC
				|| (isPlayer && G_TryingCartwheel(pm->gent, &pm->cmd)))) //focus-holding player
		{
			//cartwheel right
			vec3_t right;
			const vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };
			if (pm->gent)
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_LEVITATION, SABER_ALT_ATTACK_POWER_LR);
			}
			pm->cmd.upmove = 0;
			if (overrideJumpRightAttackMove != LS_INVALID)
			{
				//overridden with another move
				return overrideJumpRightAttackMove;
			}
			if (pm->ps->saberAnimLevel == SS_STAFF)
			{
				AngleVectors(fwd_angles, nullptr, right, nullptr);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, 190, right, pm->ps->velocity);
				return LS_BUTTERFLY_RIGHT;
			}
			if (!(pm->ps->saber[0].saberFlags & SFL_NO_CARTWHEELS)
				&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_CARTWHEELS)))
			{
				//okay to do cartwheels with this saber
				{
					//in air
					AngleVectors(fwd_angles, nullptr, right, nullptr);
					pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
					VectorMA(pm->ps->velocity, 190, right, pm->ps->velocity);
					PM_SetJumped(JUMP_VELOCITY, qtrue);
					return LS_JUMPATTACK_ARIAL_RIGHT;
				}
			}
		}
		else if (pm->ps->legsAnim != BOTH_CARTWHEEL_RIGHT
			&& pm->ps->legsAnim != BOTH_ARIAL_RIGHT)
		{
			//not in a cartwheel/arial
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (forwardmove > 0)
			{
				//forward right = TL2BR slash
				return LS_A_TL2BR;
			}
			if (forwardmove < 0)
			{
				//backward right = BL2TR uppercut
				return LS_A_BL2TR;
			}
			//just right is a left slice
			return LS_A_L2R;
		}
	}
	else if (rightmove < 0)
	{
		//moving left
		if (!no_specials
			&& overrideJumpLeftAttackMove != LS_NONE
			&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250)
			//on ground or just jumped
			&& pm->cmd.buttons & BUTTON_ATTACK //hitting attack
			&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_0 //have force jump 1 at least
			&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_LR, qfalse, isPlayer) //have enough power
			&& ((!isPlayer && pm->cmd.upmove > 0) //jumping NPC
				|| (isPlayer && G_TryingCartwheel(pm->gent, &pm->cmd)))) //focus-holding player
		{
			//cartwheel left
			vec3_t right;
			const vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };
			if (pm->gent)
			{
				G_DrainPowerForSpecialMove(pm->gent, FP_LEVITATION, SABER_ALT_ATTACK_POWER_LR);
			}
			pm->cmd.upmove = 0;
			if (overrideJumpRightAttackMove != LS_INVALID)
			{
				//overridden with another move
				return overrideJumpRightAttackMove;
			}
			if (pm->ps->saberAnimLevel == SS_STAFF)
			{
				AngleVectors(fwd_angles, nullptr, right, nullptr);
				pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
				VectorMA(pm->ps->velocity, -190, right, pm->ps->velocity);
				return LS_BUTTERFLY_LEFT;
			}
			if (!(pm->ps->saber[0].saberFlags & SFL_NO_CARTWHEELS)
				&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_CARTWHEELS)))
			{
				//okay to do cartwheels with this saber
				{
					AngleVectors(fwd_angles, nullptr, right, nullptr);
					pm->ps->velocity[0] = pm->ps->velocity[1] = 0;
					VectorMA(pm->ps->velocity, -190, right, pm->ps->velocity);
					PM_SetJumped(JUMP_VELOCITY, qtrue);
					return LS_JUMPATTACK_CART_LEFT;
				}
			}
		}
		else if (pm->ps->legsAnim != BOTH_CARTWHEEL_LEFT
			&& pm->ps->legsAnim != BOTH_ARIAL_LEFT)
		{
			//not in a left cartwheel/arial
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (forwardmove > 0)
			{
				//forward left = TR2BL slash
				return LS_A_TR2BL;
			}
			if (forwardmove < 0)
			{
				//backward left = BR2TL uppercut
				return LS_A_BR2TL;
			}
			//just left is a right slice
			return LS_A_R2L;
		}
	}
	else
	{
		//not moving left or right
		if (forwardmove > 0)
		{
			//forward= T2B slash
			const saberMoveName_t stab_down_move = no_specials ? LS_NONE : PM_CheckStabDown();
			if (stab_down_move != LS_NONE)
			{
				return stab_down_move;
			}
			if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && cg.renderingThirdPerson && !cg.
				zoomMode) //player in third person, not zoomed in
			{
				//player in thirdperson, not zoomed in
				//flip-over attack logic
				if (!no_specials && PM_CheckFlipOverAttackMove(qfalse))
				{
					//flip over-forward down-attack
					return PM_SaberFlipOverAttackMove();
				}
				//lunge attack logic
				if (PM_CheckLungeAttackMove())
				{
					return PM_SaberLungeAttackMove(qtrue);
				}
				//jump forward attack logic
				if (!no_specials && PM_CheckJumpForwardAttackMove())
				{
					return PM_SaberJumpForwardAttackMove();
				}
			}

			//player NPC with enemy: autoMove logic
			if (pm->gent
				&& pm->gent->enemy
				&& pm->gent->enemy->client)
			{
				//I have an active enemy
				if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
				{
					//a player who is running at an enemy
					//if the enemy is not a jedi, don't use top-down, pick a diagonal or side attack
					if (pm->gent->enemy->s.weapon != WP_SABER
						&& pm->gent->enemy->client->NPC_class != CLASS_REMOTE //too small to do auto-aiming accurately
						&& pm->gent->enemy->client->NPC_class != CLASS_SEEKER //too small to do auto-aiming accurately
						&& pm->gent->enemy->client->NPC_class != CLASS_GONK //too short to do auto-aiming accurately
						&& pm->gent->enemy->client->NPC_class != CLASS_HOWLER //too short to do auto-aiming accurately
						&& g_saberAutoAim->integer)
					{
						const saberMoveName_t auto_move = PM_AttackForEnemyPos(
							qfalse,
							static_cast<qboolean>(pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()));
						if (auto_move != LS_INVALID)
						{
							return auto_move;
						}
					}
				}

				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) //NPC ONLY
				{
					//NPC
					if (PM_CheckFlipOverAttackMove(qtrue))
					{
						return PM_SaberFlipOverAttackMove();
					}
				}
			}

			//Regular NPCs
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer()) //NPC ONLY
			{
				//NPC or player in third person, not zoomed in
				//fwd jump attack logic
				if (PM_CheckJumpForwardAttackMove())
				{
					return PM_SaberJumpForwardAttackMove();
				}
				//lunge attack logic
				if (PM_CheckLungeAttackMove())
				{
					return PM_SaberLungeAttackMove(qtrue);
				}
			}

			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}

			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			return LS_A_T2B;
		}
		if (forwardmove < 0)
		{
			//backward= T2B slash//B2T uppercut?
			if (g_saberNewControlScheme->integer)
			{
				const saberMoveName_t pull_atk = PM_CheckPullAttack();
				if (pull_atk != LS_NONE)
				{
					return pull_atk;
				}
			}

			if (g_saberNewControlScheme->integer
				&& (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
				&& pm->cmd.buttons & BUTTON_FORCE_FOCUS) //Holding focus, trying special backwards attacks
			{
				//player lunge attack logic
				if ((pm->ps->dualSabers //or dual
					|| pm->ps->saberAnimLevel == SS_STAFF) //or staff
					&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_FB))
					//have enough force power to pull it off
				{
					//alt+back+attack using fast, dual or staff attacks
					PM_SaberLungeAttackMove(qfalse);
				}
			}
			else if (pm->ps->clientNum && !PM_ControlledByPlayer() //NPC
				|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && cg.renderingThirdPerson && !cg.
				zoomMode) //player in third person, not zooomed
			{
				//NPC or player in third person, not zoomed
				if (PM_CheckBackflipAttackMove())
				{
					return PM_SaberBackflipAttackMove(); //backflip attack
				}
				if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
				{
					//player
					if (G_TryingSpecial(&pm->cmd)) //Holding focus
					{
						//if no special worked, do nothing
						return LS_NONE;
					}
				}
				//check backstabs
				if (!(pm->ps->saber[0].saberFlags & SFL_NO_BACK_ATTACK)
					&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_BACK_ATTACK)))
				{
					//okay to do backstabs with this saber
					if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
					{
						//only when on ground
						if (pm->gent && pm->gent->enemy)
						{
							//FIXME: or just trace for a valid enemy standing behind me?  And no enemy in front?
							vec3_t enemy_dir, face_fwd;
							const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
							AngleVectors(facing_angles, face_fwd, nullptr, nullptr);
							VectorSubtract(pm->gent->enemy->currentOrigin, pm->ps->origin, enemy_dir);
							const float dot = DotProduct(enemy_dir, face_fwd);
							if (dot < 0)
							{
								//enemy is behind me
								if (dot < -0.75f
									&& DistanceSquared(pm->gent->currentOrigin, pm->gent->enemy->currentOrigin) < 16384
									//128 squared
									&& (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_STAFF || pm->
										gent->client && (pm->gent->client->NPC_class == CLASS_TAVION || pm->gent->client
											->NPC_class == CLASS_ALORA) && Q_irand(0, 1)))
								{
									//fast attacks and Tavion
									if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
									{
										//can't do it while ducked?
										if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || pm->gent->NPC
											&& pm->gent->NPC->rank >= RANK_LT_JG)
										{
											//only fencers and above can do this
											return LS_A_BACKSTAB;
										}
									}
								}
								else if (pm->ps->saberAnimLevel != SS_FAST && pm->ps->saberAnimLevel != SS_STAFF)
								{
									//medium and higher attacks
									if (pm->ps->pm_flags & PMF_DUCKED || pm->cmd.upmove < 0)
									{
										return LS_A_BACK_CR;
									}
									return LS_A_BACK;
								}
							}
							else
							{
								//enemy in front
								const float enemy_dist_sq = DistanceSquared(
									pm->gent->currentOrigin, pm->gent->enemy->currentOrigin);
								if ((pm->ps->saberAnimLevel == FORCE_LEVEL_1 ||
									pm->ps->saberAnimLevel == SS_STAFF ||
									pm->gent->client->NPC_class == CLASS_TAVION ||
									pm->gent->client->NPC_class == CLASS_ALORA ||
									pm->gent->client->NPC_class == CLASS_VADER ||
									pm->gent->client->NPC_class == CLASS_DESANN && !Q_irand(0, 3)) &&
									enemy_dist_sq > 16384 ||
									pm->gent->enemy->health <= 0) //128 squared
								{
									//my enemy is pretty far in front of me and I'm using fast attacks
									if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() ||
										pm->gent && pm->gent->client && pm->gent->NPC && pm->gent->NPC->rank >=
										RANK_LT_JG && Q_irand(0, pm->gent->NPC->rank) > RANK_ENSIGN)
									{
										//only fencers and higher can do this, higher rank does it more
										if (PM_CheckEnemyInBack(128))
										{
											return PM_PickBackStab();
										}
									}
								}
								else if ((pm->ps->saberAnimLevel >= FORCE_LEVEL_2
									|| pm->gent->client->NPC_class == CLASS_DESANN
									|| pm->gent->client->NPC_class == CLASS_VADER)
									&& enemy_dist_sq > 40000 || pm->gent->enemy->health <= 0) //200 squared
								{
									//enemy is very faw away and I'm using medium/strong attacks
									if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() ||
										pm->gent && pm->gent->client && pm->gent->NPC && pm->gent->NPC->rank >=
										RANK_LT_JG && Q_irand(0, pm->gent->NPC->rank) > RANK_ENSIGN)
									{
										//only fencers and higher can do this, higher rank does it more
										if (PM_CheckEnemyInBack(164))
										{
											return PM_PickBackStab();
										}
									}
								}
							}
						}
						else
						{
							//no current enemy
							if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->gent && pm->gent->
								client)
							{
								//only player
								if (PM_CheckEnemyInBack(128))
								{
									return PM_PickBackStab();
								}
							}
						}
					}
				}
			}

			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) //PLAYER ONLY
			{
				//player
				if (G_TryingSpecial(&pm->cmd)) //Holding focus
				{
					//if no special worked, do nothing
					return LS_NONE;
				}
			}

			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);
			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks else just swing down
			return LS_A_T2B;
		}
		//not moving in any direction
		if (PM_SaberInParry(curmove) || PM_SaberInBrokenParry(curmove))
		{
			//parries, return to the start position if a direction isn't given.
			newmove = LS_READY;
		}
		else if (PM_SaberInBounce(curmove) || PM_SaberInMassiveBounce(pm->ps->torsoAnim))
		{
			//bounces, parries, etc return to the start position if a direction isn't given.
			if (pm->ps->clientNum && !PM_ControlledByPlayer())
			{
				//use NPC random
				newmove = LS_READY;
			}
			else
			{
				//player uses chain-attack
				newmove = saberMoveData[curmove].chain_attack;
			}
			if (PM_SaberKataDone(curmove, newmove))
			{
				return saberMoveData[curmove].chain_idle;
			}
			return newmove;
		}
		else if (PM_SaberInKnockaway(curmove))
		{
			//bounces should go to their default attack if you don't specify a direction but are attacking
			if (pm->ps->clientNum && !PM_ControlledByPlayer() && Q_irand(0, 3))
			{
				//use NPC random
				newmove = PM_NPCSaberAttackFromQuad(saberMoveData[curmove].endQuad);
			}
			else
			{
				if (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_TAVION)
				{
					//player is in fast attacks, so come right back down from the same spot
					newmove = PM_AttackMoveForQuad(saberMoveData[curmove].endQuad);
				}
				else
				{
					//use a transition to wrap to another attack from a different dir
					newmove = saberMoveData[curmove].chain_attack;
				}
			}
			if (PM_SaberKataDone(curmove, newmove))
			{
				return saberMoveData[curmove].chain_idle;
			}
			return newmove;
		}
		else if (curmove == LS_A_FLIP_STAB
			|| curmove == LS_A_FLIP_SLASH
			|| curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
		{
			//Not moving at all, not too busy to attack
			//checked all special attacks, if we're in a parry, attack from that move
			const saberMoveName_t parry_attack_move = PM_CheckPlayerAttackFromParry(curmove);

			if (parry_attack_move != LS_NONE)
			{
				return parry_attack_move;
			}
			//check regular attacks
			if (pm->ps->clientNum || g_saberAutoAim->integer)
			{
				//auto-aim
				if (pm->gent && pm->gent->enemy)
				{
					//based on enemy position, pick a proper attack
					const saberMoveName_t auto_move = PM_AttackForEnemyPos(
						qtrue, static_cast<qboolean>(pm->ps->clientNum >= MAX_CLIENTS));
					if (auto_move != LS_INVALID)
					{
						return auto_move;
					}
				}
				else if (fabs(pm->ps->viewangles[0]) > 30)
				{
					//looking far up or far down uses the top to bottom attack, presuming you want a vertical attack
					return LS_A_T2B;
				}
			}
			else
			{
				//for now, just pick a random attack
				return static_cast<saberMoveName_t>(Q_irand(LS_A_TL2BR, LS_A_T2B));
			}
		}
		else if (curmove == LS_READY)
		{
			return static_cast<saberMoveName_t>(Q_irand(LS_A_TL2BR, LS_A_T2B));
		}
	}

	return newmove;
}
// --- Funktion PM_ReadyPoseForSaberAnimLevelNPC: bg_pmove.cpp:17745-19033
static int PM_ReadyPoseForSaberAnimLevelNPC(void)
{
	int anim = BOTH_STAND2;

	// enemy_far is only read together with g_NPCAnimationStyle 1, so only do the 3 traces then
	// (they ran for every saber NPC every frame even with the default style 0)
	const qboolean enemyInFront = (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1) ? PM_EnemyInFrontCloseRange() : qfalse;
	const qboolean enemy_far = (enemyInFront == qfalse) ? qtrue : qfalse; // 3.0 meters = 300 units

	animFlags_t flags = PM_Animationstyletable(pm);

	// Explicit qboolean: is NPC currently in block stance?
	const qboolean activate_npc_block_stance = ((pm->ps->ManualBlockingFlags & (1 << MBF_NPCBLOCKSTANCE)) != 0) ? qtrue : qfalse;

	// Riding a vehicle â no ready pose
	if (PM_RidingVehicle())
	{
		return -1;
	}

	// Ducking overrides everything
	if ((pm->ps->pm_flags & PMF_DUCKED) != 0)
	{
		return PM_ReadyPoseForSaberAnimLevelDucked();
	}

	if (pm->ps->saberAnimLevel == SS_BLASTER) // SS_BLASTER: NPCs use the BOTH_STAND2 stance (as SJE)
	{
		return BOTH_STAND2;
	}

	// SJE Mode 2 overrides JKA stance logic
	if (g_SerenityJediEngineMode->integer == 2)
	{
		// Cosmetic mode OFF â use special blocking stances
		if (g_RealisticBlockingMode->integer != 0)
		{
			// In cinematic camera â always use normal stance
			if (in_camera == qtrue)
			{
				switch (pm->ps->saberAnimLevel)
				{
				case SS_DUAL:
					return BOTH_SABERDUAL_STANCE;
				case SS_STAFF:
					return BOTH_SABERSTAFF_STANCE;
				case SS_FAST:
					return BOTH_SABERFAST_STANCE;
				case SS_TAVION:
					return BOTH_SABERTAVION_STANCE;
				case SS_STRONG:
					return BOTH_SABERSLOW_STANCE;
				case SS_DESANN:
					return BOTH_SABERDESANN_STANCE;
				case SS_MEDIUM:
					return BOTH_STAND2;
				case SS_NONE:
				default:
					return BOTH_STAND2;
				}
			}

			// Not in camera â use blocking or crouch stance
			switch (pm->ps->saberAnimLevel)
			{
			case SS_DUAL:
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isAnakin == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL_ANI : BOTH_SABERDUALCROUCH;
					}
					else if (flags.isGalenMarek == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL_GALEN : BOTH_SABERDUALCROUCH_GALEN;
					}
					else if (flags.isKotor == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_KOTOR;
					}
					else if (flags.isDarkForces2 == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_DF2;
					}
					else if (flags.isJango == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL_JANGO : BOTH_SABERDUALCROUCH;
					}
					else if (flags.isCalKestis == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL_CAL : BOTH_SABERDUALCROUCH;
					}
					else if (flags.isGrievous == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL_GRIEV : BOTH_SABERDUALCROUCH;
					}
					else if (flags.isBenKenobi == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL_BEN : BOTH_SABERDUALCROUCH;
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isGalenMarek == qtrue)
							{
								anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_GALEN;
							}
							else if (flags.isKotor == qtrue)
							{
								anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_KOTOR;
							}
							else if (flags.isDarkForces2 == qtrue)
							{
								anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_DF2;
							}
							else
							{
								anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH;
							}
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH;
						}
					}
				}
				else
				{
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isGalenMarek == qtrue)
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_GALEN;
						}
						else if (flags.isKotor == qtrue)
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_KOTOR;
						}
						else if (flags.isDarkForces2 == qtrue)
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH_DF2;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH;
						}
					}
					else
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DUAL : BOTH_SABERDUALCROUCH;
					}
				}
				break;

			case SS_STAFF:
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isBenKenobi == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF_BEN : BOTH_SABERSTAFFCROUCH;
					}
					else if (flags.isMaul == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF_MAUL : BOTH_SABERSTAFFCROUCH;
					}
					else if (flags.isCalKestis == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF_CAL : BOTH_SABERSTAFFCROUCH;
					}
					else if (flags.isGrievous == qtrue)
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF_GRIEV : BOTH_SABERSTAFFCROUCH;
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH_BDROID;
							}
							else if (flags.isKotor == qtrue)
							{
								anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH_KOTOR;
							}
							else
							{
								anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH;
							}
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH;
						}
					}
				}
				else
				{
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isBattleDroid == qtrue)
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH_BDROID;
						}
						else if (flags.isKotor == qtrue)
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH_KOTOR;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH;
						}
					}
					else
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_STAFF : BOTH_SABERSTAFFCROUCH;
					}
				}
				break;

			case SS_FAST:
			case SS_TAVION:
			case SS_STRONG:
			case SS_DESANN:
			case SS_MEDIUM:
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isAnakin == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_STAND_BLOCKING_ON_ANI;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_SABERFAST_STANCE_JKA_ANI : BOTH_SABERSINGLECROUCH_ANI;
						}
					}
					else if (flags.isBenKenobi == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_BEN;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_BEN : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isYoda == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERTAVION_STANCE_JKA_YODA;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_YODA : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isVader == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_VADER;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_VADER : BOTH_SABERSINGLECROUCH_VADER;
						}
					}
					else if (flags.isPalpatine == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_PAL;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isMaul == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_MAUL;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isLukeSkywalker == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_LUKE;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isMaceWindu == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_MACE;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isObiWan == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_OBI;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH_OBI;
						}
					}
					else if (flags.isKotor == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_KOTOR;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isDarkForces2 == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_DF2;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH_DF2;
						}
					}
					else if (flags.isObiWanEP3 == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_OBI3;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH_OBI3;
						}
					}
					else if (flags.isKyloRen == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_REN;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH_REN;
						}
					}
					else if (flags.isGalenMarek == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_GALEN : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isRey == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_REY;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_REY : BOTH_SABERSINGLECROUCH_REY;
						}
					}
					else if (flags.isJango == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_JANGO : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isCalKestis == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_CAL;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_CAL : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isGrievous == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_GRIEV;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_GRIEV : BOTH_SABERSINGLECROUCH;
						}
					}
					else if (flags.isCountDooku == qtrue)
					{
						if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
						{
							return BOTH_SABERFAST_STANCE_JKA_DOOKU;
						}
						else
						{
							anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON_DOOKU : BOTH_SABERSINGLECROUCH;
						}
					}
					else
					{
						anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH;
					}
				}
				else
				{
					anim = (activate_npc_block_stance == qtrue) ? BOTH_STAND_BLOCKING_ON : BOTH_SABERSINGLECROUCH;
				}
				break;

			case SS_NONE:
			default:
				anim = BOTH_STAND2;
				break;
			}

			return anim;
		}

		// Cosmetic mode ON â always use normal stance
		switch (pm->ps->saberAnimLevel)
		{
		case SS_DUAL:
			return BOTH_SABERDUAL_STANCE;
		case SS_STAFF:
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBenKenobi == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSTAFF_STANCE_BEN;
					}
					else
					{
						return BOTH_SABERSTAFF_STANCE;
					}
				}
				else
				{
					return BOTH_SABERSTAFF_STANCE;
				}
			}
			else
			{
				return BOTH_SABERSTAFF_STANCE;
			}
		}
		case SS_FAST:
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBenKenobi == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_BEN;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isYoda == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_YODA;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isVader == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_VADER;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isPalpatine == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_PAL;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isCountDooku == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_DOOKU;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isMaul == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_MAUL;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isLukeSkywalker == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_LUKE;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isMaceWindu == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_MACE;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isObiWan == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_OBI;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isKotor == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_KOTOR;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isDarkForces2 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_DF2;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isObiWanEP3 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_OBI3;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isKyloRen == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_REN;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isRey == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_REY;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isCalKestis == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_CAL;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else if (flags.isGrievous == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_GRIEV;
					}
					else
					{
						return BOTH_SABERFAST_STANCE;
					}
				}
				else
				{
					return BOTH_SABERFAST_STANCE;
				}
			}
			else
			{
				return BOTH_SABERFAST_STANCE;
			}
		}
		case SS_TAVION:
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBenKenobi == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_BEN;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else if (flags.isYoda == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_YODA;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else if (flags.isVader == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_VADER;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else if (flags.isMaul == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_MAUL;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else if (flags.isMaceWindu == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_MACE;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else if (flags.isDarkForces2 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_DF2;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else if (flags.isObiWanEP3 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_OBI3;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else if (flags.isKyloRen == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_REN;
					}
					else
					{
						return BOTH_SABERTAVION_STANCE;
					}
				}
				else
				{
					return BOTH_SABERTAVION_STANCE;
				}
			}
			else
			{
				return BOTH_SABERTAVION_STANCE;
			}
		}
		case SS_STRONG:
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBenKenobi == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_BEN;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isYoda == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_YODA;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isVader == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_VADER;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isGalenMarek == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_GALEN;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isLukeSkywalker == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_LUKE;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isQuiGonJinn == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_GON;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isObiWan == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_OBI;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isKotor == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_KOTOR;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isDarkForces2 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_DF2;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isObiWanEP3 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_OBI3;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isKyloRen == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_REN;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isRey == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_REY;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isPalpatine == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_PAL;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else if (flags.isMaul == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERSLOW_STANCE_JKA_MAUL;
					}
					else
					{
						return BOTH_SABERSLOW_STANCE;
					}
				}
				else
				{
					return BOTH_SABERSLOW_STANCE;
				}
			}
			else
			{
				return BOTH_SABERSLOW_STANCE;
			}
		}
		case SS_DESANN:
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBenKenobi == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_BEN;
					}
					else
					{
						return BOTH_SABERDESANN_STANCE;
					}
				}
				else if (flags.isYoda == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_YODA;
					}
					else
					{
						return BOTH_SABERDESANN_STANCE;
					}
				}
				else
				{
					return BOTH_SABERDESANN_STANCE;
				}
			}
			else
			{
				return BOTH_SABERDESANN_STANCE;
			}
		}
		case SS_MEDIUM:
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isAnakin == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_STAND_BLOCKING_ON_ANI;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isBenKenobi == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_BEN;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isYoda == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERTAVION_STANCE_JKA_YODA;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isVader == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_VADER;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isPalpatine == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_PAL;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isCountDooku == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_DOOKU;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isMaul == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_MAUL;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isLukeSkywalker == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_LUKE;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isMaceWindu == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_MACE;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isObiWan == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_OBI;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isKotor == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_KOTOR;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isDarkForces2 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_DF2;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isObiWanEP3 == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_OBI3;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isKyloRen == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_REN;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isRey == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_REY;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isCalKestis == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_CAL;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else if (flags.isGrievous == qtrue)
				{
					if ((enemy_far == qtrue) && (g_NPCAnimationStyle && g_NPCAnimationStyle->integer == 1))
					{
						return BOTH_SABERFAST_STANCE_JKA_GRIEV;
					}
					else
					{
						return BOTH_STAND2;
					}
				}
				else
				{
					return BOTH_STAND2;
				}
			}
			else
			{
				return BOTH_STAND2;
			}
		}
		case SS_NONE:
		default:        return BOTH_STAND2;
		}
	}

	// JKA fallback stance logic (nonâSJE2)
	switch (pm->ps->saberAnimLevel)
	{
	case SS_DUAL:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isGalenMarek == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_GALEN;
			}
			else if (flags.isMovieDuels == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_MD;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_KOTOR;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_DF2;
			}
			else if (flags.isCalKestis == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_CAL;
			}
			else if (flags.isGrievous == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_GRIEV;
			}
			else if (flags.isPalpatine == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_PAL;
			}
			else if (flags.isMaul == qtrue)
			{
				anim = BOTH_SABERDUAL_STANCE_JKA_MAUL;
			}
			else
			{
				anim = BOTH_SABERDUAL_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERDUAL_STANCE_JKA;
		}
		break;
	case SS_STAFF:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isGalenMarek == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_GALEN;
			}
			else if (flags.isMovieDuels == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_MD;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_KOTOR;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_DF2;
			}
			else if (flags.isBattleDroid == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_BDROID;
			}
			else if (flags.isCalKestis == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_CAL;
			}
			else if (flags.isMaul == qtrue)
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA_MAUL;
			}
			else
			{
				anim = BOTH_SABERSTAFF_STANCE_JKA;
			}
		}
		else
		{
			anim = BOTH_SABERSTAFF_STANCE_JKA;
		}
		break;
	case SS_FAST:   anim = BOTH_SABERFAST_STANCE_JKA; break;
	case SS_TAVION: anim = BOTH_SABERTAVION_STANCE_JKA; break;
	case SS_STRONG: anim = BOTH_SABERSLOW_STANCE_JKA; break;
	case SS_DESANN: anim = BOTH_SABERDESANN_STANCE_JKA; break;
	case SS_MEDIUM: anim = BOTH_STAND2; break;
	case SS_NONE:
	default:        anim = BOTH_STAND2; break;
	}

	return anim;
}
// --- Funktion PM_ReadyPoseForSaberAnimLevelAMD: bg_pmove.cpp:19468-19514
int PM_ReadyPoseForSaberAnimLevelAMD(void)
{
	int anim = BOTH_STAND2; // default fallback

	// Riding a vehicle â no ready pose
	if (PM_RidingVehicle())
	{
		return -1;
	}

	// Ducking overrides everything
	if ((pm->ps->pm_flags & PMF_DUCKED) != 0)
	{
		return PM_ReadyPoseForSaberAnimLevelDucked();
	}

	// AMD stance selection based purely on saberAnimLevel
	switch (pm->ps->saberAnimLevel)
	{
	case SS_DUAL:
		anim = BOTH_SABERDUAL_STANCE;
		break;
	case SS_STAFF:
		anim = BOTH_SABERSTAFF_STANCE;
		break;
	case SS_TAVION:
		anim = BOTH_SABERTAVION_STANCE;
		break;
	case SS_FAST:
		anim = BOTH_SABERFAST_STANCE;
		break;
	case SS_STRONG:
		anim = BOTH_SABERSLOW_STANCE;
		break;
	case SS_DESANN:
		anim = BOTH_SABERDESANN_STANCE;
		break;
	case SS_NONE:
	case SS_MEDIUM:
	case SS_BLASTER: // SS_BLASTER (2026-10-14)
	default:
		anim = BOTH_STAND2;
		break;
	}

	return anim;
}
// --- Funktion PM_ReadyPoseForSaberAnimLevelDucked: bg_pmove.cpp:17541-17660
static int PM_ReadyPoseForSaberAnimLevelDucked(void)
{
	int anim = BOTH_SABERSINGLECROUCH; // safe default

	animFlags_t flags = PM_Animationstyletable(pm);

	// Riding a vehicle â no ready pose
	if (PM_RidingVehicle())
	{
		return -1;
	}

	// Select crouched stance based on saber style
	switch (pm->ps->saberAnimLevel)
	{
	case SS_DUAL:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isGalenMarek == qtrue)
			{
				anim = BOTH_SABERDUALCROUCH_GALEN;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERDUALCROUCH_KOTOR;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERDUALCROUCH_DF2;
			}
			else
			{
				anim = BOTH_SABERDUALCROUCH;
			}
		}
		else
		{
			anim = BOTH_SABERDUALCROUCH;
		}
		break;

	case SS_STAFF:
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isBattleDroid == qtrue)
			{
				anim = BOTH_SABERSTAFFCROUCH_BDROID;
			}
			else if (flags.isKotor == qtrue)
			{
				anim = BOTH_SABERSTAFFCROUCH_KOTOR;
			}
			else
			{
				anim = BOTH_SABERSTAFFCROUCH;
			}
		}
		else
		{
			anim = BOTH_SABERSTAFFCROUCH;
		}
		break;

	case SS_FAST:
	case SS_TAVION:
	case SS_STRONG:
	case SS_MEDIUM:
	case SS_DESANN:
	case SS_BLASTER: // SS_BLASTER
		// All singleâsaber styles share the same crouch stance
		if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
		{
			if (flags.isAnakin == qtrue)
			{
				anim = BOTH_SABERSINGLECROUCH_ANI;
			}
			else if (flags.isVader == qtrue)
			{
				anim = BOTH_SABERSINGLECROUCH_VADER;
			}
			else if (flags.isObiWan == qtrue)
			{
				anim = BOTH_SABERSINGLECROUCH_OBI;
			}
			else if (flags.isDarkForces2 == qtrue)
			{
				anim = BOTH_SABERSINGLECROUCH_DF2;
			}
			else if (flags.isObiWanEP3 == qtrue)
			{
				anim = BOTH_SABERSINGLECROUCH_OBI3;
			}
			else if (flags.isKyloRen == qtrue)
			{
				anim = BOTH_SABERSINGLECROUCH_REN;
			}
			else if (flags.isRey == qtrue)
			{
				anim = BOTH_SABERSINGLECROUCH_REY;
			}
			else
			{
				anim = BOTH_SABERSINGLECROUCH;
			}
		}
		else
		{
			anim = BOTH_SABERSINGLECROUCH;
		}
		break;

	case SS_NONE:
	default:
		// Default crouch stance for no saber style
		anim = BOTH_SABERSINGLECROUCH;
		break;
	}

	return anim;
}
// --- Funktion WP_SaberStyleValidForSaber: wp_saberLoad.cpp:562-628
qboolean WP_SaberStyleValidForSaber(const gentity_t* ent, const int saberAnimLevel)
{
	if (ent && ent->client)
	{
		if (ent->client->ps.saber[0].Active()
			&& ent->client->ps.saber[0].stylesForbidden)
		{
			if (ent->client->ps.saber[0].stylesForbidden & 1 << saberAnimLevel)
			{
				//not a valid style for first saber!
				return qfalse;
			}
		}
		if (ent->client->ps.dualSabers)
		{
			//check second saber, too
			if (ent->client->ps.saber[1].Active())
			{
				if (ent->client->ps.saber[1].stylesForbidden)
				{
					if (ent->client->ps.saber[1].stylesForbidden & 1 << saberAnimLevel)
					{
						//not a valid style for second saber!
						return qfalse;
					}
				}

				//now: if using dual sabers, only dual and tavion (if given with this saber) are allowed
				if (saberAnimLevel != SS_DUAL)
				{
					//dual is okay
					if (saberAnimLevel != SS_TAVION)
					{
						//tavion might be okay, all others are not
						return qfalse;
					}
					//see if "tavion" style is okay
					if (ent->client->ps.saber[0].Active()
						&& ent->client->ps.saber[0].stylesLearned & 1 << SS_TAVION)
					{
						//okay to use tavion style, first saber gave it to us
					}
					else if (ent->client->ps.saber[1].stylesLearned & 1 << SS_TAVION)
					{
						//okay to use tavion style, second saber gave it to us
					}
					else
					{
						//tavion style is not allowed because neither of the sabers we're using gave it to us (I know, doesn't quite make sense, but...)
						return qfalse;
					}
				}
			}
			else if (saberAnimLevel == SS_DUAL)
			{
				//can't use dual style if not using dualSabers
				return qfalse;
			}
		}
		else if (saberAnimLevel == SS_DUAL)
		{
			//can't use dual style if not using dualSabers
			return qfalse;
		}
	}
	return qtrue;
}
// --- Funktion WP_UseFirstValidSaberStyle: wp_saberLoad.cpp:494-560
qboolean WP_UseFirstValidSaberStyle(const gentity_t* ent, int* saberAnimLevel)
{
	if (ent && ent->client)
	{
		qboolean style_invalid = qfalse;
		int valid_styles = 0, style_num = 0;

		//initially, all styles are valid
		for (style_num = SS_NONE + 1; style_num < SS_NUM_SABER_STYLES; style_num++)
		{
			valid_styles |= 1 << style_num;
		}

		if (ent->client->ps.saber[0].Active()
			&& ent->client->ps.saber[0].stylesForbidden)
		{
			if (ent->client->ps.saber[0].stylesForbidden & 1 << *saberAnimLevel)
			{
				//not a valid style for first saber!
				style_invalid = qtrue;
				valid_styles &= ~ent->client->ps.saber[0].stylesForbidden;
			}
		}
		if (ent->client->ps.dualSabers)
		{
			//check second saber, too
			if (ent->client->ps.saber[1].Active()
				&& ent->client->ps.saber[1].stylesForbidden)
			{
				if (ent->client->ps.saber[1].stylesForbidden & 1 << *saberAnimLevel)
				{
					//not a valid style for second saber!
					style_invalid = qtrue;
					//only the ones both sabers allow is valid
					valid_styles &= ~ent->client->ps.saber[1].stylesForbidden;
				}
			}
			else
			{
				//can't use dual style if not using 2 sabers
				valid_styles &= ~(1 << SS_DUAL);
			}
		}
		else
		{
			//can't use dual style if not using 2 sabers
			valid_styles &= ~(1 << SS_DUAL);
			if (*saberAnimLevel == SS_DUAL) // saber style switch
			{
				style_invalid = qtrue;
			}
		}
		if (style_invalid && valid_styles)
		{
			//using an invalid style and have at least one valid style to use, so switch to it
			for (style_num = SS_NONE + 1; style_num < SS_NUM_SABER_STYLES; style_num++)
			{
				if (valid_styles & 1 << style_num)
				{
					*saberAnimLevel = style_num;
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}
// --- Funktion PM_ReturnforQuad: bg_pmove.cpp:28393-28416
int PM_ReturnforQuad(const int quad)
{
	switch (quad)
	{
	case Q_BR:
		return LS_R_TL2BR;
	case Q_R:
		return LS_R_L2R;
	case Q_TR:
		return LS_R_BL2TR;
	case Q_T:
		return LS_R_BL2TR;
	case Q_TL:
		return LS_R_BR2TL;
	case Q_L:
		return LS_R_R2L;
	case Q_BL:
		return LS_R_TR2BL;
	case Q_B:
		return LS_R_T2B;
	default:
		return LS_READY;
	}
}
// --- Funktion PM_SaberAttackChainAngle: bg_panimate.cpp:2969-2976
static int PM_SaberAttackChainAngle(const int move1, const int move2)
{
	if (move1 == -1 || move2 == -1)
	{
		return -1;
	}
	return saberMoveTransitionAngle[saberMoveData[move1].endQuad][saberMoveData[move2].startQuad];
}
// --- Funktion PM_SaberInAttackPure: bg_panimate.cpp:2205-2212
qboolean PM_SaberInAttackPure(const int move)
{
	if (move >= LS_A_TL2BR && move <= LS_A_T2B)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_InCartwheel: bg_panimate.cpp:14122-14135
qboolean PM_InCartwheel(const int anim)
{
	switch (anim)
	{
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InRoll: bg_pmove.cpp:9768-9783
qboolean PM_InRoll(const playerState_t* ps)
{
	// Check the argument, not the global pm: this is also called outside Pmove (e.g. G_CheckClampUcmd),
	// where pm still points at a finished Pmove's stack frame.
	if (!ps)
	{
		return qfalse;
	}

	if (ps->legsAnimTimer && PM_InRollIgnoreTimer(ps))
	{
		return qtrue;
	}

	return qfalse;
}
// --- Funktion PM_DodgeAnim: bg_pmove.cpp:10114-10137
qboolean PM_DodgeAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_FL: //# lean-dodge forward left
	case BOTH_DODGE_FR: //# lean-dodge forward right
	case BOTH_DODGE_BL: //# lean-dodge backwards left
	case BOTH_DODGE_BR: //# lean-dodge backwards right
	case BOTH_DODGE_L: //# lean-dodge left
	case BOTH_DODGE_R: //# lean-dodge right
	case BOTH_CROUCHDODGE:
	case BOTH_DODGE_B:
	case BOTH_HOP_L:
	case BOTH_HOP_R:
	case BOTH_DASH_L:
	case BOTH_DASH_L_GALEN:
	case BOTH_DASH_R:
	case BOTH_DASH_R_GALEN:
		return qtrue;
	default:
		return PM_DodgeHoldAnim(anim);
	}
	//return qfalse;
}
// --- Funktion PM_SuperBreakLoseAnim: bg_panimate.cpp:14905-14931
qboolean PM_SuperBreakLoseAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_S_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_S_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_S_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_S_S_S_SB_1_L: //super break I lost
	case BOTH_LK_S_S_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_DL_S_S_SB_1_L: //super break I lost
	case BOTH_LK_DL_S_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_DL_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_DL_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_ST_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_ST_T_SB_1_L: //super break I lost
	case BOTH_LK_ST_S_S_SB_1_L: //super break I lost
	case BOTH_LK_ST_S_T_SB_1_L: //super break I lost
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SuperBreakWinAnim: bg_panimate.cpp:14933-14959
qboolean PM_SuperBreakWinAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LK_S_DL_S_SB_1_W: //super break I won
	case BOTH_LK_S_DL_T_SB_1_W: //super break I won
	case BOTH_LK_S_ST_S_SB_1_W: //super break I won
	case BOTH_LK_S_ST_T_SB_1_W: //super break I won
	case BOTH_LK_S_S_S_SB_1_W: //super break I won
	case BOTH_LK_S_S_T_SB_1_W: //super break I won
	case BOTH_LK_DL_DL_S_SB_1_W: //super break I won
	case BOTH_LK_DL_DL_T_SB_1_W: //super break I won
	case BOTH_LK_DL_ST_S_SB_1_W: //super break I won
	case BOTH_LK_DL_ST_T_SB_1_W: //super break I won
	case BOTH_LK_DL_S_S_SB_1_W: //super break I won
	case BOTH_LK_DL_S_T_SB_1_W: //super break I won
	case BOTH_LK_ST_DL_S_SB_1_W: //super break I won
	case BOTH_LK_ST_DL_T_SB_1_W: //super break I won
	case BOTH_LK_ST_ST_S_SB_1_W: //super break I won
	case BOTH_LK_ST_ST_T_SB_1_W: //super break I won
	case BOTH_LK_ST_S_S_SB_1_W: //super break I won
	case BOTH_LK_ST_S_T_SB_1_W: //super break I won
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_PainAnim: bg_pmove.cpp:10027-10054
qboolean PM_PainAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_PAIN1: //# First take pain anim
	case BOTH_PAIN2: //# Second take pain anim
	case BOTH_PAIN3: //# Third take pain anim
	case BOTH_PAIN4: //# Fourth take pain anim
	case BOTH_PAIN5: //# Fifth take pain anim - from behind
	case BOTH_PAIN6: //# Sixth take pain anim - from behind
	case BOTH_PAIN7: //# Seventh take pain anim - from behind
	case BOTH_PAIN8: //# Eigth take pain anim - from behind
	case BOTH_PAIN9: //#
	case BOTH_PAIN10: //#
	case BOTH_PAIN11: //#
	case BOTH_PAIN12: //#
	case BOTH_PAIN13: //#
	case BOTH_PAIN14: //#
	case BOTH_PAIN15: //#
	case BOTH_PAIN16: //#
	case BOTH_PAIN17: //#
	case BOTH_PAIN18: //#
	case BOTH_PAIN19: //#
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_LockedAnim: bg_panimate.cpp:14863-14891
qboolean PM_LockedAnim(const int anim)
{
	//anims that can *NEVER* be overridden, regardless
	switch (anim)
	{
	case BOTH_KYLE_PA_1:
	case BOTH_KYLE_PA_2:
	case BOTH_KYLE_PA_3:
	case BOTH_PLAYER_PA_1:
	case BOTH_PLAYER_PA_2:
	case BOTH_PLAYER_PA_3:
	case BOTH_PLAYER_PA_3_FLY:
	case BOTH_TAVION_SCEPTERGROUND:
	case BOTH_SMASHDOWN_DUAL:
	case BOTH_TAVION_SWORDPOWER:
	case BOTH_SCEPTER_START:
	case BOTH_SCEPTER_HOLD:
	case BOTH_SCEPTER_STOP:
		//grabbed by wampa
	case BOTH_GRABBED: //#
	case BOTH_RELEASED: //#	when Wampa drops player, transitions into fall on back
	case BOTH_HANG_IDLE: //#
	case BOTH_HANG_ATTACK: //#
	case BOTH_HANG_PAIN: //#
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InKnockDown: bg_pmove.cpp:8540-8576
qboolean PM_InKnockDown(const playerState_t* ps)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return qfalse;
	}

	switch (ps->legsAnim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
		//special anims:
	case BOTH_RELEASED:
		return qtrue;
	case BOTH_LK_DL_ST_T_SB_1_L:
		if (ps->legsAnimTimer < 550)
		{
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsAnimTimer < 300)
		{
			return qtrue;
		}
		break;
	default:
		return PM_InGetUp(ps);
	}
	return qfalse;
}
// --- Funktion PM_JumpingAnim: bg_pmove.cpp:10293-10336
qboolean PM_JumpingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_JUMP1:
	case BOTH_JUMP1_ANI: //# Jump - wind-up and leave ground
	case BOTH_JUMP1_YODA:
	case BOTH_JUMP1_VADER:
	case BOTH_JUMP1_GALEN:
	case BOTH_JUMP1_MAUL:
	case BOTH_INAIR1: //# In air loop (from jump)
	case BOTH_INAIR1_ANI: //# In air loop (from jump)
	case BOTH_INAIR1_YODA: //# In air loop (from jump)
	case BOTH_INAIR1_VADER:
	case BOTH_INAIR1_GALEN:
	case BOTH_INAIR1_MAUL:
	case BOTH_LAND1: //# Landing (from in air loop)
	case BOTH_LAND1_ANI: //# Landing (from in air loop)
	case BOTH_LAND1_YODA: //# Landing (from in air loop)
	case BOTH_LAND1_VADER:
	case BOTH_LAND1_GALEN:
	case BOTH_LAND1_MAUL:
	case BOTH_LAND2: //# Landing Hard (from a great height)
	case BOTH_JUMPBACK1: //# Jump backwards - wind-up and leave ground
	case BOTH_INAIRBACK1: //# In air loop (from jump back)
	case BOTH_LANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_JUMPLEFT1: //# Jump left - wind-up and leave ground
	case BOTH_INAIRLEFT1: //# In air loop (from jump left)
	case BOTH_INAIRLEFT1_GALEN:
	case BOTH_LANDLEFT1: //# Landing left(from in air loop)
	case BOTH_JUMPRIGHT1: //# Jump right - wind-up and leave ground
	case BOTH_INAIRRIGHT1: //# In air loop (from jump right)
	case BOTH_INAIRRIGHT1_GALEN:
	case BOTH_LANDRIGHT1: //# Landing right(from in air loop)
		return qtrue;
	default:
		if (PM_InAirKickingAnim(anim))
		{
			return qtrue;
		}
		return PM_ForceJumpingAnim(anim);
	}
	//return qfalse;
}
// --- Funktion PM_KickingAnim: bg_panimate.cpp:14603-14646
qboolean PM_KickingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_A7_KICK_F:
	case BOTH_KICK_F_MD:
	case BOTH_KICK_F_MD_GALEN:
	case BOTH_A7_KICK_B:
	case BOTH_SWEEP_KICK:
	case BOTH_SWEEP_KICK_GALEN:
	case BOTH_A7_KICK_R:
	case BOTH_A7_KICK_L:
	case BOTH_A7_KICK_S:
	case BOTH_A7_KICK_BF:
	case BOTH_A7_KICK_RL:
		//NOT a kick, but acts like one:
	case BOTH_A7_HILT:
	case BOTH_SLAP_L:
	case BOTH_SLAP_R:
	case BOTH_A7_SLAP_R:
	case BOTH_A7_SLAP_R_GALEN:
	case BOTH_A7_SLAP_L:
	case BOTH_A7_SLAP_L_GALEN:
		//NOT kicks, but do kick traces anyway
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case MELEE_STANCE_HOLD_LT:
	case MELEE_STANCE_HOLD_RT:
	case MELEE_STANCE_HOLD_BL:
	case MELEE_STANCE_HOLD_BR:
	case MELEE_STANCE_HOLD_B:
	case MELEE_STANCE_HOLD_T:
	case BOTH_TUSKENLUNGE1:
	case BOTH_TUSKENATTACK1:
	case BOTH_TUSKENATTACK2:
	case BOTH_TUSKENATTACK3:
		return qtrue;
	default:
		return PM_InAirKickingAnim(anim);
	}
	//return qfalse;
}
// --- Funktion PM_FlippingAnim: bg_pmove.cpp:10364-10421
qboolean PM_FlippingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_F: //# Flip forward
	case BOTH_FLIP_B: //# Flip backwards
	case BOTH_FLIP_L: //# Flip left
	case BOTH_FLIP_R: //# Flip right
	case BOTH_FLIP_B_ANI: //# Flip backwards (animation)
	case BOTH_FLIP_B_GALEN:
	case BOTH_FLIP_F_ANI: //# Flip forward (animation)
	case BOTH_FLIP_F_GALEN:
	case BOTH_FLIP_L_ANI: //# Flip left (animation)
	case BOTH_FLIP_L_GALEN:
	case BOTH_FLIP_R_ANI: //# Flip right (animation)
	case BOTH_FLIP_R_GALEN:
	case BOTH_ALORA_FLIP_1:
	case BOTH_ALORA_FLIP_2:
	case BOTH_ALORA_FLIP_3:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_ALORA_FLIP_B:
		//Not really flips, but...
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
		//
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:
	case BOTH_JUMPFLIPSLASHDOWN1:
	case BOTH_JUMPFLIPSTABDOWN:
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK6_GRIEV:
	case BOTH_JUMPATTACK7:
		//JKA
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_A7_SOULCAL:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InSpecialJump: bg_pmove.cpp:1213-1276
qboolean PM_InSpecialJump(const int anim)
{
	switch (anim)
	{
	case BOTH_WALL_RUN_RIGHT:
	case BOTH_WALL_RUN_RIGHT_STOP:
	case BOTH_WALL_RUN_RIGHT_FLIP:
	case BOTH_WALL_RUN_LEFT:
	case BOTH_WALL_RUN_LEFT_STOP:
	case BOTH_WALL_RUN_LEFT_FLIP:
	case BOTH_WALL_FLIP_RIGHT:
	case BOTH_WALL_FLIP_LEFT:
	case BOTH_WALL_FLIP_BACK1:
	case BOTH_BUTTERFLY_LEFT:
	case BOTH_BUTTERFLY_RIGHT:
	case BOTH_BUTTERFLY_FL1:
	case BOTH_BUTTERFLY_FR1:
	case BOTH_FJSS_TR_BL:
	case BOTH_FJSS_TL_BR:
	case BOTH_FORCELEAP2_T__B_:
	case BOTH_FORCELEAP2_T__B__PAL:
	case BOTH_JUMPFLIPSLASHDOWN1: //#
	case BOTH_JUMPFLIPSTABDOWN: //#
	case BOTH_JUMPATTACK6:
	case BOTH_JUMPATTACK6_GRIEV:
	case BOTH_JUMPATTACK7:
	case BOTH_ARIAL_LEFT:
	case BOTH_ARIAL_RIGHT:
	case BOTH_ARIAL_F1:
	case BOTH_CARTWHEEL_LEFT:
	case BOTH_CARTWHEEL_RIGHT:

	case BOTH_FORCELONGLEAP_START:
	case BOTH_FORCELONGLEAP_ATTACK:
	case BOTH_FORCEJUMPDASH_START:
	case BOTH_FORCEJUMPDASH_ATTACK:
	case BOTH_FORCEWALLRUNFLIP_START:
	case BOTH_FORCEWALLRUNFLIP_END:
	case BOTH_FORCEWALLRUNFLIP_ALT:
	case BOTH_FLIP_ATTACK7:
	case BOTH_FLIP_HOLD7:
	case BOTH_FLIP_LAND:
	case BOTH_A7_SOULCAL:
		return qtrue;
	default:;
	}
	if (PM_InReboundJump(anim))
	{
		return qtrue;
	}
	if (PM_InReboundHold(anim))
	{
		return qtrue;
	}
	if (PM_InReboundRelease(anim))
	{
		return qtrue;
	}
	if (PM_InBackFlip(anim))
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_InKnockDownOnGround: bg_pmove.cpp:8953-9022
qboolean PM_InKnockDownOnGround(playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_KNOCKDOWN1:
	case BOTH_KNOCKDOWN2:
	case BOTH_KNOCKDOWN3:
	case BOTH_KNOCKDOWN4:
	case BOTH_KNOCKDOWN5:
	case BOTH_SLAPDOWNRIGHT:
	case BOTH_SLAPDOWNLEFT:
	case BOTH_RELEASED:
		//if ( PM_AnimLength( g_entities[ps->clientNum].client->clientInfo.animFileIndex, (animNumber_t)ps->legsAnim ) - ps->legsAnimTimer > 300 )
	{
		//at end of fall down anim
		return qtrue;
	}
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
		if (PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - ps->legsAnimTimer < 500)
		{
			//at beginning of getup anim
			return qtrue;
		}
		break;
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		if (PM_AnimLength(g_entities[ps->clientNum].client->clientInfo.animFileIndex,
			static_cast<animNumber_t>(ps->legsAnim)) - ps->legsAnimTimer < 500)
		{
			//at beginning of getup anim
			return qtrue;
		}
		break;
	case BOTH_LK_DL_ST_T_SB_1_L:
		if (ps->legsAnimTimer < 1000)
		{
			return qtrue;
		}
		break;
	case BOTH_PLAYER_PA_3_FLY:
		if (ps->legsAnimTimer < 300)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InSlopeAnim: bg_pmove.cpp:11273-11351
qboolean PM_InSlopeAnim(const int anim)
{
	switch (anim)
	{
	case LEGS_LEFTUP1: //# On a slope with left foot 4 higher than right
	case LEGS_LEFTUP2: //# On a slope with left foot 8 higher than right
	case LEGS_LEFTUP3: //# On a slope with left foot 12 higher than right
	case LEGS_LEFTUP4: //# On a slope with left foot 16 higher than right
	case LEGS_LEFTUP5: //# On a slope with left foot 20 higher than right
	case LEGS_RIGHTUP1: //# On a slope with RIGHT foot 4 higher than left
	case LEGS_RIGHTUP2: //# On a slope with RIGHT foot 8 higher than left
	case LEGS_RIGHTUP3: //# On a slope with RIGHT foot 12 higher than left
	case LEGS_RIGHTUP4: //# On a slope with RIGHT foot 16 higher than left
	case LEGS_RIGHTUP5: //# On a slope with RIGHT foot 20 higher than left
	case LEGS_S1_LUP1:
	case LEGS_S1_LUP2:
	case LEGS_S1_LUP3:
	case LEGS_S1_LUP4:
	case LEGS_S1_LUP5:
	case LEGS_S1_RUP1:
	case LEGS_S1_RUP2:
	case LEGS_S1_RUP3:
	case LEGS_S1_RUP4:
	case LEGS_S1_RUP5:
	case LEGS_S3_LUP1:
	case LEGS_S3_LUP2:
	case LEGS_S3_LUP3:
	case LEGS_S3_LUP4:
	case LEGS_S3_LUP5:
	case LEGS_S3_RUP1:
	case LEGS_S3_RUP2:
	case LEGS_S3_RUP3:
	case LEGS_S3_RUP4:
	case LEGS_S3_RUP5:
	case LEGS_S4_LUP1:
	case LEGS_S4_LUP2:
	case LEGS_S4_LUP3:
	case LEGS_S4_LUP4:
	case LEGS_S4_LUP5:
	case LEGS_S4_RUP1:
	case LEGS_S4_RUP2:
	case LEGS_S4_RUP3:
	case LEGS_S4_RUP4:
	case LEGS_S4_RUP5:
	case LEGS_S5_LUP1:
	case LEGS_S5_LUP2:
	case LEGS_S5_LUP3:
	case LEGS_S5_LUP4:
	case LEGS_S5_LUP5:
	case LEGS_S5_RUP1:
	case LEGS_S5_RUP2:
	case LEGS_S5_RUP3:
	case LEGS_S5_RUP4:
	case LEGS_S5_RUP5:
	case LEGS_S6_LUP1:
	case LEGS_S6_LUP2:
	case LEGS_S6_LUP3:
	case LEGS_S6_LUP4:
	case LEGS_S6_LUP5:
	case LEGS_S6_RUP1:
	case LEGS_S6_RUP2:
	case LEGS_S6_RUP3:
	case LEGS_S6_RUP4:
	case LEGS_S6_RUP5:
	case LEGS_S7_LUP1:
	case LEGS_S7_LUP2:
	case LEGS_S7_LUP3:
	case LEGS_S7_LUP4:
	case LEGS_S7_LUP5:
	case LEGS_S7_RUP1:
	case LEGS_S7_RUP2:
	case LEGS_S7_RUP3:
	case LEGS_S7_RUP4:
	case LEGS_S7_RUP5:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_ForceAnim: bg_pmove.cpp:8203-8298
qboolean PM_ForceAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_CHOKE1: //being choked...???
	case BOTH_GESTURE1: //taunting...
	case BOTH_RESISTPUSH: //# plant yourself to resist force push/pulls.
	case BOTH_FORCEPUSH:
	case BOTH_FORCEPUSH_YODA: //# Use off-hand to do force power.
	case BOTH_FORCEPUSH_VADER: //# Use off-hand to do force power.
	case BOTH_FORCEPUSH_GALEN:
	case BOTH_FORCEPUSH_DF2:
	case BOTH_FORCEPUSH_OBI3:
	case BOTH_FORCEPUSH_REN:
	case BOTH_FORCEPUSH_CAL:
	case BOTH_FORCEPUSH_PAL:
	case BOTH_FORCEPUSH_DOOKU:
	case BOTH_FORCEPUSH_MAUL:
	case BOTH_DUAL_PUSH: //# Use off-hand to do force power.
	case BOTH_DUAL_PUSH_GALEN:
	case BOTH_FORCEPULL:
	case BOTH_FORCEPULL_YODA: //# Use off-hand to do force power.
	case BOTH_FORCEPULL_VADER: //# Use off-hand to do force power.
	case BOTH_FORCEPULL_GALEN:
	case BOTH_FORCEPULL_DF2:
	case BOTH_FORCEPULL_OBI3:
	case BOTH_FORCEPULL_REN:
	case BOTH_FORCEPULL_CAL:
	case BOTH_FORCEPULL_PAL:
	case BOTH_FORCEPULL_DOOKU:
	case BOTH_FORCEPULL_MAUL:
	case BOTH_MINDTRICK1: //# Use off-hand to do mind trick
	case BOTH_MINDTRICK2: //# Use off-hand to do distraction
	case BOTH_MINDTRICK1_YODA: //# Use off-hand to do mind trick
	case BOTH_MINDTRICK1_OBI3:
	case BOTH_MINDTRICK1_CAL:
	case BOTH_MINDTRICK2_YODA: //# Use off-hand to do distraction
	case BOTH_MINDTRICK2_PAL:
	case BOTH_MINDTRICK2_DOOKU:
	case BOTH_MINDTRICK2_OBI3:
	case BOTH_MINDTRICK2_CAL:
	case BOTH_FORCELIGHTNING: //# Use off-hand to do lightning
	case BOTH_FORCELIGHTNING_GALEN:
	case BOTH_FORCELIGHTNING_PAL:
	case BOTH_FORCELIGHTNING_DOOKU:
	case BOTH_FORCELIGHTNING_START:
	case BOTH_FORCELIGHTNING_HOLD: //# Use off-hand to do lightning
	case BOTH_FORCELIGHTNING_HOLD_GALEN:
	case BOTH_FORCELIGHTNING_HOLD_DOOKU:
	case BOTH_FORCELIGHTNING_RELEASE: //# Use off-hand to do lightning
	case BOTH_FORCELIGHTNING_RELEASE_GALEN:
	case BOTH_FORCELIGHTNING_RELEASE_DOOKU:
	case BOTH_FORCEHEAL_START: //# Healing meditation pose start
	case BOTH_FORCEHEAL_STOP: //# Healing meditation pose end
	case BOTH_FORCEHEAL_QUICK: //# Healing meditation gesture
	case BOTH_FORCEGRIP1:
	case BOTH_FORCEGRIP1_ANI: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP1_VADER: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP1_GALEN:
	case BOTH_FORCEGRIP1_REN:
	case BOTH_FORCEGRIP1_PAL:
	case BOTH_FORCEGRIP1_DOOKU:
	case BOTH_FORCEGRIP1_MAUL:
	case BOTH_FORCEGRIP_HOLD: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_RELEASE: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_RELEASE_ANI: //# temp force-grip anim (actually re-using push)
	case BOTH_FORCEGRIP_RELEASE_GALEN:
	case BOTH_FORCEGRIP_RELEASE_MAUL:
		//case BOTH_FORCEGRIP3:		//# force-gripping
	case BOTH_FORCE_RAGE:
	case BOTH_FORCE_2HANDEDLIGHTNING:
	case BOTH_FORCE_2HANDEDLIGHTNING_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_START:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_START_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_HOLD_PAL:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_GALEN:
	case BOTH_FORCE_2HANDEDLIGHTNING_RELEASE_PAL:
	case BOTH_FORCE_DRAIN:
	case BOTH_FORCE_DRAIN_START:
	case BOTH_FORCE_DRAIN_HOLD:
	case BOTH_FORCE_DRAIN_RELEASE:
	case BOTH_FORCE_ABSORB:
	case BOTH_FORCE_ABSORB_START:
	case BOTH_FORCE_ABSORB_END:
	case BOTH_FORCE_PROTECT:
	case BOTH_FORCE_PROTECT_FAST:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SaberInMassiveBounce: bg_pmove.cpp:8312-8431
qboolean PM_SaberInMassiveBounce(const int move)
{
	switch (move)
	{
	case BOTH_BASHED1:
	case BOTH_H1_S1_T_:
	case BOTH_H1_S1_TR:
	case BOTH_H1_S1_TL:
	case BOTH_H1_S1_BL:
	case BOTH_H1_S1_B_:
	case BOTH_H1_S1_BR:
		//
	case BOTH_V1_BR_S1:
	case BOTH_V1__R_S1:
	case BOTH_V1_TR_S1:
	case BOTH_V1_T__S1:
	case BOTH_V1_TL_S1:
	case BOTH_V1__L_S1:
	case BOTH_V1_BL_S1:
	case BOTH_V1_B__S1:
		//
	case BOTH_V6_BR_S6:
	case BOTH_V6__R_S6:
	case BOTH_V6_TR_S6:
	case BOTH_V6_T__S6:
	case BOTH_V6_TL_S6:
	case BOTH_V6__L_S6:
	case BOTH_V6_BL_S6:
	case BOTH_V6_B__S6:
		//
	case BOTH_V7_BR_S7:
	case BOTH_V7__R_S7:
	case BOTH_V7_TR_S7:
	case BOTH_V7_T__S7:
	case BOTH_V7_TL_S7:
	case BOTH_V7__L_S7:
	case BOTH_V7_BL_S7:
	case BOTH_V7_B__S7:
		//
	case BOTH_B1_BL___:
	case BOTH_B1_BR___:
	case BOTH_B1_TL___:
	case BOTH_B1_TR___:
	case BOTH_B1_T____:
	case BOTH_B1__L___:
	case BOTH_B1__R___:
		//
	case BOTH_B2_BL___:
	case BOTH_B2_BR___:
	case BOTH_B2_TL___:
	case BOTH_B2_TR___:
	case BOTH_B2_T____:
	case BOTH_B2__L___:
	case BOTH_B2__R___:
		//
	case BOTH_B3_BL___:
	case BOTH_B3_BR___:
	case BOTH_B3_TL___:
	case BOTH_B3_TR___:
	case BOTH_B3_T____:
	case BOTH_B3__L___:
	case BOTH_B3__R___:
		//
	case BOTH_B4_BL___:
	case BOTH_B4_BR___:
	case BOTH_B4_TL___:
	case BOTH_B4_TR___:
	case BOTH_B4_T____:
	case BOTH_B4__L___:
	case BOTH_B4__R___:
		//
	case BOTH_B5_BL___:
	case BOTH_B5_BR___:
	case BOTH_B5_TL___:
	case BOTH_B5_TR___:
	case BOTH_B5_T____:
	case BOTH_B5__L___:
	case BOTH_B5__R___:
		//
	case BOTH_B6_BL___:
	case BOTH_B6_BR___:
	case BOTH_B6_TL___:
	case BOTH_B6_TR___:
	case BOTH_B6_T____:
	case BOTH_B6__L___:
	case BOTH_B6__R___:
		//
	case BOTH_B7_BL___:
	case BOTH_B7_BR___:
	case BOTH_B7_TL___:
	case BOTH_B7_TR___:
	case BOTH_B7_T____:
	case BOTH_B7__L___:
	case BOTH_B7__R___:
		//
	case BOTH_K1_S1_T_: //# knockaway saber top
	case BOTH_K1_S1_TR: //# knockaway saber top right
	case BOTH_K1_S1_TL: //# knockaway saber top left
	case BOTH_K1_S1_BL: //# knockaway saber bottom left
	case BOTH_K1_S1_B_: //# knockaway saber bottom
	case BOTH_K1_S1_BR: //# knockaway saber bottom right
		//
	case BOTH_K6_S6_T_: //# knockaway saber top
	case BOTH_K6_S6_TR: //# knockaway saber top right
	case BOTH_K6_S6_TL: //# knockaway saber top left
	case BOTH_K6_S6_BL: //# knockaway saber bottom left
	case BOTH_K6_S6_B_: //# knockaway saber bottom
	case BOTH_K6_S6_BR: //# knockaway saber bottom right
		//
	case BOTH_K7_S7_T_: //# knockaway saber top
	case BOTH_K7_S7_TR: //# knockaway saber top right
	case BOTH_K7_S7_TL: //# knockaway saber top left
	case BOTH_K7_S7_BL: //# knockaway saber bottom left
	case BOTH_K7_S7_B_: //# knockaway saber bottom
	case BOTH_K7_S7_BR: //# knockaway saber bottom right
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_RunningAnim: bg_pmove.cpp:10532-10676
qboolean PM_RunningAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_RUN1:
	case BOTH_RUN1_YODA:
	case BOTH_RUN1_VADER:
	case BOTH_RUN1_PAL:
	case BOTH_RUN1_MAUL:
	case BOTH_RUN1_OBI3:
	case BOTH_RUN1_REY:
	case BOTH_RUN1_BDROID:
	case BOTH_RUN1_GRIEV:
	case BOTH_SPRINT:
	case BOTH_SPRINT_YODA:
	case BOTH_SPRINT_BEN:
	case BOTH_SPRINT_VADER:
	case BOTH_SPRINT_GALEN:
	case BOTH_SPRINT_BDROID:
	case BOTH_SPRINT_GRIEV:
	case BOTH_SPRINT_PAL:
	case BOTH_SPRINT_MAUL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_BEN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_VADER:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GALEN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_OBI3:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_REN:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_REY:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_BDROID:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_CAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_GRIEV:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_PAL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_DOOKU:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_MAUL:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_YODA:
	case BOTH_SPRINT_STAFF_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER:
	case BOTH_SPRINT_DUAL_LIGHTSABER_BEN:
	case BOTH_SPRINT_DUAL_LIGHTSABER_GALEN:
	case BOTH_SPRINT_DUAL_LIGHTSABER_BDROID:
	case BOTH_SPRINT_DUAL_LIGHTSABER_PAL:
	case BOTH_SPRINT_DUAL_LIGHTSABER_MAUL:
	case BOTH_SPRINT_BAZOOKA:
	case BOTH_SPRINT_BAZOOKA_BDROID:
	case BOTH_SPRINT_BLASTER:
	case BOTH_SPRINT_BLASTER_BDROID:
	case BOTH_SPRINT_DOUBLE_PISTOL:
	case BOTH_SPRINT_DOUBLE_PISTOL_BDROID:
	case BOTH_SPRINT_GRENADE:
	case BOTH_SPRINT_GRENADE_BDROID:
	case BOTH_SPRINT_HEAVY:
	case BOTH_SPRINT_HEAVY_BDROID:
	case BOTH_SPRINT_MINIGUN:
	case BOTH_SPRINT_MINIGUN_BDROID:
	case BOTH_SPRINT_PISTOL:
	case BOTH_SPRINT_PISTOL_BDROID:
	case BOTH_RUN2:
	case BOTH_RUN2_YODA:
	case BOTH_RUN4:
	case BOTH_RUN5:
	case BOTH_RUN6:
	case BOTH_RUN7:
	case BOTH_RUN8:
	case BOTH_RUN9:
	case BOTH_RUN10:
		/*case BOTH_SPRINT_SABER:
		case BOTH_SPRINT_MP:
		case BOTH_SPRINT_SABER_MP:*/
	case SBD_RUNBACK_NORMAL:
	case SBD_RUNING_WEAPON:
	case SBD_RUNBACK_WEAPON:
	case BOTH_RUN_STAFF:
	case BOTH_RUN_STAFF_BEN:
	case BOTH_RUN_STAFF_MAUL:
	case BOTH_RUN_STAFF_REY:
	case BOTH_RUN_STAFF_BDROID:
	case BOTH_RUN_DUAL:
	case BOTH_RUN_DUAL_BEN:
	case BOTH_RUNBACK1:
	case BOTH_RUNBACK1_VADER:
	case BOTH_RUNBACK2:
	case BOTH_RUNBACK2_YODA:
	case BOTH_RUNBACK2_VADER:
	case BOTH_RUNBACK2_GALEN:
	case BOTH_RUNBACK2_GRIEV:
	case BOTH_RUNBACK_DUAL_GALEN:
	case BOTH_RUNBACK_STAFF:
	case BOTH_RUNBACK_STAFF_MAUL:
	case BOTH_RUN1START: //# Start into full run1
	case BOTH_RUN1STOP: //# Stop from full run1
	case BOTH_RUNSTRAFE_LEFT1: //# Sidestep left: should loop
	case BOTH_RUNSTRAFE_RIGHT1: //# Sidestep right: should loop
		//
	case BOTH_RUNBACK_PISTOL:
	case BOTH_RUNBACK_BLASTER:
	case BOTH_RUNBACK_HEAVY:
	case BOTH_RUNBACK_GRENADE:
	case BOTH_RUNBACK_DUALPISTOL:
		//
	case BOTH_JOG_BAZOOKA:
	case BOTH_JOG_BAZOOKA_GALEN:
	case BOTH_JOG_BLASTER:
	case BOTH_JOG_BLASTER_GALEN:
	case BOTH_JOG_DOUBLE_PISTOL:
	case BOTH_JOG_DOUBLE_PISTOL_GALEN:
	case BOTH_JOG_GRENADE:
	case BOTH_JOG_GRENADE_GALEN:
	case BOTH_JOG_HEAVY:
	case BOTH_JOG_HEAVY_GALEN:
	case BOTH_JOG_MINIGUN:
	case BOTH_JOG_MINIGUN_GALEN:
	case BOTH_JOG_PISTOL:
	case BOTH_JOG_PISTOL_GALEN:
		// ANAKIN
	case BOTH_RUN1_ANI:
	case BOTH_RUN2_ANI:
	case BOTH_RUN2_GALEN:
	case BOTH_RUN2_OBI3:
	case BOTH_RUN2_REN:
	case BOTH_RUN2_REY:
	case BOTH_RUN2_BDROID:
	case BOTH_RUN2_CAL:
	case BOTH_RUN2_GRIEV:
	case BOTH_RUN2_DOOKU:
	case BOTH_RUN_DUAL_ANI:
	case BOTH_RUN_DUAL_GALEN:
	case BOTH_RUN_DUAL_REY:
	case BOTH_RUN_DUAL_BDROID:
	case BOTH_RUN_STAFF_ANI:
	case BOTH_SPRINT_SINGLE_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_ANI:
	case BOTH_SPRINT_STAFF_LIGHTSABER_GALEN:
	case BOTH_SPRINT_STAFF_LIGHTSABER_BDROID:
	case BOTH_SPRINT_STAFF_LIGHTSABER_CAL:
	case BOTH_SPRINT_STAFF_LIGHTSABER_PAL:
	case BOTH_SPRINT_STAFF_LIGHTSABER_MAUL:
		//BENKENOBI
	case BOTH_RUN1_BEN:
	case BOTH_RUN2_BEN:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_SaberStanceAnim: bg_pmove.cpp:11353-11558
qboolean PM_SaberStanceAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND1: //not really a saberstance anim, actually... "saber off" stance
	case BOTH_STAND1_BDROID:
	case BOTH_STAND2: //single-saber, medium style
	case BOTH_STAND2_JKA:
	case BOTH_SABERFAST_STANCE: //single-saber, fast style
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_YODA:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_JANGO:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_JANGO:
	case BOTH_STAND_BLOCKING_ON_DUAL_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_GRIEV:
		//
	case BOTH_STAND_BLOCKING_ON_FORWARD:
	case BOTH_STAND_BLOCKING_ON_FORWARD_ANI:
	case BOTH_STAND_BLOCKING_ON_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_FORWARD_YODA:
	case BOTH_STAND_BLOCKING_ON_FORWARD_VADER:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_FORWARD_REY:
	case BOTH_STAND_BLOCKING_ON_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU:
	case BOTH_STAND_BLOCKING_ON_BACK:
	case BOTH_STAND_BLOCKING_ON_BACK_ANI:
	case BOTH_STAND_BLOCKING_ON_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_BACK_YODA:
	case BOTH_STAND_BLOCKING_ON_BACK_VADER:
	case BOTH_STAND_BLOCKING_ON_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_BACK_REY:
	case BOTH_STAND_BLOCKING_ON_BACK_JANGO:
	case BOTH_STAND_BLOCKING_ON_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_BACK_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT:
	case BOTH_STAND_BLOCKING_ON_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_RIGHT_YODA:
	case BOTH_STAND_BLOCKING_ON_RIGHT_VADER:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_RIGHT_REY:
	case BOTH_STAND_BLOCKING_ON_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_LEFT:
	case BOTH_STAND_BLOCKING_ON_LEFT_ANI:
	case BOTH_STAND_BLOCKING_ON_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_LEFT_YODA:
	case BOTH_STAND_BLOCKING_ON_LEFT_VADER:
	case BOTH_STAND_BLOCKING_ON_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_LEFT_REY:
	case BOTH_STAND_BLOCKING_ON_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_LEFT_DOOKU:
	case BOTH_STAND_BLOCKING_ON_RIGHT_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL:
		//
	case BOTH_SABERFAST_STANCE_JKA:
	case BOTH_SABERFAST_STANCE_JKA_ANI:
	case BOTH_SABERFAST_STANCE_JKA_BEN:
	case BOTH_SABERFAST_STANCE_JKA_VADER:
	case BOTH_SABERFAST_STANCE_JKA_PAL:
	case BOTH_SABERFAST_STANCE_JKA_DOOKU:
	case BOTH_SABERFAST_STANCE_JKA_MAUL:
	case BOTH_SABERFAST_STANCE_JKA_LUKE:
	case BOTH_SABERFAST_STANCE_JKA_MACE:
	case BOTH_SABERFAST_STANCE_JKA_OBI:
	case BOTH_SABERFAST_STANCE_JKA_KOTOR:
	case BOTH_SABERFAST_STANCE_JKA_DF2:
	case BOTH_SABERFAST_STANCE_JKA_OBI3:
	case BOTH_SABERFAST_STANCE_JKA_REN:
	case BOTH_SABERFAST_STANCE_JKA_REY:
	case BOTH_SABERFAST_STANCE_JKA_CAL:
	case BOTH_SABERFAST_STANCE_JKA_GRIEV:
	case BOTH_SABERSLOW_STANCE: //single-saber, strong style
	case BOTH_SABERSLOW_STANCE_JKA:
	case BOTH_SABERSLOW_STANCE_JKA_ANI:
	case BOTH_SABERSLOW_STANCE_JKA_BEN:
	case BOTH_SABERSLOW_STANCE_JKA_VADER:
	case BOTH_SABERSLOW_STANCE_JKA_GALEN:
	case BOTH_SABERSLOW_STANCE_JKA_LUKE:
	case BOTH_SABERSLOW_STANCE_JKA_GON:
	case BOTH_SABERSLOW_STANCE_JKA_OBI:
	case BOTH_SABERSLOW_STANCE_JKA_KOTOR:
	case BOTH_SABERSLOW_STANCE_JKA_DF2:
	case BOTH_SABERSLOW_STANCE_JKA_OBI3:
	case BOTH_SABERSLOW_STANCE_JKA_REN:
	case BOTH_SABERSLOW_STANCE_JKA_REY:
	case BOTH_SABERSLOW_STANCE_JKA_PAL:
	case BOTH_SABERSLOW_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_STANCE: //saber staff style
	case BOTH_SABERSTAFF_STANCE_BEN:
	case BOTH_SABERSTAFF_STANCE_JKA: //saber staff style
	case BOTH_SABERSTAFF_STANCE_JKA_GALEN:
	case BOTH_SABERSTAFF_STANCE_JKA_MD:
	case BOTH_SABERSTAFF_STANCE_JKA_KOTOR:
	case BOTH_SABERSTAFF_STANCE_JKA_DF2:
	case BOTH_SABERSTAFF_STANCE_JKA_BDROID:
	case BOTH_SABERSTAFF_STANCE_JKA_CAL:
	case BOTH_SABERSTAFF_STANCE_JKA_MAUL:
	case BOTH_SABERSTAFF_WALK_STANCE: //saber staff style
	case BOTH_SABERSTAFF_WALK_STANCE_GALEN:
	case BOTH_SABERSTAFF_WALK_STANCE_BDROID:
	case BOTH_SABERSTAFF_WALK_STANCE_CAL:
	case BOTH_SABERSTAFF_WALK_STANCE_GRIEV:
	case BOTH_SABERSTAFF_WALK_STANCE_MAUL:
	case BOTH_SABERDUAL_STANCE: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA: //dual saber style
	case BOTH_SABERDUAL_STANCE_JKA_GALEN:
	case BOTH_SABERDUAL_STANCE_JKA_MD:
	case BOTH_SABERDUAL_STANCE_JKA_KOTOR:
	case BOTH_SABERDUAL_STANCE_JKA_DF2:
	case BOTH_SABERDUAL_STANCE_JKA_CAL:
	case BOTH_SABERDUAL_STANCE_JKA_GRIEV:
	case BOTH_SABERDUAL_STANCE_JKA_PAL:
	case BOTH_SABERDUAL_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_BEN: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_YODA: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_VADER: //tavion saberstyle
	case BOTH_SABERTAVION_STANCE_JKA_MAUL:
	case BOTH_SABERTAVION_STANCE_JKA_MACE:
	case BOTH_SABERTAVION_STANCE_JKA_DF2:
	case BOTH_SABERTAVION_STANCE_JKA_OBI3:
	case BOTH_SABERTAVION_STANCE_JKA_REN:
	case BOTH_SABERDESANN_STANCE: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_ANI: //desann saber style
	case BOTH_SABERDESANN_STANCE_JKA_DOOKU:
	case BOTH_SABERDESANN_STANCE_JKA_MACE:
	case BOTH_SABERDESANN_STANCE_JKA_DF2:
	case BOTH_SABERDESANN_STANCE_JKA_CAL:
	case BOTH_STANDYODA_STICK:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND9:
	case BOTH_STAND_SABER_ON_IDLE:
	case BOTH_STAND_SABER_ON_IDLE_GRIEV:
	case BOTH_STAND_SABER_ON_IDLE_MD:
	case BOTH_STAND_SABER_ON_IDLE_DUELS:
	case BOTH_STAND_SABER_ON_IDLE_STAFF:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion Jedi_StabDownWanted: AI_Jedi.cpp:9716-9723
qboolean Jedi_StabDownWanted(gentity_t* self)
{
	if (!g_saberAIStabDown || !g_saberAIStabDown->integer || !self || !self->NPC || !self->client)
	{
		return qfalse;
	}
	return TIMER_Done(self, "stabDownGo") ? qfalse : qtrue;
}
// --- Funktion PM_NPCRandomDFAAllowed: bg_panimate.cpp:4816-4823
qboolean PM_NPCRandomDFAAllowed()
{
	if (!PM_SmartDFAOn() || !pm->gent)
	{
		return qtrue;
	}
	return Jedi_DFAWanted(pm->gent);
}
// --- Funktion PM_InBackFlip: bg_pmove.cpp:1199-1211
static qboolean PM_InBackFlip(const int anim)
{
	switch (anim)
	{
	case BOTH_FLIP_BACK1:
	case BOTH_FLIP_BACK2:
	case BOTH_FLIP_BACK3:
	case BOTH_ALORA_FLIP_B:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InReboundHold: bg_pmove.cpp:1087-1099
qboolean PM_InReboundHold(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLHOLD_FORWARD:
	case BOTH_FORCEWALLHOLD_LEFT:
	case BOTH_FORCEWALLHOLD_BACK:
	case BOTH_FORCEWALLHOLD_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InReboundJump: bg_pmove.cpp:1073-1085
qboolean PM_InReboundJump(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLREBOUND_FORWARD:
	case BOTH_FORCEWALLREBOUND_LEFT:
	case BOTH_FORCEWALLREBOUND_BACK:
	case BOTH_FORCEWALLREBOUND_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InReboundRelease: bg_pmove.cpp:1101-1113
static qboolean PM_InReboundRelease(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEWALLRELEASE_FORWARD:
	case BOTH_FORCEWALLRELEASE_LEFT:
	case BOTH_FORCEWALLRELEASE_BACK:
	case BOTH_FORCEWALLRELEASE_RIGHT:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion G_TryingSpecial: wp_saber.cpp:7742-7755
qboolean G_TryingSpecial(const usercmd_t* cmd)
{
	if (g_saberNewControlScheme->integer)
	{
		//use the new control scheme: force focus button
		if (cmd->buttons & BUTTON_FORCE_FOCUS)
		{
			return qtrue;
		}
		return qfalse;
	}
	//use the old control scheme
	return qfalse;
}
// --- Funktion PM_InAirKickingAnim: bg_panimate.cpp:14587-14601
qboolean PM_InAirKickingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_A7_KICK_F_AIR:
	case BOTH_FLYING_KICK:
	case BOTH_FLYING_KICK_GALEN:
	case BOTH_A7_KICK_B_AIR:
	case BOTH_A7_KICK_R_AIR:
	case BOTH_A7_KICK_L_AIR:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion G_DrainPowerForSpecialMove: wp_saber.cpp:7891-7906
void G_DrainPowerForSpecialMove(const gentity_t* self, const forcePowers_t fp, const int cost, const qboolean kata_move)
{
	if (!self || !self->client || self->s.number >= MAX_CLIENTS)
	{
		return;
	}
	if (g_saberNewControlScheme->integer || kata_move)
	{
		//special moves cost power
		WP_ForcePowerDrain(self, fp, cost); //drain the required force power
	}
	else
	{
		//old control scheme: uses no power, so just do it
	}
}
// --- Funktion PM_DodgeHoldAnim: bg_pmove.cpp:10096-10112
qboolean PM_DodgeHoldAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DODGE_HOLD_FL:
	case BOTH_DODGE_HOLD_FR:
	case BOTH_DODGE_HOLD_BL:
	case BOTH_DODGE_HOLD_BR:
	case BOTH_DODGE_HOLD_L:
	case BOTH_DODGE_HOLD_R:
	case BOTH_CROUCHDODGE:
	case BOTH_DODGE_B:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion G_EnoughPowerForSpecialMove: wp_saber.cpp:7870-7889
qboolean G_EnoughPowerForSpecialMove(const int force_power, const int cost, const qboolean kata_move, const qboolean play_sound)
{
	if (g_saberNewControlScheme->integer || kata_move)
	{
		//special moves cost power
		if (force_power >= cost)
		{
			return qtrue;
		}
		if (play_sound)
		{
			cg.forceHUDTotalFlashTime = level.time + 500;
			cg.mishapHUDTotalFlashTime = level.time + 500;
			cg.blockHUDTotalFlashTime = level.time + 500;
		}
		return qfalse;
	}
	//old control scheme: uses no power, so just do it
	return qtrue;
}
// --- Funktion PM_MoveAnimFallback: bg_panimate.cpp:7313-7333
static int PM_MoveAnimFallback(const gentity_t* ent, const int anim)
{
	if (!ent || !ent->client || anim < 0 || anim >= MAX_ANIMATIONS
		|| !(PM_WalkingAnim(anim) || PM_RunningAnim(anim)) || PM_HasAnimation(ent, anim))
	{
		return anim;
	}
	const bool back = strstr(animTable[anim].name, "BACK") != nullptr;
	const int walk[] = { back ? BOTH_WALKBACK1 : BOTH_WALK1, BOTH_WALK1 };
	const int run[] = { back ? BOTH_RUNBACK1 : BOTH_RUN1, BOTH_RUN1, BOTH_WALK1 };
	const int* list = PM_RunningAnim(anim) ? run : walk;
	const int count = PM_RunningAnim(anim) ? 3 : 2;
	for (int i = 0; i < count; i++)
	{
		if (PM_HasAnimation(ent, list[i]))
		{
			return list[i];
		}
	}
	return anim;
}
// --- Funktion PM_AttackMoveForQuad: bg_panimate.cpp:2861-2883
saberMoveName_t PM_AttackMoveForQuad(const int quad)
{
	switch (quad)
	{
	case Q_B:
	case Q_BR:
		return LS_A_BR2TL;
	case Q_R:
		return LS_A_R2L;
	case Q_TR:
		return LS_A_TR2BL;
	case Q_T:
		return LS_A_T2B;
	case Q_TL:
		return LS_A_TL2BR;
	case Q_L:
		return LS_A_L2R;
	case Q_BL:
		return LS_A_BL2TR;
	default:;
	}
	return LS_NONE;
}
// --- Funktion PM_CheckPlayerAttackFromParry: bg_panimate.cpp:5275-5300
static saberMoveName_t PM_CheckPlayerAttackFromParry(const int curmove)
{
	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		if (curmove >= LS_PARRY_UP && curmove <= LS_REFLECT_LL)
		{
			//in a parry
			switch (saberMoveData[curmove].endQuad)
			{
			case Q_T:
				return LS_A_T2B;
			case Q_TR:
				return LS_A_TR2BL;
			case Q_TL:
				return LS_A_TL2BR;
			case Q_BR:
				return LS_A_BR2TL;
			case Q_BL:
				return LS_A_BL2TR;
			default:;
				//shouldn't be a parry that ends at L, R or B
			}
		}
	}
	return LS_NONE;
}
// --- Funktion PM_ForceJumpingAnim: bg_pmove.cpp:10265-10291
qboolean PM_ForceJumpingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_FORCEJUMP1: //# Jump - wind-up and leave ground
	case BOTH_FORCEJUMP1_VADER:
	case BOTH_FORCEJUMP1_PAL:
	case BOTH_FORCEINAIR1: //# In air loop (from jump)
	case BOTH_FORCELAND1: //# Landing (from in air loop)
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_FORCEJUMPBACK1: //# Jump backwards - wind-up and leave ground
	case BOTH_FORCEINAIRBACK1: //# In air loop (from jump back)
	case BOTH_FORCELANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_FORCEJUMPLEFT1: //# Jump left - wind-up and leave ground
	case BOTH_FORCEINAIRLEFT1: //# In air loop (from jump left)
	case BOTH_FORCELANDLEFT1: //# Landing left(from in air loop)
	case BOTH_FORCEJUMPRIGHT1: //# Jump right - wind-up and leave ground
	case BOTH_FORCEINAIRRIGHT1: //# In air loop (from jump right)
	case BOTH_FORCELANDRIGHT1: //# Landing right(from in air loop)
	case BOTH_GRAPPLE_PULL: //# Landing right(from in air loop)
	case BOTH_GRAPPLE_PULL_GALEN:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InRollIgnoreTimer: bg_pmove.cpp:9738-9766
qboolean PM_InRollIgnoreTimer(const playerState_t* ps)
{
	// Check the argument, not the global pm (stale outside Pmove, e.g. when called from ClientThink).
	if (!ps)
	{
		return qfalse;
	}

	switch (ps->legsAnim)
	{
	case BOTH_ROLL_F:
	case BOTH_ROLL_F1:
	case BOTH_ROLL_F2:
	case BOTH_ROLL_B:
	case BOTH_ROLL_R:
	case BOTH_ROLL_L:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InGetUp: bg_pmove.cpp:8480-8509
qboolean PM_InGetUp(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		if (ps->legsAnimTimer)
		{
			return qtrue;
		}
		break;
	default:
		return PM_InForceGetUp(ps);
	}
	//what the hell, redundant, but...
	return qfalse;
}
// --- Funktion PM_SetLegsAnimTimer: bg_panimate.cpp:6353-6382
void PM_SetLegsAnimTimer(gentity_t* ent, int* legs_anim_timer, const int time)
{
	*legs_anim_timer = time;

	if (*legs_anim_timer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional
		*legs_anim_timer = 0;
	}

	if (!*legs_anim_timer && ent && Q3_TaskIDPending(ent, TID_ANIM_LOWER))
	{
		//Waiting for legsAnimTimer to complete, and it just got set to zero
		if (!Q3_TaskIDPending(ent, TID_ANIM_BOTH))
		{
			//Not waiting for top
			Q3_TaskIDComplete(ent, TID_ANIM_LOWER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&ent->taskID[TID_ANIM_LOWER]); //Bottom is done, regardless
			if (!Q3_TaskIDPending(ent, TID_ANIM_UPPER))
			{
				//top is done and we're done
				Q3_TaskIDComplete(ent, TID_ANIM_BOTH);
			}
		}
	}
}
// --- Funktion PM_SetTorsoAnimTimer: bg_panimate.cpp:6390-6419
void PM_SetTorsoAnimTimer(gentity_t* ent, int* torso_anim_timer, const int time)
{
	*torso_anim_timer = time;

	if (*torso_anim_timer < 0 && time != -1)
	{
		//Cap timer to 0 if was counting down, but let it be -1 if that was intentional
		*torso_anim_timer = 0;
	}

	if (!*torso_anim_timer && ent && Q3_TaskIDPending(ent, TID_ANIM_UPPER))
	{
		//Waiting for torsoAnimTimer to complete, and it just got set to zero
		if (!Q3_TaskIDPending(ent, TID_ANIM_BOTH))
		{
			//Not waiting for bottom
			Q3_TaskIDComplete(ent, TID_ANIM_UPPER);
		}
		else
		{
			//Waiting for both to finish before complete
			Q3_TaskIDClear(&ent->taskID[TID_ANIM_UPPER]); //Top is done, regardless
			if (!Q3_TaskIDPending(ent, TID_ANIM_LOWER))
			{
				//lower is done and we're done
				Q3_TaskIDComplete(ent, TID_ANIM_BOTH);
			}
		}
	}
}
// --- Funktion PM_SaberBackflipAttackMove: bg_panimate.cpp:4860-4894
saberMoveName_t PM_SaberBackflipAttackMove()
{
	//see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].jumpAtkBackMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkBackMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkBackMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkBackMove != LS_INVALID)
		{
			if (pm->ps->saber[1].jumpAtkBackMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkBackMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].jumpAtkBackMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkBackMove == LS_NONE)
		{
			return LS_NONE;
		}
	}
	pm->cmd.upmove = 0; //no jump just yet
	return LS_A_BACKFLIP_ATK;
}
// --- Funktion G_TryingCartwheel: wp_saber.cpp:7703-7740
qboolean G_TryingCartwheel(const gentity_t* self, const usercmd_t* cmd)
{
	if (g_saberNewControlScheme->integer)
	{
		//use the new control scheme: force focus button
		if (cmd->buttons & BUTTON_FORCE_FOCUS)
		{
			return qtrue;
		}
		return qfalse;
	}
	//use the old control scheme
	if (cmd->buttons & BUTTON_ATTACK)
	{
		//pressing attack
		if (cmd->rightmove)
		{
			if (self && self->client)
			{
				if (cmd->upmove > 0 //)
					&& self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//on ground, pressing jump
					return qtrue;
				}
				//just jumped?
				if (self->client->ps.groundEntityNum == ENTITYNUM_NONE
					&& level.time - self->client->ps.lastOnGround <= 50 //250
					&& self->client->ps.pm_flags & PMF_JUMPING) //jumping
				{
					//just jumped this or last frame
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}
// --- Funktion PM_PickBackStab: bg_panimate.cpp:3145-3189
static saberMoveName_t PM_PickBackStab()
{
	if (!pm->gent || !pm->gent->client)
	{
		return LS_READY;
	}
	if (pm->ps->dualSabers && pm->ps->saber[1].Active())
	{
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->gent->client->ps.saberAnimLevel == SS_TAVION)
	{
		return LS_A_BACKSTAB;
	}
	if (pm->gent->client->ps.saberAnimLevel == SS_DESANN || pm->gent->client->ps.saberAnimLevel == SS_BLASTER || pm->gent->client->ps.saberAnimLevel == SS_STRONG)
	{
		if (pm->ps->saberMove == LS_READY || !Q_irand(0, 3))
		{
			return LS_A_BACKSTAB;
		}
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->ps->saberAnimLevel == FORCE_LEVEL_2 || pm->ps->saberAnimLevel == SS_DUAL)
	{
		//using medium attacks or dual sabers
		if (pm->ps->pm_flags & PMF_DUCKED)
		{
			return LS_A_BACK_CR;
		}
		return LS_A_BACK;
	}
	if (pm->ps->pm_flags & PMF_DUCKED)
	{
		return LS_A_BACK_CR;
	}
	return LS_A_BACKSTAB;
}
// --- Funktion PM_CheckEnemyInBack: bg_panimate.cpp:3095-3143
static qboolean PM_CheckEnemyInBack(const float back_check_dist)
{
	if (!pm->gent || !pm->gent->client)
	{
		return qfalse;
	}
	if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		&& !g_saberAutoAim->integer && pm->cmd.forwardmove >= 0)
	{
		//don't auto-backstab
		return qfalse;
	}
	if (pm->ps->groundEntityNum == ENTITYNUM_NONE)
	{
		//only when on ground
		return qfalse;
	}
	trace_t trace;
	vec3_t end, fwd;
	const vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };

	AngleVectors(fwd_angles, fwd, nullptr, nullptr);
	VectorMA(pm->ps->origin, -back_check_dist, fwd, end);

	pm->trace(&trace, pm->ps->origin, vec3_origin, vec3_origin, end, pm->ps->clientNum, CONTENTS_SOLID | CONTENTS_BODY,
		static_cast<EG2_Collision>(0), 0);
	if (trace.fraction < 1.0f && trace.entityNum < ENTITYNUM_WORLD)
	{
		gentity_t* traceEnt = &g_entities[trace.entityNum];
		if (traceEnt
			&& traceEnt->health > 0
			&& traceEnt->client
			&& traceEnt->client->playerTeam == pm->gent->client->enemyTeam
			&& traceEnt->client->ps.groundEntityNum != ENTITYNUM_NONE)
		{
			if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
			{
				//player
				if (pm->gent)
				{
					//set player enemy to traceEnt so he auto-aims at him
					pm->gent->enemy = traceEnt;
				}
			}
			return qtrue;
		}
	}
	return qfalse;
}
// --- Funktion PM_Can_Do_Kill_Lunge_back: bg_panimate.cpp:4203-4262
qboolean PM_Can_Do_Kill_Lunge_back(void)
{
	trace_t tr;
	vec3_t flatAng;
	vec3_t fwd, back{};
	const vec3_t trmins = { -15.0f, -15.0f, -8.0f };
	const vec3_t trmaxs = { 15.0f,  15.0f,  8.0f };

	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	const int clientNum = pm->ps->clientNum;

	// NPC cooldown check
	if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
	{
		gentity_t* ent = &g_entities[clientNum];
		if (!ent || !ent->NPC)
		{
			return qfalse;
		}

		// Cooldown
		if (!TIMER_Done(NPC, "noKata"))
		{
			return qfalse;
		}
	}

	VectorCopy(pm->ps->viewangles, flatAng);
	flatAng[PITCH] = 0;

	AngleVectors(flatAng, fwd, NULL, NULL);

	back[0] = pm->ps->origin[0] - fwd[0] * SPECIAL_ATTACK_DISTANCE;
	back[1] = pm->ps->origin[1] - fwd[1] * SPECIAL_ATTACK_DISTANCE;
	back[2] = pm->ps->origin[2] - fwd[2] * SPECIAL_ATTACK_DISTANCE;

	pm->trace(&tr, pm->ps->origin, trmins, trmaxs, back, pm->ps->clientNum,
		MASK_PLAYERSOLID, (EG2_Collision)0, 0);

	if (tr.fraction != 1.0f && tr.entityNum >= 0 && tr.entityNum < MAX_CLIENTS)
	{
		// Hit a client behind us â start cooldown for NPCs
		if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
		{
			gentity_t* ent = &g_entities[clientNum];
			if (ent && ent->NPC)
			{
				TIMER_Set(NPC, "noKata", Q_irand(6000, 12000));
			}
		}

		return qtrue;
	}

	return qfalse;
}
// --- Funktion PM_Can_Do_Kill_Lunge: bg_panimate.cpp:4141-4201
qboolean PM_Can_Do_Kill_Lunge(void)
{
	trace_t tr;
	vec3_t flatAng;
	vec3_t fwd, back = { 0 };
	const vec3_t trmins = { -15.0f, -15.0f, -8.0f };
	const vec3_t trmaxs = { 15.0f,  15.0f,  8.0f };

	if (!pm || !pm->ps)
	{
		return qfalse;
	}

	const int clientNum = pm->ps->clientNum;

	// If this is an NPC (entity numbers >= MAX_CLIENTS), check NPC cooldown field.
	if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
	{
		gentity_t* ent = &g_entities[clientNum];

		if (!ent || !ent->NPC)
		{
			return qfalse;
		}

		// Cooldown
		if (!TIMER_Done(NPC, "noKata"))
		{
			return qfalse;
		}
	}

	VectorCopy(pm->ps->viewangles, flatAng);
	flatAng[PITCH] = 0;

	AngleVectors(flatAng, fwd, NULL, NULL);

	back[0] = pm->ps->origin[0] + fwd[0] * SPECIAL_ATTACK_DISTANCE;
	back[1] = pm->ps->origin[1] + fwd[1] * SPECIAL_ATTACK_DISTANCE;
	back[2] = pm->ps->origin[2] + fwd[2] * SPECIAL_ATTACK_DISTANCE;

	pm->trace(&tr, pm->ps->origin, trmins, trmaxs, back, pm->ps->clientNum,
		MASK_PLAYERSOLID, (EG2_Collision)0, 0);

	if (tr.fraction != 1.0f && tr.entityNum >= 0 && tr.entityNum < MAX_CLIENTS)
	{
		// Hit a client â start cooldown for NPCs
		if (clientNum >= MAX_CLIENTS && clientNum < ENTITYNUM_MAX_NORMAL)
		{
			gentity_t* ent = &g_entities[clientNum];
			if (ent && ent->NPC)
			{
				TIMER_Set(NPC, "noKata", Q_irand(6000, 12000));
			}
		}

		return qtrue;
	}

	return qfalse;
}
// --- Funktion PM_CheckBackflipAttackMove: bg_panimate.cpp:4896-4971
qboolean PM_CheckBackflipAttackMove()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}

	//check to see if it's cancelled?
	if (pm->ps->saber[0].jumpAtkBackMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].jumpAtkBackMove == LS_NONE
				|| pm->ps->saber[1].jumpAtkBackMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkBackMove == LS_NONE)
		{
			if (pm->ps->saber[0].jumpAtkBackMove == LS_NONE
				|| pm->ps->saber[0].jumpAtkBackMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if (pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& pm->gent && !(pm->gent->flags & FL_LOCK_PLAYER_WEAPONS)
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250))
		//on ground or just jumped (if not player)
	{
		if (pm->cmd.forwardmove < 0 //moving backwards
			&& pm->ps->saberAnimLevel == SS_STAFF //using staff
			&& (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING)) //jumping
		{
			//jumping backwards and using staff
			if (!PM_SaberInTransitionAny(pm->ps->saberMove) //not going to/from/between an attack anim
				&& !PM_SaberInAttack(pm->ps->saberMove) //not in attack anim
				&& pm->ps->weaponTime <= 0 //not busy
				&& pm->cmd.buttons & BUTTON_ATTACK) //want to attack
			{
				//not already attacking
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->gent
						&& pm->gent->NPC
						&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT))
					{
						//acrobat or boss and higher can do this
						return qtrue;
					}
				}
				else
				{
					//player
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}
// --- Funktion PM_SaberJumpForwardAttackMove: bg_panimate.cpp:3910-3990
saberMoveName_t PM_SaberJumpForwardAttackMove()
{
	//see if we have an overridden (or cancelled) kata move
	if (pm->ps->saber[0].jumpAtkFwdMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkFwdMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkFwdMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove != LS_INVALID)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkFwdMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			return LS_NONE;
		}
	}

	if (!PM_Can_Do_Kill_Move())
	{
		return LS_NONE;
	}
	if (pm->ps->saberAnimLevel == SS_DUAL
		|| pm->ps->saberAnimLevel == SS_STAFF)
	{
		pm->cmd.upmove = 0; //no jump just yet

		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			if (Q_irand(0, 1))
			{
				return LS_JUMPATTACK_STAFF_LEFT;
			}
			return LS_JUMPATTACK_STAFF_RIGHT;
		}

		return LS_JUMPATTACK_DUAL;
	}
	vec3_t fwd_angles, jump_fwd;

	VectorCopy(pm->ps->viewangles, fwd_angles);
	fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
	AngleVectors(fwd_angles, jump_fwd, nullptr, nullptr);
	VectorScale(jump_fwd, 200, pm->ps->velocity);
	pm->ps->velocity[2] = 180;
	pm->ps->forceJumpZStart = pm->ps->origin[2]; //so we don't take damage if we land at same height
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

	//FIXME: NPCs yell?
	PM_AddEvent(EV_JUMP);

	if (g_SerenityJediEngineMode->integer == 2 && pm->gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
	{
		//short burst
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
	}
	else
	{
		//holding it
		G_SoundOnEnt(pm->gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
	}
	pm->cmd.upmove = 0;
	WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);

	return LS_A_JUMP_T__B_;
}
// --- Funktion PM_EnemyInFrontCloseRange: bg_pmove.cpp:17662-17743
static qboolean PM_EnemyInFrontCloseRange(void)
{
	gentity_t* self = pm->gent;

	if (!self || !self->client)
	{
		Com_Printf("PM_EnemyInFrontCloseRange: invalid self entity\n");
		return qfalse;
	}

	vec3_t start;
	VectorCopy(self->currentOrigin, start);
	start[2] += 24.0f; // NPC eye height

	// 300 units = close range
	const float range = 300.0f;

	// widen arc: trace forward, 45Â° left, 45Â° right
	const float arcDegrees = 45.0f;

	// angles to test
	float baseAngles[3];
	VectorCopy(self->client->ps.viewangles, baseAngles);

	float testAngles[3];

	// three directions: center, left, right
	const int numTests = 3;
	float yawOffsets[numTests] = { 0.0f, -arcDegrees, arcDegrees };

	for (int i = 0; i < numTests; i++)
	{
		VectorCopy(baseAngles, testAngles);
		testAngles[YAW] += yawOffsets[i];

		vec3_t forward, end;
		AngleVectors(testAngles, forward, NULL, NULL);
		VectorMA(start, range, forward, end);

		trace_t tr;

		gi.trace(
			&tr,
			start,
			vec3_origin,
			vec3_origin,
			end,
			self->s.number,
			MASK_SHOT,
			static_cast<EG2_Collision>(0),
			0
		);

		if (tr.entityNum < 0 || tr.entityNum >= ENTITYNUM_MAX_NORMAL)
		{
			continue;
		}

		gentity_t* hit = &g_entities[tr.entityNum];

		if (!hit || !hit->client)
		{
			continue;
		}

		if (hit->health <= 0)
		{
			continue;
		}

		// must be enemy
		if (hit->client->playerTeam == self->client->playerTeam)
		{
			continue;
		}

		// enemy detected in widened arc
		return qtrue;
	}

	return qfalse;
}
// --- Funktion PM_CheckStabDown: bg_panimate.cpp:3193-3303
static saberMoveName_t PM_CheckStabDown()
{
	if (!pm->gent || !pm->gent->enemy || !pm->gent->enemy->client)
	{
		return LS_NONE;
	}
	if (pm->ps->saber[0].saberFlags & SFL_NO_STABDOWN)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers
		&& pm->ps->saber[1].saberFlags & SFL_NO_STABDOWN)
	{
		return LS_NONE;
	}

	if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING)
	{
		return LS_NONE;
	}

	if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
	{
		//player
		if (G_TryingKataAttack(&pm->cmd)) //Holding focus
		{
			//want to try a special
			return LS_NONE;
		}
		//player
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE) //in air
		{
			//sorry must be on ground (or have just jumped)
			if (level.time - pm->ps->lastOnGround <= 50 && pm->ps->pm_flags & PMF_JUMPING)
			{
				//just jumped, it's okay
			}
			else
			{
				return LS_NONE;
			}
		}
		pm->ps->velocity[2] = 0;
		pm->cmd.upmove = 0;
	}
	else if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
	{
		//NPC
		if (pm->ps->groundEntityNum == ENTITYNUM_NONE) //in air
		{
			//sorry must be on ground (or have just jumped)
			if (level.time - pm->ps->lastOnGround <= 250 && pm->ps->pm_flags & PMF_JUMPING)
			{
				//just jumped, it's okay
			}
			else
			{
				return LS_NONE;
			}
		}
		if (!pm->gent->NPC)
		{
			//wtf???
			return LS_NONE;
		}
		if (!Jedi_StabDownWanted(pm->gent) // the AI went in for the stab on purpose (g_saberAIStabDown, item 367)
			&& Q_irand(0, RANK_CAPTAIN) > pm->gent->NPC->rank)
		{
			//lower ranks do this less often
			return LS_NONE;
		}
	}
	vec3_t enemy_dir, face_fwd;
	const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
	AngleVectors(facing_angles, face_fwd, nullptr, nullptr);
	VectorSubtract(pm->gent->enemy->currentOrigin, pm->ps->origin, enemy_dir);
	const float enemy_z_diff = enemy_dir[2];
	enemy_dir[2] = 0;
	const float enemy_h_dist = VectorNormalize(enemy_dir) - (pm->gent->maxs[0] + pm->gent->enemy->maxs[0]);
	const float dot = DotProduct(enemy_dir, face_fwd);

	if ( //(pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
		dot > 0.65f
		//&& enemyHDist >= 32 //was 48
		&& enemy_h_dist <= 164 //was 112
		&& PM_InKnockDownOnGround(&pm->gent->enemy->client->ps) //still on ground
		&& !PM_InGetUpNoRoll(&pm->gent->enemy->client->ps) //not getting up yet
		&& enemy_z_diff <= 20)
	{
		//guy is on the ground below me, do a top-down attack
		if (pm->gent->enemy->s.number >= MAX_CLIENTS
			|| !G_ControlledByPlayer(pm->gent->enemy))
		{
			//don't get up while I'm doing this
			//stop them from trying to get up for at least another 3 seconds
			TIMER_Set(pm->gent->enemy, "noGetUpStraight", 3000);
		}
		//pick the right anim
		if (pm->ps->saberAnimLevel == SS_DUAL
			|| pm->ps->dualSabers && pm->ps->saber[1].Active())
		{
			return LS_STABDOWN_DUAL;
		}
		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			return LS_STABDOWN_STAFF;
		}
		return LS_STABDOWN;
	}
	return LS_NONE;
}
// --- Funktion PM_SaberLungeAttackMove: bg_panimate.cpp:3538-3653
saberMoveName_t PM_SaberLungeAttackMove(const qboolean fallback_to_normal_lunge)
{
	vec3_t fwd_angles, jumpFwd;

	if (in_camera)
	{
		return LS_NONE; // don't do this in camera mode
	}

	WP_ForcePowerDrain(pm->gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
	//see if we have an overridden (or cancelled) lunge move
	if (pm->ps->saber[0].lungeAtkMove != LS_INVALID)
	{
		if (pm->ps->saber[0].lungeAtkMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].lungeAtkMove);
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].lungeAtkMove != LS_INVALID)
		{
			if (pm->ps->saber[1].lungeAtkMove != LS_NONE)
			{
				return static_cast<saberMoveName_t>(pm->ps->saber[1].lungeAtkMove);
			}
		}
	}
	//no overrides, cancelled?
	if (pm->ps->saber[0].lungeAtkMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].lungeAtkMove == LS_NONE)
		{
			return LS_NONE;
		}
	}

	//do normal checks
	if (!pm->ps->dualSabers && pm->gent->client->NPC_class == CLASS_ALORA && !Q_irand(0, 3))
	{
		//alora NPC
		return LS_SPINATTACK_ALORA;
	}

	switch (pm->ps->saberAnimLevel)
	{
	case SS_DUAL:
		return LS_SPINATTACK_DUAL;
		break;
	case SS_STAFF:
		return LS_SPINATTACK;
		break;
	case SS_TAVION:
		VectorCopy(pm->ps->viewangles, fwd_angles);
		fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwd_angles, jumpFwd, nullptr, nullptr);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 50;
		PM_AddEvent(EV_JUMP);

		if (pm->ps->forcePower < BLOCKPOINTS_KNOCKAWAY)
		{
			return LS_A_LUNGE;
		}
		else
		{
			return LS_PULL_ATTACK_STAB;
		}
		break;
	case SS_FAST:
		VectorCopy(pm->ps->viewangles, fwd_angles);
		fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
		//do the lunge
		AngleVectors(fwd_angles, jumpFwd, nullptr, nullptr);
		VectorScale(jumpFwd, 150, pm->ps->velocity);
		pm->ps->velocity[2] = 50;
		PM_AddEvent(EV_JUMP);
		return LS_A_LUNGE;
		break;
	case SS_STRONG:
	case SS_DESANN:
		if (fallback_to_normal_lunge)
		{
			VectorCopy(pm->ps->viewangles, fwd_angles);
			fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
			//do the lunge
			AngleVectors(fwd_angles, jumpFwd, nullptr, nullptr);
			VectorScale(jumpFwd, 150, pm->ps->velocity);
			pm->ps->velocity[2] = 50;
			PM_AddEvent(EV_JUMP);
			return LS_A_JUMP_T__B_;
		}
		break;
	case SS_BLASTER: // SS_BLASTER
		return LS_SPINATTACK;
	default: //normal lunge
		if (fallback_to_normal_lunge)
		{
			VectorCopy(pm->ps->viewangles, fwd_angles);
			fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
			//do the lunge
			AngleVectors(fwd_angles, jumpFwd, nullptr, nullptr);
			VectorScale(jumpFwd, 150, pm->ps->velocity);
			pm->ps->velocity[2] = 50;
			PM_AddEvent(EV_JUMP);
			return LS_A_LUNGE;
		}
		break;
	}
	return LS_NONE;
}
// --- Funktion PM_SaberFlipOverAttackMove: bg_panimate.cpp:4553-4672
saberMoveName_t PM_SaberFlipOverAttackMove()
{
	// ------------------------------------------------------------
	// 1) Check for explicit overrides on the saber(s)
	// ------------------------------------------------------------
	if (pm->ps->saber[0].jumpAtkFwdMove != LS_INVALID &&
		pm->ps->saber[0].jumpAtkFwdMove != LS_NONE)
	{
		return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkFwdMove);
	}

	if (pm->ps->dualSabers &&
		pm->ps->saber[1].jumpAtkFwdMove != LS_INVALID &&
		pm->ps->saber[1].jumpAtkFwdMove != LS_NONE)
	{
		return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkFwdMove);
	}

	// Cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
		return LS_NONE;

	if (pm->ps->dualSabers && pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		return LS_NONE;

	// ------------------------------------------------------------
	// 2) Kill-move eligibility
	// ------------------------------------------------------------
	if (!PM_Can_Do_Kill_Move())
		return LS_NONE;

	// Convenience pointer
	gentity_t* gent = pm->gent;
	qboolean hasClient = (gent && gent->client) ? qtrue : qfalse;

	// ------------------------------------------------------------
	// 3) Build jump direction
	// ------------------------------------------------------------
	vec3_t fwd_angles, jump_fwd;

	VectorCopy(pm->ps->viewangles, fwd_angles);
	fwd_angles[PITCH] = fwd_angles[ROLL] = 0;

	AngleVectors(fwd_angles, jump_fwd, nullptr, nullptr);

	VectorScale(jump_fwd, 150.0f, pm->ps->velocity);
	pm->ps->velocity[2] = 250.0f;

	// ------------------------------------------------------------
	// 4) Adjust jump height based on enemy height and Z difference
	// ------------------------------------------------------------
	if (pm->gent && pm->gent->enemy && pm->gent->enemy->inuse)
	{
		const float enemyHeight = pm->gent->enemy->maxs[2] - pm->gent->enemy->mins[2];
		pm->ps->velocity[2] *= enemyHeight / 64.0f;

		const float z_diff = pm->gent->enemy->currentOrigin[2] - pm->ps->origin[2];
		pm->ps->velocity[2] += z_diff * 1.5f;

		// Clamp
		if (z_diff <= 0.0f && pm->ps->velocity[2] < 200.0f)
			pm->ps->velocity[2] = 200.0f;
		else if (pm->ps->velocity[2] < 50.0f)
			pm->ps->velocity[2] = 50.0f;
		else if (pm->ps->velocity[2] > 400.0f)
			pm->ps->velocity[2] = 400.0f;
	}

	// ------------------------------------------------------------
	// 5) Apply jump flags and event
	// ------------------------------------------------------------
	pm->ps->forceJumpZStart = pm->ps->origin[2];
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

	PM_AddEvent(EV_JUMP);

	// ------------------------------------------------------------
	// 6) Play jump sound safely
	// ------------------------------------------------------------
	if (hasClient)
	{
		if (g_SerenityJediEngineMode->integer == 2 &&
			gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
		}
		else
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		}
	}

	pm->cmd.upmove = 0;

	// ------------------------------------------------------------
	// 7) Store starting yaw safely
	// ------------------------------------------------------------
	if (gent)
	{
		gent->angle = pm->ps->viewangles[YAW];
	}

	// ------------------------------------------------------------
	// 8) Drain force power safely
	// ------------------------------------------------------------
	if (gent)
	{
		WP_ForcePowerDrain(gent, FP_SABER_OFFENSE, SABER_ALT_ATTACK_POWER_FB);
	}

	// ------------------------------------------------------------
	// 9) Choose attack animation
	// ------------------------------------------------------------
	if (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_TAVION)
	{
		return LS_A_FLIP_STAB;
	}

	return LS_A_FLIP_SLASH;
}
// --- Funktion PM_CheckFlipOverAttackMove: bg_panimate.cpp:4674-4795
qboolean PM_CheckFlipOverAttackMove(const qboolean check_enemy)
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}
	//check to see if it's cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[1].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[0].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if ((pm->ps->saberAnimLevel == SS_MEDIUM //medium
		|| pm->ps->saberAnimLevel == SS_FAST
		|| pm->ps->saberAnimLevel == SS_TAVION) //tavion
		&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& !(pm->gent->flags & FL_LOCK_PLAYER_WEAPONS)
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250))	//on ground or just jumped
	{
		qboolean try_move = qfalse;
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			//NPC
			if (pm->cmd.upmove > 0 //want to jump
				|| pm->ps->pm_flags & PMF_JUMPING) //jumping
			{
				//flip over-forward down-attack
				if (pm->gent->NPC
					&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT)
					&& PM_NPCRandomDFAAllowed() // item 369: with g_saberAIDFA only when the AI chose it
					&& !Q_irand(0, 2)) //NPC who can do this, 33% chance
				{
					//only player or acrobat or boss and higher can do this
					try_move = qtrue;
				}
			}
		}
		else
		{
			//player
			if (G_TryingJumpForwardAttack(pm->gent, &pm->cmd)
				&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_FB)) //have enough power
			{
				if (!pm->cmd.rightmove)
				{
					if (pm->ps->legsAnim == BOTH_JUMP1
						|| pm->ps->legsAnim == BOTH_JUMP1_ANI
						|| pm->ps->legsAnim == BOTH_JUMP1_YODA
						|| pm->ps->legsAnim == BOTH_JUMP1_VADER
						|| pm->ps->legsAnim == BOTH_JUMP1_GALEN
						|| pm->ps->legsAnim == BOTH_JUMP1_MAUL
						|| pm->ps->legsAnim == BOTH_FORCEJUMP1
						|| pm->ps->legsAnim == BOTH_FORCEJUMP1_VADER
						|| pm->ps->legsAnim == BOTH_FORCEJUMP1_PAL
						|| pm->ps->legsAnim == BOTH_INAIR1
						|| pm->ps->legsAnim == BOTH_INAIR1_ANI
						|| pm->ps->legsAnim == BOTH_INAIR1_YODA
						|| pm->ps->legsAnim == BOTH_INAIR1_VADER
						|| pm->ps->legsAnim == BOTH_INAIR1_GALEN
						|| pm->ps->legsAnim == BOTH_INAIR1_MAUL
						|| pm->ps->legsAnim == BOTH_FORCEINAIR1
						|| (pm->ps->legsAnim == BOTH_GRAPPLE_PULL || pm->ps->legsAnim == BOTH_GRAPPLE_PULL_GALEN))
					{
						//in a non-flip forward jump
						try_move = qtrue;
					}
				}
			}
		}

		if (try_move)
		{
			if (!check_enemy)
			{
				//based just on command input
				return qtrue;
			}
			//based on presence of enemy
			if (pm->gent->enemy) //have an enemy
			{
				vec3_t fwd_angles = { 0, pm->ps->viewangles[YAW], 0 };
				if (pm->gent->enemy->health > 0
					&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
					&& pm->gent->enemy->maxs[2] > 12
					&& (!pm->gent->enemy->client || !PM_InKnockDownOnGround(&pm->gent->enemy->client->ps))
					&& DistanceSquared(pm->gent->currentOrigin, pm->gent->enemy->currentOrigin) < 10000
					&& InFront(pm->gent->enemy->currentOrigin, pm->gent->currentOrigin, fwd_angles, 0.3f))
				{
					//enemy must be alive, not low to ground, close and in front
					return qtrue;
				}
			}
			return qfalse;
		}
	}
	return qfalse;
}
// --- Funktion PM_NPC_Force_Leap_Attack: bg_panimate.cpp:3992-4137
saberMoveName_t PM_NPC_Force_Leap_Attack()
{
	vec3_t fwd_angles, jump_fwd;

	// ------------------------------------------------------------
	// 1) Check for explicit overrides on the saber(s)
	// ------------------------------------------------------------
	if (pm->ps->saber[0].jumpAtkFwdMove != LS_INVALID)
	{
		if (pm->ps->saber[0].jumpAtkFwdMove != LS_NONE)
		{
			return static_cast<saberMoveName_t>(pm->ps->saber[0].jumpAtkFwdMove);
		}
	}

	if (pm->ps->dualSabers &&
		pm->ps->saber[1].jumpAtkFwdMove != LS_INVALID &&
		pm->ps->saber[1].jumpAtkFwdMove != LS_NONE)
	{
		return static_cast<saberMoveName_t>(pm->ps->saber[1].jumpAtkFwdMove);
	}

	// No overrides, cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}
	if (pm->ps->dualSabers && pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
	{
		return LS_NONE;
	}

	// Convenience pointer
	gentity_t* gent = pm->gent;
	const qboolean hasClient = (gent && gent->client) ? qtrue : qfalse;

	// ------------------------------------------------------------
	// 2) Staff / dual styles: special jump attacks without actual jump impulse yet
	// ------------------------------------------------------------
	if (pm->ps->saberAnimLevel == SS_DUAL || pm->ps->saberAnimLevel == SS_STAFF)
	{
		pm->cmd.upmove = 0; // no jump impulse yet

		if (pm->ps->saberAnimLevel == SS_STAFF)
		{
			return Q_irand(0, 1) ? LS_JUMPATTACK_STAFF_LEFT : LS_JUMPATTACK_STAFF_RIGHT;
		}

		return LS_JUMPATTACK_DUAL;
	}

	// ------------------------------------------------------------
	// 3) Fast / Tavion / Medium styles: full force leap with target-aware Z
	// ------------------------------------------------------------
	if (pm->ps->saberAnimLevel == SS_FAST ||
		pm->ps->saberAnimLevel == SS_TAVION ||
		pm->ps->saberAnimLevel == SS_MEDIUM)
	{
		VectorCopy(pm->ps->viewangles, fwd_angles);
		fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
		AngleVectors(fwd_angles, jump_fwd, nullptr, nullptr);

		VectorScale(jump_fwd, 150.0f, pm->ps->velocity);
		pm->ps->velocity[2] = 250.0f;

		if (gent && gent->enemy && gent->enemy->inuse)
		{
			const float enemyHeight = gent->enemy->maxs[2] - gent->enemy->mins[2];
			pm->ps->velocity[2] *= enemyHeight / 64.0f;

			const float z_diff = gent->enemy->currentOrigin[2] - pm->ps->origin[2];
			pm->ps->velocity[2] += z_diff * 1.5f;

			if (z_diff <= 0.0f && pm->ps->velocity[2] < 200.0f)
				pm->ps->velocity[2] = 200.0f;
			else if (pm->ps->velocity[2] < 50.0f)
				pm->ps->velocity[2] = 50.0f;
			else if (pm->ps->velocity[2] > 400.0f)
				pm->ps->velocity[2] = 400.0f;
		}

		pm->ps->forceJumpZStart = pm->ps->origin[2]; // no fall damage if landing at same height
		pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

		PM_AddEvent(EV_JUMP);

		// Play jump sound safely
		if (hasClient)
		{
			if (gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
			{
				G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
			}
			else
			{
				G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
			}
		}

		pm->cmd.upmove = 0;

		if (gent)
		{
			gent->angle = pm->ps->viewangles[YAW]; // yaw at jump start
		}

		if (pm->ps->saberAnimLevel == SS_MEDIUM)
		{
			return LS_A_FLIP_SLASH;
		}
		else
		{
			return LS_A_FLIP_STAB;
		}
	}

	// ------------------------------------------------------------
	// 4) Other styles: simpler jump attack
	// ------------------------------------------------------------
	VectorCopy(pm->ps->viewangles, fwd_angles);
	fwd_angles[PITCH] = fwd_angles[ROLL] = 0;
	AngleVectors(fwd_angles, jump_fwd, nullptr, nullptr);

	VectorScale(jump_fwd, 150.0f, pm->ps->velocity);
	pm->ps->velocity[2] = 180.0f;

	pm->ps->forceJumpZStart = pm->ps->origin[2];
	pm->ps->pm_flags |= PMF_JUMPING | PMF_SLOW_MO_FALL;

	PM_AddEvent(EV_JUMP);

	if (hasClient)
	{
		if (gent->client->ps.forcePowerLevel[FP_LEVITATION] < FORCE_LEVEL_3)
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jumpsmall.mp3");
		}
		else
		{
			G_SoundOnEnt(gent, CHAN_BODY, "sound/weapons/force/jump.mp3");
		}
	}

	pm->cmd.upmove = 0;
	return LS_A_JUMP_T__B_;
}
// --- Funktion PM_AttackForEnemyPos: bg_panimate.cpp:3307-3519
saberMoveName_t PM_AttackForEnemyPos(const qboolean allow_fb, const qboolean allow_stab_down)
{
	saberMoveName_t auto_move = LS_INVALID;

	if (!pm->gent->enemy)
	{
		return LS_NONE;
	}

	vec3_t enemy_org, enemy_dir, face_fwd, face_right, face_up;
	const vec3_t facing_angles = { 0, pm->ps->viewangles[YAW], 0 };
	AngleVectors(facing_angles, face_fwd, face_right, face_up);
	//FIXME: predict enemy position?
	if (pm->gent->enemy->client)
	{
		//VectorCopy( pm->gent->enemy->currentOrigin, enemy_org );
		//HMM... using this will adjust for bbox size, so let's do that...
		vec3_t size;
		VectorSubtract(pm->gent->enemy->absmax, pm->gent->enemy->absmin, size);
		VectorMA(pm->gent->enemy->absmin, 0.5, size, enemy_org);

		VectorSubtract(pm->gent->enemy->client->renderInfo.eyePoint, pm->ps->origin, enemy_dir);
	}
	else
	{
		if (pm->gent->enemy->bmodel && VectorCompare(vec3_origin, pm->gent->enemy->currentOrigin))
		{
			//a brush model without an origin brush
			vec3_t size;
			VectorSubtract(pm->gent->enemy->absmax, pm->gent->enemy->absmin, size);
			VectorMA(pm->gent->enemy->absmin, 0.5, size, enemy_org);
		}
		else
		{
			VectorCopy(pm->gent->enemy->currentOrigin, enemy_org);
		}
		VectorSubtract(enemy_org, pm->ps->origin, enemy_dir);
	}
	const float enemy_z_diff = enemy_dir[2];
	const float enemy_dist = VectorNormalize(enemy_dir);
	const float dot = DotProduct(enemy_dir, face_fwd);
	if (dot > 0)
	{
		//enemy is in front
		if (allow_stab_down)
		{
			//okay to try this
			const saberMoveName_t stabDownMove = PM_CheckStabDown();
			if (stabDownMove != LS_NONE)
			{
				return stabDownMove;
			}
		}
		if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer())
			&& dot > 0.65f
			&& enemy_dist <= 64 && pm->gent->enemy->client
			&& (enemy_z_diff <= 20 || PM_InKnockDownOnGround(&pm->gent->enemy->client->ps) || PM_CrouchAnim(
				pm->gent->enemy->client->ps.legsAnim)))
		{
			//swing down at them
			return LS_A_T2B;
		}
		if (allow_fb)
		{
			//directly in front anim allowed
			if (!(pm->ps->saber[0].saberFlags & SFL_NO_BACK_ATTACK)
				&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_BACK_ATTACK)))
			{
				//okay to do backstabs with this saber
				if (enemy_dist > 200 || pm->gent->enemy->health <= 0)
				{
					//hmm, look in back for an enemy
					if (pm->ps->clientNum && !PM_ControlledByPlayer())
					{
						//player should never do this automatically
						if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
						{
							//only when on ground
							if (pm->gent && pm->gent->client && pm->gent->NPC && pm->gent->NPC->rank >= RANK_LT_JG &&
								Q_irand(0, pm->gent->NPC->rank) > RANK_ENSIGN)
							{
								//only fencers and higher can do this, higher rank does it more
								if (PM_CheckEnemyInBack(100))
								{
									return PM_PickBackStab();
								}
							}
						}
					}
				}
			}
			//this is the default only if they're *right* in front...
			if (pm->ps->clientNum && !PM_ControlledByPlayer()
				|| (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
				BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode)
			{
				//NPC or player not in 1st person
				if (PM_CheckFlipOverAttackMove(qtrue))
				{
					//enemy must be close and in front
					return PM_SaberFlipOverAttackMove();
				}
			}
			if (PM_CheckLungeAttackMove())
			{
				//NPC
				auto_move = PM_SaberLungeAttackMove(qtrue);
			}
			else
			{
				auto_move = LS_A_T2B;
			}
		}
		else
		{
			//pick a random one
			if (Q_irand(0, 1))
			{
				auto_move = LS_A_TR2BL;
			}
			else
			{
				auto_move = LS_A_TL2BR;
			}
		}
		const float dot_r = DotProduct(enemy_dir, face_right);
		if (dot_r > 0.35)
		{
			//enemy is to far right
			auto_move = LS_A_L2R;
		}
		else if (dot_r < -0.35)
		{
			//far left
			auto_move = LS_A_R2L;
		}
		else if (dot_r > 0.15)
		{
			//enemy is to near right
			auto_move = LS_A_TR2BL;
		}
		else if (dot_r < -0.15)
		{
			//near left
			auto_move = LS_A_TL2BR;
		}
		if (DotProduct(enemy_dir, face_up) > 0.5)
		{
			//enemy is above me
			if (auto_move == LS_A_TR2BL)
			{
				auto_move = LS_A_BL2TR;
			}
			else if (auto_move == LS_A_TL2BR)
			{
				auto_move = LS_A_BR2TL;
			}
		}
	}
	else if (allow_fb)
	{
		//back attack allowed
		if (!(pm->ps->saber[0].saberFlags & SFL_NO_BACK_ATTACK)
			&& (!pm->ps->dualSabers || !(pm->ps->saber[1].saberFlags & SFL_NO_BACK_ATTACK)))
		{
			//okay to do backstabs with this saber
			if (pm->ps->groundEntityNum != ENTITYNUM_NONE)
			{
				//only when on ground
				if (!pm->gent->enemy->client || pm->gent->enemy->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//enemy not a client or is a client and on ground
					if (dot < -0.75f
						&& enemy_dist < 128
						&& (pm->ps->saberAnimLevel == SS_FAST || pm->ps->saberAnimLevel == SS_STAFF || pm->gent->client
							&& (pm->gent->client->NPC_class == CLASS_TAVION || pm->gent->client->NPC_class == CLASS_YODA
								|| pm->gent->client->NPC_class == CLASS_GALEN || pm->gent->client->NPC_class ==
								CLASS_ALORA) && Q_irand(0, 2)))
					{
						//fast back-stab
						if (!(pm->ps->pm_flags & PMF_DUCKED) && pm->cmd.upmove >= 0)
						{
							//can't do it while ducked?
							if (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer() || pm->gent->NPC && pm->
								gent->NPC->rank >= RANK_LT_JG)
							{
								//only fencers and above can do this
								auto_move = LS_A_BACKSTAB;
							}
						}
					}
					else if (pm->ps->saberAnimLevel != SS_FAST && pm->ps->saberAnimLevel != SS_STAFF)
					{
						//higher level back spin-attacks
						if (pm->ps->clientNum && !PM_ControlledByPlayer() || (pm->ps->clientNum < MAX_CLIENTS ||
							PM_ControlledByPlayer()) && BG_AllowThirdPersonSpecialMove(pm->ps) && !cg.zoomMode)
						{
							if (pm->ps->pm_flags & PMF_DUCKED || pm->cmd.upmove < 0)
							{
								auto_move = LS_A_BACK_CR;
							}
							else
							{
								auto_move = LS_A_BACK;
							}
						}
					}
				}
			}
		}
	}
	return auto_move;
}
// --- Funktion PM_CheckLungeAttackMove: bg_panimate.cpp:3655-3908
qboolean PM_CheckLungeAttackMove()
{
	if (in_camera)
	{
		return qfalse; // don't do this in camera mode
	}
	//check to see if it's cancelled?
	if (pm->ps->saber[0].lungeAtkMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].lungeAtkMove == LS_NONE
				|| pm->ps->saber[1].lungeAtkMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].lungeAtkMove == LS_NONE)
		{
			if (pm->ps->saber[0].lungeAtkMove == LS_NONE
				|| pm->ps->saber[0].lungeAtkMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks
	if (pm->ps->saberAnimLevel == SS_FAST //fast
		|| pm->ps->saberAnimLevel == SS_MEDIUM
		|| pm->ps->saberAnimLevel == SS_STRONG
		|| pm->ps->saberAnimLevel == SS_DUAL //dual
		|| pm->ps->saberAnimLevel == SS_STAFF //staff
		|| pm->ps->saberAnimLevel == SS_DESANN
		|| pm->ps->saberAnimLevel == SS_BLASTER // SS_BLASTER
		|| pm->ps->saberAnimLevel == SS_TAVION
		|| pm->ps->dualSabers)
	{
		//alt+back+attack using fast, dual or staff attacks
		if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
		{
			//NPC
			if (pm->cmd.upmove < 0 || pm->ps->pm_flags & PMF_DUCKED)
			{
				//ducking
				if (pm->ps->legsAnim == BOTH_STAND2
					|| pm->ps->legsAnim == BOTH_STAND2_JKA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_JANGO
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_JANGO
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_JANGO
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_YODA
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_VADER
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_REY
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_DOOKU
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_ANI
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL
					|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_ANI
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_BEN
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_VADER
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_PAL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DOOKU
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MAUL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_LUKE
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MACE
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_KOTOR
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI3
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REN
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REY
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_CAL
					|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_GRIEV
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_ANI
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_VADER
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GALEN
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_LUKE
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GON
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_KOTOR
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI3
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REN
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REY
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_PAL
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_MAUL
					|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_BEN
					|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE
					|| (pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_GALEN || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_BDROID || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_JKA_MD)
					|| pm->ps->legsAnim == BOTH_SABERSTAFF_STANCE_BEN
					|| (pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_GALEN || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_MAUL || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_GRIEV || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_CAL || pm->ps->legsAnim == BOTH_SABERSTAFF_WALK_STANCE_BDROID)
					|| pm->ps->legsAnim == BOTH_SABERDUAL_STANCE
					|| (pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_GALEN || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_MAUL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_PAL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_CAL || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_DF2 || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || pm->ps->legsAnim == BOTH_SABERDUAL_STANCE_JKA_MD)
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_BEN
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_VADER
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MAUL
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MACE
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_OBI3
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_REN
					|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_YODA
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_ANI
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DOOKU
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_MACE
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DF2
					|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL
					|| level.time - pm->ps->lastStationary <= 500)
				{
					//standing or just stopped standing
					if (pm->gent
						&& pm->gent->NPC //NPC
						&& pm->gent->NPC->rank >= RANK_LT_JG //high rank
						&& (pm->gent->NPC->rank == RANK_LT_JG || Q_irand(-3, pm->gent->NPC->rank) >= RANK_LT_JG)
						//Q_irand( 0, pm->gent->NPC->rank ) >= RANK_LT_JG )
						&& !Q_irand(0, 3 - g_spskill->integer))
					{
						//only fencer and higher can do this
						if (pm->ps->saberAnimLevel == SS_DESANN || pm->ps->saberAnimLevel == SS_BLASTER) // SS_BLASTER
						{
							if (!Q_irand(0, 4))
							{
								return qtrue;
							}
						}
						else
						{
							return qtrue;
						}
					}
				}
			}
		}
		else
		{
			//player
			if (G_TryingLungeAttack(pm->gent, &pm->cmd)
				&& PM_Can_Do_Kill_Move())
				//have enough force power to pull it off
			{
				return qtrue;
			}
		}
	}

	return qfalse;
}
// --- Funktion PM_CheckJumpForwardAttackMove: bg_panimate.cpp:4264-4551
static qboolean PM_CheckJumpForwardAttackMove()
{
	if (pm->ps->clientNum < MAX_CLIENTS
		&& PM_InSecondaryStyle())
	{
		return qfalse;
	}

	//check to see if it's cancelled?
	if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE)
	{
		if (pm->ps->dualSabers)
		{
			if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[1].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
		else
		{
			return qfalse;
		}
	}
	if (pm->ps->dualSabers)
	{
		if (pm->ps->saber[1].jumpAtkFwdMove == LS_NONE)
		{
			if (pm->ps->saber[0].jumpAtkFwdMove == LS_NONE
				|| pm->ps->saber[0].jumpAtkFwdMove == LS_INVALID)
			{
				return qfalse;
			}
		}
	}
	//do normal checks

	if (pm->cmd.forwardmove > 0 //going forward
		&& pm->ps->forceRageRecoveryTime < pm->cmd.serverTime //not in a force Rage recovery period
		&& pm->ps->forcePowerLevel[FP_LEVITATION] > FORCE_LEVEL_1 //can force jump
		&& pm->gent && !(pm->gent->flags & FL_LOCK_PLAYER_WEAPONS)
		// yes this locked weapons check also includes force powers, if we need a separate check later I'll make one
		&& (pm->ps->groundEntityNum != ENTITYNUM_NONE || level.time - pm->ps->lastOnGround <= 250)
		//on ground or just jumped (if not player)
		)
	{
		if (pm->ps->saberAnimLevel == SS_DUAL
			|| pm->ps->saberAnimLevel == SS_STAFF)
		{
			//dual and staff
			if (!PM_SaberInTransitionAny(pm->ps->saberMove) //not going to/from/between an attack anim
				&& !PM_SaberInAttack(pm->ps->saberMove) //not in attack anim
				&& pm->ps->weaponTime <= 0 //not busy
				&& pm->cmd.buttons & BUTTON_ATTACK) //want to attack
			{
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING) //jumping NPC
					{
						if (pm->gent
							&& pm->gent->NPC
							&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT))
						{
							return qtrue;
						}
					}
				}
				else
				{
					//PLAYER
					if (G_TryingJumpForwardAttack(pm->gent, &pm->cmd)
						&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_FB))
						//have enough power to attack
					{
						return qtrue;
					}
				}
			}
		}
		//check strong
		else if (pm->ps->saberAnimLevel == SS_STRONG //strong style
			|| pm->ps->saberAnimLevel == SS_DESANN || pm->ps->saberAnimLevel == SS_BLASTER) //desann
		{
			if (!pm->ps->dualSabers)
			{
				//strong attack: jump-hack
				if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
				{
					//NPC
					if (pm->cmd.upmove > 0 || pm->ps->pm_flags & PMF_JUMPING) //NPC jumping
					{
						if (pm->gent
							&& pm->gent->NPC
							&& PM_NPCRandomDFAAllowed() // item 369: with g_saberAIDFA only when the AI chose it
							&& (pm->gent->NPC->rank == RANK_CREWMAN || pm->gent->NPC->rank >= RANK_LT))
						{
							//only acrobat or boss and higher can do this
							if (pm->ps->legsAnim == BOTH_STAND2
								|| pm->ps->legsAnim == BOTH_STAND2_JKA
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_JANGO
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_JANGO
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_JANGO
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_YODA
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_VADER
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_REY
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_DOOKU
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_ANI
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL
								|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_ANI
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_BEN
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_VADER
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_PAL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DOOKU
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MAUL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_LUKE
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_MACE
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_KOTOR
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_OBI3
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REN
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_REY
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_CAL
								|| pm->ps->legsAnim == BOTH_SABERFAST_STANCE_JKA_GRIEV
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_VADER
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GALEN
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_LUKE
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_GON
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_KOTOR
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_OBI3
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REN
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_REY
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_PAL
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_MAUL
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_ANI
								|| pm->ps->legsAnim == BOTH_SABERSLOW_STANCE_JKA_BEN
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_BEN
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_VADER
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MAUL
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_MACE
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_OBI3
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_REN
								|| pm->ps->legsAnim == BOTH_SABERTAVION_STANCE_JKA_YODA
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_ANI
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DOOKU
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_MACE
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_DF2
								|| pm->ps->legsAnim == BOTH_SABERDESANN_STANCE_JKA_CAL
								|| level.time - pm->ps->lastStationary <= 250)
							{
								//standing or just started moving
								if (pm->gent->client
									&& (pm->gent->client->NPC_class == CLASS_DESANN || pm->gent->client->NPC_class == CLASS_VADER))
								{
									if (!Q_irand(0, 1))
									{
										return qtrue;
									}
								}
								else
								{
									return qtrue;
								}
							}
						}
					}
				}
				else
				{
					//player
					if (G_TryingJumpForwardAttack(pm->gent, &pm->cmd)
						&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_FB))
					{
						return qtrue;
					}
				}
			}
		}
	}
	return qfalse;
}
// --- Funktion PM_SetAnimFinal: bg_panimate.cpp:6850-7307
void PM_SetAnimFinal(int* torso_anim, int* legs_anim,
	const int set_anim_parts, int anim, const int set_anim_flags,
	int* torso_anim_timer, int* legs_anim_timer,
	gentity_t* gent, int blend_time) // default blend_time=350
{
	// BASIC SETUP AND SAFETY CHECKING
	//=================================

	// If It Is A Busted Entity, Don't Do Anything Here.
	//---------------------------------------------------
	if (!gent || !gent->client)
	{
		return;
	}

	// Make Sure This Character Has Such An Anim And A Model
	//-------------------------------------------------------
	if (anim < 0 || anim >= MAX_ANIMATIONS || !ValidAnimFileIndex(gent->client->clientInfo.animFileIndex))
	{
#ifndef FINAL_BUILD
		if (g_AnimWarning->integer)
		{
			if (anim < 0 || anim >= MAX_ANIMATIONS)
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Invalid Anim Index (%d)!\n", anim);
			}
			else
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Invalid Anim File Index (%d)!\n", gent->client->clientInfo.animFileIndex);
			}
		}
#endif
		return;
	}

	// Get Global Time Properties
	//----------------------------
	float time_scale_mod = pm_get_time_scale_mod(gent);
	const int actual_time = cg.time ? cg.time : level.time;
	const animation_t* animations = level.knownAnimFileSets[gent->client->clientInfo.animFileIndex].animations;
	const animation_t& cur_anim = animations[anim];

	// Make Sure This Character Has Such An Anim And A Model
	//-------------------------------------------------------
	if (animations[anim].numFrames == 0)
	{
#ifndef FINAL_BUILD
		static int	LastAnimWarningNum = 0;
		if (LastAnimWarningNum != anim)
		{
			if ((cg_debugAnim.integer == 3) ||												// 3 = do everyone
				(cg_debugAnim.integer == 1 && gent->s.number == 0) ||							// 1 = only the player
				(cg_debugAnim.integer == 2 && gent->s.number != 0) ||							// 2 = only everyone else
				(cg_debugAnim.integer == 4 && gent->s.number != cg_debugAnimTarget.integer))	// 4 = specific entnum
			{
				gi.Printf(S_COLOR_RED"PM_SetAnimFinal: Anim %s does not exist in this model (%s)!\n", animTable[anim].name, gent->NPC_type);
			}
		}
		LastAnimWarningNum = anim;
#endif
		return;
	}

	// If It's Not A Ghoul 2 Model, Just Remember The Anims And Stop, Because Everything Beyond This Is Ghoul2
	//---------------------------------------------------------------------------------------------------------
	if (!gi.G2API_HaveWeGhoul2Models(gent->ghoul2))
	{
		if (set_anim_parts & SETANIM_TORSO)
		{
			*torso_anim = anim;
		}
		if (set_anim_parts & SETANIM_LEGS)
		{
			*legs_anim = anim;
		}
		return;
	}

	// Lower Offensive Skill Slows Down The Saber Start Attack Animations
	//--------------------------------------------------------------------

	PM_SaberStartTransAnim(gent->client->ps.saberAnimLevel, anim, &time_scale_mod, gent, gent->userInt3);

	// dying in water: the death anim plays 25% slower, then the body ragdolls and floats (DH 2026-10-25)
	extern qboolean BG_InDeathAnim(int anim);
	if (gent->health <= 0 && gent->waterlevel >= 2 && BG_InDeathAnim(anim))
	{
		time_scale_mod *= 0.75f;
	}

	// SETUP VALUES FOR INCOMMING ANIMATION
	//======================================
	const bool anim_foot_move = PM_WalkingAnim(anim) || PM_RunningAnim(anim) || anim == BOTH_CROUCH1WALK || anim ==
		BOTH_CROUCH1WALKBACK;
	const bool anim_holdless = (set_anim_flags & SETANIM_FLAG_HOLDLESS) != 0;
	const bool anim_hold = (set_anim_flags & SETANIM_FLAG_HOLD) != 0;
	const bool anim_restart = (set_anim_flags & SETANIM_FLAG_RESTART) != 0;
	const bool anim_override = (set_anim_flags & SETANIM_FLAG_OVERRIDE) != 0;
	const bool anim_sync = g_synchSplitAnims->integer != 0 && !anim_restart;
	float anim_current = -1.0f;
	float animSpeed = 50.0f / cur_anim.frameLerp * time_scale_mod;
	// animSpeed is 1.0 if the frameLerp (ms/frame) is 50 (20 fps).
	const float anim_fps = fabsf(cur_anim.frameLerp);
	const auto anim_dur_m_sec = static_cast<int>((cur_anim.numFrames - 1) * anim_fps / time_scale_mod);
	const int anim_hold_m_sec = anim_holdless && time_scale_mod == 1.0f
		? (anim_dur_m_sec > 1 ? anim_dur_m_sec - 1 : anim_fps)
		: anim_dur_m_sec;
	int anim_flags = cur_anim.loopFrames != -1 ? BONE_ANIM_OVERRIDE_LOOP : BONE_ANIM_OVERRIDE_FREEZE;
	int anim_start = cur_anim.firstFrame;
	int anim_end = cur_anim.firstFrame + animations[anim].numFrames;

	// If We Have A Blend Timer, Add The Blend Flag
	//----------------------------------------------
	if (blend_time > 0)
	{
		anim_flags |= BONE_ANIM_BLEND;
	}

	// If Animation Is Going Backwards, Swap Last And First Frames
	//-------------------------------------------------------------
	if (animSpeed < 0.0f)
	{
#ifndef FINAL_BUILD
		if (g_AnimWarning->integer == 1)
		{
			if (anim_flags & BONE_ANIM_OVERRIDE_LOOP)
			{
				gi.Printf(S_COLOR_YELLOW"PM_SetAnimFinal: WARNING: Anim (%s) looping backwards!\n", animTable[anim].name);
			}
		}
#endif

		const int temp = anim_end;
		anim_end = anim_start;
		anim_start = temp;
		blend_time = 0;
	}

	// If The Animation Is Walking Or Running, Attempt To Scale The Playback Speed To Match
	//--------------------------------------------------------------------------------------
	// Not for a stationary entity in a cutscene: there a walk/run anim is a scripted pose (e.g. JKO
	// cinematic27 sets BOTH_WALK1TALKCOMM1 with an infinite hold before Kyle starts walking), and scaling
	// by a resultspeed of 0 froze it at 1% speed for the whole hold, so he slid along in one frame.
	// In gameplay keep scaling at low speed: without it, an NPC whose speed flickers around 0 (a
	// stormtrooper about to attack) switched between full-speed and 1% playback every frame and stuttered.
	if (g_noFootSlide->integer
		&& anim_foot_move
		&& (gent->resultspeed >= 1.0f || !in_camera)
		&& animSpeed >= 0.0f
		&& gent->client->NPC_class != CLASS_HOWLER
		&& gent->client->NPC_class != CLASS_WAMPA
		&& gent->client->NPC_class != CLASS_GONK
		&& gent->client->NPC_class != CLASS_HOWLER
		&& gent->client->NPC_class != CLASS_MOUSE
		&& gent->client->NPC_class != CLASS_PROBE
		&& gent->client->NPC_class != CLASS_PROTOCOL
		&& gent->client->NPC_class != CLASS_R2D2
		&& gent->client->NPC_class != CLASS_R5D2
		&& gent->client->NPC_class != CLASS_SEEKER)
	{
		const bool walking = !!PM_WalkingAnim(anim);
		const bool has_dual = gent->client->ps.saberAnimLevel == SS_DUAL;
		const bool has_staff = gent->client->ps.saberAnimLevel == SS_STAFF;
		float move_speed_of_anim = 0.0f; //g_noFootSlideRunScale->value;

		if (anim == BOTH_CROUCH1WALK || anim == BOTH_CROUCH1WALKBACK)
		{
			move_speed_of_anim = 75.0f;
		}
		else
		{
			if (gent->client->NPC_class == CLASS_HAZARD_TROOPER)
			{
				move_speed_of_anim = 50.0f;
			}
			else if (gent->client->NPC_class == CLASS_RANCOR)
			{
				move_speed_of_anim = 173.0f;
			}
			else
			{
				if (walking)
				{
					if (has_dual || has_staff)
					{
						move_speed_of_anim = 100.0f;
					}
					else
					{
						move_speed_of_anim = 50.0f; // g_noFootSlideWalkScale->value;
					}
				}
				else
				{
					if (has_staff)
					{
						move_speed_of_anim = 250.0f;
					}
					else
					{
						move_speed_of_anim = 150.0f;
					}
				}
			}
		}

		animSpeed *= gent->resultspeed / move_speed_of_anim;
		if (animSpeed < 0.01f)
		{
			animSpeed = 0.01f;
		}

		// Make Sure Not To Play Too Fast An Anim
		//----------------------------------------
		const float max_playback_speed = 1.5f * time_scale_mod;
		if (animSpeed > max_playback_speed)
		{
			animSpeed = max_playback_speed;
		}
	}

	// GET VALUES FOR EXISTING BODY ANIMATION
	//==========================================
	float body_speed = 0.0f;
	float body_current = 0.0f;
	int body_start = 0;
	int body_end = 0;
	int body_flags = 0;
	const int body_anim = *legs_anim;
	const int body_bone = gent->rootBone;
	const bool body_timer_on = *legs_anim_timer > 0 || *legs_anim_timer == -1;
	bool body_play = set_anim_parts & SETANIM_LEGS && body_bone != -1 && (anim_override || !body_timer_on);
	const bool body_animating = !!gi.G2API_GetBoneAnimIndex(&gent->ghoul2[gent->playerModel], body_bone, actual_time,
		&body_current, &body_start, &body_end, &body_flags,
		&body_speed,
		nullptr);
	const bool body_on_anim_now = body_animating && body_anim == anim && body_start == anim_start && body_end ==
		anim_end;
	bool body_match_tors_frame = false;

	// GET VALUES FOR EXISTING TORSO ANIMATION
	//===========================================
	float tors_speed = 0.0f;
	float tors_current = 0.0f;
	int tors_start = 0;
	int tors_end = 0;
	int tors_flags = 0;
	const int tors_anim = *torso_anim;
	const int tors_bone = gent->lowerLumbarBone;
	const bool tors_timer_on = *torso_anim_timer > 0 || *torso_anim_timer == -1;
	bool tors_play = gent->client->NPC_class != CLASS_RANCOR && set_anim_parts & SETANIM_TORSO && tors_bone != -1 && (
		anim_override || !tors_timer_on);
	// Dark Stasis: the cast throw owns the torso until it is over, nothing cuts it short (2026-10-27, DH)
	if (tors_play && tors_anim == BOTH_FORCE_REPULSE && anim != BOTH_FORCE_REPULSE && *torso_anim_timer > 0
		&& gent->client->ps.forcePowersActive & 1 << FP_DARK_STASIS && gent->health > 0)
	{
		tors_play = false;
	}
	const bool tors_animating = !!gi.G2API_GetBoneAnimIndex(&gent->ghoul2[gent->playerModel], tors_bone, actual_time,
		&tors_current, &tors_start, &tors_end, &tors_flags,
		&tors_speed,
		nullptr);
	const bool tors_on_anim_now = tors_animating && tors_anim == anim && tors_start == anim_start && tors_end ==
		anim_end;
	bool tors_match_body_frame = false;

	// APPLY SYNC TO TORSO
	//=====================
	if (anim_sync && tors_play && !body_play && body_on_anim_now && (!tors_on_anim_now || tors_current != body_current))
	{
		tors_match_body_frame = true;
		anim_current = body_current;
	}
	if (anim_sync && body_play && !tors_play && tors_on_anim_now && (!body_on_anim_now || body_current != tors_current))
	{
		body_match_tors_frame = true;
		anim_current = tors_current;
	}

	// If Already Doing These Exact Parameters, Then Don't Play
	//----------------------------------------------------------
	if (!anim_restart)
	{
		tors_play &= !(tors_on_anim_now && PM_AnimSpeedUnchanged(tors_speed, animSpeed) && !tors_match_body_frame);
		body_play &= !(body_on_anim_now && PM_AnimSpeedUnchanged(body_speed, animSpeed) && !body_match_tors_frame);
	}

#ifndef FINAL_BUILD
	if ((cg_debugAnim.integer == 3) ||												// 3 = do everyone
		(cg_debugAnim.integer == 1 && gent->s.number == 0) ||							// 1 = only the player
		(cg_debugAnim.integer == 2 && gent->s.number != 0) ||							// 2 = only everyone else
		(cg_debugAnim.integer == 4 && gent->s.number != cg_debugAnimTarget.integer) 	// 4 = specific entnum
		)
	{
		if (body_play || tors_play)
		{
			char* entName = gent->targetname;
			char* location;

			// Select Entity Name
			//--------------------
			if (!entName || !entName[0])
			{
				entName = gent->NPC_targetname;
			}
			if (!entName || !entName[0])
			{
				entName = gent->NPC_type;
			}
			if (!entName || !entName[0])
			{
				entName = gent->classname;
			}
			if (!entName || !entName[0])
			{
				entName = "UNKNOWN";
			}

			// Select Play Location
			//----------------------
			if (body_play && tors_play)
			{
				location = "BOTH ";
			}
			else if (body_play)
			{
				location = "LEGS ";
			}
			else
			{
				location = "TORSO";
			}

			// Print It!
			//-----------
			Com_Printf("[%10d] ent[%3d-%18s] %s anim[%3d] - %s\n",
				actual_time,
				gent->s.number,
				entName,
				location,
				anim,
				animTable[anim].name);
		}
	}
#endif

#ifdef _DEBUG
	// d_animLog 1 (Debug builds only, 2026-11-03): the anims the player (and entity d_animLogEnt) start on the legs /
	// torso, in the same lines as MP's d_animLog (bg_panimate.c BG_AnimLog), to compare SP and MP. No gameplay change.
	if (d_animLog && d_animLog->integer && (body_play || tors_play)
		&& (gent->s.number == 0 || gent->s.number == d_animLogEnt->integer) && anim >= 0 && anim < MAX_ANIMATIONS)
	{
		Com_Printf("ANIMLOG %8d ent %3d %-5s %4d %s\n", actual_time, gent->s.number,
			body_play && tors_play ? "BOTH" : body_play ? "LEGS" : "TORSO", anim, animTable[anim].name);
	}
#endif

	// PLAY ON THE TORSO
	//========================
	if (tors_play)
	{
		*torso_anim = anim;
		const float old_anim_current = anim_current;
		if (anim_current != body_current && tors_on_anim_now && !anim_restart && !tors_match_body_frame)
		{
			anim_current = tors_current;
		}

		if (gent->client->ps.forceUpperAnimSpeed)
		{
			animSpeed *= gent->client->ps.forceUpperAnimSpeed;
		}

		gi.G2API_SetAnimIndex(&gent->ghoul2[gent->playerModel],
			G_AnimGLAOffset(gent->client->clientInfo.animFileIndex, cur_anim.glaIndex)); // item 355
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], tors_bone,
			anim_start,
			anim_end,
			tors_on_anim_now && !anim_restart ? anim_flags & ~BONE_ANIM_BLEND : anim_flags,
			animSpeed,
			actual_time,
			anim_current,
			blend_time);

		if (gent->motionBone != -1)
		{
			gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], gent->motionBone,
				anim_start,
				anim_end,
				tors_on_anim_now && !anim_restart ? anim_flags & ~BONE_ANIM_BLEND : anim_flags,
				animSpeed,
				actual_time,
				anim_current,
				blend_time);
		}

		anim_current = old_anim_current;

		// If This Animation Is To Be Locked And Held, Calculate The Duration And Set The Timer
		//--------------------------------------------------------------------------------------
		if (anim_hold || anim_holdless)
		{
			PM_SetTorsoAnimTimer(gent, torso_anim_timer, anim_hold_m_sec);
		}
	}

	// PLAY ON THE WHOLE BODY
	//========================
	if (body_play)
	{
		*legs_anim = anim;

		if (body_on_anim_now && !anim_restart && !body_match_tors_frame)
		{
			anim_current = body_current;
		}
		// 2026-11-15 (DH): going from one walk / run cycle to another keeps the step it was at. A new cycle always
		// started on its first frame, so when walk and run swapped every few frames (holding walk on a controller)
		// the legs restarted over and over and stood frozen while the character moved: C-3PO from the character menu.
		else if (!anim_restart && !body_match_tors_frame && body_animating && anim_foot_move && cur_anim.loopFrames != -1
			&& body_anim != anim && (PM_WalkingAnim(body_anim) || PM_RunningAnim(body_anim))
			&& body_end - body_start > 1 && anim_end - anim_start > 1)
		{
			float cycle = (body_current - static_cast<float>(body_start)) / static_cast<float>(body_end - body_start);
			if (cycle < 0.0f || cycle >= 1.0f)
			{
				cycle = 0.0f;
			}
			anim_current = static_cast<float>(anim_start) + cycle * static_cast<float>(anim_end - anim_start);
		}

		if (gent->client->ps.forceLowerAnimSpeed)
		{
			animSpeed *= gent->client->ps.forceLowerAnimSpeed;
		}

		gi.G2API_SetAnimIndex(&gent->ghoul2[gent->playerModel],
			G_AnimGLAOffset(gent->client->clientInfo.animFileIndex, cur_anim.glaIndex)); // item 355
		gi.G2API_SetBoneAnimIndex(&gent->ghoul2[gent->playerModel], body_bone,
			anim_start,
			anim_end,
			body_on_anim_now && !anim_restart ? anim_flags & ~BONE_ANIM_BLEND : anim_flags,
			animSpeed,
			actual_time,
			anim_current,
			blend_time);

		// If This Animation Is To Be Locked And Held, Calculate The Duration And Set The Timer
		//--------------------------------------------------------------------------------------
		if (anim_hold || anim_holdless)
		{
			PM_SetLegsAnimTimer(gent, legs_anim_timer, anim_hold_m_sec);
		}
	}

	// PRINT SOME DEBUG TEXT OF EXISTING VALUES
	//==========================================
}
// --- Funktion BG_AllowThirdPersonSpecialMove: bg_pmove.cpp:324-327
qboolean BG_AllowThirdPersonSpecialMove(const playerState_t* ps)
{
	return static_cast<qboolean>((cg.renderingThirdPerson || cg_trueguns.integer || ps->weapon == WP_SABER || ps->weapon == WP_MELEE) && !cg.zoomMode);
}
// --- Funktion PM_AnimSpeedUnchanged: bg_panimate.cpp:6824-6831
static bool PM_AnimSpeedUnchanged(const float playing, const float wanted)
{
	if (playing == wanted)
	{
		return true;
	}
	return fabsf(playing - wanted) <= 0.05f * fabsf(wanted);
}
// --- Funktion PM_SmartDFAOn: bg_panimate.cpp:4802-4813
static qboolean PM_SmartDFAOn()
{
	if (!g_saberAIDFA || !g_saberAIDFA->integer)
	{
		return qfalse;
	}
	if (g_SerenityJediEngineMode->integer != 2)
	{//MD 9: Serenity mode 2 only
		return qfalse;
	}
	return qtrue;
}
// --- Funktion PM_Can_Do_Kill_Move: bg_pmove.cpp:26470-26484
qboolean PM_Can_Do_Kill_Move()
{
	const qboolean isPlayer = (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) ? qtrue : qfalse;

	if (!pm->ps->saberInFlight //not throwing saber
		&& pm->cmd.buttons & BUTTON_ATTACK //pressing attack
		&& pm->cmd.forwardmove >= 0 //not moving back (used to be !pm->cmd.forwardmove)
		&& !pm->cmd.rightmove //not moving r/l
		&& !in_camera //not in camera mode
		&& G_EnoughPowerForSpecialMove(pm->ps->forcePower, SABER_ALT_ATTACK_POWER_FB, qtrue, isPlayer)) // have enough power
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion InFront: NPC_senses.cpp:118-133
qboolean InFront(vec3_t spot, vec3_t from, vec3_t fromAngles, const float threshHold)
{
	vec3_t dir, forward, angles;

	VectorSubtract(spot, from, dir);
	dir[2] = 0;
	VectorNormalize(dir);

	VectorCopy(fromAngles, angles);
	angles[0] = 0;
	AngleVectors(angles, forward, nullptr, nullptr);

	const float dot = DotProduct(dir, forward);

	return static_cast<qboolean>(dot > threshHold);
}
// --- Funktion PM_SaberInTransitionAny: bg_panimate.cpp:2291-2306
qboolean PM_SaberInTransitionAny(const int move)
{
	if (PM_SaberInStart(move))
	{
		return qtrue;
	}
	if (PM_SaberInTransition(move))
	{
		return qtrue;
	}
	if (PM_SaberInReturn(move))
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion pm_get_time_scale_mod: bg_panimate.cpp:6789-6813
float pm_get_time_scale_mod(const gentity_t* gent)
{
	if (g_timescale->value)
	{
		if (!MatrixMode
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_START
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_ATTACK
			&& gent->client->ps.legsAnim != BOTH_FORCELONGLEAP_LAND
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_START
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_ATTACK
			&& gent->client->ps.legsAnim != BOTH_FORCEJUMPDASH_LAND)
		{
			if (gent && gent->s.clientNum == 0 && !player_locked && !PlayerAffectedByStasis() && gent->client->ps.
				forcePowersActive & 1 << FP_SPEED)
			{
				return 1.0 / g_timescale->value;
			}
			if (gent && gent->client && gent->client->ps.forcePowersActive & 1 << FP_SPEED)
			{
				return 1.0 / g_timescale->value;
			}
		}
	}
	return 1.0f;
}
// --- Funktion G_TryingKataAttack: wp_saber.cpp:7622-7649
qboolean G_TryingKataAttack(const usercmd_t* cmd)
{
	if (g_saberNewControlScheme->integer)
	{
		//use the new control scheme: force focus button
		if (cmd->buttons & BUTTON_FORCE_FOCUS)
		{
			return qtrue;
		}
		return qfalse;
	}
	//if ( self && self->client )
	//use the old control scheme
	if (cmd->buttons & BUTTON_ALT_ATTACK)
	{
		//pressing alt-attack
		//if ( !(self->client->ps.pm_flags&PMF_ALT_ATTACK_HELD) )
		{
			//haven't been holding alt-attack
			if (cmd->buttons & BUTTON_ATTACK)
			{
				//pressing attack
				return qtrue;
			}
		}
	}
	return qfalse;
}
// --- Funktion PM_CrouchAnim: bg_pmove.cpp:9979-10006
qboolean PM_CrouchAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SIT1: //# Normal chair sit.
	case BOTH_SIT2: //# Lotus position.
	case BOTH_SIT3: //# Sitting in tired position: elbows on knees
	case BOTH_CROUCH1: //# Transition from standing to crouch
	case BOTH_CROUCH1IDLE: //# Crouching idle
	case BOTH_CROUCH1WALK: //# Walking while crouched
	case BOTH_CROUCH1WALKBACK: //# Walking while crouched
	case BOTH_CROUCH2: //# Transition from standing to crouch
	case BOTH_CROUCH2TOSTAND1: //# going from crouch2 to stand1
	case BOTH_CROUCH3: //# Desann crouching down to Kyle (cin 9)
	case BOTH_KNEES1: //# Tavion on her knees
	case BOTH_CROUCHATTACKBACK1: //FIXME: not if in middle of anim?
	case BOTH_ROLL_STAB:
	case BOTH_STAND_TO_KNEEL:
	case BOTH_KNEEL_TO_STAND:
	case BOTH_TURNCROUCH1:
	case BOTH_CROUCH4:
	case BOTH_KNEES2: //# Tavion on her knees looking down
	case BOTH_KNEES2TO1: //# Transition of KNEES2 to KNEES1
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InGetUpNoRoll: bg_pmove.cpp:8511-8538
qboolean PM_InGetUpNoRoll(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_GETUP1:
	case BOTH_GETUP2:
	case BOTH_GETUP3:
	case BOTH_GETUP4:
	case BOTH_GETUP5:
	case BOTH_GETUP_CROUCH_F1:
	case BOTH_GETUP_CROUCH_B1:
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
		if (ps->legsAnimTimer)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_InForceGetUp: bg_pmove.cpp:8450-8478
qboolean PM_InForceGetUp(const playerState_t* ps)
{
	switch (ps->legsAnim)
	{
	case BOTH_FORCE_GETUP_F1:
	case BOTH_FORCE_GETUP_F2:
	case BOTH_FORCE_GETUP_B1:
	case BOTH_FORCE_GETUP_B2:
	case BOTH_FORCE_GETUP_B3:
	case BOTH_FORCE_GETUP_B4:
	case BOTH_FORCE_GETUP_B5:
	case BOTH_FORCE_GETUP_B6:
	case BOTH_GETUP_BROLL_B:
	case BOTH_GETUP_BROLL_F:
	case BOTH_GETUP_BROLL_L:
	case BOTH_GETUP_BROLL_R:
	case BOTH_GETUP_FROLL_B:
	case BOTH_GETUP_FROLL_F:
	case BOTH_GETUP_FROLL_L:
	case BOTH_GETUP_FROLL_R:
		if (ps->legsAnimTimer)
		{
			return qtrue;
		}
		break;
	default:;
	}
	return qfalse;
}
// --- Funktion G_TryingLungeAttack: wp_saber.cpp:7832-7867
qboolean G_TryingLungeAttack(const gentity_t* self, const usercmd_t* cmd)
{
	if (in_camera)
	{
		return qfalse; // don't do this in camera mode
	}
	if (g_saberNewControlScheme->integer)
	{
		//use the new control scheme: force focus button
		if (cmd->buttons & BUTTON_FORCE_FOCUS)
		{
			return qtrue;
		}
		return qfalse;
	}
	//use the old control scheme
	if (cmd->buttons & BUTTON_ATTACK)
	{
		//pressing attack
		if (cmd->upmove < 0)
		{
			//pressing crouch
			return qtrue;
		}
		if (self && self->client)
		{
			//just un ducked?
			if (self->client->ps.pm_flags & PMF_DUCKED)
			{
				//just un ducking
				return qtrue;
			}
		}
	}
	return qfalse;
}
// --- Funktion G_TryingJumpForwardAttack: wp_saber.cpp:7792-7830
qboolean G_TryingJumpForwardAttack(const gentity_t* self, const usercmd_t* cmd)
{
	if (g_saberNewControlScheme->integer)
	{
		//use the new control scheme: force focus button
		if (cmd->buttons & BUTTON_FORCE_FOCUS)
		{
			return qtrue;
		}
		return qfalse;
	}
	//use the old control scheme
	if (cmd->buttons & BUTTON_ATTACK)
	{
		//pressing attack
		if (cmd->forwardmove > 0)
		{
			//moving forward
			if (self && self->client)
			{
				if (cmd->upmove > 0
					&& self->client->ps.groundEntityNum != ENTITYNUM_NONE)
				{
					//pressing jump
					return qtrue;
				}
				//no slop on forward jumps - must be precise!
				if (self->client->ps.groundEntityNum == ENTITYNUM_NONE
					&& level.time - self->client->ps.lastOnGround <= 50
					&& self->client->ps.pm_flags & PMF_JUMPING) //jumping
				{
					//just jumped this or last frame
					return qtrue;
				}
			}
		}
	}
	return qfalse;
}
// --- Funktion PM_WalkingAnim: bg_pmove.cpp:10434-10530
qboolean PM_WalkingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_WALK1: //# Normal walk
	case BOTH_WALK1_YODA:
	case BOTH_WALK1_MDA:
	case BOTH_WALK1_MDA_PAL:
	case BOTH_WALK1_MDA_BDROID:
	case BOTH_WALK1_VADER:
	case BOTH_WALK1_GALEN:
	case BOTH_WALK1_OBI3:
	case BOTH_WALK1_REN:
	case BOTH_WALK1_REY:
	case BOTH_WALK1_JANGO:
	case BOTH_WALK1_BDROID:
	case BOTH_WALK1_CAL:
	case BOTH_WALK1_GRIEV:
	case BOTH_WALK1_PAL:
	case BOTH_WALK1_DOOKU:
	case BOTH_WALK1_MAUL:
	case BOTH_WALK2: //# Normal walk with saber
	case BOTH_WALK2_VADER:
	case BOTH_WALK2_GALEN:
	case BOTH_WALK2_OBI3:
	case BOTH_WALK2_REN:
	case BOTH_WALK2_REY:
	case BOTH_WALK2_JANGO:
	case BOTH_WALK2_BDROID:
	case BOTH_WALK2_CAL:
	case BOTH_WALK2_GRIEV:
	case BOTH_WALK2_PAL:
	case BOTH_WALK2_DOOKU:
	case BOTH_WALK2_MAUL:
	case BOTH_WALK2_YODA:
	case BOTH_WALK_STAFF:
	case BOTH_WALK_STAFF_AMD: //# Normal walk with staff
	case BOTH_WALK_STAFF_BEN: //# Normal walk with staff
	case BOTH_WALK_STAFF_PAL:
	case BOTH_WALK_STAFF_MAUL:
	case BOTH_WALK_DUAL:
	case BOTH_WALK_DUAL_AMD: //# Normal walk with staff
	case BOTH_WALK5: //# Tavion taunting Kyle (cin 22)
	case BOTH_WALK6: //# Slow walk for Luke (cin 12)
	case BOTH_WALK7: //# Fast walk
	case BOTH_WALKBACK1: //# Walk1 backwards
	case BOTH_WALKBACK1_VADER:
	case BOTH_WALKBACK1_GRIEV:
	case BOTH_WALKBACK2: //# Walk2 backwards
	case BOTH_WALKBACK2_YODA: //# Walk2 backwards with yoda
	case BOTH_WALKBACK2_GRIEV:
	case BOTH_WALKBACK_STAFF: //# Walk backwards with staff
	case BOTH_WALKBACK_STAFF_MAUL:
	case BOTH_WALKBACK_DUAL: //# Walk backwards with dual
	case BOTH_WALKBACK_DUAL_GALEN:
	case BOTH_WALKBACK_DUAL_MAUL:
	case BOTH_MENUIDLE1: //# Walk backwards with dual
	case BOTH_WALK1_STICK: //# Normal yoda walk
	case BOTH_WALK1_STICK_YODA:
		//
	case BOTH_WALKBACK_PISTOL:
	case BOTH_WALKBACK_BLASTER:
	case BOTH_WALKBACK_HEAVY:
	case BOTH_WALKBACK_GRENADE:
	case BOTH_WALKBACK_DUALPISTOL:
		//
	case BOTH_WALK_BAZOOKA:
	case BOTH_WALK_BAZOOKA_BDROID:
	case BOTH_WALK_BLASTER:
	case BOTH_WALK_BLASTER_BDROID:
	case BOTH_WALK_DOUBLE_PISTOL:
	case BOTH_WALK_DOUBLE_PISTOL_BDROID:
	case BOTH_WALK_GRENADE:
	case BOTH_WALK_GRENADE_BDROID:
	case BOTH_WALK_HEAVY:
	case BOTH_WALK_HEAVY_BDROID:
	case BOTH_WALK_MINIGUN:
	case BOTH_WALK_MINIGUN_BDROID:
	case BOTH_WALK_PISTOL:
	case BOTH_WALK_PISTOL_BDROID:
		//////////////////////////////////////////
			// ANAKIN
	case BOTH_WALK1_ANI:
	case BOTH_WALK2_ANI:
	case BOTH_WALK_DUAL_ANI:
	case BOTH_WALK_DUAL_GALEN:
	case BOTH_WALK_DUAL_BDROID:
	case BOTH_WALK_DUAL_MAUL:
		//////////////////////////////////////////
			// BENKENOBI
	case BOTH_WALK1_BEN:
	case BOTH_WALK2_BEN:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_AnimLength: bg_panimate.cpp:6336-6345
int PM_AnimLength(const int index, const animNumber_t anim)
{
	if (!ValidAnimFileIndex(index) || static_cast<int>(anim) < 0 || anim >= MAX_ANIMATIONS)
	{
		return 0;
	}

	return level.knownAnimFileSets[index].animations[anim].numFrames * abs(
		level.knownAnimFileSets[index].animations[anim].frameLerp);
}
// --- Funktion PM_SaberStartTransAnim: bg_panimate.cpp:6438-6783
void PM_SaberStartTransAnim(const int saberAnimLevel,
	const int anim_in,
	float* animSpeed,
	const gentity_t* gent,
	const int fatigued)
{
	// Wall-run (Fallen Order style): the run lasts as long as its animation, so it plays slower and longer (in MP the
	// server timers and every client's playback both come through here, so they stay the same)
	if (anim_in == BOTH_WALL_RUN_LEFT || anim_in == BOTH_WALL_RUN_RIGHT)
	{
		*animSpeed *= WALL_RUN_ANIM_SCALE;
		return;
	}
	const int anim = PM_StyleSaberAnimToBase(anim_in); // character overridden anims get the base anim's speed
	// SS_BLASTER (Kyle): its top-to-bottom attack is BOTH_PULL_IMPALE_STAB, which holds the stab pose a long time; it
	// plays faster (item 318). No return: the saber speeds below still apply.
	if (anim == BOTH_PULL_IMPALE_STAB && saberAnimLevel == SS_BLASTER)
	{
		*animSpeed *= SABERBLASTER_IMPALE_STAB_SPEED;
	}
	char buf[128];

	// Read global saber animation speed multiplier
	gi.Cvar_VariableStringBuffer("g_saberAnimSpeed", buf, sizeof buf);
	const float saberanimscale = atof(buf);

	// Only sabers use this system
	if (!gent || !gent->client || gent->client->ps.weapon != WP_SABER)
	{
		return;
	}

	// Riposte (mode 2, g_saberPerfectParry, 2026-11-09, as SJE): the riposte swing after a perfect parry plays 15%
	// faster (saberRiposteTime < 0 while it runs, set in PM_SetSaberMove). Here, before the cases below that return.
	if (g_SerenityJediEngineMode->integer == 2 && gent->client->ps.saberRiposteTime < 0
		&& -gent->client->ps.saberRiposteTime > level.time && g_saberPerfectParry && g_saberPerfectParry->integer)
	{
		*animSpeed *= 1.15f;
	}

	//======================================================================
	// 1. Base JKA speeds for all modes
	//======================================================================
	if (anim >= BOTH_A1_T__B_ && anim <= BOTH_ROLL_STAB)
	{
		if (g_saberAnimSpeed->value != 1.0f)
		{
			*animSpeed *= g_saberAnimSpeed->value;
		}
		else
		{
			// Saber 0
			if (gent->client->ps.saber[0].animSpeedScale != 1.0f)
			{
				*animSpeed *= gent->client->ps.saber[0].animSpeedScale;
			}

			// Saber 1 (dual)
			if (gent->client->ps.dualSabers &&
				gent->client->ps.saber[1].animSpeedScale != 1.0f)
			{
				*animSpeed *= gent->client->ps.saber[1].animSpeedScale;
			}
		}
	}

	//======================================================================
	// 2. Scepter dual-saber special case
	//======================================================================
	if (gent->client->ps.weapons[WP_SCEPTER] &&
		gent->client->ps.dualSabers &&
		saberAnimLevel == SS_DUAL &&
		gent->weaponModel[1])
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_H7_S7_BR)
		{
			*animSpeed *= 0.75f;
		}
	}

	//======================================================================
	// 3. Rage recovery slows animations
	//======================================================================
	if (gent->client->ps.forceRageRecoveryTime > level.time)
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_H1_S1_BR)
		{
			*animSpeed *= 0.75f;
		}
	}

	//======================================================================
	// 4. Civilian NPCs have slower fast attacks
	//======================================================================
	else if (gent->NPC && gent->NPC->rank == RANK_CIVILIAN)
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_R1_TR_S1)
		{
			const qboolean isSpin = PM_SpinningSaberAnim(anim) ? qtrue : qfalse;

			if (!isSpin)
			{
				*animSpeed *= 0.75f;
			}
			return;
		}
	}

	//======================================================================
	// 5. Lance / Trident saber types slow fast attacks
	//======================================================================
	else if (gent->client &&
		(gent->client->ps.saber[0].type == SABER_LANCE ||
			gent->client->ps.saber[0].type == SABER_TRIDENT))
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_R1_TR_S1)
		{
			const qboolean isSpin = PM_SpinningSaberAnim(anim) ? qtrue : qfalse;

			if (!isSpin)
			{
				*animSpeed *= 0.75f;
			}
			return;
		}
	}

	//======================================================================
	// 6. AMD / MD Mode Saber Speeds
	//======================================================================
	if (g_SaberAttackSpeedMD->integer)
	{
		// Main animation-range block
		if ((anim >= BOTH_A1_T__B_ && anim <= BOTH_H7_S7_BR) ||
			(anim >= BOTH_T1_BR__R && anim <= BOTH_T1_BL_TL) ||
			(anim >= BOTH_T2_BR__R && anim <= BOTH_T2_BL_TL) ||
			(anim >= BOTH_T3_BR__R && anim <= BOTH_T3_BL_TL) ||
			(anim >= BOTH_T4_BR__R && anim <= BOTH_T4_BL_TL) ||
			(anim >= BOTH_T5_BR__R && anim <= BOTH_T5_BL_TL) ||
			(anim >= BOTH_T6_BR__R && anim <= BOTH_T6_BL_TL) ||
			(anim >= BOTH_T7_BR__R && anim <= BOTH_T7_BL_TL) ||
			(anim >= BOTH_S1_S1_T_ && anim <= BOTH_S1_S1_TR) ||
			(anim >= BOTH_S2_S1_T_ && anim <= BOTH_S2_S1_TR) ||
			(anim >= BOTH_S3_S1_T_ && anim <= BOTH_S3_S1_TR) ||
			(anim >= BOTH_S4_S1_T_ && anim <= BOTH_S4_S1_TR) ||
			(anim >= BOTH_S5_S1_T_ && anim <= BOTH_S5_S1_TR))
		{
			//==============================================================
			// 6A. SJE fatigue chain slowdown
			//==============================================================
			if (g_SerenityJediEngineMode->integer &&
				(fatigued & (1 << FLAG_ATTACKFATIGUE)) != 0)
			{
				// excludes each anim individually.
				if (anim != BOTH_FORCEWALLRELEASE_FORWARD &&
					anim != BOTH_FORCEWALLRUNFLIP_START &&
					anim != BOTH_FORCEWALLRUNFLIP_END &&
					anim != BOTH_JUMPFLIPSTABDOWN &&
					anim != BOTH_JUMPFLIPSLASHDOWN1 &&
					anim != BOTH_LUNGE2_B__T_)
				{
					*animSpeed *= 0.85f;
				}
			}

			//==============================================================
			// 6B. Fatigue: Slow Bounce
			//==============================================================
			else if (g_SerenityJediEngineMode->integer &&
				(fatigued & (1 << FLAG_SLOWBOUNCE)) != 0)
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce)
				{
					*animSpeed *= 0.65f;
				}
				else if (isReturn)
				{
					*animSpeed *= 0.85f;
				}
			}

			//==============================================================
			// 6C. Fatigue: Old Slow Bounce
			//==============================================================
			else if (g_SerenityJediEngineMode->integer &&
				(fatigued & (1 << FLAG_OLDSLOWBOUNCE)) != 0)
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce || isReturn)
				{
					*animSpeed *= 0.65f;
				}
			}

			//==============================================================
			// 6D. Fatigue: Parried
			//==============================================================
			else if (g_SerenityJediEngineMode->integer &&
				(fatigued & (1 << FLAG_PARRIED)) != 0)
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce || isReturn)
				{
					*animSpeed *= 0.90f;
				}
			}

			//==============================================================
			// 6E. Fatigue: Blocked
			//==============================================================
			else if (g_SerenityJediEngineMode->integer &&
				(fatigued & (1 << FLAG_BLOCKED)) != 0)
			{
				const qboolean isBounce = PM_BounceAnim(anim) ? qtrue : qfalse;
				const qboolean isReturn = PM_SaberReturnAnim(anim) ? qtrue : qfalse;

				if (isBounce || isReturn)
				{
					*animSpeed *= 0.85f;
				}
			}

			//==============================================================
			// 6F. Fatigue: Massive Bounce
			//==============================================================
			else if (g_SerenityJediEngineMode->integer &&
				(fatigued & (1 << FLAG_MBLOCKBOUNCE)) != 0)
			{
				const qboolean isMassive = PM_SaberInMassiveBounce(anim) ? qtrue : qfalse;

				if (isMassive)
				{
					*animSpeed *= 0.55f;
				}
			}

			//==============================================================
			// 6G. Force Upper Anim Speed
			//==============================================================
			else if (gent->client && gent->client->ps.forceUpperAnimSpeed)
			{
				*animSpeed *= gent->client->ps.forceUpperAnimSpeed;
			}

			//==============================================================
			// 6H. Yoda special case
			//==============================================================
			else if (gent->client && gent->client->NPC_class == CLASS_YODA)
			{
				*animSpeed *= 1.25f;
			}

			//==============================================================
			// 6I. Saber style scaling
			//==============================================================
			else
			{
				switch (saberAnimLevel)
				{
				case SS_DUAL:
					if (anim >= BOTH_H6_S6_T_ && anim <= BOTH_H6_S6_BR)
					{
						*animSpeed *= 0.6f;
					}
					else
					{
						*animSpeed *= 0.90f;
					}
					break;

				case SS_STAFF:
					if (anim >= BOTH_H7_S7_T_ && anim <= BOTH_H7_S7_BR)
					{
						*animSpeed *= 0.8f;
					}
					else
					{
						*animSpeed *= 0.90f;
					}
					break;

				case SS_FAST:
					*animSpeed *= 1.1f;
					break;
				case SS_BLASTER: // SS_BLASTER: faster saber attacks than SS_FAST (Jace 2026-10-30)
					*animSpeed *= SABERBLASTER_SABER_ANIM_SPEED;
					break;
				case SS_MEDIUM:
					*animSpeed *= saberanimscale;
					break;
				case SS_STRONG:
				case SS_DESANN:
					*animSpeed *= 0.95f;
					break;

				case SS_TAVION:
					*animSpeed *= 0.9f;
					break;

				default:
					*animSpeed *= saberanimscale;
					break;
				}
			}
		}
	}

	//======================================================================
	// 7. Non-MD mode fallback scaling
	//======================================================================
	else
	{
		if (anim >= BOTH_A1_T__B_ && anim <= BOTH_H7_S7_BR)
		{
			if (gent->client && gent->client->ps.forceUpperAnimSpeed)
			{
				*animSpeed *= gent->client->ps.forceUpperAnimSpeed;
			}
			else
			{
				*animSpeed *= saberanimscale;
			}
		}

		if ((anim >= BOTH_T1_BR__R && anim <= BOTH_T1_BL_TL) ||
			(anim >= BOTH_T3_BR__R && anim <= BOTH_T3_BL_TL) ||
			(anim >= BOTH_T5_BR__R && anim <= BOTH_T5_BL_TL))
		{
			if (saberAnimLevel == FORCE_LEVEL_1 || saberAnimLevel == FORCE_LEVEL_5)
			{
				*animSpeed *= 1.5f;
			}
			else if (saberAnimLevel == FORCE_LEVEL_3)
			{
				*animSpeed *= 0.75f;
			}
		}
	}
}
// --- Funktion PM_StyleSaberAnimToBase: bg_panimate.cpp:1370-1438
int PM_StyleSaberAnimToBase(const int anim)
{
	switch (anim)
	{
		// Yoda
	case BOTH_A5__L__R_YODA: return BOTH_A5__L__R;
	case BOTH_A5__R__L_YODA: return BOTH_A5__R__L;
	case BOTH_A5_BL_TR_YODA: return BOTH_A5_BL_TR;
	case BOTH_A5_BR_TL_YODA: return BOTH_A5_BR_TL;
	case BOTH_A5_T__B__YODA: return BOTH_A5_T__B_;
	case BOTH_A5_TL_BR_YODA: return BOTH_A5_TL_BR;
	case BOTH_A5_TR_BL_YODA: return BOTH_A5_TR_BL;
	case BOTH_T5__L__R_YODA: return BOTH_T5__L__R;
	case BOTH_T5__R__L_YODA: return BOTH_T5__R__L;
	case BOTH_T5_BL__R_YODA: return BOTH_T5_BL__R;
	case BOTH_T5_BL_TR_YODA: return BOTH_T5_BL_TR;
	case BOTH_T5_BR_TL_YODA: return BOTH_T5_BR_TL;
	case BOTH_T5_TL_BR_YODA: return BOTH_T5_TL_BR;
		// Galen
	case BOTH_A7_BL_TR_GALEN: return BOTH_A7_BL_TR;
	case BOTH_A7_BR_TL_GALEN: return BOTH_A7_BR_TL;
	case BOTH_A7_SLAP_L_GALEN: return BOTH_A7_SLAP_L;
	case BOTH_A7_SLAP_R_GALEN: return BOTH_A7_SLAP_R;
	case BOTH_A7_TL_BR_GALEN: return BOTH_A7_TL_BR;
	case BOTH_A7_TR_BL_GALEN: return BOTH_A7_TR_BL;
	case BOTH_A7_T__B__GALEN: return BOTH_A7_T__B_;
	case BOTH_A7__L__R_GALEN: return BOTH_A7__L__R;
	case BOTH_A7__R__L_GALEN: return BOTH_A7__R__L;
	case BOTH_S7_S7_BL_GALEN: return BOTH_S7_S7_BL;
	case BOTH_S7_S7_BR_GALEN: return BOTH_S7_S7_BR;
	case BOTH_S7_S7_TL_GALEN: return BOTH_S7_S7_TL;
	case BOTH_S7_S7_TR_GALEN: return BOTH_S7_S7_TR;
	case BOTH_S7_S7_T__GALEN: return BOTH_S7_S7_T_;
	case BOTH_S7_S7__L_GALEN: return BOTH_S7_S7__L;
	case BOTH_S7_S7__R_GALEN: return BOTH_S7_S7__R;
	case BOTH_R7_BL_S7_GALEN: return BOTH_R7_BL_S7;
	case BOTH_R7_BR_S7_GALEN: return BOTH_R7_BR_S7;
	case BOTH_R7_B__S7_GALEN: return BOTH_R7_B__S7;
	case BOTH_R7_TL_S7_GALEN: return BOTH_R7_TL_S7;
	case BOTH_R7_TR_S7_GALEN: return BOTH_R7_TR_S7;
	case BOTH_R7__L_S7_GALEN: return BOTH_R7__L_S7;
	case BOTH_R7__R_S7_GALEN: return BOTH_R7__R_S7;
	case BOTH_P1_S1_B__GALEN: return BOTH_P1_S1_B_;
	case BOTH_P6_S1_B__GALEN: return BOTH_P6_S1_B_;
	case BOTH_P7_S1_B__GALEN: return BOTH_P7_S1_B_;
	case BOTH_P7_S7_BL_MD_GALEN: return BOTH_P7_S7_BL_MD;
	case BOTH_P7_S7_BR_MD_GALEN: return BOTH_P7_S7_BR_MD;
	case BOTH_P7_S7_TL_MD_GALEN: return BOTH_P7_S7_TL_MD;
	case BOTH_P7_S7_TR_MD_GALEN: return BOTH_P7_S7_TR_MD;
	case BOTH_P7_S7_T__MD_GALEN: return BOTH_P7_S7_T__MD;
	case BOTH_K1_S1_TL_MD_GALEN: return BOTH_K1_S1_TL_MD;
	case BOTH_K1_S1_TR_MD_GALEN: return BOTH_K1_S1_TR_MD;
	case BOTH_KICK_F_MD_GALEN: return BOTH_KICK_F_MD;
	case BOTH_SWEEP_KICK_GALEN: return BOTH_SWEEP_KICK;
	case BOTH_FLYING_KICK_GALEN: return BOTH_FLYING_KICK;
	case BOTH_GRAPPLE_FIRE_GALEN: return BOTH_GRAPPLE_FIRE;
		// Palpatine
	case BOTH_FORCELEAP2_T__B__PAL: return BOTH_FORCELEAP2_T__B_;
		// Grievous
	case BOTH_JUMPATTACK6_GRIEV: return BOTH_JUMPATTACK6;
	case BOTH_SPINATTACK6_GRIEV: return BOTH_SPINATTACK6;
		// Dooku: his attacks stand in for the desann (A4) or tavion (A5) swing, whichever style he is in
	case BOTH_ATTACK_MIDDLE_RIGHT_TO_MIDDLE_LEFT_DOOKU:
		return pm && pm->ps && pm->ps->saberAnimLevel == SS_TAVION ? BOTH_A5__R__L : BOTH_A4__R__L;
	case BOTH_TOP_LEFT_BOTTOM_RIGHT_DOOKU:
		return pm && pm->ps && pm->ps->saberAnimLevel == SS_TAVION ? BOTH_A5_TL_BR : BOTH_A4_TL_BR;
	default: return anim;
	}
}
// --- Funktion PM_BounceAnim: bg_panimate.cpp:1803-1818
qboolean PM_BounceAnim(const int anim)
{
	//check for saber bounce animation
	if (anim >= BOTH_B1_BR___ && anim <= BOTH_B1_BL___
		|| anim >= BOTH_B2_BR___ && anim <= BOTH_B2_BL___
		|| anim >= BOTH_B3_BR___ && anim <= BOTH_B3_BL___
		|| anim >= BOTH_B4_BR___ && anim <= BOTH_B4_BL___
		|| anim >= BOTH_B5_BR___ && anim <= BOTH_B5_BL___
		|| anim >= BOTH_B6_BR___ && anim <= BOTH_B6_BL___
		|| anim >= BOTH_B7_BR___ && anim <= BOTH_B7_BL___)
	{
		return qtrue;
	}

	return qfalse;
}
// --- Funktion PM_SaberReturnAnim: bg_panimate.cpp:1820-1834
qboolean PM_SaberReturnAnim(const int anim_in)
{
	const int anim = PM_StyleSaberAnimToBase(anim_in); // character overridden anims count as the base anim
	if (anim >= BOTH_R1_B__S1 && anim <= BOTH_R1_TR_S1
		|| anim >= BOTH_R2_B__S1 && anim <= BOTH_R2_TR_S1
		|| anim >= BOTH_R3_B__S1 && anim <= BOTH_R3_TR_S1
		|| anim >= BOTH_R4_B__S1 && anim <= BOTH_R4_TR_S1
		|| anim >= BOTH_R5_B__S1 && anim <= BOTH_R5_TR_S1
		|| anim >= BOTH_R6_B__S6 && anim <= BOTH_R6_TR_S6
		|| anim >= BOTH_R7_B__S7 && anim <= BOTH_R7_TR_S7)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_DropTimers: bg_pmove.cpp:33691-33732
static void PM_DropTimers()
{
	// drop misc timing counter
	if (pm->ps->pm_time)
	{
		if (pml.msec >= pm->ps->pm_time)
		{
			pm->ps->pm_flags &= ~PMF_ALL_TIMES;
			pm->ps->pm_time = 0;
		}
		else
		{
			pm->ps->pm_time -= pml.msec;
		}
	}

	// drop legs animation counter
	if (pm->ps->legsAnimTimer > 0)
	{
		int new_time = pm->ps->legsAnimTimer - pml.msec;

		if (new_time < 0)
		{
			new_time = 0;
		}

		PM_SetLegsAnimTimer(pm->gent, &pm->ps->legsAnimTimer, new_time);
	}

	// drop torso animation counter
	if (pm->ps->torsoAnimTimer > 0)
	{
		int new_time = pm->ps->torsoAnimTimer - pml.msec;

		if (new_time < 0)
		{
			new_time = 0;
		}

		PM_SetTorsoAnimTimer(pm->gent, &pm->ps->torsoAnimTimer, new_time);
	}
}
// --- Funktion WeaponThink: NPC_combat.cpp:1861-1978
void WeaponThink()
{
	if (!NPC || !NPC->client || !NPCInfo)
	{
		return;
	}

	playerState_t* ps = &NPC->client->ps;
	// ------------------------------------------------------------
	// FIX: Only clear BUTTON_ATTACK for non-saber weapons.
	// Saber NPCs rely on BUTTON_ATTACK being preserved.
	// ------------------------------------------------------------
	if (client->ps.weapon != WP_SABER)
	{
		ucmd.buttons &= ~BUTTON_ATTACK;
	}

	// Weapon state checks
	if (ps->weaponstate == WEAPON_RAISING ||
		ps->weaponstate == WEAPON_DROPPING ||
		ps->weaponstate == WEAPON_RELOADING)
	{
		ucmd.weapon = ps->weapon;
		return;
	}

	// Assassin droid shield prevents firing
	if ((NPC->flags & FL_SHIELDED) &&
		NPC->client->NPC_class == CLASS_ASSASSIN_DROID)
	{
		return;
	}

	// Cloak / stun / shock prevents firing
	if (ps->powerups[PW_CLOAKED] ||
		level.time < ps->powerups[PW_UNCLOAKING] ||
		ps->powerups[PW_STUNNED] ||
		ps->powerups[PW_SHOCKED])
	{
		return;
	}

	// No weapon equipped
	if (ps->weapon == WP_NONE)
	{
		return;
	}

	// Only fire when ready
	if (ps->weaponstate != WEAPON_READY &&
		ps->weaponstate != WEAPON_FIRING &&
		ps->weaponstate != WEAPON_IDLE)
	{
		return;
	}

	// Fire rate limiter
	if (level.time < NPCInfo->shotTime)
	{
		return;
	}

	// DROIDEKA SHIELD HANDLING
	if (droideka_npc(NPC))
	{
		// Turn shield on if needed
		if (in_camera ||
			!(NPC->flags & FL_SHIELDED) ||
			!ps->powerups[PW_GALAK_SHIELD])
		{
			BubbleShield_TurnOn();
		}

		if (NPC->client->ps.powerups[PW_GALAK_SHIELD] == 0)
		{
			BubbleShield_TurnOn();
		}

		if (NPC->client->ps.powerups[PW_STUNNED] != 0)
		{
			return;
		}
	}

	// Ammo checks
	const int ammoIndex = weaponData[ps->weapon].ammoIndex;
	const int primaryCost = weaponData[ps->weapon].energyPerShot;
	const int altCost = weaponData[ps->weapon].altEnergyPerShot;

	const int mostPerShot = altCost > primaryCost ? altCost : primaryCost;

	if (g_aiReload->integer && mostPerShot > 0 && ps->ammo[ammoIndex] < mostPerShot * 2)
	{
		// AI clips and reloads (2026-11-02, from SJE): the clip decides when to reload (G_AIClipShot); the reserve is
		// topped up quietly
		Add_Ammo(NPC, ps->weapon, mostPerShot * 20);
	}
	else if (ps->ammo[ammoIndex] < primaryCost)
	{
		Add_Ammo(NPC, ps->weapon, primaryCost * 10);
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_RELOAD,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		ps->weaponstate = WEAPON_RELOADING;
		return;
	}
	else if (ps->ammo[ammoIndex] < altCost)
	{
		Add_Ammo(NPC, ps->weapon, altCost * 5);
		NPC_SetAnim(NPC, SETANIM_TORSO, BOTH_RELOAD,
			SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		ps->weaponstate = WEAPON_RELOADING;
		return;
	}

	// Ready to fire
	ucmd.weapon = ps->weapon;
	ShootThink();
}
// --- Funktion ShootThink: NPC_combat.cpp:1746-1843
static void ShootThink()
{
	int delay = 0;

	ucmd.buttons |= BUTTON_ATTACK;

	NPCInfo->currentAmmo = client->ps.ammo[weaponData[client->ps.weapon].ammoIndex]; // checkme

	NPC_ApplyWeaponFireDelay();

	if (NPCInfo->aiFlags & NPCAI_BURST_WEAPON)
	{
		if (!NPCInfo->burstCount)
		{
			NPCInfo->burstCount = Q_irand(NPCInfo->burstMin, NPCInfo->burstMax);
			delay = 0;
		}
		else
		{
			NPCInfo->burstCount--;
			if (NPCInfo->burstCount == 0)
			{
				delay = NPCInfo->burstSpacing + Q_irand(-150, 150);
			}
			else
			{
				delay = 0;
			}
		}

		if (!delay)
		{
			// HACK: dirty little emplaced bits, but is done because it would otherwise require some sort of new variable...
			if (client->ps.weapon == WP_EMPLACED_GUN)
			{
				if (NPC->owner) // try and get the debounce values from the chair if we can
				{
					if (g_spskill->integer == 0)
					{
						delay = NPC->owner->random + 150;
					}
					else if (g_spskill->integer == 1)
					{
						delay = NPC->owner->random + 100;
					}
					else
					{
						delay = NPC->owner->random;
					}
				}
				else
				{
					if (g_spskill->integer == 0)
					{
						delay = 350;
					}
					else if (g_spskill->integer == 1)
					{
						delay = 300;
					}
					else
					{
						delay = 200;
					}
				}
			}
		}
	}
	// Custom rotary cannon handling
	else if (client->ps.weapon == WP_Z6_ROTARY_CANNON) {
		// If cooling down, do not fire
		if (level.time < NPCInfo->rotaryCannonCooldownTime)
		{
			ucmd.buttons &= ~BUTTON_ATTACK;
			return;
		}

		// Fire a shot
		//ucmd.buttons |= BUTTON_ATTACK;
		NPCInfo->rotaryCannonShotsFired++;

		// If reached max shots, start cooldown
		if (NPCInfo->rotaryCannonShotsFired >= 35)
		{
			NPCInfo->rotaryCannonCooldownTime = level.time + 2500; // 2.5 seconds cooldown
			NPCInfo->rotaryCannonShotsFired = 0;
		}

		delay = NPCInfo->burstSpacing + Q_irand(-50, 50);
	}
	else
	{
		delay = NPCInfo->burstSpacing + Q_irand(-150, 150);
	}

	NPCInfo->shotTime = level.time + delay;
	NPC->attackDebounceTime = level.time + NPC_AttackDebounceForWeapon();
}
// --- Funktion PM_TorsoAnimation: bg_panimate.cpp:10102-13158
void PM_TorsoAnimation()
{
	animFlags_t flags = PA_Animationstyletable(pm);

	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (pm->cmd.buttons & BUTTON_BLOCK)) ? qtrue : qfalse;

	if (PM_InKnockDown(pm->ps) || PM_InRoll(pm->ps))
	{
		//in knockdown
		return;
	}

	if (pm->ps->eFlags & EF_HELD_BY_WAMPA)
	{
		return;
	}

	if (pm->ps->eFlags & EF_FORCE_DRAINED)
	{
		//being drained
		return;
	}
	if (pm->ps->forcePowersActive & 1 << FP_DRAIN
		&& pm->ps->forceDrainEntityNum < ENTITYNUM_WORLD)
	{
		//draining
		return;
	}

	if (pm->gent && pm->gent->NPC && pm->gent->NPC->scriptFlags & SCF_FORCED_MARCH)
	{
		return;
	}

	if (pm->gent != nullptr && pm->gent->client)
	{
		pm->gent->client->renderInfo.torsoFpsMod = 1.0f;
	}

	if (pm->gent && pm->ps && pm->ps->eFlags & EF_LOCKED_TO_WEAPON)
	{
		if (pm->gent->owner && pm->gent->owner->e_UseFunc == useF_emplaced_gun_use) //ugly way to tell, but...
		{
			//full body
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD); //SETANIM_FLAG_NORMAL
		}
		else
		{
			//torso
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUNSIT1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			//SETANIM_FLAG_NORMAL
		}
		return;
	}

	if (pm->ps->taunting > level.time)
	{
		gentity_t* gent = pm->gent;
		qboolean hasClient = (gent && gent->client) ? qtrue : qfalse;

		if (hasClient && gent->client->NPC_class == CLASS_ALORA)
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_ALORA_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (hasClient &&
			pm->ps->weapon == WP_SABER &&
			gent->client->friendlyfaction == FACTION_NEUTRAL &&
			PM_HasAnimation(gent, BOTH_ENGAGETAUNT))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isCountDooku == qtrue)
				{
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_ENGAGETAUNT_DOOKU, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_BOTH, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				}
			}
			else
			{
				PM_SetAnim(pm, SETANIM_BOTH, BOTH_ENGAGETAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			}
		}
		else if (hasClient &&
			pm->ps->weapon == WP_SABER &&
			pm->ps->saberAnimLevel == SS_DUAL &&
			PM_HasAnimation(gent, BOTH_DUAL_TAUNT))
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_DUAL_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (hasClient &&
			pm->ps->weapon == WP_SABER &&
			pm->ps->saberAnimLevel == SS_STAFF &&
			PM_HasAnimation(gent, BOTH_STAFF_TAUNT))
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_STAFF_TAUNT, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
		}
		else if (hasClient && PM_HasAnimation(gent, BOTH_GESTURE1))
		{
			PM_SetAnim(pm, SETANIM_BOTH, BOTH_GESTURE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			gent->client->ps.SaberActivateTrail(100);
		}

		return;
	}

	if (pm->ps->weapon == WP_SABER) // WP_LIGHTSABER
	{
		qboolean saber_in_air = qfalse;

		if (pm->ps->SaberLength() && !pm->ps->saberInFlight && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
		{
			PM_TorsoAnimLightsaber();
		}
		else
		{
			if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
			{
				//holding an enemy aloft with force-grip
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
			{
				//holding an enemy aloft with force-grasp
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] >
				FORCE_LEVEL_1)
			{
				//lightning
				return;
			}
			if (pm->ps->forcePowersActive & 1 << FP_DRAIN)
			{
				//drain
				return;
			}

			saber_in_air = qtrue;

			if (PM_SaberInBrokenParry(pm->ps->saberMove) || pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
				PM_DodgeAnim(pm->ps->torsoAnim))
			{
				//we're stuck in a broken parry
				PM_TorsoAnimLightsaber();
			}
			else
			{
				if (pm->ps->saberEntityNum > 0 && pm->ps->saberEntityNum < ENTITYNUM_NONE)
				{
					gentity_t* saberEnt = &g_entities[pm->ps->saberEntityNum];

					if (saberEnt->inuse && saberEnt->s.pos.trType == TR_STATIONARY)
					{
						// The saber has landed and is not being pulled
						saber_in_air = qfalse;
					}
				}

				if (pm->ps->saberInFlight
					&& saber_in_air
					&& (!pm->ps->dualSabers //not using 2 sabers
						|| !pm->ps->saber[1].Active() //left one off
						|| pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE //not attacking
						|| (pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_GALEN || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_MAUL || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_PAL || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_GRIEV || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_CAL || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_DF2 || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_KOTOR || pm->ps->torsoAnim == BOTH_SABERDUAL_STANCE_JKA_MD) //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_YODA //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_VADER //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_GALEN //not attacking
						|| pm->ps->torsoAnim == BOTH_SABERPULL_MAUL //not attacking
						|| (pm->ps->torsoAnim == BOTH_STAND1 || pm->ps->torsoAnim == BOTH_STAND1_BDROID) //not attacking
						|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON //not attacking
						|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON_DUELS //not attacking
						|| pm->ps->torsoAnim == BOTH_STAND_SABER_ON_STAFF //not attacking
						|| pm->ps->torsoAnim == BOTH_STANDYODA_STICK //not attacking
						|| PM_RunningAnim(pm->ps->torsoAnim) //not attacking
						|| PM_WalkingAnim(pm->ps->torsoAnim) //not attacking
						|| PM_JumpingAnim(pm->ps->torsoAnim) //not attacking
						|| PM_SwimmingAnim(pm->ps->torsoAnim)))
				{
					if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
					{
						//don't interrupt a force power anim
						if (pm->ps->torsoAnim != BOTH_LOSE_SABER && !PM_SaberInMassiveBounce(pm->ps->torsoAnim) || !pm->ps->torsoAnimTimer)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isYoda == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isVader == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isGalenMarek == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else if (flags.isMaul == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
					}
				}
				else
				{
					if (PM_InSlopeAnim(pm->ps->legsAnim))
					{
						//HMM... this probably breaks the saber putaway and select anims
						if (pm->ps->SaberLength() > 0 && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
							BOTH_BUTTON_HOLD)
						{
							//using something
							if (!pm->ps->useTime)
							{
								//stopped holding it, release
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							} //else still holding, leave it as it is
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
					}
				}
			}
		}

		if (pm->ps->weaponTime <= 0 && (pm->ps->saberMove == LS_READY || pm->ps->SaberLength() == 0) && !saber_in_air)
		{
			TorsoAgainstWindTest(pm->gent);
		}
		return;
	}

	if (PM_ForceAnim(pm->ps->torsoAnim)
		&& pm->ps->torsoAnimTimer > 0)
	{
		//in a force anim, don't do a stand anim
		return;
	}

	// a kick (e.g. the crouched back kick) is a whole-body anim: while it plays, the gun torso code below must not
	// put the arms back in a weapon pose (crouched counts as "weapon busy" and forces TORSO_WEAPONREADY with override)
	if (PM_KickingAnim(pm->ps->torsoAnim)
		&& pm->ps->torsoAnimTimer > 0)
	{
		return;
	}

	qboolean weaponBusy = qfalse;
	// this is the ammount of time the gun is considered busy and stays in position after the last shot was fired

	if (pm->ps->weapon == WP_NONE)
	{
		weaponBusy = qfalse;
	}
	else if (pm->ps->weaponstate == WEAPON_FIRING || pm->ps->weaponstate == WEAPON_CHARGING || pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 2000 && cg.renderingThirdPerson && PM_IsPistoleer() && (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN))))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 1000 && cg.renderingThirdPerson && PM_IsPistoleer() && (pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 2000 && cg.renderingThirdPerson && (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN))))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 1000 && cg.renderingThirdPerson && (pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->lastShotTime > level.time - 4000 && !cg.renderingThirdPerson)
	{
		weaponBusy = qtrue;
	}
	else if (pm->ps->weaponTime > 0)
	{
		weaponBusy = qtrue;
	}
	else if (pm->gent && pm->gent->client->fireDelay > 0)
	{
		weaponBusy = qtrue;
	}
	else if (TorsoAgainstWindTest(pm->gent))
	{
		return;
	}
	else if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && cg.zoomTime > cg.time - 5000)
	{
		//if we used binoculars recently, aim weapon
		weaponBusy = qtrue;
		pm->ps->weaponstate = WEAPON_IDLE;
	}
	else if (pm->ps->pm_flags & PMF_DUCKED)
	{
		//ducking is considered on alert... plus looks stupid to have arms hanging down when crouched
		weaponBusy = qtrue;
	}

	if (pm->ps->weapon == WP_NONE ||
		pm->ps->weaponstate == WEAPON_READY ||
		pm->ps->weaponstate == WEAPON_CHARGING ||
		pm->ps->weaponstate == WEAPON_CHARGING_ALT
		&& !PM_SaberInBounce(pm->ps->saberMove)
		&& !PM_SaberInReturn(pm->ps->saberMove)
		&& !PM_SaberInMassiveBounce(pm->ps->torsoAnim))
	{
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberLength() && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer))
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK1, SETANIM_FLAG_NORMAL);
		}
		else
		{//Used to default to both_stand1 which is an arms-down anim
			// new method of handling torso anims based on legs anims, to allow for more fluid transitions between torso and legs anims
			PM_TorsoAnimFromLegs(pm, weaponBusy);// compiler limit hit moving to a helper function

			if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
			{
				//using something
				if (!pm->ps->useTime)
				{
					//stopped holding it, release
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
				} //else still holding, leave it as it is
			}
			else if (pm->gent != nullptr
				&& (pm->gent->s.number < MAX_CLIENTS || G_ControlledByPlayer(pm->gent))
				&& pm->ps->weaponstate != WEAPON_CHARGING
				&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
				&& !PM_SaberInBounce(pm->ps->saberMove)
				&& !PM_SaberInReturn(pm->ps->saberMove)
				&& !PM_SaberInMassiveBounce(pm->ps->torsoAnim))
			{
				//PLayer- temp hack for weapon frame
				if (PM_WalkingAnim(pm->ps->legsAnim) || PM_RunningAnim(pm->ps->legsAnim)
					|| PM_JumpingAnim(pm->ps->legsAnim) || PM_SwimmingAnim(pm->ps->legsAnim))
				{
					// moving: keep the torso PM_TorsoAnimFromLegs gave (the stand pose below locked the arms down at
					// his sides while walking with no weapon, melee or a gun in WEAPON_READY, e.g. after SET_WEAPON)
				}
				else if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
				{
					//ignore
				}
				else if (pm->ps->weapon == WP_MELEE)
				{
					//hehe
					if (pm->gent->client->NPC_class == CLASS_YODA)
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
					}
					else if (PM_CrouchAnim(pm->ps->legsAnim))
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND6, SETANIM_FLAG_NORMAL);
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_MD_CIN_1, SETANIM_FLAG_NORMAL); // was BOTH_STAND6
					}
				}
				else
				{
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isBattleDroid == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
					}
				}
			}
			else if (PM_InSpecialJump(pm->ps->legsAnim))
			{
				//use legs anim
			}
			else
			{
				// NPC ready poses. This runs every frame while the weapon is ready, so never use
				// SETANIM_FLAG_RESTART here: it restarted the aim anim each frame and the upper body
				// stuttered until the NPC's first shot. The real shots restart it in PM_Weapon.
				switch (pm->ps->weapon)
				{
					// ********************************************************
				case WP_SABER:
					if (pm->ps->saberMove > LS_NONE && pm->ps->saberMove < LS_MOVE_MAX)
					{
						PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
					}
					break;
					// ********************************************************

				case WP_BRYAR_PISTOL:
				case WP_SBD_BLASTER:
				case WP_JAWA:
				case WP_BLASTER_PISTOL:
				case WP_REBELBLASTER:
				case WP_REY:
				case WP_JANGO:
				case WP_CLONEPISTOL:
				case WP_DUAL_PISTOL:
				case WP_DUAL_CLONEPISTOL:
					if (!weaponBusy)
					{ // not shooting: hold the pistol ready pose, the anims below are fire anims
						if (pm->gent && pm->gent->weaponModel[1] > 0)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isCloneTrooper == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isRebels == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else if (pm->gent && pm->gent->weaponModel[1] > 0)
					{ //has a secondary weapon, so use the dual anims
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isJango == qtrue)
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL_JANGO);
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
							}
						}
						else
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
						}
					}
					else
					{//single pistols
						PM_HoldTorsoAimPose(pm, BOTH_ATTACKJANGO);
					}
					break;

				case WP_DROIDEKA:
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isCloneTrooper == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isRebels == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_NONE:
					//NOTE: should never get here
					break;
				case WP_MELEE:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
						{
							//ignore
						}
						else if (pm->gent && pm->gent->client && !PM_DroidMelee(pm->gent->client->NPC_class))
						{
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
							}
							else if (PM_CrouchAnim(pm->ps->legsAnim))
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND6, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_MD_CIN_1, SETANIM_FLAG_NORMAL); // was BOTH_STAND6
							}
						}
						else
						{
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;
				case WP_TUSKEN_STAFF:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_NOGHRI_STICK:
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isBattleDroid == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
					}
					break;

				case WP_STUN_BATON:
				case WP_BOWCASTER:
					if (pm->gent->alt_fire)
					{ //alt fire
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3_BDROID);// from hip
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
							}
						}
						else
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
						}
					}
					else
					{ //normal fire
						if (cg.renderingThirdPerson)
						{ //third person
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4_BDROID); // from shoulder
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
							}
						}
						else
						{ // first person
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);  // from center of body
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);  // from center of body
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);  // from center of body
							}
						}
					}
					break;

				case WP_CLONERIFLE:
				case WP_ROCKET_LAUNCHER:
				case WP_CONCUSSION:
				case WP_DEMP2:
				case WP_Z6_ROTARY_CANNON:
				case WP_FLECHETTE:
					if (weaponBusy)
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else if (PM_WalkingAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
					{
						//
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_BLASTER:
				case WP_THEFIRSTORDER:
				case WP_BOBA:
				case WP_REBELRIFLE:
				case WP_CLONECARBINE:
				case WP_BATTLEDROID:
				case WP_CLONECOMMANDO:

					if (!weaponBusy)
					{ // not shooting: hold the rifle ready pose, the anims below are fire anims (as in SJE)
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else if (pm->gent->alt_fire || pm->gent->client->NPC_class == CLASS_BATTLEDROID)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3_BDROID);
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);
							}
						}
						else
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);
						}
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK4_BDROID);
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK4);
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK4);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
							}
						}
					}
					break;

				case WP_REPEATER:
					if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
					{
						if (pm->gent->alt_fire)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_DISRUPTOR:
				case WP_TUSKEN_RIFLE:
					if (pm->ps->weaponstate != WEAPON_FIRING
						&& pm->ps->weaponstate != WEAPON_CHARGING
						&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
						|| PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running sniper weapon uses normal ready
						// 2026-11-10 (audit): "if (pm->ps->clientNum)" had the same code in both branches; kept one
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (pm->ps->clientNum)
						{
							// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_BOT_LASER:
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isJango == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (flags.isCloneTrooper == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else if (flags.isRebels == qtrue)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
					else
					{
						PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2,
							SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
					}
					break;
				case WP_THERMAL:
					if (pm->ps->weaponstate != WEAPON_FIRING
						&& pm->ps->weaponstate != WEAPON_CHARGING
						&& pm->ps->weaponstate != WEAPON_CHARGING_ALT
						&& (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim)))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && (pm->ps->weaponstate == WEAPON_CHARGING || pm->ps->weaponstate == WEAPON_CHARGING_ALT))
						{//player pulling back to throw
							if (PM_StandingAnim(pm->ps->legsAnim))
							{
								PM_SetAnim(pm, SETANIM_LEGS, BOTH_THERMAL_READY, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (pm->ps->legsAnim == BOTH_THERMAL_READY)
							{//sigh... hold it so pm_footsteps doesn't override
								if (pm->ps->legsAnimTimer < 100)
								{
									pm->ps->legsAnimTimer = 100;
								}
							}
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_THERMAL_READY, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
						else
						{
							if (weaponBusy)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY10, SETANIM_FLAG_NORMAL);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_TRIP_MINE:
				case WP_DET_PACK:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				default:
					if (pm->gent->alt_fire)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS ||
							PM_ControlledByPlayer()))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					break;
				}
			}
		}
	}
	else if (pm->ps->weaponstate == WEAPON_IDLE)
	{
		if (pm->ps->legsAnim == BOTH_GUARD_LOOKAROUND1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
		}
		else if ((pm->ps->legsAnim == BOTH_GUARD_IDLE1 || pm->ps->legsAnim == BOTH_GUARD_IDLE1_BDROID || pm->ps->legsAnim == BOTH_GUARD_IDLE1_JANGO))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBattleDroid == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_BDROID, SETANIM_FLAG_NORMAL);
				}
				else if (flags.isJango == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_JANGO, SETANIM_FLAG_NORMAL);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
				}
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
		}
		else if (pm->ps->legsAnim == BOTH_STAND1IDLE1
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_YODA
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_JANGO
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_BDROID
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_MAUL
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_MD
			|| (pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_GRIEV || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_MD)
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_DUELS
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_STAFF
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MD
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_LUKE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GON
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MACE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_KOTOR
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_DF2
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI3
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REY
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_BEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE2
			|| (pm->ps->legsAnim == BOTH_STAND3IDLE1 || pm->ps->legsAnim == BOTH_STAND3IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND3IDLE1_JANGO)
			|| pm->ps->legsAnim == BOTH_STAND5IDLE1
			|| pm->ps->legsAnim == BOTH_MENUIDLE1
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK_YODA
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2 || pm->ps->legsAnim == TORSO_WEAPONIDLE2_JANGO || pm->ps->legsAnim == TORSO_WEAPONIDLE2_REB || pm->ps->legsAnim == TORSO_WEAPONIDLE2_CLO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2P || pm->ps->legsAnim == TORSO_WEAPONIDLE2P_JANGO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE3 || pm->ps->legsAnim == TORSO_WEAPONIDLE3_BDROID)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE4 || pm->ps->legsAnim == TORSO_WEAPONIDLE4_BDROID)
			|| pm->ps->legsAnim == BOTH_STANCE_MINIGUN
			|| pm->ps->legsAnim == BOTH_STANCE_READY_MINIGUN_IDLE)
		{
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND2TO4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2TO4, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_STAND4TO2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4TO2, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_STAND4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SWIM_IDLE1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIM_IDLE1, SETANIM_FLAG_NORMAL);
		}
		else if (pm->ps->legsAnim == BOTH_SWIMFORWARD)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_SWIMFORWARD, SETANIM_FLAG_NORMAL);
		}
		else if (PM_InSpecialJump(pm->ps->legsAnim))
		{
			//use legs anim
		}
		else if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
		{
			//using something
			if (!pm->ps->useTime)
			{
				//stopped holding it, release
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
			} //else still holding, leave it as it is
		}
		else
		{
			if (!weaponBusy
				&& (PM_RunningAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()))
				|| PM_JumpingAnim(pm->ps->legsAnim)
				|| PM_SwimmingAnim(pm->ps->legsAnim))
			{
				//running w/1-handed or light 2-handed weapon uses full-body anim if you're not using the weapon right now
				PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			}
			else
			{
				switch (pm->ps->weapon)
				{
					// ********************************************************
				case WP_SABER: // WP_LIGHTSABER
					// Shouldn't get here, should go to TorsoAnimLightsaber
					break;
					// ********************************************************

				case WP_BRYAR_PISTOL:
				case WP_SBD_BLASTER:
				case WP_JAWA:
				case WP_BLASTER_PISTOL:
				case WP_REY:
				case WP_JANGO:
				case WP_CLONEPISTOL:
				case WP_DUAL_PISTOL:
				case WP_DUAL_CLONEPISTOL:
				case WP_REBELBLASTER:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{//dual pistols
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL_JANGO);
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK_DUAL);
							}

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //not busy, so just hold the idle anim
							if (cg.renderingThirdPerson)
							{
								if (pm->cmd.buttons & BUTTON_WALKING)
								{
									if (is_walking_and_blocking == qtrue)
									{
										if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
										{
											if (flags.isJango == qtrue)
											{
												PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL_JANGO, SETANIM_FLAG_NORMAL);
											}
											else
											{
												PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
											}
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
										}

										PM_HandleGunnerAim(is_walking_and_blocking);
									}
									else
									{
										if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
										{
											if (flags.isJango == qtrue)
											{
												PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P_JANGO, SETANIM_FLAG_NORMAL);
											}
											else
											{
												PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
											}
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2P, SETANIM_FLAG_NORMAL);
										}

										if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
										{
											PM_RemoveGunnerAimFlag(qtrue);
										}
									}
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isCloneTrooper == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isRebels == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
									}

									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{// First peraon duel pistols, so just hold the idle anim
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isCloneTrooper == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isRebels == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					else
					{//single pistols
						if (weaponBusy)
						{
							PM_HoldTorsoAimPose(pm, BOTH_ATTACKJANGO);

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //not busy, so just hold the idle anim
							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_JANGO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isCloneTrooper == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_CLO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isRebels == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2_REB, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY2, SETANIM_FLAG_NORMAL);
									}

									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2_JANGO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isCloneTrooper == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2_CLO, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isRebels == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2_REB, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST2, SETANIM_FLAG_NORMAL);
									}

									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isCloneTrooper == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO, SETANIM_FLAG_NORMAL);
									}
									else if (flags.isRebels == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_DROIDEKA:
					if (pm->gent && pm->gent->weaponModel[1] > 0)
					{
						//dual pistols
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_READY_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						//single pistols
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_DUAL, SETANIM_FLAG_NORMAL);
							}
						}
						else if (PM_RunningAnim(pm->ps->legsAnim)
							|| PM_WalkingAnim(pm->ps->legsAnim)
							|| PM_JumpingAnim(pm->ps->legsAnim)
							|| PM_SwimmingAnim(pm->ps->legsAnim))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_JANGO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isCloneTrooper == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_CLO, SETANIM_FLAG_NORMAL);
								}
								else if (flags.isRebels == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2_REB, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE2, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_NONE:
					//NOTE: should never get here
					break;

				case WP_MELEE:
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_RANCOR)
						{
							//ignore
						}
						else if (pm->gent && pm->gent->client && !PM_DroidMelee(pm->gent->client->NPC_class))
						{
							if (!PM_JumpingAnim(pm->ps->legsAnim)
								&& !PM_LandingAnim(pm->ps->legsAnim)
								&& !PM_InCartwheel(pm->ps->legsAnim)
								&& !PM_FlippingAnim(pm->ps->legsAnim))
							{
								if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
								}
								else if (PM_CrouchAnim(pm->ps->legsAnim))
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND6, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_MD_CIN_1, SETANIM_FLAG_NORMAL); // was BOTH_STAND6
								}
							}
						}
						else
						{
							if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_YODA)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STANDYODA_STICK, SETANIM_FLAG_NORMAL);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_TUSKEN_STAFF:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_NOGHRI_STICK:
					if (weaponBusy)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_STUN_BATON:
				case WP_BOWCASTER:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{ // weapon is busy, so don't change the anim
						if (pm->gent->alt_fire)
						{ //alt fire
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3_BDROID);// from hip
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
							}

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //normal fire
							if (cg.renderingThirdPerson)
							{ //third person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4_BDROID); // from shoulder
									}
									else
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{ // first person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
								}
							}
						}
					}
					else
					{ // weapon is not busy, so set the idle anim
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_CLONERIFLE:
				case WP_ROCKET_LAUNCHER:
				case WP_CONCUSSION:
				case WP_DEMP2:
				case WP_Z6_ROTARY_CANNON:
				case WP_FLECHETTE:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						if (cg.renderingThirdPerson)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}

							if (is_walking_and_blocking == qtrue)
							{
								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isJango == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
							}
						}
					}
					else
					{
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_BLASTER:
				case WP_THEFIRSTORDER:
				case WP_BOBA:
				case WP_REBELRIFLE:
				case WP_CLONECARBINE:
				case WP_BATTLEDROID:
				case WP_CLONECOMMANDO:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						if (pm->gent->alt_fire || pm->gent->client->NPC_class == CLASS_BATTLEDROID)
						{ //alt fire
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK3_BDROID);// from hip
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);// from hip
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, BOTH_ATTACK3);// from hip
							}

							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
						}
						else
						{ //normal fire
							if (cg.renderingThirdPerson)
							{ //third person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK4_BDROID); // from shoulder
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK4); // from shoulder
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK4); // from shoulder
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{ // first person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO);
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP);
								}
							}
						}
					}
					else
					{// weapon is not busy, so set the idle anim
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (pm->gent->client->NPC_class == CLASS_BATTLEDROID)
								{// battle droids aim from the hip, as they fire (BOTH_ATTACK3 above), not from the shoulder (DH 2026-11-08)
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1 && flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}
								}
								else if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (pm->cmd.buttons & BUTTON_WALKING)
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3_JANGO, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREST3, SETANIM_FLAG_NORMAL);
									}
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_REPEATER:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (pm->gent && pm->gent->client && pm->gent->client->NPC_class == CLASS_GALAKMECH)
					{
						if (pm->gent->alt_fire)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE1, SETANIM_FLAG_NORMAL);
						}
					}
					else
					{
						if (weaponBusy)
						{
							if (cg.renderingThirdPerson)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP_JANGO, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, BOTH_ATTACK_FP, SETANIM_FLAG_NORMAL);
								}
							}
						}
						else
						{
							if (cg.renderingThirdPerson)
							{
								if (is_walking_and_blocking == qtrue)
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
									}

									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}

									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
						}
					}
					break;

				case WP_DISRUPTOR:

					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{ // weapon is busy, so don't change the anim
						if (pm->gent->alt_fire)
						{ //alt fire
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3_BDROID);// from hip
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
								}
							}
							else
							{
								PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY3);// from hip
							}
						}
						else
						{ //normal fire
							if (cg.renderingThirdPerson)
							{ //third person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4_BDROID); // from shoulder
									}
									else
									{
										PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, TORSO_WEAPONREADY4); // from shoulder
								}

								if (is_walking_and_blocking == qtrue)
								{
									PM_HandleGunnerAim(is_walking_and_blocking);
								}
								else
								{
									if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
									{
										PM_RemoveGunnerAimFlag(qtrue);
									}
								}
							}
							else
							{ // first person
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isJango == qtrue)
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP_JANGO); // from center of body
									}
									else
									{
										PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP); // from center of body
									}
								}
								else
								{
									PM_HoldTorsoAimPose(pm, BOTH_ATTACK_FP); // from center of body
								}
							}
						}
					}
					else
					{ // weapon is not busy, so set the idle anim
						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE4, SETANIM_FLAG_NORMAL);
								}

								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
								{
									if (flags.isBattleDroid == qtrue)
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
									}
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}

								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
						else
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
					}
					break;

				case WP_TUSKEN_RIFLE:
					// 2026-11-10 (audit): "if ((pm->ps->weaponstate != WEAPON_FIRING && pm->ps->weaponstate != WEAPON_CHARGING && pm->...)" had the same code in both branches; kept one
					if (pm->ps->clientNum)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}

						if (cg.renderingThirdPerson)
						{
							if (is_walking_and_blocking == qtrue)
							{
								PM_HandleGunnerAim(is_walking_and_blocking);
							}
							else
							{
								if (pm->ps->communicatingflags & (1u << CF_AIMINGGUN))
								{
									PM_RemoveGunnerAimFlag(qtrue);
								}
							}
						}
					}
					else
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY4, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_BOT_LASER:
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isJango == qtrue)
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2_JANGO);
						}
						else if (flags.isCloneTrooper == qtrue)
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2_CLO);
						}
						else if (flags.isRebels == qtrue)
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2_REB);
						}
						else
						{
							PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2);
						}
					}
					else
					{
						PM_HoldTorsoAimPose(pm, TORSO_WEAPONIDLE2);
					}
					break;

				case WP_THERMAL:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE10, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				case WP_TRIP_MINE:
				case WP_DET_PACK:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim))
					{//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if (weaponBusy)
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isBattleDroid == qtrue)
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
								}
								else
								{
									PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
								}
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND9, SETANIM_FLAG_NORMAL);
						}
					}
					break;

				default:
					if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
					{// holding an enemy aloft with force-grip
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
					{// Zapping an enemy with force-lightning
						return;
					}
					if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
					{// Holding an enemy aloft with force-grasp
						return;
					}
					if (weaponBusy)
					{
						// 2026-11-10 (audit): "if (pm->gent->alt_fire)" had the same code in both branches; kept one
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONREADY3, SETANIM_FLAG_NORMAL);
						}
					}
					else if (PM_RunningAnim(pm->ps->legsAnim)
						|| PM_WalkingAnim(pm->ps->legsAnim)
						|| PM_JumpingAnim(pm->ps->legsAnim)
						|| PM_SwimmingAnim(pm->ps->legsAnim) && (pm->ps->clientNum < MAX_CLIENTS ||
							PM_ControlledByPlayer()))
					{
						//running w/1-handed weapon uses full-body anim
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						// 2026-11-10 (audit): "if (pm->gent->alt_fire)" had the same code in both branches; kept one
						// 2026-11-10 (audit): "if (cg.renderingThirdPerson)" had the same code in both branches; kept one
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isBattleDroid == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3_BDROID, SETANIM_FLAG_NORMAL);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, TORSO_WEAPONIDLE3, SETANIM_FLAG_NORMAL);
						}
					}
					break;
				}
			}
		}
	}
}
// --- Funktion PM_TorsoAnimLightsaber: bg_panimate.cpp:8265-9970
static void PM_TorsoAnimLightsaber()
{
	animFlags_t flags = PA_Animationstyletable(pm);
	// *********************************************************
	// WEAPON_READY
	// *********************************************************

	const qboolean is_holding_block_button = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCK)) != 0) ? qtrue : qfalse;
	const qboolean is_holding_block_button_and_attack = ((pm->ps->ManualBlockingFlags & (1 << MBF_HOLDINGBLOCKANDATTACK)) != 0) ? qtrue : qfalse;
	const qboolean is_walking_and_blocking = ((pm->cmd.buttons & BUTTON_WALKING) && (is_holding_block_button)) ? qtrue : qfalse;

	if (pm->ps->forcePowersActive & 1 << FP_GRIP && pm->ps->forcePowerLevel[FP_GRIP] > FORCE_LEVEL_1)
	{
		//holding an enemy aloft with force-grip
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_LIGHTNING && pm->ps->forcePowerLevel[FP_LIGHTNING] > FORCE_LEVEL_1)
	{
		//lightning
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_GRASP && pm->ps->forcePowerLevel[FP_GRASP] > FORCE_LEVEL_1)
	{
		//holding an enemy aloft with force-grasp
		return;
	}

	if (pm->ps->forcePowersActive & 1 << FP_DRAIN)
	{
		//drain
		return;
	}

	if (pm->ps->saber[0].blade[0].active
		&& pm->ps->saber[0].blade[0].length < 3
		&& !(pm->ps->saberEventFlags & SEF_HITWALL)
		&& pm->ps->weaponstate == WEAPON_RAISING)
	{
		if (!G_IsRidingVehicle(pm->gent))
		{
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isYoda == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_YODA);
						}
					}
					else if (flags.isVader == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_VADER);
						}
					}
					else if (flags.isGalenMarek == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_GALEN);
						}
					}
					else if (flags.isKyloRen == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_REN);
						}
					}
					else if (flags.isCalKestis == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_CAL);
						}
					}
					else if (flags.isGrievous == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_GRIEV);
						}
					}
					else if (flags.isPalpatine == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_PAL);
						}
					}
					else if (flags.isCountDooku == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_DOOKU);
						}
					}
					else if (flags.isMaul == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_DRAW);
						}
						else
						{
							PM_SetSaberMove(LS_DRAW_MAUL);
						}
					}
					else
					{
						PM_SetSaberMove(LS_DRAW);
					}
				}
				else
				{
					PM_SetSaberMove(LS_DRAW);
				}
			}
			else
			{
				if (g_SerenityJediEngineMode->integer)
				{
					if (g_SerenityJediEngineMode->integer == 2)
					{
						//AMD Mode
						if (!g_noIgniteTwirl->integer &&
							!is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !IsSurrendering(pm->gent)) //twirl on
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isYoda == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_YODA);
									}
								}
								else if (flags.isVader == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_VADER);
									}
								}
								else if (flags.isGalenMarek == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GALEN);
									}
								}
								else if (flags.isKyloRen == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_REN);
									}
								}
								else if (flags.isCalKestis == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_CAL);
									}
								}
								else if (flags.isGrievous == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GRIEV);
									}
								}
								else if (flags.isPalpatine == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_PAL);
									}
								}
								else if (flags.isCountDooku == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_DOOKU);
									}
								}
								else if (flags.isMaul == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_MAUL);
									}
								}
								else
								{
									PM_SetSaberMove(LS_DRAW);
								}
							}
							else
							{
								PM_SetSaberMove(LS_DRAW);
							}
						}
						else
						{
							if ((pm->ps->legsAnim == BOTH_WALK_STAFF
								|| pm->ps->legsAnim == BOTH_WALK_DUAL
								|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
								|| pm->ps->legsAnim == BOTH_WALK1
								|| pm->ps->legsAnim == BOTH_WALK1_YODA
								|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
								|| pm->ps->legsAnim == BOTH_WALK1_VADER
								|| pm->ps->legsAnim == BOTH_WALK1_GALEN
								|| pm->ps->legsAnim == BOTH_WALK1_OBI3
								|| pm->ps->legsAnim == BOTH_WALK1_REN
								|| pm->ps->legsAnim == BOTH_WALK1_REY
								|| pm->ps->legsAnim == BOTH_WALK1_JANGO
								|| pm->ps->legsAnim == BOTH_WALK1_BDROID
								|| pm->ps->legsAnim == BOTH_WALK1_CAL
								|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK1_PAL
								|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK1_MAUL
								|| pm->ps->legsAnim == BOTH_WALKBACK1
								|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
								|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2
								|| pm->ps->legsAnim == BOTH_WALK2_YODA
								|| pm->ps->legsAnim == BOTH_WALK2_VADER
								|| pm->ps->legsAnim == BOTH_WALK2_GALEN
								|| pm->ps->legsAnim == BOTH_WALK2_OBI3
								|| pm->ps->legsAnim == BOTH_WALK2_REN
								|| pm->ps->legsAnim == BOTH_WALK2_REY
								|| pm->ps->legsAnim == BOTH_WALK2_JANGO
								|| pm->ps->legsAnim == BOTH_WALK2_BDROID
								|| pm->ps->legsAnim == BOTH_WALK2_CAL
								|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2_PAL
								|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK2_MAUL
								//////////////////////////////////////////
									// ANAKIN
								|| pm->ps->legsAnim == BOTH_WALK1_ANI
								|| pm->ps->legsAnim == BOTH_WALK2_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
								//////////////////////////////////////////
									// BENKENOBI
								|| pm->ps->legsAnim == BOTH_WALK1_BEN
								|| pm->ps->legsAnim == BOTH_WALK2_BEN
								|| pm->ps->legsAnim == BOTH_WALKBACK2
								|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
								|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV)
								&& pm->ps->saberBlockingTime < cg.time
								&& !is_holding_block_button_and_attack
								&& !is_holding_block_button
								&& !is_walking_and_blocking
								&& !IsSurrendering(pm->gent))
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !IsSurrendering(pm->gent))
							{
								if (flags.isYoda == qtrue)
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_LEGS, pm->ps->legsAnim, set_flags);
								}
								else
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
								}
							}
							else
							{
								if (!IsSurrendering(pm->gent))
								{
									PM_SetSaberMove(LS_READY);
								}
							}
						}
					}
					else
					{
						//MD Mode
						if (!g_noIgniteTwirl->integer &&
							!is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !IsSurrendering(pm->gent)) //twirl on
						{
							if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
							{
								if (flags.isYoda == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_YODA);
									}
								}
								else if (flags.isVader == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_VADER);
									}
								}
								else if (flags.isGalenMarek == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GALEN);
									}
								}
								else if (flags.isKyloRen == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_REN);
									}
								}
								else if (flags.isCalKestis == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_CAL);
									}
								}
								else if (flags.isGrievous == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_GRIEV);
									}
								}
								else if (flags.isPalpatine == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_PAL);
									}
								}
								else if (flags.isCountDooku == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_DOOKU);
									}
								}
								else if (flags.isMaul == qtrue)
								{
									if (PM_RunningAnim(pm->ps->legsAnim))
									{
										//PM_SetSaberMove(LS_DRAW);
									}
									else
									{
										PM_SetSaberMove(LS_DRAW_MAUL);
									}
								}
								else
								{
									PM_SetSaberMove(LS_DRAW);
								}
							}
							else
							{
								PM_SetSaberMove(LS_DRAW);
							}
						}
						else
						{
							if ((pm->ps->legsAnim == BOTH_WALK_STAFF
								|| pm->ps->legsAnim == BOTH_WALK_DUAL
								|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
								|| pm->ps->legsAnim == BOTH_WALK1
								|| pm->ps->legsAnim == BOTH_WALK1_VADER
								|| pm->ps->legsAnim == BOTH_WALK1_GALEN
								|| pm->ps->legsAnim == BOTH_WALK1_OBI3
								|| pm->ps->legsAnim == BOTH_WALK1_REN
								|| pm->ps->legsAnim == BOTH_WALK1_REY
								|| pm->ps->legsAnim == BOTH_WALK1_JANGO
								|| pm->ps->legsAnim == BOTH_WALK1_BDROID
								|| pm->ps->legsAnim == BOTH_WALK1_CAL
								|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK1_PAL
								|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK1_MAUL
								|| pm->ps->legsAnim == BOTH_WALK1_YODA
								|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
								|| pm->ps->legsAnim == BOTH_WALKBACK1
								|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
								|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2
								|| pm->ps->legsAnim == BOTH_WALK2_VADER
								|| pm->ps->legsAnim == BOTH_WALK2_GALEN
								|| pm->ps->legsAnim == BOTH_WALK2_OBI3
								|| pm->ps->legsAnim == BOTH_WALK2_REN
								|| pm->ps->legsAnim == BOTH_WALK2_REY
								|| pm->ps->legsAnim == BOTH_WALK2_JANGO
								|| pm->ps->legsAnim == BOTH_WALK2_BDROID
								|| pm->ps->legsAnim == BOTH_WALK2_CAL
								|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2_PAL
								|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK2_MAUL
								|| pm->ps->legsAnim == BOTH_WALK2_YODA
								//////////////////////////////////////////
									// ANAKIN
								|| pm->ps->legsAnim == BOTH_WALK1_ANI
								|| pm->ps->legsAnim == BOTH_WALK2_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
								//////////////////////////////////////////
									// BENKENOBI
								|| pm->ps->legsAnim == BOTH_WALK1_BEN
								|| pm->ps->legsAnim == BOTH_WALK2_BEN
								|| pm->ps->legsAnim == BOTH_WALKBACK2
								|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
								|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV)
								&& pm->ps->saberBlockingTime < cg.time
								&& !is_holding_block_button_and_attack
								&& !is_holding_block_button
								&& !is_walking_and_blocking
								&& !IsSurrendering(pm->gent))
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !IsSurrendering(pm->gent))
							{
								if (flags.isYoda == qtrue)
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_LEGS, pm->ps->legsAnim, set_flags);
								}
								else
								{
									//running w/1-handed weapon uses full-body anim
									int set_flags = SETANIM_FLAG_NORMAL;
									if (PM_LandingAnim(pm->ps->torsoAnim))
									{
										set_flags = SETANIM_FLAG_OVERRIDE;
									}
									PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
								}
							}
							else
							{
								if (!IsSurrendering(pm->gent))
								{
									PM_SetSaberMove(LS_READY);
								}
							}
						}
					}
				}
				else
				{
					//JKA Mode
					if (!g_noIgniteTwirl->integer &&
						!is_holding_block_button_and_attack
						&& !is_holding_block_button
						&& !IsSurrendering(pm->gent)) //twirl on
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isYoda == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_YODA);
								}
							}
							else if (flags.isVader == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_VADER);
								}
							}
							else if (flags.isGalenMarek == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_GALEN);
								}
							}
							else if (flags.isKyloRen == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_REN);
								}
							}
							else if (flags.isCalKestis == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_CAL);
								}
							}
							else if (flags.isGrievous == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_GRIEV);
								}
							}
							else if (flags.isPalpatine == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_PAL);
								}
							}
							else if (flags.isCountDooku == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_DOOKU);
								}
							}
							else if (flags.isMaul == qtrue)
							{
								if (PM_RunningAnim(pm->ps->legsAnim))
								{
									//PM_SetSaberMove(LS_DRAW);
								}
								else
								{
									PM_SetSaberMove(LS_DRAW_MAUL);
								}
							}
							else
							{
								PM_SetSaberMove(LS_DRAW);
							}
						}
						else
						{
							PM_SetSaberMove(LS_DRAW);
						}
					}
					else
					{
						if ((pm->ps->legsAnim == BOTH_WALK_STAFF
							|| pm->ps->legsAnim == BOTH_WALK_DUAL
							|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
							|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
							|| pm->ps->legsAnim == BOTH_WALK1
							|| pm->ps->legsAnim == BOTH_WALK1_VADER
							|| pm->ps->legsAnim == BOTH_WALK1_GALEN
							|| pm->ps->legsAnim == BOTH_WALK1_OBI3
							|| pm->ps->legsAnim == BOTH_WALK1_REN
							|| pm->ps->legsAnim == BOTH_WALK1_REY
							|| pm->ps->legsAnim == BOTH_WALK1_JANGO
							|| pm->ps->legsAnim == BOTH_WALK1_BDROID
							|| pm->ps->legsAnim == BOTH_WALK1_CAL
							|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK1_PAL
							|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK1_MAUL
							|| pm->ps->legsAnim == BOTH_WALK1_YODA
							|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
							|| pm->ps->legsAnim == BOTH_WALKBACK1
							|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
							|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2
							|| pm->ps->legsAnim == BOTH_WALK2_VADER
							|| pm->ps->legsAnim == BOTH_WALK2_GALEN
							|| pm->ps->legsAnim == BOTH_WALK2_OBI3
							|| pm->ps->legsAnim == BOTH_WALK2_REN
							|| pm->ps->legsAnim == BOTH_WALK2_REY
							|| pm->ps->legsAnim == BOTH_WALK2_JANGO
							|| pm->ps->legsAnim == BOTH_WALK2_BDROID
							|| pm->ps->legsAnim == BOTH_WALK2_CAL
							|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2_PAL
							|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK2_MAUL
							|| pm->ps->legsAnim == BOTH_WALK2_YODA
							//////////////////////////////////////////
								// ANAKIN
							|| pm->ps->legsAnim == BOTH_WALK1_ANI
							|| pm->ps->legsAnim == BOTH_WALK2_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
							//////////////////////////////////////////
								// BENKENOBI
							|| pm->ps->legsAnim == BOTH_WALK1_BEN
							|| pm->ps->legsAnim == BOTH_WALK2_BEN
							|| pm->ps->legsAnim == BOTH_WALKBACK2
							|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
							|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV)
							&& pm->ps->saberBlockingTime < cg.time
							&& !is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !is_walking_and_blocking
							&& !IsSurrendering(pm->gent))
						{
							//running w/1-handed weapon uses full-body anim
							int set_flags = SETANIM_FLAG_NORMAL;
							if (PM_LandingAnim(pm->ps->torsoAnim))
							{
								set_flags = SETANIM_FLAG_OVERRIDE;
							}
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !IsSurrendering(pm->gent))
						{
							if (flags.isYoda == qtrue)
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_LEGS, pm->ps->legsAnim, set_flags);
							}
							else
							{
								//running w/1-handed weapon uses full-body anim
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
						}
						else
						{
							if (!IsSurrendering(pm->gent))
							{
								PM_SetSaberMove(LS_READY);
							}
						}
					}
				}
			}
		}
		return;
	}
	if (!pm->ps->SaberActive() && pm->ps->SaberLength())
	{
		if (!G_IsRidingVehicle(pm->gent))
		{
			if (pm->ps->clientNum >= MAX_CLIENTS && !PM_ControlledByPlayer())
			{
				if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
				{
					if (flags.isYoda == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_YODA);
						}
					}
					else if (flags.isVader == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_VADER);
						}
					}
					else if (flags.isGalenMarek == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_GALEN);
						}
					}
					else if (flags.isKyloRen == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_REN);
						}
					}
					else if (flags.isCalKestis == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_CAL);
						}
					}
					else if (flags.isPalpatine == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_PAL);
						}
					}
					else if (flags.isCountDooku == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_DOOKU);
						}
					}
					else if (flags.isMaul == qtrue)
					{
						if (PM_RunningAnim(pm->ps->legsAnim))
						{
							//PM_SetSaberMove(LS_PUTAWAY);
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY_MAUL);
						}
					}
					else
					{
						PM_SetSaberMove(LS_PUTAWAY);
					}
				}
				else
				{
					PM_SetSaberMove(LS_PUTAWAY);
				}
			}
			else
			{
				if (!g_noIgniteTwirl->integer && !IsSurrendering(pm->gent)) //twirl on
				{
					if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
					{
						if (flags.isYoda == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_YODA);
							}
						}
						else if (flags.isVader == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_VADER);
							}
						}
						else if (flags.isGalenMarek == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_GALEN);
							}
						}
						else if (flags.isKyloRen == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_REN);
							}
						}
						else if (flags.isCalKestis == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_CAL);
							}
						}
						else if (flags.isPalpatine == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_PAL);
							}
						}
						else if (flags.isCountDooku == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_DOOKU);
							}
						}
						else if (flags.isMaul == qtrue)
						{
							if (PM_RunningAnim(pm->ps->legsAnim))
							{
								//PM_SetSaberMove(LS_PUTAWAY);
							}
							else
							{
								PM_SetSaberMove(LS_PUTAWAY_MAUL);
							}
						}
						else
						{
							PM_SetSaberMove(LS_PUTAWAY);
						}
					}
					else
					{
						PM_SetSaberMove(LS_PUTAWAY);
					}
				}
				else
				{
					if (!IsSurrendering(pm->gent))
					{
						if (g_SerenityJediEngineMode->integer)
						{
							if (g_SerenityJediEngineMode->integer == 2)
							{
								//AMD Mode
								if (!IsSurrendering(pm->gent))
								{
									if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
									{
										if (flags.isYoda == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isVader == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isGalenMarek == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isJango == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_JANGO, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isBattleDroid == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_BDROID, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isCalKestis == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_CAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isGrievous == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_GRIEV, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isPalpatine == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_PAL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else if (flags.isMaul == qtrue)
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
										else
										{
											PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
										}
									}
									else
									{
										PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND1IDLE1, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
									}
								}
							}
							else
							{
								//MD Mode
								//
							}
						}
						else
						{
							//JKA Mode
							//
						}
					}
				}
			}
		}
		return;
	}

	if (pm->ps->weaponTime > 0)
	{
		// weapon is already busy.
		if (pm->ps->torsoAnim == BOTH_TOSS1
			|| pm->ps->torsoAnim == BOTH_TOSS2)
		{
			//in toss
			if (!pm->ps->torsoAnimTimer)
			{
				//weird, get out of it, I guess
				PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			}
		}
		return;
	}

	if (pm->ps->weaponstate == WEAPON_READY ||
		pm->ps->weaponstate == WEAPON_CHARGING ||
		pm->ps->weaponstate == WEAPON_CHARGING_ALT)
	{
		//ready
		if (pm->ps->weapon == WP_SABER && pm->ps->SaberLength() && (pm->ps->SaberActive() || !g_noIgniteTwirl->integer
			&& !is_holding_block_button))
		{
			//saber is on
			// Select the proper idle Lightsaber attack move from the chart.
			if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
			{
				PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
			}
			else
			{
				if (PM_JumpingAnim(pm->ps->legsAnim)
					|| PM_LandingAnim(pm->ps->legsAnim)
					|| PM_InCartwheel(pm->ps->legsAnim)
					|| PM_FlippingAnim(pm->ps->legsAnim))
				{
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
				}
				else
				{
					if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
						BOTH_BUTTON_HOLD)
					{
						//using something
						if (!pm->ps->useTime)
						{
							//stopped holding it, release
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						} //else still holding, leave it as it is
					}
					else
					{
						//This controls saber movement anims //JaceSolaris
						if ((pm->ps->legsAnim == BOTH_WALK_STAFF
							|| pm->ps->legsAnim == BOTH_WALK_DUAL
							|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
							|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
							|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
							|| pm->ps->legsAnim == BOTH_WALK1
							|| pm->ps->legsAnim == BOTH_WALK1_VADER
							|| pm->ps->legsAnim == BOTH_WALK1_GALEN
							|| pm->ps->legsAnim == BOTH_WALK1_OBI3
							|| pm->ps->legsAnim == BOTH_WALK1_REN
							|| pm->ps->legsAnim == BOTH_WALK1_REY
							|| pm->ps->legsAnim == BOTH_WALK1_JANGO
							|| pm->ps->legsAnim == BOTH_WALK1_BDROID
							|| pm->ps->legsAnim == BOTH_WALK1_CAL
							|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK1_PAL
							|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK1_MAUL
							|| pm->ps->legsAnim == BOTH_WALK1_YODA
							|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
							|| pm->ps->legsAnim == BOTH_WALKBACK1
							|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
							|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2
							|| pm->ps->legsAnim == BOTH_WALK2_VADER
							|| pm->ps->legsAnim == BOTH_WALK2_GALEN
							|| pm->ps->legsAnim == BOTH_WALK2_OBI3
							|| pm->ps->legsAnim == BOTH_WALK2_REN
							|| pm->ps->legsAnim == BOTH_WALK2_REY
							|| pm->ps->legsAnim == BOTH_WALK2_JANGO
							|| pm->ps->legsAnim == BOTH_WALK2_BDROID
							|| pm->ps->legsAnim == BOTH_WALK2_CAL
							|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
							|| pm->ps->legsAnim == BOTH_WALK2_PAL
							|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
							|| pm->ps->legsAnim == BOTH_WALK2_MAUL
							|| pm->ps->legsAnim == BOTH_WALK2_YODA
							//////////////////////////////////////////
								// ANAKIN
							|| pm->ps->legsAnim == BOTH_WALK1_ANI
							|| pm->ps->legsAnim == BOTH_WALK2_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
							|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
							//////////////////////////////////////////
								// BENKENOBI
							|| pm->ps->legsAnim == BOTH_WALK1_BEN
							|| pm->ps->legsAnim == BOTH_WALK2_BEN
							|| pm->ps->legsAnim == BOTH_WALKBACK2
							|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
							|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV)
							&& pm->ps->saberBlockingTime < cg.time
							&& !is_holding_block_button_and_attack
							&& !is_holding_block_button
							&& !is_walking_and_blocking
							&& !IsSurrendering(pm->gent))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else if (PM_RunningAnim(pm->ps->legsAnim) && pm->ps->saberBlockingTime < cg.time && !
							IsSurrendering(pm->gent))
						{
							//running w/1-handed weapon uses full-body anim
							PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
						}
						else
						{
							PM_SetSaberMove(LS_READY);
						}
					}
				}
			}
		}
		else if (TorsoAgainstWindTest(pm->gent))
		{
		}
		else
		{
			// new method of handling torso anims based on legs anims, to allow for more fluid transitions between torso and legs anims
			PM_TorsoAnimLightsaberFromLegs(pm);// compiler limit hit moving to a helper function

			if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
			{
				PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
			}
			else
			{
				if (PM_JumpingAnim(pm->ps->legsAnim)
					|| PM_LandingAnim(pm->ps->legsAnim)
					|| PM_InCartwheel(pm->ps->legsAnim)
					|| PM_FlippingAnim(pm->ps->legsAnim))
				{
					PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
				}
				else
				{
					if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) && pm->ps->torsoAnim ==
						BOTH_BUTTON_HOLD)
					{
						//using something
						if (!pm->ps->useTime)
						{
							//stopped holding it, release
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
								SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						} //else still holding, leave it as it is
					}
					else
					{
						PM_SetSaberMove(LS_READY);
					}
				}
			}
		}
	}

	// *********************************************************
	// WEAPON_IDLE
	// *********************************************************

	else if (pm->ps->weaponstate == WEAPON_IDLE)
	{
		gentity_t* gent = pm->gent;

		if (gent && TorsoAgainstWindTest(gent))
		{
			// wind anim active, do nothing else
		}
		else if (pm->ps->legsAnim == BOTH_GUARD_LOOKAROUND1)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_LOOKAROUND1, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if ((pm->ps->legsAnim == BOTH_GUARD_IDLE1 || pm->ps->legsAnim == BOTH_GUARD_IDLE1_BDROID || pm->ps->legsAnim == BOTH_GUARD_IDLE1_JANGO))
		{
			if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
			{
				if (flags.isBattleDroid == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_BDROID, SETANIM_FLAG_NORMAL);
				}
				else if (flags.isJango == qtrue)
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1_JANGO, SETANIM_FLAG_NORMAL);
				}
				else
				{
					PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
				}
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, BOTH_GUARD_IDLE1, SETANIM_FLAG_NORMAL);
			}
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND1IDLE1
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_YODA
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_JANGO
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_BDROID
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND1IDLE1_MAUL
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND9IDLE1_MD
			|| (pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_GRIEV || pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_MD)
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_DUELS
			|| pm->ps->legsAnim == BOTH_STAND_SABER_ON_IDLE_STAFF
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_ANI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_VADER
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GALEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MD
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_LUKE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_GON
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_MACE
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_KOTOR
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_DF2
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_OBI3
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_REY
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_CAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_PAL
			|| pm->ps->legsAnim == BOTH_STAND2IDLE1_BEN
			|| pm->ps->legsAnim == BOTH_STAND2IDLE2
			|| (pm->ps->legsAnim == BOTH_STAND3IDLE1 || pm->ps->legsAnim == BOTH_STAND3IDLE1_BDROID || pm->ps->legsAnim == BOTH_STAND3IDLE1_JANGO)
			|| pm->ps->legsAnim == BOTH_STAND5IDLE1
			|| pm->ps->legsAnim == BOTH_MENUIDLE1
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK
			|| pm->ps->legsAnim == BOTH_STANDYODAIDLE_STICK_YODA
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2 || pm->ps->legsAnim == TORSO_WEAPONIDLE2_JANGO || pm->ps->legsAnim == TORSO_WEAPONIDLE2_REB || pm->ps->legsAnim == TORSO_WEAPONIDLE2_CLO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE2P || pm->ps->legsAnim == TORSO_WEAPONIDLE2P_JANGO)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE3 || pm->ps->legsAnim == TORSO_WEAPONIDLE3_BDROID)
			|| (pm->ps->legsAnim == TORSO_WEAPONIDLE4 || pm->ps->legsAnim == TORSO_WEAPONIDLE4_BDROID)
			|| pm->ps->legsAnim == BOTH_STANCE_MINIGUN
			|| pm->ps->legsAnim == BOTH_STANCE_READY_MINIGUN_IDLE
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_ANI
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_VADER
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_OBI
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_DF2
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_OBI3
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_REN
			|| pm->ps->legsAnim == BOTH_SABERSINGLECROUCH_REY
			|| (pm->ps->legsAnim == BOTH_SABERDUALCROUCH || pm->ps->legsAnim == BOTH_SABERDUALCROUCH_GALEN || pm->ps->legsAnim == BOTH_SABERDUALCROUCH_DF2 || pm->ps->legsAnim == BOTH_SABERDUALCROUCH_KOTOR)
			|| (pm->ps->legsAnim == BOTH_SABERSTAFFCROUCH || pm->ps->legsAnim == BOTH_SABERSTAFFCROUCH_BDROID || pm->ps->legsAnim == BOTH_SABERSTAFFCROUCH_KOTOR)
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_JANGO
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_JANGO
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_FORWARD_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_JANGO
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_BACK_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_YODA
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_VADER
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_REY
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_LEFT_DOOKU
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_RIGHT_ANI
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_FORWARD_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_BACK_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_RIGHT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_DUAL_LEFT_GRIEV
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_FORWARD_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_BACK_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_RIGHT_MAUL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_BEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_GALEN
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_CAL
			|| pm->ps->legsAnim == BOTH_STAND_BLOCKING_ON_STAFF_LEFT_MAUL)
		{
			PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND2TO4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND2TO4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND4TO2)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4TO2, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else if (pm->ps->legsAnim == BOTH_STAND4)
		{
			PM_SetAnim(pm, SETANIM_TORSO, BOTH_STAND4, SETANIM_FLAG_NORMAL);
			pm->ps->saberMove = LS_READY;
		}
		else
		{
			qboolean saber_in_air = qtrue;

			if (pm->ps->saberInFlight)
			{
				if (PM_SaberInBrokenParry(pm->ps->saberMove) ||
					pm->ps->saberBlocked == BLOCKED_PARRY_BROKEN ||
					PM_DodgeAnim(pm->ps->torsoAnim))
				{
					saber_in_air = qfalse;
				}

				if (pm->ps->saberEntityNum > 0 && pm->ps->saberEntityNum < ENTITYNUM_NONE)
				{
					gentity_t* saberEnt = &g_entities[pm->ps->saberEntityNum];

					if (saberEnt->inuse && saberEnt->s.pos.trType == TR_STATIONARY)
					{
						saber_in_air = qfalse;
					}
				}
			}

			if (pm->ps->saberInFlight &&
				saber_in_air &&
				(!pm->ps->dualSabers || !pm->ps->saber[1].Active()))
			{
				if (!PM_ForceAnim(pm->ps->torsoAnim) || pm->ps->torsoAnimTimer < 300)
				{
					if (pm->ps->torsoAnim != BOTH_LOSE_SABER || !pm->ps->torsoAnimTimer)
					{
						if (g_ActivateAnimationStyle && g_ActivateAnimationStyle->integer == 1)
						{
							if (flags.isYoda == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_YODA, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isVader == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_VADER, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isGalenMarek == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_GALEN, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else if (flags.isMaul == qtrue)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL_MAUL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
							else
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							PM_SetAnim(pm, SETANIM_TORSO, BOTH_SABERPULL, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
						}
					}
				}
			}
			else
			{
				// saber is on, idle logic
				if (gent && gent->client)
				{
					if (!G_InCinematicSaberAnim(gent))
					{
						gent->client->ps.SaberDeactivateTrail(0);
					}
				}

				if (pm->ps->saberMove > LS_READY && pm->ps->saberMove < LS_MOVE_MAX)
				{
					PM_SetSaberMove(saberMoveData[pm->ps->saberMove].chain_idle);
				}
				else
				{
					if (PM_JumpingAnim(pm->ps->legsAnim) ||
						PM_LandingAnim(pm->ps->legsAnim) ||
						PM_InCartwheel(pm->ps->legsAnim) ||
						PM_FlippingAnim(pm->ps->legsAnim))
					{
						PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
					}
					else
					{
						if ((pm->ps->clientNum < MAX_CLIENTS || PM_ControlledByPlayer()) &&
							pm->ps->torsoAnim == BOTH_BUTTON_HOLD)
						{
							if (!pm->ps->useTime)
							{
								PM_SetAnim(pm, SETANIM_TORSO, BOTH_BUTTON_RELEASE,
									SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
							}
						}
						else
						{
							if ((pm->ps->legsAnim == BOTH_WALK_STAFF
								|| pm->ps->legsAnim == BOTH_WALK_DUAL
								|| (pm->ps->legsAnim == BOTH_WALKBACK_STAFF || pm->ps->legsAnim == BOTH_WALKBACK_STAFF_MAUL)
								|| (pm->ps->legsAnim == BOTH_WALKBACK_DUAL || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_GALEN || pm->ps->legsAnim == BOTH_WALKBACK_DUAL_MAUL)
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_AMD
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_BEN
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_PAL
								|| pm->ps->legsAnim == BOTH_WALK_STAFF_MAUL
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_AMD
								|| pm->ps->legsAnim == BOTH_WALK1
								|| pm->ps->legsAnim == BOTH_WALK1_VADER
								|| pm->ps->legsAnim == BOTH_WALK1_GALEN
								|| pm->ps->legsAnim == BOTH_WALK1_OBI3
								|| pm->ps->legsAnim == BOTH_WALK1_REN
								|| pm->ps->legsAnim == BOTH_WALK1_REY
								|| pm->ps->legsAnim == BOTH_WALK1_JANGO
								|| pm->ps->legsAnim == BOTH_WALK1_BDROID
								|| pm->ps->legsAnim == BOTH_WALK1_CAL
								|| pm->ps->legsAnim == BOTH_WALK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK1_PAL
								|| pm->ps->legsAnim == BOTH_WALK1_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK1_MAUL
								|| pm->ps->legsAnim == BOTH_WALK1_YODA
								|| (pm->ps->legsAnim == BOTH_WALK1_MDA || pm->ps->legsAnim == BOTH_WALK1_MDA_PAL || pm->ps->legsAnim == BOTH_WALK1_MDA_BDROID)
								|| pm->ps->legsAnim == BOTH_WALKBACK1
								|| pm->ps->legsAnim == BOTH_WALKBACK1_VADER
								|| pm->ps->legsAnim == BOTH_WALKBACK1_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2
								|| pm->ps->legsAnim == BOTH_WALK2_VADER
								|| pm->ps->legsAnim == BOTH_WALK2_GALEN
								|| pm->ps->legsAnim == BOTH_WALK2_OBI3
								|| pm->ps->legsAnim == BOTH_WALK2_REN
								|| pm->ps->legsAnim == BOTH_WALK2_REY
								|| pm->ps->legsAnim == BOTH_WALK2_JANGO
								|| pm->ps->legsAnim == BOTH_WALK2_BDROID
								|| pm->ps->legsAnim == BOTH_WALK2_CAL
								|| pm->ps->legsAnim == BOTH_WALK2_GRIEV
								|| pm->ps->legsAnim == BOTH_WALK2_PAL
								|| pm->ps->legsAnim == BOTH_WALK2_DOOKU
								|| pm->ps->legsAnim == BOTH_WALK2_MAUL
								|| pm->ps->legsAnim == BOTH_WALK2_YODA
								//////////////////////////////////////////
									// ANAKIN
								|| pm->ps->legsAnim == BOTH_WALK1_ANI
								|| pm->ps->legsAnim == BOTH_WALK2_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_ANI
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_GALEN
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_BDROID
								|| pm->ps->legsAnim == BOTH_WALK_DUAL_MAUL
								//////////////////////////////////////////
									// BENKENOBI
								|| pm->ps->legsAnim == BOTH_WALK1_BEN
								|| pm->ps->legsAnim == BOTH_WALK2_BEN
								|| pm->ps->legsAnim == BOTH_WALKBACK2
								|| pm->ps->legsAnim == BOTH_WALKBACK2_YODA
								|| pm->ps->legsAnim == BOTH_WALKBACK2_GRIEV)
								&& pm->ps->saberBlockingTime < cg.time
								&& !is_holding_block_button_and_attack
								&& !is_holding_block_button
								&& !is_walking_and_blocking
								&& !(gent && IsSurrendering(gent)))
							{
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else if (PM_RunningAnim(pm->ps->legsAnim) &&
								pm->ps->saberBlockingTime < cg.time &&
								!(gent && IsSurrendering(gent)))
							{
								int set_flags = SETANIM_FLAG_NORMAL;
								if (PM_LandingAnim(pm->ps->torsoAnim))
								{
									set_flags = SETANIM_FLAG_OVERRIDE;
								}
								PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, set_flags);
							}
							else
							{
								PM_SetSaberMove(LS_READY);
							}
						}
					}
				}
			}
		}
	}
}
// --- Funktion PM_TorsoAnimFromLegs: bg_panimate.cpp:8246-8249
static void PM_TorsoAnimFromLegs(pmove_t* pm, qboolean weaponBusy)
{
	PM_ApplyTorsoMap(pm, weaponBusy, qfalse);
}
// --- Funktion PM_TorsoAnimLightsaberFromLegs: bg_panimate.cpp:8240-8243
static void PM_TorsoAnimLightsaberFromLegs(pmove_t* pm)
{
	PM_ApplyTorsoMap(pm, qfalse, qtrue);
}
// --- Funktion PM_HoldTorsoAimPose: bg_panimate.cpp:8173-8183
static void PM_HoldTorsoAimPose(pmove_t* pm, const int anim)
{
	if (pm->ps->torsoAnim != anim)
	{
		PM_SetAnim(pm, SETANIM_TORSO, anim, SETANIM_FLAG_OVERRIDE | SETANIM_FLAG_HOLD);
	}
	if (pm->ps->torsoAnimTimer < 100)
	{
		pm->ps->torsoAnimTimer = 100; // keep PM_TorsoAnimFromLegs (SETANIM_FLAG_NORMAL) from replacing it
	}
}
// --- Funktion PM_DroidMelee: bg_pmove.cpp:31527-31538
qboolean PM_DroidMelee(const int npc_class)
{
	if (npc_class == CLASS_PROBE
		|| npc_class == CLASS_SEEKER
		|| npc_class == CLASS_INTERROGATOR
		|| npc_class == CLASS_SENTRY
		|| npc_class == CLASS_REMOTE)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_SwimmingAnim: bg_pmove.cpp:10968-10979
qboolean PM_SwimmingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_SWIM_IDLE1: //# Swimming Idle 1
	case BOTH_SWIMFORWARD: //# Swim forward loop
	case BOTH_SWIMBACKWARD: //# Swim backward loop
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion G_InCinematicSaberAnim: wp_saber.cpp:5266-5281
qboolean G_InCinematicSaberAnim(const gentity_t* self)
{
	if (self->NPC
		&& self->NPC->behaviorState == BS_CINEMATIC
		&& (self->client->ps.torsoAnim == BOTH_CIN_16 || self->client->ps.torsoAnim == BOTH_CIN_17))
	{
		return qtrue;
	}
	if (self->NPC
		&& self->NPC->behaviorState == BS_CINEMATIC
		&& com_outcast->integer == 0 && self->client->saberCollisions)
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion droideka_npc: AI_Character.cpp:72-88
qboolean droideka_npc(const gentity_t* ent)
{
	if (!ent || !ent->client)
	{
		return qfalse;
	}

	if (ent->NPC
		&& ent->client->NPC_class == CLASS_DROIDEKA
		&& ent->s.weapon == WP_DROIDEKA
		&& ent->s.clientNum >= MAX_CLIENTS
		&& !G_ControlledByPlayer(ent))
	{
		return qtrue;
	}
	return qfalse;
}
// --- Funktion PM_IsPistoleer: bg_panimate.cpp:9972-9990
static qboolean PM_IsPistoleer()
{
	switch (pm->ps->weapon)
	{
	case WP_BRYAR_PISTOL:
	case WP_SBD_BLASTER:
	case WP_JAWA:
	case WP_REY:
	case WP_JANGO:
	case WP_CLONEPISTOL:
	case WP_REBELBLASTER:
	case WP_BLASTER_PISTOL:
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion IsSurrendering: wp_saber.cpp:17174-17193
qboolean IsSurrendering(const gentity_t* self)
{
	if (self->s.number >= MAX_CLIENTS && !G_ControlledByPlayer(self))
	{
		return qfalse;
	}

	if (self->client->ps.weapon != WP_SABER)
	{
		return qfalse;
	}

	if (!BG_FullBodyEmoteAnim(self->client->ps.torsoAnim))
	{
		// Ignore players surrendering
		return qfalse;
	}

	return qtrue;
}
// --- Funktion PM_HandleGunnerAim: bg_panimate.cpp:10043-10063
static void PM_HandleGunnerAim(qboolean is_walking_and_blocking)
{
	// Only apply to gunner-type weapons
	if (PM_CanAimGun() == qfalse)
	{
		return;
	}

	if (is_walking_and_blocking)
	{// If the player is walking and blocking, we want to apply any aim adjustments
		if (!(pm->ps->communicatingflags & (1u << CF_AIMINGGUN)))
		{
			pm->ps->communicatingflags |= (1u << CF_AIMINGGUN);

			if (pm->ps->clientNum >= 0 && pm->ps->clientNum < MAX_CLIENTS)
			{
				g_entities[pm->ps->clientNum].client->IsAiming = qtrue;
			}
		}
	}
}
// --- Funktion PM_LandingAnim: bg_pmove.cpp:10338-10362
qboolean PM_LandingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_LAND1: //# Landing (from in air loop)
	case BOTH_LAND1_ANI: //# Landing (from in air loop)
	case BOTH_LAND1_YODA: //# Landing (from in air loop)
	case BOTH_LAND1_VADER:
	case BOTH_LAND1_GALEN:
	case BOTH_LAND1_MAUL:
	case BOTH_LAND2: //# Landing Hard (from a great height)
	case BOTH_LANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_LANDLEFT1: //# Landing left(from in air loop)
	case BOTH_LANDRIGHT1: //# Landing right(from in air loop)
	case BOTH_FORCELAND1: //# Landing (from in air loop)
	case BOTH_FORCELAND1_VADER:
	case BOTH_FORCELAND1_PAL:
	case BOTH_FORCELANDBACK1: //# Landing backwards(from in air loop)
	case BOTH_FORCELANDLEFT1: //# Landing left(from in air loop)
	case BOTH_FORCELANDRIGHT1: //# Landing right(from in air loop)
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_RemoveGunnerAimFlag: bg_panimate.cpp:10071-10095
void PM_RemoveGunnerAimFlag(qboolean removeFlag)
{
	// ----------------------------------------------------------------------
	// Safety: validate pm and pm->ps
	// ----------------------------------------------------------------------
	if (pm == NULL || pm->ps == NULL)
	{
		Com_Printf("PM_RemoveGunnerAimFlag ERROR: pm or pm->ps is NULL\n");
		return;
	}

	// ----------------------------------------------------------------------
	// Only remove sprint flags when explicitly requested
	// ----------------------------------------------------------------------
	if (removeFlag == qtrue)
	{
		// Check if any gunner aim flag is active
		if ((pm->ps->communicatingflags & (1 << CF_AIMINGGUN)) != 0)
		{
			// Clear aiming gun flag
			pm->ps->communicatingflags &= ~(1 << CF_AIMINGGUN);
			g_entities[pm->ps->clientNum].client->IsAiming = qfalse;
		}
	}
}
// --- Funktion NPC_AttackDebounceForWeapon: NPC_combat.cpp:2161-2188
int NPC_AttackDebounceForWeapon()
{
	switch (NPC->client->ps.weapon)
	{
	case WP_SABER:
	{
		if (NPC->client->NPC_class == CLASS_KYLE
			&& NPC->spawnflags & 1)
		{
			return Q_irand(1500, 5000);
		}
		return 0;
	}

	case WP_BOT_LASER:

		if (g_spskill->integer == 0)
			return 2000;

		if (g_spskill->integer == 1)
			return 1500;

		return 1000;

	default:
		return NPCInfo->burstSpacing + Q_irand(800, 1500); //was 100 by default
	}
}
// --- Funktion PA_Animationstyletable: bg_panimate.cpp:154-197
static animFlags_t PA_Animationstyletable(const pmove_t* pm)
{
	animFlags_t flags{};
	if (!pm || !pm->gent || !pm->gent->client)
	{
		Com_Printf("PA_Animationstyletable: pm or pm->gent->client is null\n");
		return flags;
	}

	const int style = pm->gent->client->animationstyle;

	// Helper macro: match either client style or cvar override
#define MATCH(s) (style == (s)) // the character's own style only: g_animationstyle no longer overrides it (DH 2026-11-02)

	if (MATCH(CS_DEFAULT))        flags.isDefault = qtrue;
	if (MATCH(CS_ANAKIN))         flags.isAnakin = qtrue;
	if (MATCH(CS_BATTLEDROID))    flags.isBattleDroid = qtrue;
	if (MATCH(CS_BENKENOBI))      flags.isBenKenobi = qtrue;
	if (MATCH(CS_CAL_KESTIS))     flags.isCalKestis = qtrue;
	if (MATCH(CS_CLONETROOPER))   flags.isCloneTrooper = qtrue;
	if (MATCH(CS_DARKFORCES2))    flags.isDarkForces2 = qtrue;
	if (MATCH(CS_COUNT_DOOKU))    flags.isCountDooku = qtrue;
	if (MATCH(CS_GALEN_MAREK))    flags.isGalenMarek = qtrue;
	if (MATCH(CS_QUI_GON_JINN))   flags.isQuiGonJinn = qtrue;
	if (MATCH(CS_GRIEVOUS))       flags.isGrievous = qtrue;
	if (MATCH(CS_JANGO))          flags.isJango = qtrue;
	if (MATCH(CS_KOTOR))          flags.isKotor = qtrue;
	if (MATCH(CS_LUKE_SKYWALKER)) flags.isLukeSkywalker = qtrue;
	if (MATCH(CS_MACE_WINDU))     flags.isMaceWindu = qtrue;
	if (MATCH(CS_MAUL))           flags.isMaul = qtrue;
	if (MATCH(CS_MOVIEDUELS))     flags.isMovieDuels = qtrue;
	if (MATCH(CS_OBIWAN))         flags.isObiWan = qtrue;
	if (MATCH(CS_OBIWAN_EP3))     flags.isObiWanEP3 = qtrue;
	if (MATCH(CS_PALPATINE))      flags.isPalpatine = qtrue;
	if (MATCH(CS_REBELS))         flags.isRebels = qtrue;
	if (MATCH(CS_KYLO_REN))       flags.isKyloRen = qtrue;
	if (MATCH(CS_REY))            flags.isRey = qtrue;
	if (MATCH(CS_VADER))          flags.isVader = qtrue;
	if (MATCH(CS_YODA))           flags.isYoda = qtrue;

#undef MATCH

	return flags;
}
// --- Funktion PM_StandingAnim: bg_panimate.cpp:14151-14195
qboolean PM_StandingAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_STAND1:
	case BOTH_STAND1_BDROID:
	case BOTH_STAND2:
	case BOTH_STAND3:
	case BOTH_STAND3_BDROID:
	case BOTH_STAND4:
	case BOTH_ATTACK3:
	case BOTH_ATTACK3_BDROID:
	case BOTH_STANDYODA_STICK:
	case BOTH_STAND_SABER_ON:
	case BOTH_STAND_SABER_ON_DUELS:
	case BOTH_STAND_SABER_ON_STAFF:
	case BOTH_STAND9:
	case BOTH_STAND_BLOCKING_ON:
	case BOTH_STAND_BLOCKING_ON_BEN:
	case BOTH_STAND_BLOCKING_ON_ANI:
	case BOTH_STAND_BLOCKING_ON_YODA:
	case BOTH_STAND_BLOCKING_ON_VADER:
	case BOTH_STAND_BLOCKING_ON_GALEN:
	case BOTH_STAND_BLOCKING_ON_REY:
	case BOTH_STAND_BLOCKING_ON_JANGO:
	case BOTH_STAND_BLOCKING_ON_CAL:
	case BOTH_STAND_BLOCKING_ON_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DOOKU:
	case BOTH_STAND_BLOCKING_ON_DUAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_ANI:
	case BOTH_STAND_BLOCKING_ON_DUAL_GALEN:
	case BOTH_STAND_BLOCKING_ON_DUAL_JANGO:
	case BOTH_STAND_BLOCKING_ON_DUAL_CAL:
	case BOTH_STAND_BLOCKING_ON_DUAL_GRIEV:
	case BOTH_STAND_BLOCKING_ON_DUAL_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF:
	case BOTH_STAND_BLOCKING_ON_STAFF_BEN:
	case BOTH_STAND_BLOCKING_ON_STAFF_MAUL:
	case BOTH_STAND_BLOCKING_ON_STAFF_CAL:
	case BOTH_STAND_BLOCKING_ON_STAFF_GRIEV:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion NPC_ApplyWeaponFireDelay: NPC_combat.cpp:1683-1739
void NPC_ApplyWeaponFireDelay()
{
	if (NPC->attackDebounceTime > level.time)
	{
		//Just fired, if attacking again, must be a burst fire, so don't add delay
		//NOTE: Borg AI uses attackDebounceTime "incorrectly", so this will always return for them!
		return;
	}

	switch (client->ps.weapon)
	{
	case WP_BOT_LASER:
		NPCInfo->burstCount = 0;
		client->fireDelay = 500;
		break;

	case WP_THERMAL:
		if (client->ps.clientNum)
		{
			//NPCs delay...
			//FIXME: player should, too, but would feel weird in 1st person, even though it
			//			would look right in 3rd person.  Really should have a wind-up anim
			//			for player as he holds down the fire button to throw, then play
			//			the actual throw when he lets go...
			client->fireDelay = 700;
		}
		break;

	case WP_MELEE:
	case WP_TUSKEN_STAFF:
		if (!PM_DroidMelee(client->NPC_class))
		{
			//FIXME: should be unique per melee anim
			client->fireDelay = 300;
		}
		break;

	case WP_TUSKEN_RIFLE:
		if (!(NPCInfo->scriptFlags & SCF_ALT_FIRE))
		{
			//FIXME: should be unique per melee anim
			client->fireDelay = 300;
		}
		break;

	case WP_DROIDEKA:
		if (NPCInfo->scriptFlags & SCF_ALT_FIRE)
		{
			client->fireDelay = Q_irand(500, 1000);
		}
		break;

	default:
		client->fireDelay = 0;
		break;
	}
};
// --- Funktion BG_FullBodyEmoteAnim: bg_panimate.cpp:15391-15400
qboolean BG_FullBodyEmoteAnim(const int anim)
{
	switch (anim)
	{
	case PLAYER_SURRENDER_START:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_CanAimGun: bg_panimate.cpp:10007-10041
static qboolean PM_CanAimGun()
{
	switch (pm->ps->weapon)
	{
	case WP_BLASTER_PISTOL:
	case WP_BLASTER:
	case WP_DISRUPTOR:
	case WP_BOWCASTER:
	case WP_REPEATER:
	case WP_DEMP2:
	case WP_FLECHETTE:
	case WP_ROCKET_LAUNCHER:
	case WP_CONCUSSION:
	case WP_BATTLEDROID:
	case WP_THEFIRSTORDER:
	case WP_CLONECARBINE:
	case WP_REBELBLASTER:
	case WP_CLONERIFLE:
	case WP_CLONECOMMANDO:
	case WP_Z6_ROTARY_CANNON:
	case WP_REBELRIFLE:
	case WP_REY:
	case WP_JANGO:
	case WP_BOBA:
	case WP_CLONEPISTOL:
	case WP_BRYAR_PISTOL:
	case WP_DUAL_PISTOL:
	case WP_DUAL_CLONEPISTOL:
	case WP_TUSKEN_RIFLE:
	case WP_SBD_BLASTER:
		return qtrue;
	default:;
	}
	return qfalse;
}
// --- Funktion PM_ApplyTorsoMap: bg_panimate.cpp:8185-8237
static void PM_ApplyTorsoMap(pmove_t* pm, qboolean weaponBusy, qboolean setSaberReadyOverride)
{
	const int legs = pm->ps->legsAnim;
	const size_t count = sizeof(g_torsoMap) / sizeof(g_torsoMap[0]);

	for (size_t i = 0; i < count; ++i) {
		const TorsoMapEntry& e = g_torsoMap[i];
		if (e.legsAnim != legs) {
			continue;
		}
		// Skip lightsaber-only rows when caller is NOT the lightsaber path
		if (e.onlyForLightsaber && !setSaberReadyOverride)
		{
			continue;
		}
		// honor requireNoWeaponBusy
		if (e.requireNoWeaponBusy && weaponBusy)
		{
			continue;
		}
		// apply torsoAnim if provided
		if (e.torsoAnim >= 0)
		{
			if (e.blendMs > 0)
			{
				PM_SetAnim(pm, SETANIM_TORSO, e.torsoAnim, SETANIM_FLAG_NORMAL, e.blendMs);
			}
			else
			{
				PM_SetAnim(pm, SETANIM_TORSO, e.torsoAnim, SETANIM_FLAG_NORMAL);
			}
		}
		// apply saber ready flag if requested
		if (setSaberReadyOverride || e.setSaberReady)
		{
			if (e.saberReadyClientNonZero)
			{
				if (pm->ps->clientNum != 0)
				{
					pm->ps->saberMove = LS_READY;
				}
			}
			else
			{
				pm->ps->saberMove = LS_READY;
			}
		}
		return;
	}

	// Fallback behavior: if no mapping matched, set torso = legsAnim like original code in many cases
	PM_SetAnim(pm, SETANIM_TORSO, pm->ps->legsAnim, SETANIM_FLAG_NORMAL);
}
// --- Funktion NPC_SetAnim: NPC.cpp:3085-3178
void NPC_SetAnim(gentity_t* ent, int set_anim_parts, const int anim, const int set_anim_flags, const int i_blend)
{
	// FIXME : once torsoAnim and legsAnim are in the same structure for NCP and Players
	// rename PM_SETAnimFinal to PM_SetAnim and have both NCP and Players call PM_SetAnim

	if (!ent)
	{
		return;
	}

	if (ent->health > 0)
	{
		//don't lock anims if the guy is dead
		if (ent->client->ps.torsoAnimTimer
			&& PM_LockedAnim(ent->client->ps.torsoAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_TORSO;
		}

		if (ent->client->ps.legsAnimTimer
			&& PM_LockedAnim(ent->client->ps.legsAnim)
			&& !PM_LockedAnim(anim))
		{
			//nothing can override these special anims
			set_anim_parts &= ~SETANIM_LEGS;
		}
	}

	if (!set_anim_parts)
	{
		return;
	}

	if (ent->client->ps.stasisTime > level.time)
	{
		return;
	}

	if (ent->client->ps.stasisJediTime > level.time)
	{
		return;
	}

	if (ent->client)
	{
		//Players, NPCs
		if (set_anim_flags & SETANIM_FLAG_OVERRIDE)
		{
			if (set_anim_parts & SETANIM_TORSO)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->client->ps.torsoAnim != anim)
				{
					PM_SetTorsoAnimTimer(ent, &ent->client->ps.torsoAnimTimer, 0);
				}
			}
			if (set_anim_parts & SETANIM_LEGS)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->client->ps.legsAnim != anim)
				{
					PM_SetLegsAnimTimer(ent, &ent->client->ps.legsAnimTimer, 0);
				}
			}
		}

		PM_SetAnimFinal(&ent->client->ps.torsoAnim, &ent->client->ps.legsAnim, set_anim_parts, anim, set_anim_flags,
			&ent->client->ps.torsoAnimTimer, &ent->client->ps.legsAnimTimer, ent, i_blend);
	}
	else
	{
		//bodies, etc.
		if (set_anim_flags & SETANIM_FLAG_OVERRIDE)
		{
			if (set_anim_parts & SETANIM_TORSO)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->s.torsoAnim != anim)
				{
					PM_SetTorsoAnimTimer(ent, &ent->s.torsoAnimTimer, 0);
				}
			}
			if (set_anim_parts & SETANIM_LEGS)
			{
				if (set_anim_flags & SETANIM_FLAG_RESTART || ent->s.legsAnim != anim)
				{
					PM_SetLegsAnimTimer(ent, &ent->s.legsAnimTimer, 0);
				}
			}
		}

		PM_SetAnimFinal(&ent->s.torsoAnim, &ent->s.legsAnim, set_anim_parts, anim, set_anim_flags,
			&ent->s.torsoAnimTimer, &ent->s.legsAnimTimer, ent);
	}
}
// --- Funktion BG_InSpecialDeathAnim: bg_panimate.cpp:14009-14027
static qboolean BG_InSpecialDeathAnim(const int anim)
{
	switch (anim)
	{
	case BOTH_DEATH_ROLL: //# Death anim from a roll
	case BOTH_DEATH_FLIP: //# Death anim from a flip
	case BOTH_DEATH_SPIN_90_R: //# Death anim when facing 90 degrees right
	case BOTH_DEATH_SPIN_90_L: //# Death anim when facing 90 degrees left
	case BOTH_DEATH_SPIN_180: //# Death anim when facing backwards
	case BOTH_DEATH_LYING_UP: //# Death anim when lying on back
	case BOTH_DEATH_LYING_DN: //# Death anim when lying on front
	case BOTH_DEATH_FALLING_DN: //# Death anim when falling on face
	case BOTH_DEATH_FALLING_UP: //# Death anim when falling on back
	case BOTH_DEATH_CROUCHED: //# Death anim when crouched
		return qtrue;
	default:
		return qfalse;
	}
}
// --- Funktion BG_InDeathAnim: bg_panimate.cpp:14029-14120
qboolean BG_InDeathAnim(const int anim)
{
	//Purposely does not cover stumble death and fall death...
	switch (anim)
	{
	case BOTH_DEATH1: //# First Death anim
	case BOTH_DEATH2: //# Second Death anim
	case BOTH_DEATH3: //# Third Death anim
	case BOTH_DEATH4: //# Fourth Death anim
	case BOTH_DEATH5: //# Fifth Death anim
	case BOTH_DEATH6: //# Sixth Death anim
	case BOTH_DEATH7: //# Seventh Death anim
	case BOTH_DEATH8: //#
	case BOTH_DEATH9: //#
	case BOTH_DEATH10: //#
	case BOTH_DEATH11: //#
	case BOTH_DEATH12: //#
	case BOTH_DEATH13: //#
	case BOTH_DEATH14: //#
	case BOTH_DEATH14_UNGRIP: //# Desann's end death (cin #35)
	case BOTH_DEATH14_SITUP: //# Tavion sitting up after having been thrown (cin #23)
	case BOTH_DEATH15: //#
	case BOTH_DEATH16: //#
	case BOTH_DEATH17: //#
	case BOTH_DEATH18: //#
	case BOTH_DEATH19: //#
	case BOTH_DEATH20: //#
	case BOTH_DEATH21: //#
	case BOTH_DEATH22: //#
	case BOTH_DEATH23: //#
	case BOTH_DEATH24: //#
	case BOTH_DEATH25: //#

	case BOTH_DEATHFORWARD1: //# First Death in which they get thrown forward
	case BOTH_DEATHFORWARD2: //# Second Death in which they get thrown forward
	case BOTH_DEATHFORWARD3: //# Tavion's falling in cin# 23
	case BOTH_DEATHBACKWARD1: //# First Death in which they get thrown backward
	case BOTH_DEATHBACKWARD2: //# Second Death in which they get thrown backward

	case BOTH_DEATH1IDLE: //# Idle while close to death
	case BOTH_LYINGDEATH1: //# Death to play when killed lying down
	case BOTH_STUMBLEDEATH1: //# Stumble forward and fall face first death
	case BOTH_FALLDEATH1: //# Fall forward off a high cliff and splat death - start
	case BOTH_FALLDEATH1INAIR: //# Fall forward off a high cliff and splat death - loop
	case BOTH_FALLDEATH1LAND: //# Fall forward off a high cliff and splat death - hit bottom
		//# #sep case BOTH_ DEAD POSES # Should be last frame of corresponding previous anims
	case BOTH_DEAD1: //# First Death finished pose
	case BOTH_DEAD2: //# Second Death finished pose
	case BOTH_DEAD3: //# Third Death finished pose
	case BOTH_DEAD4: //# Fourth Death finished pose
	case BOTH_DEAD5: //# Fifth Death finished pose
	case BOTH_DEAD6: //# Sixth Death finished pose
	case BOTH_DEAD7: //# Seventh Death finished pose
	case BOTH_DEAD8: //#
	case BOTH_DEAD9: //#
	case BOTH_DEAD10: //#
	case BOTH_DEAD11: //#
	case BOTH_DEAD12: //#
	case BOTH_DEAD13: //#
	case BOTH_DEAD14: //#
	case BOTH_DEAD15: //#
	case BOTH_DEAD16: //#
	case BOTH_DEAD17: //#
	case BOTH_DEAD18: //#
	case BOTH_DEAD19: //#
	case BOTH_DEAD20: //#
	case BOTH_DEAD21: //#
	case BOTH_DEAD22: //#
	case BOTH_DEAD23: //#
	case BOTH_DEAD24: //#
	case BOTH_DEAD25: //#
	case BOTH_DEADFORWARD1: //# First thrown forward death finished pose
	case BOTH_DEADFORWARD2: //# Second thrown forward death finished pose
	case BOTH_DEADBACKWARD1: //# First thrown backward death finished pose
	case BOTH_DEADBACKWARD2: //# Second thrown backward death finished pose
	case BOTH_LYINGDEAD1: //# Killed lying down death finished pose
	case BOTH_STUMBLEDEAD1: //# Stumble forward death finished pose
	case BOTH_FALLDEAD1LAND: //# Fall forward and splat death finished pose
		//# #sep case BOTH_ DEAD TWITCH/FLOP # React to being shot from death poses
	case BOTH_DEADFLOP1: //# React to being shot from First Death finished pose
	case BOTH_DEADFLOP2: //# React to being shot from Second Death finished pose
	case BOTH_DISMEMBER_HEAD1: //#
	case BOTH_DISMEMBER_TORSO1: //#
	case BOTH_DISMEMBER_LLEG: //#
	case BOTH_DISMEMBER_RLEG: //#
	case BOTH_DISMEMBER_RARM: //#
	case BOTH_DISMEMBER_LARM: //#
		return qtrue;
	default:
		return BG_InSpecialDeathAnim(anim);
	}
}
#endif
// clang-format on
