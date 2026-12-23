#include "yt_scene.h"
#include <string.h>

int g_yt_lang_fr = 0;

// ---------------------------------------------------------------------------
// Exact 31-Scene Audio-Locked French Timeline (823.74s = 13:43.74 · fr-fr-tutor-6)
// ---------------------------------------------------------------------------
const YtBeatSpec YT_BEATS_FR[YT_COUNT] = {
    { YT_HOOK,           0.00f, 20.66f, "COMMENT FONCTIONNE <span foreground=\"#38bdf8\">L'ÉLECTRICITÉ</span> ?", "Chaque électron rampe moins vite qu'un escargot — mais la poussée file presque à la vitesse de la lumière !" },
    { YT_ATOM,          20.66f, 17.98f, "ZOOM JUSQU'À <span foreground=\"#38bdf8\">L'ATOME</span>", "De légers électrons négatifs (−) gravitent autour du noyau de chaque atome" },
    { YT_FREE_WIRE,     38.64f, 16.28f, "UNE MER <span foreground=\"#38bdf8\">D'ÉLECTRONS LIBRES</span>", "Sans poussée, les électrons libres du cuivre vagabondent au hasard sur place" },
    { YT_COND_INSUL,    54.92f, 19.10f, "<span foreground=\"#38bdf8\">CONDUCTEURS</span> VS. <span foreground=\"#fb7185\">ISOLANTS</span>", "Le cuivre transporte le courant · Le plastique bloque les électrons pour protéger vos doigts" },
    { YT_MARBLE_SNAIL,  74.02f, 26.60f, "ESCARGOT VS. <span foreground=\"#fbbf24\">CHAMP ÉLECTRIQUE</span>", "Vitesse d'un électron : ~0,1 mm/s (escargot) · Poussée électrique : ~2/3 de la vitesse de la lumière !" },
    { YT_STATIC_LIGHT, 100.62f, 35.54f, "<span foreground=\"#fbbf24\">ÉLECTRICITÉ STATIQUE</span> &amp; FOUDRE", "L'air isole jusqu'à ~3 000 000 V/m — puis cède en déclenchant un éclair" },
    { YT_BATTERY,      136.16f, 28.50f, "À L'INTÉRIEUR D'UNE <span foreground=\"#fbbf24\">PILE</span>", "Une pile ne crée jamais d'électrons — elle pompe chimiquement ceux déjà dans vos fils" },
    { YT_WATER_ANALOGY,164.66f, 33.68f, "L'ANALOGIE DES <span foreground=\"#38bdf8\">TUYAUX D'EAU</span>", "Volts = Pression  ·  Ampères = Débit  ·  Ohms = Rétrécissement du tuyau" },
    { YT_VOLT_BULB,    198.34f, 18.40f, "PLUS DE <span foreground=\"#fbbf24\">VOLTS</span> = FILAMENT PLUS CHAUD", "Une pression électrique plus forte pousse plus de courant dans le fin filament de tungstène" },
    { YT_BEN_FRANKLIN, 216.74f, 25.68f, "LE PILE OU FACE DE <span foreground=\"#fbbf24\">BENJAMIN FRANKLIN</span>", "Les vrais électrons vont de − vers + · Les schémas tracent + vers − (et les calculs restent identiques !)" },
    { YT_OHMS_LAW,     242.42f, 24.62f, "LA LOI D'OHM : <span foreground=\"#38bdf8\">I = V / R</span>", "Doublez les Volts → 2× plus de courant  ·  Doublez les Ohms → 2× moins de courant" },
    { YT_WATTS,        267.04f, 28.80f, "<span foreground=\"#4ade80\">WATTS</span> = VOLTS × AMPÈRES", "Même prise murale : une LED 8 W sirote un filet · un radiateur 1 500 W engloutit ~200× plus !" },
    { YT_SWITCH,       295.84f, 18.34f, "COMMENT UN <span foreground=\"#4ade80\">INTERRUPTEUR</span> COUPE LE FLUX", "L'air est un excellent isolant — le moindre espace ouvert stoppe instantanément toute la boucle" },
    { YT_SERIES_QUIZ,  314.18f, 23.60f, "ÉNIGME 1 : CIRCUIT EN <span foreground=\"#fb7185\">SÉRIE</span>", "Une seule boucle partagée → une seule coupure éteint tous les appareils" },
    { YT_PARALLEL_QUIZ,337.78f, 28.22f, "ÉNIGME 2 : CIRCUIT EN <span foreground=\"#4ade80\">PARALLÈLE</span>", "Votre maison est câblée en parallèle : chaque lampe et prise reste indépendante" },
    { YT_SHORT_CIRCUIT,366.00f, 19.20f, "DANGER : LE <span foreground=\"#fb7185\">COURT-CIRCUIT</span>", "Résistance quasi nulle → explosion du courant → fil chauffé au rouge et risque d'incendie" },
    { YT_FUSE,         385.20f, 26.18f, "COMMENT UN <span foreground=\"#4ade80\">FUSIBLE</span> SAUVE VOTRE MAISON", "Un fil calibré fond en premier — se sacrifiant pour ouvrir proprement le circuit" },
    { YT_OUTLET_GFCI,  411.38f, 54.64f, "PRISE DE <span foreground=\"#4ade80\">TERRE</span> &amp; <span foreground=\"#4ade80\">DIFFÉRENTIEL 30 mA</span>", "La terre évacue les défauts · Le différentiel 30 mA coupe le courant en quelques millisecondes" },
    { YT_CAPACITOR,    466.02f, 29.82f, "BRIQUE 1 : LES <span foreground=\"#38bdf8\">CONDENSATEURS</span>", "Stocke l'énergie dans un champ électrique entre deux plaques — puis la libère en un flash" },
    { YT_DIODE,        495.84f, 17.88f, "BRIQUE 2 : LES <span foreground=\"#4ade80\">DIODES</span>", "Clapet anti-retour en silicium — laisse passer dans un sens, bloque totalement en sens inverse" },
    { YT_TRANSISTOR,   513.72f, 42.22f, "BRIQUE 3 : LES <span foreground=\"#38bdf8\">TRANSISTORS</span>", "Interrupteur microscopique sans pièce mobile — des milliards forment nos portes logiques & processeurs" },
    { YT_DC_VS_AC,     555.94f, 22.76f, "COURANT <span foreground=\"#4ade80\">CONTINU (CC)</span> VS. <span foreground=\"#38bdf8\">ALTERNATIF (CA)</span>", "Les piles poussent en continu · Les prises murales oscillent 50–60× par seconde" },
    { YT_CHARGER_SCOPE,578.70f, 50.84f, "DANS UN <span foreground=\"#4ade80\">CHARGEUR</span> (CA → 5 V CC)", "Transformateur → Pont de 4 diodes → Condensateur de lissage = 5 V continus ultra-stables" },
    { YT_GENERATOR,    629.54f, 27.00f, "LES <span foreground=\"#fbbf24\">GÉNÉRATEURS</span> À AIMANT TOURNANT", "Un champ magnétique en mouvement pousse & tire les électrons — créant naturellement du CA" },
    { YT_MOTOR,        656.54f, 20.54f, "LES <span foreground=\"#4ade80\">MOTEURS ÉLECTRIQUES</span> (GÉNÉRATEUR INVERSÉ)", "Envoyez du courant dans une bobine entre deux aimants → rotation magnétique fluide" },
    { YT_WAR_CURRENTS, 677.08f, 36.30f, "GUERRE DES COURANTS : <span foreground=\"#fb7185\">P = I² × R</span>", "La haute tension réduit le courant pour transporter l'énergie sur des centaines de kilomètres" },
    { YT_TRANSFORMER,  713.38f, 18.76f, "DANS UN <span foreground=\"#fbbf24\">TRANSFORMATEUR</span>", "Le flux magnétique alternatif dans un anneau de fer élève ou abaisse la tension sans pièce mobile" },
    { YT_THREE_PHASE,  732.14f, 27.76f, "LE <span foreground=\"#38bdf8\">COURANT TRIPHASÉ</span> &amp; LE RÉSEAU", "3 ondes décalées de 120° s'équilibrent sans gros câble de retour — moins de cuivre sur des kilomètres !" },
    { YT_BIRD_SAFETY,  759.90f, 20.00f, "POURQUOI LES <span foreground=\"#4ade80\">OISEAUX</span> NE S'ÉLECTROCUTENT PAS", "Deux pattes à 10 000 V → différence de 0 V → 0 A (il faut un pont vers la terre à 0 V pour un choc)" },
    { YT_SOLAR_PANEL,  779.90f, 20.16f, "LA BOUCLE EST BOUCLÉE : <span foreground=\"#fbbf24\">PANNEAUX SOLAIRES</span>", "Les photons libèrent des électrons dans une jonction P-N → CC régulier → Onduleur → Réseau CA" },
    { YT_RECAP_4,      800.06f, 23.68f, "L'ÉLECTRICITÉ EN <span foreground=\"#38bdf8\">4 IDÉES SIMPLES</span>", NULL },
};

