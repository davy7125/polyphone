Ao clicar em um ou mais instrumentos na [árvore](manual/soundfont-editor/tree.md), aparece a página de edição dos instrumentos.

Esta página contém várias partes:

* a [tabela](#doc_table),
* o [editor de alcances](#doc_range), quando o botão :guilabel:`Alcances` da [barra de ferramentas](manual/soundfont-editor/toolbar.md#doc_view) é clicado,
* os [envelopes, os LFOs e o filtro](#doc_envelope), quando o botão :guilabel:`Envelopes, LFOs, filtro` da [barra de ferramentas](manual/soundfont-editor/toolbar.md#doc_view) é clicado,
* a [visualização do timbre](#doc_timbre), quando o botão :guilabel:`Timbre` da [barra de ferramentas](manual/soundfont-editor/toolbar.md#doc_view) é clicado,
* a [seção dos moduladores](#doc_modulator).


![Página do instrumento](images/edit_instrument.png "Página do instrumento")


Se apenas um instrumento estiver selecionado, a página permite editar os parâmetros globais do instrumento e os parâmetros de todas as suas divisões.

Caso vários instrumentos estejam selecionados, os parâmetros globais de cada um desses instrumentos podem ser editados.


![Página do instrumento com vários instrumentos selecionados](images/edit_multiple_instruments.png "Página do instrumento com vários instrumentos selecionados")


## Tabela {#doc_table}


### Apresentação


A tabela oferece uma visão geral e permite editar a configuração de um instrumento.
Uma alteração de um parâmetro na divisão :guilabel:`Global` se aplica a todas as divisões, exceto às divisões em que o mesmo parâmetro já está especificado (substituição local).

As linhas escritas em itálico (:guilabel:`Nota base da amostra`, :guilabel:`Comprimento da amostra` e :guilabel:`Loop`) não podem ser editadas: elas apenas lembram, a título informativo, as propriedades da amostra vinculada a cada divisão.

Os botões no canto superior esquerdo da tabela escolhem os parâmetros exibidos:

* :guilabel:`Todos`: todos os parâmetros;
* :guilabel:`Usados`: apenas os parâmetros que têm um valor ou que são alterados por um modulador, em pelo menos uma das colunas;
* :guilabel:`+`: com :guilabel:`Usados`, adiciona outro parâmetro à tabela, escolhido em um menu em que eles são agrupados por tema.

A escolha entre :guilabel:`Todos` e :guilabel:`Usados` é memorizada, separadamente para os instrumentos e para as predefinições.

Os parâmetros editáveis são:

Alcance de notas
: Alcance de notas em que a amostra será ouvida.

Alcance de velocidade
: Alcance de velocidade em que a amostra será ouvida.
  É possível definir sons diferentes para a mesma nota, com alcances de velocidade diferentes, para distinguir diferentes nuances de uma tecla de piano, por exemplo.

Atenuação (dB)
: Atenuação em decibéis aplicada à amostra.\
  Observação: o formato sf2 não permite que esse valor seja negativo no nível do instrumento; portanto, nenhuma amplificação é possível.

Balanço
: Balanço aplicado ao som, para ouvi-lo à esquerda ou à direita em estéreo.

Reprodução em loop
: ![Loop desligado](images/loop_off.png "loop desligado"){.inline} indica um som reproduzido sem loop.
  ![Loop ligado](images/loop_on.png "loop ligado"){.inline} indica um som que se repete continuamente.
  ![Release](images/sample_mode_release.png "release"){.inline} serve para disparar a reprodução de uma amostra quando uma tecla é solta. O envelope de volume continua sendo usado para definir o volume, e um ataque curto (0,2 ms) é adicionado para suavizar o início da amostra no release.
  ![Loop ligado + release](images/loop_on_end.png "loop ligado e release"){.inline} indica um som que se repete enquanto a tecla está pressionada e depois continua a tocar o restante da amostra.\
  Observação: o modo de reprodução “release” NÃO é documentado pelo formato sf2; portanto, outros reprodutores, como o FluidSynth, podem decidir não implementá-lo.
  A outra maneira de obter esse comportamento é duplicar cada amostra com uma amostra contendo um loop silencioso curto seguido do som a emitir no release.
  A amostra adicionada será lida com o parâmetro de reprodução “loop ligado + release”.
  Veja o tutorial “[Usar releases personalizados em um instrumento](tutorials/using-custom-releases-in-an-instrument.md)”.

Nota base
: Permite alterar a nota base normal de uma amostra para uma nota diferente da habitualmente usada.
  Por exemplo, se uma amostra tem a nota base 50 e é tocada no alcance de notas [49 — 51], ela será inicialmente transposta em -1, 0 e +1 semitom nas notas 49, 50 e 51, respectivamente.
  Se a nota base for então substituída por 51 no nível do instrumento, a mesma amostra será inicialmente transposta em -2, -1 e 0 semitom nas notas 49, 50 e 51, respectivamente.

Afinação (semitons e cents)
: Ajusta a afinação em semitons e em centésimos de semitom.
  Essa transposição se soma à transposição inicial relacionada à nota disparada (por exemplo, a transposição inicial de uma amostra com nota base 60 será de +2 semitons se a tecla pressionada no teclado for a 62).

Afinação (escala)
: Este parâmetro modifica o intervalo entre duas notas consecutivas e, portanto, afeta a transposição inicial ligada à nota disparada.
  Um valor de 100 representa a escala do temperamento igual: 100 centésimos de semitom são usados para transpor uma amostra de uma nota para a seguinte.
  Um valor de 0 desativa essa transposição inicial, o que significa que a amostra será tocada de forma idêntica em todas as teclas do teclado.

Filtro
: Aplica um filtro passa-baixas, especificando a frequência de corte e a ressonância.

Envelope de volume
: Altera o envelope de volume e, eventualmente, como ele varia com a nota.

Modulação
: Define uma modulação (envelope, atraso, frequência, variações com a nota) e seu efeito sobre o tom, o filtro e o volume.

Vibrato
: Define um vibrato (atraso, frequência) e seu efeito sobre o tom.

Classe exclusiva
: Este parâmetro pode definir uma ou mais classes exclusivas, atribuindo a um conjunto de divisões de uma classe o mesmo valor de parâmetro diferente de 0.
  Quando uma classe exclusiva é definida, qualquer nota disparada a partir de uma das divisões da classe exclusiva encerra todos os outros sons da mesma classe.
  O escopo de uma classe exclusiva é a predefinição em que a classe é definida (um som disparado em um instrumento encerra o som de outro instrumento se os dois instrumentos estiverem na mesma predefinição).
  Esse efeito pode ser usado em instrumentos de percussão, como um prato.
  Basicamente, tocar uma nota interrompe automaticamente outra do mesmo grupo.

Chorus e reverberação
: Indica a intensidade dos efeitos de chorus e de reverberação.
  Os efeitos são configuráveis nas [configurações](manual/settings.md#doc_sound) do software.

Nota e velocidade fixas
: Força o valor da nota e da velocidade em toda a extensão da divisão.

Offsets
: Altera as posições de início e de fim de um som durante a reprodução, assim como o início e o fim do loop.
  A unidade de um offset é a amostra (número de valores).


### Facilidades de edição na tabela


Para facilitar e agilizar a edição na tabela, os seguintes recursos foram implementados:

* a roda do mouse pode ser usada para alterar um valor (a célula precisa primeiro estar em modo de edição),
* um teclado MIDI externo (ou o [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard)) pode ser usado para definir a nota base, o alcance de notas e o alcance de velocidade (a célula precisa primeiro estar em modo de edição),
* uma seleção múltipla seguida da edição da última célula edita todas as células simultaneamente,
* as teclas :kbd:`Del` e :kbd:`Backspace` apagam o conteúdo de todas as células selecionadas,
* as divisões estéreo podem ser editadas simultaneamente se a opção estiver ativada nas [configurações](manual/settings.md#doc_general) do software,
* os nomes das notas podem ser numéricos ou textuais (com C3, C4 ou C5 como dó central), dependendo da opção escolhida nas [configurações](manual/settings.md#doc_interface),
* copiar / colar / recortar um conjunto de células (não necessariamente adjacentes) pode ser feito com :kbd:`Ctrl`+:kbd:`C` / :kbd:`Ctrl`+:kbd:`V` / :kbd:`Ctrl`+:kbd:`X`.

Não se esqueça das [ferramentas](manual/soundfont-editor/tools/instrument-tools.md) disponíveis!
Em particular, a ferramenta que permite uma [configuração baseada em notas](manual/soundfont-editor/tools/instrument-tools.md#doc_global).


### Possibilidade de silenciar divisões {#doc_solo}


Para fins de teste, é possível silenciar uma divisão ou silenciar todas as divisões exceto uma nas tabelas.
As opções são acessíveis com um clique direito no cabeçalho de uma divisão e também no menu de contexto da [árvore](manual/soundfont-editor/tree.md#doc_menu).


![Silenciar divisões em uma tabela](images/table_mute_divisions.png "Silenciar divisões em uma tabela")


## Editor de alcances {#doc_range}


O editor de alcances permite organizar rápida e graficamente as amostras de acordo com seus alcances de notas e de velocidade.
Esse gráfico também evidencia problemas de configuração, como zonas sem amostras ou sobreposições indesejadas.


![Editor de alcances](images/edit_range.png "Editor de alcances")


Cada amostra é representada por um retângulo semitransparente, de modo que a sobreposição de vários elementos seja identificável.


### Seleção de retângulos


Um simples clique esquerdo em um retângulo o seleciona e remove todas as outras seleções.
Se vários retângulos estiverem sobrepostos, cliques consecutivos alternam a seleção sob o cursor do mouse.
Um clique duplo em um retângulo abre a [amostra](manual/soundfont-editor/editing-pages/sample-editor.md) correspondente (ou o instrumento correspondente no [editor de predefinições](manual/soundfont-editor/editing-pages/preset-editor.md)).

Uma seleção múltipla é possível:

* mantendo a tecla :kbd:`Ctrl` pressionada e clicando nos diferentes retângulos para selecioná-los um a um,
* usando a tecla :kbd:`Shift`: todos os retângulos entre o primeiro retângulo clicado e o seguinte são selecionados.


### Modificar os retângulos


Depois de selecionar um ou mais retângulos, é possível, com o botão esquerdo:

* alterar o tamanho, agarrando uma das bordas de um retângulo;
* alterar a posição, apontando para o centro de um retângulo.

Se vários retângulos estiverem selecionados, todas as alterações são feitas de forma sincronizada.
A tecla :kbd:`Esc` cancela uma alteração em andamento.


### Deslocamento e zoom


Manter o clique direito pressionado permite alterar o zoom em torno do ponto selecionado.

Manter o clique esquerdo pressionado permite deslocar o gráfico se o ponto inicial não estiver sobre um retângulo.

Um clique com o botão do meio toca uma nota: a nota é dada pela posição horizontal do mouse e a velocidade pela sua posição vertical.

Um teclado logo acima da barra de rolagem horizontal mostra as teclas brancas e pretas e acompanha o zoom e o deslocamento do gráfico. Um clique em uma tecla toca a nota correspondente; a velocidade é definida de acordo com a posição vertical do clique, como no [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard). A roda do mouse sobre este teclado rola o gráfico horizontalmente.


## Envelopes, LFOs, filtro {#doc_envelope}


Esta página exibe três gráficos, de cima para baixo: os [envelopes](#doc_envelopes), os [LFOs](#doc_lfo) e a resposta do [filtro](#doc_filter).
É, portanto, uma ferramenta para entender melhor o impacto de cada um de seus parâmetros e para alterá-los com o mouse.


![Envelopes, LFOs, filtro](images/edit_envelope.png "Envelopes, LFOs, filtro")


Os parâmetros de cada gráfico e seus valores são listados à sua direita.
O nome de um parâmetro que tem seu próprio valor fica em negrito, e a seta à direita do valor o remove: volta a valer o valor da divisão :guilabel:`Global` ou o valor padrão.
Os valores só podem ser digitados quando uma única divisão ou um único instrumento está selecionado.

Os envelopes e os LFOs compartilham o mesmo eixo de tempo.
Quando o mouse está sobre um desses dois gráficos, uma linha vertical indica o mesmo instante no outro, e o terceiro gráfico mostra a resposta do filtro nesse instante.


### Envelopes {#doc_envelopes}


Os botões :guilabel:`Volume` e :guilabel:`Modulação` selecionam o envelope a editar: o envelope de volume (exibido em verde) ou o envelope de modulação (exibido em vermelho), cada um definido por 8 parâmetros.
O outro envelope é exibido com uma linha fina.
Para o envelope de modulação, dois parâmetros adicionais, :guilabel:`→ Altura` e :guilabel:`→ Filtro`, definem seu efeito sobre a altura e sobre a frequência de corte do filtro, em cents.

A parte esquerda do gráfico representa a evolução do envelope quando uma tecla é **pressionada**.
7 dos 8 parâmetros participam dessa representação:

Delay
: Duração durante a qual o envelope permanece em 0 logo após uma tecla ser pressionada. Na maioria dos casos, queremos ouvir o áudio imediatamente após pressionar as teclas, e então esse parâmetro fica em zero. No entanto, o **delay** é útil, por exemplo, para criar sons de pad mais ricos, construídos com várias camadas. Suponha que queremos introduzir uma segunda camada de som 0,5 segundo após a tecla ser pressionada: basta digitar “0.5” neste campo. Um delay não adia a reprodução do som — ele silencia o áudio. Se o delay estiver em 0,5 segundo, começaremos a ouvir a amostra tal como ela está após 0,5 segundo de reprodução, já que os primeiros 0,5 segundo foram tocados em silêncio.

Attack
: Duração, após o **delay**, durante a qual o envelope cresce de 0 até o valor máximo. Por exemplo, um som de corda friccionada, como o de um violino, tem um ataque bastante longo, enquanto o de uma corda pinçada, como o de um violão, é muito curto. Mesmo quando queremos um ataque o mais curto possível, é recomendável digitar pelo menos um valor de 0.001; caso contrário, um “clique” pode ser ouvido depois de pressionar uma tecla.

Hold
: Duração, após o **attack**, durante a qual o envelope mantém seu valor máximo.

Decay
: Duração, após o **hold**, durante a qual o envelope desce em linha reta até o valor especificado pelo **sustain**. O valor informado é o tempo necessário para uma queda de 96 dB (100% para o envelope de modulação): o **sustain** é, portanto, alcançado antes. Por exemplo, com um **decay** de 4 segundos e um **sustain** de 24 dB, a queda dura 1 segundo. Quando nenhuma redução é especificada no **sustain** (0 dB, o valor padrão), o volume durante o **decay** permanece no máximo, qualquer que seja o valor especificado.

Sustain
: Valor, após o **decay**, mantido enquanto a tecla pressionada não for solta. Assim como a **atenuação**, o valor de sustain é uma redução expressa em decibéis. Caso se queira reduzir o volume pela metade após o tempo de decay, é preciso definir um valor de 6 dB. O número “144” pode ser especificado se quisermos silenciar o som completamente.

Nota → Hold
: Variação da duração do **hold** em função da nota (veja abaixo).

Nota → Decay
: Variação da duração do **decay** em função da nota (veja abaixo).

Um valor positivo em **Nota → XXX** diminui gradualmente a duração de XXX em direção aos agudos, enquanto um valor negativo faz o contrário.
Por exemplo:

* o valor 100 divide por dois a duração de XXX a cada oitava acima do dó central (60) e a duplica a cada oitava abaixo do dó central,
* o valor -100 duplica a duração de XXX a cada oitava acima do dó central (60) e a divide por dois a cada oitava abaixo do dó central.

Esses parâmetros podem ser úteis ao criar um violão ou um piano com o pedal de sustain acionado: quanto mais grave a nota, mais tempo ela dura até não ouvirmos mais nenhum som.

A parte direita representa a evolução do envelope quando uma tecla é **solta**.
Apenas a duração do **release** participa dessa representação.
O envelope volta gradualmente a 0. Assim como no **decay**, o valor informado é o tempo necessário para uma queda de 96 dB (100% para o envelope de modulação): o silêncio é alcançado antes se o envelope não estiver no máximo quando a tecla é solta.
Sons de violinos ou de pads de sintetizador têm um tempo de release relativamente longo, enquanto o de outros sons, como os de órgão, é muito curto. Na prática, mesmo para tempos de release curtos, é recomendável definir uma duração de pelo menos 0,2 segundo, porque um tempo de release curto demais não soa agradável nem natural (mas isso também depende do que temos em mente para o instrumento que queremos criar).

Quando apenas uma divisão de um instrumento está selecionada na árvore, a [amostra](manual/soundfont-editor/editing-pages/sample-editor.md) sonora correspondente é exibida ao fundo.
Assim, é possível visualizar melhor a evolução do envelope em relação à amostra tocada.


#### Mover os pontos


Cada ponto do envelope em edição pode ser movido com o botão esquerdo:

* os finais de **delay**, **attack**, **hold** e **release** se movem horizontalmente;
* o final do **decay** se move nas duas direções: horizontalmente para o **decay**, verticalmente para o **sustain**;
* o ponto em que a tecla é solta se move verticalmente, para o **sustain**.

Os parâmetros do ponto sob o cursor do mouse e seus valores são exibidos em um canto superior do gráfico.
Quando vários pontos estão no mesmo lugar, o círculo é dividido em partes, da primeira etapa à esquerda até a última à direita.

Os parâmetros **Nota → Hold** e **Nota → Decay** são editados com uma pequena régua que atravessa o final do **hold** ou do **decay**: sua extremidade superior indica a duração para a nota mais aguda da divisão, sua extremidade inferior a duração para a nota mais grave.
Mover uma extremidade altera apenas a duração da sua nota, enquanto a outra extremidade permanece no lugar; mantendo a tecla :kbd:`Ctrl` pressionada, as duas extremidades se movem em torno do meio da régua.
A régua aparece quando o mouse se aproxima do ponto e continua visível quando o parâmetro é diferente de 0.

A tecla :kbd:`Shift` permite um ajuste mais fino.
Empurrar um ponto contra a borda direita do gráfico desloca a visualização ou diminui o zoom, para alcançar durações mais longas.
A tecla :kbd:`Esc` cancela uma alteração em andamento.
Um clique duplo em um ponto redefine seus parâmetros (apenas **Nota → Hold** ou **Nota → Decay** para uma extremidade da régua): volta a valer o valor da divisão :guilabel:`Global` ou o valor padrão.

Se várias divisões ou instrumentos estiverem selecionados, todos os seus envelopes são alterados juntos: as durações na mesma proporção, os outros valores na mesma quantidade.
Nesse caso, os LFOs e o filtro são apenas exibidos.


### LFOs {#doc_lfo}


Os LFOs (osciladores de baixa frequência) produzem as modulações periódicas, como um vibrato ou um tremolo.
Cada um deles é uma onda triangular que começa após um **delay**.

Os botões :guilabel:`Modulação` e :guilabel:`Vibrato` selecionam o LFO a editar, sendo o outro exibido com uma linha fina.
O LFO de modulação pode agir sobre a altura (:guilabel:`→ Altura`, em cents), sobre a frequência de corte do filtro (:guilabel:`→ Filtro`, em cents) e sobre o volume (:guilabel:`→ Volume`, em decibéis), enquanto o LFO de vibrato age apenas sobre a altura.
A amplitude da curva é sempre a mesma: ela não representa a intensidade desses efeitos.

Dois pontos se movem horizontalmente com o botão esquerdo:

* o primeiro, onde começam as oscilações, para o **delay**;
* o segundo, no fim de um período, para a **frequência** (a duração do período também é exibida).

As teclas :kbd:`Shift` e :kbd:`Esc` e o clique duplo têm o mesmo efeito que nos envelopes.
Se os períodos estiverem próximos demais para serem desenhados, uma faixa colorida os substitui: aumente o zoom para vê-los.


### Filtro {#doc_filter}


O terceiro gráfico mostra a resposta do filtro passa-baixas: a atenuação ou a amplificação de cada frequência, em decibéis.
Seu ponto se move nas duas direções com o botão esquerdo: horizontalmente para o **corte**, verticalmente para a **ressonância**.
As teclas :kbd:`Shift` e :kbd:`Esc` e o clique duplo têm o mesmo efeito que nos envelopes.

Se o envelope de modulação ou o LFO de modulação alterar a frequência de corte, uma faixa colorida mostra as frequências percorridas durante uma nota, e duas curvas tracejadas mostram a resposta nas duas extremidades dessa faixa.
A frequência mais baixa e a mais alta são escritas no canto superior direito.
O efeito dos [moduladores](#doc_modulator) não é representado.


### Deslocamento e zoom


Manter o clique direito pressionado permite alterar o zoom em torno do ponto selecionado.

Manter o clique esquerdo pressionado permite deslocar o gráfico se o clique não começar sobre um ponto da curva.
Os envelopes e os LFOs se deslocam juntos.


## Visualização do timbre {#doc_timbre}


A visualização do timbre mostra, ao longo de todo o teclado, o timbre de um instrumento **tal como é ouvido**: o nível de cada harmônico, depois que cada amostra é transposta para as notas que toca e depois de aplicados a atenuação, o filtro e os moduladores de sua divisão.
As irregularidades se tornam visíveis, em particular as rupturas nas junções entre amostras.
A partir desta visualização, é possível criar notas calculadas, remover amostras redundantes e corrigir o timbre ou o nível de uma amostra.
A visualização mede e propõe; nada é aplicado automaticamente.


![Visualização do timbre](images/edit_timbre.png "Visualização do timbre")


### Divisões consideradas


A visualização mostra o que é tocado na velocidade escolhida com o controle deslizante :guilabel:`Velocidade` no topo (100 por padrão, depois a última usada).

As divisões consideradas são aquelas que tocam nessa velocidade e que não são tocadas apenas quando a tecla é solta (modo de reprodução “release”), estejam [silenciadas](#doc_solo) ou não.
As divisões que tocam a mesma nota (par estéreo, camadas) são combinadas: suas potências se somam.

Uma **nota base** reúne todas as divisões que têm essa nota base, eventualmente com vários alcances de notas.
As amostras são analisadas em segundo plano (o número de amostras restantes é exibido em um quadro no canto superior direito do mapa): os harmônicos são medidos no loop ou, se não houver loop, na parte estável do som.
Essas análises são mantidas até que os dados, o loop, a nota base ou a correção de afinação de uma amostra mudem.


### Mapa


Cada coluna é uma nota, alinhada com o teclado exibido abaixo, e cada linha um harmônico (H1: fundamental, H2: segundo harmônico...), o harmônico 1 ficando embaixo, como em um espectrograma.
Os 10 primeiros harmônicos são exibidos um a um, pois o ouvido os distingue individualmente; os seguintes, percebidos em conjunto como brilho, são agrupados em bandas de um terço de oitava (11-12, 13-16, 17-20...) para que muitos harmônicos agudos e fracos não pesem mais do que os primeiros.
Os parciais acima de 16 kHz são ignorados, e os harmônicos que ficam mais de 60 dB abaixo do mais forte da nota não são comparados.

Acima do mapa, linhas de resumo mostram para cada nota:

* :guilabel:`Nível`: nível total,
* :guilabel:`Desvio de timbre`: desvio da nota base em relação à sua referência (hachurado quando a referência é menos confiável, nas extremidades do teclado),
* e, à escolha no menu :guilabel:`Opções` (seção :guilabel:`Visualização`): :guilabel:`Brilho` (centro de gravidade dos harmônicos), :guilabel:`Ímpares / pares` (harmônicos ímpares comparados aos harmônicos pares), :guilabel:`Ruído` (relação entre harmônicos e ruído) e :guilabel:`Transposição` (azul quando a amostra é transposta para baixo, vermelho quando é transposta para cima, em uma escala fixa de uma oitava).

No mapa, linhas verticais marcam as junções entre divisões (mais grossas quando a amostra muda), um ponto marca cada nota base, os harmônicos ausentes (fora da banda da amostra ou da saída, acima de 16 kHz) e as notas que não tocam nada ficam vazios (estas esmaecidas no teclado), e hachuras mostram os valores medidos de forma pouco confiável ou em análise.
Quando a nota base de uma divisão está fora do seu alcance de notas (extensão de um registro de órgão, por exemplo), ela é mostrada na nota mais próxima tocada pela divisão, com um triângulo apontando para a nota base real no lugar do ponto; seu desvio continua sendo medido tocando a divisão na nota base (:guilabel:`Tocado na nota base` no gráfico de barras).
Uma dica dá os valores da célula sob o cursor do mouse: nota, harmônico, nível, desvio, amostras, transposição e fator de duração (o ataque, o trêmolo e os batimentos são mais rápidos quando uma amostra é transposta para cima).

A lista :guilabel:`Visualização` escolhe o que as cores representam:

Níveis
: Nível de cada harmônico em relação ao mais forte da nota: o timbre independentemente do nível, que é mostrado pela linha de resumo :guilabel:`Nível`.

Desvio em relação à referência
: Diferença entre a nota base e sua referência para cada harmônico, em todas as notas tocadas pela nota base: forte demais (vermelho) ou fraco demais (azul).

Saltos
: Diferença em relação à nota anterior: as rupturas nas junções.

Os tons de cinza mostram uma grandeza (quanto mais contrastada, mais forte), o vermelho e o azul um desvio (vermelho: forte demais ou transposto para cima, azul: fraco demais ou transposto para baixo).
A escala é exibida abaixo da lista, e sua dica explica as cores; ela é fixa: 60 dB para os níveis e o dobro do máximo (16 dB por padrão) para os desvios e os saltos.
O menu :guilabel:`Opções` também permite tocar as notas clicadas.
O teclado na parte inferior do mapa toca o instrumento na velocidade da visualização.
Manter o clique direito pressionado dilata o eixo horizontal em torno do ponto selecionado, e manter o clique esquerdo pressionado ou usar a barra de rolagem horizontal abaixo do teclado o desloca.


### Referência e decisões


A **referência** de uma nota base é o que suas vizinhas preveem: as notas base vizinhas são tocadas na sua nota (com os parâmetros de suas divisões) e seus níveis são interpolados harmônico por harmônico, em dB.
Nas duas extremidades do teclado, a referência é extrapolada a partir das duas vizinhas do mesmo lado, o que é menos confiável.
A lista :guilabel:`Referência` define o número de notas vizinhas consideradas: com :guilabel:`2 notas vizinhas` (uma de cada lado), os níveis são interpolados como acima; a partir de :guilabel:`4 notas vizinhas`, é usada em vez disso uma regressão robusta sobre as vizinhas de cada lado, para que uma vizinha defeituosa pese menos.

O desvio de uma nota base em relação à sua referência é resumido por dois números:

* o desvio de **nível**, diferença dos níveis totais, que pode ser corrigido pela atenuação,
* o desvio de **timbre**, média dos desvios das linhas depois de removido o desvio de nível, cada linha pesando de acordo com sua intensidade sonora (um harmônico fraco conta, sem dominar).

A faixa :guilabel:`Decisões` dá um rótulo a cada nota base e a cada junção, com uma forma e uma cor:

Coerente ✓ (cinza)
: O desvio de timbre está dentro da tolerância.

Redundante − (cinza)
: A nota base é coerente, e removê-la mudaria suas notas menos do que o limiar de redundância, sem ruptura na nova junção: ela pode ser removida.

A corrigir ~ (vermelho-claro)
: O desvio de timbre está entre a tolerância e o máximo: o timbre pode ser corrigido.

Diferente demais × (vermelho)
: O desvio de timbre ultrapassa o máximo: a nota base pode ser removida ou substituída por uma nota calculada.

Ruptura + (vermelho)
: Em uma mudança de amostra, o salto de timbre ultrapassa o limiar de ruptura e existe uma nota sem amostra entre as duas notas base: uma nota calculada pode ser criada ali.

Nível ▲ ▼ (vermelho / azul)
: O desvio de nível ultrapassa 2,5 dB (▲ alto demais, ▼ baixo demais): a atenuação pode ser corrigida.

Os limiares de timbre são ajustados com o controle deslizante :guilabel:`Tolerância` (6 dB por padrão, em passos de 0,5 dB).
O máximo, a redundância e a ruptura acompanham a tolerância: 10,7 dB, 3,3 dB e 8 dB para uma tolerância de 6 dB, na mesma proporção para outros valores (o ícone de informação ao lado do rótulo :guilabel:`Tolerância` os exibe ao passar o mouse sobre ele ou ao clicar nele).
A tolerância padrão é adequada aos desvios naturais da maioria dos instrumentos amostrados (pianos, violões, guitarras, madeiras, bancos General MIDI: 70% das notas base se desviam menos de 5,7 a 7,1 dB de suas vizinhas), enquanto um instrumento mais homogêneo, como um instrumento amostrado em cada nota, pode ser verificado com mais rigor.
O limiar de nível é fixo em 2,5 dB: ao contrário do timbre, os desvios de nível dependem pouco do instrumento.
Uma junção ou um desvio pode ser intencional (um instrumento que se torna outro, a repetição de uma mixtura): os rótulos são apenas propostas.


### Detalhes e ações


Um clique em uma nota mostra abaixo do mapa o que ela toca.
O título indica a nota, a nota base que a toca e o rótulo dessa nota base; as seções seguintes são recolhidas ou expandidas com um clique em seu título, e uma seção recolhida mostra seu valor principal:

* :guilabel:`Desvio em relação à referência`: nível, timbre e confiança da nota base,
* :guilabel:`Junções`: saltos de nível e de timbre com as notas anterior e seguinte,
* :guilabel:`Renderização comparada ao modelo`: após a ação :guilabel:`Verificar por renderização`,
* :guilabel:`Se removida`: maior desvio nas notas da nota base e salto na nova junção entre suas vizinhas,
* :guilabel:`Amostras`: transposição, atenuação e filtro de cada amostra,
* :guilabel:`Medidas`: nível, brilho, inclinação espectral, harmônicos ímpares / pares, ruído, afinação e fator de duração do que é ouvido.

Um ícone na última coluna marca a linha de onde vem um rótulo (mesmas formas da faixa :guilabel:`Decisões`, nome exibido ao passar o mouse); uma seção recolhida mostra os ícones de suas linhas.

O gráfico de barras compara os níveis ouvidos com a referência em uma nota base ou, em outra nota, com a nota calculada que ela poderia receber (desenhada também no mapa com a visualização :guilabel:`Níveis` em uma nota sem amostra).

Um clique em uma nota base seleciona suas divisões na [árvore](manual/soundfont-editor/tree.md), e selecionar divisões na árvore seleciona suas notas base.
Várias notas base podem ser selecionadas mantendo a tecla :kbd:`Ctrl` pressionada e clicando nelas uma a uma, ou com a tecla :kbd:`Shift`: todas as notas base entre a primeira clicada e a seguinte são selecionadas.

Os botões à direita se aplicam às notas base selecionadas:

Criar uma nota aqui...
: Em uma nota sem amostra: a nota base mais próxima é transposta e os níveis de seus harmônicos são interpolados (ou extrapolados) a partir de uma segunda nota base. As notas base usadas podem ser escolhidas, e um aviso é exibido quando a nota está longe delas. Os alcances de notas ao redor são ajustados; as divisões inteiramente contidas no alcance da nova nota são removidas. As notas base são comparadas nas notas onde são ouvidas, o que também permite as extensões (notas base fora do alcance de notas de suas divisões).

Remover...
: As divisões da nota base são removidas e suas vizinhas assumem suas notas. As amostras que não são mais usadas também podem ser removidas.

Substituir por uma nota calculada...
: A nota base é substituída por uma nota calculada a partir de suas vizinhas, com a mesma nota base e nas mesmas notas: os alcances de notas das vizinhas não mudam.

Corrigir o timbre...
: Abre a janela de [correção](#doc_timbre_correction).

Corrigir o nível
: A atenuação das divisões é alterada para que o desvio de nível se torne zero (uma atenuação não pode ser negativa).

Verificar por renderização
: A nota é tocada pelo motor de som e os harmônicos do resultado são medidos: eles são exibidos no gráfico de barras e comparados ao modelo na seção :guilabel:`Renderização comparada ao modelo`, para verificar o cálculo da visualização.

O menu :guilabel:`Ações` seleciona todas as notas base (ou junções) que têm um rótulo e aplica a elas a ação correspondente, após uma confirmação: corrigir as notas base a corrigir, substituir as diferentes demais, remover as redundantes, criar notas calculadas nas rupturas, corrigir os níveis que se desviam.
Elas são processadas da pior para a menos ruim, com as referências recalculadas após cada ação: uma nota base defeituosa também distorce a referência de suas vizinhas, que parecem meio defeituosas enquanto ela não for corrigida.

Cada ação, ou série de ações, pode ser desfeita em uma única etapa (:kbd:`Ctrl`+:kbd:`Z`).


### Correção do timbre {#doc_timbre_correction}


![Correção do timbre](images/timbre_correction.png "Correção do timbre")


A janela mostra, para cada linha, os níveis ouvidos, o alvo e o resultado esperado.
O ganho de cada linha é aplicado aos dados das amostras com uma curva de fase mínima que acompanha a altura: a correção continua válida em todas as notas da divisão, qualquer que seja a transposição, e o loop é mantido. A mesma correção é aplicada às duas amostras de um par estéreo.
São oferecidos os seguintes parâmetros:

Referência
: Alvo da correção: a referência da nota base, com a escolha da lista :guilabel:`Referência` da vista pré-selecionada, ou :guilabel:`Alinhamento com uma nota base` (outra nota base tocada na nota, útil nas extremidades do teclado, onde a referência é extrapolada).

Intensidade
: Parte do desvio de cada linha que é corrigida. Um desvio menor que um terço da tolerância (2 dB por padrão) não é corrigido, apenas a parte que o excede é corrigida, e uma linha é modificada em no máximo 12 dB.

Harmônicos corrigidos
: Todas as linhas, ou apenas as linhas até uma linha dada.

Corrigir o nível (atenuação)
: O desvio de nível também é corrigido, pela atenuação das divisões, o que não altera os dados. Se a atenuação tiver que ficar negativa, o restante vai para os dados, dentro do limite do fundo de escala. Desmarcado, o nível ouvido é mantido: a correção do timbre não o altera.

A seção :guilabel:`Audição` compara o som original (A) e o som corrigido (B) com o botão :guilabel:`Reproduzir`, na nota em que a nota base é ouvida.
Se o som corrigido ultrapassar o fundo de escala, os dois sons são abaixados na mesma medida para a comparação; depois de aplicada a correção, a amostra é abaixada e a atenuação compensa.
Quando uma amostra também é usada por outras divisões ou instrumentos, o Polyphone pergunta se ela deve ser duplicada para as notas base corrigidas ou modificada em toda parte (a resposta pode ser memorizada até o Polyphone ser fechado).


## Moduladores {#doc_modulator}


A seção inferior da página de edição dos instrumentos é destinada à criação de moduladores, globalmente para um instrumento ou para uma divisão específica.
Quando você toca um instrumento, um modulador escuta um ou dois sinais MIDI e modifica um dos parâmetros da tabela de acordo com a regra matemática configurada.
A saída de um modulador também pode ser usada como entrada de outro modulador (esse recurso surgiu na versão 2.04 do [formato sf2](manual/annexes/the-different-soundfont-formats.md#doc_sf2) e pode não ser suportado por alguns sintetizadores).


![Editor de moduladores](images/modulator_editor_2.png "Editor de moduladores")


Os botões à esquerda servem para:

* expandir / recolher a área dos moduladores,
* adicionar / remover um modulador,
* copiar / colar / duplicar um ou mais moduladores.

Quando um modulador é adicionado, a borda da célula correspondente na tabela fica mais grossa (veja a afinação na coluna :guilabel:`Global` acima).

Os moduladores de uma divisão (ou da divisão global) só são exibidos se uma única divisão estiver selecionada.
Quando a seção está recolhida, um resumo lista o número de moduladores e os parâmetros que eles modificam.
Selecionar células na tabela seleciona os moduladores que atuam sobre os parâmetros correspondentes, e vice-versa.

Cada modulador é composto dos seguintes elementos, da esquerda para a direita:

Fontes
: A primeira fonte é um sinal MIDI: a velocidade ou a nota tocada, a pressão polifônica, a pressão de canal, a roda de pitch, a sensibilidade da roda de pitch ou um controlador MIDI (:guilabel:`CC`).
  Também pode ser a saída de um ou mais outros moduladores (:guilabel:`Link`), aqueles que têm este modulador como destino.
  A segunda fonte é opcional e modifica o efeito da primeira.

Curvas
: Ao lado de cada fonte, um botão dá acesso a uma grade de curvas para escolher como o sinal é convertido: linear, côncava, convexa ou em degrau, ascendente ou descendente, unipolar (de 0 a 1) ou bipolar (de -1 a 1).

Quantidade
: Amplitude máxima da modulação.

Transformação
: :guilabel:`nenhuma operação` ou :guilabel:`valor absoluto` (o valor absoluto do resultado da modulação é usado).

Destino
: O parâmetro modificado pelo modulador, ou outro modulador (:guilabel:`Modulador`).
  O texto abaixo do destino indica a amplitude da modulação: os valores somados ao parâmetro (:guilabel:`Somar de` … :guilabel:`Até`) ou os fatores aplicados a ele (:guilabel:`Multiplicar de` … :guilabel:`Até`).

Quando um modulador é idêntico a outro localizado acima na lista, é exibida a indicação :guilabel:`sobrescrito por`.
No nível do instrumento, a indicação :guilabel:`substitui mod. padrão` indica um modulador que substitui um dos [moduladores padrão](manual/soundfont-editor/tools/instrument-tools.md#doc_default_mod) do formato sf2, e :guilabel:`desativa mod. padrão` indica que sua quantidade é 0 (o modulador padrão fica então desativado). Esses moduladores padrão são os da soundfont, eventualmente [sua própria lista](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod).
