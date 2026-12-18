# SD カード・USB メディアの準備

[MegaFlashROM SCC+ SD](mfrsd.md) の SD カードと [Rookie Drive NX](rookie-drive.md) の USB ドライブは、MSX からは Nextor のドライブとして使用します。[新規ディスクイメージを挿入] で作成した空のイメージにはパーティションがないため、Nextor の FDISK でパーティションを作成してから使用します。パーティションのあるイメージと、[ディレクトリ挿入] で挿入したディレクトリは、そのまま使用できます。

FDISK は MSX-BASIC から `CALL FDISK` で起動するため、MSX-BASIC を内蔵した実機の BIOS のマシン構成が必要です (C-BIOS のマシン構成では使用できません。[C-BIOS について](../getting-started/cbios.md#c-bios-limitations) を参照)。FDISK は、作成したパーティションを FAT16 でフォーマットします。FORMAT コマンドでフォーマットする必要はありません。

## MSX-BASIC に移る { #going-to-msx-basic }

MegaFlashROM SCC+ SD では、`mfrsd.rom` から読み込んだ初期状態のフラッシュメモリで起動すると、カートリッジ内蔵の ROM ディスクから MSX-DOS が起動し、ファイル管理ソフトウェアの MM が表示されます。`Q` を押して MM を終了し、MSX-DOS のプロンプト「A:\\>」で `BASIC` と入力して `Enter` を押します。

Rookie Drive NX に空のイメージを挿入して起動すると、「fail on set filename Root」と表示されて止まります。`Enter` を押すと起動を続け、MSX-BASIC が表示されます。パーティションを作成した後は、ここで止まりません。

<span class="bmx-pair">
<span class="bmx-pair__item">![MegaFlashROM SCC+ SD で起動したときの MM の画面](../assets/peripherals/mfrsd-boot-mm.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
<span class="bmx-pair__item">![Rookie Drive NX に空のイメージを挿入して起動した画面](../assets/peripherals/rookie-boot-blank.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
</span>

## パーティションを作成する { #creating-a-partition }

MSX-BASIC から、次の手順でパーティションを作成します。

1. `CALL FDISK` と入力して `Enter` を押します。「Select the device driver」の画面で `1` を押して、カートリッジのドライバを選択します。MegaFlashROM SCC+ SD では「MegaFlashROM SCC+ SD」、Rookie Drive NX では「Rookie drive NX」です

    <span class="bmx-pair">
    <span class="bmx-pair__item">![FDISK のドライバの選択画面 (MegaFlashROM SCC+ SD)](../assets/peripherals/mfrsd-fdisk-driver.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
    <span class="bmx-pair__item">![FDISK のドライバの選択画面 (Rookie Drive NX)](../assets/peripherals/rookie-fdisk-driver.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
    </span>

2. 「Select the device」の画面で `2` を押します。MegaFlashROM SCC+ SD では SD カードの「enMSX」、Rookie Drive NX では USB ドライブの「USB Flash Di ...」です。`1` はカートリッジ内蔵の ROM ディスクです

    <span class="bmx-pair">
    <span class="bmx-pair__item">![FDISK のデバイスの選択画面 (MegaFlashROM SCC+ SD)](../assets/peripherals/mfrsd-fdisk-device.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
    <span class="bmx-pair__item">![FDISK のデバイスの選択画面 (Rookie Drive NX)](../assets/peripherals/rookie-fdisk-device.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
    </span>

3. 「Select the logical unit」の画面で `1` を押します
4. 「(No partitions found or defined)」と表示されたら、`A` を押します (「A. Add one 256M partition」。容量はイメージの大きさによって変わります)

    <span class="bmx-pair">
    <span class="bmx-pair__item">![FDISK のパーティションの画面 (MegaFlashROM SCC+ SD)](../assets/peripherals/mfrsd-fdisk-partition.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
    <span class="bmx-pair__item">![FDISK のパーティションの画面 (Rookie Drive NX)](../assets/peripherals/rookie-fdisk-partition.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
    </span>

5. `W` を押し、「Are you sure? (y/n)」で `Y` を押します
6. 「Done!」と表示されたら任意のキーを押し、`Esc` を 4 回押して MSX-BASIC に戻ります
7. [ハードリセット] (`F12`) でマシンをリセットします

リセット後、SD カードまたは USB ドライブはドライブ B: になります (ドライブ A: は ROM ディスクです)。MegaFlashROM SCC+ SD では [ROM ディスクを削除する](mfrsd.md#deleting-the-rom-disk) と、Rookie Drive NX では [`FIRST.USB` を作成する](rookie-drive.md#rom-disk) と、ドライブ A: になります。

パーティションを作成し直す場合は、手順 4 で `D` を押し、「Discard all existing partitions? (y/n)」で `Y` を押してから `A` を押します。SD カードまたは USB ドライブの内容はすべて消去されます。
