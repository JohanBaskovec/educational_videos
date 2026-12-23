# Comment fonctionnent les haut-parleurs et les casques audio ?
**Narration complète — Édition YouTube 16:9 (Français)**

- **Voix cible :** Gemini TTS (`gemini-3.8-flash-tts`, voix `fr-fr-tutor-6`)
- **Durée cible :** ~14 min 30 s (strictement sous 16 min), découpable en 2 parties (~7 min 15 s chacune)
- **Équilibre :** 50 % Software & Traitement du signal / 50 % Hardware, Acoustique & Casques
- **Signature interactive :** 2 énigmes (pauses de 3,5 s) + 5 démonstrations audio C11 en direct

---

## OUVERTURE — Le paradoxe de la membrane unique

### `SC00_HOOK` · Ouverture (`seg01_hook_act1`)
> **3D Blender :** Gros plan macro sur une membrane de haut-parleur qui vibre au ralenti. La caméra recule à travers des molécules d'air, puis plonge dans un câble jusqu'à un tableau de nombres en RAM (`-14203, 8912, 24510...`).

Lancez un morceau de musique dans votre casque. Au même instant, vous entendez une voix, une guitare, une basse profonde et des cymbales brillantes. Pourtant, ouvrez un haut-parleur : il n'y a ni cordes, ni tambour, ni flûte. Juste une simple membrane qui ne sait faire qu'avancer et reculer.

Plus fou encore : dans la mémoire de votre téléphone ou de votre ordinateur, toute cette chanson n'est qu'une banale liste de nombres. Comment une suite de chiffres et un simple cône collé à un aimant peuvent-ils recréer tout un orchestre ?

Suivons le voyage complet d'un son, depuis les zéros et les uns en mémoire jusqu'aux vibrations qui frappent votre tympan.

---

## ACTE 1 — Qu'est-ce que le son ? (La physique de l'air)

### `SC01_AIR_MOLECULES` · Ondes de pression 3D (`seg01_hook_act1`)
> **3D Blender :** Nuage 3D de molécules d'air devant une membrane. Une molécule dorée vibre sur place pendant que les zones bleues/rouges de compression filent vers la droite. Un graphe de pression se trace en synchronisation dessous.

Le son n'est pas une matière invisible qui jaillit d'une enceinte : c'est une vague de pression dans l'air.

Quand une membrane avance, elle comprime les molécules d'air devant elle. Quand elle recule, elle crée une dépression. Chaque molécule bouscule sa voisine, et l'onde file à trois cent quarante-trois mètres par seconde. Regardez cette molécule dorée : elle ne traverse jamais la pièce, elle vibre simplement sur place. Mesurée au fil du temps en un point fixe, cette alternance de compressions et de dépressions dessine une onde sonore.

### `SC02_FREQ_AMP` · Fréquence et Amplitude (`seg01_hook_act1`)
> **3D Blender :** Split-screen : à gauche membrane lente (`60 Hz`, vagues espacées), à droite membrane rapide (`4 000 Hz`, vagues serrées) + jauge d'amplitude en dB.

Cette onde a deux paramètres clés. La fréquence, en hertz, compte les allers-retours par seconde : vingt hertz donnent une basse profonde, dix mille hertz un son aigu cristallin. Notre oreille perçoit de vingt à vingt mille hertz. L'amplitude, elle, représente la force de la poussée : plus la vague est haute, plus le volume en décibels est élevé.

### `SC03_FOURIER_SUPERPOSITION` · Le secret de la membrane unique (`seg01_hook_act1` → **DÉMO AUDIO 1** → `seg02_act1_end`)
> **3D Blender :** Des sinusoïdes 3D colorées (fondamentale + harmoniques) s'additionnent en une courbe complexe unique qui pilote exactement une seule membrane.

Mais comment une seule courbe peut-elle contenir plusieurs instruments ? Par superposition. Dans l'air, deux ondes qui se croisent ne se bloquent pas : leurs pressions s'additionnent. Un son pur à deux cent vingt hertz est une vague lisse, mais un vrai instrument y superpose des multiples appelés harmoniques qui forgent son timbre. Écoutez-les s'empiler une par une.

