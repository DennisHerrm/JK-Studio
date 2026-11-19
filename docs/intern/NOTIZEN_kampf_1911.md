# NOTIZEN KAMPF (19.11.2026): Kämpfe in Cutscenes der Mission-Vorschau wie im Spiel

Zweig `p_kampf`, Basis karte1 = 5baff037d. Auftrag: `auftraege/auftrag_kampf.md`. Werkzeuge: `Y:/werkzeuge/kampf`.

Quellen (nur gelesen):
- Movie Duels 9: `Y:/werkzeuge/md9od/md9_neu/code/game` (Stand 03e8c88, 17.11.), unten **MD**.
- OpenJK: `Y:/werkzeuge/sp_af9c/m3/ojq/src/code/game`, unten **OJ**.
- Spieldaten: Movie Duels `MD/*.pk3` (837 Skripte, 130 Missionskarten), Jedi Academy `base/assets0-3.pk3` (724 Skripte, 34 Karten). Entpackt und dekompiliert nach `Y:/werkzeuge/kampf/md` und `.../jka` (nur Skripte, .npc, .sab, Entity-Lumps).

## 1. Befund: die Beispielszene (Schritt 1.1)

Mission „Anakin vs Obi-Wan“ = Karten `md_afif_jedi` / `md_afif_sith` (dazu `md_afif2_*`), Skripte `scripts/md_afif/*`, Figuren `ext_data/npcs/md_afif.npc`.

Die Kampfszenen „laufen und kämpfen“ sind `md_afif/cutscene2_*` und `cutscene3_*` (jeweils jedi und sith). Ablauf in `cutscene2_sith`:
- `obi2` (md_obi2_mus, CLASS_LUKE, TEAM_PLAYER) und `ani2` (md_ani2_mus, CLASS_DESANN, TEAM_ENEMY), beide `NPC_spawner` mit **spawnflags 32 = CINEMATIC**.
- Je Figur: `SET_WEAPON WP_SABER`, `SET_SABERACTIVE true`, `SET_WATCHTARGET <der andere>`, `SET_WALKING true`, `SET_WALKSPEED 146` (Obi-Wan) bzw. `110` (Anakin), **`SET_FIRE_WEAPON true`**, dann Task `SET_NAVGOAL obi2_nav2` / `ani2_nav2`.
- Dazu `SET_SOLID false`, `SET_INVINCIBLE true`, `SET_NO_KNOCKBACK`, `SET_NO_IMPACT_DAMAGE`, `SET_NO_FORCE`, `SET_NOAVOID`, `SET_NO_ACROBATICS`; aus `intro_*` gilt weiter `SET_IGNOREENEMIES true`, `SET_NOTARGET true`, `SET_IGNOREPAIN true`.
- Geometrie: Start 56 Einheiten auseinander, Blick zueinander; beide gehen rund 1050 Einheiten in dieselbe Richtung (Obi-Wan rückwärts, Anakin vorwärts), rund 9,4 s.

**Es gibt in dieser Szene kein SET_ENEMY, keine Feindwahl und keine Jedi-KI.** So bringt das Spiel die beiden zum Kämpfen:

