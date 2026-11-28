# NOTIZEN KAMPF (19.11.2026): Kämpfe in Cutscenes der Mission-Vorschau wie im Spiel

Zweig `p_kampf`, Basis karte1 = 748e28386 (begonnen auf 5baff037d). Auftrag: `auftraege/auftrag_kampf.md`. Werkzeuge: `Y:/werkzeuge/kampf`.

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
- 19.11.: Freigabe des Hauptchats für Stufe 1 und 2 (Stufe 3 danach neu, Stufe 4 zurückgestellt). Movie Duels im Kinomodus ohne Paraden und Sperren wie Quelle und DLL; der Schalter steht als Wert des Regelwerks in `KampfRegeln` (bhed/kampf.h) mit Datei:Zeile.
- 19.11. mittags: Der Nutzer hat entschieden „mach alles fertig“; auch Stufe 3 und 4 sind freigegeben (Reihenfolge 1, 2, 3, 4, jede einzeln abgebbar; vor Stufe 4 ein kurzer Plan an main).
- 19.11. nachmittags: **Stufe 1 fertig** (Abschnitt 8), auf karte1 = ea86e2434 umgesetzt, gebaut, geprüft (8.7a, 8.7b). Als Nächstes Stufe 2: die Folgen des Klingenkontakts (Plan in `Y:/werkzeuge/kampf/UEBERGABE.md`).

## 8. Stufe 1: Saber-Kampf im Kinomodus

### 8.1 Ansatz: die Engine-Scheibe

Die Zugwahl ist **nicht abgeschrieben**. `tools/kampf_scheibe.py` schneidet Funktionen, Aufzählungen, Konstanten, Strukturen und Tabellen wörtlich aus der Spielquelle, und eine kleine Umgebung beantwortet, was sie von der Welt wissen wollen.

Gründe:
- PM_WeaponLightsaber, PM_SetSaberMove, PM_SaberAttackForMovement, PM_SetAnimFinal und PM_TorsoAnimLightsaber sind in OpenJK rund 4 Tsd. und in Movie Duels rund 9 Tsd. Zeilen mit Hunderten von Animationsnamen. Eine Abschrift wäre eine zweite Fassung, die bei jeder neuen Fassung von Movie Duels von Hand nachzuziehen wäre.
- Mit der Scheibe ist der Ablauf Zeile für Zeile der des Spiels. Eine neue Fassung zieht man nach, indem man neu schneidet (`python -I tools/kampf_scheibe.py "<code/game;code/qcommon;code/cgame;shared/qcommon>" src/kampf/kampf_md_liste.txt src/kampf/kampf_md_scheibe.inc`).

Dateien:
| Datei | Inhalt |
|---|---|
| `tools/kampf_scheibe.py` | der Schneider; Arten der Liste: enum, namen, define, struct, tabelle, funktion, kopf (nur Vorausdeklaration) |
| `src/kampf/kampf_md_liste.txt`, `kampf_oj_liste.txt` | was geschnitten wird |
| `src/kampf/kampf_md_scheibe.inc`, `kampf_oj_scheibe.inc` | erzeugt, eingecheckt; je Stück Datei:Zeile der Quelle |
| `src/kampf/kampf_md_umgebung.inc`, `kampf_oj_umgebung.inc` | Strukturen (playerState_t, gentity_t, pmove_t ...), Rechnen, Nachbau der Knochenanimationen von Ghoul2 |
| `src/kampf/kampf_md.cpp`, `kampf_oj.cpp` | Zeiger der Engine (pm, level, cg, g_entities), cvars mit Vorgaben, die Antworten zu den `kopf`-Zeilen mit Begründung, die Klasse `Figur` |
| `src/kampf/kampf.cpp` | Zufall (`kampfWurf`), Regeln, Plan (`kampfPlanRechnen`) |
| `src/kampfszene.cpp` | Einhängen in die Szene (`kampfPlaeneRechnen`, `kampfEinrechnen`) |
| `include/bhed/kampf.h` | öffentlich |

Die Scheibe wird wie das ausgelieferte Spiel übersetzt (`FINAL_BUILD`, kein `_DEBUG`).

### 8.2 Ein Denkbild (`KampfFigur::takt`)

1. Zeiger der Engine auf die Figur; `g_entities[ps.clientNum]` ist die Figur selbst (PM_SetAnim reicht `&g_entities[pm->ps->clientNum]` an PM_SetAnimFinal).
2. Was die Vorschau weiß: Boden, Tempo, geduckt, Klinge an, Beine (Animation und Timer), eine neue Skriptanimation am Oberkörper.
3. NPC_BSCinematic: mit SCF_FIRE_WEAPON `WeaponThink` (geschnitten, samt `ShootThink`).
4. NPC_ExecuteBState: ohne Feind WEAPON_READY → WEAPON_IDLE; Waffe bereit halten, solange attackDebounceTime läuft (beim Schwert 0).
5. Pmove: `PM_DropTimers`, `PM_WeaponLightsaber`, `PM_TorsoAnimation` (alle geschnitten).
6. Was PM_SetAnimFinal über `gi.G2API_SetBoneAnimIndex` startet, wird gemeldet (Animation, Tempo, Blende, Timer, Versatz).

Im Kinomodus von Movie Duels ist `g_SerenityJediEngineMode` 0 (G_SetSJEModeScope, g_active.cpp:12154; BS_CINEMATIC ist ein „scripted event“, :12111).

### 8.3 Was die Umgebung beantwortet

Jede Antwort steht mit Datei:Zeile in `kampf_md.cpp` bzw. `kampf_oj.cpp`. Stellen, die für einen Kino-NPC nicht erreichbar sein dürfen, melden den Aufruf (`unerwartet`); `tests/kampf.cpp` und der Selbsttest prüfen, dass das nie geschieht.

| Frage der Scheibe | Antwort | Grund |
|---|---|---|
| G_ControlledByPlayer, G_IsRidingVehicle | nein | kein gesteuerter NPC; für Reiter kein Plan |
| PM_CheckPullAttack | LS_NONE | braucht aktiven Macht-Zug (G_TryingPullAttack) |
| PM_CanDoKata | nein | braucht BUTTON_ALT_ATTACK bzw. BUTTON_FORCE_FOCUS; NPC_BSCinematic setzt nur BUTTON_ATTACK |
| PM_CheckUpsideDownAttack | nein | für NPCs immer (bg_pmove.cpp:26343 MD, :11158 OJ) |
| PM_NPCSmartDFAMove (MD) | LS_NONE | PM_SmartDFAOn verlangt Modus 2 |
| PM_SaberLocked, PM_SaberBlocking | nein, solange keine Sperre und kein saberBlocked | die Folgen des Kontakts sind Stufe 2 |
| G_CheckEnemyPresence | nein | **offen:** Doppelangriffe mit zwei Schwertern (LS_DUAL_LR/FB) brauchen die Orte der Gegner (Stufe 2) |
| Spuren (pm->trace, gi.trace) | frei, gemeldet | laufen nur gegen einen Gegner, den ein Kino-NPC nicht hat |
| TorsoAgainstWindTest | nein | im Kameramodus nie (MD), nur Spieler (OJ) |
| WP_SaberSwingSound | derselbe Wurf, Klangname wird gemeldet | `sound/weapons/saber/saberhup<1-9>.wav`, swingSound der .sab |
| Tritte, Finten, Rollstich, Waffenwechsel, Blockhaltungen, Ermüdung (MD) | gemeldet | nur Spieler, Modus ≠ 0 oder nicht im Kinomodus |

### 8.4 Zufall

`Q_irand(lo, hi)` der Scheibe ist `kampfWurf(Saat der Figur, Denkbild, laufende Nummer)`: gleich verteilt, unabhängig von anderen Figuren. Die Saat der Figur ist die Saat der Szene (Einstellung `kampfSaat`) verknüpft mit dem Namen der Figur. `hi < lo` gibt `lo` wie `irand` (q_math.c).

### 8.5 Szene

- `kampfPlaeneRechnen` (nach allen Schritten, vor den Blickspuren): je Figur mit Fire-Schritt, die zu einem Denkbild `firing`, `BS_CINEMATIC` und WP_SABER hat, ein `KampfPlan`. Nicht für Fahrzeuge, den Spieler, CLASS_SABER_DROID und CLASS_SBD (eigene Zugwahl PM_SaberDroidWeapon).
- Eingabe je Denkbild aus `Actor::at(t − 0,5)` ohne Kampf; `ucmd.forwardmove`/`rightmove` aus dem Weg (`LaufTakt::vor`, `seit`, neu).
- Das Flag gilt ab dem nächsten Denkbild nach dem Skriptbefehl (das Skript läuft am Ende von NPC_Think).
- `kampfEinrechnen` (am Ende von `Actor::at`): der Zug liegt über `torsoAnimation` mit eigenem Tempo (`torsoTempo`, neu) und der Blende der Zugtabelle; Züge im Stand halten auch die Beine (SETANIM_BOTH). Nach dem Zug gehört der Oberkörper wieder der Vorschau, mit der Blende vom letzten Bild des Zugs.
- `saberkontakt`: `SaberFigur::feuert` (WEAPON_FIRING) öffnet das Tor von wp_saber.cpp:5074 OJ / :8768 MD, `zug` stellt den Kasten um die Klingen statt um den Körper (weaponTime > 0, Jedi_SaberBusy).
- Bis KAMPF spielte eine feuernde Figur mit Schwert BOTH_ATTACK3 am Oberkörper (die Schussanimation). Das tut die Engine nie; es ist für das Schwert entfernt.
- `BHED_KAMPF=0` schaltet den Kampf ab (Vergleich vorher/nachher, Rot-Lauf des Selbsttests).

### 8.6 .sab

Neu gelesen (wp_saberLoad.cpp): `swingSound1..3`, `animSpeedScale`, `maxChain`, `lungeAtkMove`. In den Daten: swingSound1 106 Zeilen in 10 Dateien, maxChain 5, animSpeedScale 2, lungeAtkMove 1.

### 8.7 Offen nach Stufe 1

- Folgen des Klingenkontakts (Abpraller, Parade, Knockaway, Sperre): Stufe 2.
- `SET_SABER_OFFENSE` / `SET_SABER_DEFENSE` zur Laufzeit: der Plan nimmt die Werte der .npc.
- G_CheckEnemyPresence (siehe 8.3).
- `G_CheckClampUcmd` (ClientThink): nimmt bei Sonderzügen die Bewegung weg; die Wege der Vorschau kennen das nicht.
- Eine Aktionssuche gibt es in der Mission-Ansicht nicht (nur im Model-Tab). „Andere Variante“ steht als Würfel in der Leiste der Zeitleiste und als Textknopf in den Einstellungen der Ansicht.

### 8.7a Rot/Grün und Messwerte (Selbsttest `kampf`, md_afif/cutscene2_sith auf md_afif_sith)

Rot ist derselbe Bau mit `BHED_KAMPF=0` (der Kampf ist aus; Zustand und Bild der Figuren wie vor KAMPF).

| Prüfung | Rot (BHED_KAMPF=0) | Grün |
|---|---|---|
| KAMPF 1: beide greifen in den ersten 3 s an | FEHLER (0 von 61 Bildern mit Zug, kein Plan) | OK: obi2 57 von 61, ani2 58 von 61; Plan 13 bzw. 14 Schläge |
| KAMPF 2b: Klingen treffen sich über die Saaten 0 bis 5 | FEHLER (0) | OK: Saat 0: 0, 1: 3, 2: 4, 3: 0, 4: 5, 5: 4 Klirren |
| KAMPF 3: Ort = Weg | OK | OK |
| KAMPF 4a–d: gleiche Saat gleich, andere Variante anders | FEHLER (4a, 4b, 4c) | OK |
| KAMPF 5: Sprung = Durchspielen | OK | OK |
| KAMPF 6: Szene ohne SET_FIRE_WEAPON (cutscene4_sith) ohne Plan | OK | OK |
| KAMPF 7: nichts Unerreichbares | OK | OK |
| KAMPF 8: unter OpenJK | FEHLER (kein Plan) | OK: je 16 Schläge |
| Summe | 9 OK, 6 FEHLER | 15 OK, 0 FEHLER |

Unit-Test `kampf` (tests/kampf.cpp): 36 OK, je Regelwerk: Schläge, verschiedene Züge, gleiche/andere Saat, ohne SET_FIRE_WEAPON kein Zug, Tastenabstand 1/2/3 Denkbilder 0,675/0,163/0,162 (Quelle 201/301 = 0,668, 50/301 = 0,166), 10 Minuten ohne unerreichbare Stelle, Kopie setzt gleich fort, Plan.

**Was man in der Szene sieht (gemessen, KAMPF 3):** Abstand obi2–ani2 zu Beginn 56 Einheiten, nach 1 s 60, nach 2 s 87, nach 3 s 114, dann rund 27 je Sekunde mehr bis 289 bei 9,5 s (Obi-Wan ist am Ziel), danach holt Anakin auf (12 s: 107); die Szene dauert 12,55 s. Weitere Navgoals oder Wartebefehle gibt es im Skript nicht. Die Klingen können sich deshalb nur in der ersten guten Sekunde treffen; danach schlagen beide in die Luft, bis Anakin am Ende wieder herankommt. Ob sie sich am Anfang treffen, hängt am gewürfelten Kampf: mit Saat 0 kommen sich die Klingen bis auf 12,5 Einheiten nah und berühren sich nicht, mit Saat 1, 2, 4 und 5 klirrt es drei- bis fünfmal.

Fotos: Fenster 2560 x 1440 bei Oberfläche 1,5; das Foto (Fläche ohne Rahmen) ist 2538 x 1384.

### 8.7b Gegenprobe, Lints, ctest (Stand karte1 = ea86e2434)

| Lauf | Ergebnis |
|---|---|
| Selbsttest `kampf`, Direct3D 12 | 15 OK, 0 FEHLER |
| Selbsttest `kampf`, Direct3D 11 (`BHED_D3D12=0`) | 14 OK, 0 FEHLER (dieselben Zeilen; es fehlt nur die allgemeine Zeile zum Direct3D-12-Abgeber) |
| Selbsttest `missionsbau` (darin die Saber-Prüfungen von rc601) | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - mit dem Programm der Basis genauso (siehe unten) |
| Unit-Test `kampf` | 36 OK |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| ctest -j8 | 292 von 292 |

**zeitleiste1:** rot ist die Zeitprüfung „academy1_intro - Filmdurchgang ohne laengere Bilder, Zeiger zurueck“ (Bildzeit im Durchgang höchstens 1,5 x ruhig + 4 ms). Gemessen im Mittel je Bild, Durchgang / ruhig: KAMPF 43,0 / 17,5 ms und in der Wiederholung 35,6 / 13,3 ms; das Programm der Basis (5baff037d, `basis_exe`) 26,7 / 10,7 ms - ebenfalls rot, im selben Verhältnis (2,5fach). Die Szene hat keinen Kampf; neuer Code läuft dort nicht. Die Prüfung hängt an der Last der anderen Agenten, nicht an KAMPF.

**karte_grenzen:** war im ersten ctest rot (27 Fehlschläge „Movie Duels ... steht in Zeile ...“), weil der Bauordner `Y:/p_ap10/build` mit `BEHAVED_MD_QUELLEN` noch auf die alte Kopie `sp_af9c/mdgit` zeigte. Mit `sp_654alt/md9` wie in den anderen Worktrees ist der Test grün. Nichts am Repo geändert.

Ohne Figur mit SET_FIRE_WEAPON und Schwert läuft kein neuer Code im Ablauf: `kampfPlaeneRechnen` überspringt jede Figur ohne Fire-Schritt, `kampfEinrechnen` kehrt ohne Plan sofort zurück, `SaberFigur::feuert` und `zug` bleiben falsch. Die Gegenproben oben und alle Szenen- und Bewegungs-Tests des ctest (scenetest, bewegungtest, ablauftest, pruefmission, saberkontakt ...) sind unverändert grün.

Betroffene Handbuchbilder (nicht neu aufgenommen): `h_ansicht_einst` und `e_fokus` zeigen das Klappfenster der Ansichtseinstellungen; es hat jetzt eine Zeile mehr (Kampf-Saat, in einer Szene mit Kampf daneben „Andere Variante“).

Bilder für den Nutzer: `Y:/werkzeuge/kampf/bilder/` - `kampf_vorher.gif`, `kampf_nachher.gif` (je 41 Bilder, 2538 breit, die ersten vier Sekunden mit 10 Bildern je Sekunde), `kampf_vorher_nachher.gif` (untereinander), `einzel/*.png` (82 Einzelbilder, ungeskaliert). Vorher = `BHED_KAMPF=0`, nachher = Saat 0.

### 8.8 Alle Stellen mit SET_FIRE_WEAPON und Saber sind Kino-NPCs

Gegen die Karten geprüft (`md/maps/*.ent`, spawnflags des NPC_spawner, dazu `SET_BEHAVIOR_STATE BS_CINEMATIC` im Skript): von 110 zugeordneten Stellen sind 110 Kino-NPCs, 0 nicht. Die Bedingung „BS_CINEMATIC“ lässt also keine der Szenen aus.

### 8.9 Geänderte gemeinsame Dateien (für das Zusammenführen)

- `tools/gen_i18n.py`, `tools/i18n_sprache_es.py`, `tools/i18n_sprache_cs.py` (je zwei Zeilen: Modul `i18n_kampf`), erzeugt `include/bhed/i18n.h`, `src/i18n.cpp` (4 Texte).
- `tools/handbuch/inhalt_szene.py`, `inhalt_es.py`, `inhalt_cs.py`: eine Notiz „Fights in cutscenes“ nach „Figure settings of the game“ (6 Sprachen). Keine Handbuchbilder, keine erzeugten HTML-Dateien.
- `tools/testrunde.py` (Modus `kampf` im Bereich vorschau), `tools/test_betroffen.py`.
- `CMakeLists.txt`: vier Quellen, Test `kampf`.
- `include/bhed/scene.h`, `navlauf.h`, `saberkontakt.h`, `settings.h`; `src/scene.cpp`, `navlauf.cpp`, `saberkontakt.cpp`, `settings.cpp`, `ausruestung.cpp`; `gui/app_view3d.cpp`, `app_view3d_bedienung.inc`, `app_saber.cpp`, `app_internal.h` (dazu `UiIcon::Wuerfel` am Ende der Aufzählung), `uiicons.cpp`, `selbsttest.cpp`.
- `README.md`, `THIRD-PARTY.md` (Herkunft der geschnittenen Quellen, 8.11).

### 8.10 Changelog (nur wenn Nutzer etwas merken)

- en: Mission preview: lightsaber fights in cutscenes now play as in the game. Figures that the script lets attack (SET_FIRE_WEAPON in cinematic mode, for example Anakin vs Obi-Wan in Movie Duels) strike with the engine's own move selection instead of only walking along. The fight is rolled from a seed in the view settings; "Another variant" rolls a new one.
- de: Mission-Vorschau: Lichtschwertkämpfe in Zwischensequenzen laufen jetzt wie im Spiel. Figuren, die das Skript angreifen lässt (SET_FIRE_WEAPON im Kinomodus, zum Beispiel Anakin gegen Obi-Wan in Movie Duels), schlagen mit der Zugwahl der Engine zu, statt nur entlangzulaufen. Der Kampf wird mit einer Saat aus den Ansichtseinstellungen gewürfelt; „Andere Variante“ würfelt neu.
- zh: 任务预览:过场动画中的光剑战斗现在与游戏中一样。脚本让其进攻的角色(电影模式下的 SET_FIRE_WEAPON,例如 Movie Duels 中的安纳金对欧比旺)使用引擎自身的招式选择出招,而不再只是走过去。战斗由视图设置中的种子随机生成;“换一种打法”会重新随机。
- ja: ミッションプレビュー:カットシーンのライトセーバー戦がゲームと同じように再生されるようになりました。スクリプトが攻撃させるキャラクター(シネマティックモードの SET_FIRE_WEAPON、たとえば Movie Duels のアナキン対オビ=ワン)は、ただ歩くだけでなく、エンジン自身の技選択で斬りかかります。戦闘は表示設定のシードで決まり、「別のバリエーション」で振り直せます。
- es: Vista previa de misión: los combates con sable de luz de las escenas se reproducen ahora como en el juego. Las figuras a las que el script hace atacar (SET_FIRE_WEAPON en modo cinemático, por ejemplo Anakin contra Obi-Wan en Movie Duels) golpean con la selección de movimientos del propio motor en lugar de limitarse a caminar. El combate se sortea con una semilla de los ajustes de la vista; «Otra variante» sortea uno nuevo.
- cs: Náhled mise: souboje se světelnými meči ve filmových scénách teď probíhají jako ve hře. Postavy, které skript nechá útočit (SET_FIRE_WEAPON ve filmovém režimu, například Anakin proti Obi-Wanovi v Movie Duels), útočí s výběrem tahů samotného enginu, místo aby jen procházely. Souboj se losuje ze semínka v nastavení pohledu; „Jiná varianta“ vylosuje nový.

### 8.11 Nachträge zu Stufe 1 (Abnahme des Hauptchats, 19.11.)

**Nachtrag 1 - Herkunft der geschnittenen Quellen.** `kampf_md_scheibe.inc` und `kampf_oj_scheibe.inc` sind wörtlicher GPL-v2-Quelltext; `THIRD-PARTY.md` und `README.md` nannten Movie Duels als Quelle nicht und OpenJK nur als „ported“.

- Jede Liste trägt jetzt eine Zeile `quelle <Projekt> | <Adresse> | <Stand>`; ohne sie schneidet `tools/kampf_scheibe.py` nicht. Movie Duels: https://github.com/Jacesolaris/MovieDuels-SJE-SP-MP-master, Commit 03e8c88d137e vom 17.11.2026. OpenJK: https://github.com/JACoders/OpenJK, Commit 260c59c29071 vom 29.09.2026.
- Der Kopf beider Scheiben nennt Projekt, Adresse, Stand, Lizenz, die Dateien, aus denen geschnitten ist, und - wörtlich aus deren Dateiköpfen - die Urheberrechtszeilen (Id Software, Raven Software, Activision, OpenJK contributors, ioquake3 contributors) samt Lizenzhinweis. Beim neuen Schneiden hat sich nur dieser Kopf geändert (Zeilen 2-3 werden 2-32), der geschnittene Quelltext ist Byte für Byte derselbe.
- `kampf_md.cpp`, `kampf_oj.cpp` und die beiden Umgebungen nennen Stand und Lizenz; die Umgebungen sagen, dass ihre Strukturen den Kopfdateien der Quelle folgen.
- `THIRD-PARTY.md`: Zeile OpenJK ergänzt (wörtlicher Auszug, Stand, was enthalten ist), neue Zeile Movie Duels. `README.md`: Absatz unter „Code ported from OpenJK“ und der Satz unter „License“.
- Geprüft: Kein Lint verlangt dazu etwas (33 von 33 grün). Das Release-Paket legt die Lizenztexte aus `LIZENZEN` (`tools/release_paket.py`) bei, darunter `GPL-2.0.txt`; beide Quellen stehen unter derselben Lizenz wie JK Studio, ein weiterer Lizenztext ist nicht nötig. Das About-Fenster nennt nur Teile, deren Lizenz einen Hinweis im Programm verlangt (BSD, CC BY); für GPL-Quellen gibt es dort keine Zeile.

**Nachtrag 2 - Leiste der Zeitleiste.** Der Textknopf „Another variant“ schob bei 2538 Breite und Oberfläche 1,5 den Knopf „Insert camera here“ ganz aus dem Fenster (vorher war er angeschnitten zu sehen).

- Jetzt ein Würfel (`UiIcon::Wuerfel`, `gui/uiicons.cpp`) bei Schleife und Tempo, mit Namen und Erklärung im Tooltip. In den Ansichtseinstellungen bleibt der Textknopf neben der Kampf-Saat.
- Selbsttest `kampf`, Punkt 9: Alles, was in der Leiste ohne Kampf zu sehen ist (mindestens eine Icon-Breite im sichtbaren Bereich), ist es mit Kampf auch - bei Fenster 2560 mit Oberfläche 1,5 (Foto 2538 breit) und bei Fenster 1942 mit Oberfläche 1,0 (Foto 1920 breit); „Another variant“ steht nur mit Kampf in der Leiste. Fotos `kampf_leiste_<2538|1920>_<mit|ohne>`.
- Rot (Bau mit dem Textknopf): 15 OK, 1 FEHLER - bei 2538 verschwindet „Insert camera here“, bei 1920 nichts. Grün (Würfel): 16 OK, 0 FEHLER - bei beiden Breiten verschwindet nichts.
- Bei 2538 Breite ist „Insert camera here“ weiter angeschnitten, jetzt um die Breite des Würfels (rund 55 Bildpunkte) mehr: zu sehen sind das Kamerasymbol und „Insert c“. Bei 1920 Breite und Oberfläche 1,0 passt die ganze Leiste.
- Die Handbuchnotiz nennt den Würfel (6 Sprachen).

**Zweite Bildfolge.** Für Fotos mit größerer 3D-Ansicht liest der Selbsttest `BHED_KAMPF_FOTO_SKALA` (Oberfläche nur für die Fotos der ersten vier Sekunden) und `BHED_KAMPF_FOTO_SAAT`; ohne die Variablen ändert sich nichts. `Y:/werkzeuge/kampf/bilder2/`: Oberfläche 1,0 im Fenster 2560 (die 3D-Ansicht ist rund 1350 statt 1030 Bildpunkte breit), vorher = `BHED_KAMPF=0`, nachher = Saat 4 (fünf Klirren).

**Stand nach den Nachträgen:** umgesetzt auf karte1 = 748e28386 (NEBEL3 Teil 2), ohne Konflikte; i18n neu erzeugt ohne Unterschied. Bau (jkstudio, kampf_probe) Rückgabe 0, Unit-Test `kampf` in Ordnung, Selbsttest `kampf` unter Direct3D 12 16 OK, 0 FEHLER, Lints 0 von 33 rot. Den vollen ctest und `missionsbau` fährt der Hauptchat in der Abnahme.

## 9. Stufe 2: die Folgen des Klingenkontakts (in Arbeit)

Stufe 1 ließ die Figuren schlagen; berührten sich die Klingen, klirrte es, aber niemand reagierte. Im Spiel schreibt der Server nach dem Kontakt eine Folge in den Zustand der Figuren (WP_SaberDamageTrace), und der nächste Pmove spielt sie (PM_SaberBlocking).

### 9.1 Zuschnitt

| Teil | Inhalt | Stand |
|---|---|---|
| 2.2 | PM_SaberBlocking geschnitten (Abpraller, Parade, gebrochene Parade, Knockaway) | fertig, Unit-Test rot/grün |
| 2.3 | Die Entscheidung des Servers geschnitten (zwei Stücke aus WP_SaberDamageTrace), zwei Figuren in der Umgebung, `KampfFigur::kontakt` | fertig, Unit-Test rot/grün |
| 2.4 | Kopplung in der Vorschau: Kontakt aus den Spuren (saberkontakt), Folge in den Plan, Plan ab dort neu | offen |
| 2.5 | Saber-Sperre unter OpenJK (WP_SabersCheckLock, PM_SaberLocked) | offen; bis dahin antwortet die Umgebung „keine Sperre“ |
| 2.6 | Treffer am Körper (Schaden, Schmerz, Tod; nur ohne SET_INVINCIBLE) | offen |

Im Programm ist bis einschließlich 2.3 nichts zu sehen; das kommt mit 2.4.

### 9.2 Teil 2.2: PM_SaberBlocking

- Beide Listen: `funktion PM_SaberBlocking` statt `kopf`; dazu PM_SaberBounceForAttack, PM_BrokenParryForParry, PM_SaberMoveQuadrantForMovement, Jedi_ReCalcParryTime, die Tabelle parryDebounce; Movie Duels zusätzlich InSaberDelayAnimation, FP_TableLevel (inline in wp_saber.h - der Schneider sucht Funktionen jetzt auch in Kopfdateien) und die cvar g_saberAIDefend „1“ (g_main.cpp:1045).
- `KampfFigur::kontaktFolge(geblockt, prallZug)` setzt ps.saberBlocked und ps.saberBounceMove über die Namen der Aufzählungen; `geblockt()` liest saberBlocked.
- Unit-Test, je Regelwerk: nach BLOCKED_ATK_BOUNCE mitten im Schlag spielt der nächste Pmove den Abpraller (BOTH_B2_T____) und setzt saberBlocked zurück; nach BLOCKED_PARRY_BROKEN mit LS_H1_T_ die gebrochene Parade (BOTH_H1_S1_T_); nach BLOCKED_TOP ohne eigenen Angriff die Parade (BOTH_P1_S1_T_); danach greift die Figur weiter an.
- Rot (der Ersatz von Stufe 1): 38 OK, 10 FEHLER. Grün: 48 OK, 0 FEHLER.
- `scene.h` bindet `kampf.h` nicht mehr ein, sondern nennt nur `struct KampfPlan;`. Wer den Plan liest (kampfszene.cpp, app_saber.cpp, selbsttest.cpp), bindet `kampf.h` ein. Eine Änderung an `kampf.h` übersetzt damit nur noch wenige Dateien neu.

### 9.3 Teil 2.3: die Entscheidung des Servers

- Neue Art im Schneider: `abschnitt <Funktion> <Name> <Anker> [||| <Endanker>]` schneidet ein Stück aus dem Rumpf einer Funktion. Es steht in einem eigenen Teil `KAMPF_SCHEIBE_ABSCHNITT_<Name>`, den eine Funktion der Umgebung in ihren Rumpf einbindet; sie stellt die örtlichen Variablen der Quelle.
- Geschnitten sind zwei Stücke aus WP_SaberDamageTrace (OpenJK wp_saber.cpp:4499; Movie Duels die klassische Fassung :8312, die im Kameramodus läuft):
  - „schaden“ (OpenJK :4575-4905, Movie Duels :8394-8778): bestimmt Stärke des Zugs und Grundschaden wie vor den Spuren.
  - „mano“ (OpenJK :5074-5681, Movie Duels :8945 ff.): „The saber (in-hand) hit another saber“ - Abpraller, Ablenkung, Parade, Knockaway, gebrochene Parade, Sperre.
- Die Spuren selbst rechnet weiter `saberkontakt.cpp`; ihr Ergebnis (saberHitFraction, sabersCrossed, saberHitLocation, saberHitNormal) geht über `KampfKontaktEingabe` hinein.
- Dazu geschnitten: WP_GetSaberDeflectionAngle, WP_SaberParry, WP_SaberBlockNonRandom (Movie Duels auch _MD), WP_BrokenParryKnockDown, PM_KnockawayForParry, PM_BrokenParryForAttack, PM_PowerLevelForSaberAnim, PM_InAnimForSaberMove, PM_VelocityForSaberMove und weitere; Movie Duels dazu G_NPCCinematicNoBlock.
- Die Umgebung kennt jetzt mehrere Figuren: jede hat eine Nummer (`KampfFigurWerte::nummer`), `g_entities` ist ein Verzeichnis; im Kontakt stehen beide Figuren darin und die Schwert-Entity des Getroffenen (Nummer 512 + Nummer der Figur).
- `KampfFigur::lageSetzen(KampfLage)` gibt Ort, Blick und Klingenlage hinein; `KampfFigur::kontakt(gegner, Eingabe, Ausgabe)` ruft die Entscheidung und meldet Klang (Block oder Abprall), Effekt und sofort gestartete Animationen beider Figuren.
- `g_cinematicblocking` (Movie Duels, „1“, g_main.cpp:833) kommt aus `KampfRegeln::kinoOhneParade`. Im Kameramodus gibt es in Movie Duels keine Sperre (wp_saber.cpp:6807).

**Was die Quelle tut (im Unit-Test festgehalten):**

- Beide im Schlag: der Treffende bekommt BLOCKED_ATK_BOUNCE, der Getroffene nichts; Klang des Blocks, Effekt am Ort. Im nächsten Pmove spielt der Treffende die Ablenkung (BOTH_D2_TL___), der Getroffene schlägt weiter. Gleich unter beiden Regelwerken.
- Gegen einen Stehenden, OpenJK: er wehrt ab (saberBlocked BLOCKED_TOP, danach der Knockaway BOTH_K1_S1_T_).
- Gegen einen Stehenden, Movie Duels im Kinomodus: keine Parade. Mit `kinoOhneParade = false` pariert er (BOTH_P1_S1_B_). Movie Duels spielt die Parade sofort über NPC_SetAnim (WP_SaberBlockNonRandom, wp_saber.cpp:18571 ff.), nicht über ps.saberBlocked wie OpenJK; sie steht deshalb in `KampfKontaktAusgabe::startsGegner`.
- Rot (kontakt kehrt sofort zurück): 49 OK, 8 FEHLER. Grün: 57 OK, 0 FEHLER.

**Offen aus 2.3:**

- WP_SabersCheckLock antwortet unter OpenJK „keine Sperre“ (Teil 2.5).
- WP_SaberLose (das Schwert fliegt aus der Hand, nur mit Abwehr unter 2): gemeldet, die Vorschau lässt das Schwert in der Hand.
- G_SetEnemy nach einer Parade gegen ein anderes Team: gemeldet; in BS_CINEMATIC führt die Vorschau keinen Feind (Stufe 4).
- Die Spur „push enemies away“ im Stück „schaden“ (OpenJK :4823-4870) antwortet frei: der Gegner wird nicht weggeschoben, die Orte bleiben die des Skripts.
- `kampfszene.cpp` gibt bisher allen Figuren die Nummer 1; für den Kontakt braucht jede eine eigene (Teil 2.4).

### 9.4 Teil 2.4: die Kopplung in der Vorschau

- **Wo der Kontakt entsteht:** Die Lage der Klingen rechnet der Speicher der Takte in `gui/app_saber.cpp` (Clientbilder alle 8 ms, Serverbilder alle 50 ms, Schnappschüsse je Sekunde). Dort läuft jetzt je Kämpfer ein `KampfLauf` mit - die Figur samt Plan bis hierher, kopierbar.
- **Reihenfolge wie im Spiel:** `saberServerTakt` ruft für jede Figur der Reihe nach erst ihren Pmove dieses Serverbilds (`SaberKampf::denken`), dann die Spuren ihres Schwerts. Trifft eine Klinge ein Schwert, ruft `klingenSpur` die Entscheidung des Servers (`SaberKampf::kontakt` → `KampfFigur::kontakt`). Sie schreibt die Folgen in beide Figuren; der nächste Pmove spielt sie.
- **Der Plan der Szene:** Nach einer Folge wird der Rest des Kampfs dieser Figur von ihrem Stand aus zu Ende gerechnet und als `Actor::kampf` veröffentlicht. Bis zum gerechneten Serverbild ist er endgültig, dahinter so, wie er ohne weiteren Kontakt weiterginge. Ohne Kontakt entsteht genau der Plan vom Aufbau der Szene (Unit-Test: KampfLauf gleich kampfPlanRechnen).
- **Was der Aufbau der Szene dafür merkt:** `Actor::kampfQuelle` - die Figur vor dem ersten Denkbild und die Eingabe jedes Denkbilds (Weg, Skriptanimationen, SET_FIRE_WEAPON). Jede Figur bekommt ihre eigene Nummer (Index + 1).
- **Springen auf der Zeitleiste:** Die Kampfläufe stehen in den Schnappschüssen des Speichers; nach einem Sprung beginnt die Rechnung dort neu und kommt zu denselben Kontakten und Plänen.
- **Klang:** Sagt die Entscheidung „Abprall“, fällt `saberbounce<1-3>.wav` statt des Blockklangs (WP_SaberBounceSound, wp_saber.cpp:808 OpenJK, :2265 Movie Duels).
- **Ohne Kämpfer** bekommt `saberServerTakt` keinen Rückruf; der Ablauf ist der bisherige.
- `BHED_KAMPF_KONTAKT=0` schaltet die Kopplung ab (Rot-Lauf: der Stand von Stufe 1).

**Selbsttest `kampf`, Punkt 10** (md_afif/cutscene2_sith, Saaten 1 bis 5): Nach einem Klirren spielt der Treffende den Abpraller oder die Ablenkung.

| Saat | Rot (BHED_KAMPF_KONTAKT=0) | Grün |
|---|---|---|
| 1 | 3 Klirren, 0 mit Folge | 3 Klirren, 3 mit Folge (BOTH_D2_TR___, BOTH_D2_BR___, BOTH_B2_T____) |
| 2 | 4 Klirren, 0 | 2 Klirren, 2 (beide BOTH_D2__R___) |
| 3 | 0 | 0 |
| 4 | 5 Klirren, 0 | 2 Klirren, 2 (BOTH_D2_TR___, BOTH_B2_T____) |
| 5 | 4 Klirren, 0 | 2 Klirren, 2 (BOTH_D2__R___, BOTH_D2_BR___) |
| Summe | 16 OK, 1 FEHLER (Punkt 10) | 17 OK, 0 FEHLER |

Mit den Folgen klirrt es seltener: Nach dem Abpraller steht die Klinge nicht mehr im gegnerischen Schwert, die Wiederholungen in den folgenden Serverbildern fallen weg. Saat 0 hat kein Klirren; ihr Kampf ist der von Stufe 1 (kleinster Klingenabstand weiter 12,5 bei 400 ms).

**Offen aus 2.4:**

- Die Entscheidung läuft im Spiel auch, wenn sich die Schwerter nur kreuzen (sabersCrossed 0 bis 32) ohne Treffer; `klingenSpur` kehrt dort zurück. Ohne Sperre hat das keine Folge - für Teil 2.5 nötig.
- Ein Kämpfer, dessen Kampf noch nicht begonnen hat, wird im Kontakt als Stehender behandelt; eine Folge für ihn spielt erst sein erstes Denkbild.
- Wer die Szene ohne die Vorschau liest (Tests ohne Fenster), sieht den Plan ohne Kontakt.

### 9.5 Abgabe „Stufe 2 Teil A“ (2.2 bis 2.4)

Der Hauptchat hat den Zuschnitt entschieden: 2.2 bis 2.4 gehen als Teil A; danach folgen 2.6 (Treffer am Körper) und 2.5 (Sperre, nur OpenJK - während der Sperre stehen die Figuren dort, wo die Engine sie hinstellt; vorher ein Plan, wie der Ort wieder auf den Weg des Skripts kommt).

**Gegenproben mit dem Bau von Teil A:**

| Lauf | Ergebnis |
|---|---|
| Selbsttest `kampf`, Direct3D 12 | 17 OK, 0 FEHLER |
| Selbsttest `kampf`, Direct3D 11 | 16 OK, 0 FEHLER (ohne die Zeile zum Direct3D-12-Abgeber) |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die Zeitprüfung „academy1_intro - Filmdurchgang“ wie in 8.7b (26,8 / 11,6 ms; die Basis 26,7 / 10,7 ms) |
| Unit-Test `kampf` | 63 OK, 0 FEHLER |
| Lints | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied (keine neuen Texte, keine neuen Knöpfe) |

**Handbuch:** Die Notiz „Fights in cutscenes“ sagt jetzt, was geschieht, wenn sich die Klingen treffen (6 Sprachen). Handbuchbilder ändern sich nicht: Teil A bringt keinen neuen Knopf, und kein Handbuchbild zeigt einen Kampf.

**Bilder für den Nutzer:** `Y:/werkzeuge/kampf/bilder3/` - Fenster 2560 mit Oberfläche 1,0 (die 3D-Ansicht rund 1350 Bildpunkte breit), Saat 1 (drei Klirren bei 0,5 s, 1,05 s und 1,35 s). Vorher = `BHED_KAMPF_KONTAKT=0` (der Stand von Stufe 1 mit derselben Saat), nachher = Teil A. Bei 0,6 s führt Obi-Wan vorher seinen Schlag weiter nach links; nachher ist seine Klinge nach oben abgelenkt (BOTH_D2_TR___).

**Geänderte gemeinsame Dateien:** `include/bhed/scene.h` (nur noch die Namen KampfPlan und KampfQuelle statt `kampf.h`; `Actor::kampfQuelle`), `include/bhed/saberkontakt.h` und `src/saberkontakt.cpp` (SaberKampf, SaberKontakt, ein weiterer Parameter von saberServerTakt mit Vorgabe), `gui/app_saber.cpp`, `gui/selbsttest.cpp` (eine Einbindung), `tools/handbuch/inhalt_szene.py`, `inhalt_es.py`, `inhalt_cs.py`. Eigene Dateien: `include/bhed/kampf.h`, `src/kampf/*`, `src/kampfszene.cpp`, `tests/kampf.cpp`, `gui/selbsttest_kampf.inc`, `tools/kampf_scheibe.py`.

**Changelog (Teil A):**

- en: Mission preview: when the lightsabers meet in a cutscene fight, the fighters now react as in the game - the one who strikes bounces off or is deflected. Under OpenJK a figure that is not striking parries; in Movie Duels figures in cutscenes do not parry by themselves.
- de: Mission-Vorschau: Treffen sich in einem Kampf einer Zwischensequenz die Lichtschwerter, reagieren die Kämpfer jetzt wie im Spiel - der Schlagende prallt ab oder wird abgelenkt. Unter OpenJK pariert eine Figur, die gerade nicht schlägt; in Movie Duels parieren Figuren in Zwischensequenzen nicht von selbst.
- zh: 任务预览:过场动画的战斗中光剑相碰时,角色现在会像游戏中一样作出反应:出招者被弹开或被偏转。在 OpenJK 下,当时没有出招的角色会格挡;在 Movie Duels 中,过场动画里的角色不会自动格挡。
- ja: ミッションプレビュー:カットシーンの戦闘でライトセーバーがぶつかると、キャラクターがゲームと同じように反応するようになりました。斬りかかった側は弾かれるか、そらされます。OpenJK では、そのとき斬っていないキャラクターは受け流します。Movie Duels ではカットシーン中のキャラクターは自動では受け流しません。
- es: Vista previa de misión: cuando los sables de luz se encuentran en un combate de una escena, los combatientes reaccionan ahora como en el juego: el que golpea rebota o es desviado. Bajo OpenJK, una figura que no está golpeando para el golpe; en Movie Duels las figuras de las escenas no paran por sí solas.
- cs: Náhled mise: když se v souboji ve filmové scéně setkají světelné meče, bojovníci teď reagují jako ve hře - útočník se odrazí nebo je odkloněn. Pod OpenJK postava, která právě neútočí, úder vykryje; v Movie Duels postavy ve filmových scénách samy nekryjí.

**Offen nach Teil A** (für den Nachfolger, Einzelheiten in `Y:/werkzeuge/kampf/UEBERGABE.md`): Treffer am Körper (2.6; in md_afif/cutscene2_sith sind beide Kämpfer während des Kampfs `SET_SOLID false` und `SET_INVINCIBLE true`, dort gibt es keine), Saber-Sperre unter OpenJK (2.5), das Schwert aus der Hand (WP_SaberLose), der neue Feind nach einer Parade (G_SetEnemy), das Wegschieben des Gegners („push enemies away“).

**Stand der Abgabe:** umgesetzt auf karte1 = 45958daa9 (ohne Konflikte). Auf genau diesem Stand: Bau (jkstudio, kampf_probe) Rückgabe 0, Unit-Test `kampf` 63 OK / 0 FEHLER, Selbsttest `kampf` unter Direct3D 12 grün 17 OK / 0 FEHLER und rot mit `BHED_KAMPF_KONTAKT=0` 16 OK / 1 FEHLER (Punkt 10), Lints 0 von 33 rot. `missionsbau`, `spulen`, `zeitleiste1` und der Lauf unter Direct3D 11 liefen auf dem Stand zwei Umsetzungen davor (748e28386); den vollen ctest und `missionsbau` fährt der Hauptchat in der Abnahme.

## 10. KAMPF a (21.11.2026): Machtkräfte in Zwischensequenzen - Teil a1+a2: der Blitz am Werfer und am Ziel

Zweig `p_kampf_a` (von karte1 a31779d56), Auftrag `auftraege/auftrag_kampf_a.md`, Werkzeuge `Y:/werkzeuge/kampf` (Dateien `a_*`). Der Hauptchat wollte a1+a2 als eigenen Teil; Stoß (a3), Griff (a4) und der Rest (a5) folgen.

### 10.1 Bestandsaufnahme

Gezählt mit `a_macht.py` über die dekompilierten Skripte (`a_macht.tsv`: Regelwerk, Skript:Zeile, affect, Kamera, Befehl, Wert); nur `SET_FORCE_<Kraft>` ohne `_LEVEL`:

| Befehl | Movie Duels (Zeilen / Skripte) | Jedi Academy |
|---|---|---|
| SET_FORCE_LIGHTNING | 35 an, 33 aus / 16 (md_fas 5, md_gd 2, md_ithote 2, md_po 2, md_tfu 2, md_afh 2, md_dd 1, md_wote 1) | 1 an, 2 aus / 2 (taspir2/darksidechosen, _skip) |
| SET_FORCE_PUSH_FAKE | 14 / 7 (md_tfu 5, md_ga 2) - jede Zeile ein Stoß, auch "false" | 2 / 1 (taspir2/roshconfrontation) |
| SET_FORCE_GRIP | 4 / 2 (md_roc/cin2_jedi, _sith) | 3 / 3 (kor1, keine Zwischensequenz) |
| SET_FORCE_PUSH | 4 / 2 (md_gd/cin3_jedi, _sith) | 1 / 1 |
| SET_FORCE_RAGE | 1 / 1 (md_wote/cin3) | - |
| SET_FORCE_HEAL, _PULL | - | 4 / 2, 1 / 1 |
| SET_FORCE_SABERTHROW "3" | 1 (md_jt2, wirkt wie "false") | - |

Alle Stellen von Movie Duels stehen in Skripten mit Kamera. `SET_FORCE_LIGHTNING_LEVEL` setzen md_dd/end_sith (emperor2 3), md_tfu/end_* (pal3, sta4 3), md_wote/cin4 (lukepilot4 2).

**Herkunft im Spiel:** `Q3_SetForcePower` (Q3_Interface.cpp:6654 MD, :5986 OJ) setzt bzw. löscht das Bit der Kraft in `ps.forcePowersForced`; `SET_FORCE_PUSH_FAKE` ruft den Stoß sofort (Q3_Interface.cpp:10210-10228 MD: im Kameramodus `ForceThrow_JKA(ent, qfalse, qtrue)`; :9502-9504 OJ: `ForceThrow(ent, qfalse, qtrue)`) - ohne den Wert zu lesen. `SET_FORCE_<Kraft>_LEVEL` geht über `Q3_SetForcePowerLevel` (Q3_Interface.cpp:3930 ff. OJ, Abstand in der Aufzählung ab SET_FORCE_HEAL_LEVEL, :9428-9445). Das Skript läuft am Ende von NPC_Think; im nächsten `ClientThink_real` ruft `WP_ForcePowersUpdate` (g_active.cpp:5238 OJ, vor dem Pmove) `WP_CheckForcedPowers`, das für den Blitz `BUTTON_FORCE_LIGHTNING` hält (wp_saber.cpp:14202 OJ, :48733 MD).

**Was die Vorschau bis dahin tat:** `src/scene.cpp` kannte keinen dieser Befehle (nur `src/mpfelder.cpp` führt sie für den MP-Editor als "Unbekannt") - sie wurden übergangen. Sichtbar war nur, was das Skript selbst an Animationen setzt (meist `SET_ANIM_*_FORCED BOTH_FORCE_2HANDEDLIGHTNING_HOLD`): kein Blitz, kein Klang, keine Wirkung am Ziel.

### 10.2 Ansatz: dieselbe Engine-Scheibe, um die Kräfte erweitert

Wie Stufe 1 und 2 (8.1): nichts abgeschrieben, sondern aus der Quelle geschnitten (`tools/kampf_scheibe.py`, Listen `src/kampf/kampf_<md|oj>_liste.txt`, Abschnitt am Ende "KAMPF a"):

| Stück | OpenJK | Movie Duels |
|---|---|---|
| WP_ForcePowersUpdate, WP_CheckForcedPowers | wp_saber.cpp:14246, :14160 | :48834, :48660 |
| WP_ForcePowerStart / Stop / Usable / Available / Drain / Regenerate | :12660 / :12964 / :12818 / :12797 / :12637 / :12613 | :45796 / :46240 / :46057 / :46035 / :45709 / ... |
| ForceLightning, ForceLightningAnim, ForceLightningCheck2Handed | :10910, :10874, :10860 | :38079, (static), :36468 |
| ForceShootLightning, ForceLightningDamage | :11156, :10983 | (static), (static, 796 Zeilen) |
| der Fall FP_LIGHTNING aus WP_ForcePowerRun (Abschnitt "blitzLauf") | :13848-13874 | wp_force_power_run :47679-47717 |
| Q3_SetForcePower, Q3_SetForcePowerLevel | Q3_Interface.cpp:5986, :3930 | :6654, :4222 |
| dazu | InFOV, PM_RollingAnim, WP_AbsorbConversion, PM_ForceUsingSaberAnim; Tabellen forcePowerNeeded, forceSpeedValue | dieselben und WP_LightningDrain, Manual_Hand_Block_Lightning(_NPC), WP_IsScriptInvisible, WP_RepulsePending, WP_ForceArcRelease/LetGo, char_is_force_user_attacker, jedi_win_po, DarkStasisLevel, Tabelle darkStasisTime |

Je Denkbild (KampfFigur::takt): erst die Befehle des Skripts aus dem Denkbild davor (Q3_SetForcePower/-Level, geschnitten), dann wie ClientThink_real `WP_ForcePowersUpdate` vor dem Pmove, dann PM_DropTimers und - in der Machtphase - PM_TorsoAnimation (sie hält die Machtanimationen, bg_panimate.cpp:5639 und :5724 OJ). Eine Figur nur mit Kräften (kein SET_FIRE_WEAPON) rechnet sonst keinen Pmove; ihr Oberkörper gehört außerhalb der Machtphase der Vorschau (pmanim). Im Kameramodus ist in Movie Duels `g_SerenityJediEngineMode` 0 (G_SetSJEModeScope, g_active.cpp:12154, gilt auch für das Skript der Figur) - es laufen die klassischen Fassungen, nicht ForceLightningDamage_MD/_AMD.

**Was die Umgebung beantwortet** (kampf_<r>.cpp, Abschnitt "KAMPF a"):

| Frage | Antwort |
|---|---|
| G_SoundOnEnt, G_Sound, G_SoundIndex (s.loopSound) | gemeldet: Klang mit Figur und Kanal, Schleife als Name (eine Tafel der Namen wie CS_SOUNDS) |
| G_PlayEffect (Movie Duels: saber/fizz, force/HBlockLightning an der Hand) | gemeldet: Effekt mit Ort/Richtung bzw. Figur und Bolzen |
| G_Damage | gemeldet, nicht angewandt - Treffer am Körper sind Teil c (2.6) |
| gi.EntitiesInBox, gi.inPVS, gi.trace (ForceShootLightning) | die anderen Figuren des Denkbilds (`KampfZiel`) mit Sicht und Spur, die die Vorschau beantwortet (kampfMachtZiele, nach der Schwerkraft): inPVS aus der Sichttabelle, die Spur von handLPoint zur Mitte gegen die Welt, die Linie (Stufe 1-2) gegen Welt und Kästen der Figuren |
| renderInfo.handLPoint/handRPoint/eyePoint | die Bolzen `*l_hand`, `*r_hand` und das Auge des gezeichneten Skeletts im letzten Clientbild vor dem Serverbild (8-ms-Raster) |
| Jedi_DodgeEvasion / jedi_dodge_evasion (nur die Linie, Ziel mit FP_LEVITATION) | OFFEN: gemeldet ("weicht nicht aus") |
| G_AddVoiceEvent (Movie Duels: EV_ANGER am Ziel) | OFFEN: gemeldet, keine Stimme |
| andere Kräfte (ForceThrow, ForceGrip, ForceHeal ...) | unerwartet - in diesem Teil reicht kampfszene.cpp nur FP_LIGHTNING durch (machtImTeil) |

### 10.3 Szene und Vorschau

- **Szene** (`src/scene.cpp`): `SET_FORCE_<Kraft>` wird zum Schritt `Macht` (Kraft als FP-Name, 1 bei "true" ohne Groß/klein), `SET_FORCE_<Kraft>_LEVEL` zu `MachtStufe` (atoi), `SET_NO_FORCE` zu `KeineMacht`; `SET_FORCE_PUSH_FAKE` heißt "PUSH_FAKE" (für a3 - jede Zeile ein Stoß). Am Zustand (Actor::at) ändern sie nichts.
- **Plan** (`src/kampfszene.cpp`): eine Figur, der das Skript den Blitz setzt, bekommt eine KampfFigur mit `macht` (die Kräfte der .npc, die Waffe der Szene), auch ohne SET_FIRE_WEAPON. Die Befehle gelten im Denkbild nach dem Befehl. Die Eingaben gehen bis zum Ende der Szene (der Blitz hält über das Skript hinaus nach). Der Plan führt je Denkbild `blitz` (0 aus, 1 Linie, 2 Bogen, 3 Bogen mit beiden Händen - wie cgame entscheidet), die Klänge, s.loopSound, die Effekte des Servers und die Folgen an den Zielen; der Oberkörper gehört in der Machtphase dem Plan (Stücke "Macht", die Haltungsanimationen laufen im Kreis, loopFrames der animation.cfg).
- **Ziele** (`kampfMachtZiele`, aus `gui/app_bewegung.cpp` nach der Schwerkraft): der Plan jeder Figur mit Blitz wird mit den Zielen jedes Denkbilds noch einmal gerechnet (er bleibt derselbe) - die anderen Figuren mit Ort, Kasten (halbBreite, hoeheOben bzw. hockHoehe, -24), Team (.npc und SET_PLAYER_TEAM), Waffe und Klinge, SCF_NO_FORCE (SET_NO_FORCE und die Vorgaben von NPC_SetMiscDefaultData: Yoda, in Movie Duels auch die Yoda-Fassungen, Snoke, Emperor_Palpatine und "forceUser" der .npc), NPCAI_BOSS_CHARACTER (Klassen DESANN, TAVION, LUKE, KYLE, tavion_scepter, alora_dual, Yoda; Movie Duels dazu CLASS_YODA), EF_NODRAW. Was am Ziel geschieht, steht danach als `Actor::machtFolge` (Animationen) und `machtSchock` (PW_SHOCKED) an ihm.
- **Vorschau** (`gui/app_macht.cpp`): der Blitz als Effekt je Clientbild im 8-ms-Raster an den Bolzen `*l_hand` (und `*r_hand` bei beiden Händen), Richtung bzw. ganze Achse aus den Winkeln der Figur (AnglesToAxis; dafür kann `EffectInstance` jetzt die ganze Achse tragen, `achseGesetzt`); OpenJK in jedem Bild (cg_players.cpp:7826), Movie Duels höchstens alle 50 ms je Figur (CG_ContinuousFxReady, cg_lightningFxInterval "50"), beide mit force/lightning bzw. force/lightningwide (cg_SerenityJediEngineMode "0"). Die Klänge auf ihrem Kanal an der Figur, G_Sound als Ereignis am Ort, s.loopSound als Schleife, und am Ziel die Hülle (gfx/misc/electric bzw. fullbodyelectric2, RF_RGB_TINT, je Bild mit 60 %, in den letzten 500 ms die Helligkeit wörtlich nach cg_players.cpp:4764) samt Knistern (energy_crackle.wav, 10 %). Die Würfe von cgame (Q_flrand, rand) zieht die Vorschau aus Bild und Figur - nach einem Sprung zeigt dasselbe Bild dasselbe.

### 10.4 Was die Quelle tut (im Unit-Test festgehalten, beide Regelwerke)

- SET_FORCE_LIGHTNING "true": im nächsten Denkbild ForceLightning - ohne Waffe und mit Stufe 3 gleich die Haltung BOTH_FORCE_2HANDEDLIGHTNING_HOLD (ForceLightningAnim: die Anfangsanimation nur, wenn der Oberkörper schon in ihr ist), der Klang auf CHAN_BODY, s.loopSound, der Blitz mit beiden Händen.
- Mit brennendem Schwert und Stufe 2: die Linie an der linken Hand (BOTH_FORCELIGHTNING_HOLD).
- SET_FORCE_LIGHTNING_LEVEL vor dem Blitz gibt einer Figur ohne FP_LIGHTNING der .npc die Kraft (forcePowersKnown); ohne Stufe bleibt SET_FORCE_LIGHTNING wirkungslos (WP_ForcePowerUsable).
- "false" in Denkbild 30: der Blitz läuft bis Denkbild 39 nach (forcePowerDuration = level.time + 500 beim letzten Halten) und endet mit BOTH_FORCE_2HANDEDLIGHTNING_RELEASE; danach keine Schleife.
- Ohne "false": OpenJK hält ihn, solange das Skript ihn hält (NPCs zahlen keine Punkte). Movie Duels zieht 25 Punkte je Sekunde ab, mit beiden Händen 50 (WP_LightningDrain) - von 99 Punkten nach dem Start reicht es für 40 Denkbilder, dann WP_ForcePowerStop.
- Eine Haltung, die kürzer ist als der Blitz, beginnt immer wieder neu: nach ihrem Timer setzt PM_TorsoAnimation den Oberkörper auf die Beine (bg_panimate.cpp:5724 OJ, WP_NONE), im nächsten Denkbild startet ForceLightningAnim sie wieder.
- Ziele: vor dem Werfer (Kegel dot ≥ 0,5, 512 Einheiten) geschockt, dahinter nicht, mit SET_NO_FORCE nie; PW_SHOCKED 500 ms (OpenJK) bzw. 1500 ms (Movie Duels); lightninghit<1-3> am Ziel in etwa jedem dritten Denkbild (.wav OpenJK, .mp3 Movie Duels); ein Boss widersteht unter OpenJK mit BOTH_RESISTPUSH.
- Rot (BHED_KAMPF_MACHT=0): 71 OK, 24 FEHLER. Grün: 95 OK, 0 FEHLER.

### 10.5 Rot/Grün im Selbsttest `kampf` (Punkte 11 bis 16)

Rot ist derselbe Bau mit `BHED_KAMPF_MACHT=0` (die Kräfte aus dem Skript sind aus - der Stand vor KAMPF a). Für Rot/Grün und die Bildfolge reicht `BHED_KAMPF_NUR_MACHT=1` (nur diese Punkte).

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 11: emperor2 (md_dd/end_sith) führt den Blitz mit beiden Händen | FEHLER (kein Plan) | OK: 28500 bis 30450 ms, 40 Denkbilder (danach reichen die Punkte nicht mehr, WP_LightningDrain); die Haltung beginnt alle 650 ms neu |
| KAMPF 12: der Blitz wird an den Händen gezeichnet, nur solange er läuft | FEHLER | OK: bei 29472 ms 21 Effekte an den Händen, 1 s davor und 1,5 s danach keiner |
| KAMPF 13: Klang auf CHAN_BODY und Schleife | FEHLER | OK: lightning3.mp3 bei 28500 ms, Schleife lightningloop.mp3 |
| KAMPF 14a: vader5 steht 154 Einheiten vor ihm, im selben Team (TEAM_ENEMY) - wie im Spiel nicht getroffen | FEHLER (nicht als Ziel gefragt) | OK: in 80 Denkbildern als Ziel gefragt, Sicht ja, Spur frei, kein Schock |
| KAMPF 14b: md_tfu/end_jedi - getroffen, wer vor einem Werfer steht und zu einem anderen Team gehört | FEHLER (kein Blitz) | OK: pal3 Blitz 41200-64000 ms, sta4 42250-56800 ms; kot2 (SET_PLAYER_TEAM TEAM_PLAYER) geschockt 41200-44650 ms |
| KAMPF 14c: die Hülle des Schocks wird gezeichnet | FEHLER (0) | OK: in 16 Bildern 8 mal (cgame zeigt sie in 60 % der Bilder) |
| KAMPF 15: nichts Unerreichbares | OK | OK |
| KAMPF 16: unter OpenJK | FEHLER | OK: 28500 bis 32100 ms (73 Denkbilder: bis 500 ms nach dem "false" um 31600), lightning.wav, Schleife lightning2.wav |
| Summe (nur die Punkte der Kräfte) | 3 OK, 7 FEHLER | 10 OK, 0 FEHLER |

Bilder für den Nutzer: `Y:/werkzeuge/kampf/bilder_a/` (siehe 10.7).

### 10.6 Offen nach a1+a2

- Schaden, Schmerz und Tod am Ziel (G_Damage ist gemeldet, nicht angewandt): Teil c (2.6).
- Die Linien von CG_ForceElectrocution am geschockten Ziel (je Bild ein Bolzen, 40-80 Einheiten Spur, Blitz nur bei Treffer oder 6 %) - die Hülle ist da, die Linien nicht.
- Die Brandspuren des Blitzes in Movie Duels (CG_LightningScorch, cg_lightningMarks "1").
- Ein Ziel, das ausweicht (Jedi_DodgeEvasion / jedi_dodge_evasion; nur die Linie der Stufen 1-2 gegen ein Ziel mit FP_LEVITATION): gemeldet, nicht geschnitten.
- Die Parade eines Ziels mit Schwert unter OpenJK (saberBlocked = BLOCKED_UPPER_LEFT, wp_saber.cpp:11071) spielt erst sein nächster Pmove - für ein Ziel ohne eigene KampfFigur steht sie nur in KampfZielFolge::geblockt.
- Stimmen (G_AddVoiceEvent: EV_DEFLECT, EV_ANGER) sind gemeldet, nicht gespielt.
- Figuren zwischen Werfer und Ziel halten den Blitz nicht auf (die Spur läuft nur gegen die Welt; wer im Spiel SET_SOLID true ist, kennt die Szene nicht).
- self->enemy / traceEnt->enemy (der Blitz trifft auch einen Feind im eigenen Team): in BS_CINEMATIC führt die Vorschau keinen Feind (Stufe 4).
- Stoß (SET_FORCE_PUSH_FAKE, SET_FORCE_PUSH), Griff, Rage und die übrigen Kräfte: Teile a3 bis a5.

### 10.7 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** neue Notiz „Machtkräfte in Zwischensequenzen“ nach „Kämpfe in Zwischensequenzen“ (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py`). Keine neuen Knöpfe, keine neuen Texte im Programm (`gen_i18n.py`, `gen_hilfe_orte.py` ohne Unterschied). Handbuchbilder ändern sich nicht (keines zeigt eine Szene mit Machtblitz).
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_a/`, Fenster 2560 mit Oberfläche 1,0, Fotos 2538 breit, nichts verkleinert; vorher = derselbe Bau mit `BHED_KAMPF_MACHT=0`, jeweils `_vorher.gif`, `_nachher.gif`, `_vorher_nachher.gif`, Einzelbilder in `einzel/`):
  - `macht_*` - md_dd/end_sith durch die Kamera der Szene, ab 300 ms vor dem Blitz alle 100 ms (24 Bilder): emperor2 mit dem Blitz aus beiden Händen.
  - `machtziel_*` - md_tfu/end_jedi durch die Kamera der Szene (16 Bilder): pal3 und sta4 mit dem Blitz.
  - `machtschock_*` - dieselbe Stelle mit der freien Kamera vor kot2 (12 Bilder): die flackernde Hülle des Schocks (gfx/misc/electric bzw. fullbodyelectric2, in etwa jedem zweiten Bild).
- **Gemeinsame Dateien:** `include/bhed/scene.h` (Schrittarten Macht, MachtStufe, KeineMacht; Actor::machtQuelle, machtFolge, machtSchock; NpcDef::kraftNutzer; SzenenHilfe::haende; kampfMachtAn, kampfMachtZiele), `src/scene.cpp` (Lesen der Befehle, machtKraftName, "forceUser"), `include/bhed/efxdraw.h` und `src/efxdraw.cpp` (EffectInstance::achseGesetzt/achse1/achse2 - ohne sie bitgleich), `gui/app_internal.h`, `gui/app_view3d.cpp` (figurHaende, hilfe.haende), `gui/app_view3d_bedienung.inc` (Effekte, Klänge, Hülle), `gui/app_bewegung.cpp` (kampfMachtZiele nach der Schwerkraft), `gui/app_ton.cpp` (Schleife), `gui/app_effektvorrat.cpp` (die Blitze im Vorrat), `gui/selbsttest.cpp` (eine Deklaration), `CMakeLists.txt` (gui/app_macht.cpp), `tools/handbuch/inhalt_szene.py`, `inhalt_es.py`, `inhalt_cs.py`. Eigene: `include/bhed/kampf.h`, `src/kampf/*`, `src/kampfszene.cpp`, `gui/app_macht.cpp`, `gui/selbsttest_kampf.inc`, `tests/kampf.cpp`.
- **Ohne Kräfte im Skript** läuft kein neuer Code im Ablauf: kampfPlaeneRechnen sieht keinen Schritt Macht, kampfMachtZiele findet keinen Plan mit Blitz, machtEffekteBei/machtKlaengeStarten/machtSchockHuelle kehren ohne Plan bzw. Schock sofort zurück; die Kämpfer von Stufe 1 und 2 rechnen wie bisher (WP_ForcePowersUpdate läuft nur für Figuren mit Kräften, loopFrames nur für sie und ihre Ziele).

### 10.8 Changelog (Teil a1+a2)

- en: Mission preview: Force lightning in cutscenes now plays as in the game. When the script sets SET_FORCE_LIGHTNING on a figure (Movie Duels, for example the Emperor in md_dd/end_sith), it casts the lightning with the engine's animation, sound and loop, and the bolts come from its hands for as long as the game keeps them up. Figures in front of it are struck: they flicker with electricity, a boss resists, a figure with a lightsaber may block. Works under Movie Duels and OpenJK.
- de: Mission-Vorschau: Der Machtblitz in Zwischensequenzen läuft jetzt wie im Spiel. Setzt das Skript SET_FORCE_LIGHTNING für eine Figur (Movie Duels, zum Beispiel der Imperator in md_dd/end_sith), wirkt sie den Blitz mit Animation, Klang und Schleife der Engine, und die Blitze kommen aus ihren Händen, so lange, wie das Spiel sie hält. Figuren vor ihr werden getroffen: Sie flackern vor Elektrizität, ein Boss widersteht, eine Figur mit Lichtschwert kann abwehren. Unter Movie Duels und OpenJK.
- zh: 任务预览:过场动画中的原力闪电现在与游戏中一样。脚本对角色设置 SET_FORCE_LIGHTNING 时(Movie Duels,例如 md_dd/end_sith 中的皇帝),它会以引擎的动画、声音和循环施放闪电,电弧从双手发出,持续时间与游戏相同。站在它前方的角色会被击中:身上闪烁电光,首领会抵抗,持光剑的角色可能挡住。适用于 Movie Duels 和 OpenJK。
- ja: ミッションプレビュー:カットシーンのフォース・ライトニングがゲームと同じように再生されるようになりました。スクリプトがキャラクターに SET_FORCE_LIGHTNING を設定すると(Movie Duels、たとえば md_dd/end_sith の皇帝)、エンジンのアニメーション、音、ループで電撃を放ち、ゲームが保つ間だけ手から電撃が出ます。前に立つキャラクターは打たれ、電気で明滅し、ボスは抵抗し、ライトセーバーを持つキャラクターは防ぐことがあります。Movie Duels と OpenJK の両方で動作します。
- es: Vista previa de misión: el rayo de la Fuerza en las escenas se reproduce ahora como en el juego. Cuando el script pone SET_FORCE_LIGHTNING a una figura (Movie Duels, por ejemplo el Emperador en md_dd/end_sith), esta lanza el rayo con la animación, el sonido y el bucle del motor, y los rayos salen de sus manos mientras el juego los mantiene. Las figuras que tiene delante reciben el golpe: parpadean con electricidad, un jefe resiste y una figura con sable de luz puede bloquear. Funciona con Movie Duels y OpenJK.
- cs: Náhled mise: silový blesk ve filmových scénách teď probíhá jako ve hře. Když skript nastaví postavě SET_FORCE_LIGHTNING (Movie Duels, například Imperátor v md_dd/end_sith), sešle blesk s animací, zvukem a smyčkou enginu a blesky vycházejí z jejích rukou tak dlouho, jak je hra drží. Postavy před ní jsou zasaženy: jiskří elektřinou, boss odolá, postava se světelným mečem může blesk odrazit. Funguje pod Movie Duels i OpenJK.

### 10.9 Gegenproben, Lints, ctest (Stand karte1 = a31779d56)

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | grün 95 OK, 0 FEHLER; rot (`BHED_KAMPF_MACHT=0`) 71 OK, 24 FEHLER |
| Selbsttest `kampf` nur die Kräfte (`BHED_KAMPF_NUR_MACHT=1`) | grün 10 OK, 0 FEHLER; rot 3 OK, 7 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 25 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 24 OK, 0 FEHLER (ohne die Zeile zum Direct3D-12-Abgeber) |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die bekannte Zeitprüfung „academy1_intro - Filmdurchgang“ (21,05 / 8,76 ms je Bild, unter Last der anderen Agenten; dasselbe Verhältnis wie in 8.7b und 9.5 mit der Basis) |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied |
| ctest -j8 im eigenen Bauordner (ALL_BUILD auf eefe522b6) | 295 von 295 (338 s) |

## 11. KAMPF a3 (21.11.2026): der Stoß - SET_FORCE_PUSH_FAKE und SET_FORCE_PUSH (ohne das Brechungsbild)

Zweig `p_kampf_a` (auf a1+a2), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `a3_*`). Der Hauptchat wollte a3 in zwei Teilen: zuerst Stoßanimation, Klang, Wirkung am Ziel und den Wurf (dieser Teil), danach a3b das Bild wie im Spiel (CG_ForcePushRefraction bei cg_renderToTextureFX "1").

### 11.1 Die Stellen in den Skripten (aus `a_macht.tsv`)

| Regelwerk | Skript:Zeile | Figur | Befehl |
|---|---|---|---|
| MD | md_tfu/cin1_jedi:18, :20; cin1_sith:17, :19 | vad4 | SET_FORCE_PUSH_FAKE true, 100 ms später false |
| MD | md_tfu/cin2_bonus, cin2_jedi, cin2_sith :49, :51 | sta2 | SET_FORCE_PUSH_FAKE true / false |
| MD | md_ga/intro_jedi:643, :645; intro_sith:320, :322 | bul1 | SET_FORCE_PUSH_FAKE true / false |
| MD | md_gd/cin3_jedi:20, :22; cin3_sith:20, :22 | dooku4 | SET_FORCE_PUSH true, 1 ms später false |
| JKA | taspir2/roshconfrontation:35, :279 | npc_rosh1, npc_fakePlayer2 | SET_FORCE_PUSH_FAKE true |
| JKA | taspir2/tauntingalora3spawn:10 | (die Figur des affect) | SET_FORCE_PUSH true |

**Herkunft im Spiel:**
- `SET_FORCE_PUSH_FAKE` ruft den Stoß sofort, ohne den Wert zu lesen - jede Zeile ein Stoß, auch "false": `CQuake3GameInterface::Set`, Fall SET_FORCE_PUSH_FAKE - OpenJK Q3_Interface.cpp:9502-9504 `ForceThrow( &g_entities[entID], qfalse, qtrue )`; Movie Duels :10210-10228, im Kameramodus (g_SerenityJediEngineMode 0, G_SetSJEModeScope) `ForceThrow_JKA(&g_entities[entID], qfalse, qtrue)`. ICARUS läuft am Ende von NPC_Think nach ClientThink (NPC.cpp:2529-2531 OJ) - der Stoß gehört in das Denkbild des Befehls, nach dessen Pmove.
- `SET_FORCE_PUSH` "true" setzt das Bit (Q3_SetForcePower, Q3_Interface.cpp:9499 OJ); der nächste ClientThink ruft über WP_ForcePowersUpdate -> WP_CheckForcedPowers einmal `ForceThrow( self, qfalse )` und löscht das Bit (wp_saber.cpp:14181-14185 OJ; MD :48681-48698 ForceThrow_JKA im Kameramodus) - ein echter Stoß.
- **Was die Vorschau bis dahin tat:** die Szene las beide Befehle als Schritt `Macht` ("PUSH_FAKE", "FP_PUSH"), `src/kampfszene.cpp` reichte nur FP_LIGHTNING durch (`machtImTeil`) - kein Stoß, kein Klang, keine Wirkung.

### 11.2 Ansatz: dieselbe Scheibe, um den Stoß erweitert

Wie 10.2 - nichts abgeschrieben, aus der Quelle geschnitten (Listen `src/kampf/kampf_<md|oj>_liste.txt`, Abschnitt am Ende "KAMPF a3"):

| Stück | OpenJK | Movie Duels |
|---|---|---|
| ForceThrow (fake und echt) | wp_saber.cpp:8945 (ForceThrow) | :26969 (ForceThrow_JKA; im Kameramodus, g_SerenityJediEngineMode 0) |
| WP_ResistForcePush, WP_ForceThrowable, WP_ForceKnockdown, G_Throw | :8409, :8658, :8495, :478 | :25995, :26380, :26113, :1678 |
| G_CheckLedgeDive, G_CheckForLedge | g_combat.cpp:3514, :5228 | g_combat.cpp:4979 ff. |
| Jedi_StopKnockdown (ein Jedi mit FP_LEVITATION springt aus dem Niederwurf) und ForceJump, WP_GetVelocityForForceJump | AI_Jedi.cpp:221, wp_saber.cpp ForceJump, :12345 | jedi_stop_knockdown AI_Jedi.cpp:819 und dieselben |
| ShouldPlayerResistForceThrow, G_TryingPullAttack, PM_KnockDownAnim, PM_InOnGroundAnim, PM_PickAnim, PM_SaberCanInterruptMove, NPC_SetPainEvent, Jedi_PlayBlockedPushSound, Jedi_WaitingAmbush, vectoyaw; Tabellen forcePushPullRadius, forcePushCone, forcePullCone, forceJumpStrength | | dazu PlayerisResistingForceThrow, jedi_is_kick_resistant, jedi_jedi_master_low, G_Stagger, G_PickStaggerAnim, G_PlayStaggerAnim, PM_StaggerAnim, WP_DeactivateSaber, Manual_Forceblocking, G_HandleMassiveBounce, SabBeh_AnimateMassive*SlowBounce, PM_DeathCinAnim |
| Abschnitt `stossFake`: der Fall SET_FORCE_PUSH_FAKE aus CQuake3GameInterface::Set | Q3_Interface.cpp:9502-9504 | :10210-10228 |

**Was die Umgebung beantwortet** (kampf_<r>.cpp, Abschnitt "KAMPF a3"):

| Frage | Antwort |
|---|---|
| wann SET_FORCE_PUSH_FAKE wirkt | `KampfTaktEingabe::machtSofort`: im Denkbild des Befehls, NACH dessen Pmove (ICARUS am Ende von NPC_Think, NPC.cpp:2529-2531 OJ) - `skriptStossFake` bindet den Fall aus Q3_Interface wörtlich ein |
| gi.trace von eyePoint (nach vorn über den Radius, zu den Zielen; MASK_FORCE_PUSH), G_CheckForLedge (Kasten der Figur, clipmask) | die Welt der Vorschau (`KampfTaktEingabe::weltSpur`, NavWelt::spur mit derselben Maske), die Figuren (Werfer und Ziele, CONTENTS_BODY bzw. CONTENTS_CORPSE) gegen ihre Kästen (`weltSpurMitFiguren`) |
| gi.inPVS( Mitte des Ziels, eyePoint ) | `weltSicht` (NavWelt::pvs) |
| ps.velocity von Werfer und Ziel | `geschw` aus dem Weg (LaufZustand::tempoVek) - im Stand 0, dann SETANIM_BOTH |
| was G_Throw/ForceJump am Ziel tun | `KampfZielFolge::geworfen/wurf/wurfZeit` (ps.velocity danach minus davor, pm_time) -> `Actor::machtWurf` -> in hurtTodeBerechnen zu den Rückstößen (`stoesseNeu`) -> `stossWege` wie der Rückstoß aus G_Damage (Rc608 Teil 6): das Ziel verlässt den Skriptweg, ein späterer Weg beginnt am neuen Ort |
| `player` (g_entities[0]) | der Spieler unter den Zielen, sonst stehend (ClientSpawn, BOTH_STAND1). Movie Duels liest in ForceThrow_JKA `PM_KnockDownAnim(player->client->ps.legsAnim)` statt `self` (wp_saber.cpp:26997-26998) - liegt der Spieler, stößt niemand; so in der Quelle |
| GEntity_PainFunc (NPC_Pain mit Schaden 0, MOD_MELEE in WP_ForceKnockdown) | gemeldet wie G_Damage (Teil c); den Schmerz ersetzt im selben Aufruf der Niederwurf |
| Geschütze, Gegenstände, Türen, Geschosse, Hazard Trooper, Boba Fett, Raketenrucksack (WP_KnockdownTurret, WP_DropWeapon, GEntity_UseFunc, AddSightEvent, G_ReflectMissile*, WP_ForceThrowHazardTrooper, Boba_StopKnockdown, JET_FlyStart) | unerwartet - die Ziele der Vorschau sind die Figuren der Szene; G_KnockOffVehicle kehrt ohne Fahrzeug sofort zurück |

**Fund nebenbei (a1+a2):** `kampfMachtZiele` läuft nach jeder Schwerkraft (bei Movern zweimal); die Quelle trug die Ziele des ersten Durchgangs schon, der zweite hängte sie noch einmal an - jedes Ziel stand doppelt in gi.EntitiesInBox (beim Stoß: obi2 zweimal geworfen; beim Blitz wäre jeder Treffer doppelt gerechnet worden). Jetzt wird die Liste je Denkbild neu gefüllt.

### 11.3 Was die Quelle tut (Unit-Test `kampf`, stossProbe, beide Regelwerke)

- SET_FORCE_PUSH_FAKE: ForceThrow im Denkbild des Befehls - BOTH_FORCEPUSH, im Stand mit den Beinen (SETANIM_BOTH, wp_saber.cpp:9050-9062 OJ), ps.powerups[PW_FORCE_PUSH] = level.time + torsoAnimTimer + 500 (:9071 OJ, :27291 MD), G_Sound push.wav (OpenJK :9075) bzw. push.mp3 (Movie Duels :27294).
- fake: jedes Ziel im Kegel widersteht (WP_ResistForcePush: BOTH_RESISTPUSH, :9288 OJ), keins wird geworfen; ein Ziel dahinter merkt nichts. Movie Duels nimmt CLASS_GUARD und Jedi-Meister (jedi_jedi_master_low) davon aus (:27548) - sie werden auch beim fake gestoßen.
- Jede Zeile ein Stoß, auch "false" (zwei Zeilen im Abstand von 2 s: zwei Stöße). md_tfu/cin1 setzt "true" und 100 ms später "false": der zweite fällt in forcePowerDebounce[FP_PUSH] des ersten (level.time + torsoAnimTimer + 500 für NPCs, :10022 OJ / :28474 MD; Rückkehr :8972) - ein Stoß.
- Ohne FP_PUSH der .npc kein Stoß (forcePushPullRadius[0] == 0).
- SET_FORCE_PUSH true: ein Stoß im Denkbild nach dem Befehl (WP_CheckForcedPowers löscht das Bit), das Ziel vorn (crewman, ohne Levitation) fällt (BOTH_KNOCKDOWN3) und wird geworfen: ps.velocity +(340, 0, 100), pm_time 200 (G_Throw).

### 11.4 Szene und Vorschau

- **Plan** (`src/kampfszene.cpp`): `machtImTeil` nimmt jetzt auch FP_PUSH (SET_FORCE_PUSH, _LEVEL) und PUSH_FAKE; `machtDenkbild` legt fest, wann ein Befehl wirkt: SET_FORCE_PUSH_FAKE im Denkbild des Befehls (`machtSofort`, nach dem Pmove), alle anderen im nächsten. Der Plan führt je Denkbild `stoss` und die Zeiten des Bilds (`stossBild`: ps.powerups[PW_FORCE_PUSH], für a3b).
- **Ziele** (`kampfMachtZiele`): auch für die Denkbilder eines Stoßes (`stossBis > 0`), mit `geschw`, `weltSpur`, `weltSicht` und Geschwindigkeit/„noKnockback“ der Ziele; die Liste der Ziele wird je Denkbild neu gefüllt (11.2, Fund). Die Welt kommt als `shared_ptr` herein - die gemerkten Quellen fragen sie später noch.
- **Wurf** (`gui/app_view3d.cpp`): `Actor::machtWurf` (G_Throw/ForceJump am Ziel) geht in `hurtTodeBerechnen` zu den Rückstößen und so in `stossWege` (planeStosslauf mit Schwerkraft, PMF_TIME_KNOCKBACK). Ein neuer Wurf löst noch einen Durchgang aus (`machtStossSchluessel`, wie die Tode aus trigger_hurt), damit der Weg schon im selben Aufbau gilt; ohne Machtstoß bleibt der Schlüssel leer. Wie beim Rückstoß aus G_Damage nimmt `stossWegeBauen` nur Figuren, die in dem Moment stehen.
- **Bild und Klang:** die Animationen am Werfer und an den Zielen über den Plan bzw. `machtFolge` (wie a1+a2), push.wav/push.mp3 als G_Sound über `machtKlaengeStarten`. Das Bild des Stoßes selbst (Brechung) ist a3b.

### 11.5 Rot/Grün im Selbsttest `kampf` (Punkte 17 bis 22)

Rot ist derselbe Bau mit `BHED_KAMPF_MACHT=0` (die Kräfte aus dem Skript sind aus - der Stand vor KAMPF a). Für Rot/Grün und die Bildfolge reicht `BHED_KAMPF_NUR_STOSS=1` (nur diese Punkte).

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 17: vad4 (md_tfu/cin1_jedi) stößt mit SET_FORCE_PUSH_FAKE - im Denkbild des Befehls BOTH_FORCEPUSH und das Bild des Stoßes | FEHLER (kein Stoß) | OK: Befehl im Denkbild 1550, ein Stoß, PW_FORCE_PUSH 1550-2730 ms; Oberkörper 1550 BOTH_FORCEPUSH, ab 2250 wieder der Vorschau |
| KAMPF 18: ForceThrow_JKA spielt push.mp3 als G_Sound am Ort des Werfers | FEHLER | OK: 1550 ms sound/weapons/force/push.mp3 |
| KAMPF 19: fake - wer im Kegel steht, widersteht, niemand wird geworfen | FEHLER (kein Stoß) | OK: niemand geworfen; in dieser Szene zeigt kein Ziel eine Folge (den Widerstand am Ziel prüft der Unit-Test) |
| KAMPF 21a: nichts Unerreichbares beim Stoß (md_tfu/cin1_jedi) | FEHLER (kein Plan) | OK |
| KAMPF 22: unter OpenJK ebenso - ForceThrow fake, BOTH_FORCEPUSH, push.wav | FEHLER | OK: ein Stoß ab 1550 ms, push.wav |
| KAMPF 20: dooku4 (md_gd/cin3_jedi) stößt mit SET_FORCE_PUSH true - im Denkbild nach dem Befehl (WP_CheckForcedPowers) | FEHLER | OK: Befehl wirkt im Denkbild 4700, ein Stoß; obi2 wird geworfen (ps.velocity -273, -644, 455; pm_time 200) und springt mit BOTH_FLIP_F aus dem Niederwurf (Jedi_StopKnockdown: FP_LEVITATION) |
| KAMPF 20b: wen der Stoß wirft, der verlässt den Skriptweg (G_Throw, ein Weg wie beim Rückstoß) | FEHLER (niemand geworfen) | OK: obi2 nach 1 s 74 Einheiten weiter, der Weg kommt aus `stossWege` (ein WalkTo-Schritt mit dem Plan des Wurfs) |
| KAMPF 21b: nichts Unerreichbares beim echten Stoß | FEHLER | OK |
| Summe (nur die Punkte des Stoßes) | 2 OK, 8 FEHLER | 10 OK, 0 FEHLER |

Die Prüfung 20b fragt seit dem zweiten Durchgang (`machtStossSchluessel`) auch, ob der Weg wirklich aus dem Wurf kommt; vorher hätte schon der Skriptweg allein die 8 Einheiten erreichen können. Unter Direct3D 11 war sie vor dem zweiten Durchgang rot ("Weg aus dem Wurf nein"), danach grün.

Bilder für den Nutzer: `Y:/werkzeuge/kampf/bilder_a3/` (siehe 11.7).

### 11.6 Offen nach a3

- **Das Bild des Stoßes ist a3b** (Plan an den Hauptchat): OpenJK zeichnet bei `cg_renderToTextureFX "1"` (Vorgabe) die Brechung CG_ForcePushRefraction (cg_players.cpp:4040, eine Halbkugel models/weaphits/testboom.md3 mit einem Ausschnitt des Bildschirms als Textur). **Movie Duels ruft sie mit seiner Vorgabe nicht:** `cg_outcastpusheffect "1"` (= cg_jkoeffects, JKO; cg_main.cpp:806) zeichnet stattdessen die Schlieren CG_ForcePushBlur an der linken Hand, ohne Waffe auch an der rechten (cg_players.cpp:18478-18560). Dazu bei beiden die Schlieren am gestoßenen oder widerstehenden Ziel (forcePushTime = level.time + 600, CG_ForcePushBodyBlur).
- Aufstehen nach einem Niederwurf (PM_GettingUpFromKnockDown im Pmove des Ziels) rechnet die Vorschau nicht - nach dem Timer der Niederwurf-Animation gehört die Figur wieder der Vorschau. In md_gd/cin3_jedi kommt es nicht vor: obi2 springt aus dem Niederwurf (BOTH_FLIP_F).
- `stossWegeBauen` nimmt wie beim Rückstoß aus G_Damage nur Figuren, die im Moment des Stoßes stehen; ein Ziel, das gerade einen Skriptweg läuft, wird nicht versetzt.
- Schmerz und Schaden am Ziel (GEntity_PainFunc, G_Damage) sind gemeldet, nicht angewandt: Teil c.
- Geschütze, Gegenstände, Türen und Geschosse als Ziele des Stoßes: unerwartet (die Ziele der Vorschau sind die Figuren der Szene).
- Griff (a4), Rage, Heilen und Ziehen (a5) folgen.

### 11.7 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Machtkräfte in Zwischensequenzen“ nennt jetzt auch den Stoß (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py`). Keine neuen Knöpfe, keine neuen Texte im Programm (`gen_i18n.py`, `gen_hilfe_orte.py` ohne Unterschied). Handbuchbilder ändern sich nicht.
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_a3/`, Fenster 2560 mit Oberfläche 1,0, Fotos 2538 breit, nichts verkleinert; vorher = derselbe Bau mit `BHED_KAMPF_MACHT=0`, je `_vorher.gif`, `_nachher.gif`, `_vorher_nachher.gif`, Einzelbilder in `einzel/`):
  - `stoss_*` - md_tfu/cin1_jedi durch die Kamera der Szene, ab 300 ms vor dem Stoß alle 50 ms (16 Bilder): vad4 stößt.
  - `stosswurf_*` - md_gd/cin3_jedi, ab 200 ms vor dem Stoß alle 100 ms (16 Bilder): dooku4 stößt, obi2 fliegt und springt aus dem Wurf.
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfTaktEingabe::machtSofort, geschw, weltSpur, weltSicht; KampfTaktAusgabe::stossBis; KampfZielFolge::geworfen/wurf/wurfZeit; KampfPlan::stoss/stossBild), `include/bhed/scene.h` (Actor::machtWurf, kampfMachtZiele mit der Welt), `src/kampfszene.cpp`, `src/kampf/*` (Listen, Scheiben, Umgebung), `tests/kampf.cpp`, `gui/app_view3d.cpp` und `gui/app_internal.h` (machtStossSchluessel, Würfe in hurtTodeBerechnen/stossWegeBauen), `gui/app_bewegung.cpp` (die Welt an kampfMachtZiele), `gui/selbsttest_kampf.inc` (Punkte 17-22), Handbuchtexte szene/es/cs.
- **Ohne Stoß im Skript** läuft kein neuer Code im Ablauf: `machtImTeil` sieht keinen Schritt, `kampfMachtZiele` überspringt Pläne ohne Blitz und ohne Stoß, `machtStossSchluessel` bleibt leer (kein zweiter Durchgang), `stossWegeBauen` bekommt keine Würfe.

### 11.8 Changelog (Teil a3)

- en: Mission preview: Force push in cutscenes now plays as in the game. SET_FORCE_PUSH_FAKE makes the figure push at once - every script line is a push, "false" too - with the engine's animation and sound; whoever stands in front of it within reach resists. SET_FORCE_PUSH is a real push on the next server frame: the target is thrown, leaves its script path the way the game moves it and carries on from where it lands (for example Dooku and Obi-Wan in md_gd/cin3). Works under Movie Duels and OpenJK; the visual effect of the push follows.
- de: Mission-Vorschau: Der Machtstoß in Zwischensequenzen läuft jetzt wie im Spiel. SET_FORCE_PUSH_FAKE lässt die Figur sofort stoßen - jede Zeile des Skripts ist ein Stoß, auch "false" - mit Animation und Klang der Engine; wer in Reichweite vor ihr steht, widersteht. SET_FORCE_PUSH ist ein echter Stoß im nächsten Serverbild: Das Ziel wird geworfen, verlässt seinen Skriptweg so, wie das Spiel es bewegt, und macht dort weiter, wo es landet (zum Beispiel Dooku und Obi-Wan in md_gd/cin3). Unter Movie Duels und OpenJK; das Bild des Stoßes folgt.
- zh: 任务预览:过场动画中的原力推现在与游戏中一样。SET_FORCE_PUSH_FAKE 让角色立即推出——脚本的每一行都是一次推,"false" 也一样——带有引擎的动画和声音;站在其前方范围内的角色会抵抗。SET_FORCE_PUSH 是下一服务器帧中的真正推击:目标被抛出,按游戏的方式离开脚本路径,并从落地处继续(例如 md_gd/cin3 中的杜库和欧比旺)。适用于 Movie Duels 和 OpenJK;推的视觉效果随后提供。
- ja: ミッションプレビュー:カットシーンのフォース・プッシュがゲームと同じように再生されるようになりました。SET_FORCE_PUSH_FAKE ではキャラクターがすぐに押し出します。スクリプトの各行が1回のプッシュで、"false" も同じです。エンジンのアニメーションと音が付き、範囲内で前に立つ者は抵抗します。SET_FORCE_PUSH は次のサーバーフレームでの本物のプッシュです。相手は投げ飛ばされ、ゲームと同じようにスクリプトの経路を外れ、着地した場所から続けます(例:md_gd/cin3 のドゥークーとオビ=ワン)。Movie Duels と OpenJK で動作します。プッシュの見た目の効果は次に続きます。
- es: Vista previa de misión: el empujón de la Fuerza en las escenas se reproduce ahora como en el juego. SET_FORCE_PUSH_FAKE hace que la figura empuje al instante - cada línea del script es un empujón, también "false" - con la animación y el sonido del motor; quien está delante a su alcance resiste. SET_FORCE_PUSH es un empujón real en el siguiente fotograma del servidor: el objetivo sale despedido, deja su ruta del script como lo mueve el juego y sigue desde donde aterriza (por ejemplo Dooku y Obi-Wan en md_gd/cin3). Funciona con Movie Duels y OpenJK; el efecto visual del empujón llegará después.
- cs: Náhled mise: silové odstrčení ve filmových scénách teď probíhá jako ve hře. SET_FORCE_PUSH_FAKE nechá postavu okamžitě odstrčit - každý řádek skriptu je jedno odstrčení, i "false" - s animací a zvukem enginu; kdo stojí před ní na dosah, odolá. SET_FORCE_PUSH je skutečné odstrčení v dalším snímku serveru: cíl je odhozen, opustí svou cestu ze skriptu tak, jak ho hra posune, a pokračuje tam, kde dopadne (například Dooku a Obi-Wan v md_gd/cin3). Funguje pod Movie Duels i OpenJK; obraz odstrčení přijde později.

### 11.9 Gegenproben, Lints, ctest (Stand karte1 = 75f225c67)

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | grün 117 OK, 0 FEHLER; rot (`BHED_KAMPF_MACHT=0`) 77 OK, 40 FEHLER |
| Selbsttest `kampf` nur der Stoß (`BHED_KAMPF_NUR_STOSS=1`) | grün 10 OK, 0 FEHLER; rot 2 OK, 8 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 33 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 32 OK, 0 FEHLER (ohne die Zeile zum Direct3D-12-Abgeber) |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die bekannte Zeitprüfung „academy1_intro - Filmdurchgang ohne längere Bilder“ (mit der Basis ebenso, 10.9) |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied |
| ctest -j8 im eigenen Bauordner | 295 von 295 (298 s) |

Die Gegenproben (kampf D3D12/D3D11, missionsbau, spulen, zeitleiste1) liefen auf a3 vor der Umsetzung auf 75f225c67 (Bau a3i, derselbe Code des Teils; karte1 brachte dazwischen nur den Karten-Editor); Unit-Test, Rot/Grün und ctest auf dem endgültigen Stand.

## 12. KAMPF a3b (21.11.2026): das Bild des Stoßes - Brechung (OpenJK), Schlieren (Movie Duels), Schlieren am Ziel

Zweig `p_kampf_a` (auf a3), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `a3b_*`). Plan an den Hauptchat vorab, bestätigt mit zwei Vorgaben: die Näherung von R_WorldCoordToScreenCoord und die Ausschnittgrößen 1:1, der Bildvergleich ohne Mehrfachabtastung.

### 12.1 Was das Spiel zeichnet

| | OpenJK | Movie Duels |
|---|---|---|
| Werfer, solange `ps.powerups[PW_FORCE_PUSH] > cg.time` | `cg_renderToTextureFX "1"` (Vorgabe, cg_main.cpp:358): **CG_ForcePushRefraction** (cg_players.cpp:4040-4157, Aufruf :7899) | `cg_outcastpusheffect "1"` (Vorgabe; cg_jkoeffects, cg_main.cpp:806) = JKO: **CG_ForcePushBlur** an der linken Hand, ohne Waffe, mit WP_MELEE oder ausgeschaltetem Schwert auch an der rechten (cg_players.cpp:18478-18560). Die Brechung ruft Movie Duels nur mit "0" |
| gestoßenes oder widerstehendes Ziel, solange `forcePushTime > cg.time` | **CG_ForcePushBodyBlur** (cg_players.cpp:7796, :4215-4290): CG_ForcePushBlur am Auge und an lower_lumbar, `*r_hand`, `*l_hand`, `*hips_l_knee`, `*hips_r_knee`, `*l_arm_elbow`, `*r_arm_elbow` (g_client.cpp:1183-1190) | dasselbe (cg_players.cpp:18258, :5185-5258) |
| forcePushTime | ForceThrow und WP_ResistForcePush: level.time + 600 (wp_saber.cpp:8469 OJ) | :26088 MD |

**Die Brechung** (OpenJK): die Halbkugel `models/weaphits/testboom.md3` (41 Ecken, 64 Dreiecke, Radius 35; cgs.media.halfShieldModel) mit dem Shader `effects/refraction` (eine Stufe: `$whiteimage`, `tcMod rotate 15`, `tcMod turb 0 0.03 0 2`, rgbGen/alphaGen entity). pushEffectFadeTime = erstes Clientbild + 500 ms; die ersten 200 ms folgt der Ort der linken Hand, danach steht er; Skala `tDif * 0.003` zwischen 0,2 und 1,0, Alpha `tDif * 0.488` zwischen 10 und 244. Achsen: von der Kamera zum Ursprung, vectoangles, ROLL + 180. RF_DISTORTION: der Renderer zeichnet die Entity zuletzt (RB_RenderDrawSurfList, tr_backend.cpp:700-725) und kopiert davor einen rad x rad großen Ausschnitt des bisherigen Bildes um den Bildpunkt ihres Ursprungs nach tr.screenImage (qglCopyTexImage2D, :891-925); rad 256/128/64/32 nach dem Abstand (unter 128/256/512); der Bildpunkt aus R_WorldCoordToScreenCoordFloat mit der Näherung `xcenter / z * (90 / fov_x)` (:572-608). Jede Stufe bindet tr.screenImage statt ihres Bildes und zeichnet beidseitig (tr_shade.cpp:1988-1995); RF_ALPHA_FADE mit Alpha unter 255 mischt GL_SRC_ALPHA GL_ONE_MINUS_SRC_ALPHA mit dem Alpha der Entity (tr_shade.cpp:1906-1913), sortiert zuletzt (tr_main.cpp:1279). Der Bildpuffer hat kein Alpha (SDL_GL_ALPHA_SIZE nicht gesetzt) - die Kopie trägt 1. tcMod rotate und turb rechnen mit backEnd.refdef.floatTime (tr_shade_calc.cpp:936-1035), nicht mit der Zeit der Entity.

**Die Schlieren** (CG_ForcePushBlur, cg_players.cpp:4159-4213 OJ, :4984-5048 MD): je Aufruf zwei LE_PUFF-Sprites mit `gfx/effects/forcePush` (blendFunc GL_ONE GL_ONE, rgbGen vertex; Movie Duels bringt ein eigenes force_push.jpg in MD_Assets.pk3), 120 ms, ±55 Einheiten je Sekunde entlang der linken Blickachse, das zweite um 180° gedreht; CG_AddPuff (cg_localents.cpp:331): Farbe (24, 32, 40) mal dem Rest der Zeit, Radius 8 bis 10.

### 12.2 Umsetzung

- **Kern:** `KampfZielFolge::schliereBis` = forcePushTime des Ziels nach dem Denkbild (beide Umgebungen, zieleMelden); `Actor::machtSchliere` (von ms bis ms), gefüllt wie machtSchock in kampfMachtZiele.
- **Vorschau** (`gui/app_macht.cpp`): `machtBrechungenBei` rechnet je Bild die Kugeln wie CG_ForcePushRefraction und den Ausschnitt wie der Renderer (Ecken der Halbkugel in der Welt, Texturkoordinaten mit tcMod rotate/turb über tr.sinTable, R_CullModel mit nonNormalizedAxes nur der Kasten); `machtSchlierenBei` die Sprites jedes Clientbilds der letzten 120 ms im 8-ms-Raster (com_maxfps 125) wie CG_AddPuff, als additive Vierecke in die Liste der Klingen. Beides ohne Gedächtnis aus dem Plan - Spulen bleibt richtig. Orte der Hände bzw. der Körperbolzen aus dem gezeichneten Skelett (`figurSchlierenPunkte`, je Figur und Clientbild gemerkt).
- **Zeichner** (`gui/gpumap_brechung.inc`, in gpumap_win32.cpp): `gpu::zeichneBrechung` nach den Klingen und vor dem Glühen (die Nachzeichnung am Ende von RB_RenderDrawSurfList): je Kugel CopySubresourceRegion des Ausschnitts aus dem Ziel - mit Mehrfachabtastung aus dem aufgelösten Bild, wie glCopyTexImage aus dem Bildpuffer - in eine Textur seiner Größe (tr.screenImage: die zuletzt beschriebene bleibt gebunden, auch wenn eine Kopie ausfällt), dann die 64 Dreiecke mit dem Eckenformat der Klingen und einem eigenen Pixelshader (Bild mal Farbe, Alpha der Entity). Zeile 0 der Kopie ist im Spiel die untere Zeile des Ausschnitts, in Direct3D die obere - die t-Koordinate wird gespiegelt. Abtaster GL_LINEAR, wiederholt, ohne Mipmaps und Anisotropie (R_CreateImage("*screen", ..., GL_REPEAT)). Unter Direct3D 11 direkt, unter Direct3D 12 über den Abgeber (dieselben Befehle).
- **Rot:** `BHED_KAMPF_STOSSBILD=0` (der Stand von a3); `g_kampfStossBildAus` schaltet es im Selbsttest für den Bildvergleich im selben Lauf ab.

### 12.3 Kosten

- Ohne Stoß im Bild: zwei leere Schleifen über die Figuren, keine Kopie, kein Aufruf.
- OpenJK, solange ein Stoß sein Bild hat (PW_FORCE_PUSH, etwa 1,2 s je Stoß): je Werfer eine Kopie von höchstens 256 x 256 Bildpunkten (mit Mehrfachabtastung vorher einmal das Auflösen des Ziels, das sonst erst am Ende des Bildes käme) und ein Zeichenaufruf mit 64 Dreiecken. Auf der CPU 192 Ecken mit tcMod, die Hände aus dem gemerkten Skelett.
- Schlieren: je Clientbild der letzten 120 ms (15) zwei Vierecke je Ort - am Werfer unter Movie Duels 30 bzw. 60 (beide Hände), am Ziel 240 (8 Orte) für 600 ms -, im ohnehin laufenden Aufruf der Klingen (Vierecke mit demselben Bild in einem Aufruf), kein Aufruf mehr. Die Orte am Körper je Figur und Clientbild gemerkt (sonst 15 Skelette je Bild).
- Eigens gemessen habe ich die Zeiten nicht (unter Last der anderen Agenten ohne Messsperre nicht aussagekräftig); der Aufwand ist nach den Zahlen oben klein gegen ein Bild der Vorschau.

### 12.4 Rot/Grün im Selbsttest `kampf` (Punkte 23 bis 25)

Rot ist derselbe Bau mit `BHED_KAMPF_STOSSBILD=0` (das Bild des Stoßes fehlt - der Stand von a3); die Punkte 17 bis 22 sind dort grün. Für Rot/Grün reicht `BHED_KAMPF_NUR_STOSS=1`.

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 23: Movie Duels zeichnet am Werfer die Schlieren (cg_outcastpusheffect 1), keine Brechung (md_tfu/cin1_jedi, vad4) | FEHLER (keine Schlieren) | OK: 100 ms vor dem Stoß 0, 200 ms danach 30 Vierecke mit Bild (15 Clientbilder, je zwei an der linken Hand - Vader hält das Schwert an), 200 ms nach dem Ende 0, keine Brechung |
| KAMPF 24: unter OpenJK die Brechung - testboom.md3, 500 ms | FEHLER (keine Kugel) | OK: vorher keine; nach 100 ms eine Kugel mit 192 Ecken, Alpha 195 (tDif 400 * 0,488); nach 700 ms Alpha 10 (Skala 0,2); nach dem Ende keine; keine Schlieren am Werfer |
| KAMPF 24b: die Brechung kopiert einen Ausschnitt und ändert das Bild an der Hand (ohne Mehrfachabtastung, mit und ohne Brechung im selben Lauf) | FEHLER (keine Kopie) | OK: eine Kopie, ein Aufruf; im Rechteck der Kugel 154917 von 273465 Bildpunkten anders, außerhalb 0 - unter Direct3D 12 und Direct3D 11 dieselben Zahlen |
| KAMPF 25: wen der Stoß trifft, der zeigt 600 ms die Schlieren am Körper (md_gd/cin3_jedi, obi2) | FEHLER (keine Schlieren) | OK: forcePushTime 4700-5300 ms, 200 ms danach 240 Vierecke (8 Orte), nach dem Ende 0 |
| Summe (nur die Punkte des Stoßes) | 10 OK, 4 FEHLER | 14 OK, 0 FEHLER (Direct3D 11: 13 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber) |

Ein erster Lauf (b1) verglich das ganze Bild und fand auch ohne Brechung 33076 andere Bildpunkte: das erste Bild nach dem Abschalten der Mehrfachabtastung legt die Ziele neu an. Mit einem Vorlaufbild ist außerhalb der Kugel kein Bildpunkt anders.

### 12.5 Offen

- **Gras-Welle (Movie Duels, grass_wave):** übernimmt der Auftrag GRAS (liest die Machtereignisse aus der Szene). Das Gras der Vorschau ist das Spielgras (tr_surfacesprites), aber dem Gras unter Movie Duels fehlte in der Vorschau RB_GrassBend ganz - `r_grassWind "1"` (Wiegen und Böen), `r_grassPush "1"` (Figuren drücken es weg), die Wellen von Stoß, Ziehen und Repulse (CG_GrassForceWave -> R_GrassAddWave/RB_GrassWaveBend) und das Schneiden mit dem Schwert (MD rd-vanilla tr_surfacesprites.cpp:345-860).
- CG_ClothForcePush (Movie Duels, meshcloth_push): die Vorschau hat keine Mesh-Umhänge - entfällt.
- Spiegel und Portale: die Schlieren und die Brechung fehlen in der Spiegel-/Portalsicht (im Spiel zeichnet auch ein Spiegel sie, mit gespiegelter linker Achse).
- Die Richtung, in die eine Schliere wegdriftet, nimmt die Kamera des jetzigen Bildes (im Spiel die des Bildes, in dem sie entstand) - bei der Kamera einer Szene in 120 ms kaum ein Unterschied.
- floatTime der tcMods ist im Spiel die Zeit seit dem Kartenstart, in der Vorschau die Zeit der Szene.

### 12.6 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Machtkräfte in Zwischensequenzen“ nennt jetzt das Bild des Stoßes (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py`). Keine neuen Knöpfe, keine neuen Texte im Programm. Handbuchbilder ändern sich nicht (keines zeigt einen Machtstoß).
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_a3b/`, Fotos 2538 breit, nichts verkleinert; vorher = derselbe Bau mit `BHED_KAMPF_STOSSBILD=0`): `stossbild_*` (OpenJK, md_tfu/cin1_jedi: die Brechung an Vaders Hand, ab 100 ms vor dem Stoß alle 40 ms), `stossschliere_*` (Movie Duels, dieselbe Stelle: die Schlieren), `stosswurf_*` (Movie Duels, md_gd/cin3_jedi: Schlieren an Dookus Händen und an obi2).
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfZielFolge::schliereBis), `include/bhed/scene.h` (Actor::machtSchliere), `src/kampf/kampf_oj.cpp`, `kampf_md.cpp` (zieleMelden), `src/kampfszene.cpp`, `tests/kampf.cpp`, `include/bhed/gpushader.h`, `src/gpushader.cpp` (brechungPixelShaderHlsl), `gui/gpumap.h`, `gui/gpumap_win32.cpp` (Einbindung, Freigabe, Ersatz ohne Direct3D), `gui/gpumap_brechung.inc` (neu), `gui/app_macht.cpp`, `gui/app_internal.h`, `gui/app_view3d.cpp` (figurSchlierenPunkte, effektShaderBild), `gui/app_view3d_bedienung.inc` (zwei Aufrufe nach den Klingen), `gui/selbsttest_kampf.inc`, Handbuchtexte szene/es/cs.
- **Ohne Stoß im Skript** läuft kein neuer Code: beide Funktionen gehen über die Figuren und finden kein `stossBild` und keine `machtSchliere`; `zeichneBrechung` kehrt bei leerer Liste sofort zurück.

### 12.7 Changelog (Teil a3b)

- en: Mission preview: the Force push in cutscenes now also looks as in the game. Under OpenJK a shimmer grows at the pushing hand and distorts the picture behind it, exactly like the engine's refraction effect; under Movie Duels, whose default is the push effect from Jedi Outcast, faint blue streaks come from the hands. Whoever is pushed or resists shows the streaks on the body for a moment. Works with Direct3D 12 and Direct3D 11.
- de: Mission-Vorschau: Der Machtstoß in Zwischensequenzen sieht jetzt auch aus wie im Spiel. Unter OpenJK wächst an der stoßenden Hand ein Flimmern, das das Bild dahinter verzerrt, genau wie die Brechung der Engine; unter Movie Duels, das als Vorgabe das Stoßbild aus Jedi Outcast nimmt, kommen schwache blaue Schlieren aus den Händen. Wer gestoßen wird oder widersteht, zeigt die Schlieren kurz am Körper. Unter Direct3D 12 und Direct3D 11.
- zh: 任务预览:过场动画中的原力推现在外观也与游戏相同。在 OpenJK 下,推出的手边会出现一团扩散的闪烁,扭曲其后的画面,与引擎的折射效果完全一致;在 Movie Duels 下(默认使用 Jedi Outcast 的推击效果),双手发出淡蓝色的拖影。被推或抵抗的角色身上也会短暂出现拖影。适用于 Direct3D 12 和 Direct3D 11。
- ja: ミッションプレビュー:カットシーンのフォース・プッシュの見た目もゲームと同じになりました。OpenJK では押し出す手元にゆらめきが広がり、エンジンの屈折効果とまったく同じように後ろの画面をゆがめます。標準で Jedi Outcast のプッシュ効果を使う Movie Duels では、両手からかすかな青い筋が出ます。押された者や抵抗した者の体にも一瞬その筋が現れます。Direct3D 12 と Direct3D 11 で動作します。
- es: Vista previa de misión: el empujón de la Fuerza en las escenas ahora también se ve como en el juego. Con OpenJK crece en la mano que empuja un destello que distorsiona la imagen de detrás, igual que el efecto de refracción del motor; con Movie Duels, que por defecto usa el efecto de empujón de Jedi Outcast, salen tenues estelas azules de las manos. Quien recibe el empujón o resiste muestra las estelas en el cuerpo un momento. Funciona con Direct3D 12 y Direct3D 11.
- cs: Náhled mise: silové odstrčení ve filmových scénách teď i vypadá jako ve hře. Pod OpenJK roste u odstrkující ruky třpyt, který zkresluje obraz za ní, přesně jako efekt lomu v enginu; pod Movie Duels, který ve výchozím stavu používá efekt odstrčení z Jedi Outcast, vycházejí z rukou slabé modré šmouhy. Kdo je odstrčen nebo odolá, má šmouhy na chvíli na těle. Funguje s Direct3D 12 i Direct3D 11.

### 12.8 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | grün 121 OK, 0 FEHLER (vier neue Prüfungen zu forcePushTime) |
| Selbsttest `kampf` nur der Stoß (`BHED_KAMPF_NUR_STOSS=1`) | grün 14 OK, 0 FEHLER (Direct3D 11: 13 OK, 0 FEHLER); rot (`BHED_KAMPF_STOSSBILD=0`) 10 OK, 4 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 37 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 36 OK, 0 FEHLER |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die bekannte Zeitprüfung „academy1_intro - Filmdurchgang ohne längere Bilder“ |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied |
| ctest -j8 im eigenen Bauordner | 295 von 295 (311 s) |

Die Gegenproben (kampf alle Punkte, missionsbau, spulen, zeitleiste1) liefen auf Bau b2 (a3b auf 8e9fe802b, derselbe Code des Teils); Unit-Test, Rot/Grün und ctest auf dem endgültigen Stand (karte1 bd3a82a83).

## 13. KAMPF a4 (22.11.2026): der Griff - SET_FORCE_GRIP

Zweig `p_kampf_a` (auf a3b), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `a4_*`). Entscheidung des Hauptchats: wie im Spiel - ForceGrip und der Fall FP_GRIP aus WP_ForcePowerRun aus der Quelle, Anheben bzw. Tragen und Würgen; das Ziel verlässt den Skriptweg, wenn das Spiel es bewegt, danach läuft der Weg vom neuen Ort weiter (wie `stossWege`); unter Movie Duels mit der Vorgabe JKO der Effekt force/grip_neck am Hals; Klänge, Animationen am Werfer und am Ziel; beide Regelwerke.

### 13.1 Die Stellen und was die Vorschau bis dahin tat

| Regelwerk | Skript:Zeile | Figur | Befehl |
|---|---|---|---|
| MD | md_roc/cin2_jedi:61, :63; cin2_sith:61, :63 | dok3 (md_dok_roc: FP_GRIP 3, CLASS_TAVION) | SET_FORCE_GRIP true, 2750 ms später false |
| JKA | kor1/spawn_gripper:3, gripper_died:9, kill_gripped:5 | gripper | keine Zwischensequenz |

Das Ziel in md_roc/cin2: obi5 (md_obi2_roc: keine Kraft der .npc, also forcePowersKnown 0; Schwert an, SET_SOLID true) läuft bis 930 ms zu obi_nav9 und steht 76 Einheiten vor dok3; das Skript setzt ihm um 1500 ms selbst BOTH_CHOKE1 mit HOLDTIME -1 (Zeile 27-28) und um 4850 ms BS_JUMP nach obi_nav10.

**Herkunft im Spiel:** `Q3_SetForcePower` setzt das Bit in ps.forcePowersForced; `WP_CheckForcedPowers` hält damit BUTTON_FORCEGRIP (wp_saber.cpp:14197-14201 OJ, :48731-48735 MD), `WP_ForcePowersUpdate` ruft in jedem Denkbild mit der Taste `ForceGrip` (wp_saber.cpp:14303 OJ, :48937 MD). Ist schon gegriffen, verlängert ForceGrip nur forcePowerDuration auf level.time + 100 (:10537-10541 OJ); nach "false" läuft sie ab, und WP_ForcePowersUpdate stoppt die Kraft (:14341-14350 OJ). Solange FP_GRIP aktiv ist, läuft der Fall FP_GRIP aus WP_ForcePowerRun (OJ :13490-13845, MD wp_force_power_run :47171-47677).

**Was die Vorschau bis dahin tat:** die Szene las den Befehl als Schritt `Macht` "FP_GRIP", `machtImTeil` (src/kampfszene.cpp) reichte ihn nicht durch, die Umgebung beantwortete ForceGrip mit `unerwartet` - kein Griff, kein Klang; obi5 spielte nur die Skriptanimation BOTH_CHOKE1 und blieb mit brennendem Schwert auf seinem Weg.

### 13.2 Ansatz: dieselbe Scheibe, um den Griff erweitert

| Stück | OpenJK | Movie Duels |
|---|---|---|
| ForceGrip | wp_saber.cpp:10516 | :35951 |
| Abschnitt `griffLauf` = Fall FP_GRIP aus WP_ForcePowerRun | :13490-13846 | wp_force_power_run :47171-47677 |
| WP_ForcePowerStop (Fall FP_GRIP: Loslassen, Geschwindigkeit auf 500 gekappt, holdTime) | schon geschnitten (:13026-13125) | schon geschnitten (:46312-46420) |
| NPC_UpdateAngles, Save/Set/RestoreNPCGlobals (das Ziel dreht sich zum Werfer) | NPC_utils.cpp:210, NPC.cpp:905-930 | ebenso |
| dazu | Jedi_CultistDestroyer, NPC_IsTrooper, WP_DeactivateSaber, Tabelle forceGripDamage | jedi_play_deflect_sound, jedi_cultist_destroyer, jedi_jedi_master_high, WP_ForceArcUser/CanHold/Grab/Hold/Damage (der Bogen der Stufe 3 - nur für den Spieler, WP_ForceArcUser), WP_GraspChokeAnim, NPC_IsTrooper, Tabelle forceGripDamage |

**Was die Umgebung beantwortet** (kampf_<r>.cpp, "KAMPF a4"):

| Frage | Antwort |
|---|---|
| gi.trace von handLPoint (ForceGrip: 512 nach vorn, MASK_SHOT; der Griff: zum headPoint, MASK_FORCE_PUSH) | die Welt der Vorschau und die Kästen der Figuren (`weltSpurMitFiguren`). Die vorab beantworteten Spuren von handLPoint gelten jetzt nur noch für den Blitz (`KraftLauf`: welche Kraft gerade in WP_ForcePowerRun läuft) |
| renderInfo.headPoint des Ziels | `KampfZiel::kopf` - das Auge (headBolt *head_eyes) und 8 Einheiten entlang NEGATIVE_Z des Bolzens (cg_players.cpp:7495-7510 OJ), aus dem Skelett, wie die Vorschau es in diesem Moment zeichnet: am Ort und mit den Animationen, die der Griff dem Ziel gab (`SzenenHilfe::kopfPunkt`) |
| cervicalBolt (force/grip_neck) | der Knochen "cervical" des Skeletts (`KampfZiel::hals`), der Effekt als `KampfMachtEffekt` mit Bolzen "cervical" |
| EF_FORCE_GRIPPED, pm_time, Animationen und Timer des Ziels zwischen den Denkbildern | `KampfZiel::gegriffen`, `pmZeit`, `torso`/`beine` mit Timer - aus dem Zustand, den der Griff im Denkbild davor hinterliess |
| was der Griff am Ziel tat | `KampfZielFolge::griff`: ps.velocity (gesetzt, nicht addiert), pm_time, EF_FORCE_GRIPPED, Animationen und Timer danach, die Drehung aus NPC_UpdateAngles (`gier`), `schwertAus` (SaberDeactivate/WP_DeactivateSaber) |
| G_AddEvent(EV_WATER_CLEAR) beim Loslassen | als Klang "*gasp.wav" auf CHAN_AUTO gemeldet (cgame: CG_CustomSound, cg_event.cpp) |
| AddSightEvent, G_AngerAlert | still: Sichtereignis bzw. Weckruf für die KI anderer NPCs - in BS_CINEMATIC reagiert keine Figur der Vorschau (Feindwahl ist Stufe 4) |
| WP_ForceForceThrow (ein gegriffener Jedi stößt sich frei: nur mit forcePowersKnown und FP_PUSH), ChangeWeapon (Boba Fett, Mandalorianer, Jango), G_Knockdown (nur "Boss" Kyle), WP_DropWeapon (Ziel mit Blaster) | unerwartet - in md_roc/cin2 nicht erreicht (obi5 kennt keine Kraft); das Freistoßen braucht das Ziel als eigene Figur |

### 13.3 Der Weg des Gegriffenen

Der Griff setzt in jedem Denkbild ps.velocity = gripOrg - headPoint (Stufe 3 trägt: gripOrg = handLPoint + dist * Blick 10 Grad nach oben, dist auf 128..256 gekappt; bei einem NPC mit (|v|/3)^2 skaliert, unter 2 null; wp_saber.cpp:13650-13670 OJ, :47343-47379 MD), pm_time 2000 mit PMF_TIME_KNOCKBACK und EF_FORCE_GRIPPED. Das Ziel bewegt sich in seinem eigenen Pmove - ohne Schwerkraft, solange EF_FORCE_GRIPPED (PM_SlideMove, bg_slidemove.cpp:101-106 OJ). Weil der nächste Wert vom Ort des Kopfes abhängt, rechnet `kampfMachtZiele` den Plan des Werfers Denkbild für Denkbild und das Ziel mit: `GriffZiel` (Zustand, Animationen, Timer) und `stossSchritt` (ein Pmove der Vorschau, derselbe wie in `planeStosslauf`). Der Weg geht als `LaufStoss` mit `setzen`/`gegriffen` über `Actor::machtWurf` an `stossWege` - die App baut denselben Weg mit `planeStosslauf` nach (stossAnwenden + stossSchritt), das Ziel fällt nach dem Loslassen und geht vom neuen Ort weiter. `stossWegeBauen` nimmt die Denkbilder eines Griffs zusammen (nur das erste muss die Figur stehend treffen).

**Fund beim Prüfen (OpenJK):** Der Anfang eines Stoßwegs kam aus dem Szenenstand des vorigen Durchgangs - samt dem Stoßweg, den dieser Durchgang schon hatte. Begann der Griff in einem Durchgang früher als im nächsten (unter OpenJK in einem frühen Aufbau um 1650 ms, danach um 2050 ms), hing der neue Weg an einem Griff, den es nicht mehr gab: obi5 sprang beim Griff 37 Einheiten nach hinten. Jetzt nehmen `stossWegeBauen` und `GriffZiel` den Anfang von der Figur ohne ihre alten Stoßwege (`actorOhneStossWege`, src/scene.cpp); beim Rückstoß aus G_Damage und beim Wurf des Stoßes (a3) ist der Anfang derselbe wie vorher (der alte Weg begann zur selben Zeit am selben Ort) - KAMPF 20b und alle Gegenproben unverändert.

### 13.4 Was die Quelle tut (Unit-Test `kampf`, griffProbe, beide Regelwerke)

- SET_FORCE_GRIP true: WP_CheckForcedPowers hält BUTTON_FORCEGRIP, im Denkbild des Befehls ruft WP_ForcePowersUpdate ForceGrip: die Spur von handLPoint 512 Einheiten nach vorn (MASK_SHOT) trifft das Ziel; BOTH_FORCEGRIP_HOLD am Werfer, FP_GRIP aktiv mit forceGripEntityNum = Ziel.
- Stufe 3 (oder ein Ziel mit Schwert): das Ziel lässt die Waffe fallen bzw. schaltet das Schwert aus - SaberDeactivate und saberoffquick.wav auf CHAN_WEAPON des Ziels (wp_saber.cpp:10784-10813 OJ, :36366-36400 MD); dazu G_AddVoiceEvent EV_PUSHED (gemeldet, keine Stimme).
- Klänge: Movie Duels G_SoundOnEnt( self, CHAN_BODY, grip.wav ) (wp_saber.cpp:36463) und s.loopSound griploop.wav, solange die Kraft läuft (:47637-47640); OpenJK s.loopSound grip.mp3 (:10856).
- Am Ziel BOTH_CHOKE3 mit SETANIM_BOTH (Stufe > 1, mit Schwert die einhändige Fassung; Movie Duels im Kameramodus ebenso, :47588 ff.).
- Stufe 3 trägt: Kopf (80, 0, 56), Hand (10, 0, 30) - dist auf 128 gekappt, gripOrg (136.1, 0, 52.2), ps.velocity (350, 0, -24) nach der Skalierung (|v|/3)^2, pm_time 2000.
- Movie Duels: force/grip_neck am Knochen "cervical", in jedem Denkbild des Griffs, iLoopTime 3000 (cg_outcastpusheffect "1").
- G_Damage am Ziel (MOD_CRUSH) wird gemeldet (Teil c).
- "false" in Denkbild 30: der Griff endet zwei Denkbilder später (forcePowerDuration = level.time + 100 vom letzten Halten); WP_ForcePowerStop lässt los: Geschwindigkeit höchstens 500, Oberkörper höchstens holdTime (Stufe 3 mit Schwert: 600), Beine frei, "*gasp.wav" (EV_WATER_CLEAR).
- Ohne FP_GRIP der .npc kein Griff (WP_ForcePowerUsable); ein Ziel hinter dem Werfer trifft die Spur nicht - die Taste bleibt gehalten (griff 1), nichts wird gegriffen.
- Grün: 140 OK, 0 FEHLER (19 neue Prüfungen, beide Regelwerke). Ein Rot gibt es für diesen Test nicht: vor a4 beantwortete die Umgebung ForceGrip mit `unerwartet`, und die Szene reichte FP_GRIP nicht durch - das Rot zeigt der Selbsttest (13.5).

### 13.5 Rot/Grün im Selbsttest `kampf` (Punkte 26 bis 31)

Rot ist derselbe Bau mit `BHED_KAMPF_GRIFF=0` (SET_FORCE_GRIP aus - der Stand von a3b). Für Rot/Grün und die Bildfolge reicht `BHED_KAMPF_NUR_GRIFF=1` (nur diese Punkte).

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 26: dok3 greift obi5 mit SET_FORCE_GRIP (md_roc/cin2_jedi) - ForceGrip, BOTH_FORCEGRIP_HOLD, bis die Kraft endet | FEHLER (kein Griff) | OK: Befehl wirkt im Denkbild 1650, FP_GRIP aktiv 1650-4500 ("false" wirkt um 4450, das letzte Halten hielt bis 4500), danach BOTH_FORCEGRIP_RELEASE |
| KAMPF 27: obi5 wird gewürgt - EF_FORCE_GRIPPED, BOTH_CHOKE3 am ganzen Körper, das Schwert geht aus | FEHLER | OK: gehalten 1650-4550, BOTH_CHOKE3 Oberkörper 1650-5100 und Beine 1650-4550 (Loslassen um 4550: Beine frei, Oberkörper läuft seinen Timer aus), Schwert ab 1650 aus mit saberoffquick.wav, grip.wav auf dok3, "*gasp.wav" beim Loslassen |
| KAMPF 28: obi5 verlässt den Skriptweg, solange der Griff ihn trägt, und fällt danach | FEHLER | OK: beim Griff (-20 -149 -3623), 1 s später (-21 -206 -3604) - 57 Einheiten zurück auf 128 vor die Hand und 19 Einheiten hoch -, beim Loslassen (-22 -211 -3603), 500 ms danach wieder am Boden (-22 -213 -3623); der Weg kommt aus `stossWege` (59 Denkbilder) |
| KAMPF 29: Movie Duels - force/grip_neck am Hals und rote Schlieren an Hand und Kopf | FEHLER | OK: 58 Aufrufe von grip_neck; 1 s nach dem Griff 21 Effekte im Bild, 1,5 s nach dem Loslassen noch 23 (die Schleife des FxScheduler, 3000 ms), danach keine; rote Schlieren an der Hand 30 und am Kopf 30 Vierecke, nach dem Loslassen keine |
| KAMPF 30: nichts Unerreichbares beim Griff | FEHLER (kein Plan) | OK |
| KAMPF 31: unter OpenJK ebenso - ForceGrip, BOTH_CHOKE3, Schleife grip.mp3, kein grip_neck | FEHLER | OK: die Taste ist ab 1650 gehalten, FP_GRIP aktiv ab 2050 bis 4500 (ForceGrip setzt um 1650 BOTH_FORCEGRIP_HOLD und weaponTime 1000, greift aber erst im neunten Denkbild; obi5 steht um 1650 und um 2050 am selben Ort (-26 -148), dok3 ebenso - verschieden ist nur die Hand aus dem zuletzt gezeichneten Bild: um 1650 noch im Tritt BOTH_A7_KICK_B der OpenJK-Animationen, um 2050 in der Haltung des Schwerts. Unter Movie Duels trifft die Spur schon um 1650), Schleife grip.mp3, kein grip_neck, obi5 BOTH_CHOKE3 |
| Summe (nur die Punkte des Griffs) | 2 OK, 6 FEHLER | 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber) |

Bilder für den Nutzer: `Y:/werkzeuge/kampf/bilder_a4/` (siehe 13.7).

### 13.6 Offen nach a4

- Schaden am Ziel (G_Damage, MOD_CRUSH, alle 250-1000 ms; forceGripDamage 6 bzw. 9) ist gemeldet, nicht angewandt: Teil c. Damit bleibt auch gripdeath.mp3 (Movie Duels bei Gesundheit 20-50) aus.
- Nach dem Loslassen zeigt die Vorschau wieder die Skriptanimation des Ziels (in md_roc/cin2 BOTH_CHOKE1 mit HOLDTIME -1 aus Zeile 27-28) - im Spiel hat der Griff sie mit NPC_SetAnim (OVERRIDE) ersetzt, die Beine stehen bis 4850 ms (das Skript setzt dann wieder BOTH_CHOKE1).
- Die Drehung des Ziels zum Werfer (NPC_UpdateAngles mit desiredYaw = Blick des Werfers + 180) ist gemeldet (`KampfZielFolge::gier`) und fließt in den Griff zurück; am Weg der Figur (nurOrt) ändert sie den Blick noch nicht. In md_roc/cin2 schaut obi5 schon zu dok3.
- Die Neigung des Gegriffenen in der Luft (CG_PlayerAngles: PITCH aus der Geschwindigkeit, cg_players.cpp:3250 MD) zeichnet die Vorschau nicht.
- Das letzte ucmd des Ziels (NPC_Think mit last_ucmd während nextBStateThink) rechnet der Weg nicht - wie beim Wurf steht es.
- Die Reihenfolge der Entities im Denkbild: die Vorschau lässt das Ziel vor dem Werfer denken (der neue Wert wirkt im nächsten Pmove), wie `planeStosslauf` für den Wurf.

### 13.7 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Machtkräfte in Zwischensequenzen“ nennt jetzt den Griff (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py`; der Satz „... den Griff aus dem Skript zeigt die Vorschau noch nicht“ ist ersetzt). Keine neuen Knöpfe, keine neuen Texte im Programm (`gen_i18n.py`, `gen_hilfe_orte.py` ohne Unterschied). Handbuchbilder ändern sich nicht (keines zeigt md_roc/cin2 mit dem Griff).
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_a4/`, Fotos 2538 breit, nichts verkleinert; vorher = derselbe Bau mit `BHED_KAMPF_GRIFF=0`; freie Kamera seitlich der Linie dok3 - obi5, 190 Einheiten von der Mitte, ohne die Symbole der Entities - die Kamera der Szene zeigt in dieser Zeit meist ani5): `griff_*` (Movie Duels, ab 300 ms vor dem Griff alle 200 ms, 18 Bilder: dok3 packt obi5, hebt und trägt ihn, das Schwert geht aus, das rote Glühen am Hals, die roten Schlieren; das Loslassen und der Fall), `griffoj_*` (OpenJK, dieselben Zeiten).
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfZiel: npcTyp, kopf, hals, gegriffen, pmZeit, flKeinRueckstoss, ausweichen, gierTempo; KampfZielFolge: griff ...; KampfTaktAusgabe::griff/griffZiel; KampfPlan::griff), `include/bhed/scene.h` (Actor::machtGegriffen, machtSchwertAusMs; SzenenHilfe::kopfPunkt; actorOhneStossWege), `src/scene.cpp` (das Schwert aus in Actor::at; actorOhneStossWege), `include/bhed/navlauf.h` und `src/navlauf.cpp` (LaufStoss::setzen/gegriffen, LaufZustand::gegriffen, stossAnwenden, stossSchritt; planeStosslauf rechnet damit - ohne Griff bitgleich), `src/kampfszene.cpp`, `src/kampf/*` (Listen, Scheiben, Umgebung), `tests/kampf.cpp`, `gui/app_view3d.cpp` (figurKopfPunktBei/figurKopfPunkt/figurKnochenPunkt, kopfPunkt-Haken, stossWegeBauen), `gui/app_internal.h`, `gui/app_macht.cpp`, `gui/selbsttest_kampf.inc` (Punkte 26-31), Handbuchtexte szene/es/cs.
- **Ohne Griff im Skript** läuft kein neuer Code im Ablauf: `machtImTeil` sieht keinen Schritt FP_GRIP, `griffNoetig` ist leer, `griffe` bleibt leer (kein Denkbild wird anders gerechnet als vorher - die Schleife über die Eingaben ist dieselbe), `machtGegriffen` leer, `machtSchwertAusMs` -1; app_macht.cpp findet keinen griff und keinen Effekt mit Schleife. Geändert für alle Machtkräfte: ein Ziel trägt jetzt NPC_type, headPoint und cervicalBolt; meldet eine Kraft, dass ein Schwert ausging (SaberDeactivate, WP_DeactivateSaber), geht es in der Vorschau aus (in Movie Duels tut das auch WP_ForceKnockdown beim Taumeln, in md_gd/cin3 nicht: obi2 springt aus dem Niederwurf, sein Schwert bleibt an - KAMPF 20b protokolliert es).

### 13.8 Changelog (Teil a4)

- en: Mission preview: Force grip in cutscenes now plays as in the game. When the script sets SET_FORCE_GRIP on a figure (Movie Duels, Dooku and Obi-Wan in md_roc/cin2), it seizes whoever stands in front of its hand with the engine's animation and sound: the victim chokes, its lightsaber goes out, and the grip carries it the way the game moves it; after the release the victim drops and goes on from there. Under Movie Duels a red glow sits at the neck, and red streaks show at the gripping hand and the victim's head. Works under Movie Duels and OpenJK.
- de: Mission-Vorschau: Der Machtgriff in Zwischensequenzen läuft jetzt wie im Spiel. Setzt das Skript SET_FORCE_GRIP für eine Figur (Movie Duels, Dooku und Obi-Wan in md_roc/cin2), packt sie, wer vor ihrer Hand steht, mit Animation und Klang der Engine: Das Opfer würgt, sein Lichtschwert geht aus, und der Griff trägt es so, wie das Spiel es bewegt; nach dem Loslassen fällt es und macht von dort aus weiter. Unter Movie Duels glüht es rot am Hals, und rote Schlieren zeigen sich an der greifenden Hand und am Kopf des Opfers. Unter Movie Duels und OpenJK.
- zh: 任务预览:过场动画中的原力扼喉现在与游戏中一样。脚本对角色设置 SET_FORCE_GRIP 时(Movie Duels,md_roc/cin2 中的杜库和欧比旺),它会以引擎的动画和声音抓住站在其手前方的人:受害者窒息挣扎,光剑熄灭,扼喉按游戏的方式拖动受害者;松开后受害者落下并从那里继续。在 Movie Duels 下颈部会发出红光,施法的手和受害者头部会出现红色拖影。适用于 Movie Duels 和 OpenJK。
- ja: ミッションプレビュー:カットシーンのフォース・グリップがゲームと同じように再生されるようになりました。スクリプトがキャラクターに SET_FORCE_GRIP を設定すると(Movie Duels、md_roc/cin2 のドゥークーとオビ=ワン)、エンジンのアニメーションと音で手の前に立つ者をつかみます。相手は首を絞められ、ライトセーバーが消え、グリップはゲームと同じように相手を運びます。放すと相手は落ち、そこから続けます。Movie Duels では首元が赤く光り、つかむ手と相手の頭に赤い筋が出ます。Movie Duels と OpenJK で動作します。
- es: Vista previa de misión: el agarre de la Fuerza en las escenas se reproduce ahora como en el juego. Cuando el script pone SET_FORCE_GRIP a una figura (Movie Duels, Dooku y Obi-Wan en md_roc/cin2), esta atrapa a quien está delante de su mano con la animación y el sonido del motor: la víctima se ahoga, su sable de luz se apaga y el agarre la arrastra como la mueve el juego; al soltarla cae y sigue desde allí. Con Movie Duels brilla un resplandor rojo en el cuello, y aparecen estelas rojas en la mano que agarra y en la cabeza de la víctima. Funciona con Movie Duels y OpenJK.
- cs: Náhled mise: silové škrcení ve filmových scénách teď probíhá jako ve hře. Když skript nastaví postavě SET_FORCE_GRIP (Movie Duels, Dooku a Obi-Wan v md_roc/cin2), uchopí toho, kdo stojí před její rukou, s animací a zvukem enginu: oběť se dusí, její světelný meč zhasne a škrcení ji nese tak, jak ji posouvá hra; po puštění spadne a pokračuje odtamtud. Pod Movie Duels svítí na krku červená záře a u škrtící ruky a hlavy oběti se objevují červené šmouhy. Funguje pod Movie Duels i OpenJK.

### 13.9 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | grün 140 OK, 0 FEHLER (19 neue Prüfungen zum Griff) |
| Selbsttest `kampf` nur der Griff (`BHED_KAMPF_NUR_GRIFF=1`) | grün 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER); rot (`BHED_KAMPF_GRIFF=0`) 2 OK, 6 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 43 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 42 OK, 0 FEHLER |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die bekannte Zeitprüfung „academy1_intro - Filmdurchgang ohne längere Bilder“ |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 (328 s) |

Alle Läufe auf dem Stand karte1 = fc874baf7 (GRAS 1-3, PRUEF5/6) mit a4 (Bau e3); auf 617b8570a gaben die Baue e1 (vor der Behebung des Anfangs der Stoßwege: unter OpenJK der Sprung von obi5) und e2 dieselben Zahlen. zeitleiste1 auf e2 neben den Gegenproben einmal mit „md_am_sith - Filmdurchgang“ unter Last (84,65 gegen 43,61 ms je Bild), allein wiederholt nur academy1_intro.

## 14. KAMPF a5 (22.11.2026): Machtwut, Ziehen und Heilen aus dem Skript - und B27

Zweig `p_kampf_a` (auf a4), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `a5_*`). Auftrag des Hauptchats: SET_FORCE_RAGE (md_wote/cin3) und die JKA-Befehle SET_FORCE_HEAL/SET_FORCE_PULL wie im Spiel aus der Quelle, dazu B27 aus PRUEF7 (die Merker in gui/app_macht.cpp hingen an rohen Zeigern).

### 14.1 Die Stellen in den Skripten (aus `a_macht.tsv`)

| Regelwerk | Skript:Zeile | Figur | Befehl | Kamera |
|---|---|---|---|---|
| MD | md_wote/cin3:27, :28 | lukepilot3 (md_luke_sith) | SET_FORCE_RAGE_LEVEL 3, SET_FORCE_RAGE true (Signal luke_rage, ~17,2 s), 50 ms später das Skript selbst SET_ANIM_BOTH BOTH_FORCE_RAGE mit HOLDTIME -1 | ja |
| JKA | vjun1/kyle_heal:4, :6 | kyle | SET_FORCE_HEAL true, 6 s später false | nein (target_scriptrunner hinter trigger_once, wenn Kyle eine Zone betritt) |
| JKA | vjun1/runcover:14, :16 | kyle | SET_FORCE_HEAL true, 3 s später false | nein |
| JKA | yavin1/rosh_puzzle:44 | npc_roshFollow (NPC_Rosh_Penin, yavin1b) | SET_FORCE_PULL true (danach öffnet das Skript die Tür mit use open_door) | ja (Kamera aus dem aufrufenden Skript) |

**Herkunft im Spiel:** `Q3_SetForcePower` setzt das Bit in ps.forcePowersForced; im nächsten ClientThink ruft `WP_CheckForcedPowers` (wp_saber.cpp:14160 ff. OJ, :48660 ff. MD) für FP_RAGE einmal `ForceRage`, für FP_HEAL einmal `ForceHeal`, für FP_PULL einmal `ForceThrow( self, qtrue )` (Movie Duels im Kameramodus `ForceThrow_JKA`) und löscht das Bit jeweils ("do only once").

**Was die Vorschau bis dahin tat:** die Szene las die Befehle als Schritt `Macht` ("FP_RAGE", "FP_HEAL", "FP_PULL"), `machtImTeil` (src/kampfszene.cpp) reichte sie nicht durch; ForceRage, ForceHeal, WP_Start/StopForceHealEffects und jedi_rage_stop beantwortete die Umgebung mit `unerwartet`. In md_wote/cin3 sah man nur die Skriptanimation BOTH_FORCE_RAGE - kein Klang, keine Schleife, kein Glühen, keine rote Hülle.

### 14.2 Ansatz: dieselbe Scheibe, um Rage und Heilen erweitert

| Stück | OpenJK | Movie Duels |
|---|---|---|
| ForceRage | wp_saber.cpp:12225-12308 | :42448-42552 (mit der NPC-Grenze blockPoints/forcePower >= 75 und CG_PlayEffectBolted misc/breath am headBolt, :42542) |
| Abschnitt `rageLauf` = Fall FP_RAGE aus WP_ForcePowerRun (alle 500 ms bei Stufe 3 2 Gesundheit, PW_INVINCIBLE unter 2, timescale nur für den Spieler) | :13876-13931 | wp_force_power_run :47719-47790 |
| WP_ForcePowerStart / Stop, Fall FP_RAGE (rage.mp3 auf CHAN_ITEM, s.loopSound rageloop.wav, force/rage2 an chestBolt mit iLoopTime = Dauer; beim Stopp forceRageRecoveryTime, Schleife aus, Jedi_RageStop, G_StopEffect) | schon geschnitten (:12708, :13175) | schon geschnitten (:45844, :46540) |
| WP_DebounceForceDeactivateTime, Jedi_RageStop / jedi_rage_stop, Jedi_Aggression / jedi_aggression (dazu npc_is_sith_lord) | :10027, AI_Jedi.cpp:740, :638 | :34373, AI_Jedi.cpp:1558, :1391, :297 |
| ForceHeal, WP_StartForceHealEffects (force/heal2 an chestBolt, 3000 ms), WP_StopForceHealEffects, FP_MaxForceHeal, FP_ForceHealInterval | :10196, :10080, :10125, :10170, :10191 | :35139, :35093, :35105, :35116, :35134 |
| Abschnitt `heilLauf` = Fall FP_HEAL aus WP_ForcePowerRun | :13353-13426 | :47030-47092 |
| Abschnitt `zugLauf` = Fall FP_PULL aus WP_ForcePowerRun (leer: `break`; WP_ForcePowerStart setzt FP_PULL aktiv) | :13486-13487 | ebenso |
| Ziehen | ForceThrow (pull), schon geschnitten (a3) | ForceThrow_JKA (pull), schon geschnitten (a3) |

**Was die Umgebung beantwortet** (kampf_<r>.cpp, "KAMPF a5"):

| Frage | Antwort |
|---|---|
| chestBolt, headBolt | die Bolzen eines Standard-Skeletts (G_SetG2PlayerModelInfo, g_client.cpp:1171-1180 OJ, :1681-1691 MD): "thoracic" bzw. "*head_eyes" - als Marken, an denen G_PlayEffect/G_StopEffect/CG_PlayEffectBolted sie mit Namen melden; die Vorschau sucht den Ort im gezeichneten Skelett (figurKnochenPunkt) |
| G_PlayEffect an einem Bolzen (OpenJK) | gemeldet wie unter Movie Duels seit a4 (Tafel der Effektnamen wie CS_EFFECTS) |
| G_StopEffect (EV_STOP_EFFECT) | gemeldet als Effekt mit `stopp`: die Vorschau beendet die Schleife dieses Effekts an diesem Bolzen (CFxScheduler::StopEffect: nur die Schleife, gespielte Teilchen laufen aus) |
| CG_PlayEffectBolted (Movie Duels ForceRage) | gemeldet als Effekt am Bolzen ohne Schleife (`client`) |
| health, stats[STAT_MAX_HEALTH] | aus `Actor::gesundheitStart` (NPC_Begin: Karte, .npc, Schwierigkeit) - nur für Figuren mit Kräften; die Kämpfer der Stufe 1 und 2 rechnen wie bisher mit 100. Die Vorschau zieht keinen Schaden ab (Teil c): ForceHeal findet volle Gesundheit und kehrt zurück - wie im Spiel bei einer unverletzten Figur |
| NPCInfo->stats.aggression, stats.sex | Vorgaben von NPC_ParseParms (3 bzw. SEX_MALE); aggression liest nur die KI (Stufe 4) |
| g_sex (OpenJK, nur für den Spieler) | "f" (g_main.cpp:630) |
| gi.G2API_ClearSkinGore (WP_ForcePowerStop, FP_HEAL: geheilt über ein Drittel) | still - Wunden am Modell zeichnet die Vorschau nicht (Teil c), ohne Wunden ändert der Aufruf nichts |

### 14.3 B27: die Merker der Vorschau an weak_ptr

Befund PRUEF7 (Schwere N): `szenenStand()` in gui/app_macht.cpp hashte die rohen Zeiger `a.kampf` / `a.machtFolge` aller Figuren; danach entschieden die Speicher der Hände, Köpfe und Schlieren, ob sie veraltet sind. Ein neuer Plan, der an der Adresse eines freigegebenen liegt (make_shared nimmt oft denselben Block), ergab denselben Hash - die Vorschau zeichnete dann an den Orten des alten Plans. Ebenso merkte `machtHuellenTexturen` die Hüllen der Figur nach dem Zeiger des Netzes.

Behebung: ein `SzenenMerker` je Speicher hält die Pläne je Figur als `weak_ptr` (`szeneNeu`). Solange er einen hält, kann kein neuer Plan im Speicher des alten liegen; ein abgelaufener zählt immer als neu. `machtHuellenTexturen(besitzer, netz, shader)` merkt sich zu jedem Eintrag den Besitzer des Netzes (die `ActorAssets` der Figur) als `weak_ptr` und baut neu, wenn er nicht mehr derselbe ist; abgelaufene Einträge werden dabei aufgeräumt. Dazu kam ein dritter Speicher für Bolzen beim Namen (`bolzenBei`: "thoracic", "*head_eyes"), der mit den anderen verworfen wird.

Rot im selben Bau: `BHED_KAMPF_B27_VORHER=1` vergleicht wieder die rohen Zeiger. KAMPF 36 legt den Plan von lukepilot3 in einen festen Puffer (Plan A), merkt einen Ort an der Brust 3 s vor der Rage (dort spielt kein Effekt), gibt A frei und legt Plan B in denselben Puffer: grün ist der gemerkte Ort danach verworfen, rot bleibt er ("nach Plan B noch gemerkt ja").

### 14.4 Was die Quelle tut (Unit-Test `kampf`, wutProbe, heilProbe, zugProbe, beide Regelwerke)

- SET_FORCE_RAGE true (Stufe 3, Schwert, Gesundheit 100): WP_CheckForcedPowers ruft im Denkbild des Befehls einmal ForceRage - FP_RAGE aktiv, rage.mp3 auf CHAN_ITEM, s.loopSound rageloop.wav, force/rage2 an "thoracic" mit iLoopTime 5000 (FORCE_RAGE_DURATION 10000 * forceSpeedValue[2] 0,5); Movie Duels dazu misc/breath.efx am "*head_eyes" (CG_PlayEffectBolted). Stufe 3 setzt keine Animation.
- Nach 5000 ms stoppt WP_ForcePowersUpdate die Kraft: WP_ForcePowerStop meldet G_StopEffect force/rage2, die Schleife ist aus (letztes Denkbild mit FP_RAGE 100-102 Denkbilder nach dem Befehl).
- Stufe 1: BOTH_FORCE_RAGE mit SETANIM_BOTH (die Beine stehen); mit 9 Gesundheit und ohne FP_RAGE der .npc keine Rage.
- SET_FORCE_HEAL bei voller Gesundheit: nichts (ForceHeal kehrt zurück). Bei 60 von 100 (Stufe 2): FP_HEAL aktiv, heal.mp3, force/heal2 an der Brust (3000 ms); ein NPC heilt alle 200 ms 1 Punkt (FORCE_HEAL_INTERVAL, wp_saber.cpp:13400 OJ), höchstens 25 (MAX_FORCE_HEAL_HARD für NPCs) - danach WP_ForcePowerStop mit G_StopEffect force/heal2. Stufe 1: BOTH_FORCEHEAL_START.
- SET_FORCE_PULL true: ForceThrow mit pull im Denkbild des Befehls (Movie Duels ForceThrow_JKA) - BOTH_FORCEPULL, pull.wav (beide Regelwerke, auch Movie Duels nimmt .wav), das Ziel vorn wird zum Werfer gezogen (ps.velocity x negativ).
- Nichts Unerreichbares in allen drei (beim Heilen meldete G2API_ClearSkinGore - jetzt still, s. 14.2).
- Grün: 169 OK, 0 FEHLER (29 neue Prüfungen, beide Regelwerke). Ein Rot gibt es für den Unit-Test nicht: vor a5 beantwortete die Umgebung ForceRage/ForceHeal mit `unerwartet` - das Rot zeigt der Selbsttest.

### 14.5 Rot/Grün im Selbsttest `kampf` (Punkte 32 bis 37)

Rot ist derselbe Bau mit `BHED_KAMPF_A5=0` (SET_FORCE_RAGE/HEAL/PULL aus - der Stand von a4), für B27 `BHED_KAMPF_B27_VORHER=1`. Nur diese Punkte: `BHED_KAMPF_NUR_A5=1`.

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 32: lukepilot3 (md_wote/cin3) gerät mit SET_FORCE_RAGE in die Rage - ForceRage, rage.mp3, Schleife rageloop.wav, 5000 ms | FEHLER (keine Rage) | OK: der Befehl wirkt im Denkbild 17500, FP_RAGE aktiv 17500-22500, rage.mp3 und Schleife |
| KAMPF 33: force/rage2 an der Brust, solange die Rage läuft (Movie Duels dazu misc/breath am Kopf) | FEHLER | OK: 500 ms davor 0, 1,5 s danach 5 Effekte (alle an der Brust), 3 s nach dem Ende 0; misc/breath 1 |
| KAMPF 34: die rote Hülle der Rage wird gezeichnet | FEHLER (0) | OK (2 im Bild 1 s in der Rage) |
| KAMPF 35: nichts Unerreichbares bei der Rage | OK | OK |
| KAMPF 36: B27 - ein neuer Plan an der Adresse des alten verwirft die gemerkten Orte | OK (B27 behoben) / FEHLER mit `BHED_KAMPF_B27_VORHER=1` ("nach Plan B noch gemerkt ja") | OK ("nach Plan B noch gemerkt nein"; Plan B an derselben Adresse) |
| KAMPF 37: unter OpenJK ebenso - rage.mp3, rageloop.wav, force/rage2, kein misc/breath | FEHLER | OK: FP_RAGE aktiv 17500-22500 |
| Summe (nur a5) | 4 OK, 4 FEHLER; B27-Rot 7 OK, 1 FEHLER | 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber) |

Ziehen in einer echten Szene (yavin1b, yavin1/rosh_puzzle unter OpenJK) war als KAMPF 38 geplant: allein geöffnet erreicht das Skript den Befehl nicht - npc_roshFollow findet keinen Weg zum Laufziel rosh_puzzle (2465 Einheiten, die Statuszeile meldet es), und `wait("go_rosh_puzzle")` endet nie; im Spiel hat yavin1/pre_rosh_puzzle ihn vorher hingebracht. Das Ziehen prüft deshalb nur der Unit-Test (beide Regelwerke).

Bilder für den Nutzer: `Y:/werkzeuge/kampf/bilder_a5/` (siehe 14.7).

### 14.6 Offen nach a5

- Schaden: die Rage zieht Gesundheit ab, das Heilen füllt sie auf - die Vorschau rechnet beides in der Scheibe, zeigt aber keinen Schaden (Teil c). Deshalb heilt SET_FORCE_HEAL in der Vorschau nie (die Figur ist unverletzt), so wie im Spiel bei voller Gesundheit.
- Ziehen in einer echten Szene: siehe 14.5 (rosh_puzzle allein geöffnet erreicht den Befehl nicht).
- Movie Duels: jedi_rage_stop ändert NPCInfo->stats.aggression (nur KI, Stufe 4); NPC_SetPainEvent/Stimmen bleiben gemeldet bzw. still wie in a1-a4.
- Aus a4 (13.6) weiter offen: die Drehung des Gegriffenen am Weg (NPC_UpdateAngles - in md_roc/cin2 schaut obi5 schon zu dok3, ohne sichtbare Wirkung) und die ~300 ms Skriptanimation nach dem Loslassen (dafür bräuchte das Ziel einen eigenen Pmove mit PM_Footsteps) - beides nicht klein, nicht gemacht.
- Die Neigung und die Animation des Spielers im Kameramodus (cg_view.cpp "matrix mode" bei FP_RAGE gilt nur für den Spieler selbst).

### 14.7 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Machtkräfte in Zwischensequenzen“ nennt jetzt Machtwut, Ziehen und Heilen (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py`). Keine neuen Knöpfe, keine neuen Texte im Programm (`gen_i18n.py` 7167 Texte, `gen_hilfe_orte.py` 472 Orte, beide ohne Unterschied). Handbuchbilder ändern sich nicht (keines zeigt md_wote/cin3).
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_a5/`, Fotos 2538 breit, nichts verkleinert; vorher = derselbe Bau mit `BHED_KAMPF_A5=0`; Kamera der Szene, ab 300 ms vor dem Befehl alle 100 ms, 16 Bilder): `wut_*` (Movie Duels: lukepilot3 mit rotem Glühen an der Brust, rot flackernder Hülle und dem Atem am Kopf), `wutoj_*` (OpenJK), je vorher/nachher/beide, Einzelbilder in `einzel/`.
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfFigurWerte::gesundheit/maxGesundheit, KampfMachtEffekt::stopp/client, KampfTaktAusgabe::wut/heilen, KampfPlan::wut), `src/kampf/kampf.cpp`, `src/kampfszene.cpp` (machtImTeil, BHED_KAMPF_A5, Gesundheit aus Actor::gesundheitStart), `src/kampf/*` (Listen, Scheiben, Umgebung), `tests/kampf.cpp`, `gui/app_macht.cpp` (B27, bolzenBei, G_StopEffect, rote Hülle), `gui/app_internal.h` (machtWutHuelle, machtHuellenTexturen mit Besitzer, Testhaken), `gui/app_view3d_bedienung.inc` (rote Hülle neben der Hülle des Schocks), `gui/app_view3d.cpp` (eine Deklaration), `gui/selbsttest.cpp` (eine Deklaration), `gui/selbsttest_kampf.inc` (Punkte 32-37), Handbuchtexte szene/es/cs.
- **Ohne Rage, Heilen oder Ziehen im Skript** läuft kein neuer Code im Ablauf: `machtImTeil` sieht keinen Schritt, `KampfPlan::wut` ist leer bzw. 0, `machtWutHuelle` kehrt sofort zurück, `machtServerEffekte` findet keinen Stopp. Geändert für alle Figuren mit Kräften: health und stats[STAT_MAX_HEALTH] kommen aus `Actor::gesundheitStart` statt fest 100 (der Blitz, der Stoß und der Griff lesen von der eigenen Gesundheit nur `health <= 0`); die Merker der Vorschau vergleichen weak_ptr statt Zeiger (dasselbe Ergebnis, solange kein Plan an einer alten Adresse liegt).

### 14.8 Changelog (Teil a5)

- en: Mission preview: Force rage, pull and heal in cutscenes now play as in the game. SET_FORCE_RAGE sends the figure into a rage for as long as the game lets it last (Luke in md_wote/cin3: five seconds) with the engine's sound and loop, the glow at the chest and the body flickering red; SET_FORCE_PULL pulls whoever stands in front of the figure towards it; SET_FORCE_HEAL heals only a hurt figure, as in the game. Works under Movie Duels and OpenJK. Fixed: after a scene was rebuilt, the preview could reuse the positions of hands and heads it had kept for the old scene.
- de: Mission-Vorschau: Machtwut, Ziehen und Heilen in Zwischensequenzen laufen jetzt wie im Spiel. SET_FORCE_RAGE versetzt die Figur so lange in Machtwut, wie das Spiel sie hält (Luke in md_wote/cin3: fünf Sekunden), mit Klang und Schleife der Engine, dem Glühen an der Brust und rot flackerndem Körper; SET_FORCE_PULL zieht, wer vor der Figur steht, zu ihr hin; SET_FORCE_HEAL heilt wie im Spiel nur eine verletzte Figur. Unter Movie Duels und OpenJK. Behoben: Nach einem Neuaufbau der Szene konnte die Vorschau Orte von Händen und Köpfen weiterverwenden, die sie sich für die alte Szene gemerkt hatte.
- zh: 任务预览:过场动画中的原力狂暴、原力拉和原力治疗现在与游戏中一样。SET_FORCE_RAGE 让角色进入狂暴,持续时间与游戏相同(md_wote/cin3 中的卢克:五秒),带有引擎的声音与循环、胸前的光芒和闪烁红光的身体;SET_FORCE_PULL 把站在角色前方的人拉向它;SET_FORCE_HEAL 与游戏中一样只治疗受伤的角色。适用于 Movie Duels 和 OpenJK。已修复:场景重建后,预览可能沿用为旧场景记住的手和头的位置。
- ja: ミッションプレビュー:カットシーンのフォース・レイジ、プル、ヒールがゲームと同じように再生されるようになりました。SET_FORCE_RAGE でキャラクターはゲームが続ける間(md_wote/cin3 のルーク:5 秒)レイジ状態になり、エンジンの音とループ、胸の光、赤く明滅する体が出ます。SET_FORCE_PULL は前に立つ相手を引き寄せ、SET_FORCE_HEAL はゲームと同じく傷ついたキャラクターだけを回復します。Movie Duels と OpenJK の両方で動作します。修正:シーンを組み直した後、古いシーン用に覚えていた手や頭の位置をプレビューが使い続けることがありました。
- es: Vista previa de misión: la ira, la atracción y la curación de la Fuerza en las escenas se reproducen ahora como en el juego. SET_FORCE_RAGE pone a la figura en ira de la Fuerza mientras el juego la mantiene (Luke en md_wote/cin3: cinco segundos), con el sonido y el bucle del motor, el brillo en el pecho y el cuerpo parpadeando en rojo; SET_FORCE_PULL atrae hacia la figura a quien tiene delante; SET_FORCE_HEAL cura, como en el juego, solo a una figura herida. Funciona con Movie Duels y OpenJK. Corregido: tras reconstruir una escena, la vista previa podía seguir usando las posiciones de manos y cabezas que había guardado para la escena anterior.
- cs: Náhled mise: zuřivost, přitažení a léčení Síly ve filmových scénách teď probíhají jako ve hře. SET_FORCE_RAGE uvede postavu do zuřivosti Síly na tak dlouho, jak ji hra drží (Luke v md_wote/cin3: pět sekund), se zvukem a smyčkou enginu, září na hrudi a červeně jiskřícím tělem; SET_FORCE_PULL přitáhne k postavě toho, kdo stojí před ní; SET_FORCE_HEAL léčí jako ve hře jen zraněnou postavu. Funguje pod Movie Duels i OpenJK. Opraveno: po novém sestavení scény mohl náhled dál používat polohy rukou a hlav, které si zapamatoval pro starou scénu.

### 14.9 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | grün 169 OK, 0 FEHLER (29 neue Prüfungen zu Rage, Heilen, Ziehen) |
| Selbsttest `kampf` nur a5 (`BHED_KAMPF_NUR_A5=1`) | grün 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER); rot (`BHED_KAMPF_A5=0`) 4 OK, 4 FEHLER; B27-rot (`BHED_KAMPF_B27_VORHER=1`) 7 OK, 1 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 49 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 48 OK, 0 FEHLER |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die bekannte Zeitprüfung „academy1_intro - Filmdurchgang ohne längere Bilder“ |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 (289 s) |

Alle Läufe auf dem Stand karte1 = 939ef65bb (mit a4) und a5 (Bau e1).

## 15. KAMPF b1 (22.11.2026): Schüsse in Zwischensequenzen - der Abschuss wie im Spiel

Zweig `p_kampf_a` (auf a5, umgesetzt auf 9ddf501f3), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `b1_*`, `b_*`, Spieldaten in `b_daten/` nur gelesen). Teil b des Auftrags (Schüsse, SET_ALT_FIRE), zugeschnitten in b1 Abschuss, b2 Geschoss und Einschlag, b3 Abwehr mit dem Schwert, b4 die übrigen Waffen. Dies ist b1.

### 15.1 Was die Vorschau bis dahin tat

`shotEffectsAt` (gui/app_view3d.cpp) zeichnete für jede Figur mit `ActorState::firing` einen Schuss in festem Takt (`ActorState::shotSpacingMs`: 1000 ms oder der Wert von `SET_SHOT_SPACING`, ohne den Zufall von ShootThink und ohne den Abstand der Waffe aus ChangeWeapon), mit derselben Geschwindigkeit für jede Waffe (BLASTER_VELOCITY 2300), ohne Streuung gerade auf das Blickziel, und spielte auf dem Oberkörper BOTH_ATTACK3. `SET_ALT_FIRE` las die Szene nicht. Den Klang des Schusses gab es nicht (er steht im Effekt des Mündungsblitzes, s. 15.3).

Die Stellen: 79 dekompilierte Movie-Duels-Skripte mit SET_FIRE_WEAPON; SET_ALT_FIRE in 38 Zeilen (`b_altfire.tsv`). Für die Prüfung gewählt: md_gb/cin1_jedi (bd1-bd3, WP_BATTLEDROID, spawnflags 48 = Kino, `SET_SHOT_SPACING` 9000/12000/15000 in den Zeilen 12, 19, 26) und md_dd/cin2b_sith (st_door1-5, WP_BLASTER, `SET_FIRE_WEAPON true` nach `waitsignal`, Zeilen 15-75; danach `BS_DEFAULT` - dort endet das Feuern im Plan, das Weitere ist KI = Stufe 4).

### 15.2 Ansatz: dieselbe Scheibe, um die Schusswaffen erweitert

| Stück | OpenJK | Movie Duels |
|---|---|---|
| PM_Weapon (Zweig der Schusswaffen; NPCs kehren vor `weaponTime += addTime` zurück, "NPCs have their own refire logic") | bg_pmove.cpp:13327-14054 | :31836-33330 (dritte Person BOTH_ATTACK4 "from shoulder", :32846-32880) |
| ChangeWeapon (burstSpacing je Waffe und g_spskill, NPCAI_BURST_WEAPON bei Alt-Feuer) | NPC_combat.cpp:683-1023 | :887-1573 |
| ShootThink / WeaponThink (`shotTime = level.time + burstSpacing + Q_irand(-150, 150)`) | schon geschnitten (Stufe 1) | schon geschnitten (Stufe 1) |
| Q3_SetAltFire (SCF_ALT_FIRE, ruft ChangeWeapon), Q3_SetShotSpacing (burstSpacing, NPCAI_BURST_WEAPON aus) | Q3_Interface.cpp:5066-5093, :3606-3624 | :5392-5418, :3839-3858 |
| FireWeapon, CalcMuzzlePoint, WP_TraceSetStart, CreateMissile | g_weapon.cpp:1187-1573, :449-546, :91-122, :126-157 | :1830-2516, :528-702 (+ CalcMuzzlePoint2 :511-525), -, :147-177 |
| WP_FireBlaster / WP_FireBlasterMissile | wp_blaster_rifle.cpp:115-159, :35-112 | :127-214, :41-118 |
| WP_FireBattleDroid(+Missile), WP_FireClone(+Missile) | - (OpenJK kennt die Waffen nicht) | wp_blaster_rifle.cpp:301-410, :221-298; wp_clone.cpp:116-192, :37-107 |
| Abschnitt `feuerFall` aus ClientEvents (EV_FIRE_WEAPON / EV_ALT_FIRE -> FireWeapon; reloadTime und Schmerz brechen ab) | (FireWeapon direkt) | g_active.cpp:2424-2479 |
| G_AIClipShot / G_AIStartReload (g_aiReload "1": Magazin, BOTH_RELOAD, reload.mp3) | - | g_weapon.cpp:1795-1827, :1724-1792 |

Die anderen Waffen stehen als `kopf` mit `unerwartet` in der Umgebung (Teil b4). `WeaponDef::werte` führt jetzt alle Zeilen eines weapons.dat-Blocks (WP_LoadWeaponParms liest daraus weaponData[]: ammotype, energypershot, firetime, muzzleeffect ...).

**Was die Umgebung beantwortet** (kampf_<r>.cpp, "KAMPF b1"):

| Frage | Antwort |
|---|---|
| renderInfo.muzzlePoint / muzzleDir (CalcMuzzlePoint) | wie cgame sie im letzten Clientbild schrieb: ORIGIN und NEGATIVE_Y des Bolzens "*flash" des Waffenmodells in der rechten Hand (cg_players.cpp:7700-7714 OJ); ohne Waffenmodell eyePoint und AngleVectors(eyeAngles) (:7716-7720). Die Vorschau rechnet sie im Skelett (`figurMuendungLage`, gui/app_view3d.cpp) und gibt sie über `SzenenHilfe::muendung` in den zweiten Durchgang |
| ps.viewangles[PITCH] | NPC_BSCinematic mit Blickziel: desiredPitch = vectoangles(Kopf des Ziels - eigener Kopf) (NPC_behavior.cpp:256-268 OJ), NPC_UpdateAngles höchstens (60 + yawSpeed*3) * 50/1000 Grad je Denkbild (NPC_utils.cpp:323-355), ANGLE2SHORT, Klemme für NPCs -75..95 Grad (bg_pangles.cpp:1402-1419, :1496-1512; Vorgaben NPC_stats.cpp:2021-2026) |
| ps.viewheight (ViewHeightFix) | standheight/crouchheight aus .npc "height" (Vorgabe 40 / 16) |
| gi.trace (WP_TraceSetStart, CalcMuzzlePoint) | die Spur gegen die Welt der Vorschau (Weltspur im zweiten Durchgang) |
| Klang und Effekt des Schusses | gemeldet über den Abschuss; cgame macht daraus Blitz, Klang und Geschoss (15.3) |
| Q_flrand (Streuung BLASTER_NPC_SPREAD ...) | aus kampfWurf (Saat, Denkbild, Nummer) - wiederholbar |

`kampfPlaeneRechnen` (src/kampfszene.cpp) rechnet einen Plan für jede Figur, die im Kinomodus (BS_CINEMATIC: NPC_BSCinematic ruft WeaponThink, NPC_behavior.cpp:237 OJ) mit einer Waffe der Blaster-Familie feuert (Movie Duels WP_BLASTER, WP_BATTLEDROID, WP_CLONECARBINE; OpenJK nur WP_BLASTER). `kampfSchussLage` rechnet ihn nach der Schwerkraft mit Mündung, Auge und Nickwinkel noch einmal (die Zeiten bleiben, Ort und Richtung der Geschosse stehen dann fest). `BHED_KAMPF_SCHUSS=0` schaltet das ab (Rot).

### 15.3 Was cgame daraus macht (gui/app_schuss.cpp, neu)

- **Mündungsblitz:** CG_FireWeapon setzt muzzleFlashTime und altFire (cg_weapons.cpp:2743 OJ, :5685 MD), CG_Player spielt im nächsten Bild mMuzzleEffect bzw. mAltMuzzleEffect der weapons.dat (cg_players.cpp:7740-7783 OJ, :18080-18141 MD). OpenJK: für einen NPC fest an muzzlePoint/muzzleDir dieses Bilds. Movie Duels: fest nur für die Pistolen und die Droideka, sonst über PlayEffect(effect, clientNum) als FX_RELATIVE - jedes Teilchen hängt in jedem Bild an der aktuellen Mündung (FxPrimitives.cpp:166-215).
- **Klang:** die Klangprimitive des Mündungsblitzes (blaster/muzzle_flash.efx: sound/weapons/blaster/fire.wav). OpenJK spielt sie am Ort (CHAN_AUTO), Movie Duels auf der Figur in CHAN_WEAPON (FxScheduler.cpp:1047-1058).
- **Geschoss:** CG_Missile wertet die Bahn in jedem Bild aus (BG_EvaluateTrajectory, TR_LINEAR: trBase + trDelta * (cg.time - trTime) / 1000) und spielt den Schuss-Effekt entlang trDelta (FX_BlasterProjectileThink). Einschlag und Spur der ersten 75 ms: Teil b2 - bis dahin die Weltspur wie vor b1 (wall_impact am ersten Treffer).
- **Oberkörper:** beim Schuss die Animation aus dem Plan (das Stück "Schuss": PM_Weapon mit SETANIM_FLAG_HOLD), nicht mehr BOTH_ATTACK3 der Näherung. `shotEffectsAt` bleibt nur Rückfall für Waffen ohne Plan (b4) und für `BHED_KAMPF_SCHUSS=0`.
- Die Mündungen merkt ein Speicher je Figur und Clientbild (das Skelett ist teuer, ein Teilchen fragt in jedem Bild); er hält die Pläne als weak_ptr wie die Merker aus B27.

### 15.4 Was die Quelle tut (Unit-Test `kampf`, schussProbe, beide Regelwerke)

- SET_FIRE_WEAPON true (Sturmtruppe, WP_BLASTER, g_spskill 2): der erste Schuss im ersten Denkbild (ShootThink: shotTime 0), EV_FIRE_WEAPON, ein Geschoss aus WP_FireBlasterMissile (blaster_proj, TR_LINEAR, ab level.time, lebt 10000 ms, 8 Abpraller). Movie Duels legt in der dritten Person BOTH_ATTACK4 "from shoulder" auf den Oberkörper (bg_pmove.cpp:32846-32880), OpenJK BOTH_ATTACK3. Schaden Movie Duels 35, OpenJK 16.
- Geschwindigkeit 1610 je Sekunde (BLASTER_VELOCITY 2300 mal BLASTER_NPC_HARD_VEL_CUT 0,7 ab g_spskill 2; darunter BLASTER_NPC_VEL_CUT 0,5 = 1150; wp_blaster_rifle.cpp:55-64 MD, :49-58 OJ).
- Takt: burstSpacing + Q_irand(-150, 150), auf das nächste Denkbild - Movie Duels 800 (13 Schüsse in 10 s: 900 700 800 750 950 ...), OpenJK 500 (19 Schüsse: 600 550 400 500 ...). Derselbe Plan bei derselben Saat, ein anderer bei einer anderen.
- SET_FIRE_WEAPON false: danach kein Schuss mehr. SET_ALT_FIRE true: Q3_SetAltFire ruft ChangeWeapon - Feuerstoß (burstCount 3: vier Schüsse in Folge, EV_ALT_FIRE, Geschosse mit alt_fire), dann der Abstand des Alt-Feuers (Movie Duels 1000, OpenJK 500). SET_SHOT_SPACING 2000: 2100 1950 1950 2050.
- Movie Duels (g_aiReload "1"): nach 30 Schüssen BOTH_RELOAD und reload.mp3, die Pause bis zum 31. Schuss 2150 ms.
- Nichts Unerreichbares; ohne `KampfFigurWerte::schiesst` kein Schuss.
- Grün: 188 OK, 0 FEHLER (19 neue Prüfungen). Ein Rot gibt es für den Unit-Test nicht (vor b1 gab es keinen Plan für Schützen) - das Rot zeigt der Selbsttest.

### 15.5 Rot/Grün im Selbsttest `kampf` (Punkte 40 bis 45)

Rot ist derselbe Bau mit `BHED_KAMPF_SCHUSS=0` (die Näherung vor b1). Nur diese Punkte: `BHED_KAMPF_NUR_B1=1`.

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 40: bd1-bd3 (md_gb/cin1_jedi, WP_BATTLEDROID) - der erste Schuss im Denkbild nach dem Befehl, bd1 wieder nach 9000 +-150 ms, ein Geschoss je Schuss | FEHLER (kein Plan) | OK: alle drei bei 3100, bd1 wieder bei 12200 (1610 je s); bd2/bd3 erst nach 12000/15000 ms - nach dem Ende der Szene |
| KAMPF 41: der Mündungsblitz e5/muzzle_flash an der Mündung (Movie Duels FX_RELATIVE) und sein Klang | FEHLER | OK: 1 Blitz, relativ, sound/weapons/e5/fire.mp3 |
| KAMPF 42: nichts Unerreichbares | OK | OK |
| KAMPF 43: st_door1-5 (md_dd/cin2b_sith, WP_BLASTER) im Takt von ChangeWeapon, BOTH_ATTACK4, Geschwindigkeit nach g_spskill | FEHLER (kein Plan) | OK: 16 Schüsse, Abstand 700-950 ms (Soll 800 +-150, g_spskill 2), alle 1610 je s |
| KAMPF 45: das Geschoss auf seiner Bahn (st_door1, blaster/shot), vor dem Einschlag | FEHLER | OK: 100 ms nach dem Abschuss 0,00 Einheiten neben trBase + trDelta * t (Flug bis zur Welt 1089 ms) |
| KAMPF 44: unter OpenJK ebenso, BOTH_ATTACK3 | FEHLER | OK: 13 Schüsse, 900-1150 ms (Soll 1000 +-150: die OpenJK-Vorgabe g_spskill 0, g_main.cpp:631), 1150 je s |
| Summe (nur b1) | 3 OK, 5 FEHLER | 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber) |

Befunde beim ersten grünen Lauf (k4), behoben bzw. am Test richtiggestellt:
- **Der Plan endete beim letzten Schritt einer Figur.** `kampfPlaeneRechnen` rechnete bis `szenenEnde`, der Dauer der Szene aus den Schritten der Figuren; in md_gb/cin1_jedi steht der letzte bei 3000 ms, die Zwischensequenz läuft bis 12,1 s (Kamera) bzw. 13,1 s. bd1 schoss deshalb nur einmal. Im Spiel feuert ein Schütze, solange die Karte läuft. Neu: `SzenenHilfe::ablaufEndeMs` (Ende der Zeitleiste bzw. Kamerafahrt, bei einem Kartenwechsel dort) - nur für Schützen; Schwertkämpfer und Kräfte rechnen wie bisher (15.6).
- **KAMPF 41 prüfte die Bahn mit dem Flugeffekt der E5.** Den gibt es in der Vorschau nicht: `weaponFxFor` sucht ihn neben dem Mündungsblitz (e5/npcshot, e5/shot), im Spiel nimmt cgame ihn aus missileFuncName (weapons.dat: blaster_func). Das ist Teil b2; die Bahn prüft jetzt KAMPF 45 an einer Waffe mit Flugeffekt (WP_BLASTER).
- KAMPF 43/44 prüfen jetzt die Werte der Quelle je Schwierigkeit (ChangeWeapon NPC_combat.cpp:1124-1133 MD, :922-930 OJ; vorher nur "mindestens 600 bzw. 350 ms").

### 15.6 Offen nach b1

- **b2:** Einschlag (G_RunMissile je Serverbild, G_MissileImpact), der Flugeffekt je missileFuncName (die Geschosse der E5 und des Klon-Karabiners fliegen bis dahin unsichtbar - wie vor b1), die kürzere Spur der ersten 75 ms (FX_BlasterProjectileThink).
- **b3:** Abwehr mit dem Schwert (G_ReflectMissile). **b4:** die übrigen Waffen (bis dahin die Näherung `shotEffectsAt`).
- Schützen mit `BS_DEFAULT` (md_dd/cin2b_sith nach `st1_active`; md_egg/cin4_jedi gri10 mit SET_ALT_FIRE ab Zeile 24, Zeile 25 BS_DEFAULT) feuern über die KI - Stufe 4. Deshalb gibt es keinen Selbsttest-Punkt für Alt-Feuer in einer echten Szene; der Unit-Test prüft es.
- Die .npc-Werte headPitchRange*/torsoPitchRange* liest die Szene nicht (Klemme mit den Vorgaben -75..95 Grad).
- SET_WEAPON während des Plans: ps.weapon steht ab Beginn fest.
- Fund (nicht b1): Schwertkämpfer und Figuren mit Kräften rechnen ihren Plan weiter nur bis zum letzten Schritt einer Figur (`szenenEnde`). Wo die Zwischensequenz danach weiterläuft, endet ihr Kampf früher als im Spiel. Für Schützen ist es mit `ablaufEndeMs` behoben; für die anderen ändert es die Pläne der Stufen 1-2 und a1-a5 - nur mit eigenem Auftrag.

### 15.7 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Kämpfe in Zwischensequenzen“ nennt jetzt die Schusswaffen (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py`). Dabei gefunden: inhalt_es.py und inhalt_cs.py führten den englischen Schlüssel der Notiz „Force powers in cutscenes“ seit a3 im Wortlaut von a1+a2 (die Übersetzungen waren nachgezogen, der Schlüssel nicht); beide Schlüssel (Kämpfe, Machtkräfte) folgen wieder inhalt_szene.py. Keine neuen Knöpfe, keine neuen Texte im Programm (`gen_i18n.py` 7170 Texte, `gen_hilfe_orte.py` 472 Orte, beide ohne Unterschied).
- **Handbuchbilder:** keines zeigt md_gb/cin1_jedi oder md_dd/cin2b_sith. Ändern kann sich nur ein Bild der Mission-Vorschau, das einen Schützen im Kinomodus mit Blaster, E5 oder Klon-Karabiner beim Feuern zeigt (Oberkörper aus PM_Weapon statt BOTH_ATTACK3, Takt und Geschoss anders); ein solches ist nicht bekannt.
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_b1/`, Fotos 2538 breit, nichts verkleinert; vorher = derselbe Bau mit `BHED_KAMPF_SCHUSS=0`; Kamera der Szene md_dd/cin2b_sith ab 50 ms vor dem ersten Schuss von st_door1 alle 50 ms, 16 Bilder): `schussst_vorher.gif`, `schussst_nachher.gif`, `schussst_vorher_nachher.gif`, Einzelbilder in `einzel/`. Nachher legen die Sturmtruppen beim Schuss das Gewehr an die Schulter (BOTH_ATTACK4) und feuern versetzt im eigenen Takt; vorher feuern alle aus der Hüfte (BOTH_ATTACK3 der Näherung) im selben festen Takt.
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfFigurWerte::schiesst/waffenDaten/standHoehe/hockHoehe, KampfTaktEingabe::waffeBefehle/muendung*, KampfTaktAusgabe::feuerEreignis/schuesse/schussPhase, KampfSchuss, KampfPlan::abschuesse), `include/bhed/scene.h` (SzenenHilfe::muendung, ::ablaufEndeMs, Actor::schussQuelle, Schritt AltFeuer, WeaponDef::werte, kampfSchiesst, kampfSchussLage), `src/scene.cpp`, `src/kampfszene.cpp`, `src/kampf/*` (Listen, Scheiben, Umgebung), `tests/kampf.cpp`, `gui/app_schuss.cpp` (neu), `CMakeLists.txt` (eine Zeile), `gui/app_internal.h` (WeaponFx, weaponFxFor, figurMuendungLage, schussPlanZeichnen, schussKlaengeStarten), `gui/app_view3d.cpp` (Mündungsrichtung, figurMuendungLage, Haken muendung, ablaufEndeMs, shotEffectsAt fragt zuerst den Plan), `gui/app_view3d_bedienung.inc` (eine Zeile: Klänge), `gui/app_bewegung.cpp` (eine Zeile: kampfSchussLage), `gui/selbsttest_kampf.inc` (Punkte 40-45), Handbuchtexte szene/es/cs.
- **Ohne Schützen im Kinomodus** läuft kein neuer Code im Ablauf: `kampfSchiesst` ist falsch, `KampfPlan::abschuesse` leer, `schussPlanZeichnen` gibt false zurück und `shotEffectsAt` zeichnet wie vorher; `kampfSchussLage` überspringt jede Figur ohne Abschüsse.

### 15.8 Changelog (Teil b1)

- en: Mission preview: shots in cutscenes now follow the game. A figure with a blaster, a battle droid rifle or a clone carbine that the script lets fire (cinematic mode) shoots in the game's rhythm - the weapon's delay between shots with its random part, `SET_SHOT_SPACING` and `SET_ALT_FIRE` (burst fire) included, and under Movie Duels the reload after 30 shots - with the engine's firing animation, the muzzle flash at the gun's muzzle and its sound, and the bolt leaves the muzzle with the game's speed and spread (before: a fixed rhythm, the same speed for every weapon, straight at the watch target). Works with Movie Duels and OpenJK.
- de: Mission-Vorschau: Schüsse in Zwischensequenzen folgen jetzt dem Spiel. Eine Figur mit Blaster, Kampfdroiden-Gewehr oder Klon-Karabiner, die das Skript feuern lässt (Kinomodus), schießt im Takt des Spiels – der Abstand der Waffe zwischen den Schüssen mit seinem Zufall, auch `SET_SHOT_SPACING` und `SET_ALT_FIRE` (Feuerstoß), unter Movie Duels das Nachladen nach 30 Schüssen – mit der Schussanimation der Engine, dem Mündungsfeuer an der Mündung der Waffe und seinem Klang, und das Geschoss verlässt die Mündung mit Geschwindigkeit und Streuung des Spiels (vorher: fester Takt, für jede Waffe dieselbe Geschwindigkeit, gerade auf das Blickziel). Für Movie Duels und OpenJK.
- zh: 任务预览:过场动画中的射击现在与游戏一致。脚本让其开火(电影模式)的持爆能枪、战斗机器人步枪或克隆卡宾枪的角色,会按游戏的节奏射击——武器两次射击之间的间隔及其随机部分,包括 `SET_SHOT_SPACING` 和 `SET_ALT_FIRE`(连发),在 Movie Duels 中每 30 发后换弹——带有引擎的射击动画、枪口处的火光及其声音,弹丸以游戏的速度和散布离开枪口(之前:固定节奏,所有武器同一速度,直线射向注视目标)。适用于 Movie Duels 和 OpenJK。
- ja: ミッションプレビュー:カットシーンの射撃がゲームと同じになりました。スクリプトが撃たせる(シネマティックモード)ブラスター、バトル・ドロイドのライフル、クローン・カービンを持つキャラクターは、ゲームのリズムで撃ちます(武器の射撃間隔とその乱数、`SET_SHOT_SPACING` と `SET_ALT_FIRE`(連射)を含み、Movie Duels では 30 発ごとにリロード)。エンジンの射撃アニメーション、銃口のマズルフラッシュとその音があり、弾はゲームの速度と散らばりで銃口から飛びます(以前:固定のリズム、どの武器も同じ速度、注視対象へまっすぐ)。Movie Duels と OpenJK に対応。
- es: Vista previa de misión: los disparos en las escenas siguen ahora al juego. Una figura con bláster, fusil de droide de combate o carabina de clon a la que el script hace disparar (modo cinemático) dispara al ritmo del juego (la pausa del arma entre disparos con su parte aleatoria, también `SET_SHOT_SPACING` y `SET_ALT_FIRE` (ráfaga), y en Movie Duels la recarga tras 30 disparos), con la animación de disparo del motor, el fogonazo en la boca del arma y su sonido, y el disparo sale de la boca con la velocidad y la dispersión del juego (antes: un ritmo fijo, la misma velocidad para todas las armas, directo al objetivo de la mirada). Para Movie Duels y OpenJK.
- cs: Náhled mise: výstřely ve filmových scénách teď odpovídají hře. Postava s blasterem, puškou bitevního droida nebo klonovou karabinou, kterou skript nechá střílet (filmový režim), střílí v rytmu hry (odstup zbraně mezi výstřely s jeho náhodnou částí, také `SET_SHOT_SPACING` a `SET_ALT_FIRE` (dávka), v Movie Duels přebíjení po 30 výstřelech), s animací střelby enginu, zábleskem u hlavně a jeho zvukem, a střela opouští hlaveň rychlostí a rozptylem hry (dříve: pevný rytmus, stejná rychlost pro všechny zbraně, přímo na cíl pohledu). Pro Movie Duels i OpenJK.

### 15.9 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | grün 188 OK, 0 FEHLER (19 neue Prüfungen zu den Schüssen) |
| Selbsttest `kampf` nur b1 (`BHED_KAMPF_NUR_B1=1`) | grün 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER); rot (`BHED_KAMPF_SCHUSS=0`) 3 OK, 5 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 55 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 54 OK, 0 FEHLER |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 102 OK, 0 FEHLER (die Zeitprüfung academy1_intro war diesmal grün) |
| Selbsttest `teil13c` | 8 OK, 0 FEHLER |
| Selbsttest `teil13c` mit `BHED_TEIL13C_NUR=efxvorrat` (zählt shotEffectsAt mit) | 7 OK, 0 FEHLER |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied (7170 Texte, 472 Orte) |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 (283 s) |

Alle Läufe auf karte1 = 9ddf501f3 mit b1 (Bau k5 ALL_BUILD, k6 behaved mit den Punkten 41/45).

## 16. KAMPF b1b (22.11.2026): der Kampf läuft bis zum Ende der Zwischensequenz

Auftrag des Hauptchats nach der Abgabe von b1 (Fund 15.6): Schwertkämpfer und Figuren mit Kräften rechneten ihren Plan nur bis zum letzten Schritt einer Figur (`szenenEnde` in `kampfPlaeneRechnen`). Läuft die Zwischensequenz danach weiter (Kamera, Wartezeiten), endete ihr Kampf früher als im Spiel - im Spiel kämpft eine Figur mit `SET_FIRE_WEAPON true`, solange die Karte läuft. In JK Studio bauen Nutzer eigene Zwischensequenzen; dort kann das vorkommen.

### 16.1 Behebung

- `kampfPlaeneRechnen` (src/kampfszene.cpp) rechnet jetzt für alle Kämpfer bis `max(szenenEnde, SzenenHilfe::ablaufEndeMs)` (Ende der Zeitleiste bzw. der Kamerafahrt, bei einem Kartenwechsel dort; seit b1 schon für Schützen).
- Rot: `BHED_KAMPF_ENDE_ALT=1` (bzw. `kampfEndeAltSetzen(true)`, bhed/kampf.h) - wie vorher bis zum letzten Schritt; Schützen bleiben wie in b1.

### 16.2 Beleg: bis zum alten Ende ändert sich nichts (Selbsttest KAMPF 46)

Je Szene werden die Pläne zweimal gebaut, mit altem und mit neuem Ende, und bis zum alten Ende verglichen (alle Stücke, Klänge, Feuer/Blitz/Stoß/Griff/Wut je Denkbild, Machtklänge, Schleifen, Zielfolgen, Effekte, Stoßbild, Abschüsse, Unerreichbares). Für Schwertkämpfer der Plan aus ihrer Quelle (KampfLauf ohne die Kopplung von Stufe 2, s. 16.4).

- Selbsttest (`BHED_KAMPF_NUR_B1B=1`, 19 Szenen: md_afif cutscene2/3/7, md_dd end_sith, md_tfu cin1, md_gd cin3, md_roc cin2, md_wote cin3, md_dotf cin1/3/5, md_luke cin1 jedi/sith, md_mof cin1 jedi/sith, md_gb cin1, md_ka intro, md_po cin2, md_acc cliff): 19 von 19 gleich, rot (`BHED_KAMPF_ENDE_ALT=1`) ebenso.
- Suche über alle 86 Movie-Duels-Szenen mit Schwertkämpfern oder Kräften (`BHED_KAMPF_B1B_LISTE=b1b_liste.txt`, aus `feuer_md.txt` und `a_macht.tsv`): 86 von 86 gleich. In 37 läuft die Zeitleiste länger als bis zum letzten Schritt einer Figur, aber in keiner geht dort ein Kampf oder eine Kraft weiter - ein Schritt beendet ihn vorher (`SET_FIRE_WEAPON false`, `remove`, Ende der Kraft). Für die Szenen von Movie Duels ändert b1b also nichts.
- Ein erster Lauf hatte md_dotf/cin3_sith (qui4, obi4) „ungleich“ - auch rot, also zwischen zwei gleichen Aufbauten: das ist die Kopplung (16.4), deshalb der Vergleich der Pläne aus der Quelle.

### 16.3 Rot/Grün an einer eigenen Szene (KAMPF 47)

In keiner Movie-Duels-Szene läuft ein Kampf über den letzten Schritt hinaus (16.2: dort beendet immer ein Schritt den Kampf - `SET_FIRE_WEAPON false`, `remove`, oder die Kraft ist vorher aus). KAMPF 47 baut deshalb eine eigene kleine Zwischensequenz auf md_afif_sith, wie ein Nutzer sie baut: obi2 und ani2 aus md_afif/cutscene2_sith gehen aufeinander zu und kämpfen (dieselben Befehle wie dort), die Kamera läuft nach der Ankunft von ani2 (dem letzten Schritt einer Figur) noch 6 s weiter.

| | Rot (`BHED_KAMPF_ENDE_ALT=1`) | Grün |
|---|---|---|
| letzter Schritt (Ankunft ani2) / Ende der Kamerafahrt | 12500 / 18600 | 12500 / 18600 |
| bis zum letzten Schritt gleich | ja | ja |
| Plan obi2 / ani2 bis | 13650 / 13400 | 18850 / 19400 |
| Angriffe ab 1 s nach dem letzten Schritt (obi2 / ani2) | 0 / 0 | 10 / 10 |
| letzter Angriff beginnt | 12650 | 18700 |
| KAMPF 47 | FEHLER | OK |

Wie am alten Ende laufen die Eingaben bis ein Denkbild nach dem Ende, und der Zug beginnt bis zu zwei Denkbilder später (rot 12650 nach 12500) - KAMPF 47 lässt deshalb drei Denkbilder nach dem Ende der Kamerafahrt zu.

### 16.4 Befund Kopplung (nicht behoben, für den Nachfolger)

Vergleicht man `Actor::kampf` zweier gleicher Aufbauten direkt, war md_dotf/cin3_sith (qui4/obi4 gegen mau4) ungleich - auch mit altem Ende in beiden. Ursache: gui/app_saber.cpp veröffentlicht die gekoppelten Pläne (Stufe 2: Abpraller nach Klingenkontakt) nach und nach (`kampfVeroeffentlichen` in `rechneBis`), je nachdem wie weit für die Zeichnung schon gerechnet ist; `Actor::kampf` hängt also davon ab, welche Zeit zuletzt gezeichnet wurde. Einschätzung: sichtbar wird das nicht, weil `rechneBis(T)` vor dem Zeichnen bei T alles bis T rechnet (vom Szenenanfang bzw. vom Schnappschuss, ohne Zufall von außen) - das Bild bei T hängt nur vom Plan bis T ab. Geprüft (Detailzeile im Selbsttest, keine Prüfung):

md_dotf/cin3_sith bei 12 s: einmal direkt nach 12 s gesprungen, einmal nach neuem Aufbau über 6 s nach 12 s - der veröffentlichte Plan bis 12 s ist für qui4, obi4 und mau4 gleich; die Prüfsumme bis 12 s (0a4b1bc15870cdd3) ist in allen Läufen dieselbe (grün, rot, mehrere Bauten). Beim Spulen, Springen und zwischen zwei Läufen sieht der Kampf also gleich aus.

Was bleibt: Wer `Actor::kampf` außerhalb der Zeichnung liest (Selbsttests, künftige Auswertungen), sieht einen Plan, der hinter der zuletzt gezeichneten Zeit noch ohne Kopplung ist. Für Vergleiche den Plan aus `Actor::kampfQuelle` rechnen (wie KAMPF 46) oder vorher bis zum Ende zeichnen lassen.

### 16.5 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | 188 OK, 0 FEHLER (unverändert) |
| Selbsttest `kampf` nur b1b (`BHED_KAMPF_NUR_B1B=1`) | grün 4 OK, 0 FEHLER; rot (`BHED_KAMPF_ENDE_ALT=1`) 3 OK, 1 FEHLER (KAMPF 47) |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 57 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 56 OK, 0 FEHLER (ohne die Zeile zum Direct3D-12-Abgeber) |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 102 OK, 0 FEHLER |
| Selbsttest `teil13c`, `teil13c` efxvorrat | 8 OK, 0 FEHLER; 7 OK, 0 FEHLER |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied (keine neuen Texte) |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 |

Alle Läufe auf karte1 = 1f135b54d mit b1b. missionsbau bis ctest liefen auf dem Bau vor der letzten Änderung (nur die Grenze von KAMPF 47 im Selbsttest: drei statt einem Denkbild nach dem Ende); die Läufe von `kampf` danach.

### 16.6 Changelog (Teil b1b)

- en: Mission preview: a fight in a cutscene now goes on for as long as the cutscene runs, as in the game - also when the camera keeps rolling after the last command to a figure (before, the fighters stopped at that last command). Matters for cutscenes you build yourself; the Movie Duels cutscenes end their fights with a command of their own and look the same as before.
- de: Mission-Vorschau: Ein Kampf in einer Zwischensequenz geht jetzt weiter, solange die Zwischensequenz läuft, wie im Spiel - auch wenn die Kamera nach dem letzten Befehl an eine Figur noch weiterläuft (vorher hörten die Kämpfer bei diesem letzten Befehl auf). Wichtig für eigene Zwischensequenzen; die Zwischensequenzen von Movie Duels beenden ihre Kämpfe mit einem eigenen Befehl und sehen aus wie vorher.
- zh: 任务预览:过场动画中的战斗现在会像游戏中一样一直持续到过场动画结束——即使在给角色的最后一条命令之后镜头仍在继续(之前战斗者会在最后一条命令处停下)。这对你自己制作的过场动画很重要;Movie Duels 的过场动画用自己的命令结束战斗,看起来与之前相同。
- ja: ミッションプレビュー:カットシーン中の戦闘は、ゲームと同じくカットシーンが続く限り続くようになりました。キャラクターへの最後の命令の後もカメラが動き続ける場合も同様です(以前はその最後の命令で戦闘が止まっていました)。自作のカットシーンで重要です。Movie Duels のカットシーンは独自の命令で戦闘を終えるため、見た目は以前と同じです。
- es: Vista previa de misión: un combate en una escena sigue ahora mientras dure la escena, como en el juego, también cuando la cámara continúa tras la última orden a una figura (antes los combatientes se detenían en esa última orden). Importa en las escenas que construyes tú; las escenas de Movie Duels terminan sus combates con una orden propia y se ven como antes.
- cs: Náhled mise: souboj ve filmové scéně teď pokračuje, dokud scéna běží, jako ve hře - i když kamera po posledním příkazu postavě ještě pokračuje (dříve bojovníci u tohoto posledního příkazu přestali). Důležité pro vlastní filmové scény; scény Movie Duels končí své souboje vlastním příkazem a vypadají jako dřív.

### 16.7 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Kämpfe in Zwischensequenzen“ sagt jetzt, dass ein Kampf weitergeht, solange die Zwischensequenz läuft (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py` samt englischem Schlüssel). Keine Handbuchbilder betroffen (die Szenen von Movie Duels sehen aus wie vorher, 16.2).
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (kampfEndeAltSetzen/kampfEndeAlt), `src/kampfszene.cpp`, `gui/selbsttest_kampf.inc` (Punkte 46, 47, Detailzeile Kopplung; `stossSzene` nimmt optional einen eigenen Skripttext), Handbuchtexte szene/es/cs.
- **Ohne Kampf nach dem letzten Schritt** ändert sich kein Plan (16.2: 86 von 86 Szenen bis zum alten Ende gleich, danach nichts Neues).

## 17. KAMPF b2a (22.11.2026): das Geschoss fliegt und schlägt in der Wand ein wie im Spiel

Zweig `p_kampf_a` (auf b1b = d0cf923ae), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `b2_*`, Effektdateien in `b2_daten/` nur gelesen). Teil b2 ist zugeschnitten in b2a (cgame-Seite und der Flug gegen die Welt) und b2b (Treffer an Figuren, mit Teil c). Dies ist b2a.

### 17.1 Was die Vorschau bis dahin tat (b1)

- **Der Flugeffekt** kam aus dem Vorsatz des Mündungsblitzes (`weaponFxFor`: `<vorsatz>/npcshot`, sonst `<vorsatz>/shot`). Für die E5 der Kampfdroiden (`e5/muzzle_flash`) gibt es weder `e5/npcshot` noch `e5/shot` - **das Geschoss flog unsichtbar**. Im Spiel nimmt cgame die Denkfunktion aus `missileFuncName` der weapons.dat (`blaster_func`) und spielt für NPCs `blaster/NPCshot`.
- **Eine Kopie je Geschoss**, in jedem Bild an der Stelle der Bahn, immer in voller Länge. Im Spiel spielt FX_BlasterProjectileThink den Effekt in **jedem Clientbild** neu (jede Kopie lebt ihre Lebensdauer), in den ersten 75 ms nach trTime mit kürzerer Richtung.
- **Der Einschlag** am genauen Durchgang der Bahn durch die gezeichnete Welt (`traceRay` auf der Zeichengeometrie, 2 Einheiten vor der Wand), für 400 ms, ohne Klang; die Brandmarke verschwand nach 400 ms. Im Spiel prüft G_RunMissile alle 50 ms mit der Kollision (MASK_SHOT), der Einschlag kommt im Serverbild des Treffers an impact_pos, die Marke bleibt MARK_TOTAL_TIME.

### 17.2 Quellen

| Stelle | OpenJK | Movie Duels 9 |
|---|---|---|
| funcs[] (missileFuncName -> Denkfunktion), WPN_FuncName (Q_stricmp) | g_weaponLoad.cpp:84-107 | :97-126, :1506-1533 |
| CreateMissile: trTime = level.time, currentOrigin = org | g_weapon.cpp:143, :153 | :163, :173 |
| G_RunFrame: Geschosse in der Schleife der Entities | g_main.cpp | :2830-2890 |
| G_RunMissile: EvaluateTrajectory, gi.trace(currentOrigin -> origin, owner, clipmask, G2_COLLIDE), G_RunThink, SURF_NOIMPACT, G_MissileImpact | g_missile.cpp:1285-1500 (Spur :1359, G_RunThink :1431, SURF_NOIMPACT :1494) | :3550-3805 (Spur :3632, G_RunThink :3715, SURF_NOIMPACT :3773, G_MissileImpactJKA :3801) |
| G_MissileImpact (Zweig ohne Figur: Abprall an SURF_FORCEFIELD, sonst G_MissileImpacted -> EV_MISSILE_MISS, pos1, G_SetOrigin) | :635-860, :501-633 | G_MissileImpactJKA :2822-3085, :2073-2297 |
| G_BounceMissile (hitTime, Spiegelung, trTime = hitTime - 10, currentOrigin = endpos + normal, owner = NULL) | :365-449 | :1855-1939 |
| G_MissileBounceEffect | :45-73 | :119-151 |
| G_SetOrigin (TR_STATIONARY, trTime 0, trDelta 0) | g_utils.cpp | :1587-1603 |
| EvaluateTrajectory TR_LINEAR (deltaTime = (atTime - trTime) * 0.001F) | bg_misc.cpp:479-482 | :282-285 |
| CL_SetCGameTime (cg.time läuft dem neuesten Schnappschuss nach) | cl_cgame.cpp:1643-1656 | |
| CG_CalcEntityLerpPositions (der lebende Zustand cent->gent; TR_STATIONARY -> currentOrigin) | cg_ents.cpp:1757-1778 | |
| CG_Missile ("if (!cent->gent->inuse) return", alt_fire -> alt_missileTrailFunc) | | cg_ents.cpp:1312-1447 |
| FX_BlasterProjectileThink (NPC -> "blaster/NPCshot", sonst blasterShotEffect; 75-ms-Skalierung) | FX_Blaster.cpp:37-79 | :37-79 |
| FX_CloneProjectileThink (cloneShotEffect "clone/projectile") | - | FX_Clone.cpp:37-72 |
| PlayEffect( id, org, fwd ): axis[0] = fwd ungekürzt, MakeNormalVectors | FxScheduler.cpp:770-779, q_math.c:1292-1305 | ebenso |
| EV_MISSILE_MISS -> CG_MissileHitWall( cent, weapon, position, cent->gent->pos1, alt_fire ) | cg_event.cpp:713-721, cg_weapons.cpp:2917 (WP_BLASTER :2943) | cg_event.cpp:1018-1027, cg_weapons.cpp:5850 (:5877, :6000-6074) |
| cullrange der Primitive (auch Klang) | FxScheduler.cpp:1166-1173 | |

### 17.3 Ansatz

- **Server** (`src/kampf/kampf_flug.cpp`, neu): `kampfGeschossFlug(KampfSchuss, Spur)` rechnet G_RunMissile für TR_LINEAR Serverbild für Serverbild ab dem Bild nach dem Abschuss: EvaluateTrajectory(level.time), die Spur von currentOrigin dorthin, currentOrigin = endpos, startsolid -> fraction 0, dann G_RunThink (nextthink -> G_FreeEntity, **vor** dem Einschlag), fraction 1 -> weiter, SURF_NOIMPACT -> G_FreeEntity ohne Einschlag, sonst G_MissileImpact im Zweig ohne Figur: ohne Ebene -trDelta, Abprall an SURF_FORCEFIELD (ohne Splash, nicht WP_NOGHRI_STICK/WP_DEMP2; schwere Waffen im zweiten Zweig) mit G_BounceMissile (hitTime = previousTime + 50 * fraction als int, trTime = hitTime - 10 bzw. level.time - 10, trBase = endpos + normal, gespiegelte Richtung, owner = NULL) und G_MissileBounceEffect, sonst G_MissileImpacted: EV_MISSILE_MISS an trace->endpos, pos1 = plane.normal, G_SetOrigin. Ergebnis: die Bahnen (je Abprall eine neue), Abpraller, Ende (Einschlag, Lebenszeit, ohne Einschlag), Serverbild, Ort und Normale.
- **Die Spur** ist die gi.trace der Vorschau mit Entity-Nummern (`schussSpurBei`, gui/app_view3d_spiel.inc): die Kollision der Karte mit MASK_SHOT, die Brush-Entities dort, wo sie im Serverbild stehen (Mover-Simulation bzw. Skript), Fallen, misc_model_breakable, Geschütze - **ohne Figuren** (neu: `SchussSpurArt::figuren`; die Ghoul2-Treffer an Figuren sind Teil b2b). Bis b1 war es die Zeichengeometrie (`traceRay`).
- **G_Spawn** der Umgebung gibt jetzt wie im Spiel einen genullten Platz (mins/maxs 0 statt der Vorgaben einer Figur, -15..40) - das Geschoss ist ein Punkt. `KampfSchuss` trägt dazu mins/maxs, dflags, Splash, s.eFlags und den Besitzer.
- **cgame** (`kampfGeschossBild`): cg.time läuft dem neuesten Schnappschuss nach (CL_SetCGameTime). Im Clientbild cg.time ist cg.snap das Serverbild floor(cg.time / 50) * 50, das nächste ist schon gerechnet, und CG_CalcEntityLerpPositions liest den **lebenden** Zustand (cent->gent). Daraus: das Geschoss erscheint ab dem Bild des Abschusses; es steht an EvaluateTrajectory(Bahn nach dem nächsten Serverbild, cg.time) - nach einem Abprall also schon auf der neuen Bahn; im letzten Serverbild vor dem Einschlag steht es am Einschlag (G_SetOrigin, TR_STATIONARY: currentOrigin), forward aus dem Schnappschuss, ungekürzt (trTime 0); vor G_FreeEntity zeigt es nichts (CG_Missile: gent->inuse). forward wird in den ersten 75 ms nach trTime mit dif / 75 * 0,95 + 0,05 multipliziert.
- **Kopien je Clientbild** (gui/app_schuss.cpp): FX_BlasterProjectileThink spielt den Effekt in jedem Clientbild (alle 8 ms) neu, jede Kopie lebt ihre Lebensdauer. Die Vorschau zeichnet zur Zeit t die Kopien der Clientbilder c <= t mit t - c < Lebensdauer, jede mit Ort und Richtung ihres Bilds. In Movie Duels hat `blaster/NPCshot` `life 10` (dazu ein Light mit 2-3 ms): ein bis zwei Kopien zugleich; ohne `life` (die Datei des Grundspiels) 50 ms, bis zu sieben.
- **Die Achse aus dem gekürzten forward:** PlayEffect( id, org, fwd ) kopiert fwd ungekürzt nach axis[0] und baut axis[1], axis[2] mit MakeNormalVectors daraus (FxScheduler.cpp:770-779). efxdraw.cpp tut dasselbe (`t.ax[0] = geburt.fwd`, `achseAus` = MakeNormalVectors aus dem ungekürzten Vektor; `EffectInstance::normal` wird nirgends normiert). Geprüft: die Linien von blaster/NPCshot liegen entlang ax[0] (origin/origin2 nur in x) und werden mit dem Faktor kürzer. Zwei Feinheiten in `achseAus`, nicht geändert, weil sie jeden anderen Effekt um höchstens eine Stelle der letzten Ziffer verschöben: es teilt durch die Länge statt mit dem Kehrwert zu multiplizieren (VectorNormalize), und es normiert erst ab 0,0001 statt ab 0.
- **Einschlag**: EV_MISSILE_MISS sieht cgame im ersten Clientbild ab dem Serverbild des Treffers (`kampfEreignisBild`: CG_ProcessSnapshots wechselt bei cg.time >= serverTime) und spielt CG_MissileHitWall an impact_pos (der Schnappschuss: trBase nach G_SetOrigin) entlang pos1. Die Instanz bleibt so lange, wie der Effekt samt Folgeeffekten etwas zeigt (`gesamtMs`: Decal MARK_TOTAL_TIME 10 s - die Brandmarke bleibt wie im Spiel im gemeinsamen Markenspeicher; FxRunner blaster/sparks). Ihr Klang (blaster/wall_impact: bolthit1..30.wav, cullrange 750) spielt mit cullrange vom Auge und nur, wenn das Ereignis im Schnappschuss ist (tonImSnapshot); die Abpraller ebenso (blaster/deflect bzw. EV_GRENADE_BOUNCE -> grenadeBounce1/2).
- **Spulen und Springen:** alles rechnet aus der Zeit; die Flüge rechnet die Vorschau, wenn ein Geschoss zum ersten Mal zu zeichnen ist, und merkt sie je Figur, solange der Plan (weak_ptr) und die Hindernisse (`geschossSpurStand`, zählt fallenWeltBauen) bleiben.
- `BHED_KAMPF_B2=0`: wie b1 (Rot).

### 17.4 Beide Regelwerke

Der Ablauf für TR_LINEAR ohne Figuren ist in beiden derselbe: Movie Duels nimmt G_MissileImpactJKA (g_SerenityJediEngineMode ab Werk "0", g_main.cpp:929; in der Zwischensequenz ohnehin aus, G_SetSJEModeScope g_active.cpp:12154), dessen Zweig ohne Figur gleich dem von OpenJK G_MissileImpact ist (MD prüft vorher Beskar/Boba Fett an Figuren - Teil b2b). Unterschiede:
- funcs[]: OpenJK kennt `clone_func`/`clone_alt_func` nicht (WPN_FuncName: "does not exist", kein Flugeffekt) - nur Movie Duels hat die Klonwaffen.
- CG_MissileHitWall: OpenJK WP_BLASTER -> blaster/wall_impact; Movie Duels dazu WP_BATTLEDROID, WP_THEFIRSTORDER, WP_REBELBLASTER, WP_REBELRIFLE, WP_JANGO, WP_DUAL_PISTOL, WP_DROIDEKA, WP_BOBA -> blaster/wall_impact, die Klonwaffen -> clone/wall_impact (Alt-Feuer der Klonpistolen: Teil b4).
- G_MissileBounceEffect: OpenJK blaster/deflect für WP_BLASTER, WP_BRYAR_PISTOL, WP_BLASTER_PISTOL; Movie Duels dazu WP_SBD_BLASTER, WP_DUAL_PISTOL, WP_DUAL_CLONEPISTOL, WP_DROIDEKA, WP_JAWA; sonst EV_GRENADE_BOUNCE.
- Die Effektdateien kommen aus den eingestellten Spielordnern, nicht aus dem Regelwerk: mit der Movie-Duels-Installation deren blaster/NPCshot (life 10, mit Light; auch unter OpenJK, KAMPF 51), mit dem Grundspiel dessen Datei ohne life (50 ms).

### 17.5 Was die Quelle tut (Unit-Test `kampf`, flugProbe)

Eine Ebene als Welt (x = 500, Normale -x), ein Bolzen ab 1000 ms mit 1610 je Sekunde:
- G_RunMissile sieht die Wand im Serverbild 1350 (die Spur von 483,0 nach 563,5), nicht im genauen Durchgang (1310,6 ms); 7 Spuren; Einschlag an x = 500, pos1 = -x. cgame sieht EV_MISSILE_MISS im Clientbild 1352.
- cgame: bei cg.time 1000 forward 0,05, bei 1040 0,557, ab 1075 1; erst ab dem Bild des Abschusses; bei 1296 an 476,56 (die Bahn), bei 1304 am Einschlag (G_SetOrigin) mit voller Richtung, ab 1352 nicht mehr.
- nextthink 1400: G_FreeEntity in diesem Bild, auch wenn die Spur dort trifft; bei 1352 (das Bild davor) zeigt CG_Missile nichts mehr.
- SURF_NOIMPACT: G_FreeEntity ohne Einschlag. SURF_FORCEFIELD: G_BounceMissile - hitTime 1310, trTime 1300, ab 499 zurück, der Abpraller im Bild 1350, bei cg.time 1344 steht der Bolzen schon auf der neuen Bahn (428,16, forward -0,607). Mit Splash kein Abprall; eine schwere Waffe prallt im zweiten Zweig ab. Ohne Ebene die Gegenrichtung, startsolid trifft im ersten Bild, ohne Welt fliegt es bis nextthink.
- funcs[], CG_MissileHitWall, G_MissileBounceEffect je Regelwerk (17.4).
- Das Geschoss aus der Scheibe hat keinen Kasten mehr (mins/maxs 0) und den Schützen als Besitzer (beide Regelwerke).
- 203 OK, 0 FEHLER (15 neue Prüfungen).

### 17.6 Rot/Grün im Selbsttest `kampf` (Punkte 48 bis 52)

Rot ist derselbe Bau mit `BHED_KAMPF_B2=0` (wie b1). Nur diese Punkte: `BHED_KAMPF_NUR_B2=1`.

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 48: das Geschoss der E5 (bd1, md_gb/cin1_jedi) fliegt mit blaster/NPCshot, in jedem Clientbild 3100-3500 die Kopien seiner Lebensdauer, jede auf der Bahn ihrer Zeit | FEHLER: 0 Kopien (Soll 99) | OK: 99 Kopien in 50 Clientbildern, 0,000 neben der Bahn, 18 verkürzt |
| KAMPF 49: in den ersten 75 ms kürzer (st_door1, md_dd/cin2b_sith, WP_BLASTER), danach volle Länge | FEHLER: eine Kopie je Bild, immer Länge 1 | OK: 19 Kopien 4200-4274 verkürzt (0,050 ... 0,962 wie dif / 75 * 0,95 + 0,05), 28 danach in voller Länge |
| KAMPF 50: der Einschlag im Serverbild des Treffers (5300; die Spur des Bilds davor ist frei), blaster/wall_impact im Clientbild 5304 an impact_pos entlang pos1, die Brandmarke 5 s später noch da, die letzte Kopie am Einschlag | FEHLER: Einschlag bei 5289,3 (Durchgang durch die gezeichnete Welt), 1,4 daneben, nach 5 s fort | OK |
| KAMPF 51: unter OpenJK ebenso (st_door1: Einschlag im Serverbild 4450, Clientbild 4456) | FEHLER | OK |
| KAMPF 52: die Ansicht zeichnet Schüsse auch ohne fx_runner, Schwert- und Machteffekte (md_dd/cin2b_sith, freie Kamera vor dem Einschlag) | FEHLER: 0 Indizes des Effektnetzes am Einschlag | OK: 996 |
| Summe (nur b2a) | 0 OK, 5 FEHLER | 5 OK, 0 FEHLER (Direct3D 11: 5 OK, 0 FEHLER) |

### 17.7 Zwei Funde (beide behoben)

- **Schüsse wurden in manchen Szenen gar nicht gezeichnet.** Die Ansicht baut das Effektnetz nur, wenn es fx_runner, Schwert-, Macht- oder Spureneffekte gibt (gui/app_view3d_bedienung.inc, Bedingung vor `alle`); die Schüsse und die Geschosse der Geschütze hängten sich erst darin an. In md_dd/cin2b_sith gibt es keinen laufenden fx_runner - das Netz blieb leer (vor der Behebung bei 5376 ms 0 Ecken), die Bolzen der Sturmtruppen und ihre Einschläge waren nie zu sehen, auch nicht mit b1. Jetzt gehören Schüsse und Geschützbolzen in die Bedingung (mit `BHED_KAMPF_B2=0` die alte). Ist die Bedingung ohnehin erfüllt, ist die Liste dieselbe in derselben Reihenfolge. Prüfung KAMPF 52.
- **SURF_FORCEFIELD war in den Geschützen falsch.** `include/bhed/geschuetz.h` führte `kFlaecheKraftfeld = 0x00020000` (SURF_UNUSED00020000); SURF_FORCEFIELD ist 0x00010000 (surfaceflags.h:84 in OpenJK code/ und codeJK2/ und in Movie Duels). Die Bolzen der Geschütze (rc608) prallten deshalb an keinem Kraftfeld ab. Richtiggestellt (eigener Commit); `tests/pruefung4b.cpp` nimmt den Namen und bleibt grün. b2a hat seine eigene Konstante in kampf_flug.cpp.

### 17.8 Offen nach b2a

- **b2b:** die Spur mit Figuren (Ghoul2 - `schussSpurBei` kann es schon, für die Geschütze), EV_MISSILE_HIT -> CG_MissileHitPlayer (flesh_impact), mit Teil c der Schaden; b3 die Abwehr mit dem Schwert (CONTENTS_LIGHTSABER). Bis dahin fliegen die Bolzen durch Figuren und Schwerter hindurch bis zur Wand.
- Schaden an Entities, die die Spur trifft (func_breakable, misc_model_breakable, Fallen, Geschütze): der Einschlag ist zu sehen, der Schaden (G_Damage) kommt mit Teil c; FL_SHIELDED (misc_ion_cannon) kennt die Spur nicht.
- Die Kopien und der Einschlag stehen im Vorrat (EFXGRENZE) wie die anderen Schüsse als "immer" (`laeufer = false`); dass cgame sie nur für Entities im Schnappschuss spielt (PVS vom Auge), gilt für sie wie bisher nicht - der Klang des Einschlags prüft es (tonImSnapshot).
- Der Mündungsblitz (b1) beginnt im Denkbild des Schusses (`ab.ms`), nicht im ersten Clientbild danach (kampfEreignisBild) - eine Kleinigkeit von höchstens 7 ms, nicht geändert (b1 ist abgenommen).
- G_RunMissile im Bild des Abschusses (Spur der Länge 0, nur bei startsolid wichtig - welche Nummer G_Spawn vergibt, weiß die Vorschau nicht); EF_USE_ANGLEDELTA (nur auf Fahrzeugen); Granaten, Splitter, Raketen, DEMP2 und Bowcaster (Teil b4).
- md_egg/cin3_jedi: die Klone mit WP_CLONECARBINE feuern über die KI (spawnflags 32, nicht Kino) - Stufe 4; clone_func/clone/wall_impact prüft deshalb nur der Unit-Test.

### 17.9 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Kämpfe in Zwischensequenzen“ sagt jetzt, dass das Geschoss wie im Spiel fliegt (in jedem Bild neu, gleich nach dem Schuss mit kürzerer Spur) und in Wänden im Serverbild des Spiels mit Einschlag, Klang und Brandspur einschlägt; Treffer an Figuren und Schaden kommen noch nicht aus dem Spiel (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py` samt englischem Schlüssel). Keine neuen Texte im Programm (`gen_i18n.py` 7170 Texte, `gen_hilfe_orte.py` 472 Orte, beide ohne Unterschied).
- **Handbuchbilder:** keines zeigt md_gb/cin1_jedi oder md_dd/cin2b_sith. Ändern kann sich ein Bild der Mission-Vorschau, das einen Schützen im Kinomodus (Blaster, E5, Klon-Karabiner) zeigt, solange ein Geschoss fliegt oder bis 10 s nach einem Einschlag (Brandmarke); dazu jedes Bild einer Szene mit Geschützen ohne fx_runner, Schwert- und Machteffekte (17.7: deren Bolzen fehlten). Ein solches Bild ist nicht bekannt.
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_b2/`, Fotos 2538 breit, nichts verkleinert, freie Kamera nah am Geschehen, 16 ms je Foto, GIF in Zeitlupe 120 ms je Bild; vorher = derselbe Bau mit `BHED_KAMPF_B2=0`): `b2bd_*` - bd1 in md_gb/cin1_jedi feuert, vorher nur der Mündungsblitz, nachher fliegt der Bolzen der E5 (und die von bd2/bd3); `b2st_*` - ein Bolzen von st_door1 in md_dd/cin2b_sith kommt an und schlägt in den Türrahmen ein, vorher ist in dieser Szene kein Schuss zu sehen (17.7), nachher Bolzen, Einschlag, Funken, Brandmarke. Je `_vorher.gif`, `_nachher.gif`, `_vorher_nachher.gif`, Einzelbilder in `einzel/`.
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfSchuss: mins/maxs, dflags, Splash, flags, besitzer; KampfSpur: normale, flaechen, entity; KampfFlug*, kampfGeschossFlug, kampfGeschossBild, kampfEreignisBild, kampfFlugEffekt, kampfWandEffekt, kampfAbprallEffekt, kampfB2An), `src/kampf/kampf_flug.cpp` (neu), `CMakeLists.txt` (eine Zeile), `src/kampf/kampf_md.cpp` und `kampf_oj.cpp` (KampfSchuss füllen, G_Spawn genullt), `tests/kampf.cpp`, `gui/app_schuss.cpp`, `gui/app_internal.h` (schussFlugEffekt, schussFlugVon, geschossSpurOhneFiguren, geschossSpurStand), `gui/app_view3d_spiel.inc` (SchussSpurArt::figuren, der Stand von fallenWeltBauen, geschossSpurOhneFiguren), `gui/app_view3d.cpp` (include bhed/kampf.h), `gui/app_view3d_bedienung.inc` (die Bedingung für das Effektnetz), `gui/selbsttest_kampf.inc` (Punkte 48-52, KAMPF 45 nimmt Flug und Effekt von b2a), `include/bhed/geschuetz.h` (SURF_FORCEFIELD), Handbuchtexte szene/es/cs.
- **Ohne Schützen im Kinomodus** läuft kein neuer Code im Ablauf und das Bild bleibt gleich: `schussPlanZeichnen` gibt false zurück wie vorher; die neue Bedingung des Effektnetzes ändert nur etwas, wenn es Schüsse oder Geschützbolzen gibt und sonst nichts.

### 17.10 Changelog (Teil b2a)

- en: Mission preview: bolts in cutscenes now fly and hit walls as in the game. The battle droids' E5 bolts are visible now (before, they flew invisibly); every bolt is drawn with the effect the game picks for its weapon (`blaster/NPCshot` for a figure's blaster), anew in every frame and with the short tail of its first moments, and where it hits a wall it strikes in the game's server frame with the weapon's impact, its sound and a scorch mark that stays (before: the impact at the exact crossing, without sound, gone after 0.4 s). Bolts glance off force fields as in the game. Hits on figures follow later. Works with Movie Duels and OpenJK.
- de: Mission-Vorschau: Geschosse in Zwischensequenzen fliegen und schlagen jetzt wie im Spiel in Wände ein. Die Schüsse der E5 der Kampfdroiden sind jetzt zu sehen (vorher flogen sie unsichtbar); jedes Geschoss zeigt den Effekt, den das Spiel für seine Waffe nimmt (`blaster/NPCshot` für den Blaster einer Figur), in jedem Bild neu und gleich nach dem Schuss mit der kurzen Spur, und wo es eine Wand trifft, schlägt es im Serverbild des Spiels mit dem Einschlag der Waffe, seinem Klang und einer bleibenden Brandspur ein (vorher: der Einschlag am genauen Durchgang, ohne Klang, nach 0,4 s fort). An Kraftfeldern prallen Geschosse ab wie im Spiel. Treffer an Figuren folgen später. Für Movie Duels und OpenJK.
- zh: 任务预览:过场动画中的弹丸现在像游戏中一样飞行并击中墙壁。战斗机器人的 E5 射击现在可见(之前它们是隐形飞行的);每颗弹丸都使用游戏为其武器选择的效果(角色的爆能枪为 `blaster/NPCshot`),每一帧重新绘制,刚射出时带有短尾迹;击中墙壁时,会在游戏的服务器帧中带着武器的命中效果、声音和一个会保留的焦痕命中(之前:在精确穿过处命中,没有声音,0.4 秒后消失)。弹丸会像游戏中一样从力场上弹开。对角色的命中稍后实现。适用于 Movie Duels 和 OpenJK。
- ja: ミッションプレビュー:カットシーンの弾がゲームと同じように飛び、壁に着弾するようになりました。バトル・ドロイドの E5 の弾が見えるようになりました(以前は見えないまま飛んでいました)。どの弾もゲームがその武器に選ぶエフェクト(キャラクターのブラスターなら `blaster/NPCshot`)で毎フレーム描き直され、撃った直後は短い尾になります。壁に当たると、ゲームのサーバーフレームで武器の着弾エフェクト、音、残る焦げ跡とともに着弾します(以前:正確な通過点で着弾、音なし、0.4 秒で消えていました)。フォースフィールドではゲームと同じように跳ね返ります。キャラクターへの命中は後で対応します。Movie Duels と OpenJK に対応。
- es: Vista previa de misión: los disparos en las escenas vuelan e impactan en las paredes como en el juego. Los disparos de las E5 de los droides de combate se ven ahora (antes volaban invisibles); cada disparo muestra el efecto que el juego elige para su arma (`blaster/NPCshot` para el bláster de una figura), de nuevo en cada fotograma y con la estela corta de sus primeros instantes, y donde da en una pared impacta en el fotograma de servidor del juego con el impacto del arma, su sonido y una marca de quemadura que permanece (antes: el impacto en el cruce exacto, sin sonido, desaparecía a los 0,4 s). En los campos de fuerza los disparos rebotan como en el juego. Los impactos en figuras llegarán más adelante. Para Movie Duels y OpenJK.
- cs: Náhled mise: střely ve filmových scénách teď létají a dopadají do zdí jako ve hře. Výstřely E5 bitevních droidů jsou teď vidět (dříve letěly neviditelně); každá střela ukazuje efekt, který hra pro její zbraň volí (`blaster/NPCshot` pro blaster postavy), v každém snímku znovu a hned po výstřelu s krátkou stopou, a kde zasáhne zeď, dopadne ve snímku serveru hry s dopadem zbraně, jeho zvukem a spálenou stopou, která zůstane (dříve: dopad v přesném průsečíku, bez zvuku, po 0,4 s pryč). Od silových polí se střely odrážejí jako ve hře. Zásahy postav přijdou později. Pro Movie Duels i OpenJK.

### 17.11 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | 203 OK, 0 FEHLER (15 neue Prüfungen) |
| Selbsttest `kampf` nur b2a (`BHED_KAMPF_NUR_B2=1`) | grün 5 OK, 0 FEHLER (Direct3D 11 ebenso); rot (`BHED_KAMPF_B2=0`) 0 OK, 5 FEHLER - dazu je die Standardzeilen (Mindestgrößen, Direct3D-12-Abgeber) |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 62 OK, 0 FEHLER |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 61 OK, 0 FEHLER (ohne die Zeile zum Direct3D-12-Abgeber) |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die bekannte Zeitprüfung academy1_intro „Filmdurchgang ohne längere Bilder“ unter Last |
| Selbsttest `teil13c` | 8 OK, 0 FEHLER |
| Selbsttest `teil13c` mit `BHED_TEIL13C_NUR=efxvorrat` | 7 OK, 0 FEHLER |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied (7170 Texte, 472 Orte) |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 (4:39 min) |

Alle Läufe auf karte1 = d0cf923ae mit b2a (Bau e1 ALL_BUILD, derselbe Baum wie die Themen-Commits).

## 18. KAMPF b2b1 (22.11.2026): das Geschoss endet am Körper (noch ohne Schaden)

Zweig `p_kampf_a` (auf b2a = 7965a9c13), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `b2b_*`, Effektdateien in `b2b_daten/` nur gelesen). Zuschnitt nach der Abgabe von b2a (b2b_plan.md, von main bestätigt): b2b1 Treffer am Körper ohne Schaden, c1 Schaden, b3 Abwehr mit dem Schwert, c2 Schwerttreffer am Körper. Dies ist b2b1.

### 18.1 Was die Vorschau bis dahin tat (b2a)

- Die Spur der Kampf-Geschosse (`geschossSpurOhneFiguren`, gui/app_view3d_spiel.inc) ließ die Figuren aus (`SchussSpurArt::figuren = false`): Ein Bolzen flog durch jede Figur hindurch bis zur Wand.
- Die gemeinsame Figurenschleife von `schussSpurBei` (auch Geschütze rc608 und Laserfallen) nahm eine Figur in die Spur, solange sie zu sehen war (`!removed && (visible || nurUnsichtbar)`) - ohne ihre contents.

### 18.2 Quellen

| Stelle | OpenJK | Movie Duels 9 |
|---|---|---|
| SV_ClipMoveToEntities: passEntityNum, owner, `clip->contentmask & touch->contents` | server/sv_world.cpp:596-700 (contents :635) | (Engine OpenJK) |
| MASK_SHOT = SOLID, BODY, CORPSE, SHOTCLIP, TERRAIN | bg_public.h:724 | :1016 |
| Q3_SetSolid (false: EF_NODRAW -> 0, sonst CONTENTS_CORPSE; true: CONTENTS_BODY nach SpotWouldTelefrag2) | Q3_Interface.cpp:5624-5668 | :6100-6150 |
| Q3_SetInvisible (true: EF_NODRAW, contents 0; false: nur EF_NODRAW weg) | Q3_Interface.cpp:2901-2928 | :3108-3135 |
| NPC_Begin: contents CONTENTS_BODY (SFB_NOTSOLID 0), takedamage qtrue | NPC_spawn.cpp:1134, 1152-1161 | :1889, 1895-1904 |
| CorpsePhysics: CONTENTS_CORPSE nach dem Tod | NPC.cpp:122-128 | :209 |
| G_RunMissile: gi.trace(..., owner, clipmask, G2_COLLIDE, 10), G2CollisionMap -> G_GetHitLocFromSurfName | g_missile.cpp:1356-1410 | :3628-3700 |
| G_MissileImpact (Figuren: takedamage, FL_SHIELDED, Abprall) | g_missile.cpp:635-863 | G_MissileImpactJKA :2822-3157 (Beskar/Boba :2864-2949, WP_SaberMustBoltBlockJKAMode :3046) |
| G_MissileImpacted: EV_MISSILE_HIT bei other->takedamage && other->client | g_missile.cpp:565-574 | :2231-2241 |
| EV_MISSILE_HIT -> CG_MissileHitPlayer( cent, weapon, position, gent->pos1, alt_fire ) | cg_event.cpp:702-711 | :1006-1016 |
| CG_MissileHitPlayer (WP_BLASTER -> FX_BlasterWeaponHitPlayer) | cg_weapons.cpp:3043-3082 | :6086-6310 |
| FX_BlasterWeaponHitPlayer ("blaster/flesh_impact"), FX_CloneWeaponHitPlayer ("clone/flesh_impact") | FX_Blaster.cpp:106-116, cg_weapons.cpp:405 | FX_Blaster.cpp:106-127, FX_Clone.cpp:141-162, cg_weapons.cpp:935, 973 |
| turret_find_enemies, laserTrapThink: MASK_SHOT | g_turret.cpp:509, wp_trip_mine.cpp:153 | |

### 18.3 Zählung: wo ein Kino-Geschoss eine Figur trifft (KAMPF 53)

`BHED_KAMPF_NUR_B2B=1 BHED_KAMPF_B2B_ZAEHLEN=1 BHED_KAMPF_B2B_LISTE=b2b_liste.txt`: die 17 Movie-Duels-Szenen mit einer Schusswaffe hinter `SET_FIRE_WEAPON` (`feuer_md.txt`, ohne md_roc_hangar/droideka_hangar_jedi: Karte unbekannt, Droideka ist Teil b4). Je Szene jeder Flug jedes Schützen mit Plan, mit den Figuren und ohne (b2a):

| Szene | Flüge | am Körper | wer trifft wen (Abschuss -> Serverbild des Treffers; ohne Figuren) |
|---|---|---|---|
| md_dd/cin2_jedi | 29 | 2 | st_door1 (WP_BLASTER) -> st_door2 (CLASS_STORMTROOPER): 18550 -> 18600, 20250 -> 20300 (b2a: Einschlag 19200, 20900) |
| md_dd/cin2b_sith | 16 | 4 | st_door1 -> st_door2: 4200 -> 4250, 4900 -> 4950, 5600 -> 5650, 6300 -> 6350 (b2a: 5300, 6150, 6750, 7550) |
| md_egg/cin3_jedi | 170 | 1 | cl2 (WP_CLONECARBINE) -> bd2 (CLASS_SBD): 10250 -> 10650 (b2a: 12450) |
| md_egg/cin3_sith | 172 | 1 | cl2 -> bd2: 10250 -> 10650 (b2a: 12450) |
| md_gb/cin1_jedi | 4 | 0 | |
| md_sn/end_jedi, end_jedi2 | je 1 | 0 | |
| md_dd/cin2_sith, md_egg/cin4_jedi, md_ga/intro_jedi, intro_sith, kill_fett2, starwars, starwars_sith, md_ka/intro_sith, md_ta/end2_sith, md_tgpoc/bobafall_jedi | 0 | 0 | keine Schützen mit Plan (BS_DEFAULT/KI oder Waffen von Teil b4) |
| Summe | 393 | 8 in 4 Szenen | |

Alle acht getroffenen Figuren sind feste Figuren (contents CONTENTS_BODY seit NPC_Begin, kein SET_SOLID/SET_INVISIBLE davor) und zu sehen; keine führt ein Schwert (Teil b3 offen: 0) und keine trägt Rüstung. st_door2 steht in beiden Szenen von md_dd vor st_door1 - im Spiel trifft der Bolzen ihn (Eigenbeschuss), in b2a flog er durch ihn hindurch bis zur Wand.

### 18.4 Ansatz

- **Server** (`src/kampf/kampf_flug.cpp`): `kampfGeschossFlug(k, spur, getroffen)` - mit `getroffen` (was G_MissileImpact an der Entity liest: client, takedamage, NPC, FL_SHIELDED; dazu, was erst Teil b3 kann) die Zweige für Figuren: der Abprall mit `!other->takedamage && EF_BOUNCE` oder `FL_SHIELDED`, der zweite Zweig an SURF_FORCEFIELD (eine Figur ist kein CONTENTS_LIGHTSABER), dann G_MissileImpacted mit EV_MISSILE_HIT bei `other->takedamage && other->client` (KampfFlugEnde::Treffer), sonst EV_MISSILE_MISS. Ohne `getroffen` alles wie b2a. Nach G_SetOrigin steht das Geschoss im letzten Serverbild vor dem Treffer am Treffer (kampfGeschossBild) wie beim Einschlag.
- **Die Spur** (`geschossSpurMitFiguren`, gui/app_view3d_spiel.inc): schussSpurBei mit den Figuren - Kasten, dann das Netz (G2_COLLIDE wie GeschuetzSim::fliege, traceLod 10), passEntityNum der Schütze bis zum ersten Abprall (`owner = NULL`). Die Figur kommt als `kSchussFigur + Index` in KampfFlug::getroffen.
- **contents der Figuren** (`Ablauf::schussInhalt`, src/ablauf.cpp): der Ablauf führt jetzt je Figur, ob eine Spur mit MASK_SHOT sie sieht - NPC_Begin (SFB_NOTSOLID: 0), SET_INVISIBLE true (0; EF_NODRAW gemerkt), SET_SOLID false (mit EF_NODRAW 0, sonst CONTENTS_CORPSE), SET_SOLID true, sobald SpotWouldTelefrag2 es zulässt (dieselben Zeiten wie `koerperAb`), nach dem Tod CONTENTS_CORPSE ab CorpsePhysics (totMs). Die Figurenschleife fragt das (`SchussSpurArt::inhalt`); ohne Eintrag oder mit `BHED_KAMPF_B2B=0` die alte Regel (zu sehen).
- **cgame** (gui/app_schuss.cpp): EV_MISSILE_HIT -> CG_MissileHitPlayer an impact_pos entlang pos1 im ersten Clientbild ab dem Serverbild des Treffers (`kampfKoerperEffekt`: blaster/flesh_impact, clone/flesh_impact), so lange wie der Effekt etwas zeigt; sein Klang (Movie Duels: sound/weapons/impacts/flesh_impact1..10.wav) wie der des Einschlags (cullrange, tonImSnapshot). Die Brandmarke am Körper (CG_AddGhoul2Mark bodyburn/burnmark) zeichnet die Vorschau nicht (offen, eigener kleiner Teil).
- **Speicher der Flüge**: Die Spur sieht die Figuren in ihrer Haltung - ein neuer Plan irgendeiner Figur (auch die Kopplung der Schwertkämpfer, app_saber.cpp) verwirft alle Flüge, nicht nur ein neuer Plan des Schützen.
- `BHED_KAMPF_B2B=0`: wie b2a (Rot), auch die alte Regel der Figurenschleife für Geschütze und Fallen.

### 18.5 Befund an main: SET_SOLID false heißt nicht „kein Inhalt“

Q3_SetSolid( false ) setzt contents = CONTENTS_CORPSE und nur mit EF_NODRAW 0 (Q3_Interface.cpp:5652-5661 OJ, :6129-6140 MD). MASK_SHOT enthält CONTENTS_CORPSE (bg_public.h:724 OJ, :1016 MD) - ein Bolzen trifft eine sichtbare Figur mit SET_SOLID false also weiter. Umgekehrt macht SET_INVISIBLE true contents 0, und SET_INVISIBLE false stellt es nicht zurück (Q3_Interface.cpp:2901-2928 OJ): eine Figur, die das Skript erst versteckt und dann zeigt, ist für Schüsse nicht da, bis SET_SOLID true. Die gemeinsame Figurenschleife von `schussSpurBei` (Geschütze rc608, Laserfallen, jetzt die Kampf-Geschosse) fragte bisher nur, ob die Figur zu sehen ist. Weil SV_ClipMoveToEntities für jede Spur `clip->contentmask & touch->contents` fragt (sv_world.cpp:635 OJ) und alle diese Spuren MASK_SHOT haben (G_RunMissile mit dem clipmask aus CreateMissile; turret_find_enemies g_turret.cpp:509 OJ; laserTrapThink wp_trip_mine.cpp:153 OJ), gilt die neue Regel für alle. Gegenprobe: geschuetze, geschuetzanim, geschuetzbild (18.12).

### 18.6 Ein zweiter Fund: der Blick in der Spur am Netz

`figurNetzTreffer` (gemeinsam für Geschütze, Laserfallen und jetzt die Kampf-Geschosse) rechnet die Haltung der Figur zur Zeit der Spur, nahm aber den Blick (Kopf, Hals und Rumpf ziehen mit, SET_LOOK_TARGET) aus dem zuletzt **gezeichneten** Bild (`g_app->blickFolgen`, über figurPose -> figurKopfGier). Die Spur hing damit davon ab, wohin die Zeitleiste zuletzt sprang - beim ersten grünen Lauf zeigte KAMPF 54 eine um 0,008 andere Ebene des Treffers zwischen dem gezeichneten und dem neu gerechneten Flug (st_door1 und st_door2 schauen auf stormies_look). Jetzt nimmt die Spur den Blick zur Zeit der Spur aus einem eigenen Stand (`App::blickFolgenSpur`, `blickFolgeSchritt` wie `figurKopfGierBei` der Schwerter seit Endrunde 4); danach gleich auf die letzte Stelle. Mit `BHED_KAMPF_B2B=0` wie vorher.

### 18.7 Beide Regelwerke

Der Zweig für Figuren ist in G_MissileImpact (OpenJK) und G_MissileImpactJKA (Movie Duels) derselbe bis auf das, was Movie Duels an Figuren zusätzlich prüft: G_IsBeskarDeflect/G_IsBobaDeflect (FL_DINDJARIN, FL_BOBAFETT - Abprall an der Rüstung mit Schmerz oder Niederwurf) und WP_SaberMustBoltBlockJKAMode (Abwehr mit dem Körper eines Schwertträgers, g_saberAutoBlocking ab Werk 1). Beides ist Teil b3; die Vorschau zählt solche Treffer als `KampfFlug::offen` (in den 17 Szenen: keiner). Movie Duels setzt FL_SHIELDED ab dem Spawn für CLASS_OBJECT (NPC_spawn.cpp:364-370 MD) - so auch die Vorschau; die KI setzt es für weitere Klassen (offen, nicht im Kinomodus). CG_MissileHitPlayer: OpenJK kennt unter den Blaster-Waffen der Vorschau nur WP_BLASTER -> blaster/flesh_impact; Movie Duels dazu die E5, die Klonwaffen (clone/flesh_impact) und die übrigen Blaster der Mod. Die Effektdatei kommt aus den Spielordnern: blaster/flesh_impact von Movie Duels hat einen Klang (flesh_impact1..10.wav, cullrange 1100), die des Grundspiels nicht.

### 18.8 Was die Quelle tut (Unit-Test `kampf`, koerperProbe)

- Ein Bolzen an einer Figur (Ebene x = 500, client und takedamage): EV_MISSILE_HIT im Serverbild 1350 an x = 500, pos1 = -x; die Spur nimmt bis dahin den Schützen aus (passEntityNum 2); im Clientbild 1304 steht er am Treffer, ab 1352 nicht mehr.
- Ohne Antwort zur Entity wie b2a; eine Entity mit takedamage ohne client (func_breakable): EV_MISSILE_MISS.
- FL_SHIELDED: Abprall im Serverbild 1350, danach nimmt die Spur niemanden mehr aus (owner = NULL); mit Splash ein Treffer.
- An SURF_FORCEFIELD prallt es auch an einer Figur ab (zweiter Zweig: other->contents ist kein CONTENTS_LIGHTSABER).
- Schwert in der Hand, Rüstung: Treffer, `offen` nennt Teil b3.
- CG_MissileHitPlayer je Waffe und Regelwerk.
- 209 OK, 0 FEHLER (6 neue Prüfungen).

### 18.9 Rot/Grün im Selbsttest `kampf` (Punkte 53 bis 57)

Rot ist derselbe Bau mit `BHED_KAMPF_B2B=0` (b2a). Nur diese Punkte: `BHED_KAMPF_NUR_B2B=1` (KAMPF 53, die Zählung, nur mit `BHED_KAMPF_B2B_ZAEHLEN=1`).

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 54: st_door1 trifft st_door2 (md_dd/cin2b_sith, WP_BLASTER) - die Spur des Serverbilds 4250 trifft ihn (davor frei), blaster/flesh_impact im Clientbild 4256 an impact_pos entlang pos1, die letzte Kopie am Treffer, keine dahinter, kein Einschlag an der Wand von b2a (5300) | FEHLER: kein Treffer gezeichnet, 38 Kopien hinter st_door2 | OK |
| KAMPF 56: contents aus dem Skript (eigene Fassung der Szene: ein Zusatz am Anfang des Blocks von st_door2) - SET_SOLID false trifft (CONTENTS_CORPSE), SET_INVISIBLE true/false fliegt durch (0), SET_INVISIBLE true + SET_SOLID true trifft (unsichtbar, CONTENTS_BODY) | FEHLER: 1 von 3 | OK: 3 von 3 |
| KAMPF 55: unter OpenJK - st_door2 trifft st_door4 (4400 -> 4550; OpenJK schießt aus der Hüfte und langsamer) | FEHLER | OK |
| KAMPF 57: cl2 trifft bd2 (md_egg/cin3_jedi, WP_CLONECARBINE) - clone/flesh_impact im Clientbild 10656 | FEHLER | OK |
| Summe (nur b2b1) | 2 OK, 4 FEHLER (die zwei Standardzeilen) | 6 OK, 0 FEHLER (Direct3D 11: 5 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber) |

Die Punkte von b1 und b2a zum Flug bis zur Wand (KAMPF 45, 49, 50, 51) nehmen jetzt den ersten Schuss von st_door1 bis st_door5, der nicht an einer Figur endet (`wandSchuss`; st_door1 trifft mit allen Schüssen st_door2); mit `BHED_KAMPF_B2B=0` wie vorher st_door1.

### 18.10 Offen nach b2b1

- **c1:** der Schaden (G_MissileImpacted: G_Damage, Schmerz, Niederwurf, Tod) über den Fixpunkt von hurtTodeBerechnen; ebenso der Schaden an func_breakable, misc_model_breakable, Geschützen und Fallen, die ein Kampf-Geschoss trifft. Der Abprall an FL_SHIELDED ruft an einem NPC G_Damage mit DAMAGE_NO_DAMAGE (c1).
- **b3:** die Abwehr mit dem Schwert (CONTENTS_LIGHTSABER in der Spur, WP_SaberMustBoltBlockJKAMode) und die Rüstung (Movie Duels); FL_DINDJARIN aus `charBeskar` der .npc liest die Vorschau nicht.
- Die Brandmarke am Körper (CG_AddGhoul2Mark bodyburn/burnmark) - eigener kleiner Teil.
- Der Trefferort (G_GetHitLocFromSurfName aus der ersten Kollision am Netz) braucht erst der Schaden (c1).
- Eine Karten-Entity mit Index 1022 oder 1023 wäre in KampfSpur nicht von ENTITYNUM_WORLD/NONE zu unterscheiden (die Spur meldet Figuren ab 1 << 20); bisher nur für `KampfAbprall::welt`, ohne Folgen für die Blaster.

### 18.11 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Kämpfe in Zwischensequenzen“ sagt jetzt, dass ein Geschoss an der Figur endet, die es trifft (mit Treffer-Effekt und Klang), auch an einer mit `SET_SOLID false`, nicht an einer versteckten bis `SET_SOLID true`; Schaden und Abwehr mit dem Schwert kommen noch nicht aus dem Spiel (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py` samt englischem Schlüssel). Keine neuen Texte im Programm (`gen_i18n.py` 7170 Texte, `gen_hilfe_orte.py` 472 Orte, beide ohne Unterschied).
- **Handbuchbilder:** keines zeigt md_dd/cin2b_sith, md_dd/cin2_jedi oder md_egg/cin3. Ändern kann sich ein Bild der Mission-Vorschau, in dem ein Kino-Geschoss eine Figur trifft (bis 1,2 s nach dem Treffer: flesh_impact; der Bolzen dahinter fehlt), und ein Bild mit Geschützen oder Laserfallen, wenn eine Figur dort SET_INVISIBLE true/false ohne SET_SOLID true hatte, SFB_NOTSOLID trägt oder unsichtbar mit SET_SOLID true im Strahl steht, oder wenn eine schauende Figur am Netz getroffen wird (18.6). Ein solches Bild ist nicht bekannt.
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_b2b/`, Fotos 2538 breit, nichts verkleinert, `BHED_KAMPF_FOTO_SKALA=1.0`, freie Kamera seitlich am Treffer, 16 ms je Foto, GIF in Zeitlupe 120 ms je Bild; vorher = derselbe Bau mit `BHED_KAMPF_B2B=0`): `b2bst_vorher.gif` (der Bolzen von st_door1 fliegt durch st_door2), `b2bst_nachher.gif` (er endet an st_door2 mit blaster/flesh_impact), `b2bst_vorher_nachher.gif`, Einzelbilder in `einzel/`.
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfFlugEnde::Treffer, KampfFlug::offen, KampfGetroffen, KampfFlugZiel, kampfGeschossFlug mit `getroffen`, kampfKoerperEffekt, kampfB2bAn), `src/kampf/kampf_flug.cpp`, `tests/kampf.cpp`, `include/bhed/ablauf.h` und `src/ablauf.cpp` (Ablauf::schussInhalt, Wesen::nodraw/schussLog), `gui/app_view3d_spiel.inc` (SchussSpurArt::inhalt, FallenWelt::figurInhalt, die Figurenschleife, figurNetzTreffer mit dem Blick zur Zeit der Spur, geschossSpurMitFiguren), `gui/app_view3d.cpp` (blickFolgenSpur leeren), `gui/app_internal.h` (App::blickFolgenSpur, geschossSpurMitFiguren, schussFlugRechnen), `gui/app_schuss.cpp`, `gui/selbsttest_kampf.inc` (Punkte 53-57, wandSchuss), Handbuchtexte szene/es/cs.
- **Ohne Schützen im Kinomodus** ändern sich nur die Figurenschleife der Geschütze und Fallen (contents, Blick) - mit Gegenprobe geschuetze, geschuetzanim, geschuetzbild.

### 18.12 Changelog (Teil b2b1)

- en: Mission preview: bolts in cutscenes now end at the figure they hit, as in the game. Where a blaster, battle droid or clone bolt hits a figure, it stops at the body in the game's server frame with the weapon's flesh impact and its sound (before: it flew through every figure to the wall) - also at a figure the script made non-solid with `SET_SOLID false`, which the game keeps hittable, but not at one the script hid with `SET_INVISIBLE` until `SET_SOLID true` makes it solid again. Turret bolts and laser traps follow the same rule now. Damage follows in a later step. Works with Movie Duels and OpenJK.
- de: Mission-Vorschau: Geschosse in Zwischensequenzen enden jetzt wie im Spiel an der Figur, die sie treffen. Trifft ein Blaster-, Kampfdroiden- oder Klon-Geschoss eine Figur, endet es im Serverbild des Spiels am Körper mit dem Treffer der Waffe und seinem Klang (vorher: es flog durch jede Figur bis zur Wand) – auch an einer Figur, die das Skript mit `SET_SOLID false` nicht fest gemacht hat und die das Spiel treffbar lässt, aber nicht an einer, die das Skript mit `SET_INVISIBLE` versteckt hat, bis `SET_SOLID true` sie wieder fest macht. Die Bolzen der Geschütze und die Laserfallen folgen jetzt derselben Regel. Der Schaden folgt in einem späteren Schritt. Für Movie Duels und OpenJK.
- zh: 任务预览:过场动画中的弹丸现在像游戏中一样在击中的角色处结束。爆能枪、战斗机器人或克隆人的弹丸击中角色时,会在游戏的服务器帧中于身体处停下,带着武器的命中效果和声音(之前:它穿过每个角色一直飞到墙上)——脚本用 `SET_SOLID false` 设为非实体的角色也会被击中,游戏中它仍可被击中;但脚本用 `SET_INVISIBLE` 隐藏的角色不会,直到 `SET_SOLID true` 使其重新成为实体。炮塔的弹丸和激光陷阱现在也遵循同样的规则。伤害将在之后的步骤中实现。适用于 Movie Duels 和 OpenJK。
- ja: ミッションプレビュー:カットシーンの弾が、ゲームと同じように当たったキャラクターのところで止まるようになりました。ブラスター、バトル・ドロイド、クローンの弾がキャラクターに当たると、ゲームのサーバーフレームで体に当たって止まり、武器の命中エフェクトと音が出ます(以前:どのキャラクターも突き抜けて壁まで飛んでいました)。スクリプトが `SET_SOLID false` で非ソリッドにしたキャラクターにも当たります(ゲームでも当たります)が、スクリプトが `SET_INVISIBLE` で隠したキャラクターには、`SET_SOLID true` で再びソリッドになるまで当たりません。タレットの弾とレーザートラップも同じ規則に従うようになりました。ダメージは後のステップで対応します。Movie Duels と OpenJK に対応。
- es: Vista previa de misión: los disparos en las escenas terminan ahora en la figura que alcanzan, como en el juego. Cuando un disparo de bláster, de droide de combate o de clon da en una figura, se detiene en su cuerpo en el fotograma de servidor del juego con el impacto del arma y su sonido (antes: atravesaba todas las figuras hasta la pared), también en una figura que el script hizo no sólida con `SET_SOLID false`, que el juego mantiene alcanzable, pero no en una que el script ocultó con `SET_INVISIBLE` hasta que `SET_SOLID true` la vuelva sólida. Los disparos de las torretas y las trampas láser siguen ahora la misma regla. El daño llegará en un paso posterior. Para Movie Duels y OpenJK.
- cs: Náhled mise: střely ve filmových scénách teď končí jako ve hře u postavy, kterou zasáhnou. Když střela blasteru, bitevního droida nebo klona zasáhne postavu, zastaví se ve snímku serveru hry na jejím těle s dopadem zbraně a jeho zvukem (dříve: proletěla každou postavou až ke zdi), i u postavy, kterou skript udělal nepevnou pomocí `SET_SOLID false` a kterou hra nechává zasažitelnou, ale ne u postavy, kterou skript schoval pomocí `SET_INVISIBLE`, dokud ji `SET_SOLID true` znovu neudělá pevnou. Střely věží a laserové pasti se teď řídí stejným pravidlem. Poškození přijde v pozdějším kroku. Pro Movie Duels i OpenJK.

### 18.13 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | 209 OK, 0 FEHLER (6 neue Prüfungen) |
| Selbsttest `kampf` nur b2b1 (`BHED_KAMPF_NUR_B2B=1`) | grün 6 OK, 0 FEHLER (Direct3D 11: 5 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber); rot (`BHED_KAMPF_B2B=0`) 2 OK, 4 FEHLER (die zwei Standardzeilen) |
| Selbsttest `kampf` Zählung (`BHED_KAMPF_B2B_ZAEHLEN=1`, `b2b_liste.txt`) | 17 Szenen, 393 Flüge, 8 am Körper in 4 Szenen (18.3; Lauf k2 vor der Pause, der Code der Zählung ist seitdem derselbe) |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 66 OK, 0 FEHLER (b2a: 62; dazu KAMPF 54-57) |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 65 OK, 0 FEHLER (ohne die Zeile zum Direct3D-12-Abgeber) |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 101 OK, 1 FEHLER - die bekannte Zeitprüfung academy1_intro „Filmdurchgang ohne längere Bilder“ unter Last |
| Selbsttest `teil13c` | 8 OK, 0 FEHLER |
| Selbsttest `teil13c` mit `BHED_TEIL13C_NUR=efxvorrat` | 7 OK, 0 FEHLER |
| Selbsttest `geschuetze` (die gemeinsame Figurenschleife: contents, Blick zur Zeit der Spur) | 14 OK, 0 FEHLER |
| Selbsttest `geschuetzanim` | 5 OK, 0 FEHLER |
| Selbsttest `geschuetze` mit `BHED_GESCHUETZ_BILD=1` (Bild der Geschütze) | 3 OK, 0 FEHLER |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied (7170 Texte, 472 Orte) |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 (4:48 min) |

Alle Läufe auf karte1 = 7965a9c13 mit b2b1 (Bau e1 ALL_BUILD, derselbe Baum wie die Themen-Commits). Die Geschütze bleiben in ihren drei Gruppen grün: die neue Regel der contents und der Blick zur Zeit der Spur ändern dort nichts Geprüftes.


## 19. KAMPF c1 (23.11.2026): der Schaden der Kampf-Geschosse

Zweig `p_kampf_a` (auf b2b1), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `c1_*`). Zuschnitt b2b1 -> c1 -> b3 -> c2 (b2b_plan.md); main hat entschieden: c1 über den vorhandenen Fixpunkt von `hurtTodeBerechnen`, eine Quelle für Zeichnung und Schaden, keine zweite Kopplung wie in gui/app_saber.cpp.

### 19.1 Was die Vorschau bis dahin tat (b2b1)

- Ein Kampf-Geschoss endete an der Figur, die es traf (EV_MISSILE_HIT, CG_MissileHitPlayer), aber ohne G_Damage: keine Lebenspunkte, kein Schmerz, kein Tod, kein Rückstoß.
- Ein Toter feuerte weiter: die Eingaben von `kampfPlaeneRechnen` (src/kampfszene.cpp) endeten nur, wenn die Figur entfernt war (`removed`), nicht beim Tod - das galt für alle Pläne (Schützen, Schwertkämpfer der Stufen 1 und 2, Kräfte).
- Eine Schmerzanimation aus G_Damage (Geschütze seit rc608) erreichte den Plan der Figur nicht so, wie sie im Spiel am Oberkörper steht: mit SETANIM_BOTH bekam der Oberkörper keinen Timer (der Plan sah keine Skriptanimation), mit der Universal directional pain von Movie Duels galt der Timer für die ganze Animation statt `torsoAnimTimer = 400`.

### 19.2 Quellen

| Stelle | OpenJK | Movie Duels 9 |
|---|---|---|
| G_MissileImpacted: G_Damage( other, ent, ent->owner, velocity, impact_pos, damage, dflags, methodOfDeath, hitLoc ) | g_missile.cpp:501-633 (G_Damage :540-542) | :2073-2297 (G_Damage :2118) |
| velocity = EvaluateTrajectoryDelta, Länge 0: (0, 0, 1) | g_missile.cpp:511-515 | :2086-2091 |
| G_RunMissile: trHitLoc aus G2CollisionMap (G2_FRONTFACE, hitEnt->health), G_GetHitLocFromSurfName | g_missile.cpp:1392-1410 | :3670-3695 |
| G_Damage: knockback 0, wenn ein NPC dasselbe Team trifft | g_combat.cpp:6017-6023 | :9521-9528 |
| G_Damage "//two clients": Gegner, Verbündeter, der leere else-Zweig | g_combat.cpp:6526-6660 | :10220-10410 |
| G_LocationDamage (g_gundismemberment Vorgabe 1), nur g_standard_humanoid ohne NPC_IsNotDismemberable | - | g_combat.cpp:7903-8035, :10041-10054, g_main.cpp:949, NPC_IsNotDismemberable :8694-8727 |
| GEntity_PainFunc -> NPC_Pain: "hit by a teammate" spielt die Schmerzanimation (NPC_ChoosePainAnimation) | NPC_reactions.cpp:408-560 | NPC_reactions.cpp:463 ff. |
| "Universal directional pain animation": Sperren, painCooldownTime, Q_irand(0, 3), G_Knockdown in der Hocke, G_PickPainAnim, torsoAnimTimer = 400 | - | g_missile.cpp:2121-2173 |
| G_PickPainAnim (HL_NONE: G_GetHitLocation) | - | g_combat.cpp:1893-1960 |
| WP_DoingForcedAnimationForForcePowers | - | wp_saber.cpp:49399-49414 |
| NPC_Think: health <= 0 -> DeadThink, kein NPC_ExecuteBState (kein WeaponThink) | NPC.cpp:2392-2403 | :2853-2864 |
| ClientEvents EV_FIRE_WEAPON: PM_PainAnim( torsoAnim ) -> cancel_firing | - (feuert) | g_active.cpp:2424-2479 |

### 19.3 Ansatz

- **Eine Quelle** (gui/app_schuss.cpp `kampfTrefferSammeln`): die Treffer kommen aus DENSELBEN Flügen, die die Ansicht zeichnet (`flugBei`, der Speicher je Figur und Plan). EV_MISSILE_HIT an einer Figur und EV_MISSILE_MISS an einer Entity (nicht Welt) werden je Serverbild zu einem `KampfTreffer` (damage, dflags, methodOfDeath, impact_pos, die Bahn nach dem letzten Abprall als velocity, die erste G2-Kollision der Spur).
- **Der Fixpunkt** (gui/app_view3d.cpp `hurtTodeBerechnen`): die Treffer laufen in der 50-ms-Schleife neben den Geschützen (G_RunFrame) - G_Damage über `gDamage` mit einem Client als Angreifer (`KampfAngriff`): knockback 0 unter einem Team, der Zweig "//two clients" (`kampfTeamRegel`), in Movie Duels G_LocationDamage (`kampfOrtSchaden`), der Trefferort aus der G2-Kollision (`geschuetzTrefferOrt`, nur wenn hitEnt->health), Tod -> `AblaufWelt::HurtTod` (Leiche, deathscript, die Szene zeigt den Tod), sonst GEntity_PainFunc (NPC_Pain wie bei den Geschützen). Was daraus folgt (Schmerz, Tod, Stoß), gilt wie bei den Geschützen im nächsten Aufbau (prepareScene, "bis die Liste gleich bleibt"); die neuen Pläne geben neue Flüge, die neuen Flüge neue Treffer.
- **Universal directional pain** (Movie Duels, g_missile.cpp:2121-2173): die Sperren an den Animationen des Getroffenen wörtlich aus der Scheibe (`kampfMdTrefferSchmerzGesperrt`: PM_PainAnim, BG_InDeathAnim, PM_InKataAnim, PM_InKnockDown, PM_SaberInMassiveBounce, WP_DoingForcedAnimationForForcePowers - neu geschnitten), painCooldownTime, Q_irand(0, 3), in der Hocke G_Knockdown (nicht nachgebildet, gezählt), sonst G_PickPainAnim mit torsoAnimTimer = 400 (SETANIM_LEGS bei PM_InCartwheel). Die Lage von Beinen und Oberkörper: die Schmerzen dieses Durchgangs, sonst die Szene kurz vor dem Treffer ohne die Schmerzen des vorigen Durchgangs.
- **Der Schmerz im Plan** (src/scene.cpp, `ActorStep::schmerz`): NPC_SetAnim mit SETANIM_FLAG_HOLD setzt auch bei SETANIM_BOTH den Timer des Oberkörpers, die Universal directional pain danach 400 ms - so sieht `kampfPlaeneRechnen` den Schmerz als Skriptanimation des Oberkörpers (torsoSkript), und der Plan entscheidet wörtlich (ClientEvents MD: PM_PainAnim -> cancel_firing). Das Bild ändert sich dadurch nicht (der Oberkörper folgt den Beinen, die dieselbe Animation spielen).
- **Tote denken nicht mehr** (src/kampfszene.cpp): die Eingaben eines Plans enden im ersten Denkbild nach dem Tod (`Actor::getoetetMs`) - NPC_Think ruft dann DeadThink statt NPC_ExecuteBState. Das gilt für jeden Plan (Schützen, Schwertkämpfer, Kräfte) und jeden Tod (Skript-kill, trigger_hurt, Geschütz, Kampf-Geschoss).
- `BHED_KAMPF_C1=0`: wie b2b1 (Rot) - kein Schaden aus Kampf-Geschossen, Tote denken weiter, der Schmerz ohne Timer am Oberkörper.
- **Die Folgen nach der Spur** (`kKampfNachTrefferMs`, bhed/kampf.h): G_RunFrame lässt die Figuren vor den Geschossen denken - die Spur des Serverbilds T sieht die Figur nach ihrem Denken in T, aber vor dem G_Damage dieses Bilds. Die Schmerzanimation und der Tod aus einem Treffer in T stehen darum in der Szene ab T + 0,01 ms (im Bild nicht zu sehen). Ohne das sah die Spur von T schon die Folgen ihres eigenen Treffers (die Todeslage der Figur, die Drehanimation endet mit dem Tod ...), traf nicht mehr, und der Fixpunkt pendelte zwischen Treffer und Fehlschuss (gefunden am Fall KAMPF 60: Tod in einem Durchgang, kein Tod im nächsten).
- **Die Todeslage** (`SzenenHilfe::kampfTodLage`, `TodLage::trefferOrt`): player_die bekommt aus G_Damage pos1 = impact_pos, hitLoc und damage - G_PickDeathAnim nimmt den hitLoc des Treffers, nicht den aus dem Punkt (G_GetHitLocation nur bei HL_NONE).

### 19.4 Was die Quelle tut (Unit-Test `kampf`, schadenProbe, beide Regelwerke)

- Zwei NPCs in TEAM_ENEMY: der leere else-Zweig (health bleibt), knockback 0; ein Klon trifft einen Droiden: Gegner, mit Rückstoß.
- Ein NPC trifft den Spieler im selben Team aus Versehen: kein Schaden, mit ihm als Feind (attacker->enemy == targ) schon; der Spieler in TEAM_FREE nimmt Schaden („evil player hit“).
- Zwei verbündete NPCs (TEAM_PLAYER): OpenJK zieht ab, Movie Duels nicht; Splash unter Verbündeten nimmt nichts (OpenJK); TEAM_SOLO ist in Movie Duels immer Gegner.
- G_LocationDamage: Kopf 1,8, Bein 0,8, Fuß 0,7, Brust von vorn 1,2; NPC_IsNotDismemberable (Superkampfdroide, Droideka ja, Sturmtruppler nein).
- Die Sperren der Universal directional pain aus der Scheibe (Schmerz am Oberkörper, Niederwurf, Rage, Tod - nicht die Grundhaltung); PM_CrouchAnim, PM_InCartwheel.
- Der Flug merkt die erste G2-Kollision am Treffer.
- 225 OK, 0 FEHLER (16 neue Prüfungen).

### 19.5 Rot/Grün im Selbsttest `kampf` (Punkte 58 bis 63)

Rot ist derselbe Bau mit `BHED_KAMPF_C1=0` (b2b1). Nur diese Punkte: `BHED_KAMPF_NUR_C1=1` (KAMPF 64, die Zählung, nur mit `BHED_KAMPF_C1_ZAEHLEN=1`).

| Prüfung | Rot | Grün |
|---|---|---|
| KAMPF 58: st_door1 trifft st_door2 (md_dd/cin2b_sith, Movie Duels, beide TEAM_ENEMY) im Serverbild 4250 - G_Damage zwischen zwei Clients desselben Teams: take 9 (damage 35, Trefferort 14 am Netz: 0,25), Lebenspunkte bleiben 40 (der leere else-Zweig), knockback 0; NPC_Pain spielt BOTH_PAIN9 (ab 4250,01, als Schritt der Figur), damit sperrt PM_PainAnim die Universal directional pain; der gezeichnete Flug ist derselbe | FEHLER: kein Schaden | OK |
| KAMPF 59: der Schmerz erreicht den Plan des Schützen st_door2 - sein Plan beginnt im Denkbild 4400 (dem ersten mit Feuern) mit BOTH_PAIN9 am Oberkörper und dem Timer 350 (bis 4750); geschossen wird trotzdem bei 4400, weil PM_Weapon die Schussanimation mit SETANIM_FLAG_OVERRIDE setzt, bevor ClientEvents nach PM_PainAnim fragt (bg_pmove.cpp:32639 MD) | FEHLER | OK |
| KAMPF 60: der Tod - st_door2 mit SET_PLAYER_TEAM TEAM_PLAYER und SET_HEALTH 1 stirbt am ersten Treffer von st_door1 („on opposite team“), getötet bei 4250 (+0,01), im Ablauf (Leiche, deathscript), danach kein Stück seines Plans mehr (DeadThink) | FEHLER: kein Schaden | OK |
| KAMPF 61: unter OpenJK - st_door2 trifft st_door4 (dasselbe Team: Lebenspunkte bleiben, NPC_Pain) und den Spieler (Gegner: 100 -> 94), keine Universal directional pain | FEHLER | OK |
| KAMPF 62: Gegner - cl2 (Klon, TEAM_PLAYER) trifft bd2 (Superkampfdroide, TEAM_ENEMY) in md_egg/cin3_jedi: take 35, Lebenspunkte 1000 -> 965, NPC_Pain BOTH_PAIN2; der Droide ist nicht zerlegbar (kein G_LocationDamage) | FEHLER | OK |
| KAMPF 63: Spulen und Springen - nach Sprüngen auf 9000, 2000, 4300, 0 und Abspielen dieselben Treffer, derselbe Schaden und dieselben gezeichneten Flüge | FEHLER: keine Treffer | OK |
| Summe (nur c1) | 2 OK, 6 FEHLER (die zwei Standardzeilen) | 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber) |

### 19.6 Zählung (KAMPF 64)

`BHED_KAMPF_NUR_C1=1 BHED_KAMPF_C1_ZAEHLEN=1 BHED_KAMPF_C1_LISTE=c1_liste_alle.txt` (die 86 Szenen aus b1b_liste.txt und die 17 aus b2b_liste.txt, md_dd/cin2b_sith steht in beiden): 103 Szenen, 18 Treffer, 0 Tote, 14 mit Schmerz, 0-mal G_Knockdown in der Hocke, 0 mit Teil b3 offen; 4 Figuren mit Plan sterben (bd50 in md_sn/end_jedi und end_jedi2, je zweimal gezählt), danach 0 Stücke. Mit `BHED_KAMPF_C1=0` ebenfalls 0 Stücke nach dem Tod: in den Szenen des Spiels endet kein Plan erst nach dem Tod - das Weiterfeuern eines Toten zeigt nur KAMPF 60.

| Szene | Treffer (Abschuss -> Serverbild) |
|---|---|
| md_dd/cin2b_sith | st_door1 -> st_door2 bei 4250, 4950, 5650, 6350: take 9/19/9/9, Lebenspunkte bleiben 40 (TEAM_ENEMY), je NPC_Pain BOTH_PAIN9 |
| md_dd/cin2_jedi | st_door1 -> st_door2 bei 18600 und 20300: take 0 (st_door2 hat SET_INVINCIBLE true: FL_GODMODE, G_Damage endet vor dem Schaden), bei 20300 die Universal directional pain BOTH_PAIN9 („auch im Gottmodus“); st_door2 -> Entity #134 bei 20650 (keine Entity, die Schaden nimmt) |
| md_egg/cin3_jedi, cin3_sith | cl2 -> bd2 bei 10650: take 35, Lebenspunkte 1000 -> 965, NPC_Pain BOTH_PAIN2 |
| die übrigen 98 | keine Treffer an Figuren |

### 19.7 Drei Funde unterwegs (alle behoben)

- **Der Fixpunkt pendelte** (gefunden an KAMPF 60): Die Spur des Serverbilds T sah die Figur mit den Folgen ihres eigenen Treffers (Tod in T: Todeslage, die Drehanimation endet mit dem Tod) - im nächsten Durchgang kein Treffer, im übernächsten wieder einer; nach drei Durchgängen blieb ein Stand, in dem der Tod im Ablauf stand, aber nicht in der Szene. Behoben mit `kKampfNachTrefferMs` (19.3).
- **Schmerz ohne Tod löste keinen neuen Aufbau aus:** die Bedingung des Fixpunkts fragte nur nach Toden, Brüchen, Benutzungen und Würfen; ein Treffer, der nur Schmerz oder Rückstoß gab, stand in `App::schmerzen`, aber nicht in der Szene (bis ein späterer Aufbau aus anderem Grund kam). Jetzt auch dann (mit `BHED_KAMPF_C1=0` wie vorher). Das gilt auch für die Geschütze (rc608) - deren Gegenproben bleiben grün.
- **Der erste Denkplan nahm eine laufende Oberkörperanimation nicht:** `kampfPlaeneRechnen` gab ein Skript-/Schmerz-Oberteil nur im Denkbild nach dem Setzen in den Plan; beginnt der Plan erst später (st_door2 feuert ab 4400, getroffen bei 4250), fehlte sie (ps.torsoAnim und torsoAnimTimer stehen im Spiel schon). Jetzt im ersten Denkbild des Plans auch eine laufende.

### 19.8 Beide Regelwerke

Der Zweig "//two clients" ist in beiden fast gleich - bis auf die Verbündeten: OpenJK zieht einem NPC in TEAM_PLAYER, den ein anderer NPC in TEAM_PLAYER trifft, die Lebenspunkte ab ("else if ( targTeam == TEAM_PLAYER )", g_combat.cpp:6588 OJ), Movie Duels nur, wenn der Spieler beteiligt ist (:10305-10306 MD); TEAM_SOLO ist in Movie Duels immer Gegner. G_LocationDamage (Höhe und Seite am Kasten, g_gundismemberment ab Werk 1) und die Universal directional pain gibt es nur in Movie Duels. Den Schaden selbst bestimmt der Schuss (KampfSchuss::schaden aus WP_FireBlaster usw., Teil b1, je g_spskill).

### 19.9 Offen nach c1

- **Teil b3:** die Abwehr mit dem Schwert und die Rüstung (Movie Duels: Beskar, Boba) - solche Treffer rechnen keinen Schaden (`KampfFlug::offen`).
- **G_Knockdown** in der Hocke (Universal directional pain) ist nicht nachgebildet, nur gezählt (KAMPF 64) - auch nicht bei den Geschützen.
- **Die Gun-Dismemberment** von Movie Duels (gun_shot in G_Damage, G_DoGunDismemberment in player_die: Kopf, Arme beim tödlichen Schuss) - die Vorschau zerlegt keine Figuren (auch nicht mit dem Schwert).
- **NPC_Pain:** BSET_PAIN/BSET_FLEE (painscript, fleescript) laufen nicht; ein Treffer aus dem eigenen Team ruft in der Hälfte der Fälle EV_FFWARN statt des Schmerzlauts (G_AddVoiceEvent) - die Vorschau spielt immer den Schmerzlaut. G_FriendlyFireReaction (Gottmodus) und G_SetEnemy (attacker->enemy) gibt es ohne Kampf-KI nicht; `attacker->enemy` ist im Kinomodus keiner.
- **FP_RAGE / FP_PROTECT** des Getroffenen (Schaden geteilt, Rage unsterblich) - die Pläne der Stufe a kennen die Rage, G_Damage fragt sie noch nicht.
- **Eine Leiche**, die ein Geschoss trifft (player_die mit PM_DEAD: zuckt), nimmt keinen Schaden (wie bei den Geschützen).
- **Die Geschütze** (rc608) haben dieselben Lücken an derselben Stelle: kein G_LocationDamage (MD), die Bedingungen der Universal directional pain unvollständig (ohne PM_PainAnim & Co., der Cooldown nur mit Animation, der Wurf erst nach der Hocke) - Befund an main, nicht geändert.
- Die Kopplung der Schwertkämpfer (gui/app_saber.cpp) kann nach dem Aufbau einen neuen Plan veröffentlichen; dann rechnet die Zeichnung die Flüge neu - trifft ein Bolzen dann einen Schwertkämpfer anders, sieht man das Bild der neuen Flüge, der Schaden bleibt der des Aufbaus (in keiner der 17 Szenen mit Schützen steht ein Schwertkämpfer im Weg).

### 19.10 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Kämpfe in Zwischensequenzen“ sagt jetzt, dass ein Treffer den Schaden des Spiels anrichtet (Team, Lebenspunkte, Zucken, Tod mit Todesanimation, Leiche und Todesskript) und eine tote Figur nicht weiter kämpft und feuert; Lichtschwerter wehren Geschosse noch nicht ab (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py` samt englischem Schlüssel). Keine neuen Texte im Programm.
- **Handbuchbilder:** keines zeigt md_dd/cin2(b), md_egg/cin3 oder md_sn/end_jedi. Ändern kann sich ein Bild der Mission-Vorschau, in dem ein Kino-Geschoss eine Figur trifft (bis zum Ende ihrer Schmerzanimation; ein Tod) oder eine Figur mit Plan stirbt (danach kein Zug mehr). Ein solches Bild ist nicht bekannt.
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_c1/`, Fotos 2538 breit, nichts verkleinert, freie Kamera seitlich an st_door2, 40 ms je Foto ab 100 ms vor dem Treffer, GIF 120 ms je Bild; vorher = derselbe Bau mit `BHED_KAMPF_C1=0`): `c1st_vorher.gif` (der Bolzen endet an st_door2, nichts geschieht), `c1st_nachher.gif` (st_door2 zuckt mit BOTH_PAIN9), `c1st_vorher_nachher.gif`, Einzelbilder in `einzel/`.
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfSpur/KampfFlug::flaeche, g2Punkt; kampfTeamRegel, kampfOrtSchaden, kampfNichtZerlegbar, kampfMdTrefferSchmerzGesperrt, kampfMdHockAnim/RadAnim, kKampfNachTrefferMs, kampfC1An), `include/bhed/scene.h` (SchmerzAufruf::nurBeine, ActorStep::schmerz, SzenenHilfe::kampfTodLage), `include/bhed/todesanim.h` und `src/todesanim.cpp` (TodLage::trefferOrt), `src/kampf/kampf_flug.cpp`, `kampf_intern.h`, `kampf_md.cpp`, `kampf_md_liste.txt` und `kampf_md_scheibe.inc` (neu geschnitten: WP_DoingForcedAnimationForForcePowers), `src/kampfszene.cpp` (DeadThink, die laufende Oberkörperanimation im ersten Denkbild), `src/scene.cpp` (Schmerz-Timer, Tod ab T + 0,01 ms, Todeslage), `gui/app_internal.h` (App::KampfSchaden, KampfTreffer, kampfTrefferSammeln), `gui/app_schuss.cpp`, `gui/app_view3d.cpp` (hurtTodeBerechnen, die Bedingung des Fixpunkts, kampfTodLage), `gui/selbsttest_kampf.inc` (Punkte 58-64), `tests/kampf.cpp`, Handbuchtexte szene/es/cs.

### 19.11 Changelog (Teil c1)

- en: Mission preview: bolts in cutscenes now do the game's damage. A blaster, battle droid or clone bolt that hits a figure runs the game's damage with the shooter as attacker: a figure on the shooter's own team only flinches, an opponent loses health, flinches or dies with death animation, corpse and death script, and a figure that died stops fighting and firing (before: bolts did no damage, and dead figures kept firing). Lightsabers do not block bolts yet. Works with Movie Duels and OpenJK.
- de: Mission-Vorschau: Geschosse in Zwischensequenzen richten jetzt den Schaden des Spiels an. Trifft ein Blaster-, Kampfdroiden- oder Klon-Geschoss eine Figur, rechnet die Vorschau den Schaden des Spiels mit dem Schützen als Angreifer: Eine Figur aus seinem Team zuckt nur, ein Gegner verliert Lebenspunkte, zuckt oder stirbt mit Todesanimation, Leiche und Todesskript, und eine tote Figur kämpft und feuert nicht weiter (vorher: Geschosse richteten keinen Schaden an, und Tote feuerten weiter). Lichtschwerter wehren Geschosse noch nicht ab. Für Movie Duels und OpenJK.
- zh: 任务预览:过场动画中的弹丸现在会造成游戏中的伤害。爆能枪、战斗机器人或克隆人的弹丸击中角色时,预览以射手为攻击者计算游戏中的伤害:射手同队的角色只会抽搐,对手会失去生命值、抽搐或死亡,并有死亡动画、尸体和死亡脚本,死去的角色不再战斗和射击(之前:弹丸不造成伤害,死去的角色继续射击)。光剑尚不能挡开弹丸。适用于 Movie Duels 和 OpenJK。
- ja: ミッションプレビュー:カットシーンの弾がゲームと同じダメージを与えるようになりました。ブラスター、バトル・ドロイド、クローンの弾がキャラクターに当たると、射手を攻撃者としてゲームのダメージを計算します。射手と同じチームのキャラクターはひるむだけで、敵は体力を失い、ひるむか、死亡アニメーション・死体・デススクリプトとともに死にます。死んだキャラクターはそれ以上戦わず、撃ちません(以前:弾はダメージを与えず、死んだキャラクターも撃ち続けていました)。ライトセーバーはまだ弾を防ぎません。Movie Duels と OpenJK に対応。
- es: Vista previa de misión: los disparos en las escenas causan ahora el daño del juego. Cuando un disparo de bláster, de droide de combate o de clon da en una figura, la vista previa calcula el daño del juego con el tirador como atacante: una figura de su mismo equipo solo se estremece, un adversario pierde salud, se estremece o muere con animación de muerte, cadáver y script de muerte, y una figura muerta deja de luchar y de disparar (antes: los disparos no causaban daño y los muertos seguían disparando). Los sables de luz aún no desvían los disparos. Para Movie Duels y OpenJK.
- cs: Náhled mise: střely ve filmových scénách teď způsobují poškození jako ve hře. Když střela blasteru, bitevního droida nebo klona zasáhne postavu, náhled spočítá poškození ze hry se střelcem jako útočníkem: postava z jeho týmu se jen škubne, protivník ztratí zdraví, škubne sebou nebo zemře s animací smrti, mrtvolou a skriptem smrti a mrtvá postava přestane bojovat i střílet (dříve: střely nezpůsobovaly poškození a mrtví stříleli dál). Světelné meče zatím střely neodrážejí. Pro Movie Duels i OpenJK.

### 19.12 Gegenproben, Lints, ctest

| Lauf | Ergebnis |
|---|---|
| Unit-Test `kampf` | 225 OK, 0 FEHLER (16 neue Prüfungen) |
| Selbsttest `kampf` nur c1 (`BHED_KAMPF_NUR_C1=1`) | grün 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER); rot (`BHED_KAMPF_C1=0`) 2 OK, 6 FEHLER (die zwei Standardzeilen) |
| Selbsttest `kampf` Zählung (`BHED_KAMPF_C1_ZAEHLEN=1`, 103 Szenen) | grün: 18 Treffer, 14 mit Schmerz, 0 Tote, 0 G_Knockdown, 0 Teil b3; 4 Figuren mit Plan sterben, 0 Stücke danach; rot (die beiden Szenen mit Tod) ebenso 0 Stücke danach |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 72 OK, 0 FEHLER (b2b1: 66; dazu KAMPF 58-63) |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 71 OK, 0 FEHLER |
| Selbsttest `missionsbau` | 97 OK, 0 FEHLER |
| Selbsttest `spulen` | 16 OK, 0 FEHLER |
| Selbsttest `zeitleiste1` | 102 OK, 0 FEHLER (die Zeitprüfung academy1_intro war diesmal grün) |
| Selbsttest `teil13c` | 8 OK, 0 FEHLER |
| Selbsttest `teil13c` mit `BHED_TEIL13C_NUR=efxvorrat` | 7 OK, 0 FEHLER |
| Selbsttest `geschuetze` (der Fixpunkt baut jetzt auch bei Schmerz ohne Tod neu auf) | 14 OK, 0 FEHLER |
| Selbsttest `geschuetzanim` | 5 OK, 0 FEHLER |
| Selbsttest `geschuetze` mit `BHED_GESCHUETZ_BILD=1` | 3 OK, 0 FEHLER |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied (keine neuen Texte) |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 (4:19 min) |

Alle Läufe auf karte1 = d4eca474a mit c1 (Bau e2 ALL_BUILD, derselbe Baum wie die Themen-Commits).

## 20. KAMPF c2 (23.-27.11.2026): Schwerttreffer am Körper

Zweig `p_kampf_a` (auf c1 = karte1 6bb18fc73), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `c2_*`). Entscheidung von main: Teil b3 (Abwehr mit dem Schwert, Rüstung) zurückgestellt; c2 = WP_SaberDamageTrace bis G_Damage, Schmerz, Tod und Todesanimation mit Trefferort, für OpenJK und Movie Duels. Eine Quelle für Zeichnung und Schaden (die Klingen, die die Vorschau zeichnet), der Schaden über den Fixpunkt von `hurtTodeBerechnen` und den Schadenweg von c1, keine zweite Kopplung. Nicht in c2: das Abtrennen von Gliedmaßen.

**Was belegt ist (27.11.):** Gebaut ist c2 für beide Regelwerke (Scheibe OpenJK und Movie Duels, Unit-Test für beide). **Belegt im laufenden Programm ist nur OpenJK auf den Daten von Jedi Academy** (Steam „Jedi Academy\GameData\base“, Einstellungen `rest613\behaved_jaorig.cfg`): die Punkte KAMPF 73-78 an einer eigenen Szene, die Zählung über die JKA-Zwischensequenzen und die Gegenproben auf JKA. Die Movie-Duels-Daten änderten sich während der Arbeit (20.7); shank am 27.11.: „lass das mit dem MD style erstmal nur JKA“. Die Punkte KAMPF 66-72 (Movie-Duels-Szenen), die Zählung über die 103 MD-Szenen und die MD-Gegenproben sind **offen**, bis shank MD wieder freigibt; die Vorab-Zählung auf den alten Daten (20.6) ist keine Abnahme.

### 20.1 Was die Vorschau bis dahin tat (Stufe 2 Teil A, c1)

- Die Klingen der Kämpfer liefen durch die Körper: WP_SaberDamageForTrace sah nur die Kästen der Schwerter (Teil A: Klinge an Klinge). Kein Schaden, kein Treffereffekt, kein Trefferklang, kein Schmerz, kein Tod.
- Die eigene Kopplung in gui/app_saber.cpp: der Speicher der Schwerter rechnete erst beim Zeichnen; ein Kontakt (Stufe 2) veröffentlichte danach einen neuen Plan (`kampfVeroeffentlichen`), der Aufbau sah ihn erst beim nächsten Mal (Befund KAMPF7).

### 20.2 Quellen

| Stelle | OpenJK | Movie Duels 9 |
|---|---|---|
| WP_SaberDamageTrace (Klinge je Serverbild: baseDamage, Spuren, Anwenden) | wp_saber.cpp:4499 ff. | :8312 ff. (klassisch, g_SerenityJediEngineMode 0, g_main.cpp:929) |
| WP_SaberDamageForTrace: Zweig `hitEnt->takedamage` (G2-Kollision, WP_SaberDamageEffects, WP_SaberDamageAdd) | wp_saber.cpp:2447, :2803 | :5410, :5791 |
| WP_SaberDamageEffects (G_GetHitLocFromSurfName, G_Dismemberable mit Q_flrand, G_PlayEffect hitPersonEffect) | wp_saber.cpp:2071 | :4626 |
| WP_SaberDamageAdd | wp_saber.cpp:1713 | :4298 |
| WP_SaberApplyDamage -> G_Damage( victim, inflictor, ent, dmgDir, dmgSpot, damage, dFlags, MOD_SABER, hitDismemberLoc ) | wp_saber.cpp:1326, G_Damage :1647, Aufruf :5756 | WP_SaberApplyDamageJKA :2873, G_Damage :3235, Aufruf :9697 |
| WP_SaberHitSound | wp_saber.cpp:718, Aufruf :5764 | :2042, Aufruf :9707 |
| G_GetHitLocFromSurfName, G_Dismemberable | g_combat.cpp:877, :2234 | :1253, :3128 |
| g_saberRealisticCombat ("g_saberMoreRealistic") | g_main.cpp:663 ("0") | :836 ("1": jeder Treffer DAMAGE_DISMEMBER, keine Kappung) |
| G_Damage mit MOD_SABER: ATST/MARK1 höchstens 5, DAMAGE_NO_DAMAGE, Hazard trooper /10, Gottmodus | g_combat.cpp:5581-5592, :5645-5648, :5700-5707, :6064-6075 | :9085 ff., :9586-9597 |
| player_die: das Schwert bleibt in der Hand bei einem Schwerttod an Hand, Brust rechts, Arm rechts, Rücken links | g_combat.cpp:3887-3893 | :5685-5692 (JK2 :3438-3440 nur HL_HAND_RT) |
| SV_ClipMoveToEntities: allsolid/startsolid geben trace.entityNum | sv_world.cpp:694-711 | :731-748 |

### 20.3 Ansatz

- **Eine Quelle** (gui/app_saber.cpp `rechneBis`, src/saberkontakt.cpp): je Serverbild und Klinge eines Kämpfers rechnet die Scheibe den Anfang von WP_SaberDamageTrace (`klingeAnfang`: baseDamage, baseDFlags, die frühen Rücksprünge), dann laufen die Spuren mit den Körpern (`schussSpur` mit dem Rückruf `schwertKoerperSpur`: Kasten und Ghoul2-Netz, G2_COLLIDE, traceLod 10, MASK_SHOT | CONTENTS_LIGHTSABER), und für jede Spur, die einen Körper trifft, der Zweig `takedamage` von WP_SaberDamageForTrace wörtlich (WP_SaberDamageEffects, WP_SaberDamageAdd); danach WP_SaberApplyDamage (Movie Duels: WP_SaberApplyDamageJKA) und WP_SaberHitSound (`klingeFertig` -> `KampfFigur::klinge`). Was die Klinge anrichtet (`KampfKlingeTreffer`: G_Damage-Aufträge, Effekte, Klänge), steht im Speicher der Schwerter je Serverbild - die Ansicht zeichnet daraus die Effekte (`saberEffekteBei`) und spielt die Klänge (`saberTonEreignisse`).
- **Ein Weg** (gui/app_view3d.cpp `hurtTodeBerechnen`): kann eine Klinge eines Kämpfers einen Körper oder die Klinge eines anderen Kämpfers erreichen (`saberKoerperErreichbar`, Vorprüfung nach dem Abstand; sonst gibt es weder Treffer noch Kontakte), rechnet der Aufbau den Speicher der Schwerter bis zum Ende. Dann stehen die Kontakte (Stufe 2, neue Pläne) und die Treffer nach dem Aufbau fest, und die G_Damage-Aufträge der Klingen laufen in der 50-ms-Schleife des Fixpunkts vor den Geschossen (G_RunFrame: die Figuren denken vor den Geschossen) - mit der Teamregel, G_LocationDamage (Movie Duels), Tod (`AblaufWelt::HurtTod`) und GEntity_PainFunc wie bei c1. Die Folgen gelten ab T + `kKampfNachTrefferMs` (die Klingen des Serverbilds T sehen die Figur vor ihrem G_Damage); was sich ändert, baut prepareScene neu (bis die Liste gleich bleibt).
- **Die Opfer** (`kampfOpferBei`, gui/app_view3d_geschuetz.inc): Klasse, Team, Waffe, Lebenspunkte, dismemberProb* aus der .npc, der Rumpf (Bolzen "thoracic", renderInfo.torsoPoint/torsoAngles), die Bolzen für G_GetHitLocFromSurfName (Knie, Hände, Füße aus der Pose der Vorschau), die Flächennamen der G2-Kollisionen (G2API_GetSurfaceName).
- **Die Werte der .sab** (WP_SaberParseParms): hitSound1-3, hit2Sound1-3, hitPersonEffect(2), hitOtherEffect(2), damageScale(2), knockbackScale(2), noIdleEffect(2), noDismemberment(2), noClashFlare(2), brokenSaber1.
- **G_Damage** (`gDamage`, Art Schwert): MOD_SABER an ATST/MARK1 höchstens 5, DAMAGE_NO_DAMAGE nimmt nichts, ruft aber den Schmerz, Hazard trooper /10, Galak /4, DAMAGE_NO_KILL hält am Leben wie FL_UNDYING.
- **Der Griff eines zerbrechlichen Schwerts** (G_GetHitLocFromSurfName fragt bei jedem Schwerttreffer): OpenJK WP_BreakSaber wörtlich (wp_saberLoad.cpp:2175-2283: nicht der Spieler, nicht im Start, Übergang oder Schlag - der Zug des Opfers kommt aus seinem Kampfplan -, nur an "w_*", "saber*", "cylinder01", dann Q_irand( 0, 50 )), Movie Duels WP_SaberWearHiltHit -> WP_SaberBreakable wörtlich (wp_saberblocking.cpp:2317-2358, g_saberBreaking 2: NPCs mit brokenSaber1, keine Bosse). Beide geben wie im Spiel HL_HAND_RT; das Zerbrechen (WP_RemoveSaber/WP_SetSaber) und der Verschleiß (WP_SaberWearAdd) sind gemeldet, nicht nachgebildet.
- **Der Tod an der Klinge** (`TodMittel::Schwert`): player_die bekommt hitDismemberLoc und MOD_SABER; an der rechten Hand (Brust rechts, rechtem Arm, Rücken links) bleibt das Schwert in der Hand, ohne zu würfeln. G_PickDeathAnim nimmt den Trefferort, bei HL_NONE den aus dem Punkt.
- **Ein Toter kämpft nicht weiter** (`KampfQuelle::todMs`, `kampfEinrechnen`): ab dem Tod gilt die Todesanimation, der Plan endet (20.8).
- `BHED_KAMPF_C2=0`: wie Teil A (Rot) - die Klingen gehen durch die Körper, kein Speicher bis zum Ende im Aufbau.

### 20.4 Was die Quelle tut (Unit-Test `kampf`, schwertProbe, beide Regelwerke)

- Eine Klinge im Schlag trifft einen Körper (G2-Kollision am Rumpf): Movie Duels baseDamage 4,69, Schaden 47, dflags 1048 (DAMAGE_DISMEMBER | DAMAGE_NO_HIT_LOC | DAMAGE_NO_KNOCKBACK, g_saberRealisticCombat 1); OpenJK baseDamage 5, Schaden 50, dflags 24; die Effekte blood_sparks / blood_sparks2, die Klänge saberhit_md5.mp3 / saberhit3.wav.
- Der Griff eines zerbrechlichen Schwerts ("w_saber"): Movie Duels meldet den Verschleiß (WP_SaberWearAdd), an einem Boss (CLASS_VADER) nicht; OpenJK: ein Opfer, das selbst schlägt, bricht nicht (und würfelt nicht).
- 239 OK, 0 FEHLER (14 neue Prüfungen).

### 20.5 Rot/Grün im Selbsttest `kampf` (Punkte 66 bis 78)

Rot ist derselbe Bau mit `BHED_KAMPF_C2=0` (Stufe 2 Teil A: die Klingen gehen durch die Körper). Nur diese Punkte: `BHED_KAMPF_NUR_C2=1` (KAMPF 65, die Zählung, nur mit `BHED_KAMPF_C2_ZAEHLEN=1`). Die Punkte stehen in zwei Sätzen mit denselben Prüfungen (`c2Punkte`):

- **KAMPF 73-78 - Jedi Academy, OpenJK, eine eigene Szene.** In keiner JKA-Zwischensequenz kämpft eine Figur nach Stufe 2 (20.6). Darum, wie bei b1b (`kB1bSzene`), eine kleine Szene, wie sie ein Nutzer baut (`kC2JkaSzene`): t1_inter (das Zwischenspiel der Akademie), Rosh (Rosh_Penin, `SET_PLAYER_TEAM` TEAM_ENEMY) wird Kyle gegenübergestellt (`SET_ORIGIN`, `SET_ANGLES`), beide `BS_CINEMATIC`, `SET_WEAPON` WP_SABER, `SET_WATCHTARGET` aufeinander, `SET_FIRE_WEAPON` true, ohne Akrobatik und Kräfte; Jaden (NPC_Player hinter Rosh) wird entfernt. Das Regelwerk wird für diese Punkte auf OpenJK gestellt.
- **KAMPF 66-72 - Movie Duels**, md_dotf/cin3_jedi und md_afif/cutscene2_sith: auf den JKA-Daten übersprungen („Daten fehlen“). Offen (20.7).

| Prüfung (Jedi Academy, OpenJK) | Rot | Grün |
|---|---|---|
| KAMPF 73: der erste Schwerttreffer, der Lebenspunkte nimmt - kyle trifft rosh im Serverbild 1700: damage 13, take 13, Lebenspunkte 100 -> 87, dflags 24 (DAMAGE_NO_HIT_LOC, DAMAGE_NO_KNOCKBACK), Team Gegner; dieselbe Klinge steht im Speicher der Schwerter, die Spur am Körper auch | FEHLER: kein Treffer | OK |
| KAMPF 74: Effekt und Klang - sparks/blood_sparks2 (zwei, am Ort der G2-Kollision) wird ab dem Serverbild gezeigt (`saberEffekteBei`), Klang sound/weapons/saber/saberhit2.wav | FEHLER | OK |
| KAMPF 75: der Schmerz - NPC_Pain BOTH_PAIN3 ab 1700,01 ms als Schritt von rosh | FEHLER | OK |
| KAMPF 76: ein Weg - nach Sprüngen auf 9000, 2000, 2600, 0 und Abspielen dieselben 10 Schwerttreffer mit demselben Schaden und dieselben Pläne beider Kämpfer | FEHLER: keine Treffer | OK |
| KAMPF 77: der Tod - rosh mit `SET_HEALTH` 1 (am Anfang seines affect-Blocks) stirbt am Treffer bei 1700 (+0,01 ms), im Ablauf (Leiche, deathscript), Todesanimation BOTH_DEATH3, danach 0 Stücke seines Plans | FEHLER | OK |
| KAMPF 78: im Gottmodus - rosh mit `SET_INVINCIBLE` true: 5 Treffer, je take 0, Lebenspunkte bleiben 100, kein Schmerz, der Effekt am Körper kommt | FEHLER | OK |
| Summe (nur c2, JKA-Einstellungen) | 2 OK, 6 FEHLER (die zwei Standardzeilen), 7 übersprungen (KAMPF 66-72) | 8 OK, 0 FEHLER, 7 übersprungen (Direct3D 11: 7 OK, 0 FEHLER - ohne die Zeile zum Direct3D-12-Abgeber) |

### 20.6 Zählung (KAMPF 65)

- **Jedi Academy (OpenJK):** In den Skripten der JKA-Archive steht `SET_FIRE_WEAPON` in 12 Skripten (t1_sour/chewietheslayer, midgame02; t2_dpredicament/amb2_rax, amb2_rax_flee, amb2_rax_run, ambush1, end_intro1; t3_bounty/intro; t3_hevil/noghri_battle_4b, noghri_battle_4c, noghri_spawn, normalnoghri). KAMPF 65 über diese 12 Szenen (`c2_liste_jka.txt`): **0 Kämpfer, 0 Serverbilder mit einer Klinge am Körper, 0 G_Damage, 0 Schmerz, 0 Tote, 0 im Gottmodus.** Keine Figur hat dort Schwert, `SET_FIRE_WEAPON` und `BS_CINEMATIC` zugleich (Stufe 1 rechnet keinen Plan) - c2 ist darum an der eigenen Szene belegt (20.5).
- **Movie Duels: offen.** Vorab, Bau b1 auf den alten Daten (z1md, 23.11. 12:53-13:04, keine Abnahme): 103 Szenen, 41 mit Treffern, 1364 Serverbilder (1256 Kämpfer, 108 Skriptfiguren), 523 Berührungen; Kämpfer an Figuren im Gottmodus 453, an Verwundbare 803 (132 im Schlag mit WEAPON_FIRING, 26 undying). Die OpenJK-Zählung über dieselben MD-Szenen (z1oj) lief schon auf den geänderten Daten und gilt nicht.

### 20.7 Die MD-Daten änderten sich während der Arbeit

Zwischen 12:53 und 13:04:17 (23.11.) wurde der Spielordner Movie Duels geändert (main: Ordner MD zuletzt 14:00:20, etwas gelöscht; Update9.pk3 und die exes von 11:46): `MD_Assets2.pk3` enthält nur noch 32 Dateien, darunter den Meistersatz `models/players/_humanoid/_humanoid.gla` (84 MB, 191510 Bilder); die Einzelsätze (`_humanoid_ren`, `_rey`, `_luke`, `_vader`, `_obi` ...) stehen in keinem MD-Archiv mehr. Die Vorschau findet für diese Figuren kein Skelett ("KEIN Skelett - Grundstellung"), die Kämpfer schlagen nicht. Das neue MovieDuels-SP.x86_64.exe sagt "g_ActivateAnimationStyle is not available in MovieDuels Update %i, it stays 0" - mit Stil 0 fehlt im Spiel dieselbe .gla. MD_Assets2.pk3 wurde um 14:48:37 noch einmal neu geschrieben (55206662 Bytes). Entscheidung von main: warten, bis die Daten wieder stehen; die Läufe z1oj (OpenJK-Zählung) und z2md waren schon betroffen und gelten nicht. Bis zum 27.11. änderten sich die Daten weiter (MD_Assets2.pk3 am 27.11. 13:43, neue dlls, zz_umhang_frei.pk3); shank: „lass das mit dem MD style erstmal nur JKA“ - kein Meistersatz, keine MD-Läufe, keine MD-Zählung; belegt ist c2 auf JKA (20.5, 20.6).

### 20.8 Funde unterwegs

- **DAMAGE_NO_KNOCKBACK** war in `include/bhed/geschuetz.h` als 0x4 eingetragen (`kSchadenOhneRueckstoss`); im Spiel ist es 0x8 (g_local.h:471 OJ, :509 MD). Korrigiert - betrifft die Geschütze (rc608).
- **SV_ClipMoveToEntities:** eine Spur, die in einer Entity beginnt (startsolid/allsolid), bekam im Spiel deren Nummer als trace.entityNum, die Vorschau nicht (`SpurLauf::nimm`). Jetzt wie im Spiel (mit `kampfC2An()`; betrifft auch Geschütze, Fallen und Bolzen).
- **Ein toter Kämpfer spielte seinen Zug weiter** (gefunden an KAMPF 70): die Eingaben seines Plans endeten mit dem Tod (c1, DeadThink), aber der Auslauf ("der laufende Zug spielt zu Ende") rechnete weiter, und `kampfEinrechnen` legte den Plan auch nach dem Tod über die Szene - der Getroffene zeigte statt der Todesanimation den letzten Zug bzw. die Schmerzanimation am Oberkörper. Im Spiel setzt player_die die Todesanimation mit SETANIM_BOTH | OVERRIDE | HOLD und PM_DEAD (g_combat.cpp:4606, :4647 OJ; :6550, :6643 MD). Jetzt endet der Plan mit dem Tod (`KampfQuelle::todMs`), und ab dem Tod gilt die Todesanimation (mit `kampfC2An()`; betrifft auch Tode aus c1, `kill` und trigger_hurt eines Kämpfers).
- **Befund an den Daten (kein Fehler von JK Studio) - Movie Duels Update 9 leert den Blutfunken:** `effects/sparks/blood_sparks.efx` steht in `Update9.pk3` mit 0 Bytes und überdeckt die Fassungen aus MD_Weapons.pk3 und assets1.pk3. WP_SaberDamageEffects spielt ihn trotzdem (G_PlayEffect), aber die Datei ist leer - im Spiel (RegisterEffect schlägt fehl) wie in der Vorschau erscheint am Körper nichts; der Trefferklang (saberhit_md*.mp3) kommt. KAMPF 67 prüft darum "gezeigt, wenn die Datei etwas enthält".
- **Ein Treffer im Gottmodus nahm sich den Schmerz eines früheren Treffers** (gefunden an KAMPF 78): `gDamage` merkte sich den Stand der Schmerzliste (`KampfAngriff::schmerzVorher`) erst nach dem Rücksprung im Gottmodus; endete G_Damage dort, stand im Bericht des Treffers (`App::KampfSchaden::schmerz`) der Schmerz des letzten Treffers davor. Die Szene war richtig (kein Schmerz), nur der Bericht nicht. Jetzt am Anfang von `gDamage`. Das gilt auch für die Kampf-Geschosse aus c1: die c1-Zählung „14 mit Schmerz“ (19.6) kann einen solchen Eintrag enthalten (md_dd/cin2_jedi, Treffer an st_door2 im Gottmodus bei 18600 ms) - nachprüfen lässt sich das nur auf den Movie-Duels-Daten (offen, 20.10).
- **Der Griff auf dem Boden** (obi_hilt, misc_model_breakable in md_dd/cin2_jedi) stand in der ersten Zählung als Körper "ohne Netz" (1224 Einträge): die Schleife der Figuren führte ihn. Für die Klingen jetzt nur Clients (`SchussSpurArt::nurKlienten`); dass eine Klinge im Spiel auch ein misc_model_breakable trifft (takedamage), ist offen (20.10).

### 20.9 Beide Regelwerke

OpenJK rechnet mit g_saberRealisticCombat 0: der Schaden an Schwertkämpfern nach Trefferort gekappt (damageModifier, hitLocHealthPercentage), DAMAGE_DISMEMBER nur mit hitDismember. Movie Duels (g_saberRealisticCombat 1, WP_SaberApplyDamageJKA im Kinomodus): jeder Treffer mit DAMAGE_DISMEMBER, keine Kappung, MAX_SABER_VICTIMS 8192 (hit_loc je Entity), G_LocationDamage in G_Damage. Die Teamregel ("//two clients") wie bei c1.

### 20.10 Offen nach c2

- **Teil b3** (zurückgestellt): die Abwehr von Geschossen mit dem Schwert und die Rüstung (Movie Duels: Beskar, Boba). Plan: G_MissileImpact an CONTENTS_LIGHTSABER aus der Scheibe - OpenJK G_ReflectMissile und G_MissileReflectEffect (g_missile.cpp:141-160, :804-851), Movie Duels G_ReflectMissileAuto/G_ReflectMissileNPC, WP_SaberBlockBolt_MD, WP_SaberBlockNonRandom und WP_SaberBlockCost (g_missile.cpp:572-1313 MD); der abgelenkte Bolzen fliegt als neuer Flug weiter (KampfFlug, eine Quelle wie c1); die Rüstung über charBeskar aus der .npc (NPC_stats.cpp:4178 MD) und G_MissileBounceBeskarEffect (g_missile.cpp:181 MD), am Schwert FL_SABERDAMAGE_RESIST / G_Beskar_Attack_Bounce (wp_saber.cpp:2965-2970 MD). Zählung von KAMPF10: 0 von 103 MD-Szenen (`KampfFlug::offen`, KAMPF 64).
- **Das Abtrennen von Gliedmaßen** (G_DoDismemberment, in Movie Duels nach der Todesanimation BOTH_RIGHTHANDCHOPPEDOFF; `client->dismembered`): nicht nachgebildet; die Vorschau rechnet DAMAGE_DISMEMBER und hitDismemberLoc, trennt aber nichts ab.
- **Der Verschleiß und das Zerbrechen der Schwerter** (OpenJK WP_BreakSaber: das Schwert wird durch brokenSaber1/2 ersetzt; Movie Duels WP_SaberWearAdd/WP_SaberWearBreak, danach STAT_SABER_BREAK_SAFE: halber Schwertschaden für 1500 ms, g_combat.cpp:8866-8870 MD): die Entscheidung wie im Spiel, das Zerbrechen gemeldet (KAMPF 65 zählt es), nicht nachgebildet.
- **Klingen der Skriptfiguren** (ohne Kampfplan, 108 Serverbilder in der Vorab-Zählung): sie suchen keine Körper.
- **NPC_Jedi_Pain** und die Folgen im Plan (Jedi_... Entscheidungen nach dem Schmerz) - der Schmerz steht in der Szene, der Plan der Stufe 1 entscheidet wie bisher.
- **Wunden und Brandmale** (CG_SaberDoWeaponHitMarks am Körper): gemeldet, nicht gezeichnet.
- **dmgBladeVec** wird je Klinge geleert (in der Quelle nie) - nur für die Richtung des Schnitts (Wunden), nicht für den Schaden.
- **self->enemy nach dem Tod** (player_die: der Angreifer) - das Zielen eines fallenden Schwerts auf ihn bildet die Vorschau nicht nach (wie bei c1).
- **Klingen an Entities** (misc_model_breakable, func_breakable mit takedamage) - die Spur der Klingen sieht nur Figuren.
- **Der Geschütz-Befund** (rc608: Universal directional pain ohne die Sperren von PM_PainAnim & Co., Cooldown nur mit Animation, kein G_LocationDamage) betrifft nur Movie Duels (beides gibt es nur dort) - gezählt nur vorab auf den alten Daten: in 0 der 103 MD-Szenen trifft ein Geschütz eine Figur (keine Zeile „Geschuetz # trifft“; Geschützmodelle in md_gb/cin1_jedi, md_jt2/intro_sith, md_sn/end_jedi, md_wote/cin3). Die Zählung auf den neuen MD-Daten ist offen.
- **Movie Duels im laufenden Programm** (20.7): KAMPF 66-72, die Zählung über die 103 MD-Szenen (MD und OpenJK), die MD-Gegenproben, die c1-Zählung nach dem Fund zum Gottmodus (20.8) - bis shank MD wieder freigibt.

### 20.11 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** die Notiz „Kämpfe in Zwischensequenzen“ sagt jetzt, dass eine Klinge am Körper den Schaden des Spiels anrichtet (Treffereffekt und Klang, Lebenspunkte, Zucken, Tod mit Todesanimation nach der getroffenen Stelle, Leiche und Todesskript; unverwundbare Figuren nehmen keinen Schaden) und Gliedmaßen noch nicht abgetrennt werden (`tools/handbuch/inhalt_szene.py` en/de/zh/ja, `inhalt_es.py`, `inhalt_cs.py` samt englischem Schlüssel). Keine neuen Texte im Programm.
- **Handbuchbilder:** keines zeigt eine Zwischensequenz, in der eine Klinge einen Körper erreicht (die Bilder k_kampf* zeigen den Skriptbaum). Ändern kann sich ein Bild der Mission-Vorschau mit einem Schwertkampf in einer Zwischensequenz (Treffereffekt, Schmerz, Tod; ein toter Kämpfer zeigt die Todesanimation statt seines Plans). Ein solches Bild ist nicht bekannt.
- **Bilder für den Nutzer** (`Y:/werkzeuge/kampf/bilder_c2/`, Jedi Academy, OpenJK, die eigene Szene in t1_inter; Fotos 2538 breit, nichts verkleinert, 30 Fotos je 40 ms ab 150 ms vor dem ersten Treffer bei 1700 ms, GIF 120 ms je Bild, Kamera längs hinter Kyle; vorher = derselbe Bau mit `BHED_KAMPF_C2=0` und `BHED_KAMPF_C2_FOTO=1700:kyle:rosh`): `c2jka_vorher.gif` (Kyles Klinge geht durch Rosh), `c2jka_nachher.gif` (Funken am Körper, Rosh zuckt mit BOTH_PAIN3), `c2jka_vorher_nachher.gif`, Einzelbilder in `einzel/`.
- **Gemeinsame Dateien:** `include/bhed/kampf.h` (KampfOpfer, KampfSchwertSchaden/-Effekt, KampfKlingeEingabe/-Ausgabe, KampfKlingeTreffer, KampfFigur::klinge/imSchlag/saberZug/letzteParadeGebrochen, KampfQuelle::todMs, kampfC2An, KampfSchwert::kontakt), `include/bhed/saberkontakt.h` und `src/saberkontakt.cpp` (Spur der Klingen mit Körpern, SaberKoerperTreffer, klingeAnfang/klingeFertig, die Werte der .sab), `include/bhed/mover.h` und `src/mover.cpp` (G2Kollision::vorn), `include/bhed/geschuetz.h` (DAMAGE_NO_KNOCKBACK 0x8), `include/bhed/scene.h` und `src/scene.cpp` (NpcDef::zerlegen, kampfTodLage mit Schwert, der Tod an der Klinge ab T + 0,01 ms), `include/bhed/todesanim.h` und `src/todesanim.cpp` (TodMittel::Schwert), `src/kampf/*` (Listen, Scheiben, Umgebung OJ und MD, kampf.cpp, kampf_flug.cpp), `src/kampfszene.cpp` (.sab-Werte, todMs, kampfEinrechnen nach dem Tod), `gui/app_internal.h` (App::KampfSchaden::schwert/klinge/dflags/zerlegen, schwertKoerperSpur, kampfOpferBei, saberKoerperBis, saberSchwertTrefferBis, saberKoerperErreichbar), `gui/app_saber.cpp` (Speicher koerper/schwert, Effekte und Klänge der Treffer, Diagnose `BHED_KAMPF_C2_DIAG`), `gui/app_view3d.cpp` (hurtTodeBerechnen: ein Weg, schwertTrefferAnwenden, gDamage MOD_SABER, schmerzVorher), `gui/app_view3d_geschuetz.inc` (kampfOpferBei), `gui/app_view3d_spiel.inc` (SpurLauf, nurKlienten, schwertKoerperSpur), `gui/selbsttest_kampf.inc` (KAMPF 65-78), `tests/kampf.cpp`, Handbuchtexte szene/es/cs.

### 20.12 Changelog (Teil c2)

- en: Mission preview: lightsaber blades now hit bodies as in the game. Where a fighting figure's blade reaches another figure in a cutscene, the preview shows the game's hit effect and plays its sound, and the hit does the game's damage: the figure loses health, flinches or dies with the death animation for where it was hit, corpse and death script; a figure the script made invincible takes no damage (before: blades passed through bodies). Limbs are not cut off yet. Works with Movie Duels and OpenJK.
- de: Mission-Vorschau: Lichtschwertklingen treffen jetzt Körper wie im Spiel. Erreicht die Klinge einer kämpfenden Figur in einer Zwischensequenz eine andere Figur, zeigt die Vorschau den Treffereffekt des Spiels und spielt seinen Klang, und der Treffer richtet den Schaden des Spiels an: Die Figur verliert Lebenspunkte, zuckt oder stirbt mit der Todesanimation zur getroffenen Stelle, Leiche und Todesskript; eine Figur, die das Skript unverwundbar gemacht hat, nimmt keinen Schaden (vorher: Klingen gingen durch die Körper). Gliedmaßen werden noch nicht abgetrennt. Für Movie Duels und OpenJK.
- zh: 任务预览:光剑刀刃现在会像游戏中一样击中身体。过场动画中战斗角色的刀刃碰到另一个角色时,预览会显示游戏中的命中效果并播放其声音,命中会造成游戏中的伤害:角色会失去生命值、抽搐,或以对应被击中部位的死亡动画死亡,并有尸体和死亡脚本;脚本设为无敌的角色不受伤害(之前:刀刃会穿过身体)。肢体尚不会被砍断。适用于 Movie Duels 和 OpenJK。
- ja: ミッションプレビュー:ライトセーバーの刃がゲームと同じように体に当たるようになりました。カットシーンで戦うキャラクターの刃が別のキャラクターに届くと、プレビューはゲームの命中エフェクトを表示してその音を鳴らし、ゲームと同じダメージが入ります。キャラクターは体力を失い、ひるむか、当たった部位に応じた死亡アニメーションで死に、死体とデススクリプトも続きます。スクリプトで無敵にしたキャラクターはダメージを受けません(以前:刃は体をすり抜けていました)。手足の切断はまだありません。Movie Duels と OpenJK に対応。
- es: Vista previa de misión: las hojas de los sables de luz alcanzan ahora los cuerpos como en el juego. Cuando la hoja de una figura que combate alcanza a otra figura en una escena, la vista previa muestra el efecto de impacto del juego y reproduce su sonido, y el golpe causa el daño del juego: la figura pierde salud, se estremece o muere con la animación de muerte según dónde la alcanzó, cadáver y script de muerte; una figura que el script hizo invulnerable no recibe daño (antes: las hojas atravesaban los cuerpos). Todavía no se cortan miembros. Para Movie Duels y OpenJK.
- cs: Náhled mise: čepele světelných mečů teď zasahují těla jako ve hře. Když čepel bojující postavy ve filmové scéně zasáhne jinou postavu, náhled ukáže efekt zásahu ze hry a přehraje jeho zvuk a zásah způsobí poškození jako ve hře: postava ztratí zdraví, škubne sebou nebo zemře s animací smrti podle místa zásahu, mrtvolou a skriptem smrti; postava, kterou skript udělal nezranitelnou, poškození neutrpí (dříve: čepele procházely těly). Končetiny se zatím neodsekávají. Pro Movie Duels i OpenJK.

### 20.13 Gegenproben, Lints, ctest

Alle Läufe auf den Daten von Jedi Academy (Einstellungen `Y:/werkzeuge/rest613/behaved_jaorig.cfg`: gamePath „Jedi Academy\GameData\base“, Regelwerk auto -> OpenJK). Die Gegenproben zeigen, welche Gruppen ohne Movie Duels etwas aussagen; jedes FEHLER der Gruppen „braucht MD“ nennt eine Movie-Duels-Karte, -Mission oder -Szene, die auf JKA fehlt (geprüft an jeder Zeile).

| Lauf | Ergebnis | Ohne Movie Duels |
|---|---|---|
| Unit-Test `kampf` | 239 OK, 0 FEHLER (14 neue Prüfungen) | - |
| Selbsttest `kampf` nur c2 (`BHED_KAMPF_NUR_C2=1`) | grün 8 OK, 0 FEHLER (Direct3D 11: 7 OK, 0 FEHLER); rot (`BHED_KAMPF_C2=0`) 2 OK, 6 FEHLER (die zwei Standardzeilen); je 7 übersprungen (KAMPF 66-72) | KAMPF 73-78 |
| Selbsttest `kampf` Zählung (`BHED_KAMPF_C2_ZAEHLEN=1`) über die 12 JKA-Skripte mit `SET_FIRE_WEAPON` | 0 Kämpfer, 0 Treffer (20.6) | ja |
| Selbsttest `kampf`, alle Punkte, Direct3D 12 | 8 OK, 0 FEHLER, 77 übersprungen (vor der Änderung an KAMPF 46: 8 OK, 1 FEHLER) | nur c2 (KAMPF 73-78); alle Punkte der Stufen 1-2, a, b, c1 und KAMPF 66-72 laufen auf Movie-Duels-Szenen (übersprungen). KAMPF 46 war auf JKA der einzige rote Punkt (0 Szenen, `pruefe`) - jetzt `pruefeMitDaten` (übersprungen ohne eine seiner Szenen) |
| Selbsttest `kampf`, alle Punkte, Direct3D 11 (`BHED_D3D12=0`) | 7 OK, 0 FEHLER, 77 übersprungen (vorher 7 OK, 1 FEHLER) | wie oben |
| Selbsttest `missionsbau` | 92 OK, 5 FEHLER | teilweise: die 5 FEHLER bauen die Mission auf der Vorlage md_academy1_jedi (Movie Duels): Überfahren, Leiste, Graph-Verbindung, Laden, Ordner |
| Selbsttest `spulen` | 5 OK, 13 FEHLER | braucht MD (md_am_sith, intro2_sith, cin3_jedi, end_jedi) |
| Selbsttest `zeitleiste1` | 78 OK, 32 FEHLER | braucht MD (md_am_sith, Untertitel von Movie Duels, die Aufnahmen) |
| Selbsttest `teil13c` | 2 OK, 23 FEHLER | braucht MD (duel_deathstar, duel_mustafar ...) |
| Selbsttest `teil13c` mit `BHED_TEIL13C_NUR=efxvorrat` | 4 OK, 17 FEHLER | braucht MD (md_extra, md_am_sith, md_afif, md_ga) |
| Selbsttest `geschuetze` | 3 OK, 14 FEHLER | braucht MD (Grundkarte md_am_sith) |
| Selbsttest `geschuetzanim` | 5 OK, 0 FEHLER | ja |
| Selbsttest `geschuetze` mit `BHED_GESCHUETZ_BILD=1` | 2 OK, 2 FEHLER | braucht MD (Grundkarte md_am_sith) |
| Lints (`hauptchat_lints.py`) | 0 von 33 rot | - |
| `gen_i18n.py`, `gen_hilfe_orte.py` | ohne Unterschied (keine neuen Texte) | - |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | 295 von 295 (2:44 min, nach KAMPF 46) | - |

**Der Schalter der Datenquelle:** die Einstellungsdatei (gamePath) - in `tools/testrunde.py` `TR_CFG` (Vorgabe `sp_af9c\behaved.cfg.sicher`: „GameData Movie Duels\base“ und „...\MD“), in den Werkzeugen von KAMPF `CFG` (`a_lauf.sh`). Die JKA-Pfade setzt testrunde immer (`TR_STEAM` -> BHED_JKA_BASIS, BHED_MB_JKA, BHED_KEMD_JA, BHED_JA_PFAD); „GameData Movie Duels\base“ enthält dieselben vier JKA-Archive. Fest auf Movie Duels stehen unabhängig davon die Läufe ablauf, umriss, missionfoto und letzte (MD_Missions_Ep3.pk3, md_am_sith) und mb_*_md (`BHED_MB_SPIEL=md`); optsicher, we_jtg und die ke_*-Teile lesen Kopien außerhalb des Spielordners.

Alle Läufe auf karte1 = 6bb18fc73 mit c2 (Bau e1 ALL_BUILD bzw. k16 nach KAMPF 46, derselbe Baum wie die Themen-Commits).

## 21. KAMPF12 (28.11.2026): e0 geprüft und nicht gebaut, Zähler in Skriptvariablen wie im Spiel

Zweig `p_kampf_a` (auf c2 = 6715cf08f), Werkzeuge `Y:/werkzeuge/kampf` (Dateien `e0_*`). Nur Jedi Academy: Regelwerk OpenJK, Daten Steam „Jedi Academy\GameData\base“, Einstellungen `rest613/behaved_jaorig.cfg`. Die Movie-Duels-Quelle nur gelesen, keine MD-Läufe.

### 21.1 Entscheidung von main (27.11.): Pläne d und e zurückgestellt

Grundlage sind die Pläne von KPLAN (`Y:/werkzeuge/kplan/plan_d.md`, `plan_e.md`, nur gelesen und gezählt):

- **Plan d (Saber-Sperre unter OpenJK):** In keiner JKA-Zwischensequenz kann eine Sperre entstehen. Gelesen sind 110 Skripte mit `camera ( ENABLE )` und 57, die daraus starten (167). Es gibt 0 Kämpfer der Stufe 2; WP_SabersCheckLock verlangt einen Angriffszug BOTH_A1..A7 am Oberkörper (wp_saber.cpp:3642-4022). Aufwand 6 bis 8,5 Tage; Nutzen nur in selbst geschriebenen Szenen.
- **Plan e (KI-Kampf über Feindwahl):** 3 JKA-Szenen mit zusammen rund 8 s, jeweils kurz vor dem Schnitt (t3_stamp/intro 1,5 s, yavin2/droid_attack 5,1 s, taspir2/tauntingalora3 1,8 s; unsicher t1_rail/intro und t2_dpredicament/amb2_rax_run). Aufwand 15,5 bis 22 Tage (drei KI-Familien, Bewegung aus der KI).
- Gebaut werden sollte nur das Einzelstück **e0** (SET_ENEMY an Geschützen), falls die Vorschau es zeigt (21.2).

### 21.2 e0: SET_ENEMY an den Geschützen in t2_wedge/beacon1 - die Vorschau zeigt den Zweig nicht

In t2_wedge/beacon1 bekommen die vier Turbolaser (misc_turret, targetname turbo1, script_targetname turbo1..4) in jedem der sechs Zweige `SET_ENEMY wedge` (24 Zeilen), danach folgt `camera ( ENABLE )`. Die Zweige hängen an `$get( FLOAT, "fBeaconsSet" )$` = 1 bis 6.

- **Vorschau (Lauf e0_s1, Modus `szenen`):** t2_wedge/beacon1 hat den Träger beacon4, Dauer 1,6 s, 16 Befehle aus 1 Skript, 0 Klänge (keine Stimme eines Zweigs), keine Kamera („No camera commands in the script“); die sechs `if` stehen im Skriptbaum mit „?“. Zum Vergleich t2_wedge/playerspawn im selben Lauf: 28,9 s, 47 Befehle, 2 Klänge.
- **Ursache:** fBeaconsSet deklarieren nur t2_wedge/playerspawn und playerspawn_skip (`declare`, `set ( "fBeaconsSet", "0" )`), die im Spiel beim Kartenstart laufen. Die Vorschau baut eine Szene nur aus dem geöffneten Skript (simuliereAblauf; ebenso beim Öffnen aus dem Mission-Tab); der Kartenstart liefert Zeiten, keine Variablen. Ohne declare legt `set` nichts ab, `get` liefert "0", und alle sechs `if` sind falsch.
- **Im Spiel (nur Quelle):** Das X-Wing „wedge“ ist ein misc_model_breakable ohne health (spawnflags 64): health 0, takedamage aus, contents 0 (misc_model_breakable_init g_breakable.cpp:759-800). playerspawn setzt aber `SET_HEALTH 100` auf scriptname_wedge, und Q3_SetHealth setzt health auch ohne client (Q3_Interface.cpp:2271-2304). Plan e (2.3: „ohne health, ein Schuss, dann turret_turnoff“) stimmt darum nicht. spawnflags 5 = START_OFF | TURBO (g_turret.cpp:39); Turbo: radius 32768, wait 500 ms, Geschosstempo 4000, Streuung 2 Grad (:931-973); turret_find_enemies kehrt beim Turbo sofort zurück („HACK for t2_wedge!!!“, :441-443), den Feind gibt nur SET_ENEMY (Q3_SetEnemy :2093-2141 -> G_SetEnemy NPC_combat.cpp:403-431: ohne NPC `self->enemy = enemy`). turret_base_think (:553-645): Der Feind lebt (:587), der Turbo sieht ihn ohne Sichtspur (:620, PVS vorausgesetzt); turret_head_think schießt alle 500 ms (:236-279, :188-202), turret_aim folgt mit höchstens 30 Grad Gier und 15 Grad Nick je Denkbild (:282-336). Die Bolzen gehen durch das X-Wing (contents 0). In g_turret.cpp gibt es kein in_camera. Zweige 1-5: Kamera an 12,0 / 15,0 / 16,5 / 13,5 / 17,8 s, also bis zu 24-35 Schüsse je Geschütz. Zweig 6 hat vorn kein `use ( "turbo1" )`: die Geschütze sind aus, turret_turnoff löscht den Feind, kein Schuss. Nach der Geometrie der Kamerapunkte (`e0_kamerablick.py`, ohne PVS, Nebel, Verdeckung) hat die Kamera in Zweig 2 turbo2 fast mittig im Bild.
- **Entscheidung (main, 28.11.):** e0 wird nicht gebaut - in der Vorschau hätte es keine sichtbare Wirkung.

### 21.3 Offen mit Nutzen (nicht bauen)

- **Der Stand der Mission vor einem Skript:** Variablen aus dem Kartenstart (playerspawn deklariert fBeaconsSet) und die Wahl, zum wievielten Mal ein Skript läuft (beacon1: 1 bis 6). Im Spiel hängt das am Spielverlauf; in der Vorschau wäre es eine neue Bedienung (Startwerte der Variablen oder Wahl des Durchgangs). Nutzen: Zweige wie die sechs von t2_wedge/beacon1 würden sichtbar; erst danach hätte e0 eine Wirkung.

### 21.4 Fehler im Skriptablauf: Zähler in Variablen (behoben)

**Was falsch war:** `set` auf eine deklarierte Variable legte jeden Wert als Text ab (src/ablauf.cpp, `fuehreSetAus`). `set ( "n", "+1" )` ergab "+1": das erste Mal zufällig 1, ein zweites "+1" in derselben Szene wieder 1 statt 2; "-1" ergab -1, statt herunterzuzählen. Dazu setzte ein zweites `declare` die Variable auf "0" zurück, und STRING und VECTOR begannen mit "0".

**Was das Spiel tut** (OpenJK, Movie Duels und Jedi Outcast gleich; Movie Duels in beiden Ständen wortgleich, `md9_neu` 03e8c88 / `sp_654alt/md9` cb841d7):

| Stelle | OpenJK | Movie Duels 9 | Jedi Outcast |
|---|---|---|---|
| SetVar: FLOAT mit Zuwachs oder atof, STRING und VECTOR als Text | Q3_Interface.cpp:7025-7062 | :7616-7654 / :7542-7580 | codeJK2 Q3_Interface.cpp:6477-6515 |
| Q3_CheckStringCounterIncrement: '+'/'-' mit etwas dahinter -> ±atof(Rest), sonst 0 | :650-673 | :876-901 / :870-895 | :622-645 |
| DeclareVariable: ein zweites declare ändert nichts; FLOAT 0.0f, STRING "NULL", VECTOR "0.0 0.0 0.0"; ein anderer Typ deklariert nichts | :11120-11154 | :12239-12271 / :12140-12172 | codeJK2 Q3_Registers.cpp:72-105 |
| $get( FLOAT ) als Text: Com_sprintf "%f" | code/icarus/TaskManager.cpp:581-596 | | |

Ein Zuwachs von 0 („+“ oder „-“ allein, „+0“) zählt nicht, sondern setzt atof(Wert), also 0. Jeder andere Text wird mit atof zur Zahl („abc“ 0, „3x“ 3).

**Der Fix** (src/ablauf.cpp): `declare` merkt den Typ (`deklariert_`: Float, Text, Vektor) und legt nichts neu an, wenn der Name schon deklariert ist; eine FLOAT-Variable führt ihren float-Wert (`zahlen_`) und als Text "%f" (`floatSetzen`); `set` auf eine FLOAT-Variable rechnet wie SetVar, STRING und VECTOR nehmen wie bisher den Text. Nicht nachgebildet: die Grenze MAX_VARIABLES (32, zählt im Spiel über die ganze Karte) und `free` (die Vorschau liest danach den alten Wert weiter; im Spiel scheitert das `get`).

**Rot/Grün im Unit-Test** `ablauf` (tests/ablauftest.cpp, `zaehlerVariablen`; der Wert wird über `use ( $get( FLOAT, "n" )$ )` als Name gelesen):

| Prüfung | Rot (vor dem Fix) | Grün |
|---|---|---|
| (1) zweimal "+1" -> 2 | "+1" | 2.000000 |
| (1) `if` nach dem ersten "+1" (1) und nach dem zweiten (2) | 1 ja, 2 nein | beide |
| (2) "5", "-1" -> 4; danach "-0.5" -> 3,5; zweimal "+2.25" -> 4,5 | "-1", "-0.5", "+2.25" | 4, 3,5, 4,5 |
| (3) "+" und "-" allein, "+0", "abc" -> 0; "3x" -> 3; nur declare -> 0.000000 | der Text | atof |
| (4) declare, "+1", declare, "+1" -> 2 | "+1" | 2.000000 |
| (5) STRING beginnt bei "NULL" | "0" | "NULL" |
| (5) STRING: "+1" bleibt Text; (6) ohne declare kein Wert | OK | OK |
| Summe des Abschnitts | 3 OK, 13 FEHLER | 16 OK, 0 FEHLER |

### 21.5 Zählung (nur JKA): wo die Vorschau sich ändert

- **Die Zeilen:** In den JKA-Skripten stehen 28 Zeilen `set ( "<name>", "+..." )` bzw. `"-..."` in 21 Skripten. 3 davon (in t2_rancor/rancor_active und t3_stamp/end_crane_3) setzen `SET_ANIM_HOLDTIME_BOTH` "-1" - ein Feld der Entity, keine Variable, vom Fix nicht berührt. Bleiben 25 Zeilen in 19 Skripten auf 17 Variablen. Nur 2 dieser Skripte deklarieren ihre Variable selbst: t3_byss/tie_wave_1 (fNumDeadTies, liest sie nirgends) und t3_hevil/spawnfakeplayer1 (fakePlayerPitch). In den 17 übrigen deklariert ein anderes Skript (meist das des Kartenstarts) - die Vorschau rechnet nur das geöffnete Skript, `set` legt dort vorher wie nachher nichts ab.
- **Die Szenen:** 53 = alle JKA-Skripte mit `declare` (27) oder mit einem `+`/`-`-set auf eine Variable (19), dazu die, die eines davon per `run` oder `use` starten (`e0_zaehlliste.py`, Liste `e0_zaehl_szenen.txt`).
  - **Ablauf** (das flache Skript mit eingesetzten `$get$`-Werten, Werkzeug `ablauftest <skripte> <skript> <karte.bsp>` mit dem Stand vor und nach dem Fix; `e0_flach.py`, `e0_flachvergleich.py`): **2 Szenen anders, beide aus demselben Skript t3_hevil/spawnfakeplayer1** - als eigene Szene und aus t3_hevil/playerspawn über `use ( "introFakePlayer" )`. Dort zählt `set ( "fakePlayerPitch", "-2" )` in `loop ( 60 )` herunter; `SET_DPITCH` bekommt jetzt 0, -2, -4 ... -118 statt 0, -2, -2 ... -2 (58 Zeilen, Zeiten und Befehle gleich). 1 Szene ändert nur die Schreibweise einer Zahl (t1_danger/piece_pickup: `SET_COUNT` 1.000000 statt 1, wie `$get( FLOAT )$` im Spiel). 50 Szenen gleich.
  - **Szenenbericht** der Vorschau (Modus `szenen`, Läufe e0_zv vorher und e0_zn nachher; Träger, Dauer, Befehle, Skripte, Figuren, Effekte, Klänge, Hinweise; `e0_vergleich.py`): **53 von 53 gleich**.
- **Ergebnis, ehrlich:** Eine Szene, die zweimal hochzählt und danach ein `if` am Wert hat: **0**. Eine Szene, in der der neue Wert gelesen wird: **1 Skript** (t3_hevil/spawnfakeplayer1, in 2 Szenen). **Sichtbar in der Vorschau: 0** - den Nickwinkel aus `SET_DPITCH` zeichnet die Szene nicht (src/scene.cpp:1224-1228); nur die Aufgabe TID_ANGLE_FACE hängt daran, und auf sie wartet in spawnfakeplayer1 niemand. Im Spiel hebt der Ersatzspieler in der Einleitung von t3_hevil den Blick schrittweise (desiredPitch -2, -4 ..., Q3_SetDPitch begrenzt auf -headPitchRangeUp + 1, Q3_Interface.cpp:2574-2613 OJ). Offen: der Nickwinkel aus `SET_DPITCH` in der Szene.
- Behoben ist der Fehler trotzdem (Vorgabe von main): Er trifft jede selbst geschriebene Szene, die eine Variable deklariert und hochzählt.

### 21.6 Gegenproben, Lints, ctest

Alle Läufe auf den Daten von Jedi Academy (`TR_CFG` = `rest613/behaved_jaorig.cfg`). Vorher ist derselbe Stand ohne den Fix (Kopie des Baus von 6715cf08f), nachher der Bau mit dem Fix. Die FEHLER sind vorher und nachher dieselben und brauchen Movie Duels.

| Lauf | Vorher | Nachher | Ohne Movie Duels |
|---|---|---|---|
| Unit-Test `ablauf` | 101 OK, 13 FEHLER (alle im neuen Abschnitt) | 114 OK, 0 FEHLER | - |
| Selbsttest `szenen` (testrunde) | 24 OK, 4 FEHLER | 24 OK, 4 FEHLER | teilweise: die 4 FEHLER sind „Regelwerk: automatisch mit Movie-Duels-Ordner“, „der Wechsel baut die Szene neu“ und zwei Bewegungsproben auf MD-Szenen |
| Selbsttest `szenen` mit den 53 Szenen der Zählung | 24 OK, 4 FEHLER, 53 Szenenberichte | dasselbe, 53 von 53 Berichten gleich | ja (die Szenen) |
| Selbsttest `missionsbau` | 92 OK, 5 FEHLER | 92 OK, 5 FEHLER | teilweise: die 5 FEHLER bauen die Mission auf der Vorlage md_academy1_jedi (wie bei c2) |
| Selbsttest `mission` | 3 OK, 11 FEHLER | 3 OK, 11 FEHLER | nein: alle 11 brauchen das Missionsarchiv von Movie Duels (md_am_sith) |
| Selbsttest `kampf`, Direct3D 12 | 8 OK, 0 FEHLER, 77 übersprungen | 8 OK, 0 FEHLER, 77 übersprungen | nur KAMPF 73-78 |
| Selbsttest `kampf`, Direct3D 11 (`BHED_D3D12=0`) | (c2: 7 OK, 0 FEHLER) | 7 OK, 0 FEHLER, 77 übersprungen | wie oben |
| Prüfzeilen der vier testrunde-Läufe (`--vergleich`) | 146 | 146, anderer Stand 0 (verschieden nur die zwei Messzeilen des Direct3D-12-Abgebers) | - |
| Lints (`hauptchat_lints.py`) | - | 0 von 33 rot | - |
| `gen_i18n.py`, `gen_hilfe_orte.py` | - | ohne Unterschied (keine neuen Texte im Programm) | - |
| ctest -j8 im eigenen Bauordner (ALL_BUILD) | - | 295 von 295 (4:30 min; darin `ablauf` und `handbuch_sprachen`) | - |

Alle Läufe auf c2 = 6715cf08f mit dem Fix (Bau e0_gruen bzw. e0_all ALL_BUILD, derselbe Baum wie die Themen-Commits).

### 21.7 Handbuch, Bilder, gemeinsame Dateien

- **Handbuch:** Die Seite `cmd-set-var` (set - eine Variable ändern) hat einen Tipp: Bei einer FLOAT-Variable zählt ein Wert mit `+` oder `-`, anderer Text wird zur Zahl, die Mission-Vorschau zählt wie das Spiel (`tools/handbuch/inhalt_befehlseiten.py`, `uebersetzung/de|zh|ja/befehlseiten.json`, `inhalt_es.py`, `inhalt_cs.py`). Keine neuen Texte im Programm.
- **Handbuchbilder:** keines betroffen (die Bilder der Befehlsseiten zeigen den Editor, keinen Wert).
- **Bilder:** `Y:/werkzeuge/kampf/bilder_e0/e0_vorschau_beacon1_5.png` und `_30.png` (2538 breit): t2_wedge/beacon1 in der Vorschau ohne Kamera.
- **Gemeinsame Dateien:** `src/ablauf.cpp`, `tests/ablauftest.cpp`, die Handbuchtexte oben.

### 21.8 Changelog (KAMPF12)

- en: Mission preview: a script variable declared as FLOAT now counts as in the game. `set ( "count", "+1" )` adds 1 and `"-1"` takes 1 away (before: the preview kept the text "+1", so a second "+1" still gave 1 and an `if` on 2 never held); any other text becomes a number, a second `declare` no longer resets the variable, and a declared STRING starts as "NULL".
- de: Mission-Vorschau: Eine als FLOAT angelegte Skriptvariable zählt jetzt wie im Spiel. `set ( "count", "+1" )` zählt 1 dazu, `"-1"` zieht 1 ab (vorher behielt die Vorschau den Text "+1", ein zweites "+1" ergab weiter 1 und ein `if` auf 2 griff nie); jeder andere Text wird zur Zahl, ein zweites `declare` setzt die Variable nicht mehr zurück, und eine angelegte STRING-Variable beginnt mit "NULL".
- zh: 任务预览:声明为 FLOAT 的脚本变量现在像游戏中一样计数。`set ( "count", "+1" )` 加 1,`"-1"` 减 1(之前:预览保留文本 "+1",第二次 "+1" 仍得到 1,判断等于 2 的 `if` 永远不成立);其他文本会变成数字,第二次 `declare` 不再重置变量,已声明的 STRING 变量初始为 "NULL"。
- ja: ミッションプレビュー:FLOAT として宣言したスクリプト変数が、ゲームと同じようにカウントされるようになりました。`set ( "count", "+1" )` は 1 を足し、`"-1"` は 1 を引きます(以前はプレビューが "+1" という文字列のまま保持していたため、2 回目の "+1" でも 1 のままで、2 を判定する `if` は成立しませんでした)。それ以外のテキストは数値になり、2 回目の `declare` で変数がリセットされなくなり、宣言した STRING 変数は "NULL" から始まります。
- es: Vista previa de misión: una variable de script declarada como FLOAT cuenta ahora como en el juego. `set ( "count", "+1" )` suma 1 y `"-1"` resta 1 (antes la vista previa guardaba el texto "+1", así que un segundo "+1" seguía dando 1 y un `if` sobre 2 nunca se cumplía); cualquier otro texto se convierte en número, un segundo `declare` ya no reinicia la variable y una variable STRING declarada empieza como "NULL".
- cs: Náhled mise: proměnná skriptu deklarovaná jako FLOAT teď počítá jako ve hře. `set ( "count", "+1" )` přičte 1 a `"-1"` odečte 1 (dříve náhled ponechal text "+1", takže druhé "+1" dalo stále 1 a `if` na hodnotu 2 nikdy neplatil); jakýkoli jiný text se změní na číslo, druhý `declare` už proměnnou nevynuluje a deklarovaná proměnná STRING začíná hodnotou "NULL".
