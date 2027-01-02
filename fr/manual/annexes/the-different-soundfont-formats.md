Polyphone prend en charge plusieurs formats de banques de sons&nbsp;:

* [sf2](#doc_sf2),
* [sf3](#doc_sf3),
* [sfz](#doc_sfz),
* [dls](#doc_dls),
* [sfArk](#doc_sfark),
* [organ](#doc_organ).


## Banques de sons sf2 {#doc_sf2}


Les banques de sons au format sf2 constituent les principaux fichiers édités par Polyphone.
Chaque fichier sf2 contient au moins un instrument de musique virtuel, constitué d'échantillons audio et de nombreux paramètres.
Des paramètres définissent comment les échantillons doivent être lus partout sur le clavier, potentiellement modulés par des signaux prédéfinis ([modulateurs](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_modulator)).
Les fichiers sf2 sont construits selon une architecture à trois niveaux&nbsp;:

* [échantillons](manual/soundfont-editor/editing-pages/sample-editor.md), provenant d'une trompette ou d'un piano par exemple,
* [instruments](manual/soundfont-editor/editing-pages/instrument-editor.md), constitués d'échantillons,
* [ensembles](manual/soundfont-editor/editing-pages/preset-editor.md), constitués d'instruments.

En plus de la définition et de la configuration de ces éléments, un fichier sf2 contient des [informations générales](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md) (l'auteur, la licence et la date de création par exemple).

Les banques de sons sont utilisées par des synthétiseurs logiciels, comme <a href="http://www.fluidsynth.org/" target="_blank">FluidSynth</a>, qui sont généralement pilotés par des signaux MIDI.
Il est aussi possible d'utiliser les banques de sons au format sf2 pour écouter des fichiers MIDI avec <a href="https://sourceforge.net/projects/timidity" target="_blank">TiMidity</a>, <a href="https://www.mindwerks.net/projects/wildmidi" target="_blank">WildMIDI</a> ou QuickTime et écouter des partitions de musique avec <a href="https://musescore.org/" target="_blank">MuseScore</a>.
Du matériel tel que des sampleurs, des cartes son ou encore des synthétiseurs peut aussi prendre en charge le format .sf2.

D'autres informations sur les banques de sons peuvent être trouvées par exemple sur <a href="https://fr.wikipedia.org/wiki/SoundFont" target="_blank">Wikipedia</a>.
Les spécifications sf2 sont disponibles [ici](files/sf_specifications_v2.01.pdf) pour la version 2.01 et [là](files/sf_specifications_v2.04.pdf) pour la version 2.04.

Les [modulateurs par défaut](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod) d'une banque de sons peuvent être remplacés par sa propre liste, enregistrée dans un bloc DMOD&nbsp;: cette extension, <a href="https://github.com/spessasus/soundfont-proposals/blob/main/default_modulators.md" target="_blank">proposée en 2024</a>, est lue par FluidSynth 2.5 et ultérieur, SpessaSynth et Polyphone 2.7 et ultérieur, et ignorée par les autres synthétiseurs.


### Grandes banques de sons (extension xdta) {#doc_xdta}


Dans un fichier sf2 ou sf3, les instruments ne peuvent pas avoir plus de 65535 divisions, paramètres ou modulateurs au total, et les ensembles non plus.
Polyphone 2.8 et ultérieur peut dépasser ces limites avec l'<a href="https://github.com/spessasus/soundfont-proposals/blob/main/extended_limits.md" target="_blank">extension xdta</a>, utilisée seulement si nécessaire et après un avertissement&nbsp;: les logiciels qui ne la prennent pas en charge liront mal le fichier.
Le nombre d'échantillons et le nombre d'instruments restent limités à 65536.


### Format SFe


Le format SFe, une évolution du format sf2, n'est pas pris en charge par Polyphone 2.8&nbsp;: ces fichiers nécessitent Polyphone 3.0 ou une version ultérieure, et un message l'indique lorsqu'on ouvre l'un d'eux.


## Banques de sons sf3 {#doc_sf3}


Le format sf3, développé par <a href="https://musescore.org/" target="_blank">MuseScore</a>, est similaire en tout point au format sf2 sauf pour les [échantillons](manual/soundfont-editor/editing-pages/sample-editor.md) qui peuvent être stockés dans le format OGG (version open-source du format MP3) au lieu d'être stockés en données brutes.
La conséquence est que le format sf3 est environ 10 fois plus léger que le format sf2 pour une qualité comparable.
Dans Polyphone, la compression est activée dans les [informations générales](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_edit) de la banque de sons et chaque échantillon peut ensuite être compressé dans l'[éditeur d'échantillons](manual/soundfont-editor/editing-pages/sample-editor.md#doc_info) (la qualité de la compression peut être choisie).

Les échantillons compressés dans une banque de sons exportée dans ce format ne sont pas destinés à être réédités ultérieurement, car les compressions successives induiraient un abaissement de la qualité du son.
Ce format doit être considéré comme un produit final et est très intéressant pour les utilisateurs finaux des banques de sons car&nbsp;:

* les téléchargements sont plus rapides sur internet,
* de l'espace mémoire est économisé sur les ordinateurs,
* la combinaison MIDI + sf3 constitue une solution légère et puissante pour jouer des bandes sons (jeux vidéo, applications mobiles, …).

Contrairement au format <a href="http://www.fmjsoft.com/fmt/sf2pack.htm" target="_blank">sf2pack</a> qui répond aux mêmes problématiques, le format sf3 est entièrement open-source.
Le code source est disponible, assurant ainsi sa pérennité (évitons les erreurs commises avec sfArk ou sfPack&nbsp;!).


## Banques de sons sfz {#doc_sfz}


Le format sfz a le même but que le format sf2&nbsp;: créer un instrument de musique virtuel en disposant et en configurant des échantillons sur un clavier.
La principale différence réside dans le fait que le format sf2 consiste en un seul fichier qui contient tout, alors que le format sfz consiste en un fichier texte livré avec un ensemble d'échantillons .wav.
Étant donné que le fichier sfz est conçu pour être éditable par un humain, le principal avantage est qu'un éditeur complexe n'est pas nécessaire.
Mais un éditeur est toutefois vivement recommandé pour les gros instruments, la quantité de paramètres devenant en effet rapidement décourageante.
Par ailleurs le format sfz est défini de manière moins stricte que le format sf2&nbsp;: des différences peuvent apparaître dans la manière d'éditer et dans la manière dont les instruments sfz sont joués. Mais, par la même occasion, les capacités des instruments sfz ont été augmentées par rapport au standard sf2.


### Limitations sur l'importation sfz


* Seuls les opcodes ayant une contrepartie dans les [tables](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table) sont importés.
* L'enveloppe appliquée à la hauteur de note et au filtre étant la même dans les fichiers sf2 (Mod env), importer différentes enveloppes pour la hauteur de note et pour le filtre n'est pas possible (opcodes ``fileg_*`` et ``pitcheg_*``).
* Le LFO appliqué au volume et au filtre étant le même dans les fichiers sf2 (Mod LFO), importer différents LFOs pour le volume et le filtre n'est pas possible (opcodes ``amplfo_*`` et ``fillfo_*``).
* Le seul filtre qui peut être importé est le filtre passe-bas du deuxième ordre (``fil_type=lpf_2p``).
* Pour être importés correctement, les opcodes ``group`` et ``off_by`` doivent contenir la même valeur au sein du même groupe.

**Attention&nbsp;:** les opcodes ``width`` et ``position`` peuvent ne pas être interprétés correctement.


### Limitations sur l'exportation sfz


* Les [modulateurs](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_modulator) ne sont pour l'instant pas exportés.
* Le format sfz (version 1) n'autorisant qu'une modulation de la hauteur de note, les deux paramètres :guilabel:`Vib LFO → note (c)` et :guilabel:`Mod LFO → note (c)` ne peuvent pas être exportés simultanément.
* Une boucle 0-1 peut être exportée mais elle sera ignorée par la plupart des lecteurs sfz.
* Les échantillons 24 bits peuvent ne pas être pris en charge par certains lecteurs sfz, consultez au préalable leurs spécifications.


### En général


Les correspondances de niveaux du son (en dB), durant les processus de conversion sfz / sf2, ont été testées avec le logiciel Sforzando.
Il peut cependant subsister quelques différences.

Par ailleurs, la manière dont les paramètres varient selon la note (via :guilabel:`Note → Vol env maintien / déclin` et :guilabel:`Note → Mod env maintien / déclin`) n'a pas d'équivalent exact.
Le format sf2 utilise une loi exponentielle pour définir la durée des phases de maintien et de déclin en fonction de la note, alors que le format sfz utilise une loi linéaire.


## Fichiers DLS {#doc_dls}


Le format DLS (DownLoadable Sounds), publié par la MIDI Manufacturers Association, a le même but que le format sf2&nbsp;: un fichier unique contient des échantillons et les paramètres nécessaires pour les jouer comme des instruments de musique.
Il existe en deux niveaux&nbsp;: DLS niveau 1 (1997) et DLS niveau 2 (dont la dernière version est la 2.2).
Les fichiers DLS ont été utilisés par le synthétiseur logiciel de Windows (le fichier :file:`gm.dls`), par DirectMusic, par des jeux vidéo et par des téléphones mobiles.

La structure diffère de celle du format sf2&nbsp;: un fichier DLS contient des ondes (les échantillons) et des instruments, chaque instrument ayant une banque et un numéro de programme comme un ensemble.
Un instrument est constitué de régions, chacune jouant une onde sur une étendue de notes et de vélocités.
Les paramètres (enveloppes, LFO, filtre, modulations…) sont écrits sous la forme de connexions entre une source (par exemple un contrôleur MIDI ou un LFO), un contrôle optionnel et une destination.
Ils peuvent être définis pour l'instrument entier ou pour une seule région, les paramètres d'une région remplaçant alors ceux de l'instrument.

Polyphone importe les fichiers DLS des deux niveaux (fichiers .dls uniquement, les banques DLS intégrées dans des fichiers .rmi ou .xmf ne sont pas prises en charge) et [exporte](manual/menu.md#doc_save) les banques de sons au format DLS niveau 2.2.
Un fichier DLS importé n'est pas modifié lorsque la banque de sons est enregistrée&nbsp;: la banque de sons est enregistrée au format sf2.


### Limitations sur l'importation DLS


* Certains paramètres n'ont pas d'équivalent dans le format sf2 et sont ignorés&nbsp;: la durée d'extinction de l'enveloppe de volume, les sorties autres que la balance stéréo (canaux central, arrière et LFE), le LFO de vibrato appliqué au volume ou au filtre, et l'enveloppe de modulation appliquée au volume.
* Une note jouée à nouveau arrête la précédente dans un synthétiseur DLS, alors que les deux notes sont entendues dans un synthétiseur sf2.
* Le MSB (CC0) et le LSB (CC32) de la banque sont tous deux conservés, sauf si le MSB vaut 0&nbsp;: le LSB devient alors le numéro de banque. Si plusieurs instruments ont la même banque et le même numéro de programme, le numéro de programme de l'un d'eux est modifié.


### Limitations sur l'exportation DLS


* Un synthétiseur DLS niveau 1 joue les échantillons mais ignore les enveloppes, les LFO, le filtre et les modulations.
* Les échantillons 24 bits sont arrondis à 16 bits.
* Ne sont pas exportés&nbsp;:
  les paramètres :guilabel:`Note fixe` et :guilabel:`Vélocité fixe`,
  les divisions utilisant la [lecture en boucle](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table) «&nbsp;relâche&nbsp;»,
  les modulateurs avec la transformation «&nbsp;valeur absolue&nbsp;» ou liés à d'autres modulateurs,
  les modulateurs d'un paramètre qui n'existe pas dans le format DLS (offsets des échantillons, note vers maintien ou déclin des enveloppes…),
  les modulateurs modifiant la profondeur d'un LFO ou de l'enveloppe de modulation avec 2 sources.
* Deux modulateurs ayant les mêmes sources et la même destination mais des courbes différentes sont fusionnés.
* Seules 15 classes exclusives par ensemble peuvent être exportées.
* Le :guilabel:`Réglage de tonalité` et les modulations provenant de contrôleurs MIDI autres que CC1, CC7, CC10, CC11, CC91 et CC93 peuvent être ignorés par certains synthétiseurs DLS.


### En général


Les modulations par défaut des formats sf2 et DLS sont différentes (vélocité vers fréquence de coupure du filtre, vibrato avec la molette de modulation et la pression de canal, niveaux de réverbération et de chorus)&nbsp;: des modulateurs sont ajoutés lors des conversions pour que le son reste le même.

Les conversions ont été testées en comparant les rendus des fichiers d'origine et des fichiers convertis, ainsi qu'avec <a href="https://github.com/spessasus/spessasynth_core" target="_blank">SpessaSynth</a>, qui lit et écrit les fichiers DLS.
Peu de synthétiseurs prenant en charge le format DLS niveau 2, la manière dont certains paramètres sont joués peut différer d'un synthétiseur à l'autre.


## Archives sfArk {#doc_sfark}


Les archives sfArk, tout comme le format sf3, constituent un format utilisant la compression avec perte.
Ce qui signifie que la qualité des sons est légèrement abaissée (mais souvent imperceptible).
Ce format tend à être obsolète en raison de nombreux problèmes de conception, c'est pourquoi Polyphone ne propose que l'importation des archives sfArk et non leur exportation.


## Dispositions GrandOrgue {#doc_organ}


GrandOrgue est un logiciel dont le but principal est d'émuler des instruments tels que des orgues à tuyaux. La définition d'un orgue est faite par une série de fichiers wav, chaque fichier contenant le son d'un tuyau, et un fichier avec l'extension «&nbsp;.organ&nbsp;» qui contient tous les paramètres nécessaires pour créer un orgue basé sur tous les fichiers wav. Globalement, tous les échantillons sont associés à des touches spécifiques et sont regroupés par jeux, qui peuvent être activés ou désactivés lorsque l'on joue de l'orgue. Polyphone est capable de créer des banques de sons basées sur ce mapping mais ne prend pas en charge la conversion des banques de sons vers le format GrandOrgue.

### Limitation sur l'importation

Les transpositions ne sont pour l'instant pas prises en charge.


*[MIDI]: Musical Instrument Digital Interface