| Schritt | OJ | MD |
|---|---|---|
| spawnflags 32 (SFB_CINEMATIC) → `behaviorState = BS_CINEMATIC` | NPC_spawn.cpp:247, :487 | NPC_spawn.cpp:321, :884 |
| `NPC_RunBehavior`: BS_CINEMATIC zuerst, vor der Jedi-Auswahl → `NPC_BSCinematic` | NPC.cpp:1859 | NPC.cpp:1850 |
| `NPC_BSCinematic`: `SCF_FIRE_WEAPON` → `WeaponThink`; `UpdateGoal` → `NPC_MoveToGoal`; Watchtarget setzt desiredYaw | NPC_behavior.cpp:234 | NPC_behavior.cpp:281 |
| `WeaponThink` → `ShootThink`: `BUTTON_ATTACK`, `shotTime = level.time + burstSpacing + Q_irand(-150,150)` | NPC_combat.cpp:1188, :1105 | NPC_combat.cpp:1861, :1746 |
| Saber: `burstSpacing = 0` (ChangeWeapon); `SET_SHOT_SPACING` überschreibt | NPC_combat.cpp:752 | NPC_combat.cpp:960 |
| Bewegung: Watchtarget ≠ Ziel → `NPC_CheckCombatMove` (seitwärts/rückwärts gehen, Blick zum Gegner) | NPC_move.cpp:627 | NPC_move.cpp:770 |
| `PM_WeaponLightsaber`: Angriff gedrückt → Zug wählen | bg_pmove.cpp:11916 | bg_pmove.cpp:29356 |
| Zugwahl NPC: `Q_irand(0, FP_SABER_OFFENSE-1)` ≠ 0 → `PM_NPCSaberAttackFromQuad` (gewürfelt), sonst `PM_SaberAttackForMovement` (aus der Laufrichtung) | bg_pmove.cpp:12649-12660, :9707; bg_panimate.cpp:3423 | bg_pmove.cpp:30634-30645, :24519; bg_panimate.cpp:5302 |
| Zugtabelle `saberMoveData`, Übergänge `transitionMove`, `PM_SetSaberMove` | bg_panimate.cpp:122, :326; bg_pmove.cpp:9170 | bg_panimate.cpp:211, :538; bg_pmove.cpp:22823 |
| Klingen gegeneinander: `WP_SabersDamageTrace` → `WP_SaberDamageTrace`, Zweig „saber hit another saber“ gilt bei `WEAPON_FIRING` | wp_saber.cpp:5779, :4499, :5074 | wp_saber.cpp:12868, :8312 |
| Folgen des Kontakts: `saberBlocked` → `PM_SaberBlocking` (Abpraller, Parade, Knockaway, gebrochene Parade) | bg_pmove.cpp:11580 | bg_pmove.cpp:27360 |

Was die Vorschau heute an diesen Stellen tut:
- BS_CINEMATIC, Navgoal, Watchtarget, Combat-Move, Gehtempo: **da** (`navlauf`, NPC_BSCinematic nachgebildet, navlauf.cpp:4888, :5935, :5965).
- `SET_FIRE_WEAPON`: nur als „schießt“ (`ActorState::firing`, scene.h:296-308). Für Schusswaffen Schussanimation BOTH_ATTACK3, Mündungsblitz, Geschoss (app_view3d.cpp:4384, :4916). **Für den Saber gibt es keinen Zug** - deshalb laufen die Figuren nur.
- Saber-Züge: `pmanim` kennt nur LS_READY (Haltung), keine Zugketten.
- Klingenkontakt: `saberkontakt` (rc601) rechnet Spuren, Funken und Klang; die Bedingung „Angreifer in WEAPON_FIRING“ gibt es dort noch nicht (nur G_InCinematicSaberAnim / SET_SABERCOLLISIONS).
- Nicht nachgebildet: SET_ENEMY, SET_IGNOREENEMIES, Teams, SET_LOOK_FOR_ENEMIES, SET_CHASE_ENEMIES, SET_ALT_FIRE, SET_FORCE_LIGHTNING, SET_FORCE_PUSH_FAKE, SET_FORCE_GRIP, SET_DONTFIRE, SET_AGGRESSION.

## 2. Überblick über alle Missionen (Schritt 1.2)

Werkzeuge: `pk3aus.py` (entpacken), `dekomp.sh` (bhed decompile), `scan.py` (alle set-Befehle mit Entity und Kamera-Merker), `feuer.py` (Waffe je SET_FIRE_WEAPON aus Skript bzw. .npc über die Karte). Ergebnisse: `scan_md.tsv`, `scan_jka.tsv`, `feuer_md.txt`, `feuer_jka.txt`.

Gezählt in Skripten mit `camera ( ENABLE )` (Movie Duels 380 von 837, Jedi Academy 110 von 724). „Stellen / Skripte“.

