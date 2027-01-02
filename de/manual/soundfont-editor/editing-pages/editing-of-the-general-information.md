Die Seite zur Bearbeitung der allgemeinen Informationen wird angezeigt, wenn in der [Baumansicht](manual/soundfont-editor/tree.md) die Überschrift :guilabel:`Allgemein` ausgewählt ist.
Diese Seite besteht aus drei Arten von Elementen:

* [bearbeitbaren Feldern](#doc_edit),
* nicht bearbeitbaren [allgemeinen Informationen](#doc_info),
* [Statistiken](#doc_stats) zum Soundfont.

Der Button :guilabel:`Standardmodulatoren` der [Werkzeugleiste](manual/soundfont-editor/toolbar.md#doc_view) zeigt die [Standardmodulatoren](#doc_default_mod) des Soundfonts an, der Button :guilabel:`Allgemein` zeigt wieder diese Seite an.


![Seite der allgemeinen Informationen](images/edit_general.png "Seite der allgemeinen Informationen")


## Bearbeitbare Felder {#doc_edit}


Die Bearbeitungsseite der allgemeinen Informationen bietet Felder zum Ändern der folgenden Attribute:

Titel
: Der interne Name des Soundfonts, der nicht unbedingt etwas mit dem Dateinamen zu tun haben muss.

Autor
: Der Name des Autors des Soundfonts.

Datum
: Das Erstellungsdatum der Datei (ein Kalender hilft bei der Auswahl, und sein Button :guilabel:`Heute` setzt das aktuelle Datum ein).

Produkt
: Das Produkt, für das der Soundfont gedacht ist.

Copyright
: Ein Hinweis, der auszufüllen ist, wenn die Datei urheberrechtlich geschützt ist.

Kommentare
: Informationen, die in keine der vorherigen Kategorien passen (der Text kann beliebige UTF-8-Zeichen enthalten).

Format
: Format, in dem der Soundfont gespeichert wird. :guilabel:`Standard (.sf2)` wird von allen Playern gelesen.
  :guilabel:`Komprimiert (.sf3)` ist das [sf3-Format](manual/annexes/the-different-soundfont-formats.md#doc_sf3), das nur von manchen Playern gelesen wird: Die Samples können einzeln komprimiert werden, was eine viel kleinere Datei ergibt. Der Button dafür wird dann im [Sample-Editor](manual/soundfont-editor/editing-pages/sample-editor.md) angezeigt.
  Polyphone ändert beim Speichern bei Bedarf die Dateiendung .sf2 / .sf3.

Auflösung
: Gibt an, ob die Samples mit einer Auflösung von 16 Bit oder 24 Bit gespeichert werden (im komprimierten Format immer 16 Bit).
  Bitte beachten Sie, dass 24-Bit-Samples von manchen Synthesizern nicht unterstützt werden.


## Allgemeine Informationen {#doc_info}


Die Bearbeitungsseite der allgemeinen Informationen zeigt die folgenden nicht bearbeitbaren Informationen an:

SoundFont-Format
: Version des von der Datei verwendeten [sf2-Formats](manual/annexes/the-different-soundfont-formats.md#doc_sf2).

ROM-Name und -Version
: Name und Version eines Sample-ROMs, falls eines verwendet wird.

Sound-Engine
: Name einer Sound-Engine.

Bearbeitungssoftware
: Die zur Erstellung des Soundfonts verwendete Bearbeitungssoftware.

Diese Angaben werden in einem Tooltip angezeigt, wenn sich die Maus über dem Informationssymbol am Ende der Zeile mit Autor und Datum befindet.

Dateiname und -größe
: Pfad und Name der Datei sowie ihre Größe auf dem Datenträger, angezeigt am unteren Rand des Fensters (es handelt sich um die Größe der Datei beim letzten Speichern).


## Statistiken {#doc_stats}


Gezählt werden:

* die Anzahl der [Samples](manual/soundfont-editor/editing-pages/sample-editor.md), der nicht verwendeten Samples und der doppelten Samples sowie der komprimierten Samples, wenn das Format :guilabel:`Komprimiert (.sf3)` ist,
* die Anzahl der [Instrumente](manual/soundfont-editor/editing-pages/instrument-editor.md) und der nicht verwendeten Instrumente,
* die Anzahl der [Presets](manual/soundfont-editor/editing-pages/preset-editor.md),
* die Anzahl der für die Instrumente bearbeiteten Parameter und Modulatoren,
* die Anzahl der für die Presets bearbeiteten Parameter und Modulatoren.

Der Button :guilabel:`Details` neben den Samples, Instrumenten und Presets zeigt die zugehörige [Konfigurationsübersicht](manual/soundfont-editor/configuration-summaries.md) an.

Nicht verwendete Samples und Instrumente lassen sich mit dem Werkzeug „[Nicht verwendete Elemente entfernen](manual/soundfont-editor/tools/global-tools.md#doc_unused)“ leicht entfernen.
Doppelte Samples lassen sich mit dem Werkzeug „[Duplikate bereinigen](manual/soundfont-editor/tools/global-tools.md#doc_duplicates)“ entfernen.

**Hinweis:** Das sf2-Format ist auf 65535 Parameter und 65535 Modulatoren in den Instrumenten und ebenso viele in den Presets begrenzt.
Darüber hinaus wird neben der Anzahl ein Warnsymbol angezeigt: Der Überschuss wird mit der [xdta-Erweiterung](manual/annexes/the-different-soundfont-formats.md#doc_xdta) gespeichert, die möglicherweise nicht von jeder Software unterstützt wird.



## Standardmodulatoren {#doc_default_mod}


Standardmodulatoren werden auf jedes Instrument des Soundfonts angewendet, vor den [Modulatoren](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_modulator) des Instruments: Ein Modulator eines Instruments mit denselben Quellen, demselben Ziel und derselben Transformation ersetzt einen Standardmodulator (Beschriftung :guilabel:`ersetzt StandardMod.`).

Ohne eigene Liste verwendet ein Soundfont die Standardmodulatoren des SoundFont-Formats, die angezeigt, aber nicht bearbeitet werden können: Anschlag auf Dämpfung und auf Filterfrequenz, Kanaldruck und Modulationsrad auf Vibrato, Lautstärke, Panorama, Expression, Hall, Chorus und Pitch-Rad.
Der Modulator Anschlag auf Filterfrequenz hängt von den [Sound-Einstellungen](manual/settings.md#doc_sound) ab.

Der Button :guilabel:`Anpassen` gibt dem Soundfont eine eigene Liste, die mit diesen Modulatoren beginnt und dann wie die Modulatoren eines Instruments bearbeitet wird (hinzufügen, entfernen, kopieren, einfügen, ändern).
Diese Liste ersetzt die Standardmodulatoren des SoundFont-Formats: Ein aus der Liste entfernter Modulator gilt für kein Instrument mehr, ein hinzugefügter Modulator gilt für alle.
Der Button :guilabel:`Auf die SoundFont-Standardwerte zurücksetzen` entfernt die Liste und stellt die Standardmodulatoren des Formats wieder her.

Zwei Buttons verschieben Modulatoren zwischen den Instrumenten und den Standardmodulatoren, ohne den Klang zu ändern:

* :guilabel:`Aus den Instrumenten zusammenfassen` neben :guilabel:`Anpassen`: Die Modulatoren, die bei allen Instrumenten als globale Modulatoren mit demselben Wert vorhanden sind, werden zu Standardmodulatoren des Soundfonts und aus den Instrumenten entfernt (ein Modulator mit dem Wert 0 entfernt den Standardmodulator);
* :guilabel:`In die Instrumente verschieben` neben :guilabel:`Auf die SoundFont-Standardwerte zurücksetzen`: Die Standardmodulatoren des Soundfonts werden zu globalen Modulatoren aller Instrumente, und die Standardmodulatoren des SoundFont-Formats gelten wieder, sodass die Datei in Synthesizern, die den DMOD-Chunk nicht lesen, gleich klingt.

Die Liste wird im DMOD-Chunk der sf2- und sf3-Dateien gespeichert, einer [Erweiterung des Formats](manual/annexes/the-different-soundfont-formats.md#doc_sf2), die von FluidSynth ab Version 2.5, SpessaSynth und Polyphone ab Version 2.7 (einschließlich des [Plugins](manual/plugin.md)) gelesen wird.
Andere Synthesizer ignorieren sie und wenden die Standardmodulatoren des SoundFont-Formats an.

Wird ein Instrument in einen anderen Soundfont kopiert, dessen Standardmodulatoren abweichen, werden dem Instrument globale Modulatoren hinzugefügt, damit es gleich klingt.
Der [DLS-Export](manual/annexes/the-different-soundfont-formats.md#doc_dls) konvertiert die Standardmodulatoren des Soundfonts; der sfz-Export behält nur ihre Wirkung des Anschlags auf die Lautstärke und auf die Filterfrequenz.