> **[DÉMO AUDIO 1 — 3,8 s]** *Synthèse additive C11 : onde pure 220 Hz → ajout progressif des harmoniques 2, 3, 4, 5 → timbre riche fusionné avec une grosse caisse.*

`[seg02_act1_end]`

Ajoutez une voix, une guitare et une batterie : leurs pressions se fondent toutes en une unique courbe somme. Votre haut-parleur n'a besoin que de reproduire cette seule trajectoire ; votre cerveau démêle ensuite instantanément chaque instrument.

---

## ACTE 2 — Côté Software : comment le son vit en mémoire

### `SC04_SAMPLING_NYQUIST` · L'échantillonnage et Nyquist (`seg03_act2_sampling`)
> **3D Blender :** Un laser vertical capture des points sur une courbe fluide à `44 100 Hz`. Puis la fréquence chute sous le signal : la courbe reconstruite se tord en une fausse note grave (aliasing).

Passons côté logiciel. Une onde réelle est continue, mais un ordinateur ne stocke que des nombres finis. Pour numériser un son, on utilise deux étapes : l'échantillonnage et la quantification.

L'échantillonnage mesure la hauteur de la vague à cadence fixe, comme les images d'un film. Sur un CD, on prend quarante-quatre mille cent mesures par seconde ; en studio et en vidéo, quarante-huit mille. Pourquoi ? Selon le théorème de Nyquist-Shannon, il faut échantillonner au moins deux fois plus vite que la plus haute fréquence voulue. Pour couvrir les vingt mille hertz humains, quarante-quatre mille cent hertz suffisent pour reconstruire le signal sans perte. Trop lent, et les aigus se déguisent en fausses notes graves métalliques : c'est l'aliasing, comme une roue de voiture qui semble tourner à l'envers en vidéo.

### `SC05_QUANTIZATION_BITS` · La quantification (`seg03_act2_sampling` → **DÉMO AUDIO 2** → `seg04_act2_formats`)
> **3D Blender :** Grille horizontale sur l'onde : 8 marches (`3-bit`) → 256 marches (`8-bit`) → `65 536` marches (`16-bit`), avec visualisation de l'erreur d'arrondi.

Ensuite, la quantification arrondit chaque mesure au barreau numérique le plus proche. En huit bits, on n'a que deux cent cinquante-six niveaux : les arrondis créent un souffle audible, le bruit de quantification. En seize bits, on passe à soixante-cinq mille cinq cent trente-six niveaux, des entiers de moins trente-deux mille sept cent soixante-huit à plus trente-deux mille sept cent soixante-sept. En studio vingt-quatre bits, plus de seize millions de niveaux.

Écoutez la différence en direct : un extrait normal, puis réduit à six kilohertz, et enfin écrasé en trois bits.

> **[DÉMO AUDIO 2 — 4,8 s]** *Boucle claire `48 kHz / 16-bit` (1,6 s) → `6 kHz` aliasing (1,6 s) → `3-bit` grésillement de quantification (1,6 s).*

`[seg04_act2_formats]`

### `SC06_PCM_MEMORY` · Le format PCM en RAM (`seg04_act2_formats`)
> **3D Blender :** Barrette de RAM ouverte révélant un flux entrelacé `[G][D][G][D]` (bleu/orange) avec valeurs hexadécimales et décimales dans le HUD.

Un fichier WAV non compressé en mémoire, c'est exactement cela : du P-C-M brut. Un simple tableau d'entiers entrelacés — un nombre pour l'oreille gauche, un pour la droite — quarante-quatre mille cent fois par seconde, soit environ dix méga-octets par minute en qualité CD.

### `SC07_COMPRESSION_MP3` · FLAC vs MP3 / AAC / Opus (`seg04_act2_formats`)
> **3D Blender :** Spectre FFT 3D : un pic puissant projette une courbe d'ombre psychoacoustique qui efface les petites barres voisines pendant que le fichier passe de `10 Mo` à `1 Mo`.

