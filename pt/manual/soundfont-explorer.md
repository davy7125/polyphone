Com o Polyphone, é possível abrir um diretório a partir da [tela inicial](manual/index.md#doc_left) clicando no botão :guilabel:`Abrir diretório`. O explorador de soundfonts abre então em uma nova aba para exibir os arquivos desse diretório (seus subdiretórios não são analisados), apresentando, para cada soundfont, uma prévia do seu conteúdo.


![Explorador de soundfonts](images/soundfont_explorer.png "Explorador de soundfonts")


## Prévia das soundfonts {#doc_preview}


A lista principal, localizada no lado esquerdo da interface, contém a lista de arquivos, e o Polyphone os distingue da seguinte forma:

* os arquivos compatíveis que podem ser analisados rapidamente (formatos [.sf2](manual/annexes/the-different-soundfont-formats.md#doc_sf2), [.sf3](manual/annexes/the-different-soundfont-formats.md#doc_sf3), [.sfz](manual/annexes/the-different-soundfont-formats.md#doc_sfz) e [.dls](manual/annexes/the-different-soundfont-formats.md#doc_dls), por exemplo) são exibidos com detalhes sobre seu conteúdo,
* os arquivos compatíveis que não podem ser analisados rapidamente (formato [.sfArk](manual/annexes/the-different-soundfont-formats.md#doc_sfark), em particular) são exibidos apenas com informações básicas,
* os arquivos não compatíveis ficam acinzentados e não podem ser abertos.

Clicar em um arquivo analisável exibe, nas listas do lado direito da interface, as amostras, os instrumentos e as predefinições que ele contém. Cada item dessas listas também traz informações que ajudam a avaliar o nível de detalhe da soundfont e a quantidade de trabalho investida nela.

### Detalhes no nível do arquivo

* o tamanho e a data da última modificação são exibidos para cada arquivo,
* para as soundfonts que podem ser analisadas, são acrescentadas as seguintes informações:
  * número de amostras, instrumentos e predefinições,
  * nomes das primeiras predefinições.

Esses detalhes ficam alinhados em colunas sob um cabeçalho. O botão ![Visualização](images/toolbar_display.png "Visualização"){.inline}, à direita do campo de texto, abre um menu que permite escolher as colunas exibidas (todas podem ser ocultadas, exceto o nome) e exibir ou não o :guilabel:`Resumo das predefinições`, ou seja, os nomes das primeiras predefinições em uma segunda linha. Sem esse resumo, cada arquivo ocupa uma única linha, como em uma tabela.

### Informações de cada amostra

* tipo (mono / estéreo),
* duração total,
* duração do loop, se houver,
* taxa de amostragem.

### Informações de cada instrumento ou predefinição

* número total de divisões, parâmetros e geradores,
* número de alcances de notas distintos,
* número de alcances de velocidade distintos.

Essas informações são exibidas abaixo do nome de cada elemento. Elas podem ser ocultadas lista por lista com as opções :guilabel:`Detalhes das amostras`, :guilabel:`Detalhes dos instrumentos` e :guilabel:`Detalhes das predefinições` do menu :guilabel:`Visualização`: cada elemento ocupa então uma única linha.


## Funções de ordenação e de pesquisa {#doc_filter}


A seção superior traz um campo de texto (o atalho :kbd:`Ctrl`+:kbd:`F` coloca o foco nele). Quando ele é preenchido, o explorador exibe apenas os arquivos que atendem a pelo menos um dos seguintes critérios:

* o nome contém o texto pesquisado,
* o nome de uma das amostras, instrumentos ou predefinições contém o texto pesquisado.

As listas de amostras, instrumentos e predefinições também são filtradas para destacar os elementos correspondentes.

Um clique no cabeçalho de uma coluna ordena os arquivos por nome, tamanho, data ou número de amostras, instrumentos ou predefinições, e um novo clique inverte a ordem. O primeiro clique ordena os nomes de A a Z e as outras colunas começando pelo maior valor ou pelo arquivo mais recente. Ao ordenar por um número de elementos, os arquivos cujo conteúdo é desconhecido são sempre colocados no fim da lista.

As opções de visualização, a ordenação, bem como a largura e o estado expandido ou recolhido das listas à direita são mantidos para a próxima vez.


## Operações com arquivos {#doc_file_operations}


Ao clicar em um arquivo da lista principal, 2 ícones clicáveis aparecem antes do nome do arquivo:

* um ícone de lápis para renomear o arquivo (também acessível com :kbd:`F2`),
* um ícone de lixeira para mover o arquivo para a lixeira, após confirmação (também acessível com :kbd:`Del`).

Essas operações permitem gerenciar e organizar rapidamente uma coleção local de soundfonts.


## Tocar os elementos {#doc_play}


O botão ![MIDI](images/toolbar_midi.png "MIDI"){.inline}, à direita do botão ![Visualização](images/toolbar_display.png "Visualização"){.inline}, exibe ou oculta o [reprodutor MIDI](manual/soundfont-editor/toolbar.md#doc_midi_player), o botão ![piano](images/toolbar_piano.png "piano"){.inline} ao lado exibe ou oculta o [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard), e o botão ![gravador](images/toolbar_recorder.png "gravador"){.inline} exibe ou oculta o [gravador](manual/soundfont-editor/toolbar.md#doc_recorder), como os botões da barra de ferramentas do editor.

A amostra, o instrumento ou a predefinição selecionada nas listas da direita pode ser tocada com o teclado virtual, ou com um teclado MIDI externo mesmo que o teclado virtual esteja oculto. Como no editor, o teclado virtual mostra a extensão do elemento, ou a nota base de uma amostra. Uma amostra é tocada em loop se tiver um, e em estéreo se a opção :guilabel:`estéreo` do [reprodutor](manual/soundfont-editor/editing-pages/sample-editor.md#doc_player) de amostras estiver marcada.

O [visor](manual/soundfont-editor/toolbar.md#doc_keyboard_element) do teclado virtual mostra o elemento tocado e o nome do seu arquivo. Suas setas selecionam o elemento anterior ou seguinte e seus dois botões de arquivo o arquivo anterior ou seguinte, também com :kbd:`PageUp` / :kbd:`PageDown` e :kbd:`Shift`+:kbd:`PageUp` / :kbd:`Shift`+:kbd:`PageDown`: os arquivos de um diretório podem assim ser percorridos e tocados sem sair do teclado virtual.

Na primeira vez que um elemento de um arquivo é selecionado, a soundfont é carregada em segundo plano sem abrir uma aba. A soundfont é então mantida enquanto elementos do mesmo arquivo forem selecionados, e liberada quando outro arquivo é selecionado na lista principal.

Uma soundfont já aberta em uma aba é tocada tal como está no editor, com suas alterações não salvas.

Os canais do reprodutor MIDI definidos como :guilabel:`Seleção` tocam o arquivo selecionado na lista principal, o que permite ouvir um arquivo MIDI com cada soundfont de um diretório sem abri-las. O arquivo é carregado em segundo plano pouco depois de ser selecionado (os arquivos percorridos rapidamente com as setas não são carregados) e tocado assim que estiver pronto. Isso também funciona no [modo sintetizador](tutorials/use-polyphone-as-a-synthesizer.md), onde o reprodutor MIDI é o único botão disponível.


## Abrir uma soundfont {#doc_open_soundfont}


Um clique duplo em um item da lista principal abre o arquivo — desde que seu formato seja compatível com o Polyphone — no local configurado nas [configurações](manual/settings.md#doc_interface) com a opção :guilabel:`Visualização inicial` (as [informações gerais](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md) são exibidas por padrão).

Um clique duplo em uma [amostra](manual/soundfont-editor/editing-pages/sample-editor.md), em um [instrumento](manual/soundfont-editor/editing-pages/instrument-editor.md) ou em uma [predefinição](manual/soundfont-editor/editing-pages/preset-editor.md) abre o arquivo no elemento selecionado.

Se a soundfont já foi carregada para tocar um de seus elementos ou para o reprodutor MIDI, a aba abre imediatamente (exceto no modo sintetizador, onde o arquivo é carregado novamente).