# サウンド設定

サウンド設定は、[オプション] → [サウンド] で行います。サウンドドライバと、FM 音源のエミュレーションのバックエンドを設定します。MIDI 機器の設定は [MIDI 設定](midi.md) を参照してください。

![サウンド設定](../assets/settings/dialog-sound.png)

## サウンドドライバ { #sound-driver }

- サウンドドライバ: 音声の出力方式を選択します

    | 選択肢 | 内容 |
    | --- | --- |
    | なし | 音声を出力しません |
    | DirectX | DirectSound で出力します |
    | WASAPI (初期設定) | WASAPI の共有モードで出力します。開始できない場合は、DirectSound で出力します |

- サウンドバッファ: バッファの長さを指定します (初期設定は 50 ms)。短くすると遅延が減りますが、環境によっては音が途切れる場合があります。実際に使用されるバッファの長さは、右側に `(実バッファ: NN ms)` と表示されます

## サウンドのエミュレーション { #sound-chip-emulation }

MSX-MUSIC、MSX-AUDIO、MoonSound のそれぞれについて、エミュレーションの有効・無効を切り替えます (初期設定はすべて有効)。

## バックエンドの種類 { #backend-types }

MSX-MUSIC と MSX-AUDIO は、エミュレーションの実装 (バックエンド) を選択できます。

| バックエンド | 対象 | 説明 |
|---|---|---|
| Nuked OPLL | MSX-MUSIC | Nuke.YKT 氏による YM2413 の実装 ([Nuked-OPLL](https://github.com/nukeykt/Nuked-OPLL)) |
| emu2413 | MSX-MUSIC | Mitsutaka Okazaki 氏による YM2413 の実装 ([emu2413](https://github.com/digital-sound-antiques/emu2413)) |
| emu8950 | MSX-AUDIO | Mitsutaka Okazaki 氏による Y8950 の実装 ([emu8950](https://github.com/digital-sound-antiques/emu8950)) |
| openMSX | MSX-AUDIO | openMSX の MSX-AUDIO 実装を取り込んだもの |
| original blueMSX | MSX-MUSIC、MSX-AUDIO | オリジナル blueMSX の実装 |

## MSX-MUSIC バックエンド { #msx-music-backend }

MSX-MUSIC (YM2413) のエミュレーションに使用するバックエンドを設定します。

- emu2413、Nuked OPLL、original blueMSX: 使用するバックエンドをオンにします。複数をオンにできます (初期設定はすべてオン)
- 出音バックエンド: 実際に音を出すバックエンドを、オンにしたバックエンドの中から選択します (初期設定は [emu2413])
- アナログフィルタ: 実機のアナログ出力段の音質を再現するフィルタを選択します。出音バックエンドが [original blueMSX] の場合は使用されません

    | 選択肢 | 内容 |
    | --- | --- |
    | オフ (初期設定) | フィルタを使用しません |
    | ブライト (LPF 12 kHz) | 12 kHz より高い音を弱めます。高音がほぼそのまま残ります |
    | クリア (LPF 8 kHz) | 8 kHz より高い音を弱めます |
    | 標準 (LPF 5 kHz) | 5 kHz より高い音を弱めます |
    | ソフト (LPF 3.5 kHz) | 3.5 kHz より高い音を弱めます |
    | メロウ (LPF 2.3 kHz) | 2.3 kHz より高い音を弱めます。最も柔らかい音になります |
    | カスタム | [LPF カットオフ] で指定した周波数より高い音を弱めます |

    [オフ] 以外では、20 Hz 以下の低い音を除くフィルタも使用します
- LPF カットオフ: アナログフィルタに [カスタム] を選択した場合の、ローパスフィルタのカットオフ周波数を調整します。スライダーを動かすと、アナログフィルタは [カスタム] になります

## MSX-AUDIO バックエンド { #msx-audio-backend }

MSX-AUDIO (Y8950) のエミュレーションに使用するバックエンドを設定します。

- emu8950、openMSX、original blueMSX: 使用するバックエンドをオンにします。複数をオンにできます (初期設定はすべてオン)
- 出音バックエンド: 実際に音を出すバックエンドを、オンにしたバックエンドの中から選択します (初期設定は [emu8950])

## バックエンドの聴き比べ { #comparing-backends }

複数のバックエンドを有効にしておくと、実行中に出音バックエンドを切り替えて聴き比べることができます。切り替えは、このダイアログのほか、[詳細ミキサー](../features/mixer.md#detailed-mixer) のボタンや、ショートカットの [MSX-MUSIC 出音バックエンドの切替] / [MSX-AUDIO 出音バックエンドの切替] でも行えます (初期設定ではショートカットは割り当てられていません)。

聴き比べをしない場合は、出音バックエンド以外を無効にすると CPU の負荷を減らせます。

音量の調整は [ミキサー](../features/mixer.md#mixer) と [詳細ミキサー](../features/mixer.md#detailed-mixer) を参照してください。
