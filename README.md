# ニキシー管点灯用マイコンボード Nix-Pico

## これはなに
ニキシー管時計を点灯するためのマイコンボードです。基板サイズはRaspberry Pi Picoと同じです。
RP2040、ニキシー管用高圧電源、アノード駆動回路、カソード駆動回路を搭載しており、4桁までニキシー管を点灯制御することが可能です。

プリバイアス回路も搭載しており、消灯するカソードの電圧は約70Vに設定されます。

This is the micro controller board to drive Nixie-Tube.
The PCB size is same as Raspberry Pi Pico.
This board has RP2040, High-Voltage power supply for Nixie-Tube, anode drivers and cathode drivers. Nix-Pico can drive and control up to 4 Nixie-Tubes.

## How to use

### ニキシー管の制御の方法
ニキシー管用の高圧電源をONにした状態でシリアル・パラレル変換IC(HV509)にデータを転送することで任意のニキシー管を点灯することができます。
アノード・カソードともに出力をLにすることで点灯することができます。

### ピン割り当て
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