| Art | Womit | Movie Duels | Jedi Academy | Vorschau heute |
|---|---|---|---|---|
| Saber-Kampf im Kinomodus | SET_FIRE_WEAPON + Saber (BS_CINEMATIC) | 115 / 48, in 16 Missionen | 0 | Figuren laufen nur |
| Saber: einstudierte Züge | SET_ANIM_* mit Saberzug, teils SET_SABERCOLLISIONS (18 / 9) | 256 / 84 | 0 | Animation, Funken, Klang (rc601) |
| Schützen im Kinomodus | SET_FIRE_WEAPON + Schusswaffe | 68 / 18, in 9 Missionen | 3 / 3 | Schussanimation, Blitz, Geschoss; SET_ALT_FIRE (12 / 3) fehlt |
| Machtkräfte per Skript | SET_FORCE_LIGHTNING 35 / 16, SET_FORCE_PUSH_FAKE 7 / 7, SET_FORCE_GRIP 2 / 2, SET_FORCE_PUSH 2 / 2 | 46 / 27 | 3 / 2 | fehlt |
| Echte KI gegen NPC | SET_ENEMY auf einen NPC | 10 / 7 | 27 / 4 (24 davon t2_wedge/beacon1) | fehlt |
| Echte KI gegen den Spieler | SET_ENEMY player (meist Übergang ins Spiel) | 25 / 13 | 76 / 14 | fehlt |
| Fahrzeuge, Geschütze | SET_FIRE_WEAPON mit Geschütz- oder Fahrzeugwaffe | keine Stelle | keine Stelle | - (Geschütze der Karte, misc_turret, nicht gezählt) |

Saber-Missionen (Skripte mit Kino-Kampf): md_dotf 10, md_afif 6, md_fas 6, md_po 4, md_dd 3, md_luke 3, md_acc 2, md_afif2 2, md_ga 2, md_gd 2, md_mof 2, md_wote 2, md_eitd 1, md_lod 1, md_tfu 1, md_twj 1.
Schusswaffen dabei: WP_BATTLEDROID 13, WP_BLASTER 11, WP_SBD_BLASTER 11, WP_CLONECARBINE 10, WP_DROIDEKA 7, je 1 WP_JANGO, WP_DUAL_PISTOL, WP_BLASTER_PISTOL, WP_BOWCASTER; Jedi Academy 3 mal WP_CONCUSSION (t2_dpredicament).
Echte KI gegen NPC: md_egg/intro_sith, md_ka/intro_*, md_roc/intro_sith, md_roc_hangar/droideka_hangar_jedi, md_ta/end2_sith, md_tgpoc/intro_jedi; t2_dpredicament/amb2_rax, end_intro1, t2_wedge/beacon1, t3_stamp/intro.

Grenze der Zählung: „Kamera an“ ist aus der Textfolge geschätzt (affect-Blöcke laufen nebenläufig); gezählt ist deshalb je Skript mit Kamera, nicht je Bild.

## 3. Engine: wo was steht (Schritt 1.3)

### Kameramodus (`in_camera`)
- OJ: schaltet für NPCs **nichts** ab. `in_camera` sperrt nur den Spieler (wp_saber.cpp:6604 ff., bg_pmove.cpp:988) und Zeitlupe (g_combat.cpp:809). KI, Saber, Schaden laufen.
- MD, im Kameramodus oder für NPCs in BS_CINEMATIC:
  - Das eigene Blocksystem ist aus: `G_SetSJEModeScope` (g_active.cpp:12152) stellt `g_SerenityJediEngineMode` auf aus; `WP_SabersDamageTrace` nimmt den klassischen `WP_SaberDamageTrace` statt `WP_SaberDamageTrace_MD` / `wp_saber_damage_trace_amd` (wp_saber.cpp:12933, :12978).
  - NPCs parieren, blocken und weichen nicht aus: `G_NPCCinematicNoBlock` (g_active.cpp:12135, cvar `g_cinematicblocking` 1), geprüft in `WP_SaberParry` (wp_saber.cpp:6942, :7012, :7076), AI_Jedi.cpp:5433; Skript `SET_AUTOBLOCKING_OFF`.
  - Keine Saber-Sperre: `WP_SabersCheckLock` (wp_saber.cpp:6807).
  - Keine Finten, Ausfälle, Kill-Moves, Katas: bg_pmove.cpp:28518, :28621, :26478, :24606; bg_panimate.cpp:3542, :3657; AI_Jedi.cpp:11712, :12046.
  - Jedi-KI ohne Ausweichen, Abstandsregeln, Stab-Down, DFA: AI_Jedi.cpp:2952-3100, :9745, :9952, :13764, :14131.
  - Schützen: kein Ausweichen (`NPC_CheckEvasion`, AI_Default.cpp:378-915), Squad-Befehle aus (AI_Stormtrooper.cpp:664-858), Droideka-Schild an (NPC_combat.cpp:1927).
