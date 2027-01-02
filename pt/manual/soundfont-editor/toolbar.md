A barra de ferramentas, localizada na parte superior do editor, contém ícones para:

* [funções de edição](#doc_edit) comuns,
* alternar a [visualização](#doc_view) nos editores,
* exibir o [gravador](#doc_recorder),
* exibir o [teclado virtual](#doc_keyboard),
* exibir o [reprodutor MIDI](#doc_midi_player).


![Barra de ferramentas](images/toolbar.png "Barra de ferramentas")


## Funções de edição {#doc_edit}


Os elementos da parte esquerda da barra de ferramentas servem para as funções de edição comuns:

![nova amostra](images/toolbar_sample.png "nova amostra"){.inline} Adicionar uma amostra
: Adiciona novas [amostras](manual/soundfont-editor/editing-pages/sample-editor.md) à soundfont.
  Uma caixa de diálogo é exibida para selecionar arquivos de áudio (arquivos :file:`.wav`, :file:`.flac`, :file:`.mp3`, :file:`.ogg`, :file:`.aif`, :file:`.aiff`, :file:`.aifc` e :file:`.snd` podem ser importados), sendo possível selecionar vários arquivos de uma vez.

![novo instrumento](images/toolbar_instrument.png "novo instrumento"){.inline} Adicionar um instrumento
: Cria um novo [instrumento](manual/soundfont-editor/editing-pages/instrument-editor.md).
  Uma caixa de diálogo pede o nome do instrumento e, se houver amostras selecionadas na [árvore](manual/soundfont-editor/tree.md), oferece vinculá-las ao novo instrumento.
  Nesse caso, as amostras estéreo são posicionadas à esquerda e à direita, o loop é ativado se todas as amostras tiverem loop e, quando as amostras têm notas base diferentes, os alcances de notas são definidos automaticamente (veja a ferramenta [Posicionamento automático das amostras](manual/soundfont-editor/tools/instrument-tools.md#doc_position)).

![nova predefinição](images/toolbar_preset.png "nova predefinição"){.inline} Adicionar uma predefinição
: Cria uma nova [predefinição](manual/soundfont-editor/editing-pages/preset-editor.md).
  Uma caixa de diálogo pede o nome da predefinição e, se houver instrumentos selecionados na árvore, oferece vinculá-los à nova predefinição.
  São usados os primeiros números de banco e de predefinição disponíveis.

![ferramentas](images/toolbar_toolbox.png "ferramentas"){.inline} Caixa de ferramentas
: Clicar neste botão mostra um menu com todas as [ferramentas](manual/soundfont-editor/tools/index.md) disponíveis para os elementos selecionados na [árvore](manual/soundfont-editor/tree.md).

![desfazer](images/toolbar_undo.png "desfazer"){.inline} Desfazer
: Desfaz a última modificação, também acessível com :kbd:`Ctrl`+:kbd:`Z`.

![refazer](images/toolbar_redo.png "refazer"){.inline} Refazer
: Refaz a última modificação desfeita, também acessível com :kbd:`Ctrl`+:kbd:`Y` ou :kbd:`Ctrl`+:kbd:`Shift`+:kbd:`Z`.

![salvar](images/toolbar_save.png "salvar"){.inline} Salvar
: Salva a soundfont, também acessível com :kbd:`Ctrl`+:kbd:`S`.


## Alternar a visualização {#doc_view}


Na parte direita da barra de ferramentas, alguns ícones podem aparecer, dependendo do [editor](manual/soundfont-editor/editing-pages/index.md) exibido:

* é possível alternar entre a ![tabela](images/toolbar_table.png "tabela"){.inline} [visualização em tabela](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table), o ![alcances](images/toolbar_range.png "alcances"){.inline} [editor de alcances](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range), a página ![envelope](images/toolbar_adsr.png "envelope"){.inline} [envelopes, LFOs e filtro](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_envelope) e a ![timbre](images/toolbar_timbre.png "timbre"){.inline} [visualização do timbre](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_timbre) ao editar um instrumento,
* é possível alternar entre a ![tabela](images/toolbar_table.png "tabela"){.inline} visualização em tabela e o ![alcances](images/toolbar_range.png "alcances"){.inline} editor de alcances ao editar uma predefinição,
* é possível alternar entre as [informações gerais](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md) e os [moduladores padrão](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod) da soundfont quando o cabeçalho :guilabel:`Geral` está selecionado,
* nada é exibido nos demais casos.

A visualização escolhida é mantida quando outro instrumento ou predefinição é selecionado. A visualização exibida para o primeiro instrumento ou predefinição ao abrir uma soundfont pode ser escolhida com a opção :guilabel:`Visualização inicial` das [configurações](manual/settings.md#doc_interface).


## Gravador {#doc_recorder}


Ao clicar no ícone ![gravador](images/toolbar_recorder.png "gravador"){.inline}, abre-se uma janela com o gravador, que pode gravar em um arquivo o que o Polyphone toca, a entrada de áudio ou os sinais MIDI. O tempo decorrido é exibido na janela.


![Gravador](images/recorder.png "Gravador")


A lista do banner seleciona o modo de gravação:

Polyphone → wav
: Grava a saída do Polyphone em um arquivo :file:`.wav`.

Microfone → wav
: Grava a entrada de áudio escolhida nas [configurações](manual/settings.md#doc_general) em um arquivo :file:`.wav`, em estéreo ou mono conforme o dispositivo.
  A entrada não é enviada para a saída de áudio.

Sinais MIDI
: Grava em um arquivo :file:`.mid` o que é tocado com um teclado MIDI ou o [teclado virtual](#doc_keyboard).

O botão esquerdo pode ter dois estados (atalho :kbd:`Ctrl`+:kbd:`R`, disponível em todas as janelas, o gravador sendo aberto se necessário):

Gravar
: Inicia uma nova gravação se a captura estiver desligada.
  O arquivo é criado na pasta da última gravação, com um número adicionado ao nome se já existir um arquivo com esse nome.

Parar
: Interrompe a captura em andamento.
  A captura também é interrompida quando a janela é fechada, após uma confirmação.

O botão direito também pode ter dois estados (acessível somente se a captura estiver ligada, atalho :kbd:`Ctrl`+:kbd:`Shift`+:kbd:`R`):

Pausar
: Pausa a captura em andamento.

Retomar
: Retoma a captura em andamento.

Abaixo desses botões, o medidor mostra o nível dos canais, mesmo quando nada está sendo gravado: assim o volume pode ser ajustado antes de uma gravação. Em cada barra, uma marca da cor da barra indica por um momento o último pico, e uma marca azul o nível mais alto alcançado desde o início da gravação. Esse nível também é escrito à direita, em fundo vermelho se o nível máximo foi alcançado, o som estando então saturado. Um clique no medidor o redefine. No modo :guilabel:`Sinais MIDI`, o medidor mostra a velocidade das notas tocadas, o que confirma que os sinais são recebidos.

A parte inferior da janela lista as 5 últimas gravações, de áudio ou MIDI conforme o modo, com seu tamanho ou número de notas. Um arquivo que não existe mais é retirado da lista quando a janela é aberta. Um clique seleciona uma linha, que então mostra quatro botões:

Ouvir
: Reproduz o arquivo de áudio no Polyphone, pela saída de áudio (um segundo clique o interrompe, e selecionar outra linha durante a reprodução reproduz o arquivo dela em seu lugar), ou abre o arquivo MIDI no [reprodutor MIDI](#doc_midi_player).

Pasta
: Abre a pasta do arquivo.

Excluir
: Move o arquivo para a lixeira, após uma confirmação.

Importar
: Importa o arquivo de áudio como amostra na soundfont exibida.
  Este botão só está disponível se um editor de soundfont estiver exibido.

O menu à direita do banner contém as seguintes opções:

Iniciar automaticamente
: O botão de gravação aguarda o primeiro som ou sinal MIDI antes de iniciar a gravação.
  Após uma parada automática, a próxima gravação é aguardada da mesma forma, até um clique no botão de parada.

Parar após um silêncio
: Número de segundos sem som nem sinal MIDI que interrompe uma gravação, de 1 a 10 (:guilabel:`desativado` para nenhuma parada automática).
  O silêncio é retirado do arquivo, e uma tecla ainda pressionada não é um silêncio.

Nível de som
: Somente para a entrada de áudio: nível a partir do qual a entrada é considerada um som, acima do ruído de fundo.
  Esse nível é fixado em -90 dB para a saída do Polyphone.

Pedir um nome de arquivo
: Uma caixa de diálogo pede o nome do arquivo no início de uma gravação.

Alterar a pasta...
: Seleciona a pasta das próximas gravações, comum aos arquivos de áudio e MIDI.

Uma mensagem é exibida se uma gravação não puder continuar (disco cheio ou lento demais, arquivo atingindo 4 GB, mudança da entrada de áudio ou da taxa de amostragem da saída de áudio): o que foi gravado até então permanece no arquivo.


## Teclado virtual {#doc_keyboard}


Ao clicar no ícone ![piano](images/toolbar_piano.png "piano"){.inline}, abre-se uma janela com o teclado virtual, criado para testar amostras, instrumentos e predefinições.
Essa janela emite sinais MIDI:

* **note on** / **note off** / **aftertouch** com o teclado de piano,
* outros sinais MIDI se a **parte dos controladores MIDI** estiver expandida.

O banner no topo da janela contém uma lista para escolher o tipo de teclado (5 oitavas, 6 oitavas, 88 teclas ou 128 teclas) e exibe a nota, a velocidade e o aftertouch da nota tocada.
O menu à direita do banner mostra ou oculta o [medidor de nível](#doc_keyboard_level), a [afinação](#doc_keyboard_tuning), os [efeitos de áudio](#doc_keyboard_effects) e os [controladores MIDI](#doc_keyboard_controllers), exibidos nessa ordem acima do teclado.

A janela mantém as proporções do teclado: alterar sua largura altera sua altura.
Exibir ou ocultar uma área altera apenas a altura da janela, que cresce ou diminui pelo topo para que o teclado fique no mesmo lugar da tela (isso não é possível com o Wayland no Linux).

O teclado virtual também pode ser exibido a partir do [explorador de soundfonts](manual/soundfont-explorer.md#doc_play), para tocar os elementos dos arquivos de um diretório sem abri-los.


![Teclado virtual](images/virtual_keyboard.png "Teclado virtual")


### Elemento tocado {#doc_keyboard_element}


O visor abaixo do banner mostra o elemento tocado pelo teclado: o nome da amostra, do instrumento ou da predefinição, precedido do seu ícone e, para uma predefinição, dos seus números de banco e de predefinição. Acima, em caracteres pequenos, aparece o nome do seu arquivo (ou o nome da soundfont se ela nunca foi salva). :guilabel:`Nenhum elemento reproduzível selecionado` é exibido quando nada pode ser tocado: nenhuma amostra, instrumento ou predefinição está selecionado, vários elementos estão selecionados, ou a aba atual não é nem um editor nem um explorador de soundfonts.

As setas à direita do visor selecionam o elemento anterior ou seguinte do mesmo tipo, na ordem da [árvore](manual/soundfont-editor/tree.md) ou das listas do [explorador de soundfonts](manual/soundfont-explorer.md#doc_play). O teclado virtual mantém o foco, de modo que o novo elemento pode ser tocado imediatamente com o teclado do computador. Quando apenas um arquivo está selecionado no explorador de soundfonts, ou apenas um cabeçalho na árvore, a seta direita seleciona o primeiro elemento desse cabeçalho, ou a primeira predefinição (senão instrumento, senão amostra) do arquivo ou da soundfont. As setas também podem ser usadas com :kbd:`PageUp` e :kbd:`PageDown`, ou com a roda do mouse sobre o visor.

Dois botões adicionais acima das setas selecionam o arquivo anterior ou seguinte, também com :kbd:`Shift`+:kbd:`PageUp` e :kbd:`Shift`+:kbd:`PageDown`, ou com :kbd:`Shift`+roda do mouse sobre o visor. Com um explorador de soundfonts, trata-se do arquivo anterior ou seguinte da lista principal: se uma amostra, um instrumento ou uma predefinição estiver selecionado, o primeiro elemento do mesmo tipo é então selecionado no novo arquivo. Com um editor, trata-se do editor anterior ou seguinte na ordem das abas (os outros tipos de abas são ignorados), que mantém a sua própria seleção. Nas outras abas, estes botões ficam desativados.


### Teclado de piano


O teclado de piano emite sinais que contêm números de nota e de velocidade.
Ele pode ser controlado de três maneiras:

com o mouse
: A tecla desejada pode ser clicada com o mouse.
  A velocidade é definida de acordo com a posição vertical do clique.
  Após um clique, os movimentos seguintes dentro da mesma tecla emitem sinais de aftertouch.

com o teclado do computador
: As teclas usadas são definidas nas [configurações](manual/settings.md#doc_keyboard).
  Elas tocam assim que a janela do teclado virtual está ativa, mesmo que outro elemento dessa janela tenha o foco (um botão giratório, a lista suspensa…).

com um teclado MIDI externo
: A entrada MIDI é definida nas [configurações](manual/settings.md#doc_general).
  Se o teclado de piano estiver visível, ele mostrará o que você está tocando.


#### Marcadores e cores


* Quando um [instrumento](manual/soundfont-editor/editing-pages/instrument-editor.md) ou uma [predefinição](manual/soundfont-editor/editing-pages/preset-editor.md) está selecionado, a área não coberta pelas divisões fica **acinzentada**.
  Assim, é possível visualizar a extensão completa de um instrumento ou de uma predefinição.
* Quando uma divisão de um instrumento ou de uma predefinição está selecionada, seu alcance é exibido da mesma forma que acima.
  Além disso, sua nota base é identificada por um **marcador laranja**.
* Quando uma tecla é selecionada no teclado, ela aparece em **azul** (ou na cor de seleção escolhida nas [configurações](manual/settings.md#doc_interface) do software).
  Além disso, o alcance da divisão correspondente aparece em **azul-claro**.
  Isso se aplica somente no nível do instrumento.
* O dó central (nota 60) é identificado por um **marcador preto**.


#### Atalhos úteis


:kbd:`Ctrl`+:kbd:`K`
: Este atalho coloca o foco no teclado virtual a qualquer momento (o teclado é exibido se estiver oculto).
  Isso permite, por exemplo durante a edição de uma tabela, usar o teclado do computador para tocar em vez de editar uma célula.
  Um efeito de brilho no teclado virtual confirma que o foco está nele.

:kbd:`Ctrl`+:kbd:`1`, :kbd:`Ctrl`+:kbd:`2`, … :kbd:`Ctrl`+:kbd:`8`
: Estes atalhos mudam as oitavas tocadas com o teclado do computador.
  Depois de usar :kbd:`Ctrl`+:kbd:`1`, as oitavas mais graves podem ser tocadas.
  As oitavas mais agudas são alcançadas com :kbd:`Ctrl`+:kbd:`8`.
  Eles também funcionam assim que a janela do teclado virtual está ativa.

:kbd:`PageUp` / :kbd:`PageDown`
: Estas teclas selecionam o [elemento tocado](#doc_keyboard_element) anterior ou seguinte e, combinadas com a tecla :kbd:`Shift`, o arquivo anterior ou seguinte de um explorador de soundfonts ou o editor anterior ou seguinte.
  Elas também funcionam assim que a janela do teclado virtual está ativa.

:kbd:`→` / :kbd:`←`
: A seta para a direita ou para a esquerda toca a altura imediatamente acima ou abaixo da última tecla tocada, com a mesma velocidade.
  Combinada com a tecla :kbd:`Shift`, 6 teclas são puladas em vez de 1.

:kbd:`↑` / :kbd:`↓`
: A seta para cima ou para baixo toca a mesma altura da última tecla tocada, mas com uma velocidade maior ou menor.
  Combinada com a tecla :kbd:`Shift`, a velocidade muda em 10 em vez de 1.

As setas só tocam notas se o teclado de piano tiver o foco: caso contrário, elas agem sobre o elemento que tem o foco, por exemplo um botão giratório.


### Controladores MIDI {#doc_keyboard_controllers}


Quando a opção :guilabel:`Controladores MIDI` está marcada no menu à direita do banner, a área dos controladores MIDI é exibida acima do teclado.
Se você estiver trabalhando com moduladores, é recomendável usar esses recursos para testar sua soundfont.


![Teclado virtual com a afinação, os efeitos e os controladores MIDI](images/virtual_keyboard_2.png "Teclado virtual com a afinação, os efeitos e os controladores MIDI")


Essa área é composta de diferentes botões:

Roda de pitch
: A roda de pitch aumenta ou diminui a altura.
  Ela volta automaticamente à posição original 0.

Sensibilidade
: A sensibilidade define a amplitude da modificação da roda de pitch, em semitons.
  Por padrão, é 2 (um tom inteiro).

Pressão
: A pressão é a quantidade de pressão exercida sobre o teclado.
  Pode ser comparada ao aftertouch, mas, enquanto o aftertouch é específico de cada tecla, a pressão é um sinal global para todas as teclas.

Botões giratórios
: 3 botões giratórios permitem alterar valores de controladores MIDI.
  Para cada botão, é possível especificar um número de controlador e depois seu valor.

LED liga / desliga
: Este LED serve para definir o valor de um controlador MIDI como 0 ou 127 (útil, por exemplo, para o pedal de sustain).
  É como um botão giratório, mas com apenas dois valores possíveis.

Todos esses elementos podem ser sincronizados com um teclado MIDI conectado ao computador, se a entrada MIDI estiver configurada corretamente nas [configurações](manual/settings.md#doc_general). Valores relativos de controladores MIDI são suportados para controlar os botões giratórios.


### Efeitos de áudio {#doc_keyboard_effects}


Quando a opção :guilabel:`Efeitos` está marcada no menu à direita do banner, uma área é exibida para ajustar as principais configurações do sintetizador enquanto se toca:

Reverberação
: Um LED liga ou desliga a reverberação e, em seguida, 4 botões giratórios alteram seu nível, o tamanho da sala, a largura e o amortecimento.
  O nome de um botão giratório é exibido ao passar o mouse sobre ele.

Chorus
: Um LED liga ou desliga o chorus e, em seguida, 3 botões giratórios alteram seu nível, sua profundidade e sua frequência.

Volume
: O controle deslizante altera o volume geral.

Essas configurações são as mesmas das [configurações de som](manual/settings.md#doc_sound): uma alteração feita em um lugar é exibida no outro.
Uma alteração é progressiva e não interrompe as notas que estão sendo tocadas.


### Afinação {#doc_keyboard_tuning}


Quando a opção :guilabel:`Afinação` está marcada no menu à direita do banner, uma área é exibida com a afinação do sintetizador, a mesma das [configurações do teclado](manual/settings.md#doc_keyboard): :guilabel:`Tom de referência`, :guilabel:`Transposição` e o botão :guilabel:`Temperamentos e escalas`.
Esse botão mostra ou oculta o temperamento, sua tonalidade, a opção :guilabel:`Tocar também as notas não utilizadas` e o teclado dos ajustes finos, para uma afinação microtonal.
Quando estão ocultos, o botão mostra o nome do temperamento ou da escala em uso (com sua tonalidade), para que não seja esquecido.
Uma alteração feita nessa área é exibida nas configurações, e vice-versa.


### Medidor de nível {#doc_keyboard_level}


Quando a opção :guilabel:`Medidor de nível` está marcada no menu à direita do banner, um medidor é exibido abaixo do elemento tocado, com o nível da saída de áudio em decibéis (0 dB sendo o nível máximo). Ele funciona como o medidor do [gravador](#doc_recorder): cada canal tem uma barra, na qual uma marca da cor da barra indica por um momento o último pico, e uma marca azul o nível mais alto alcançado. Esse nível também é escrito à direita, em fundo vermelho se o nível máximo foi alcançado, o som estando então saturado.
Um clique no medidor redefine o nível mais alto, por exemplo antes de tocar outra predefinição para comparar seus volumes.


## Reprodutor MIDI {#doc_midi_player}


Ao clicar no ícone ![MIDI](images/toolbar_midi.png "MIDI"){.inline}, abre-se uma janela com o reprodutor MIDI, que toca um arquivo MIDI (:file:`.mid`, :file:`.midi`, :file:`.kar` ou :file:`.rmi`) com as soundfonts abertas ou com os arquivos selecionados em um [explorador de soundfonts](manual/soundfont-explorer.md#doc_play), para testá-las em uma música.
As soundfonts são tocadas como estão no editor, com suas alterações não salvas.
O reprodutor MIDI também está disponível no [modo sintetizador](tutorials/use-polyphone-as-a-synthesizer.md).


![Reprodutor MIDI](images/midi_player.png "Reprodutor MIDI")


A faixa no topo da janela contém, da esquerda para a direita:

* um botão para abrir um arquivo MIDI (ao abrir a janela, o último arquivo aberto é carregado novamente se ainda existir),
* o nome do arquivo, o tempo decorrido e a duração total, acima de um controle deslizante para ir a outra posição da música,
* um botão para iniciar ou pausar a reprodução, também acessível com :kbd:`Space`,
* um botão para parar a reprodução e voltar ao início,
* um botão que abre as [configurações de reprodução](#doc_midi_player_settings).

Um arquivo MIDI também pode ser aberto arrastando-o e soltando-o na janela.
Se o arquivo não puder ser lido, o motivo é exibido no lugar dos canais.
A reprodução para quando a janela é fechada.

Durante a reprodução, um teclado MIDI externo ou o [teclado virtual](#doc_keyboard) ainda podem tocar o elemento selecionado no editor junto com o arquivo (as notas do arquivo não são exibidas no teclado virtual), e o [gravador](#doc_recorder) pode gravar o resultado.


### Canais


A tabela lista os canais do arquivo que contêm notas, cada canal com suas próprias configurações:

Canal
: O número do canal; o nome de sua trilha é exibido em uma dica.
  Os botões :guilabel:`M` (silenciar) e :guilabel:`S` (solo) silenciam o canal ou fazem ouvir apenas os canais em solo.
  O botão MIDI exibe os valores MIDI atuais do canal que diferem de seu valor padrão: controladores, roda de pitch (em semitons), sua sensibilidade e pressão de canal.

Soundfont
: A soundfont tocada pelo canal: :guilabel:`Seleção`, uma das soundfonts abertas em abas, ou :guilabel:`Nenhuma` para o silêncio.
  :guilabel:`Seleção`, escolhida para todos os canais ao abrir um arquivo, toca o que está selecionado na janela principal: a soundfont da aba atual, ou o arquivo selecionado em um [explorador de soundfonts](manual/soundfont-explorer.md#doc_play), cujo nome é exibido entre parênteses.
  As outras abas (tela inicial, configurações, repositório online…) mantêm a soundfont tocada.
  Quando a seleção muda, um indicador de carregamento gira na frente do nome enquanto a soundfont é carregada, a anterior continuando a tocar nesse meio-tempo; depois, os presets desses canais voltam para :guilabel:`Auto`.

Predefinição
: Com :guilabel:`Auto`, as predefinições são escolhidas pelas mudanças de programa do arquivo (banco 128 no canal 10, para a percussão) e a predefinição atual é exibida entre parênteses.
  Caso contrário, a predefinição escolhida na lista é tocada, independentemente do que o arquivo pedir.
  Se o arquivo pedir um LSB de banco (controlador 32) que a soundfont não tem, a predefinição do mesmo banco sem LSB é tocada.
  Se essa predefinição também não existir, um ícone de aviso é exibido e as notas do canal não são tocadas.

Volume
: O LED acende quando notas começam, e o controle deslizante altera o volume do canal de -40 a +10 dB (um clique duplo o restaura para 0 dB).

A lista de soundfonts ou de predefinições é aberta com um clique duplo em uma célula, ou com um clique em uma célula já selecionada.
Essas configurações são redefinidas quando outro arquivo é aberto.


### Configurações de reprodução {#doc_midi_player_settings}


O botão à direita da faixa abre um menu com as seguintes configurações, que são mantidas quando outro arquivo é aberto:

Reprodução em loop
: A música recomeça do início quando termina.

Tempo
: Velocidade de reprodução, de 25% a 200% do tempo do arquivo (suas mudanças de tempo são mantidas).
  O tempo do arquivo é exibido em uma dica, e o tempo decorrido e a duração exibidos na faixa acompanham a velocidade de reprodução.

Tom
: Transposição de -12 a +12 semitons, exceto para a percussão (banco 128).

Um clique duplo em um controle deslizante o restaura para seu valor padrão (100% e 0).


![Configurações de reprodução](images/midi_player_settings.png "Configurações de reprodução")


O menu termina com :guilabel:`Exportar áudio...`, que grava a música em um arquivo :file:`.wav` tal como é ouvida no reprodutor: mesmas soundfonts, predefinições, volumes, silenciamento e solo, tempo e tom.
A reprodução é pausada durante a exportação, que termina quando o som das últimas notas se extingue.
Se a exportação for cancelada, o arquivo incompleto é removido.
Um arquivo MIDI também pode ser convertido em arquivo wav pela [linha de comando](manual/annexes/command-line.md#doc_render).

*[MIDI]: Musical Instrument Digital Interface