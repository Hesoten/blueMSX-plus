# MIDI 設定

MIDI 設定は、[オプション] → [MIDI] で行います。MSX の MIDI インターフェース (MSX-MIDI、Yamaha SFG-01・SFG-05、Philips Music Module など) を、PC の MIDI 機器に接続します。SFG-01・SFG-05 の挿入方法は [音源カートリッジ](../peripherals/sound-cartridges.md) を参照してください。MSX-MIDI は、マシン構成のスロットに組み込んで使用します ([マシン構成編集](../reference/machine-editor.md) を参照)。

![MIDI 設定](../assets/settings/dialog-midi.png)

| 項目 | 内容 |
| --- | --- |
| MIDI イン | MSX の MIDI 入力に接続する PC の MIDI 入力デバイスを選択します |
| MIDI アウト | MSX の MIDI 出力の送り先にする PC の MIDI 出力デバイスを選択します。[MT-32の音色をGM音源に割り当て] をオンにすると、MT-32 用の音色を GM 音源の音色に置き換えて送ります |
| YK-01/YK-10/YK-20 イン | SFG-01・SFG-05 に接続するヤマハの音楽キーボード (YK-01、YK-10、YK-20) の代わりに使う MIDI 入力デバイスと、受け取る MIDI チャンネルを選択します |

いずれも初期設定は [なし] です。デバイスは、エミュレーションを停止しているときだけ選択できます。