static const YtCueTimes YT_CUES_EN = {
    .hook_snail       =  9.20f,
    .static_strike    = 23.50f,
    .batt_recharge    = 13.09f,
    .water_high_start = 21.80f,
    .water_narrow     = 24.50f,
    .volt_stack       =  9.60f,
    .ohm_2v           = 19.20f,
    .ohm_2r           = 21.40f,
    .switch_open      =  7.40f,
    .switch_close     = 17.20f,
    .series_reveal    = 14.08f,
    .series_q_dur     =  3.20f,
    .parallel_reveal  = 15.08f,
    .parallel_q_dur   =  3.20f,
    .short_drop       =  3.20f,
    .fuse_snap        = 11.90f,
    .gfci_fault       = 18.80f,
    .gfci_ground      = 20.60f,
    .gfci_part        = 25.70f,
    .gfci_leak        =  6.80f,
    .gfci_trip        = 11.60f,
    .cap_flash        = 21.28f,
    .diode_flip       = 10.24f,
    .trans_on         = 13.32f,
    .trans_and        = 27.36f,
    .scope_step1      = 10.64f,
    .scope_step2      = 17.00f,
    .scope_step3      = 24.42f,
    .recap_t          = { 6.60f, 8.20f, 9.80f, 11.40f },
};

