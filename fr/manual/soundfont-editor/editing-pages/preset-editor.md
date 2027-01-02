En sélectionnant au moins un ensemble dans l'[arborescence](manual/soundfont-editor/tree.md), l'éditeur d'ensembles apparaît.
Un ensemble est une combinaison d'un ou plusieurs instruments et est l'élément visible depuis l'extérieur d'une [banque de sons](manual/annexes/the-different-soundfont-formats.md#doc_sf2).

Tout comme l'[éditeur d'instruments](manual/soundfont-editor/editing-pages/instrument-editor.md), vous y retrouverez plusieurs parties&nbsp;:

* la [table](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table),
* l'[éditeur d'étendues](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range) lorsque le bouton :guilabel:`Éditer les étendues` de la [barre d'outils](manual/soundfont-editor/toolbar.md#doc_view) est sélectionné,
* la [section des modulateurs](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_modulator).


![Éditeur d'ensembles](images/edit_preset.png "Éditeur d'ensembles")


Si un seul ensemble est sélectionné, la page permet l'édition des paramètres globaux ainsi que des paramètres de toutes les divisions.
Dans le cas où plusieurs ensembles sont sélectionnés, les paramètres globaux de chacun de ces ensembles peuvent être édités.


## Différences avec les instruments {#doc_diff}


Les paramètres édités ici sont relatifs alors que les paramètres des instruments sont, sauf cas particulier, absolus.
Les valeurs des paramètres d'un ensemble sont additionnées ou multipliées (selon le paramètre) aux paramètres des instruments qui le composent.
Pour cette raison, une atténuation (ou tout autre paramètre) peut être négative au niveau des ensembles, ce qui n'est pas le cas au niveau des instruments.
Certains paramètres ne sont pas éditables au niveau des ensembles&nbsp;:

* lecture en boucle,
* note de base,
* classe exclusive,
* note fixe,
* vélocité fixe,
* les quatre offsets.

Un ensemble est identifié par un numéro d'ensemble et un numéro de banque, cette combinaison étant unique et ajustable sous la table d'édition des paramètres.
Chaque banque contient jusqu'à 128 ensembles (numérotés de 0 à 127).

La dernière banque (128) est habituellement utilisée pour les kits de percussion.


### LSB de la banque {#doc_lsb}


Le numéro de banque est celui que choisit le contrôleur MIDI 0, aussi appelé MSB.
Le bouton :guilabel:`+ LSB`, à côté du numéro de banque, affiche un second numéro compris entre 0 et 127&nbsp;: le LSB de la banque, choisi par le contrôleur MIDI 32.
Il est utilisé par exemple par le [standard XG](manual/annexes/midi-standards.md#doc_xg) pour proposer des variantes d'un instrument.
Dès qu'un ensemble de la banque de sons utilise un LSB, celui-ci est affiché pour tous les ensembles, et écrit en petits caractères après le numéro de banque dans les listes.

De nombreux lecteurs ne peuvent pas jouer un ensemble dont le LSB est différent de 0&nbsp;: ne l'utilisez que si la banque de sons est destinée à un lecteur compatible.
Dans Polyphone et son [plugin](manual/plugin.md), lorsque le LSB demandé par un message MIDI n'existe pas dans la banque de sons, l'ensemble de la même banque sans LSB est joué.