Pour le streaming, on compresse ce tableau. Les formats sans perte comme le FLAC repèrent les régularités mathématiques pour diviser la taille par deux sans perdre un seul bit.

Les formats avec perte — MP3, AAC ou Opus — exploitent la psychoacoustique, les limites de notre propre oreille. Quand un son fort retentit à une fréquence, votre cerveau devient temporairement sourd aux sons faibles juste à côté : c'est l'effet de masquage. L'algorithme supprime ces fréquences inaudibles et divise le poids du fichier par dix presque sans différence perceptible.

### `SC08_OS_MIXER_QUIZ1` · Le mixeur audio de l'OS + Énigme 1 (`seg04_act2_formats` → **PAUSE QUIZ 1** → `seg05_act2_quiz1_ans`)
> **3D Blender :** Trois flux `float32` (`-1.0` à `+1.0`) venant de Musique, Jeu et Discord s'additionnent en temps réel. Deux grands sommets s'approchent de la ligne rouge `+1.0`.

À la lecture, le logiciel décompresse le fichier en P-C-M brut. Si vous avez un jeu, de la musique et un appel ouverts ensemble, le système d'exploitation convertit chaque flux en nombres décimaux entre moins un et plus un, puis les additionne simplement, échantillon par échantillon.

Première énigme : que se passe-t-il si deux sons forts s'additionnent et dépassent la limite maximale de plus un avant d'atteindre la carte son ? Trois secondes pour deviner.

> **[PAUSE QUIZ 1 — 3,5 s]** *Compte à rebours non-spoiler (`3… 2… 1…`). Les deux courbes fusionnées frôlent le plafond `+1.0`.*

`[seg05_act2_quiz1_ans]`

Le système tranche net tout ce qui dépasse. Le sommet rond de l'onde devient un plateau tout plat : c'est l'écrêtage numérique, ou clipping. Ces angles brutaux injectent aussitôt des harmoniques stridentes : la fameuse saturation qui gratte les oreilles.

### `SC09_RING_BUFFER_DMA` · Le Ring Buffer et le DMA (`seg05_act2_quiz1_ans`)
> **3D Blender :** Anneau mémoire 3D. Une tête CPU écrit par rafales irrégulières ; une tête DMA lit à vitesse constante implacable. Quand le CPU fige, la lecture tombe dans une case vide → étincelle rouge et craquement.

Dernière étape logicielle : le tampon circulaire, ou ring buffer. Votre processeur travaille par à-coups entre l'affichage, le réseau et vos applications. La carte son, elle, exige un nouvel échantillon toutes les vingt microsecondes, sans jamais attendre.

Le processeur remplit donc en avance un petit anneau en mémoire contenant quelques millisecondes d'audio, tandis qu'un contrôleur matériel appelé D-M-A le vide à cadence parfaite. Si votre ordinateur sature trop longtemps, l'anneau se vide : c'est un buffer underrun, et vous entendez immédiatement un clic ou un grésillement sec.

---

## ACTE 3 — Le pont Numérique → Analogique : DAC & Amplificateur

### `SC10_I2S_CLOCK` · Bus I2S et horloge (`seg06_act3_dac`)
> **3D Blender :** Macro PCB : un quartz vibrant synchronise un train de bits `0/1` filant sur trois pistes dorées (`BCLK`, `LRCLK`, `DATA`) vers la puce DAC.

Nos nombres quittent enfin la mémoire sur un bus série dédié, souvent appelé I-deux-S, rythmé par une horloge à quartz ultra-précise. Chaque battement d'horloge garantit que chaque échantillon est converti à la microseconde exacte.

### `SC11_DAC_RECONSTRUCTION` · À l'intérieur du DAC (`seg06_act3_dac`)
> **3D Blender :** Boîtier DAC en transparence : réseau de résistances R-2R, puis flux ultra-rapide 1-bit Sigma-Delta traversant un filtre passe-bas pour ressortir en sinusoïde parfaitement lisse.