- Kinobedingung für Klingenkontakt ohne Angriff: `G_InCinematicSaberAnim` (OJ wp_saber.cpp:2434: BOTH_CIN_16/17; MD :5266: dazu `saberCollisions`).

### Feindwahl
`NPC_CheckEnemy` OJ NPC_combat.cpp:1960 / MD :2760; `NPC_PickEnemy` :1570 / :2291; `NPC_ValidEnemy` NPC_utils.cpp:1047 / :1010; `NPC_PickEnemyExt` :1167 / :1103; `G_SetEnemy` NPC_combat.cpp:403 / :580; Jedi ohne Feind: `Jedi_Patrol` AI_Jedi.cpp:6276 / `jedi_patrol` :10888 (SCF_LOOK_FOR_ENEMIES, PVS, 220 Einheiten).

### Jedi-KI
| Funktion | OJ AI_Jedi.cpp | MD AI_Jedi.cpp |
|---|---|---|
| NPC_BSJedi_Default | 7602 | 14068 |
| Jedi_Attack | 6585 | 12366 |
| Jedi_Combat | 5798 | 10096 |
| Jedi_CombatDistance | 1351 | 2915 |
| Jedi_CombatIdle | 5176 | 8427 |
| Jedi_AttackDecide | 5252 | 8610 |
| Jedi_EvasionSaber | 4117 | 6906 |
| Jedi_SaberBlockGo | 2948 | 5400 |
| Jedi_CheckFlipEvasions | 2313 | 4797 |
| Jedi_CombatTimersUpdate | 4967 | 8057 |
| Jedi_Strafe / Retreat / Advance | 1998 / 1117 / 1129 | 4097 / 2137 / 2147 |
| Jedi_FaceEnemy | 4639 | 7578 |
| Jedi_AdjustSaberAnimLevel | 1147 | 2162 |
| Jedi_Jump / Jedi_TryJump | - | 8943 / 9088 |
Größe: OJ 7,7 Tsd. Zeilen, MD 14,2 Tsd. Zeilen; Zufallsaufrufe 273 (OJ) / 367 (MD).

