As configurações do software são acessíveis pela [tela inicial](manual/index.md) ou pelo [menu](manual/menu.md#doc_shortcuts) (atalho :kbd:`Ctrl`+:kbd:`,`).
Elas são divididas em seis seções:

* [Geral](#doc_general)
* [Interface](#doc_interface)
* [Som](#doc_sound)
* [Teclado](#doc_keyboard)
* [Assistente de IA](#doc_ai_assistant)
* [Repositório online](#doc_repository)

Todas as modificações são salvas imediatamente.


## Geral {#doc_general}


A seção :guilabel:`Geral` permite modificar os seguintes parâmetros:

Saída de áudio
: Especifica o sistema de áudio e o dispositivo usados para tocar os sons.
  Os sistemas disponíveis dependem do sistema operacional (por exemplo, WASAPI e ASIO no Windows, ALSA e JACK no Linux, Core Audio no macOS).
  Escolher “-” desliga a saída de áudio.

Entrada de áudio
: Especifica o dispositivo gravado pelo [gravador](manual/soundfont-editor/toolbar.md#doc_recorder) no modo :guilabel:`Microfone → wav`, que só é aberto enquanto o gravador é exibido nesse modo.
  ASIO não pode ser usado para a entrada.

Tamanho do buffer
: Especifica o tamanho do buffer de áudio.
  Um buffer pequeno resulta em uma latência pequena, mas o som pode ficar com estalos.
  Com o valor :guilabel:`Padrão`, o tamanho depende do sistema de áudio.

Polifonia
: Número máximo de vozes tocadas ao mesmo tempo, de 64 a 4096 (1024 por padrão).
  Uma voz é uma amostra sendo tocada: uma nota pode usar várias vozes, duas com uma amostra estéreo, por exemplo.
  Acima desse número, algumas notas desaparecem gradualmente: primeiro as que foram soltas, depois as mais suaves.
  As notas que acabaram de começar, assim como a tecla pressionada mais aguda e a mais grave, são conservadas pelo maior tempo possível.

Carga do processador
: Parcela máxima do tempo do processador usada para calcular as vozes, de 20 a 100% (60% por padrão).
  Acima dessa parcela, algumas notas desaparecem gradualmente da mesma forma.
  Um valor alto permite tocar mais notas ao mesmo tempo, mas o som pode ficar com estalos.

Entrada MIDI
: Especifica a entrada MIDI que controla o sintetizador e o teclado virtual.

Além disso, é possível marcar as seguintes opções:

Edição estéreo: alterar amostra vinculada
: Ao editar um lado de uma amostra estéreo, o outro lado é automaticamente editado da mesma forma.
  O mesmo vale ao editar uma divisão estéreo de um instrumento: a divisão correspondente ao outro canal (com os mesmos alcances de notas e de velocidade) é editada da mesma forma.

Importação de amostra: remover silêncio inicial
: Ao importar uma amostra, qualquer área vazia localizada antes do início do ataque é removida automaticamente (mesmo efeito da ferramenta “[Cortar](manual/soundfont-editor/tools/sample-tools.md#doc_trim)” com uma detecção automática do ruído de fundo).

Importação de amostra: remover silêncio final
: Ao importar uma amostra, qualquer área vazia localizada no fim do som é removida automaticamente e substituída por um breve fade-out (mesmo efeito da ferramenta “[Cortar](manual/soundfont-editor/tools/sample-tools.md#doc_trim)” com uma detecção automática do ruído de fundo).


![Configurações, geral](images/settings_general.png "Configurações, geral")


## Interface {#doc_interface}


Esta seção mostra opções relacionadas à interface do software:

Idioma
: O idioma pode ser alterado aqui.

Nomes de notas
: As notas podem ser nomeadas pelo seu número (de acordo com a especificação MIDI) ou de acordo com o nome do dó central (C3, C4 ou C5).
  Os nomes das notas podem conter sustenidos ou bemóis.

Instância única
: Abre todos os arquivos em uma única janela.

Restaurar abas
: Reabre na inicialização as soundfonts e os diretórios que estavam abertos quando o Polyphone foi fechado, na mesma ordem, mantendo a [tela inicial](manual/index.md#doc_home) exibida. Os que foram excluídos, renomeados ou movidos nesse meio-tempo são ignorados.

Notificações
: Exibe na [tela inicial](manual/index.md#doc_home) as [notificações](manual/index.md#doc_notifications) publicadas no site (alerta, nova versão, anúncio, pedido de apoio). Quando a opção está desativada, nada é baixado.

Visualização inicial
: Seleciona a visualização a exibir quando uma soundfont é aberta, entre as seguintes: :guilabel:`Geral` (padrão), :guilabel:`Amostras`, :guilabel:`Amostras - primeira amostra`, :guilabel:`Instrumentos`, :guilabel:`Instrumentos - primeiro instrumento - Tabela`, :guilabel:`Instrumentos - primeiro instrumento - Alcances`, :guilabel:`Instrumentos - primeiro instrumento - Envelopes, LFOs, filtro`, :guilabel:`Instrumentos - primeiro instrumento - Timbre`, :guilabel:`Predefinições`, :guilabel:`Predefinições - primeira predefinição - Tabela`, :guilabel:`Predefinições - primeira predefinição - Alcances`. Para o primeiro instrumento ou predefinição, a última parte indica a página exibida: [tabela](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table), [editor de alcances](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range), [envelopes, LFOs e filtro](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_envelope) ou [visualização do timbre](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_timbre).

Ordenar divisões
: A ordem das divisões em um instrumento ou em uma predefinição pode ser alterada aqui: :guilabel:`por alcance de notas`, :guilabel:`por alcance de velocidade`, :guilabel:`em ordem alfabética` ou :guilabel:`nenhum` (a ordem de criação).

Estilo
: O estilo dos elementos da interface.
  O estilo :guilabel:`Fusion` é o padrão, e outros podem ser oferecidos dependendo do sistema operacional (Adwaita, Windows, macOS…).

Cores
: Diferentes conjuntos de cores predefinidos estão disponíveis para personalizar a aparência do Polyphone.
  Também é possível escolher manualmente as cores do texto, da janela, dos botões, da seleção e das listas.
  As cores só podem ser alteradas com os estilos :guilabel:`Fusion` e :guilabel:`Windows`.

Bordas da janela
: Exibe ou oculta as bordas da janela, para economizar espaço na tela (não disponível no macOS).
  Sem bordas, as janelas do teclado virtual, do gravador e do reprodutor MIDI são movidas arrastando o banner, que exibe o título e um botão para fechar, e são redimensionadas arrastando as bordas.

Decorações
: As decorações de fundo de algumas listas podem ser desativadas para melhorar a legibilidade.

Uma modificação do idioma, dos nomes de notas, do estilo, das cores, das bordas da janela ou das decorações é aplicada na próxima inicialização do software.


![Configurações, interface](images/settings_interface.png "Configurações, interface")


## Som {#doc_sound}


A seção :guilabel:`Som` permite modificar a reverberação (nível, tamanho da sala, amortecimento e largura) e o chorus (nível, profundidade e frequência) do sintetizador, assim como seu volume geral.
O volume geral pode ser alterado com o controlador MIDI de volume se um teclado externo estiver conectado.
Um LED à esquerda de :guilabel:`Reverberação` e de :guilabel:`Chorus` liga ou desliga cada efeito sem perder suas configurações.
Essas configurações também podem ser alteradas na janela do [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard_effects) enquanto se toca: uma alteração é progressiva e não interrompe as notas que estão sendo tocadas.

Como o modulador padrão que modifica a frequência de corte do filtro mudou entre as versões 2.01 e 2.04 das especificações sf2, é possível definir aqui qual comportamento usar:

* :guilabel:`auto` (padrão): o comportamento para o qual cada soundfont foi feita é encontrado ao abri-la. A busca se baseia nos moduladores que substituem esse modulador padrão nos instrumentos e presets, e não na versão escrita no arquivo. SoundFont 2.04 é usado se nada permitir decidir. O modulador não é definido para um arquivo na versão 2.00, que não o possui;
* :guilabel:`SoundFont 2.01`: usa a regra “baixar a frequência do filtro levando em conta a velocidade SE a velocidade for menor que 64” (uma lacuna clara e problemática pode ser ouvida entre as velocidades 63 e 64);
* :guilabel:`SoundFont 2.04`: usa a regra “baixar a frequência do filtro levando em conta a velocidade” (sem lacuna);
* :guilabel:`desativado`: esse modulador padrão não é definido.

Esta configuração não tem efeito em uma soundfont que tenha seus próprios [moduladores padrão](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod).


![Configurações, som](images/settings_sound.png "Configurações, som")


## Teclado {#doc_keyboard}


As teclas do teclado do computador usadas para controlar o [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard) são definidas na seção :guilabel:`Teclado`.
A altura pode ser aumentada ou diminuída oitava por oitava com o ajuste :guilabel:`Primeiro Dó`.

A afinação do sintetizador é ajustada na parte :guilabel:`Afinação`, também exibida no [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard_tuning):

:guilabel:`Tom de referência`
: Uma nota de lá#3 a lá4 e sua frequência: essa nota soa nessa frequência qualquer que seja o temperamento.
  A frequência fica entre 390 e 470 Hz para o lá4 (440 Hz por padrão), e nas mesmas proporções para as outras notas.

:guilabel:`Transposição`
: Transposição em semitons (de -12 a +12) das notas tocadas com o teclado virtual, o teclado do computador ou uma entrada MIDI.

:guilabel:`Temperamento`
: Temperamento igual (padrão), um dos 226 temperamentos e escalas organizados em categorias (temperamentos históricos, escalas ocidentais, escalas de outras tradições musicais, divisões iguais da oitava…) ou o temperamento personalizado.
  :guilabel:`Tonalidade` transpõe o temperamento ou a escala para que sua tônica seja a nota escolhida.

O teclado abaixo mostra o ajuste fino de cada nota em cents em relação ao temperamento igual, e um ponto marca a tonalidade:

* um valor é alterado com a roda do mouse ou arrastando verticalmente (mais fino com :kbd:`Ctrl`) e volta a 0 com um clique duplo; o temperamento exibido passa então a ser o temperamento personalizado;
* o menu de contexto de uma nota altera seu uso (:guilabel:`Nota utilizada`) e coloca nela a tonalidade (:guilabel:`Tonalidade nesta nota`);
* as notas não utilizadas por uma escala ficam em cinza: elas não são tocadas, a menos que :guilabel:`Tocar também as notas não utilizadas` esteja marcado;
* o valor da nota do tom de referência fica laranja quando não é 0: essa nota mantém a frequência do tom de referência, e todas as notas são deslocadas para compensar seu ajuste fino.

Os botões à direita restauram os valores padrão do tom de referência e da transposição, e do temperamento.
O tom de referência e o temperamento também podem ser alterados com mensagens MIDI RPN (master fine tuning, tuning program select e tuning bank select).


![Configurações, teclado](images/settings_keyboard.png "Configurações, teclado")


## Assistente de IA {#doc_ai_assistant}


Na seção :guilabel:`Assistente de IA`, é possível permitir que um assistente de IA compatível com o Model Context Protocol (MCP), como o Claude, explore, modifique e analise as soundfonts abertas no Polyphone.
Suas alterações aparecem imediatamente no editor e podem ser desfeitas como qualquer outra alteração.

Permitir que assistentes de IA acessem as soundfonts abertas
: Inicia o servidor MCP do Polyphone (desativado por padrão).
  A linha abaixo mostra o estado do servidor e seu endereço, por exemplo “Servidor iniciado, endereço: http://127.0.0.1:8642/mcp”.
  O servidor só aceita conexões vindas deste computador.

Porta
: Porta do servidor, 8642 por padrão.
  Outra porta pode ser escolhida se esta já estiver sendo usada por outro programa.

Comando para adicionar o Polyphone ao Claude Code
: Comando a ser executado em um terminal para que o Claude Code possa usar o Polyphone.
  O botão :guilabel:`Copiar` o copia para a área de transferência.

Funções disponíveis para a IA
: Lista das funções que o assistente pode chamar, agrupadas em quatro categorias: :guilabel:`Navegação`, :guilabel:`Edição`, :guilabel:`Ferramentas` e :guilabel:`Análise do som`.
  Suas descrições são as que o assistente lê, em inglês.

O tutorial “[Editar soundfonts com o Claude](tutorials/edit-soundfonts-with-claude.md)” explica como conectar o Claude ao Polyphone e dá exemplos de pedidos.


![Configurações, assistente de IA](images/settings_ai_assistant.png "Configurações, assistente de IA")


## Repositório online {#doc_repository}


O endereço de e-mail e a senha de uma conta podem ser informados aqui para vincular o Polyphone a essa conta, sendo que uma [conta Premium](premium) libera todo o [repositório online](manual/online-repository.md).
Após uma conexão bem-sucedida, o Polyphone se conecta automaticamente à conta a cada inicialização, até que o botão :guilabel:`Sair` seja usado.

O diretório usado ao baixar soundfonts do [repositório online](manual/online-repository.md) também pode ser alterado aqui.


![Configurações, repositório](images/settings_repository.png "Configurações, repositório")



*[JACK]: JACK Audio Connection Kit
*[ASIO]: Audio Stream Input/Output
*[MIDI]: Musical Instrument Digital Interface