Voici le traducteur : le D-A-C, convertisseur numérique-analogique. Dans une architecture classique en échelle R-deux-R, chaque bit actionne un interrupteur qui ajoute la moitié de la tension du bit précédent pour former la tension voulue. Les smartphones modernes utilisent plutôt des puces Sigma-Delta : elles basculent un seul bit des millions de fois par seconde et en tirent la moyenne.

Cassons au passage un mythe très répandu : non, le son numérique ne sort pas en « escalier » crénelé ! Juste après la conversion, un filtre passe-bas de reconstruction supprime toutes les fréquences au-dessus de vingt kilohertz — exactement les angles vifs des marches. Mathématiquement, une seule courbe lisse peut passer par ces points : l'onde analogique reconstruite est parfaitement fluide.

### `SC12_AMP_CLASS_AB` · L'amplificateur analogique (`seg06_act3_dac`)
> **3D Blender :** Signal fragile (`1 V`) pilotant des transistors branchés sur une alimentation musclée (`±24 V`) pour sculpter une grande onde de courant.

Ce signal reste pourtant minuscule — un ou deux volts, quelques milliwatts — bien trop faible pour bouger un haut-parleur. L'amplificateur prend le relais : telle une valve branchée sur l'alimentation, ses transistors utilisent le petit signal du D-A-C pour sculpter un courant puissant de forme identique. En classe A-B classique, c'est très fidèle, mais une grande partie de l'énergie se perd en chaleur.

### `SC13_AMP_CLASS_D` · L'amplificateur Classe D (`seg06_act3_dac`)
> **3D Blender :** Deux MOSFET commutant à 400 kHz en impulsions PWM de largeur variable, suivis d'une bobine de cuivre et d'un condensateur qui lissent le signal en onde audio puissante.

C'est pourquoi smartphones, enceintes Bluetooth et amplis modernes adoptent la classe D. Ici, les transistors ne restent jamais à moitié ouverts : ils commutent des centaines de milliers de fois par seconde entre zéro et cent pour cent. Plus la tension du signal monte, plus les impulsions s'élargissent ; quand elle descend, elles rétrécissent : c'est la modulation P-W-M. Un transistor totalement ouvert ou fermé ne chauffe presque pas, ce qui porte le rendement au-delà de quatre-vingt-dix pour cent. Un petit filtre bobine-condensateur lisse ensuite ces impulsions en une puissante onde sonore.

---

*(Point de coupure naturel si la vidéo est publiée en 2 parties : Fin Partie 1 « Du fichier au courant » ~7 min 15 s / Début Partie 2 « Du courant au tympan » ~6 min 20 s)*

---

## ACTE 4 — Côté Hardware : anatomie 3D d’un haut-parleur

### `SC14_SPEAKER_EXPLODED` · Vue éclatée du haut-parleur (`seg07_act4_speaker`)
> **3D Blender :** Vue éclatée haute précision d'un haut-parleur électrodynamique : saladier en aluminium, aimant annulaire, pièce polaire en acier, entrefer, bobine mobile en cuivre émaillé, spider ondulé, cône en Kevlar, surround en caoutchouc et cache-noyau. Réassemblage en coupe à 180°.

Ce courant alternatif arrive enfin au haut-parleur. Ouvrons un transducteur électrodynamique pour voir comment l'électricité devient mouvement.

À l'arrière, un aimant permanent en ferrite ou en néodyme et des pièces en acier concentrent un champ magnétique intense dans une fente circulaire minuscule : l'entrefer. Glissée à l'intérieur, sans toucher les bords, se trouve un cylindre léger entouré de fil de cuivre : la bobine mobile, collée au fond du cône.

### `SC15_LORENTZ_VOICE_COIL` · Force de Lorentz dans la bobine (`seg07_act4_speaker`)
> **3D Blender :** Coupe transversale : lignes de champ magnétique radiales (cyan) traversant les spires de cuivre. Courant alternatif (flèches or) → vecteurs verts de force de Lorentz poussant et tirant la bobine en rythme avec l'oscilloscope.