### Saber
| Funktion | OJ | MD |
|---|---|---|
| PM_WeaponLightsaber | bg_pmove.cpp:11916 (1400 Zeilen) | bg_pmove.cpp:29356 (2480 Zeilen) |
| PM_SaberAttackForMovement | bg_panimate.cpp:3423 | bg_panimate.cpp:5302 |
| PM_NPCSaberAttackFromQuad | bg_pmove.cpp:9707 | bg_pmove.cpp:24519 |
| PM_SetSaberMove | bg_pmove.cpp:9170 | bg_pmove.cpp:22823 |
| PM_SaberBlocking | bg_pmove.cpp:11580 | bg_pmove.cpp:27360 |
| PM_SaberLocked | bg_pmove.cpp:10500 | bg_pmove.cpp:25549 |
| PM_SaberBounceForAttack / BrokenParryForAttack / BrokenParryForParry / KnockawayForParry | bg_panimate.cpp:1791 / 1694 / 1729 / 1765 | bg_panimate.cpp:2812 / 2721 / 2768 / 2792 |
| PM_SaberDeflectionForQuad | - | bg_panimate.cpp:2836 |
| WP_SaberDamageTrace | wp_saber.cpp:4499 (1290 Zeilen) | wp_saber.cpp:8312 |
| WP_SaberParry | wp_saber.cpp:4029 | wp_saber.cpp:6925 |
| WP_SaberBlockNonRandom | wp_saber.cpp:7267 | wp_saber.cpp:18571 |
| WP_SabersCheckLock / Lock2 | wp_saber.cpp:3571 / 3132 | wp_saber.cpp:6798 / 6330 |
| WP_SaberKnockaway | wp_saber.cpp:2408 | wp_saber.cpp:5237 |
| WP_GetSaberDeflectionAngle | wp_saber.cpp:1116 | wp_saber.cpp:2592 |
| WP_SaberLose | wp_saber.cpp:6735 | wp_saber.cpp:15083 |
| WP_SaberUpdate | wp_saber.cpp:7858 | WP_SaberUpdateJKA wp_saber.cpp:24931 |
MD eigenes Blocksystem (außerhalb des Kinomodus): `WP_SaberDamageTrace_MD` wp_saber.cpp:11456, `wp_saber_damage_trace_amd` :10037, `wp_saberblocking.cpp` (2556 Zeilen), `PM_NPCFatigue` bg_pmove.cpp:22413.

### Schaden und Tod
`G_Damage` OJ g_combat.cpp:5487 / MD :8845; FL_GODMODE / FL_UNDYING OJ :5661 / MD :9155; `NPC_Pain` NPC_reactions.cpp:408 / :463; `NPC_ChoosePainAnimation` :217 / :242; `G_PickPainAnim` g_combat.cpp:1503 / :1893; `player_die` :3610 / :5285.

### Zufall
- `Q_irand` / `Q_flrand` ziehen aus `holdrand` (Start 0x89abcdef, q_math.c:223; steht in der Vorschau schon als `AblaufWelt::zufallStart`, ablauf.h:199).
- Takt: NPC denkt je Spielbild (sv_fps 20 → 50 ms). Je Denkbild mit Angriff 1 Wurf `Q_irand(-150,150)` (ShootThink); je Zugwahl 1 bis 3 Würfe (PM_WeaponLightsaber, PM_NPCSaberAttackFromQuad); je Klingenkontakt bis zu rund 10 Würfe (WP_SaberDamageTrace: 34 Stellen OJ, 36 MD).
- Im Spiel ist der Stand von `holdrand` zu Szenenbeginn nicht vorhersagbar (jede Stelle der Engine zieht daraus). Deshalb ist kein Durchlauf wie der andere.

## 4. Plan in Stufen (Schritt 1.4) - Vorschlag, wartet auf Freigabe

Der Zuschnitt weicht vom Vorschlag des Auftrags ab, weil der Überblick zeigt: Fast alle Kämpfe in Zwischensequenzen laufen über SET_FIRE_WEAPON im Kinomodus, nicht über Feindwahl und Jedi-KI.

| Stufe | Inhalt | Deckt ab | Aufwand |
|---|---|---|---|
| 1 | Saber-Kampf im Kinomodus: WeaponThink/ShootThink, PM_WeaponLightsaber für NPCs (Zugtabelle, Übergänge, Ketten, gewürfelte Zugwahl), Klingenkontakt bei WEAPON_FIRING; Saat, „Andere Variante“ | 115 Stellen / 48 Skripte, Beispielszene | 3 bis 4 Arbeitstage |
| 2 | Folgen des Kontakts: Abpraller, Ablenkung, Parade, Knockaway, gebrochene Parade (PM_SaberBlocking, WP_SaberDamageTrace-Zweig), Treffer am Körper (Schaden, Schmerz, undying, Tod), Saber-Sperre (nur OpenJK; MD im Kinomodus ohne Sperre und ohne Parade) | dieselben Szenen, vollständig | 3 bis 4 Arbeitstage |
| 3 | Schützen und Macht per Skript: SET_ALT_FIRE, Einschlag und Treffer der Geschosse, Abwehr von Schüssen durch Saber, SET_FORCE_LIGHTNING, SET_FORCE_PUSH_FAKE, SET_FORCE_GRIP | 68 / 18 und 46 / 27 | 3 Arbeitstage |
| 4 | Echte KI: SET_ENEMY, Teams, Feindwahl, Jedi-KI (Jedi_Combat ...), Schützen-KI | 10 / 7 (MD), 27 / 4 (JKA) gegen NPCs | 8 bis 12 Arbeitstage |

