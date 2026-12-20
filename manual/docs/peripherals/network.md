# ネットワーク

blueMSX+ では、MSX をネットワークにつなぐ方法が 2 つあります。SM-X WiFi のカートリッジを使う方法と、ObsoNET のカートリッジを使う方法です。どちらも、MSX のプログラムが PC のネットワークを通して、インターネットや LAN 上の機器と通信できます。

## 接続方法の比較 { #comparison }

| | SM-X WiFi | ObsoNET |
| --- | --- | --- |
| 元の機器 | SM-X (FPGA で MSX の機能を実現した機種) が搭載する Wi-Fi 用の ESP (ESP8266 または ESP32) です | Daniel Berdugo 氏がハードウェアを、Nestor Soriano 氏が BIOS を開発したイーサネットのカートリッジです。Realtek の RTL8019AS を使用しています |
| MSX のプログラムが使うもの | TCP-IP UNAPI です。ducasp 氏の BIOS (`ESPUNAPI_IO.rom`) が、MSX の起動時に組み込みます | ObsoNET の BIOS です。TCP/IP の処理は、MSX 側の TCP/IP ソフトウェア (InterNestor Lite など) が行います |
| PC 側の準備 | 必要ありません | パケットキャプチャドライバのインストールと、使用するネットワークアダプターの選択が必要です |
| 通信の方法 | blueMSX+ が PC の通信機能で接続を開きます。MSX は自分の IP アドレスとして、PC の LAN 側のアドレスを受け取ります | MSX が送受信するイーサネットのフレームを、選択したアダプターでそのまま送受信します |
| 主な用途 | TCP-IP UNAPI に対応したプログラム (HGET など) を使う場合 | ObsoNET 用のソフトウェアや、MSX 側の TCP/IP ソフトウェアを使う場合 |

## SM-X WiFi { #sm-x-wifi }

使用する手順は次のとおりです。

1. ducasp 氏の MSX-Development リポジトリの [UNAPI_BIOS_CUSTOM_ESP_V2 フォルダ](https://github.com/ducasp/MSX-Development/tree/master/UNAPI_BIOS_CUSTOM_ESP_V2) から `ESPUNAPI_IO.rom` をダウンロードし、`Machines/Shared Roms/` フォルダに置きます ([Shared Roms に置くファイル](overview.md#shared-roms) を参照)
2. [ファイル] → [ROMスロット 1] (または [ROMスロット 2]) → [特殊カートリッジ] → [SM-X WiFi] を選択します

SM-X WiFi は 1 本だけ挿入できます。

### 他の機器からの接続 { #connections-from-other-devices }

初期設定では、MSX のプログラムが待ち受ける接続 (パッシブ TCP) に接続できるのは、blueMSX+ を実行している PC から 127.0.0.1 宛てに接続する場合だけです。PC の LAN 側のアドレス宛ての接続は拒否されます (たとえば、MSX の FTP クライアントがアクティブモードを使うと、PC 上の FTP サーバーはデータ用の接続を開けません)。UDP のデータは、その PC、MSX が送信した相手、MSX がブロードキャストを送ったサブネットからだけ受け取ります。

これ以外の接続を受け付けるには、[オプション] → [イーサネット インターフェース] → [他の機器からの接続を受け付ける] にチェックを付けます (初期設定はオフです)。変更は、その後に MSX のプログラムが待ち受けを始めた接続から反映されます。この設定は ObsoNET には関係しません。

チェックを付けて MSX のプログラムが接続を待ち受けると、Windows のファイアウォールの確認画面が表示されることがあります。ほかの機器から接続するには、blueMSX+ の通信を許可します。許可は実行ファイルの場所ごとに記録されるため、blueMSX+ のフォルダを移動すると、確認画面がもう一度表示されることがあります。

### TLS { #tls }

MSX のプログラムは、MSX から接続する場合に TLS 1.2 を使用できます (HGET で `https://` の URL を開く場合など)。プログラムが求めた場合は、サーバー証明書を Windows の証明書ストアで検証します。次のサーバーには接続できません。

- TLS 1.3 だけを使うサーバーや、古い暗号方式 (3DES、RC4 など) だけを使うサーバー
- Windows がまだ入手していないルート証明書が必要なサーバー (証明書を検証する場合)
- 接続先のホスト名を必要とするサーバーに、HGET の `/u` オプション (証明書を検証しない) で接続する場合。このとき HGET はホスト名を送りません

MSX のプログラムが TLS で接続を待ち受けることはできません。

### 巻き戻し・最高速度・スナップショット { #rewind-maximum-speed-and-snapshots }

ネットワークで通信している間と通信した直後は、巻き戻し再生とフレームを戻す操作を使用できず、「ネットワークで通信している間、または通信した直後は巻き戻し再生を使えません。」と表示されます。通信が終わると再び使用できますが、通信する前の時点には戻れません。

最高速度で実行していても、MSX のプログラムがネットワークのデータや接続を待っている間は通常の速度で動作します。MSX のプログラムは待ち時間をエミュレーションの時間で数えるため、最高速度のままでは相手の応答が届く前に時間切れになることがあるためです。

AI エージェントが [MCP サーバー](../features/mcp-server.md) を通して使うスナップショット (マシンの状態の保存と復元) は、MSX のプログラムが接続を開いている間と、ホスト名の解決中は使用できません。

参考リンク:

- [UNAPI_BIOS_CUSTOM_ESP_V2 (ducasp 氏)](https://github.com/ducasp/MSX-Development/tree/master/UNAPI_BIOS_CUSTOM_ESP_V2)
- [OCM-PLD (gnogni 氏)](https://github.com/gnogni/ocm-pld-dev)

## ObsoNET { #ethernet }

使用する手順は次のとおりです。

1. PC にパケットキャプチャドライバ ([Npcap](https://npcap.com/) や、開発が終了した [WinPcap](https://www.winpcap.org/) など) をインストールし、blueMSX+ を起動し直します。Npcap の場合は、`PACKET.DLL` が Windows のシステムフォルダに入るように、インストール時に「Install Npcap in WinPcap API-compatible Mode」にチェックを付けます。blueMSX+ は起動時に `PACKET.DLL` を読み込み、使用できるアダプターを調べます。読み込めない場合は、次の手順のアダプターに [なし] だけが表示され、ObsoNET はネットワークに接続されません
2. エミュレーションを停止した状態で、[オプション] → [イーサネット インターフェース] から使用するアダプターを選択します。アダプターは MAC アドレスと IP アドレスで表示されます
3. ObsoNET の ROM イメージを、挿入ダイアログの [ROM タイプ] 欄で [Obsonet] を選択して ROM カートリッジとして挿入し、エミュレーションを開始します

ObsoNET でネットワークにデータを送信した直後は、巻き戻し再生とフレームを戻す操作を使用できません ([巻き戻しを使用できない場合](../features/rewind.md#when-not-available) を参照)。

参考リンク:

- [ObsoNET (Daniel Berdugo 氏のブログ)](https://obsonet.blogspot.com)