Voici la magie de l'électromagnétisme. Le champ magnétique traverse perpendiculairement les spires de cuivre. Dès que le courant circule dans la bobine, la force de Lorentz la pousse dans l'axe. Dans un sens, le cône avance et comprime l'air ; quand le courant s'inverse, il recule et crée une dépression. Deux fois plus de courant donne deux fois plus de force pour accélérer la membrane : l'onde sonore recopie ainsi vos nombres en mémoire avec une précision microscopique.

### `SC16_SUSPENSION_CONE` · Spider, Surround et matériaux du cône (`seg07_act4_speaker`)
> **3D Blender :** Zoom sur la flexion axiale du spider ondulé et du surround en caoutchouc. Comparaison entre un cône mou qui ondule en « break-up » et un cône rigide en piston.

Pour éviter que la bobine ne frotte contre l'aimant, deux suspensions la gardent parfaitement centrée : le spider en tissu ondulé à l'arrière, et le surround en caoutchouc sur le pourtour. Ensemble, ils forment un ressort précis qui ramène toujours la membrane au centre.

Le cône, lui, doit être à la fois ultra-léger pour accélérer instantanément et ultra-rigide pour bouger d'un bloc sans se déformer — d'où l'usage de papier traité, de Kevlar, d'aluminium ou de béryllium.

### `SC17_WOOFER_TWEETER_CROSSOVER` · Enceintes 2/3 voies et filtre (`seg07_act4_speaker` → **DÉMO AUDIO 3** → `seg08_act4_quiz2_ask`)
> **3D Blender :** Enceinte 2 voies transparente : grand woofer lent en bas, petit tweeter à dôme rapide en haut, et circuit crossover au fond (bobine → woofer, condensateur → tweeter).

Un seul haut-parleur peine pourtant à couvrir toutes les fréquences. Un grand cône déplace beaucoup d'air pour les basses à quarante hertz, mais il est trop lourd pour vibrer vingt mille fois par seconde. À l'inverse, un minuscule dôme léger brille dans les aigus, mais manque de surface pour les graves.

Les enceintes divisent donc le travail entre un woofer et un tweeter, aiguillés par un filtre appelé crossover : un condensateur laisse passer les aigus vers le tweeter en bloquant les graves, tandis qu'une bobine dirige les graves vers le woofer. Écoutez-les séparément, puis ensemble.

> **[DÉMO AUDIO 3 — 4,5 s]** *Même boucle musicale filtrée : passe-bas `< 250 Hz` (woofer, 1,5 s) → passe-haut `> 2,5 kHz` (tweeter, 1,5 s) → spectre complet (1,5 s).*

`[seg08_act4_quiz2_ask]`

### `SC18_ACOUSTIC_SHORT_QUIZ2` · Énigme 2 : le caisson acoustique (`seg08_act4_quiz2_ask` → **PAUSE QUIZ 2** → `seg09_act4_enclosure`)
> **3D Blender :** Haut-parleur nu posé sur une table sans caisse. Surpression rouge devant, dépression bleue derrière.

Deuxième énigme : retirez ce haut-parleur de sa boîte en bois et faites-le jouer nu sur une table. Les basses deviennent-elles plus fortes sans obstacle, ou disparaissent-elles presque complètement ? Trois secondes pour deviner.

> **[PAUSE QUIZ 2 — 3,5 s]** *Compte à rebours non-spoiler (`3… 2… 1…`). Les ondes avant et arrière s'enroulent autour du bord du saladier.*

`[seg09_act4_enclosure]`

Elles disparaissent presque totalement ! Quand le cône avance, il crée une surpression devant et une dépression identique derrière. Aux basses fréquences, l'air comprimé contourne aussitôt le bord pour combler le vide arrière : les deux ondes s'annulent. C'est un court-circuit acoustique.

### `SC19_ENCLOSURE_BASS_REFLEX` · Caisson clos vs Bass-Reflex (`seg09_act4_enclosure`)
> **3D Blender :** Split-screen en coupe : à gauche caisson clos rempli de laine amortissante ; à droite enceinte Bass-Reflex avec tube d'évent où l'air résonne et ressort en phase avec la membrane.

