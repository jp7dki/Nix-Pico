//-------------------------------------------------
// Nix-Pico sample          by:_7dki
//-------------------------------------------------
// Nix-Picoサンプルプログラム
// PIO・DMAにより半自動でダイナミック点灯を行う
// 4桁の数値のカウントアップを行う
//-------------------------------------------------
#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/timer.h"

#include "data_shift.pio.h" // PIO program

//---- Pin definition ----------------------------
#define PIN_VH_EN 16
#define PIN_DOUT 1
#define PIN_CLK 2
#define PIN_POL_N 3
#define PIN_LE_N 4

//---- Constants definition ----------------------
#define TIMER_INTERVAL_MS 100
#define DISPLAY_BUF_SIZE 8
#define DISPLAY_DELAY_US 3000 // 3ms
// PIOの1サイクルが2usと仮定 (Assuming 1 PIO cycle = 2us)
#define PIO_DELAY_UNITS (DISPLAY_DELAY_US / 2) // 1500

//---- Function prototype ----------------------------
bool periodic_timer_callback(repeating_timer_t *rt);
void dma_handler(void);

//---- Display data structure definition ----
// 32bit data format:
// buffer[31:16] : delay time data (unit: 2us)
//       [15:0]  : display data (cathode + anode)
//       [15:4]  : Cathode data (active low)
//       [3:0]   : Anode data (active low)
//
typedef struct {
    uint16_t display_data; // Anode + Cathode
    uint16_t delay_time;   // delay time = delay_time * 2us
} display_frame_t;

typedef union {
    display_frame_t frame;
    uint32_t u32;
} display_word_t;

//---- Global variable -------------------------------
static volatile uint16_t counter = 0;
static PIO pio = pio0;
static uint sm = 0;
static int dma_chan;

// DMAが読み込むバッファ (Buffer for DMA to read)
static volatile display_word_t dma_buffer[DISPLAY_BUF_SIZE];
// アプリケーションが書き込むバッファ (Buffer for application to write)
static volatile display_word_t display_buffer[DISPLAY_BUF_SIZE];
// ダブルバッファの更新フラグ (Update flag for double buffering)
static volatile bool display_update_flag = false;

// 数字0-9に対応するカソードデータ (Cathode data map for digits 0-9)
// (データは後で反転される: ~data)
const uint16_t CATHODE_MAP[12] = {
    0x8000, // 0
    0x4000, // 1
    0x2000, // 2
    0x1000, // 3
    0x0800, // 4
    0x0400, // 5
    0x0200, // 6
    0x0100, // 7
    0x0080, // 8
    0x0040, // 9
    0x0020, // L
    0x0010  // R
};

// 桁（アノード）データ (Anode data for digit position)
const uint16_t ANODE_MAP[4] = {
    0x0001, // Digit 1 (ones place)
    0x0002, // Digit 2 (tens place)
    0x0004, // Digit 3 (hundreds place)
    0x0008  // Digit 4 (thousands place)
};

