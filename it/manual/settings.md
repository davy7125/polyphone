Le impostazioni del software sono accessibili dalla [schermata iniziale](manual/index.md) o dal [menu](manual/menu.md#doc_shortcuts) (scorciatoia :kbd:`Ctrl`+:kbd:`,`).
Sono suddivise in sei sezioni:

* [Generale](#doc_general)
* [Interfaccia](#doc_interface)
* [Suono](#doc_sound)
* [Tastiera](#doc_keyboard)
* [Assistente IA](#doc_ai_assistant)
* [Archivio online](#doc_repository)

Tutte le modifiche vengono salvate immediatamente.


## Generale {#doc_general}


La sezione :guilabel:`Generale` permette di modificare i seguenti parametri:

Uscita audio
: Specifica il sistema audio e il dispositivo usati per riprodurre i suoni.
  I sistemi disponibili dipendono dal sistema operativo (ad esempio WASAPI e ASIO su Windows, ALSA e JACK su Linux, Core Audio su macOS).
  Scegliendo «-» si disattiva l'uscita audio.

Ingresso audio
: Specifica il dispositivo registrato dal [registratore](manual/soundfont-editor/toolbar.md#doc_recorder) nella modalità :guilabel:`Microfono → wav`, che viene aperto solo mentre il registratore è visualizzato in questa modalità.
  ASIO non può essere usato per l'ingresso.

Dimensione del buffer
: Specifica la dimensione del buffer audio.
  Un buffer piccolo comporta una latenza ridotta, ma il suono può diventare graffiante.
  Con il valore :guilabel:`Predefinito`, la dimensione dipende dal sistema audio.

Polifonia
: Numero massimo di voci suonate contemporaneamente, da 64 a 4096 (1024 per impostazione predefinita).
  Una voce è un campione in riproduzione: una nota può usare più voci, ad esempio due con un campione stereo.
  Oltre questo numero, alcune note si dissolvono: prima quelle rilasciate, poi le più deboli.
  Le note appena iniziate, così come la nota tenuta più acuta e quella più grave, vengono mantenute il più a lungo possibile.

Carico del processore
: Quota massima del tempo del processore usata per calcolare le voci, dal 20 al 100% (60% per impostazione predefinita).
  Oltre questa quota, alcune note si dissolvono allo stesso modo.
  Un valore elevato permette di suonare più note contemporaneamente, ma il suono può diventare graffiante.

Ingresso MIDI
: Specifica l'ingresso MIDI che controlla il sintetizzatore e la tastiera virtuale.

Inoltre, è possibile spuntare le seguenti opzioni:

Modifica stereo: modifica il campione collegato
: Quando si modifica un lato di un campione stereo, l'altro lato viene modificato automaticamente allo stesso modo.
  Lo stesso vale per la modifica di una divisione stereo di uno strumento: la divisione corrispondente all'altro canale (con gli stessi intervalli di note e di velocità) viene modificata allo stesso modo.

Importazione campioni: rimuovi il silenzio all'inizio
: Quando si importa un campione, qualsiasi zona vuota situata prima dell'inizio dell'attacco viene rimossa automaticamente (stesso effetto della funzione «[Taglia](manual/soundfont-editor/tools/sample-tools.md#doc_trim)» con un rilevamento automatico del rumore di fondo).

Importazione campioni: rimuovi il silenzio alla fine
: Quando si importa un campione, qualsiasi zona vuota situata alla fine del suono viene rimossa automaticamente e sostituita da una breve dissolvenza in uscita (stesso effetto della funzione «[Taglia](manual/soundfont-editor/tools/sample-tools.md#doc_trim)» con un rilevamento automatico del rumore di fondo).


![Impostazioni, generale](images/settings_general.png "Impostazioni, generale")


## Interfaccia {#doc_interface}


Questa sezione mostra le opzioni relative all'interfaccia del software:

Lingua
: Qui si può cambiare la lingua.

Nomi delle note
: Le note possono essere indicate con il loro numero (secondo la specifica MIDI) oppure in base al nome del Do centrale (C3, C4 o C5).
  I nomi delle note possono contenere diesis o bemolle.

Istanza unica
: Apre tutti i file in un'unica finestra.

Ripristina le schede
: Riapre all'avvio i soundfont e le cartelle aperti alla chiusura di Polyphone, nello stesso ordine, lasciando visualizzata la [schermata iniziale](manual/index.md#doc_home). Quelli eliminati, rinominati o spostati nel frattempo vengono ignorati.

Notifiche
: Mostra nella [schermata iniziale](manual/index.md#doc_home) le [notifiche](manual/index.md#doc_notifications) pubblicate sul sito (avviso, nuova versione, annuncio, appello al sostegno). Quando l'opzione è disattivata, non viene scaricato nulla.

Vista all'avvio
: Seleziona la vista da mostrare all'apertura di un soundfont tra le seguenti: :guilabel:`Generale` (predefinita), :guilabel:`Campioni`, :guilabel:`Campioni - primo campione`, :guilabel:`Strumenti`, :guilabel:`Strumenti - primo strumento - Tabella`, :guilabel:`Strumenti - primo strumento - Intervalli`, :guilabel:`Strumenti - primo strumento - Inviluppi, LFO, filtro`, :guilabel:`Strumenti - primo strumento - Timbro`, :guilabel:`Preset`, :guilabel:`Preset - primo preset - Tabella`, :guilabel:`Preset - primo preset - Intervalli`. Per il primo strumento o preset, l'ultima parte indica la pagina mostrata: [tabella](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table), [editor degli intervalli](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range), [inviluppi, LFO e filtro](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_envelope) o [vista del timbro](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_timbre).

Ordina le divisioni
: Qui si può cambiare l'ordine delle divisioni all'interno di uno strumento o di un preset: :guilabel:`per intervallo di nota`, :guilabel:`per intervallo di velocità`, :guilabel:`in ordine alfabetico` o :guilabel:`nessuna` (l'ordine di creazione).

Stile
: Lo stile degli elementi dell'interfaccia.
  Lo stile :guilabel:`Fusion` è quello predefinito; a seconda del sistema operativo possono esserne proposti altri (Adwaita, Windows, macOS…).

Colori
: Sono disponibili diversi set di colori predefiniti per personalizzare l'aspetto di Polyphone.
  È anche possibile scegliere manualmente i colori del testo, della finestra, dei pulsanti, della selezione e degli elenchi.
  I colori si possono cambiare solo con gli stili :guilabel:`Fusion` e :guilabel:`Windows`.

Bordi delle finestre
: Mostra o nasconde i bordi delle finestre, per risparmiare spazio sullo schermo (non disponibile su macOS).
  Senza bordi, le finestre della tastiera virtuale, del registratore e del lettore MIDI si spostano trascinando il loro banner, che ne mostra il titolo e un pulsante di chiusura, e si ridimensionano trascinandone i bordi.

Decorazioni
: Le decorazioni di sfondo in alcuni elenchi possono essere disattivate per migliorare la leggibilità.

Una modifica della lingua, dei nomi delle note, dello stile, dei colori, dei bordi delle finestre o delle decorazioni viene applicata al successivo avvio del software.


![Impostazioni, interfaccia](images/settings_interface.png "Impostazioni, interfaccia")


## Suono {#doc_sound}


La sezione :guilabel:`Suono` permette di modificare il riverbero (livello, dimensione della stanza, smorzamento e ampiezza) e il chorus (livello, profondità e frequenza) del sintetizzatore, oltre al volume generale.
Se è collegata una tastiera esterna, il volume generale può essere modificato con il controller MIDI del volume.
Un LED a sinistra di :guilabel:`Riverbero` e di :guilabel:`Chorus` attiva o disattiva ciascun effetto senza perderne le impostazioni.
Queste impostazioni si possono modificare anche nella finestra della [tastiera virtuale](manual/soundfont-editor/toolbar.md#doc_keyboard_effects) mentre si suona: una modifica è progressiva e non interrompe le note in corso.

Poiché il modulatore predefinito che modifica la frequenza di taglio del filtro è cambiato tra le versioni 2.01 e 2.04 della specifica sf2, qui si può stabilire quale comportamento usare:

* :guilabel:`auto` (predefinito): il comportamento per cui ogni soundfont è stato realizzato viene trovato all'apertura. La ricerca si basa sui modulatori che sostituiscono questo modulatore predefinito negli strumenti e nei preset, non sulla versione scritta nel file. Se nulla permette di decidere, viene usato SoundFont 2.04. Il modulatore non viene impostato per un file in versione 2.00, che non lo prevede;
* :guilabel:`SoundFont 2.01`: usa la regola «abbassa la frequenza del filtro in base alla velocità SE la velocità è inferiore a 64» (tra le velocità 63 e 64 si sente un salto netto e problematico);
* :guilabel:`SoundFont 2.04`: usa la regola «abbassa la frequenza del filtro in base alla velocità» (nessun salto);
* :guilabel:`disattivato`: questo modulatore predefinito non viene impostato.

Questa impostazione non ha effetto su un soundfont che ha i propri [modulatori predefiniti](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod).


![Impostazioni, suono](images/settings_sound.png "Impostazioni, suono")


## Tastiera {#doc_keyboard}


I tasti della tastiera del computer usati per controllare la [tastiera virtuale](manual/soundfont-editor/toolbar.md#doc_keyboard) sono definiti nella sezione :guilabel:`Tastiera`.
L'altezza può essere alzata o abbassata di un'ottava alla volta con l'impostazione :guilabel:`Primo Do`.

L'accordatura del sintetizzatore si regola nella parte :guilabel:`Accordatura`, mostrata anche nella [tastiera virtuale](manual/soundfont-editor/toolbar.md#doc_keyboard_tuning):

:guilabel:`Intonazione di riferimento`
: Una nota da La#3 a La4 e la sua frequenza: questa nota suona a questa frequenza qualunque sia il temperamento.
  La frequenza è compresa tra 390 e 470 Hz per il La4 (440 Hz per impostazione predefinita), e nelle stesse proporzioni per le altre note.

:guilabel:`Trasposizione`
: Trasposizione in semitoni (da -12 a +12) delle note suonate con la tastiera virtuale, la tastiera del computer o un ingresso MIDI.

:guilabel:`Temperamento`
: Temperamento equabile (predefinito), uno dei 226 temperamenti e scale ordinati per categorie (temperamenti storici, scale occidentali, scale di altre tradizioni musicali, divisioni uguali dell'ottava…), oppure il temperamento personalizzato.
  :guilabel:`Tonalità` traspone il temperamento o la scala in modo che la sua tonica sia la nota scelta.

La tastiera sottostante mostra l'intonazione fine di ogni nota in cent rispetto al temperamento equabile; un punto indica la tonalità:

* un valore si modifica con la rotella del mouse o trascinando verticalmente (più fine con :kbd:`Ctrl`) e torna a 0 con un doppio clic; il temperamento mostrato diventa allora il temperamento personalizzato;
* il menu contestuale di una nota cambia il suo utilizzo (:guilabel:`Nota utilizzata`) e vi sposta la tonalità (:guilabel:`Tonalità su questa nota`);
* le note non utilizzate da una scala sono grigie: non vengono suonate, a meno che :guilabel:`Suona anche le note non utilizzate` sia selezionato;
* il valore della nota dell'intonazione di riferimento è arancione quando non è 0: questa nota mantiene la frequenza di riferimento, e tutte le note vengono spostate per compensare la sua intonazione fine.

I pulsanti a destra ripristinano i valori predefiniti dell'intonazione di riferimento e della trasposizione, e del temperamento.
L'intonazione di riferimento e il temperamento possono essere cambiati anche con messaggi MIDI RPN (master fine tuning, tuning program select e tuning bank select).


![Impostazioni, tastiera](images/settings_keyboard.png "Impostazioni, tastiera")


## Assistente IA {#doc_ai_assistant}


Nella sezione :guilabel:`Assistente IA` si può consentire a un assistente IA compatibile con il Model Context Protocol (MCP), come Claude, di esplorare, modificare e analizzare i soundfont aperti in Polyphone.
Le sue modifiche compaiono subito nell'editor e possono essere annullate come qualsiasi altra modifica.

Consenti agli assistenti IA di accedere ai soundfont aperti
: Avvia il server MCP di Polyphone (disattivato per impostazione predefinita).
  La riga sottostante indica lo stato del server e il suo indirizzo, ad esempio «Server avviato, indirizzo: http://127.0.0.1:8642/mcp».
  Il server accetta solo connessioni provenienti da questo computer.

Porta
: Porta del server, 8642 per impostazione predefinita.
  Si può scegliere un'altra porta se questa è già usata da un altro programma.

Comando per aggiungere Polyphone a Claude Code
: Comando da eseguire in un terminale perché Claude Code possa usare Polyphone.
  Il pulsante :guilabel:`Copia` lo copia negli appunti.

Funzioni disponibili per l'IA
: Elenco delle funzioni che l'assistente può chiamare, raggruppate in quattro categorie: :guilabel:`Esplorazione`, :guilabel:`Modifica`, :guilabel:`Strumenti` e :guilabel:`Analisi del suono`.
  Le loro descrizioni sono quelle lette dall'assistente, in inglese.

Il tutorial «[Modificare soundfont con Claude](tutorials/edit-soundfonts-with-claude.md)» spiega come collegare Claude a Polyphone e dà esempi di richieste.


![Impostazioni, assistente IA](images/settings_ai_assistant.png "Impostazioni, assistente IA")


## Archivio online {#doc_repository}


Qui si possono inserire l'indirizzo e-mail e la password di un account per collegare Polyphone a questo account; un [account Premium](premium) sblocca l'intero [archivio online](manual/online-repository.md).
Dopo una connessione riuscita, Polyphone si collega automaticamente all'account a ogni avvio, finché non si usa il pulsante :guilabel:`Disconnetti`.

Qui si può anche cambiare la cartella usata per scaricare i soundfont dall'[archivio online](manual/online-repository.md).


![Impostazioni, archivio](images/settings_repository.png "Impostazioni, archivio")



*[JACK]: JACK Audio Connection Kit
*[ASIO]: Audio Stream Input/Output
*[MIDI]: Musical Instrument Digital Interface
