Polyphoneでは、[ホーム画面](manual/index.md#doc_left)の :guilabel:`ディレクトリを開く` ボタンをクリックしてディレクトリを開けます。すると、SoundFontエクスプローラーが新しいタブで開き、そのディレクトリ内のファイルを表示して（サブディレクトリはスキャンされません）、各SoundFontの内容をプレビューします。


![SoundFontエクスプローラー](images/soundfont_explorer.png "SoundFontエクスプローラー")


## SoundFontのプレビュー {#doc_preview}


画面左側にあるメインリストにはファイルの一覧が表示され、Polyphoneはそれらを次のように区別します。

* すばやくスキャンできる対応ファイル（たとえば[.sf2](manual/annexes/the-different-soundfont-formats.md#doc_sf2)、[.sf3](manual/annexes/the-different-soundfont-formats.md#doc_sf3)、[.sfz](manual/annexes/the-different-soundfont-formats.md#doc_sfz)、[.dls](manual/annexes/the-different-soundfont-formats.md#doc_dls)形式）は、内容の詳細とともに表示されます。
* すばやくスキャンできない対応ファイル（特に[.sfArk](manual/annexes/the-different-soundfont-formats.md#doc_sfark)形式）は、基本的な情報だけが表示されます。
* 対応していないファイルはグレー表示になり、開くことはできません。

スキャン可能なファイルをクリックすると、画面右側のリストに、そのファイルに含まれるサンプル、インストゥルメント、プリセットが表示されます。これらのリストの各項目には、SoundFontの作り込みの度合いや、制作にかけられた手間を判断するのに役立つ情報も含まれています。

### ファイル単位の詳細

* 各ファイルのサイズと最終更新日が表示されます。
* スキャン可能なSoundFontについては、次の情報が加わります。
  * サンプル、インストゥルメント、プリセットの数
  * 最初のいくつかのプリセットの名前

これらの詳細は、見出しの下に列として揃えて表示されます。テキストフィールドの右にある ![表示](images/toolbar_display.png "表示"){.inline} ボタンをクリックするとメニューが開き、表示する列（名前以外はすべて非表示にできます）と、:guilabel:`プリセットの概要`（2行目に表示される最初のいくつかのプリセットの名前）を表示するかどうかを選べます。概要を表示しない場合、各ファイルは表のように1行に収まります。

### 各サンプルの情報

* 種類（モノラル / ステレオ）
* 全体の長さ
* ループの長さ（ループがある場合）
* サンプルレート

### 各インストゥルメントまたはプリセットの情報

* ディビジョン、パラメーター、ジェネレーターの総数
* 異なるキー範囲の数
* 異なるベロシティ範囲の数

これらの情報は各要素の名前の下に表示されます。:guilabel:`表示` メニューの :guilabel:`サンプルの詳細`、:guilabel:`インストゥルメントの詳細`、:guilabel:`プリセットの詳細` オプションで、リストごとに非表示にできます。その場合、各要素は1行に収まります。


## 並べ替えと検索の機能 {#doc_filter}


上部にはテキストフィールドがあります（ショートカット :kbd:`Ctrl`+:kbd:`F` でここにフォーカスが移ります）。入力すると、エクスプローラーは次の条件の少なくとも1つに一致するファイルだけを表示します。

* ファイル名に検索テキストが含まれている
* サンプル、インストゥルメント、プリセットのいずれかの名前に検索テキストが含まれている

サンプル、インストゥルメント、プリセットのリストも絞り込まれ、一致する要素が強調表示されます。

列の見出しをクリックすると、名前、サイズ、日付、またはサンプル、インストゥルメント、プリセットの数でファイルが並べ替えられ、もう一度クリックすると順序が逆になります。最初のクリックでは、名前はAからZの順に、その他の列は大きい値または新しいファイルから順に並べ替えられます。要素の数で並べ替える場合、内容が不明なファイルは常にリストの最後に置かれます。

表示オプション、並べ替え、および右側のリストの幅と展開・折りたたみの状態は、次回も保持されます。


## ファイル操作 {#doc_file_operations}


メインリストでファイルをクリックすると、ファイル名の前に2つのクリック可能なアイコンが表示されます。

* 鉛筆アイコン：ファイル名を変更します（:kbd:`F2` でも実行できます）。
* ゴミ箱アイコン：確認の後、ファイルをごみ箱に移動します（:kbd:`Del` でも実行できます）。

これらの操作を使うと、手元のSoundFontコレクションをすばやく管理・整理できます。


## 要素を演奏する {#doc_play}


![表示](images/toolbar_display.png "表示"){.inline} ボタンの右にある ![MIDI](images/toolbar_midi.png "MIDI"){.inline} ボタンで[MIDIプレーヤー](manual/soundfont-editor/toolbar.md#doc_midi_player)の表示 / 非表示を、その隣の ![piano](images/toolbar_piano.png "piano"){.inline} ボタンで[仮想キーボード](manual/soundfont-editor/toolbar.md#doc_keyboard)の表示 / 非表示を、さらに ![レコーダー](images/toolbar_recorder.png "レコーダー"){.inline} ボタンで[レコーダー](manual/soundfont-editor/toolbar.md#doc_recorder)の表示 / 非表示を、エディターのツールバーのボタンと同じように切り替えられます。

右側のリストで選択したサンプル、インストゥルメント、プリセットは、仮想キーボードで演奏できるほか、仮想キーボードが非表示のときでも外部MIDIキーボードで演奏できます。エディターと同じく、仮想キーボードには要素の音域、またはサンプルのルートキーが表示されます。サンプルは、ループがあればループ再生され、サンプルの[プレーヤー](manual/soundfont-editor/editing-pages/sample-editor.md#doc_player)の :guilabel:`ステレオ` オプションがオンならステレオで再生されます。

仮想キーボードの[表示部](manual/soundfont-editor/toolbar.md#doc_keyboard_element)には、演奏中の要素とそのファイル名が表示されます。その矢印で前または次の要素を、2つのファイルボタンで前または次のファイルを選択できます（:kbd:`PageUp` / :kbd:`PageDown` と :kbd:`Shift`+:kbd:`PageUp` / :kbd:`Shift`+:kbd:`PageDown` でも操作可能）。これにより、仮想キーボードから離れずにディレクトリ内のファイルを順に演奏できます。

ファイルの要素を初めて選択すると、タブを開かずにバックグラウンドでSoundFontが読み込まれます。その後、同じファイルの要素を選択している間はSoundFontが保持され、メインリストで別のファイルを選択すると解放されます。

すでにタブで開いているSoundFontは、保存していない変更も含め、エディター上の状態のまま演奏されます。

:guilabel:`選択` に設定したMIDIプレーヤーのチャンネルは、メインリストで選択したファイルを演奏します。これにより、ディレクトリ内の各SoundFontを開かずに、MIDIファイルをそれぞれのSoundFontで聴くことができます。ファイルは選択の少し後にバックグラウンドで読み込まれ（矢印キーですばやく移動したファイルは読み込まれません）、準備ができ次第演奏されます。[シンセモード](tutorials/use-polyphone-as-a-synthesizer.md)でも同様に動作し、その場合に使えるボタンはMIDIプレーヤーだけです。


## SoundFontを開く {#doc_open_soundfont}


メインリストの項目をダブルクリックすると、ファイルが開きます（Polyphoneが対応している形式に限ります）。最初に表示される場所は、[設定](manual/settings.md#doc_interface)の :guilabel:`起動時の表示` オプションで決まります（初期設定では[一般情報](manual/soundfont-editor/editing-pages/editing-of-the-general-information.md)が表示されます）。

[サンプル](manual/soundfont-editor/editing-pages/sample-editor.md)、[インストゥルメント](manual/soundfont-editor/editing-pages/instrument-editor.md)、[プリセット](manual/soundfont-editor/editing-pages/preset-editor.md)をダブルクリックすると、選択した要素の位置でファイルが開きます。

要素を演奏するため、またはMIDIプレーヤーのためにSoundFontがすでに読み込まれている場合、タブはすぐに開きます（シンセモードではファイルが改めて読み込まれます）。