Abhängigkeiten: 2 braucht 1. 3 ist unabhängig von 1 und 2 (nur die Abwehr von Schüssen braucht 2). 4 braucht 1 und 2.

## 5. Zufall und Zeitleiste (Schritt 1.5)

- Der Kampf ist rückgekoppelt (Zug → Klingenlage → Kontakt → nächster Zug) und lässt sich nicht für einen beliebigen Zeitpunkt direkt ausrechnen. Er wird je Spielbild (50 ms) der Reihe nach gerechnet und als Plan gespeichert, wie `LaufPlan` in navlauf und der Speicher in app_saber.cpp (`rechneBis`).
- Zurückspringen liest den gespeicherten Plan. Vorspringen rechnet die fehlenden Spielbilder nach. Je Spielbild und Figur: ein Zustandssatz (saberMove, Animation, Zeiten, saberBlocked, shotTime).
- Würfe hängen an Saat, Spielbild, Figur und Zweck (wie `saberWurf` / `saberSaat`), nicht an einer gemeinsamen Zufallsfolge. Gleiche Szene und gleiche Saat geben denselben Kampf, auch wenn nur ein Teil neu gerechnet wird.
- Kosten: nur Figuren mit SET_FIRE_WEAPON und Saber werden gerechnet. Ohne solche Figur läuft kein neuer Code im Bild (Prüfung: Fotos und Zustandsprotokolle wie die Basis).
- Bedienung: Saat in den Einstellungen der Vorschau, Knopf „Andere Variante“, Aktionssuche, Tooltip, 6 Sprachen.

## 6. Prüfbarkeit (Schritt 1.6)

- Tabellen aus der Quelle als Unit-Test: `saberMoveData` (Animation, Start- und Endquadrant, Ketten, Blendzeit), `transitionMove`, Abpraller- und Paradentabellen, je Regelwerk.
- Verteilungen über viele Saaten: Zugwahl (2/3 gewürfelt bei FP_SABER_OFFENSE 3), Abstand zwischen zwei Denkbildern mit gedrücktem Angriff (201/301 nach 1, je 50/301 nach 2 und 3 Denkbildern bei burstSpacing 0; hergeleitet aus ShootThink, beim Bau gegen die Quelle zu prüfen).
- Selbsttest der Beispielszene `md_afif/cutscene2_sith`: beide führen in den ersten Sekunden Angriffe aus, Klingen treffen sich, gleiche Saat gibt gleichen Ablauf, andere Saat einen anderen, Sprung auf der Zeitleiste gibt denselben Zustand wie durchgehendes Abspielen.
- Das Kriterium „niemand läuft durch den anderen“ aus dem Auftrag passt für diese Szene nicht: Das Skript setzt beide auf `SET_SOLID false`. Geprüft wird stattdessen der Abstand wie im Skript (Wege und Tempo aus navlauf).
- Vergleichslauf im Spiel: für Stufe 1 und 2 nicht nötig. Die Debug-Ausgaben der Engine (`d_saberCombat`) stehen nur in Nicht-Final-Bauten.

## 7. Stand

- 19.11.: Schritt 1 fertig, Zwischenbericht an main, wartet auf Freigabe. Kein Code geändert.
- Erster Bau (ALL_BUILD, Basis) über `platz.py bau` gestartet: `Y:/werkzeuge/kampf/bau.sh basis`.