D'où l'utilité vitale du caisson. Une enceinte close emprisonne simplement l'onde arrière et l'absorbe dans de la laine acoustique. L'enceinte bass-reflex ajoute un tunnel calibré, l'évent : la colonne d'air à l'intérieur oscille comme une masse sur le ressort d'air du caisson — un résonateur de Helmholtz, comme quand vous soufflez sur une bouteille. À sa fréquence d'accord, elle renvoie l'onde arrière vers l'avant en rythme avec le cône, renforçant naturellement les graves.

---

## ACTE 5 — Casques audio & Intra-auriculaires : la physique miniaturisée

### `SC20_PRESSURE_CHAMBER` · Le secret des basses dans un écouteur (`seg10_act5_headphones`)
> **3D Blender :** Coupe stylisée d'un conduit auditif scellé par un écouteur intra-auriculaire de 10 mm, comparé à l'échelle d'un salon entier.

Alors comment un minuscule écouteur de dix millimètres descend-il à vingt hertz sans un énorme caisson ? Grâce à l'étanchéité. Dans un salon, une enceinte doit pousser des dizaines de milliers de litres d'air. Dans un écouteur bien scellé, la membrane ne comprime que quelques millilitres d'air piégés contre votre tympan. Dans cette minuscule chambre de pression, un mouvement imperceptible suffit à créer des basses profondes — et la moindre fuite d'air fait aussitôt chuter les graves.

### `SC21_PLANAR_MAGNETIC` · Planar-Magnétique (`seg10_act5_headphones`)
> **3D Blender :** Coupe éclatée d'un casque Planar-Magnétique : film translucide ultra-fin parcouru d'un circuit conducteur doré en zigzag pris entre deux grilles d'aimants parallèles.

Cette petite échelle permet des architectures exotiques. Les casques planaires-magnétiques remplacent le cône par un film plus fin qu'un cheveu, sur lequel est imprimé un circuit conducteur en zigzag, pris en sandwich entre deux grilles d'aimants. Toute la surface reçoit la force de Lorentz en même temps : la membrane reste parfaitement plate, avec une distorsion infime et une précision remarquable.

### `SC22_BALANCED_ARMATURE` · Armature équilibrée (`seg10_act5_headphones`)
> **3D Blender :** Macro transparente d'un micro-transducteur Balanced Armature (taille grain de riz) : languette métallique en U basculant dans une bobine entre deux aimants pour actionner une micro-membrane.

Dans les intra-auriculaires professionnels, on trouve aussi l'armature équilibrée : dans un boîtier grand comme un grain de riz, une languette magnétique suspendue dans une bobine bascule comme une micro-balançoire pour animer une petite membrane. Certains écouteurs en logent jusqu'à huit par oreille, chacun dédié à sa propre bande de fréquences.

### `SC23_OPEN_VS_CLOSED` · Casque ouvert vs casque fermé (`seg10_act5_headphones`)
> **3D Blender :** Split-screen en coupe : casque fermé (coque pleine, ondes réfléchies, isolation) vs casque ouvert (grille ajourée, ondes évacuées librement, scène large).

Enfin, la coque du casque joue le rôle du caisson. Un casque fermé isole du bruit extérieur et renforce les graves, au prix de réflexions internes dans la coque. Un casque ouvert remplace la coque par une grille ajourée : l'onde arrière s'échappe librement, offrant un son beaucoup plus naturel et aéré, mais sans aucune isolation.

---

## ACTE 6 — La magie moderne : ANC, Bluetooth & Audio Spatial

### `SC24_ANC_PHASE` · Réduction de bruit active (ANC) (`seg11_act6_anc` → **DÉMO AUDIO 4** → `seg12_act6_bt_spatial`)
> **3D Blender :** Coupe d'un casque ANC : onde bleue (réacteur d'avion) captée par le micro externe → puce DSP → haut-parleur émettant l'onde miroir rouge déphasée à 180° → annulation en ligne plate devant le tympan + micro interne de correction.

