[ツリー](manual/soundfont-editor/tree.md)で見出し :guilabel:`一般` を選択すると、一般情報の編集ページが表示されます。
このページは次の3種類の要素で構成されています。

* [編集可能なフィールド](#doc_edit)
* 編集できない[一般情報](#doc_info)
* SoundFontに関する[統計](#doc_stats)

[ツールバー](manual/soundfont-editor/toolbar.md#doc_view)の :guilabel:`デフォルトモジュレーター` ボタンでSoundFontの[デフォルトモジュレーター](#doc_default_mod)が表示され、:guilabel:`一般` ボタンでこのページに戻ります。


![一般情報ページ](images/edit_general.png "一般情報ページ")


## 編集可能なフィールド {#doc_edit}


一般情報の編集ページでは、次の属性を変更するためのフィールドがあります。

タイトル
: SoundFontの内部名です。ファイル名と一致している必要はありません。

作成者
: SoundFontの作成者の名前です。

日付
: ファイルの作成日です（カレンダーから選択でき、その :guilabel:`今日` ボタンで今日の日付を設定できます）。

製品
: SoundFontの対象となる製品です。

著作権
: ファイルが著作権の対象となる場合に記入する表示です。

コメント
: 上記のどの項目にも当てはまらない情報です（テキストには任意のUTF-8文字を使用できます）。

形式
: SoundFontを保存する形式です。:guilabel:`標準 (.sf2)` は、すべてのプレーヤーで読み込めます。
  :guilabel:`圧縮 (.sf3)` は[sf3形式](manual/annexes/the-different-soundfont-formats.md#doc_sf3)で、読み込めるのは一部のプレーヤーだけです。サンプルを1つずつ圧縮できるため、ファイルがはるかに小さくなります。この場合、[サンプルエディター](manual/soundfont-editor/editing-pages/sample-editor.md)に圧縮ボタンが表示されます。
  保存時には、必要に応じてPolyphoneがファイルの拡張子を .sf2 / .sf3 に変更します。

解像度
: サンプルを16ビットと24ビットのどちらの解像度で保存するかを示します（圧縮形式では常に16ビットです）。
  一部のシンセサイザーは24ビットのサンプルに対応していない場合がありますのでご注意ください。


## 一般情報 {#doc_info}


一般情報の編集ページでは、次の編集できない情報が表示されます。

SoundFont形式
: ファイルが使用している[sf2形式](manual/annexes/the-different-soundfont-formats.md#doc_sf2)のバージョンです。

ROM名とバージョン
: サンプルROMを使用している場合、その名前とバージョンです。

サウンドエンジン
: サウンドエンジンの名前です。

編集ソフトウェア
: SoundFontの作成に使われた編集ソフトウェアです。

これらの情報は、作成者と日付が表示されている行の末尾にある情報アイコンにマウスを重ねると、ツールチップとして表示されます。

ファイル名とサイズ
: ファイルのパスと名前、ディスク上のサイズが、ウィンドウの下部に表示されます（サイズは最後に保存した時点のファイルのサイズです）。


## 統計 {#doc_stats}


次の項目が集計されます。

* [サンプル](manual/soundfont-editor/editing-pages/sample-editor.md)の数、未使用のサンプルの数、重複したサンプルの数、形式が :guilabel:`圧縮 (.sf3)` の場合は圧縮済みサンプルの数
* [インストゥルメント](manual/soundfont-editor/editing-pages/instrument-editor.md)の数と未使用のインストゥルメントの数
* [プリセット](manual/soundfont-editor/editing-pages/preset-editor.md)の数
* インストゥルメントで編集されたパラメーターとモジュレーターの数
* プリセットで編集されたパラメーターとモジュレーターの数

サンプル、インストゥルメント、プリセットの横にある :guilabel:`詳細` ボタンを押すと、対応する[構成サマリー](manual/soundfont-editor/configuration-summaries.md)が表示されます。

未使用のサンプルとインストゥルメントは、「[未使用要素を削除](manual/soundfont-editor/tools/global-tools.md#doc_unused)」ツールで簡単に削除できます。
重複したサンプルは、「[重複をクリーンアップ](manual/soundfont-editor/tools/global-tools.md#doc_duplicates)」ツールで削除できます。

**注意：**sf2形式では、インストゥルメントのパラメーターとモジュレーターはそれぞれ65535個まで、プリセットについても同じ数までに制限されています。
これを超えると、数の横に警告アイコンが表示されます。超過分は[xdta拡張](manual/annexes/the-different-soundfont-formats.md#doc_xdta)を使って保存されますが、すべてのソフトウェアが対応しているとは限りません。



## デフォルトモジュレーター {#doc_default_mod}


デフォルトモジュレーターは、SoundFontのすべてのインストゥルメントに、インストゥルメントの[モジュレーター](manual/soundfont-editor/editing-pages/instrument-editor.md#doc_modulator)より先に適用されます。ソース、出力先、変換が同じインストゥルメントのモジュレーターは、デフォルトモジュレーターを置き換えます（表示 :guilabel:`デフォルトモジュレーターを上書き`）。

独自のリストがない場合、SoundFontはSoundFont形式のデフォルトモジュレーターを使用し、それらは編集できない状態で表示されます：ベロシティからアッテネーションとフィルターカットオフへ、チャンネルプレッシャーとモジュレーションホイールからビブラートへ、ボリューム、パン、エクスプレッション、リバーブ、コーラス、ピッチホイール。
ベロシティからフィルターカットオフへのモジュレーターは[サウンド設定](manual/settings.md#doc_sound)によって決まります。

:guilabel:`カスタマイズ` ボタンを押すと、SoundFontに独自のリストが作られます。リストはこれらのモジュレーターから始まり、インストゥルメントのモジュレーターと同じように編集できます（追加、削除、コピー、貼り付け、変更）。
このリストはSoundFont形式のデフォルトモジュレーターを置き換えます：リストから削除したモジュレーターはどのインストゥルメントにも適用されなくなり、追加したモジュレーターはすべてのインストゥルメントに適用されます。
:guilabel:`SoundFontのデフォルトに戻す` ボタンはリストを削除し、形式のデフォルトモジュレーターに戻します。

2つのボタンで、音を変えずにインストゥルメントとデフォルトモジュレーターの間でモジュレーターを移動できます。

* :guilabel:`カスタマイズ` の隣の :guilabel:`インストゥルメントからまとめる`：すべてのインストゥルメントのグローバルディビジョンで同じ値を持つモジュレーターがSoundFontのデフォルトモジュレーターになり、インストゥルメントから削除されます（量が0のモジュレーターはデフォルトモジュレーターを削除します）。
* :guilabel:`SoundFontのデフォルトに戻す` の隣の :guilabel:`インストゥルメントへ移動`：SoundFontのデフォルトモジュレーターがすべてのインストゥルメントのグローバルディビジョンに移動され、SoundFont形式のデフォルトモジュレーターが再び適用されます。これにより、DMODチャンクを読み込まないシンセサイザーでも同じ音で再生されます。

リストはsf2およびsf3ファイルのDMODチャンクに保存されます。これは[形式の拡張](manual/annexes/the-different-soundfont-formats.md#doc_sf2)で、FluidSynth 2.5以降、SpessaSynth、Polyphone 2.7以降（[プラグイン](manual/plugin.md)を含む）が読み込みます。
その他のシンセサイザーはこれを無視し、SoundFont形式のデフォルトモジュレーターを適用します。

デフォルトモジュレーターが異なる別のSoundFontにインストゥルメントをコピーすると、同じ音になるようにインストゥルメントにグローバルモジュレーターが追加されます。
[DLSエクスポート](manual/annexes/the-different-soundfont-formats.md#doc_dls)はSoundFontのデフォルトモジュレーターを変換します。sfzエクスポートでは、ベロシティが音量とフィルターカットオフに与える効果のみが保持されます。