//---------------------------------------------------------
//- main function
//---------------------------------------------------------
int main() {

    stdio_init_all();

    //---- GPIO initialization ------
    gpio_init(PIN_VH_EN);
    gpio_set_function(PIN_VH_EN, GPIO_FUNC_SIO);
    gpio_set_dir(PIN_VH_EN, GPIO_OUT);
    gpio_put(PIN_VH_EN, 1); // High voltage source enable

    gpio_init(PIN_POL_N);
    gpio_set_function(PIN_POL_N, GPIO_FUNC_PIO0);

    gpio_init(PIN_DOUT);
    gpio_set_function(PIN_DOUT, GPIO_FUNC_PIO0);

    gpio_init(PIN_CLK);
    gpio_set_function(PIN_CLK, GPIO_FUNC_PIO0);

    gpio_init(PIN_LE_N);
    gpio_set_function(PIN_LE_N, GPIO_FUNC_PIO0);

    //---- Buffer initialization ----
    // "0000"でバッファを初期化 (Initialize buffers to display "0000")
    for (int i = 0; i < 4; i++) {
        // Keta i+1 (Digit i+1)
        uint16_t data = (CATHODE_MAP[0] | ANODE_MAP[i]); // Show '0' on digit 'i'

        // Set data frame (Active Low)
        display_buffer[i * 2].frame.display_data = ~data;
        display_buffer[i * 2].frame.delay_time = PIO_DELAY_UNITS;

        // Set blanking frame
        display_buffer[i * 2 + 1].frame.display_data = 0xFFFF; // All off (Active Low)
        display_buffer[i * 2 + 1].frame.delay_time = 0;        // Minimal delay

        // Copy to DMA buffer for initial start
        dma_buffer[i * 2].u32 = display_buffer[i * 2].u32;
        dma_buffer[i * 2 + 1].u32 = display_buffer[i * 2 + 1].u32;
    }

    //---- PIO initialization --------
    uint offset = pio_add_program(pio, &send_shift_program);
    send_shift_program_init(pio, sm, offset, PIN_DOUT, PIN_CLK);
    pio_sm_set_enabled(pio, sm, true);

    //---- DMA initialization --------
    dma_chan = dma_claim_unused_channel(true);
    dma_channel_config config = dma_channel_get_default_config(dma_chan);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_32);
    channel_config_set_read_increment(&config, true);
    channel_config_set_write_increment(&config, false);
    channel_config_set_dreq(&config, pio_get_dreq(pio, sm, true));
    channel_config_set_ring(&config, true, 5); // 2^5 = 32 bytes = 8 entries * 4 bytes/entry

    // DMA channel settings
    dma_channel_configure(
        dma_chan,             // channel
        &config,              // settings
        &pio->txf[sm],        // destination address
        (void *)dma_buffer,   // source address
        DISPLAY_BUF_SIZE,     // Number of transfers
        false                 // Don't start immediately
    );

    // DMA interrupt setup
    dma_channel_set_irq0_enabled(dma_chan, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_handler);
    irq_set_enabled(DMA_IRQ_0, true);

    // Start DMA
    dma_channel_start(dma_chan);

    //---- Repeating timer initialization ----
    repeating_timer_t timer;
    add_repeating_timer_ms(TIMER_INTERVAL_MS, periodic_timer_callback, NULL, &timer);

    while (1) {
        tight_loop_contents();
    }
}

//---------------------------------------------------------
//- sub function
//---------------------------------------------------------
// Periodic timer callback : set buffer
bool periodic_timer_callback(repeating_timer_t *rt) {
    // 4桁の数値を準備 (Prepare 4-digit number)
    uint16_t c = counter; // Use a local copy
    uint8_t digits[4];
    digits[0] = c % 10;           // 1の位 (Ones place)
    digits[1] = (c / 10) % 10;    // 10の位 (Tens place)
    digits[2] = (c / 100) % 10;   // 100の位 (Hundreds place)
    digits[3] = (c / 1000) % 10;  // 1000の位 (Thousands place)

    // バッファにデータを書き込む (Write data to buffer)
    for (int i = 0; i < 4; i++) {
        // Anode (digit position) + Cathode (number 0-9)
        uint16_t data = (ANODE_MAP[i] | CATHODE_MAP[digits[i]]);

        // display_buffer[i * 2] is the data frame
        // (Active Lowなのでビット反転)
        display_buffer[i * 2].frame.display_data = ~data;
        display_buffer[i * 2].frame.delay_time = PIO_DELAY_UNITS;

        // display_buffer[i * 2 + 1] is the blanking frame (already set in main)
    }

    // 更新フラグを立てる (Set update flag)
    display_update_flag = true;

    counter++;
    if (counter > 9999) {
        counter = 0; // Wrap around
    }

    return true;
}

// DMA event handler : check flg and transfer buffer data
void dma_handler(void) {
    // check flag and buffer update
    if (display_update_flag) {
        for (int i = 0; i < DISPLAY_BUF_SIZE; i++) {
            // Volatile-to-volatile copy
            dma_buffer[i].u32 = display_buffer[i].u32;
        }
        display_update_flag = false;
    }

    // Clear the interrupt request
    dma_hw->ints0 = 1u << dma_chan;
    // Re-trigger the DMA by
    dma_channel_set_read_addr(dma_chan, (void *)dma_buffer, true);
}