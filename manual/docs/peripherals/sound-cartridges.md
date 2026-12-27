# 音源カートリッジ

音源カートリッジは、MSX 本体の PSG とは別の音源を MSX に追加するカートリッジです。対応するゲームや音楽ソフトウェアは、追加した音源を使って曲や効果音を鳴らします。

音源カートリッジは、[ファイル] → [ROMスロット 1] (または [ROMスロット 2]) → [特殊カートリッジ] → [音源カートリッジ] から挿入します。一部のカートリッジは、`Machines/Shared Roms/` フォルダに置いた ROM のファイルを使用します。対象のカートリッジとファイル名、ファイルがない場合の動作は、[Shared Roms に置くファイル](overview.md#shared-roms) を参照してください。音源ごとの音量は、[ミキサー](../features/mixer.md) で調整できます。

## 各カートリッジの概要 { #cartridge-summary }

| カートリッジ | 内容 |
| --- | --- |
| Joyrex PSG カートリッジ | blueMSX+ では、SN76489 を I/O ポート F0h に接続したカートリッジとしてエミュレートします |
| SCC カートリッジ | コナミが開発した音源 SCC を搭載したカートリッジです。SCC は 5 チャンネルの波形メモリ音源で、32 バイトの波形を繰り返して音を作ります。コナミの一部の MegaROM のゲームが SCC を搭載しています |
| SCC-I カートリッジ | コナミが『スナッチャー』と『SD スナッチャー』に付けて販売したサウンドカートリッジです。SCC の改良版 (SCC+) と RAM を搭載しています。SCC+ では、4 チャンネル目と 5 チャンネル目に別々の波形を設定できます |
| FM-PAC カートリッジ | パナソニックの MSX-MUSIC のカートリッジです。ヤマハの YM2413 (OPLL) と、電池で内容を保持する 8 KB の SRAM を搭載しており、[PAC カートリッジ](overview.md#special-cartridges) と同じようにゲームのデータを保存できます |
| MSX-AUDIO | ヤマハの Y8950 を搭載した音源カートリッジの規格です。Y8950 は FM 音源と ADPCM の音源を持ちます。パナソニック、フィリップス、東芝がカートリッジを発売しました |
| MoonSound | Sunrise が販売した音源カートリッジです。ヤマハの YMF278B (OPL4)、波形 ROM (YRW-801)、サンプル RAM を搭載しています |
| Yamaha SFG-01・SFG-05 | ヤマハが自社の MSX (CX シリーズ) 用に開発した FM 音源ユニットです。FM 音源 (SFG-01 は YM2151 (OPM)、SFG-05 は YM2164 (OPP)) と MIDI のインターフェース (YM2148) を搭載し、専用の音楽キーボードを接続できます。SFG-05 の ROM は、MIDI の入力にも対応しています。初期の SFG-05 には YM2151 を搭載したものもありますが、blueMSX+ の SFG-05 は YM2164 です |
| Makoto | ヤマハの YM2608 (OPNA) を搭載した音源カートリッジです |
| Y8960 カートリッジ | [Y8960](../features/y8960.md) を参照してください |

参考リンク:

- [Konami SCC (MSX Wiki)](https://www.msx.org/wiki/Konami_SCC)
- [Konami Sound Cartridge (MSX Wiki)](https://www.msx.org/wiki/Konami_Sound_Cartridge)
- [FM-PAC (MSX Wiki)](https://www.msx.org/wiki/FM-PAC)
- [MSX-MUSIC (MSX Wiki)](https://www.msx.org/wiki/MSX-MUSIC)
- [MSX-AUDIO (MSX Wiki)](https://www.msx.org/wiki/MSX-AUDIO)
- [MoonSound (MSX Wiki)](https://www.msx.org/wiki/MoonSound)
- [Yamaha SFG-01 (MSX Wiki)](https://www.msx.org/wiki/Yamaha_SFG-01)
- [Yamaha SFG-05 (MSX Wiki)](https://www.msx.org/wiki/Yamaha_SFG-05)
- [MSX OPNA YM2608 Cartridge (Makoto compatible) (Tindie)](https://www.tindie.com/products/denjhang/msx-opna-ym2608-cartridge-makoto-compatible/)
