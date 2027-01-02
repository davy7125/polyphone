Las preferencias del programa son accesibles desde la [pantalla de inicio](manual/index.md) o desde el [menú](manual/menu.md#doc_shortcuts) (atajo :kbd:`Ctrl`+:kbd:`,`).
Se dividen en seis secciones:

* [General](#doc_general)
* [Interfaz](#doc_interface)
* [Sonido](#doc_sound)
* [Teclado](#doc_keyboard)
* [Asistente de IA](#doc_ai_assistant)
* [Repositorio en línea](#doc_repository)

Todas las modificaciones se guardan inmediatamente.


## General {#doc_general}


La sección :guilabel:`General` permite modificar los siguientes parámetros:

Salida de audio
: Indica el sistema de audio y el dispositivo que se usan para reproducir los sonidos.
  Los sistemas disponibles dependen del sistema operativo (por ejemplo WASAPI y ASIO en Windows, ALSA y JACK en Linux, Core Audio en macOS).
  Elegir «-» desactiva la salida de audio.

Entrada de audio
: Especifica el dispositivo grabado por la [grabadora](manual/soundfont-editor/toolbar.md#doc_recorder) en el modo :guilabel:`Micrófono → wav`, que solo se abre mientras la grabadora se muestra en este modo.
  ASIO no se puede usar para la entrada.

Tamaño del búfer
: Indica el tamaño del búfer de audio.
  Un búfer pequeño da una latencia baja, pero el sonido puede volverse entrecortado.
  Con el valor :guilabel:`Por defecto`, el tamaño depende del sistema de audio.

Polifonía
: Número máximo de voces reproducidas a la vez, de 64 a 4096 (1024 por defecto).
  Una voz es una muestra en reproducción: una nota puede usar varias voces, por ejemplo dos con una muestra estéreo.
  Por encima de este número, algunas notas se desvanecen: primero las que se han soltado, luego las más suaves.
  Las notas que acaban de empezar, así como la nota más aguda y la más grave de las que se mantienen pulsadas, se conservan el mayor tiempo posible.

Carga del procesador
: Proporción máxima del tiempo de procesador utilizada para calcular las voces, del 20 al 100 % (60 % por defecto).
  Por encima de esta proporción, algunas notas se desvanecen de la misma manera.
  Un valor alto permite tocar más notas a la vez, pero el sonido puede volverse entrecortado.

Entrada MIDI
: Indica la entrada MIDI que controla el sintetizador y el teclado virtual.

Además, se pueden marcar las siguientes opciones:

Edición estéreo: cambiar muestra enlazada
: Al editar un lado de una muestra estéreo, el otro lado se edita automáticamente de la misma manera.
  Lo mismo ocurre al editar una división estéreo de un instrumento: la división correspondiente al otro canal (con los mismos rangos de notas y de velocidad) se edita de la misma manera.

Importar muestras: eliminar silencio al inicio
: Al importar una muestra, cualquier zona vacía situada antes del comienzo del ataque se elimina automáticamente (mismo efecto que la herramienta «[Recortar](manual/soundfont-editor/tools/sample-tools.md#doc_trim)» con una detección automática del ruido de fondo).

Importar muestras: eliminar silencio al final
: Al importar una muestra, cualquier zona vacía situada al final del sonido se elimina automáticamente y se sustituye por un breve fundido de salida (mismo efecto que la herramienta «[Recortar](manual/soundfont-editor/tools/sample-tools.md#doc_trim)» con una detección automática del ruido de fondo).


![Preferencias, general](images/settings_general.png "Preferencias, general")


## Interfaz {#doc_interface}


Esta sección muestra opciones relacionadas con la interfaz del programa:

Idioma
: Aquí se puede cambiar el idioma.

Nombres de las notas
: Las notas se pueden nombrar por su número (según la especificación MIDI) o según el nombre del do central (C3, C4 o C5).
  Los nombres de las notas pueden incluir sostenidos o bemoles.

Instancia única
: Abre todos los archivos en una sola ventana.

Restaurar las pestañas
: Vuelve a abrir al inicio los soundfonts y directorios que estaban abiertos al cerrar Polyphone, en el mismo orden, y la [pantalla de inicio](manual/index.md#doc_home) sigue mostrándose. Los que se han eliminado, renombrado o movido entretanto se omiten.

Notificaciones
: Muestra en la [pantalla de inicio](manual/index.md#doc_home) las [notificaciones](manual/index.md#doc_notifications) publicadas en el sitio web (alerta, nueva versión, anuncio, llamamiento de apoyo). Cuando la opción está desactivada, no se descarga nada.

Vista de inicio
: Permite elegir la vista que se muestra al abrir un soundfont entre las siguientes: :guilabel:`General` (por defecto), :guilabel:`Muestras`, :guilabel:`Muestras - primera muestra`, :guilabel:`Instrumentos`, :guilabel:`Instrumentos - primer instrumento - Tabla`, :guilabel:`Instrumentos - primer instrumento - Rangos`, :guilabel:`Instrumentos - primer instrumento - Envolventes, LFO, filtro`, :guilabel:`Instrumentos - primer instrumento - Timbre`, :guilabel:`Conjuntos`, :guilabel:`Conjuntos - primer conjunto - Tabla`, :guilabel:`Conjuntos - primer conjunto - Rangos`. Para el primer instrumento o conjunto, la última parte indica la página mostrada: [tabla](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_table), [editor de rangos](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_range), [envolventes, LFO y filtro](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_envelope) o [vista de timbre](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_timbre).

Ordenar divisiones
: Aquí se puede cambiar el orden de las divisiones dentro de un instrumento o de un conjunto: :guilabel:`por rango de notas`, :guilabel:`por rango de velocidad`, :guilabel:`en orden alfabético` o :guilabel:`ninguna` (el orden de creación).

Estilo
: El estilo de los elementos de la interfaz.
  El estilo :guilabel:`Fusion` es el predeterminado, y se pueden ofrecer otros según el sistema operativo (Adwaita, Windows, macOS…).

Colores
: Hay distintos juegos de colores predefinidos para personalizar el aspecto de Polyphone.
  También se pueden elegir manualmente los colores del texto, de la ventana, de los botones, de la selección y de las listas.
  Los colores solo se pueden cambiar con los estilos :guilabel:`Fusion` y :guilabel:`Windows`.

Bordes de la ventana
: Muestra u oculta los bordes de la ventana, para ganar espacio en la pantalla (no disponible en macOS).
  Sin bordes, las ventanas del teclado virtual, de la grabadora y del reproductor MIDI se mueven arrastrando su banner, que muestra su título y un botón de cierre, y se redimensionan arrastrando sus bordes.

Decoraciones
: Las decoraciones de fondo de algunas listas se pueden desactivar para mejorar la legibilidad.

Las modificaciones del idioma, de los nombres de las notas, del estilo, de los colores, de los bordes de la ventana o de las decoraciones se aplican la próxima vez que se inicia el programa.


![Preferencias, interfaz](images/settings_interface.png "Preferencias, interfaz")


## Sonido {#doc_sound}


La sección :guilabel:`Sonido` permite modificar la reverberación (nivel, tamaño de la sala, amortiguación y anchura) y el coro (nivel, profundidad y frecuencia) del sintetizador, así como su volumen general.
El volumen general se puede cambiar con el controlador MIDI de volumen si hay un teclado externo conectado.
Un LED a la izquierda de :guilabel:`Reverberación` y de :guilabel:`Coro` activa o desactiva cada efecto sin perder sus ajustes.
Estos ajustes también se pueden cambiar en la ventana del [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard_effects) mientras se toca: un cambio es progresivo y no interrumpe las notas que se están tocando.

Como el modulador por defecto que modifica la frecuencia de corte del filtro cambió entre las versiones 2.01 y 2.04 de las especificaciones sf2, aquí se puede elegir qué comportamiento usar:

* :guilabel:`auto` (por defecto): el comportamiento para el que se hizo cada soundfont se encuentra al abrirlo. La búsqueda se basa en los moduladores que sustituyen a este modulador por defecto en los instrumentos y presets, no en la versión escrita en el archivo. Se usa SoundFont 2.04 si nada permite decidir. El modulador no se define para un archivo en versión 2.00, que no lo tiene;
* :guilabel:`SoundFont 2.01`: usa la regla «bajar la frecuencia del filtro teniendo en cuenta la velocidad SI la velocidad es inferior a 64» (se oye un salto claro y molesto entre las velocidades 63 y 64);
* :guilabel:`SoundFont 2.04`: usa la regla «bajar la frecuencia del filtro teniendo en cuenta la velocidad» (ya sin salto);
* :guilabel:`deshabilitado`: este modulador por defecto no se define.

Este ajuste no tiene efecto en un soundfont que tenga sus propios [moduladores por defecto](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md#doc_default_mod).


![Preferencias, sonido](images/settings_sound.png "Preferencias, sonido")


## Teclado {#doc_keyboard}


Las teclas del teclado del ordenador que se usan para controlar el [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard) se definen en la sección :guilabel:`Teclado`.
La altura se puede subir o bajar octava a octava con el ajuste :guilabel:`Primer do`.

La afinación del sintetizador se ajusta en la parte :guilabel:`Afinación`, que también se muestra en el [teclado virtual](manual/soundfont-editor/toolbar.md#doc_keyboard_tuning):

:guilabel:`Diapasón de referencia`
: Una nota de la#3 a la4 y su frecuencia: esta nota suena a esta frecuencia sea cual sea el temperamento.
  La frecuencia está entre 390 y 470 Hz para el la4 (440 Hz por defecto), y en las mismas proporciones para las demás notas.

:guilabel:`Transposición`
: Transposición en semitonos (de -12 a +12) de las notas tocadas con el teclado virtual, el teclado del ordenador o una entrada MIDI.

:guilabel:`Temperamento`
: Temperamento igual (por defecto), uno de los 226 temperamentos y escalas ordenados por categorías (temperamentos históricos, escalas occidentales, escalas de otras tradiciones musicales, divisiones iguales de la octava…), o el temperamento personalizado.
  :guilabel:`Tonalidad` transpone el temperamento o la escala para que su tónica sea la nota elegida.

El teclado de debajo muestra el ajuste fino de cada nota en cents respecto al temperamento igual; un punto marca la tonalidad:

* un valor se cambia con la rueda del ratón o arrastrando verticalmente (más fino con :kbd:`Ctrl`) y vuelve a 0 con un doble clic; el temperamento mostrado pasa entonces a ser el temperamento personalizado;
* el menú contextual de una nota cambia su uso (:guilabel:`Nota utilizada`) y coloca en ella la tonalidad (:guilabel:`Tonalidad en esta nota`);
* las notas no utilizadas por una escala aparecen en gris: no se tocan, salvo si :guilabel:`Tocar también las notas no utilizadas` está marcado;
* el valor de la nota del diapasón de referencia es naranja cuando no es 0: esta nota conserva la frecuencia del diapasón de referencia, y todas las notas se desplazan para compensar su ajuste fino.

Los botones de la derecha restablecen los valores por defecto del diapasón de referencia y de la transposición, y del temperamento.
El diapasón de referencia y el temperamento también se pueden cambiar con mensajes MIDI RPN (master fine tuning, tuning program select y tuning bank select).


![Preferencias, teclado](images/settings_keyboard.png "Preferencias, teclado")


## Asistente de IA {#doc_ai_assistant}


En la sección :guilabel:`Asistente de IA` se puede permitir que un asistente de IA compatible con el Model Context Protocol (MCP), como Claude, explore, modifique y analice los soundfonts abiertos en Polyphone.
Sus cambios aparecen inmediatamente en el editor y se pueden deshacer como cualquier otro cambio.

Permitir que los asistentes de IA accedan a los soundfonts abiertos
: Inicia el servidor MCP de Polyphone (desactivado por defecto).
  La línea de abajo muestra el estado del servidor y su dirección, por ejemplo «Servidor iniciado, dirección: http://127.0.0.1:8642/mcp».
  El servidor solo acepta conexiones desde este ordenador.

Puerto
: Puerto del servidor, 8642 por defecto.
  Se puede elegir otro puerto si este ya lo usa otro programa.

Comando para añadir Polyphone a Claude Code
: Comando que hay que ejecutar en un terminal para que Claude Code pueda usar Polyphone.
  El botón :guilabel:`Copiar` lo copia al portapapeles.

Funciones disponibles para la IA
: Lista de las funciones que el asistente puede llamar, agrupadas en cuatro categorías: :guilabel:`Exploración`, :guilabel:`Edición`, :guilabel:`Herramientas` y :guilabel:`Análisis del sonido`.
  Sus descripciones son las que lee el asistente, en inglés.

El tutorial «[Editar soundfonts con Claude](tutorials/edit-soundfonts-with-claude.md)» explica cómo conectar Claude a Polyphone y da ejemplos de peticiones.


![Preferencias, asistente de IA](images/settings_ai_assistant.png "Preferencias, asistente de IA")


## Repositorio en línea {#doc_repository}


Aquí se pueden introducir la dirección de correo electrónico y la contraseña de una cuenta para vincular Polyphone con ella; una [cuenta Premium](premium) desbloquea todo el [repositorio en línea](manual/online-repository.md).
Tras una conexión correcta, Polyphone se conecta automáticamente a la cuenta en cada inicio, hasta que se pulsa el botón :guilabel:`Cerrar sesión`.

Aquí también se puede cambiar el directorio que se usa al descargar soundfonts del [repositorio en línea](manual/online-repository.md).


![Preferencias, repositorio](images/settings_repository.png "Preferencias, repositorio")



*[JACK]: JACK Audio Connection Kit
*[ASIO]: Audio Stream Input/Output
*[MIDI]: Musical Instrument Digital Interface