static const YtCueTimes YT_CUES_FR = {
    .hook_snail       = 12.20f,
    .static_strike    = 25.20f,
    .batt_recharge    = 14.76f,
    .water_high_start = 27.40f,
    .water_narrow     = 30.40f,
    .volt_stack       = 10.00f,
    .ohm_2v           = 19.40f,
    .ohm_2r           = 21.50f,
    .switch_open      =  6.20f,
    .switch_close     = 14.80f,
    .series_reveal    = 14.42f,
    .series_q_dur     =  2.44f,
    .parallel_reveal  = 15.84f,
    .parallel_q_dur   =  2.82f,
    .short_drop       =  2.60f,
    .fuse_snap        = 14.80f,
    .gfci_fault       = 23.80f,
    .gfci_ground      = 25.60f,
    .gfci_part        = 30.36f,
    .gfci_leak        =  6.80f,
    .gfci_trip        = 10.20f,
    .cap_flash        = 21.26f,
    .diode_flip       = 11.68f,
    .trans_on         = 12.80f,
    .trans_and        = 26.80f,
    .scope_step1      = 12.54f,
    .scope_step2      = 20.14f,
    .scope_step3      = 26.42f,
    .recap_t          = { 6.50f, 8.30f, 10.20f, 12.10f },
};

const YtBeatSpec *yt_get_beats(void) {
    return g_yt_lang_fr ? YT_BEATS_FR : YT_BEATS;
}

