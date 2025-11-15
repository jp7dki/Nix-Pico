# ニキシー管点灯用マイコンボード Nix-Pico

## これはなに
ニキシー管時計を点灯するためのマイコンボードです。基板サイズはRaspberry Pi Picoと同じです。
RP2040、ニキシー管用高圧電源、アノード駆動回路、カソード駆動回路を搭載しており、4桁までニキシー管を点灯制御することが可能です。

プリバイアス回路も搭載しており、消灯するカソードの電圧は約80Vに設定されます。

![NixPico_Pins](Documentation/Picture/NixPico_Pins.png)

## 主な仕様
| | |
|----|----|
|搭載マイコン|RP2040|
|ROM|16Mbit Flash|
|クロック|12MHz(MEMS発振器搭載)|
|入力電圧範囲|3.0V〜6.0V|
|高圧電源電圧|170V(固定)|
|高圧電源電流|最大5mA|
|GPIO数|最大13|
|駆動ニキシー管数|最大4(ダイナミック点灯)|
|外形|51mm x 21mm|

## ブロック図

![BlockDiagram](Documentation/Picture/BlockDiagram.jpg)

## 回路図

[Schematic](Schematic/Nix-pico.pdf)

## How to use
基本的にはRaspberry Pi Picoにニキシー管駆動回路を追加したものとなっています。
開発環境の構築方法や書き込み方法はRaspberry Pi Picoと同じものを使用することができます。
デバッグ用のコネクタも搭載しており、Pico-Debug probeを接続してデバッグが可能です。

### ニキシー管の制御の方法
ニキシー管用の高圧電源をONにした状態でシリアル・パラレル変換IC(HV509)にデータを転送することで任意のニキシー管を点灯することができます。
アノード・カソードともに出力をLにすることで点灯することができます。

シリアル通信のプロトコルの詳細はHV509のデータシートを参照ください。

送信データとアノード・カソードの割り当ては以下のようになっています。

|Pin|割り当て|備考|
|----|-----|----|
|HV_OUT1|K0|Cathode 0, Active L|
|HV_OUT2|K1|Cathode 1, Active L|
|HV_OUT3|K2|Cathode 2, Active L|
|HV_OUT4|K3|Cathode 3, Active L|
|HV_OUT5|K4|Cathode 4, Active L|
|HV_OUT6|K5|Cathode 5, Active L|
|HV_OUT7|K6|Cathode 6, Active L|
|HV_OUT8|K7|Cathode 7, Active L|
|HV_OUT9|K8|Cathode 8, Active L|
|HV_OUT10|K9|Cathode 9, Active L|
|HV_OUT11|KL|Cathode L, Active L|
|HV_OUT12|KR|Cathode R, Active L|
|HV_OUT13|A1|Anode 1, Active L|
|HV_OUT14|A2|Anode 2, Active L|
|HV_OUT15|A3|Anode 3, Active L|
|HV_OUT16|A4|Anode 4, Active L|


### ピン割り当て
RP2040のピン割り当ては以下のようになっています。

|GPIO|Name|Function|Note|
|----|----|----|----|
|GPIO0|N.C.|Non connection| |
|GPIO1|DOUT|Multiplexer Data Out| |
|GPIO2|CLK|Multiplexer Clock| |
|GPIO3|POL_N|Multiplexer Polarity Negative| |
|GPIO4|LE_N|Multiplexer Latch Enable| |
|GPIO5|N.C.|Non connection| |
|GPIO6|N.C.|Non connection| |
|GPIO7|N.C.|Non connection| |
|GPIO8|N.C.|Non connection| |
|GPIO9|N.C.|Non connection| |
|GPIO10|N.C.|Non connection| |
|GPIO11|N.C.|Non connection| |
|GPIO12|N.C.|Non connection| |
|GPIO13|N.C.|Non connection| |
|GPIO14|N.C.|Non connection| |
|GPIO15|N.C.|Non connection| |
|GPIO16|VH_EN|High voltage supply enable| |
|GPIO17|GPIO|GPIO| |
|GPIO18|GPIO|GPIO| |
|GPIO19|GPIO|GPIO| |
|GPIO20|GPIO|GPIO| |
|GPIO21|GPIO|GPIO| |
|GPIO22|GPIO|GPIO| |
|GPIO23|GPIO|GPIO| |
|GPIO24|GPIO|GPIO| |
|GPIO25|GPIO|GPIO| |
|GPIO26|GPIO|GPIO| |
|GPIO27|GPIO|GPIO| |
|GPIO28|GPIO|GPIO| |
|GPIO29|GPIO|GPIO| |

### サンプルプログラム
RP2040のPIOおよびDMAを使用することで半自動でニキシー管4桁のダイナミック点灯を行う例を示します。

[PIOとDMAを使用したダイナミック点灯のサンプル](/src/sample_countup/)