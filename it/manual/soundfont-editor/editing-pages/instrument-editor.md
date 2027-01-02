Facendo clic su uno o più strumenti nell'[albero](manual/soundfont-editor/tree.md), compare la pagina di modifica degli strumenti.

Questa pagina comprende diverse parti:

* la [tabella](#doc_table),
* l'[editor degli intervalli](#doc_range), quando si fa clic sul pulsante :guilabel:`Intervalli` della [barra degli strumenti](manual/soundfont-editor/toolbar.md#doc_view),
* gli [inviluppi, gli LFO e il filtro](#doc_envelope), quando si fa clic sul pulsante :guilabel:`Inviluppi, LFO, filtro` della [barra degli strumenti](manual/soundfont-editor/toolbar.md#doc_view),
* la [vista del timbro](#doc_timbre), quando si fa clic sul pulsante :guilabel:`Timbro` della [barra degli strumenti](manual/soundfont-editor/toolbar.md#doc_view),
* la [sezione dei modulatori](#doc_modulator).


![Pagina degli strumenti](images/edit_instrument.png "Pagina degli strumenti")


Se è selezionato un solo strumento, la pagina permette di modificare i parametri globali dello strumento e i parametri di tutte le sue divisioni.

Se sono selezionati più strumenti, si possono modificare i parametri globali di ciascuno di essi.


![Pagina degli strumenti con più strumenti selezionati](images/edit_multiple_instruments.png "Pagina degli strumenti con più strumenti selezionati")


## Tabella {#doc_table}


### Presentazione


La tabella offre una vista d'insieme della configurazione di uno strumento e ne permette la modifica.
Una modifica di un parametro nella divisione :guilabel:`Globale` si applica a tutte le divisioni, tranne a quelle in cui lo stesso parametro è già specificato (sovrascrittura locale).

Le righe scritte in corsivo (:guilabel:`Nota di base del campione`, :guilabel:`Lunghezza del campione` e :guilabel:`Loop`) non sono modificabili: ricordano soltanto, a titolo informativo, le proprietà del campione collegato a ciascuna divisione.

I pulsanti nell'angolo superiore sinistro della tabella scelgono i parametri mostrati:

* :guilabel:`Tutti`: tutti i parametri;
* :guilabel:`Usati`: solo i parametri che hanno un valore o che sono modificati da un modulatore, in almeno una delle colonne;
* :guilabel:`+`: con :guilabel:`Usati`, aggiunge un altro parametro alla tabella, scelto in un menu in cui sono raggruppati per tema.

La scelta tra :guilabel:`Tutti` e :guilabel:`Usati` viene ricordata, separatamente per gli strumenti e per i preset.

I parametri modificabili sono:

Intervallo di note
: Intervallo di note in cui si sente il campione.

Intervallo di velocità
: Intervallo di velocità in cui si sente il campione.
  È possibile impostare suoni diversi per la stessa nota, con intervalli di velocità diversi, ad esempio per distinguere diverse sfumature di un tasto di pianoforte.

Attenuazione (dB)
: Attenuazione in decibel applicata al campione.\
  Nota: il formato sf2 non consente valori negativi a livello di strumento, quindi non è possibile alcuna amplificazione.

Pan
: Bilanciamento applicato al suono, per sentirlo a sinistra o a destra in stereo.

Riproduzione in loop
: ![Loop spento](images/loop_off.png "loop spento"){.inline} indica un suono riprodotto senza loop.
  ![Loop acceso](images/loop_on.png "loop acceso"){.inline} indica un suono che va in loop continuamente.
  ![Release](images/sample_mode_release.png "release"){.inline} serve ad avviare la riproduzione di un campione quando si rilascia un tasto. Il volume continua a essere definito dall'inviluppo del volume, e viene aggiunto un breve attacco (0,2 ms) per ammorbidire l'inizio del campione al rilascio.
  ![Loop acceso + release](images/loop_on_end.png "loop acceso e release"){.inline} indica un suono che va in loop per tutto il tempo in cui il tasto è premuto e poi prosegue riproducendo il resto del campione.\
  Nota: la modalità di riproduzione «release» NON è documentata dal formato sf2, quindi altri lettori come FluidSynth potrebbero decidere di non implementarla.
  Un altro modo per ottenere questo comportamento è affiancare a ogni campione un campione che contiene un breve loop silenzioso seguito dal suono da emettere al rilascio.
  Il campione aggiunto verrà riprodotto con il parametro di riproduzione «loop acceso + release».
  Vedi il tutorial «[Usare release personalizzati in uno strumento](tutorials/using-custom-releases-in-an-instrument.md)».

Nota di base
: Permette di cambiare la nota di base normale di un campione con una nota diversa da quella usata abitualmente.
  Ad esempio, se un campione ha nota di base 50 ed è suonato sull'intervallo di note [49 — 51], verrà inizialmente trasposto rispettivamente di -1, 0 e +1 semitono sulle note 49, 50 e 51.
  Se poi la nota di base viene sovrascritta con 51 a livello di strumento, lo stesso campione verrà inizialmente trasposto rispettivamente di -2, -1 e 0 semitoni sulle note 49, 50 e 51.

Accordatura (semitoni e centesimi)
: Regola l'accordatura in semitoni e centesimi di semitono.
  Questa trasposizione si aggiunge alla trasposizione iniziale legata alla nota suonata (ad esempio, la trasposizione iniziale di un campione con nota di base 60 sarà di +2 semitoni se il tasto premuto sulla tastiera è il 62).

Accordatura (scala)
: Questo parametro modifica l'intervallo tra due note consecutive e influisce quindi sulla trasposizione iniziale legata alla nota suonata.
  Un valore di 100 corrisponde alla scala temperata equabile: si usano 100 centesimi di semitono per trasporre un campione da un tasto al successivo.
  Un valore di 0 disattiva questa trasposizione iniziale, quindi il campione verrà riprodotto in modo identico su tutti i tasti della tastiera.

Filtro
: Applica un filtro passa-basso, specificando la frequenza di taglio e la risonanza.

Inviluppo del volume
: Modifica l'inviluppo del volume ed eventualmente la sua variazione in funzione della nota.

Modulazione
: Imposta una modulazione (inviluppo, ritardo, frequenza, variazione in funzione della nota) e il suo effetto su intonazione, filtro e volume.

Vibrato
: Imposta un vibrato (ritardo, frequenza) e il suo effetto sull'intonazione.

Classe esclusiva
: Questo parametro permette di definire una o più classi esclusive, assegnando a un insieme di divisioni di una classe lo stesso valore diverso da 0.
  Quando una classe esclusiva è definita, ogni nota suonata da una delle divisioni della classe esclusiva interrompe tutti gli altri suoni della stessa classe.
  L'ambito di una classe esclusiva è il preset in cui la classe è definita (un suono attivato in uno strumento interrompe il suono di un altro strumento se i due strumenti si trovano nello stesso preset).
  Questo effetto può essere usato per strumenti a percussione come un piatto.
  In pratica, suonare una nota interrompe automaticamente un'altra nota dello stesso gruppo.

Chorus e riverbero
: Indica l'intensità degli effetti di chorus e riverbero.
  Gli effetti sono configurabili nelle [impostazioni](manual/settings.md#doc_sound) del software.

Nota e velocità fisse
: Forza il valore della nota e della velocità su tutta l'estensione della divisione.

Offset
: Cambia le posizioni di inizio e di fine di un suono durante la riproduzione, così come l'inizio e la fine del loop.
  L'unità di un offset è il campione audio (numero di valori).


### Facilitazioni di modifica nella tabella


Per facilitare e velocizzare la modifica nella tabella, sono state implementate le seguenti funzionalità:

* la rotellina del mouse può essere usata per cambiare un valore (la cella deve prima essere in modalità di modifica),
* una tastiera MIDI esterna (o la [tastiera virtuale](manual/soundfont-editor/toolbar.md#doc_keyboard)) può essere usata per impostare la nota di base, l'intervallo di note e l'intervallo di velocità (la cella deve prima essere in modalità di modifica),
* una selezione multipla, seguita dalla modifica dell'ultima cella, modifica tutte le celle contemporaneamente,
* i tasti :kbd:`Del` e :kbd:`Backspace` cancellano il contenuto di tutte le celle selezionate,
* le divisioni stereo possono essere modificate contemporaneamente se l'opzione è attiva nelle [impostazioni](manual/settings.md#doc_general) del software,
* i nomi delle note possono essere numerici o testuali (con C3, C4 o C5 come Do centrale), a seconda dell'opzione scelta nelle [impostazioni](manual/settings.md#doc_interface),
* copia / incolla / taglia di un insieme di celle (non necessariamente adiacenti) si possono fare con :kbd:`Ctrl`+:kbd:`C` / :kbd:`Ctrl`+:kbd:`V` / :kbd:`Ctrl`+:kbd:`X`.

Non dimenticare le [funzioni](manual/soundfont-editor/tools/instrument-tools.md) disponibili!
In particolare la funzione che permette una [configurazione basata su tasti](manual/soundfont-editor/tools/instrument-tools.md#doc_global).


### Silenziare le divisioni {#doc_solo}


A scopo di test, nelle tabelle è possibile silenziare una divisione oppure silenziare tutte le divisioni tranne una.
Le opzioni sono accessibili con un clic destro sull'intestazione di una divisione, e anche nel menu contestuale dell'[albero](manual/soundfont-editor/tree.md#doc_menu).


![Silenziare le divisioni in una tabella](images/table_mute_divisions.png "Silenziare le divisioni in una tabella")


## Editor degli intervalli {#doc_range}


L'editor degli intervalli permette di disporre rapidamente e graficamente i campioni in base ai loro intervalli di note e di velocità.
Questo grafico mette inoltre in evidenza problemi di configurazione, come zone prive di campioni o sovrapposizioni indesiderate.


![Editor degli intervalli](images/edit_range.png "Editor degli intervalli")


Ogni campione è rappresentato da un rettangolo semitrasparente, così che la sovrapposizione di più elementi sia riconoscibile.


### Selezione dei rettangoli


Un semplice clic sinistro su un rettangolo lo seleziona e annulla tutte le altre selezioni.
Se più rettangoli sono sovrapposti, clic successivi cambiano la selezione sotto il cursore del mouse.
Un doppio clic su un rettangolo apre il [campione](manual/soundfont-editor/editing-pages/sample-editor.md) corrispondente (o lo strumento corrispondente nell'[editor dei preset](manual/soundfont-editor/editing-pages/preset-editor.md)).

È possibile una selezione multipla:

* tenendo premuto il tasto :kbd:`Ctrl` e facendo poi clic sui diversi rettangoli per selezionarli uno a uno,
* usando il tasto :kbd:`Shift`: vengono selezionati tutti i rettangoli compresi tra il primo rettangolo cliccato e il successivo.


### Modificare i rettangoli


Dopo aver selezionato uno o più rettangoli, con il tasto sinistro è possibile:

* cambiarne la dimensione, afferrando uno dei bordi di un rettangolo;
* cambiarne la posizione, puntando al centro di un rettangolo.

Se sono selezionati più rettangoli, tutte le modifiche vengono applicate contemporaneamente.
Il tasto :kbd:`Esc` annulla una modifica in corso.


### Trascinamento e zoom


Tenendo premuto il tasto destro si può cambiare lo zoom attorno al punto selezionato.

Tenendo premuto il tasto sinistro si può spostare il grafico, se il punto iniziale non si trova su un rettangolo.

Un clic con il tasto centrale suona una nota: la nota è data dalla posizione orizzontale del mouse e la velocità dalla sua posizione verticale.

Una tastiera subito sopra la barra di scorrimento orizzontale mostra i tasti bianchi e neri e segue lo zoom e lo scorrimento del grafico. Un clic su un tasto suona la nota corrispondente; la velocità dipende dalla posizione verticale del clic, come sulla [tastiera virtuale](manual/soundfont-editor/toolbar.md#doc_keyboard). La rotellina del mouse sopra questa tastiera fa scorrere il grafico in orizzontale.


## Inviluppi, LFO, filtro {#doc_envelope}


Questa pagina mostra tre grafici, dall'alto in basso: gli [inviluppi](#doc_envelopes), gli [LFO](#doc_lfo) e la risposta del [filtro](#doc_filter).
È quindi uno strumento per capire meglio l'effetto di ciascuno dei loro parametri e per modificarli con il mouse.


![Inviluppi, LFO, filtro](images/edit_envelope.png "Inviluppi, LFO, filtro")


I parametri di ogni grafico e i loro valori sono elencati alla sua destra.
Il nome di un parametro che ha un proprio valore è in grassetto, e la freccia a destra del valore lo elimina: torna ad applicarsi il valore della divisione :guilabel:`Globale` o il valore predefinito.
I valori possono essere digitati solo quando è selezionata una sola divisione o un solo strumento.

Gli inviluppi e gli LFO condividono lo stesso asse del tempo.
Quando il mouse si trova su uno di questi due grafici, una linea verticale indica lo stesso istante nell'altro, e il terzo grafico mostra la risposta del filtro in quell'istante.


### Inviluppi {#doc_envelopes}


I pulsanti :guilabel:`Volume` e :guilabel:`Modulazione` selezionano l'inviluppo da modificare: l'inviluppo del volume (mostrato in verde) o l'inviluppo di modulazione (mostrato in rosso), ciascuno definito da 8 parametri.
L'altro inviluppo viene mostrato con una linea sottile.
Per l'inviluppo di modulazione, altri due parametri, :guilabel:`→ Pitch` e :guilabel:`→ Filtro`, regolano il suo effetto sull'intonazione e sulla frequenza di taglio del filtro, in centesimi di semitono.

La parte sinistra del grafico rappresenta l'evoluzione dell'inviluppo quando un tasto viene **premuto**.
7 degli 8 parametri intervengono in questa rappresentazione:

Delay
: Durata durante la quale l'inviluppo resta a 0 subito dopo la pressione di un tasto. Nella maggior parte dei casi si vuole sentire il suono subito dopo aver premuto i tasti, quindi questo parametro resta a zero. Il **delay** è però utile, ad esempio, quando si vogliono creare suoni pad più ricchi costruiti con più strati. Supponiamo di voler far entrare un secondo strato sonoro 0,5 secondi dopo la pressione del tasto: basta inserire «0,5» in questo campo. Un delay non trattiene la riproduzione del suono, ma lo silenzia. Se il delay è impostato a 0,5 secondi, si inizierà a sentire il campione così com'è dopo 0,5 secondi di riproduzione, dato che i primi 0,5 secondi sono stati riprodotti in silenzio.

Attack
: Durata dopo il **delay** durante la quale l'inviluppo sale da 0 al valore massimo. Ad esempio, il suono di una corda strofinata come il violino ha un attacco piuttosto lungo, mentre quello di una corda pizzicata come la chitarra è molto breve. Anche quando si vuole un attacco il più breve possibile, è consigliabile inserire almeno un valore di 0,001, altrimenti si potrebbe sentire un «clic» dopo aver premuto un tasto.

Hold
: Durata dopo l'**attack** durante la quale l'inviluppo mantiene il valore massimo.

Decay
: Durata dopo l'**hold** durante la quale l'inviluppo scende in linea retta fino al valore specificato dal **sustain**. Il valore indicato è il tempo necessario per una diminuzione di 96 dB (100% per l'inviluppo di modulazione): il **sustain** viene quindi raggiunto prima. Ad esempio, con un **decay** di 4 secondi e un **sustain** di 24 dB, la discesa dura 1 secondo. Se nel **sustain** non è specificata alcuna riduzione (0 dB, il valore predefinito), durante il **decay** il volume resta al massimo qualunque sia il valore specificato.

Sustain
: Valore dopo il **decay**, mantenuto finché il tasto premuto non viene rilasciato. Come l'**attenuazione**, il valore del sustain è una riduzione espressa in decibel. Se si vuole dimezzare il volume dopo il tempo di decay, bisogna impostare un valore di 6 dB. Si può indicare il valore «144» se si vuole silenziare completamente il suono.

Key → Hold
: Variazione della durata dell'**hold** in funzione della nota (vedi sotto).

Key → Decay
: Variazione della durata del **decay** in funzione della nota (vedi sotto).

Un valore positivo in **Key → XXX** riduce gradualmente la durata di XXX verso gli acuti, mentre un valore negativo fa il contrario.
Ad esempio:

* il valore 100 dimezza la durata di XXX per ogni ottava sopra il Do centrale (60) e la raddoppia per ogni ottava sotto il Do centrale,
* il valore -100 raddoppia la durata di XXX per ogni ottava sopra il Do centrale (60) e la dimezza per ogni ottava sotto il Do centrale.

Questi parametri possono essere utili quando si crea una chitarra o un pianoforte con il pedale di risonanza premuto: più la nota è grave, più dura a lungo prima che non si senta più alcun suono.

La parte destra rappresenta l'evoluzione dell'inviluppo quando un tasto viene **rilasciato**.
In questa rappresentazione interviene solo la durata del **release**.
L'inviluppo torna gradualmente a 0. Come per il **decay**, il valore indicato è il tempo necessario per una diminuzione di 96 dB (100% per l'inviluppo di modulazione): il silenzio viene raggiunto prima se l'inviluppo non è al massimo quando il tasto viene rilasciato.
I suoni di violino o i pad di sintetizzatore hanno un tempo di release relativamente lungo, mentre quello di altri suoni, come l'organo, è molto breve. In pratica, anche per tempi di release brevi, è consigliabile impostare una durata di almeno 0,2 secondi, perché un release troppo breve non risulta piacevole né naturale (dipende comunque da ciò che si ha in mente per lo strumento da creare).

Quando nell'albero è selezionata una sola divisione di uno strumento, il [campione](manual/soundfont-editor/editing-pages/sample-editor.md) corrispondente viene mostrato sullo sfondo.
È così possibile visualizzare meglio l'evoluzione dell'inviluppo rispetto al campione riprodotto.


#### Spostare i punti


Ogni punto dell'inviluppo in corso di modifica può essere spostato con il tasto sinistro:

* i punti finali di **delay**, **attack**, **hold** e **release** si spostano orizzontalmente;
* il punto finale del **decay** si sposta in entrambe le direzioni: orizzontalmente per il **decay**, verticalmente per il **sustain**;
* il punto in cui il tasto viene rilasciato si sposta verticalmente, per il **sustain**.

I parametri del punto sotto il cursore del mouse e i loro valori sono mostrati in un angolo superiore del grafico.
Quando più punti si trovano nello stesso posto, il cerchio è diviso in parti, dalla prima fase a sinistra fino all'ultima a destra.

I parametri **Key → Hold** e **Key → Decay** si modificano con un piccolo righello che attraversa il punto finale dell'**hold** o del **decay**: la sua estremità superiore indica la durata per la nota più acuta della divisione, quella inferiore la durata per la nota più grave.
Spostare un'estremità cambia solo la durata della sua nota, mentre l'altra estremità resta al suo posto; tenendo premuto il tasto :kbd:`Ctrl`, entrambe le estremità si muovono attorno al centro del righello.
Il righello appare quando il mouse si avvicina al punto e resta visibile quando il parametro è diverso da 0.

Il tasto :kbd:`Shift` permette una regolazione più fine.
Spingere un punto contro il bordo destro del grafico fa scorrere la vista o riduce lo zoom, per raggiungere durate più lunghe.
Il tasto :kbd:`Esc` annulla una modifica in corso.
Un doppio clic su un punto reimposta i suoi parametri (solo **Key → Hold** o **Key → Decay** per un'estremità del righello): torna ad applicarsi il valore della divisione :guilabel:`Globale` o il valore predefinito.

Se sono selezionati più divisioni o strumenti, tutti i loro inviluppi vengono modificati insieme: le durate nella stessa proporzione, gli altri valori della stessa quantità.
In questo caso gli LFO e il filtro vengono solo mostrati.


### LFO {#doc_lfo}


Gli LFO (oscillatori a bassa frequenza) producono le modulazioni periodiche, come un vibrato o un tremolo.
Ciascuno di essi è un'onda triangolare che inizia dopo un **delay**.

I pulsanti :guilabel:`Modulazione` e :guilabel:`Vibrato` selezionano l'LFO da modificare, mentre l'altro viene mostrato con una linea sottile.
L'LFO di modulazione può agire sull'intonazione (:guilabel:`→ Pitch`, in centesimi di semitono), sulla frequenza di taglio del filtro (:guilabel:`→ Filtro`, in centesimi di semitono) e sul volume (:guilabel:`→ Volume`, in decibel), mentre l'LFO di vibrato agisce solo sull'intonazione.
L'altezza della curva è sempre la stessa: non rappresenta l'intensità di questi effetti.

Due punti si spostano orizzontalmente con il tasto sinistro:

* il primo, dove iniziano le oscillazioni, per il **delay**;
* il secondo, alla fine di un periodo, per la **frequenza** (viene mostrata anche la durata del periodo).

I tasti :kbd:`Shift` ed :kbd:`Esc` e il doppio clic hanno lo stesso effetto che hanno per gli inviluppi.
Se i periodi sono troppo ravvicinati per essere disegnati, una banda colorata li sostituisce: basta ingrandire per vederli.


### Filtro {#doc_filter}


Il terzo grafico mostra la risposta del filtro passa-basso: l'attenuazione o l'amplificazione di ogni frequenza, in decibel.
Il suo punto si sposta in entrambe le direzioni con il tasto sinistro: orizzontalmente per il **taglio**, verticalmente per la **risonanza**.
I tasti :kbd:`Shift` ed :kbd:`Esc` e il doppio clic hanno lo stesso effetto che hanno per gli inviluppi.

Se l'inviluppo di modulazione o l'LFO di modulazione cambia la frequenza di taglio, una banda colorata mostra le frequenze percorse durante una nota, e due curve tratteggiate mostrano la risposta ai due estremi di questo intervallo.
La frequenza più bassa e quella più alta sono scritte nell'angolo superiore destro.
L'effetto dei [modulatori](#doc_modulator) non è rappresentato.


### Trascinamento e zoom


Tenendo premuto il tasto destro si può cambiare lo zoom attorno al punto selezionato.

Tenendo premuto il tasto sinistro si può spostare il grafico, se il clic non inizia su un punto della curva.
Gli inviluppi e gli LFO si spostano insieme.


## Vista del timbro {#doc_timbre}


La vista del timbro mostra, lungo tutta la tastiera, il timbro di uno strumento **così come si sente**: il livello di ciascuna armonica, una volta trasposto ogni campione sulle note che suona e una volta applicati l'attenuazione, il filtro e i modulatori della sua divisione.
Le irregolarità diventano visibili, in particolare le discontinuità alle giunzioni tra campioni.
A partire da questa vista è possibile creare note calcolate, rimuovere campioni ridondanti e correggere il timbro o il livello di un campione.
La vista misura e propone, nulla viene applicato automaticamente.


![Vista del timbro](images/edit_timbre.png "Vista del timbro")


### Divisioni prese in considerazione


La vista mostra ciò che viene suonato alla velocità scelta con il cursore :guilabel:`Velocità` in alto (100 per impostazione predefinita, poi l'ultima usata).

Le divisioni prese in considerazione sono quelle che suonano a questa velocità e che non vengono suonate solo al rilascio del tasto (modalità di riproduzione «release»), che siano [silenziate](#doc_solo) o no.
Le divisioni che suonano la stessa nota (coppia stereo, strati) vengono combinate: le loro potenze si sommano.

Una **nota di base** raggruppa tutte le divisioni che hanno questa nota di base, eventualmente con più intervalli di note.
I campioni vengono analizzati in background (il numero di campioni rimanenti è mostrato in un riquadro in alto a destra della mappa): le armoniche vengono misurate sul loop, o sulla parte stabile del suono se non c'è un loop.
Queste analisi vengono conservate finché non cambiano i dati, il loop, la nota di base o la correzione di accordatura di un campione.


### Mappa


Ogni colonna è una nota, allineata con la tastiera mostrata sotto, e ogni riga un'armonica (H1: fondamentale, H2: seconda armonica...), con l'armonica 1 in basso come in uno spettrogramma.
Le prime 10 armoniche sono mostrate singolarmente, poiché l'orecchio le distingue individualmente; le successive, percepite insieme come brillantezza, sono raggruppate in bande di un terzo d'ottava (11-12, 13-16, 17-20...) così che molte armoniche acute e deboli non pesino più delle prime.
I parziali sopra 16 kHz vengono ignorati, e le armoniche che scendono oltre 60 dB sotto la più forte della nota non vengono confrontate.

Sopra la mappa, alcune righe di riepilogo mostrano per ogni nota:

* :guilabel:`Livello`: livello totale,
* :guilabel:`Scarto di timbro`: scarto della nota di base dal suo riferimento (tratteggiato in diagonale quando il riferimento è meno affidabile, alle estremità della tastiera),
* e, a scelta nel menu :guilabel:`Opzioni` (sezione :guilabel:`Visualizzazione`): :guilabel:`Brillantezza` (baricentro delle armoniche), :guilabel:`Dispari / pari` (armoniche dispari confrontate con quelle pari), :guilabel:`Rumore` (rapporto armoniche / rumore) e :guilabel:`Trasposizione` (blu quando il campione è trasposto verso il basso, rosso quando è trasposto verso l'alto, su una scala fissa di un'ottava).

Sulla mappa, linee verticali segnano le giunzioni tra divisioni (più spesse quando il campione cambia), un punto segna ogni nota di base, le armoniche assenti (fuori dalla banda del campione o dell'uscita, sopra 16 kHz) e le note che non suonano nulla restano vuote (queste ultime attenuate sulla tastiera), e un tratteggio diagonale indica i valori misurati in modo poco affidabile o in analisi.
Quando la nota di base di una divisione è fuori dal suo intervallo di note (estensione di un registro d'organo, per esempio), viene mostrata sulla nota più vicina suonata dalla divisione, con un triangolo che punta verso la vera nota di base al posto del punto; il suo scarto è sempre misurato suonando la divisione alla nota di base (:guilabel:`Suonato alla nota di base` nel grafico a barre).
Un suggerimento mostra i valori della cella sotto il cursore del mouse: nota, armonica, livello, scarto, campioni, trasposizione e fattore di durata (l'attacco, il tremolo e i battimenti sono più rapidi quando un campione è trasposto verso l'alto).

L'elenco :guilabel:`Visualizzazione` sceglie cosa rappresentano i colori:

Livelli
: Livello di ciascuna armonica rispetto alla più forte della nota: il timbro indipendentemente dal livello, mostrato dalla riga di riepilogo :guilabel:`Livello`.

Scarto dal riferimento
: Differenza tra la nota di base e il suo riferimento per ciascuna armonica, su tutte le note suonate dalla nota di base: troppo forte (rosso) o troppo debole (blu).

Salti
: Differenza con la nota precedente: le discontinuità alle giunzioni.

Le sfumature di grigio mostrano una grandezza (più è contrastata, più è forte), il rosso e il blu uno scarto (rosso: troppo forte o trasposto verso l'alto, blu: troppo debole o trasposto verso il basso).
La scala è mostrata sotto l'elenco e il suo suggerimento spiega i colori; è fissa: 60 dB per i livelli e il doppio del massimo (16 dB per impostazione predefinita) per gli scarti e i salti.
Il menu :guilabel:`Opzioni` permette anche di suonare le note cliccate.
La tastiera in fondo alla mappa suona lo strumento alla velocità della vista.
Tenendo premuto il tasto destro si dilata l'asse orizzontale attorno al punto selezionato, tenendo premuto il tasto sinistro o usando la barra di scorrimento orizzontale sotto la tastiera lo si sposta.


### Riferimento e decisioni


Il **riferimento** di una nota di base è ciò che prevedono le sue note vicine: le note di base vicine vengono suonate sulla sua nota (con i parametri delle loro divisioni) e i loro livelli vengono interpolati armonica per armonica, in dB.
Alle due estremità della tastiera, il riferimento viene estrapolato dalle due note vicine dello stesso lato, il che è meno affidabile.
L'elenco :guilabel:`Riferimento` stabilisce il numero di note vicine prese in considerazione: con :guilabel:`2 note vicine` (una per lato), i livelli vengono interpolati come sopra; da :guilabel:`4 note vicine`, viene invece usata una regressione robusta sulle note vicine di ciascun lato, così che una nota vicina difettosa pesi meno.

Lo scarto di una nota di base dal suo riferimento è riassunto da due numeri:

* lo scarto di **livello**, differenza dei livelli totali, che si corregge con l'attenuazione,
* lo scarto di **timbro**, media degli scarti delle righe una volta tolto lo scarto di livello, dove ogni riga pesa in base alla sua intensità sonora (un'armonica debole conta, senza dominare).

La fascia :guilabel:`Decisioni` assegna un'etichetta a ogni nota di base e a ogni giunzione, con una forma e un colore:

Coerente ✓ (grigio)
: Lo scarto di timbro è entro la tolleranza.

Ridondante − (grigio)
: La nota di base è coerente, e rimuoverla cambierebbe le sue note meno della soglia di ridondanza, senza discontinuità alla nuova giunzione: può essere rimossa.

Da correggere ~ (rosso chiaro)
: Lo scarto di timbro è compreso tra la tolleranza e il massimo: il timbro può essere corretto.

Troppo diversa × (rosso)
: Lo scarto di timbro supera il massimo: la nota di base può essere rimossa o sostituita con una nota calcolata.

Discontinuità + (rosso)
: A un cambio di campione, il salto di timbro supera la soglia di discontinuità ed esiste una nota senza campione tra le due note di base: lì può essere creata una nota calcolata.

Livello ▲ ▼ (rosso / blu)
: Lo scarto di livello supera 2,5 dB (▲ troppo forte, ▼ troppo debole): l'attenuazione può essere corretta.

Le soglie di timbro si impostano con il cursore :guilabel:`Tolleranza` (6 dB per impostazione predefinita, a passi di 0,5 dB).
Il massimo, la ridondanza e la discontinuità seguono la tolleranza: 10,7 dB, 3,3 dB e 8 dB per una tolleranza di 6 dB, in proporzione per gli altri valori (l'icona informazioni accanto all'etichetta :guilabel:`Tolleranza` li mostra al passaggio del mouse o con un clic).
La tolleranza predefinita si adatta agli scarti naturali della maggior parte degli strumenti campionati (pianoforti, chitarre, legni, banchi General MIDI: il 70% delle note di base si discosta di meno di 5,7-7,1 dB dalle note vicine), mentre uno strumento più omogeneo, ad esempio campionato su ogni nota, può essere verificato in modo più rigoroso.
La soglia di livello è fissata a 2,5 dB: a differenza del timbro, gli scarti di livello dipendono poco dallo strumento.
Una giunzione o uno scarto possono essere voluti (uno strumento che ne diventa un altro, il ritornello di un ripieno): le etichette sono solo proposte.


### Dettagli e azioni


Un clic su una nota mostra sotto la mappa cosa suona.
Il titolo indica la nota, la nota di base che la suona e l'etichetta di questa nota di base; le sezioni seguenti si chiudono o si aprono con un clic sul loro titolo, e una sezione chiusa mostra il suo valore principale:

* :guilabel:`Scarto dal riferimento`: livello, timbro e affidabilità della nota di base,
* :guilabel:`Giunzioni`: salti di livello e di timbro con la nota precedente e con quella successiva,
* :guilabel:`Rendering rispetto al modello`: dopo l'azione :guilabel:`Verifica tramite rendering`,
* :guilabel:`Se rimossa`: scarto massimo sulle note della nota di base e salto alla nuova giunzione tra le sue vicine,
* :guilabel:`Campioni`: trasposizione, attenuazione e filtro di ogni campione,
* :guilabel:`Misure`: livello, brillantezza, pendenza spettrale, armoniche dispari / pari, rumore, intonazione e fattore di durata di ciò che si sente.

Un'icona nell'ultima colonna indica la riga da cui deriva un'etichetta (stesse forme della fascia :guilabel:`Decisioni`, nome mostrato al passaggio del mouse); una sezione chiusa mostra le icone delle sue righe.

Il grafico a barre confronta i livelli percepiti con il riferimento su una nota di base o, su un'altra nota, con la nota calcolata che questa potrebbe ricevere (disegnata anche sulla mappa con la visualizzazione :guilabel:`Livelli` su una nota senza campione).

Un clic su una nota di base seleziona le sue divisioni nell'[albero](manual/soundfont-editor/tree.md), e selezionare divisioni nell'albero seleziona le loro note di base.
È possibile selezionare più note di base tenendo premuto il tasto :kbd:`Ctrl` e facendo clic su di esse una a una, oppure con il tasto :kbd:`Shift`: vengono selezionate tutte le note di base comprese tra la prima cliccata e la successiva.

I pulsanti a destra si applicano alle note di base selezionate:

Crea una nota qui...
: Su una nota senza campione: la nota di base più vicina viene trasposta e i livelli delle sue armoniche vengono interpolati (o estrapolati) a partire da una seconda nota di base. Le note di base usate possono essere scelte, e compare un avviso quando la nota è lontana da esse. Gli intervalli di note circostanti vengono adattati; le divisioni interamente comprese nell'intervallo della nuova nota vengono rimosse. Le note di base vengono confrontate sulle note in cui si sentono, il che supporta anche le estensioni (note di base fuori dall'intervallo di note delle loro divisioni).

Rimuovi...
: Le divisioni della nota di base vengono rimosse e le note vicine suonano al suo posto. Anche i campioni non più utilizzati possono essere rimossi.

Sostituisci con una nota calcolata...
: La nota di base viene sostituita da una nota calcolata a partire dalle note vicine, con la stessa nota di base e sulle stesse note: gli intervalli di note delle vicine non cambiano.

Correggi il timbro...
: Apre la finestra di [correzione](#doc_timbre_correction).

Correggi il livello
: L'attenuazione delle divisioni viene modificata in modo che lo scarto di livello diventi nullo (un'attenuazione non può essere negativa).

Verifica tramite rendering
: La nota viene suonata dal motore sonoro e le armoniche del risultato vengono misurate: sono mostrate sul grafico a barre e confrontate con il modello nella sezione :guilabel:`Rendering rispetto al modello`, per verificare il calcolo della vista.

Il menu :guilabel:`Azioni` seleziona tutte le note di base (o le giunzioni) che hanno un'etichetta e applica loro l'azione corrispondente, dopo una conferma: correggere le note di base da correggere, sostituire quelle troppo diverse, rimuovere quelle ridondanti, creare note calcolate nelle discontinuità, correggere i livelli che si discostano.
Vengono elaborate dalla peggiore alla meno problematica, e i riferimenti vengono ricalcolati dopo ogni azione: una nota di base difettosa altera anche il riferimento delle sue note vicine, che sembrano difettose a metà finché non viene corretta.

Ogni azione, o serie di azioni, può essere annullata in un solo passaggio (:kbd:`Ctrl`+:kbd:`Z`).


### Correzione del timbro {#doc_timbre_correction}


![Correzione del timbro](images/timbre_correction.png "Correzione del timbro")


La finestra mostra per ogni riga i livelli percepiti, l'obiettivo e il risultato atteso.
Il guadagno di ogni riga viene applicato ai dati dei campioni con una curva a fase minima che segue l'altezza del suono: la correzione resta valida su tutte le note della divisione, qualunque sia la trasposizione, e il loop viene conservato. La stessa correzione viene applicata a entrambi i campioni di una coppia stereo.
Sono proposti i seguenti parametri:

Riferimento
: Obiettivo della correzione: il riferimento della nota di base, con la scelta dell'elenco :guilabel:`Riferimento` della vista preselezionata, oppure :guilabel:`Allineamento a una nota di base` (un'altra nota di base suonata sulla nota, utile alle estremità della tastiera dove il riferimento è estrapolato).

Intensità
: Quota dello scarto di ogni riga che viene corretta. Uno scarto inferiore a un terzo della tolleranza (2 dB per impostazione predefinita) non viene corretto, viene corretta solo la parte eccedente, e una riga viene modificata al massimo di 12 dB.

Armoniche corrette
: Tutte le righe, oppure solo le righe fino a una riga data.

Correggi il livello (attenuazione)
: Viene corretto anche lo scarto di livello, tramite l'attenuazione delle divisioni, il che non modifica i dati. Se l'attenuazione diventasse negativa, la parte restante passa nei dati, entro il limite del fondo scala. Se l'opzione non è selezionata, il livello percepito viene mantenuto: la correzione del timbro non lo modifica.

La sezione :guilabel:`Ascolto` confronta il suono originale (A) e quello corretto (B) con il pulsante :guilabel:`Riproduci`, sulla nota in cui si sente la nota di base.
Se il suono corretto superasse il fondo scala, i due suoni vengono abbassati della stessa quantità per il confronto; una volta applicata la correzione, il campione viene abbassato e l'attenuazione compensa.
Quando un campione è usato anche da altre divisioni o strumenti, Polyphone chiede se duplicarlo per le note di base corrette o modificarlo ovunque (la risposta può essere memorizzata fino alla chiusura di Polyphone).


## Modulatori {#doc_modulator}


La sezione inferiore della pagina di modifica degli strumenti è destinata alla creazione di modulatori, a livello globale per uno strumento o per una divisione specifica.
Quando suoni uno strumento, un modulatore ascolta uno o due segnali MIDI e modifica uno dei parametri della tabella secondo la regola matematica configurata.
L'uscita di un modulatore può anche essere usata come ingresso di un altro modulatore (questa funzionalità è comparsa nella versione 2.04 del [formato sf2](manual/annexes/the-different-soundfont-formats.md#doc_sf2) e potrebbe non essere supportata da alcuni sintetizzatori).


![Editor dei modulatori](images/modulator_editor_2.png "Editor dei modulatori")


I pulsanti a sinistra servono per:

* espandere / comprimere l'area dei modulatori,
* aggiungere / rimuovere un modulatore,
* copiare / incollare / duplicare uno o più modulatori.

Quando si aggiunge un modulatore, il bordo della cella corrispondente nella tabella diventa più spesso (vedi l'accordatura nella colonna :guilabel:`Globale` qui sopra).

I modulatori di una divisione (o della divisione globale) vengono mostrati solo se è selezionata una singola divisione.
Quando la sezione è compressa, un riepilogo indica il numero di modulatori e i parametri che modificano.
Selezionando delle celle nella tabella si selezionano i modulatori che agiscono sui parametri corrispondenti, e viceversa.

Ogni modulatore è composto, da sinistra a destra, dai seguenti elementi:

Sorgenti
: La prima sorgente è un segnale MIDI: la velocità o la nota della nota suonata, la pressione polifonica, la pressione del canale, la ruota del pitch, la sensibilità della ruota del pitch o un controller MIDI (:guilabel:`CC`).
  Può anche essere l'uscita di uno o più altri modulatori (:guilabel:`Collegamento`), cioè quelli che hanno questo modulatore come destinazione.
  La seconda sorgente è facoltativa e modifica l'effetto della prima.

Curve
: Accanto a ogni sorgente, un pulsante dà accesso a una griglia di curve per scegliere come viene convertito il segnale: lineare, concava, convessa o interruttore, crescente o decrescente, unipolare (da 0 a 1) o bipolare (da -1 a 1).

Quantità
: Ampiezza massima della modulazione.

Trasformazione
: :guilabel:`nessuna operazione` o :guilabel:`valore assoluto` (viene usato il valore assoluto del risultato della modulazione).

Destinazione
: Il parametro modificato dal modulatore, oppure un altro modulatore (:guilabel:`Modulatore`).
  Il testo sotto la destinazione indica l'escursione della modulazione: i valori aggiunti al parametro (:guilabel:`Aggiungi da:` … :guilabel:`A:`) o i fattori applicati (:guilabel:`Moltiplica da:` … :guilabel:`A:`).

Quando un modulatore è identico a uno che si trova più in alto nell'elenco, viene mostrata l'etichetta :guilabel:`sovrascritto da …`.
A livello di strumento, l'etichetta :guilabel:`sostituisce mod. predefinito` indica un modulatore che sostituisce uno dei [modulatori predefiniti](manual/soundfont-editor/tools/instrument-tools.md#doc_default_mod) del formato sf2, mentre :guilabel:`disattiva mod. predefinito` indica che la sua quantità è 0 (il modulatore predefinito viene quindi disattivato). Questi modulatori predefiniti sono quelli del soundfont, eventualmente [la sua lista propria](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod).