const YtCueTimes *yt_get_cues(void) {
    return g_yt_lang_fr ? &YT_CUES_FR : &YT_CUES_EN;
}

typedef struct {
    const char *en;
    const char *fr;
} YtDictEntry;

static const YtDictEntry YT_FR_DICT[] = {
    // Act 1
    { "Garden Snail (~1 mm/s) — FASTER than an Electron!", "Escargot (~1 mm/s) — PLUS RAPIDE qu'un électron !" },
    { "Switch Flips ON", "L'interrupteur se ferme" },
    { "Instant Light!", "Lumière instantanée !" },
    { "1 Electron: ~0.1 mm/s", "1 électron : ~0,1 mm/s" },
    { "Nucleus (Protons + & Neutrons)", "Noyau (Protons + & Neutrons)" },
    { "Orbiting Electron (−)", "Électron en orbite (−)" },
    { "Copper Atom Core (+)", "Noyau d'atome de cuivre (+)" },
    { "Free Electron Hopping Randomly", "Électron libre sautant au hasard" },
    { "CONDUCTOR (Copper)", "CONDUCTEUR (Cuivre)" },
    { "Outer electrons roam freely", "Les électrons externes circulent librement" },
    { "INSULATOR (Rubber / Plastic)", "ISOLANT (Caoutchouc / Plastique)" },
    { "Electrons locked tightly to atoms", "Électrons solidement verrouillés aux atomes" },
    { "Push 1 In", "Poussez 1 bille" },
    { "Electric Field (~2/3 c)", "Champ électrique (~2/3 c)" },
    { "Trapped Electrons (−)", "Électrons piégés (−)" },
    { "Induced Positive Ground (+)", "Sol chargé positivement (+)" },
    { "~3,000,000 V/m Breakdown!", "Rupture à ~3 000 000 V/m !" },

    // Act 2
    { "Cathode (+)", "Cathode (+)" },
    { "Anode (−) · Chemical Pump", "Anode (−) · Pompe chimique" },
    { "Charger Reverses Pump!", "Le chargeur inverse la pompe !" },
    { "Stored Chemical Energy", "Énergie chimique stockée" },
    { "WATER CIRCUIT", "CIRCUIT D'EAU" },
    { "Pump (Pressure) · Flow Rate · Pipe Width", "Pompe (Pression) · Débit · Largeur du tuyau" },
    { "ELECTRIC CIRCUIT", "CIRCUIT ÉLECTRIQUE" },
    { "Battery (Volts) · Current (Amps) · Resistor (Ohms)", "Pile (Volts) · Courant (Ampères) · Résistance (Ohms)" },
    { "HIGHER PRESSURE / VOLTS  →  FASTER FLOW!", "PLUS DE PRESSION / VOLTS  →  DÉBIT PLUS RAPIDE !" },
    { "NARROWER PIPE / MORE OHMS  →  SLOWER FLOW!", "TUYAU PLUS ÉTROIT / PLUS D'OHMS  →  DÉBIT FREINÉ !" },
    { "1.5 VOLTS (1 Battery)", "1,5 VOLT (1 Pile)" },
    { "Gentle push → Soft orange filament", "Poussée douce → Filament orangé" },
    { "3.0 VOLTS (2 Batteries)", "3,0 VOLTS (2 Piles)" },
    { "2× push → Blazing white-hot glow!", "Poussée 2× → Blanc éclatant !" },
    { "Real Electrons (− → +)", "Vrais électrons (− → +)" },
    { "Conventional Diagrams (+ → − · 1752)", "Sens conventionnel (+ → − · 1752)" },
    { "I = V / R   (Base)", "I = V / R   (Base)" },
    { "I = 2V / R  →  2× CURRENT!", "I = 2V / R  →  COURANT × 2 !" },
    { "I = 2V / 2R  →  ½× (0.50 A)", "I = 2V / 2R  →  0,50 A (÷ 2)" },
    { "3.0 V", "3,0 V" },
    { "6.0 V", "6,0 V" },
    { "1.00 A", "1,00 A" },
    { "0.50 A", "0,50 A" },
    { "OHMS (Resistance)", "OHMS (Résistance)" },
    { "6 Ω", "6 Ω" },
    { "12 Ω", "12 Ω" },
    { "Resistor (6 Ω)", "Résistance (6 Ω)" },
    { "Narrower Bottleneck (12 Ω!)", "Couloir plus étroit (12 Ω !)" },
    { "8W LED BULB", "AMPOULE LED 8 W" },
    { "Same Wall Voltage · Tiny Current Trickle", "Même prise murale · Tout petit filet de courant" },
    { "1,500W SPACE HEATER", "RADIATEUR 1 500 W" },
    { "Same Wall Voltage · ~200× More Current!", "Même prise murale · ~200× plus de courant !" },

    // Act 3
    { "Open Air Gap → Flow Halts!", "Espace d'air ouvert → Flux stoppé !" },
    { "Closed Loop → Current Flows", "Boucle fermée → Le courant circule" },
    { "PREDICT: What happens if Bulb 1 breaks?", "PRÉDICTION : Que se passe-t-il si l'ampoule 1 grille ?" },
    { "BOTH BULBS GO OUT! (One single path broken)", "LES DEUX S'ÉTEIGNENT ! (Un seul chemin coupé)" },
    { "Bulb 1 Breaks!", "L'ampoule 1 grille !" },
    { "Bulb 1", "Ampoule 1" },
    { "Bulb 2 Shuts Off!", "L'ampoule 2 s'éteint !" },
    { "Bulb 2", "Ampoule 2" },
    { "PREDICT: Does Bulb 2 stay lit if Bulb 1 breaks?", "PRÉDICTION : L'ampoule 2 reste-t-elle allumée ?" },
    { "YES — BULB 2 STAYS BRIGHT! (Independent lane)", "OUI — L'AMPOULE 2 RESTE ALLUMÉE ! (Voie indépendante)" },
    { "Branch 1 Broken", "Branche 1 coupée" },
    { "Independent Branch 1", "Branche indépendante 1" },
    { "Branch 2 Still Flowing!", "La branche 2 continue !" },
    { "Independent Branch 2", "Branche indépendante 2" },
    { "Zero-Resistance Bypass → Fire Hazard!", "Court-circuit sans résistance → Risque d'incendie !" },
    { "Fuse Melted Cleanly → Circuit Safe!", "Fusible fondu proprement → Maison sauvée !" },
    { "Dangerous Surge Heating Wire!", "Surintensité dangereuse : le fil chauffe !" },
    { "Calibrated Thin Fuse Wire", "Fil fusible fin calibré" },
    { "Live + Neutral + Ground", "Phase + Neutre + Terre" },
    { "3rd Prong Ground: Safe Drain!", "Prise de terre : évacuation sûre !" },
    { "3rd Prong Ground Wire", "Fil de terre (3e broche)" },
    { "Fault Routed Safely → Breaker Trips!", "Défaut évacué → Le disjoncteur saute !" },
    { "Loose Wire Hits Metal Casing!", "Fil dénudé sur la carcasse métallique !" },
    { "Metal Appliance Casing", "Carcasse métallique du grille-pain" },
    { "GFCI / RCD Snapped Open (< 30 ms!)", "Différentiel déclenché (< 30 ms !)" },
    { "IMBALANCE: 5.00A Out vs 4.97A Back!", "DÉSÉQUILIBRE : 5,00 A aller vs 4,97 A retour !" },
    { "GFCI / RCD Sense Coil: 5.00A = 5.00A", "Tore différentiel : 5,00 A = 5,00 A" },
    { "Tiny 0.03A Leak Detected!", "Fuite de 30 mA (0,03 A) détectée !" },
    { "POWER CUT — HUMAN SAVED!", "COURANT COUPÉ — PERSONNE SAUVÉE !" },
    { "Instant Cutoff Relay", "Relais de coupure instantanée" },

    // Act 4
    { "Dumping Stored Energy!", "Libération brutale de l'énergie !" },
    { "Electric Field Storing Charge Across Gap", "Champ électrique stockant la charge" },
    { "DAZZLING FLASH BURST!", "FLASH ÉBLOUISSANT !" },
    { "Flash LED (Waiting)", "LED Flash (en attente)" },
    { "Battery Flipped (Reverse Bias)", "Pile retournée (Sens bloquant)" },
    { "Forward Bias (+ → −)", "Sens passant (+ → −)" },
    { "Depletion Wall Widens → BLOCKED!", "La barrière s'élargit → BLOQUÉ !" },
    { "One-Way Check Valve OPEN", "Clapet anti-retour OUVERT" },
    { "Silver Cathode Band", "Anneau argenté (Cathode)" },
    { "GATE = ON (1) → Bridge Open!", "GRILLE = 1 → Canal conducteur ouvert !" },
    { "GATE = OFF (0) → Blocked", "GRILLE = 0 → Passage bloqué" },
    { "SOURCE", "SOURCE" },
    { "DRAIN", "DRAIN" },
    { "AND GATE:  A (1)  AND  B (1)  →  OUTPUT = 1!", "PORTE ET :  A (1)  ET  B (1)  →  SORTIE = 1 !" },
    { "AND GATE:  A (1)  AND  B (0)  →  OUTPUT = 0", "PORTE ET :  A (1)  ET  B (0)  →  SORTIE = 0" },
    { "AND GATE:  A (0)  AND  B (0)  →  OUTPUT = 0", "PORTE ET :  A (0)  ET  B (0)  →  SORTIE = 0" },
    { "Input A = 1 (ON)", "Entrée A = 1" },
    { "Input A = 0 (OFF)", "Entrée A = 0" },
    { "Input B = 1 (ON)", "Entrée B = 1" },
    { "Input B = 0 (OFF)", "Entrée B = 0" },
    { "OUTPUT = 1", "SORTIE = 1" },
    { "OUTPUT = 0", "SORTIE = 0" },
    { "DIRECT CURRENT (DC)", "COURANT CONTINU (CC)" },
    { "One-Way Steady Stream (Batteries & Chips)", "Flux régulier à sens unique (Piles & Puces)" },
    { "ALTERNATING CURRENT (AC)", "COURANT ALTERNATIF (CA)" },
    { "Back & Forth 50–60× / sec (Wall Outlets)", "Allers-retours 50–60× / sec (Prises murales)" },
    { "LIVE OSCILLOSCOPE", "OSCILLOSCOPE EN DIRECT" },
    { "STAGE 1: WALL AC", "ÉTAPE 1 : SECTEUR CA" },
    { "120V / 230V High-Voltage AC Wave", "Onde alternative 230 V / 120 V du mur" },
    { "STAGE 2: TRANSFORMER", "ÉTAPE 2 : TRANSFO" },
    { "Stepped Down to Gentle Low-Voltage AC", "Tension abaissée en douce onde alternative" },
    { "STAGE 3: 4-DIODE BRIDGE", "ÉTAPE 3 : PONT DE DIODES" },
    { "Negative Halves Flipped Upward (Pulsing DC)", "Vagues négatives retournées vers le haut" },
    { "STAGE 4: SMOOTH 5.0V DC", "ÉTAPE 4 : 5,0 V CONTINU" },
    { "Capacitor Fills Valleys → Rock-Steady 5V DC!", "Le condensateur lisse les creux → 5 V ultra-plats !" },
    { "Wall AC Input", "Entrée CA murale" },
    { "Step-Down Transformer", "Transformateur abaisseur" },
    { "4-Diode Bridge", "Pont de 4 diodes" },
    { "Smoothing Capacitor", "Condensateur de lissage" },

    // Act 5 & 6
    { "Spinning Magnet Sweeps Coil", "L'aimant tournant balaye la bobine" },
    { "Naturally Generates AC!", "Génère naturellement du CA !" },
    { "Current in Coil → Magnetic Torque!", "Courant dans la bobine → Rotation !" },
    { "LOW VOLTAGE: 10V × 100A", "BASSE TENSION : 10 V × 100 A" },
    { "1,000W Delivered · MASSIVE I²R HEAT!", "1 000 W livrés · ÉNORME CHALEUR I²R !" },
    { "HIGH VOLTAGE: 1,000V × 1A", "HAUTE TENSION : 1 000 V × 1 A" },
    { "Same 1,000W · 10,000× LESS HEAT!", "Mêmes 1 000 W · 10 000× MOINS DE CHALEUR !" },
    { "Heat Loss = I² × R   →   100× Less Current = 10,000× LESS HEAT!", "Pertes = I² × R   →   100× moins de courant = 10 000× MOINS DE CHALEUR !" },
    { "4 Turns (Low V)", "4 spires (Basse tension)" },
    { "Pulsing AC Magnetic Flux", "Flux magnétique alternatif pulsé" },
    { "12 Turns (3× Higher V!)", "12 spires (Tension × 3 !)" },
    { "3-PHASE POWER (120° OFFSET)", "COURANT TRIPHASÉ (120°)" },
    { "NO RETURN WIRE NEEDED", "SANS CÂBLE DE RETOUR" },
    { "Phase A + Phase B + Phase C = 0  (Self-Balancing!)", "Phase A + Phase B + Phase C = 0  (Auto-équilibré !)" },
    { "3-Cable High-Voltage Line", "Ligne haute tension à 3 câbles" },
    { "Neighborhood Transformer", "Transformateur de quartier" },
    { "Foot 1: 10,000V", "Patte 1 : 10 000 V" },
    { "Foot 2: 10,000V → 0V Difference!", "Patte 2 : 10 000 V → Différence = 0 V !" },
    { "Grounded Pole (0V)", "Poteau à la terre (0 V)" },
    { "Photons Knock Electrons Free!", "Les photons libèrent des électrons !" },
    { "Inverter (DC → AC)", "Onduleur (CC → CA)" },
    { "Clean Power to Your Home", "Énergie propre vers votre maison" },
};