Les casques modernes sont devenus de vrais mini-ordinateurs acoustiques, à commencer par la réduction de bruit active, ou A-N-C.

Des micros externes écoutent le bruit ambiant, comme un moteur d'avion. En quelques microsecondes, une puce D-S-P génère l'onde exactement inverse, déphasée de cent quatre-vingts degrés : surpression contre dépression. Devant votre tympan, les deux ondes s'additionnent pour donner zéro : c'est une interférence destructive, affinée en continu par un micro interne. Écoutez le bruit s'effacer au moment où les ondes s'alignent.

> **[DÉMO AUDIO 4 — 3,8 s]** *Grondement grave continu de cabine d'avion (1,5 s) → glissement de l'anti-onde rouge jusqu'à 180° → quasi-silence apaisant (2,3 s).*

`[seg12_act6_bt_spatial]`

L'A-N-C excelle ainsi sur les bruits graves et constants, mais laisse passer une voix ou un claquement soudain, trop rapides et imprévisibles pour être annulés à temps.

### `SC25_BLUETOOTH_CODECS` · L'ordinateur caché dans un casque Bluetooth (`seg12_act6_bt_spatial`)
> **3D Blender :** Ouverture d'un écouteur Bluetooth révélant toute la chaîne miniaturisée : antenne radio → décodeur/DSP → micro-DAC → ampli Classe D → batterie → transducteur.

Dans un casque Bluetooth, la prouesse est double : il ne reçoit pas d'onde analogique par un câble, mais des paquets numériques compressés par ondes radio — en S-B-C, A-A-C ou L-D-A-C — ce qui explique la légère latence en jeu. Juste contre votre oreille, il embarque donc une antenne, un décodeur, un D-A-C, un ampli classe D et une batterie.

### `SC26_SPATIAL_HRTF` · Audio spatial et binaural (`seg12_act6_bt_spatial` → **DÉMO AUDIO 5** → `seg13_finale`)
> **3D Blender :** Tête 3D avec sphère sonore lumineuse tournant à 360° : rayons montrant le retard en microsecondes (`ITD`), l'ombre de la tête (`ILD`) et les micro-échos du pavillon de l'oreille (`HRTF`).

Dernière illusion : comment deux simples écouteurs peuvent-ils placer un son derrière vous ou au-dessus de votre tête ? Votre cerveau utilise trois indices : un son venant de droite atteint l'oreille droite quelques centaines de microsecondes avant la gauche, légèrement plus fort à cause de l'ombre de votre tête, et surtout filtré de façon unique par les plis de votre pavillon d'oreille — la fonction H-R-T-F. En appliquant ces micro-retards et ces filtres par logiciel, on trompe totalement votre perception. Avec un casque, écoutez ce son faire le tour de votre tête.

> **[DÉMO AUDIO 5 — 4,2 s]** *Binaural C11 (ITD + ILD + filtre pinna) : carillon/percussion tournant à 360° autour de la tête (avant → droite → arrière → gauche → avant).*

`[seg13_finale]`

---

## CONCLUSION — Le voyage d'une note

### `SC27_FINALE_JOURNEY` · Plan-séquence final (`seg13_finale`)
> **3D Blender :** Plan-séquence continu ultra-fluide : `01011010` en RAM → Ring Buffer → DAC (onde dorée fluide) → Ampli Classe D → Bobine de cuivre dans l'entrefer → Force de Lorentz → Cône → Vague de molécules d'air → Tympan.

La prochaine fois que vous lancerez un morceau, imaginez cette chorégraphie qui se joue quarante-huit mille fois par seconde : des nombres en mémoire vive décodés, mixés, tamponnés, traduits en tension lisse par un D-A-C, gonflés par un amplificateur, puis convertis par l'électromagnétisme en vibrations microscopiques d'une bobine de cuivre. Une simple membrane qui pousse l'air avec assez de précision pour réveiller tout un orchestre dans votre esprit. Des mathématiques transformées en musique.
