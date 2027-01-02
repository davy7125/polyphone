Les préférences du logiciel sont accessibles soit depuis l'[écran d'accueil](manual/index.md), soit depuis le [menu](manual/menu.md#doc_shortcuts) (raccourci clavier :kbd:`Ctrl`+:kbd:`,`).
Elles sont divisées en six sections&nbsp;:

* [Général](#doc_general)
* [Interface](#doc_interface)
* [Son](#doc_sound)
* [Clavier](#doc_keyboard)
* [Assistant IA](#doc_ai_assistant)
* [Banques de sons en ligne](#doc_repository)

Toutes les modifications sont enregistrées immédiatement.


## Général {#doc_general}


La section :guilabel:`Général` permet la modification des paramètres suivants&nbsp;:

Sortie audio
: Spécifie le système audio et le périphérique utilisés pour jouer les sons.
  Les systèmes disponibles dépendent du système d'exploitation (par exemple WASAPI et ASIO sous Windows, ALSA et JACK sous Linux, Core Audio sous macOS).
  Le choix «&nbsp;-&nbsp;» désactive la sortie audio.

Entrée audio
: Définit le périphérique enregistré par le [magnétophone](manual/soundfont-editor/toolbar.md#doc_recorder) dans le mode :guilabel:`Micro → wav`, qui n'est ouvert que lorsque le magnétophone est affiché dans ce mode.
  ASIO ne peut pas être utilisé pour l'entrée.

Taille du tampon
: Spécifie la taille du tampon audio.
  Une faible valeur induit une faible latence mais le son risque de craquer selon la performance de l'ordinateur.
  Avec la valeur :guilabel:`Défaut`, la taille dépend du système audio.

Polyphonie
: Nombre maximal de voix jouées simultanément, de 64 à 4096 (1024 par défaut).
  Une voix est un échantillon en cours de lecture&nbsp;: une note peut utiliser plusieurs voix, deux avec un échantillon stéréo par exemple.
  Au-delà de ce nombre, des notes s'estompent&nbsp;: d'abord celles qui sont relâchées, puis les plus faibles.
  Les notes qui viennent de commencer, ainsi que la note la plus grave et la note la plus aiguë parmi celles qui sont tenues, sont conservées le plus longtemps possible.

Charge du processeur
: Part maximale du temps processeur utilisée pour calculer les voix, de 20 à 100&nbsp;% (60&nbsp;% par défaut).
  Au-delà, des notes s'estompent de la même manière.
  Une valeur élevée permet de jouer plus de notes simultanément, mais le son risque de craquer.

Entrée MIDI
: Spécifie l'entrée MIDI qui contrôle le synthétiseur et le clavier virtuel.

Par ailleurs, il est possible de cocher les options suivantes&nbsp;:

Édition stéréo&nbsp;: répercuter les modifications
: Lors de l'édition d'un côté d'un échantillon stéréo, l'autre côté est automatiquement édité de la même manière.
  L'option s'applique également lors de l'édition de divisions stéréo d'un instrument&nbsp;: la division correspondant à l'autre canal (et ayant les mêmes étendues de notes et de vélocités) est éditée de la même manière.

Import d'échantillons&nbsp;: enlever le blanc au départ
: Lors de l'importation d'un échantillon, la partie silencieuse située avant l'attaque est automatiquement enlevée (même effet que l'outil «&nbsp;[Rogner](manual/soundfont-editor/tools/sample-tools.md#doc_trim)&nbsp;» avec une détection automatique du bruit de fond).

Import d'échantillons&nbsp;: enlever le blanc final
: Lors de l'importation d'un échantillon, la partie silencieuse située à la fin du son est automatiquement enlevée et remplacée par un court fondu (même effet que l'outil «&nbsp;[Rogner](manual/soundfont-editor/tools/sample-tools.md#doc_trim)&nbsp;» avec une détection automatique du bruit de fond).


![Préférences, général](images/settings_general.png "Préférences, général")


## Interface {#doc_interface}


Cette section présente des options concernant l'interface du logiciel&nbsp;:

Langue
: La langue peut être changée ici.

Nom des notes
: Les notes peuvent être nommées selon leur numéro (en accord avec la spécification MIDI), ou selon le nom du Do central (Do3, Do4 ou Do5).
  Le nom des notes peut contenir des dièses ou des bémols.

Instance unique
: Ouvre tous les fichiers dans une seule et même fenêtre.

Restaurer les onglets
: Rouvre au démarrage les banques de sons et les répertoires qui étaient ouverts à la fermeture de Polyphone, dans le même ordre, l'[écran d'accueil](manual/index.md#doc_home) restant affiché. Ceux qui ont été supprimés, renommés ou déplacés entre-temps sont ignorés.

Notifications
: Affiche sur l'[écran d'accueil](manual/index.md#doc_home) les [notifications](manual/index.md#doc_notifications) publiées sur le site web (alerte, nouvelle version, annonce, appel au soutien). Lorsque l'option est désactivée, rien n'est téléchargé.

Vue de démarrage
: Sélectionne la vue à afficher à l'ouverture d'une banque de sons parmi&nbsp;: :guilabel:`Général` (par défaut), :guilabel:`Échantillons`, :guilabel:`Échantillons - premier échantillon`, :guilabel:`Instruments`, :guilabel:`Instruments - premier instrument - Table`, :guilabel:`Instruments - premier instrument - Étendues`, :guilabel:`Instruments - premier instrument - Enveloppes, LFOs, filtre`, :guilabel:`Instruments - premier instrument - Timbre`, :guilabel:`Ensembles`, :guilabel:`Ensembles - premier ensemble - Table`, :guilabel:`Ensembles - premier ensemble - Étendues`. Pour le premier instrument ou ensemble, la dernière partie désigne la page affichée&nbsp;: [table](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table), [éditeur d'étendues](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range), [enveloppes, LFOs et filtre](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_envelope) ou [vue du timbre](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_timbre).

Ordonner les divisions
: L'ordre des divisions au sein d'un instrument ou d'un ensemble peut être changé ici&nbsp;: :guilabel:`par étendue de notes`, :guilabel:`par étendues de vélocités`, :guilabel:`alphabétiquement` ou :guilabel:`non` (ordre de création).

Style
: Le style des éléments de l'interface.
  Le style :guilabel:`Fusion` est celui par défaut et d'autres peuvent être proposés selon le système d'exploitation (Adwaita, Windows, macOS…).

Couleurs
: Différents jeux de couleurs prédéfinis sont disponibles pour personnaliser l'apparence de Polyphone.
  Une sélection manuelle des couleurs du texte, de la fenêtre, des boutons, de la sélection et des listes est aussi possible.
  Les couleurs ne peuvent être modifiées qu'avec les styles :guilabel:`Fusion` et :guilabel:`Windows`.

Bordures de fenêtre
: Affiche ou masque les bordures de fenêtre pour gagner de la place sur l'écran (non disponible sous macOS).
  Sans bordures, les fenêtres du clavier virtuel, du magnétophone et du lecteur MIDI se déplacent en faisant glisser leur bandeau, qui affiche leur titre et un bouton de fermeture, et se redimensionnent en faisant glisser leurs bords.

Décorations
: Les décorations en arrière-plan de certaines listes peuvent être désactivées pour augmenter la lisibilité.

Une modification de la langue, du nom des notes, du style, des couleurs, des bordures de fenêtre ou des décorations est appliquée au prochain démarrage du logiciel.


![Préférences, interface](images/settings_interface.png "Préférences, interface")


## Son {#doc_sound}


La section :guilabel:`Son` permet de configurer la réverbération (niveau, profondeur, atténuation et densité) et le chorus (niveau, amplitude et fréquence) du synthétiseur, ainsi que son volume général.
Le volume général peut aussi être modifié avec le contrôleur MIDI du volume si un clavier externe est connecté.
Une led à gauche de :guilabel:`Réverbération` et de :guilabel:`Chorus` active ou désactive chaque effet sans perdre ses réglages.
Ces réglages peuvent aussi être modifiés dans la fenêtre du [clavier virtuel](manual/soundfont-editor/toolbar.md#doc_keyboard_effects) tout en jouant&nbsp;: une modification est progressive et n'interrompt pas les notes en cours.

Le modulateur par défaut modifiant la fréquence de coupure du filtre ayant été modifié entre les versions 2.01 et 2.04 des spécifications sf2, il est possible de définir ici quel comportement utiliser&nbsp;:

* :guilabel:`auto` (par défaut)&nbsp;: le comportement pour lequel chaque banque de sons a été faite est trouvé à l'ouverture. La recherche se base sur les modulateurs qui remplacent ce modulateur par défaut dans les instruments et les presets, et non sur la version inscrite dans le fichier. SoundFont 2.04 est utilisé si rien ne permet de trancher. Le modulateur n'est pas défini pour un fichier en version 2.00, qui ne le comporte pas&nbsp;;
* :guilabel:`SoundFont 2.01`&nbsp;: utilisation de la règle «&nbsp;abaisser la fréquence du filtre en tenant compte de la vélocité SI la vélocité est inférieure à 64&nbsp;» (on entend ici un écart net et problématique entre les vélocités 63 et 64)&nbsp;;
* :guilabel:`SoundFont 2.04`&nbsp;: utilisation de la règle «&nbsp;abaisser la fréquence du filtre en tenant compte de la vélocité&nbsp;» (plus d'écart)&nbsp;;
* :guilabel:`désactivé`&nbsp;: ce modulateur par défaut n'est pas défini.

Ce réglage n'a pas d'effet sur une banque de sons ayant ses propres [modulateurs par défaut](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod).


![Préférences, son](images/settings_sound.png "Préférences, son")


## Clavier {#doc_keyboard}


Les touches du clavier de l'ordinateur assignées pour contrôler le [clavier virtuel](manual/soundfont-editor/toolbar.md#doc_keyboard) sont définies dans la section :guilabel:`Clavier`.
Les hauteurs de notes peuvent être augmentées ou diminuées octave par octave grâce au réglage :guilabel:`Premier Do`.

L'accordage du synthétiseur se règle dans la partie :guilabel:`Accordage`, également affichée dans le [clavier virtuel](manual/soundfont-editor/toolbar.md#doc_keyboard_tuning)&nbsp;:

:guilabel:`Diapason`
: Une note de La#3 à La4 et sa fréquence&nbsp;: cette note sonne à cette fréquence quel que soit le tempérament.
  La fréquence est comprise entre 390 et 470&nbsp;Hz pour le La4 (440&nbsp;Hz par défaut), et dans les mêmes proportions pour les autres notes.

:guilabel:`Transposition`
: Transposition en demi-tons (de -12 à +12) des notes jouées avec le clavier virtuel, le clavier de l'ordinateur ou une entrée MIDI.

:guilabel:`Tempérament`
: Tempérament égal (par défaut), l'un des 226 tempéraments et gammes classés par catégories (tempéraments historiques, gammes occidentales, gammes d'autres traditions musicales, divisions égales de l'octave…), ou le tempérament personnalisé.
  :guilabel:`Tonalité` transpose le tempérament ou la gamme pour que sa tonique soit la note choisie.

Le clavier en dessous montre l'accord fin de chaque note en cents par rapport au tempérament égal, un point marquant la tonalité&nbsp;:

* une valeur se modifie avec la molette de la souris ou un glissement vertical (plus finement avec :kbd:`Ctrl`) et revient à 0 par un double clic, le tempérament affiché devenant alors le tempérament personnalisé&nbsp;;
* le menu contextuel d'une note change son utilisation (:guilabel:`Note utilisée`) et y place la tonalité (:guilabel:`Tonalité sur cette note`)&nbsp;;
* les notes inutilisées par une gamme sont grisées&nbsp;: elles ne sont pas jouées, sauf si :guilabel:`Jouer aussi les notes inutilisées` est coché&nbsp;;
* la valeur de la note du diapason est orange lorsqu'elle n'est pas nulle&nbsp;: cette note garde la fréquence du diapason, toutes les notes étant décalées pour compenser son accord fin.

Les boutons à droite rétablissent les valeurs par défaut du diapason et de la transposition, et du tempérament.
Le diapason et le tempérament peuvent également être modifiés par des messages MIDI RPN (accord fin général, sélection du programme d'accordage et sélection de la banque d'accordage).


![Préférences, clavier](images/settings_keyboard.png "Préférences, clavier")


## Assistant IA {#doc_ai_assistant}


La section :guilabel:`Assistant IA` permet d'autoriser un assistant IA compatible avec le Model Context Protocol (MCP), comme Claude, à parcourir, modifier et analyser les banques de sons ouvertes dans Polyphone.
Ses modifications apparaissent immédiatement dans l'éditeur et peuvent être annulées comme toute autre modification.

Autoriser les assistants IA à accéder aux banques de sons ouvertes
: Démarre le serveur MCP de Polyphone (désactivé par défaut).
  La ligne en dessous indique l'état du serveur et son adresse, par exemple «&nbsp;Serveur démarré, adresse&nbsp;: http://127.0.0.1:8642/mcp&nbsp;».
  Le serveur n'accepte que les connexions venant de cet ordinateur.

Port
: Port du serveur, 8642 par défaut.
  Un autre port peut être choisi si celui-ci est déjà utilisé par un autre logiciel.

Commande ajoutant Polyphone à Claude Code
: Commande à exécuter dans un terminal pour que Claude Code puisse utiliser Polyphone.
  Le bouton :guilabel:`Copier` la copie dans le presse-papiers.

Fonctions disponibles pour l'IA
: Liste des fonctions que l'assistant peut appeler, regroupées en quatre catégories&nbsp;: :guilabel:`Navigation`, :guilabel:`Édition`, :guilabel:`Outils` et :guilabel:`Analyse du son`.
  Leurs descriptions sont celles que lit l'assistant, en anglais.

Le tutoriel «&nbsp;[Modifier des banques de sons avec Claude](tutorials/edit-soundfonts-with-claude.md)&nbsp;» explique comment connecter Claude à Polyphone et donne des exemples de demandes.


![Préférences, assistant IA](images/settings_ai_assistant.png "Préférences, assistant IA")


## Banques de sons en ligne {#doc_repository}


L'adresse mail et le mot de passe d'un compte peuvent être entrés ici pour lier Polyphone à ce compte, un [compte Premium](premium) permettant de débloquer l'ensemble du [dépôt en ligne](manual/online-repository.md).
Après une connexion réussie, Polyphone se connecte automatiquement au compte à chaque démarrage, jusqu'à l'utilisation du bouton :guilabel:`Se déconnecter`.

Le répertoire utilisé pour les téléchargements de banques de sons depuis le [dépôt](manual/online-repository.md) peut aussi être changé ici.


![Préférences, banques de sons en ligne](images/settings_repository.png "Préférences, banques de sons en ligne")



*[JACK]: JACK Audio Connection Kit
*[ASIO]: Audio Stream Input/Output
*[MIDI]: Musical Instrument Digital Interface