static const char *tr_fr(const char *s) {
    if (!s) return NULL;
    size_t n = sizeof(YT_FR_DICT) / sizeof(YT_FR_DICT[0]);
    for (size_t i = 0; i < n; i++) {
        if (strcmp(s, YT_FR_DICT[i].en) == 0) return YT_FR_DICT[i].fr;
    }
    return s;
}

void yt_translate_hud_fr(YtHudState *st) {
    if (!g_yt_lang_fr) return;
    st->quiz_prompt    = tr_fr(st->quiz_prompt);
    st->formula_banner = tr_fr(st->formula_banner);
    if (st->meter.enabled) {
        st->meter.formula_text = tr_fr(st->meter.formula_text);
        st->meter.v_label      = tr_fr(st->meter.v_label);
        st->meter.a_label      = tr_fr(st->meter.a_label);
        st->meter.r_label      = tr_fr(st->meter.r_label);
        st->meter.r_title      = tr_fr(st->meter.r_title);
    }
    if (st->scope.enabled) {
        st->scope.title   = tr_fr(st->scope.title);
        st->scope.badge   = tr_fr(st->scope.badge);
        st->scope.formula = tr_fr(st->scope.formula);
    }
    if (st->split.enabled) {
        st->split.left_title  = tr_fr(st->split.left_title);
        st->split.left_sub    = tr_fr(st->split.left_sub);
        st->split.right_title = tr_fr(st->split.right_title);
        st->split.right_sub   = tr_fr(st->split.right_sub);
    }
    for (int i = 0; i < st->callout_count && i < YT_MAX_CALLOUTS; i++) {
        st->callouts[i].label = tr_fr(st->callouts[i].label);
    }
}
