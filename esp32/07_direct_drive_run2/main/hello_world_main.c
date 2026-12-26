// Run 2, direct drive (mode 2): duty levels -> speed, with load and supply voltage logged.
// Written 20 Dec 2026. Output: one CSV line per sample, "level,t_us,pos,load,volt".

#include <stdio.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "feetech.h"


#define TX  33

#define RX 32

#define UART_CH UART_NUM_2

#define RX_BUF_SIZE 256          // ring buffer in RAM, must be > 128 (the chip's FIFO)

#define Button GPIO_NUM_0        // BOOT button: released 1, pressed 0

//Registers

#define Operating_mode 33        // 0 position, 2 PWM open loop (direct drive)

#define Torque_enable 40         // 0 off, 1 on

#define Goal_PWM 44              // in mode 2: duty 0..1000 (0.1 %), bit 10 = reverse

#define Present_Position 56      // 56-57 position, 58-59 speed, 60-61 load, 62 voltage

//Sampling

#define SAMPLES 600              // 1.2 s / 2 ms = samples per level

#define PERIOD_US 2000           // 2 ms in microseconds


    //Levels

// Duty levels for register 44, in units of 0.1 % (1000 = 100 %). Each held 1.2 s.
static const int LEVELS[] = {
    200, 400, 600,                                              // coarse steps
    800, 820, 840, 860, 880, 900, 920, 940, 960, 980, 1000,     // up, 2 % steps
         980, 960, 940, 920, 900, 880, 860, 840, 820, 800,      // down, 100 once at the top
};
#define N_LEVELS ((int)(sizeof(LEVELS) / sizeof(LEVELS[0])))    // = 24


    // organise arrays to save data (one level at a time; static = storage room, not the stack)

static uint32_t time_us[SAMPLES];    // us since the run started
static uint16_t position[SAMPLES];   // counts 0..4095
static uint16_t load[SAMPLES];       // duty the servo actually applies, 0.1 %
static uint8_t  voltage[SAMPLES];    // supply, 0.1 V


static bool ping_servo(uint8_t *ping_rx)        // ping_rx = the address of the caller's 6-byte array
{
    uint8_t ping[6] = {0xFF, 0xFF, 0x01, 0x02, 0x01, 0xFB};   // header, ID 1, length 2, PING, checksum

    uart_flush_input(UART_CH);                                // forget any old bytes
    uart_write_bytes(UART_CH, ping, 6);                       // send the request
    int n = uart_read_bytes(UART_CH, ping_rx, 6, pdMS_TO_TICKS(20));  // write the reply into the caller's array

    return n == 6;                                            // true only if all 6 bytes came
}


// Writes a duty to register 44 (direct drive). duty: 0..1000 = 0..100.0 %, forward.
// Returns true if the servo acknowledged with no error.
static bool set_duty(int duty)
{
    if (duty < 0)    duty = 0;           // safety: never send outside 0..1000
    if (duty > 1000) duty = 1000;

    uint8_t pkt[9] = {
        0xFF, 0xFF,                      // header
        0x01,                            // servo ID
        0x05,                            // length: instr + addr + 2 data + checksum
        0x03,                            // WRITE
        Goal_PWM,                        // register 44
        duty & 0xFF,                     // low byte
        duty >> 8,                       // high byte (bit 10 = 0: forward)
        0x00                             // checksum, filled below
    };
    pkt[8] = feetech_checksum(pkt, 9);

    uint8_t ack[6];
    uart_flush_input(UART_CH);
    uart_write_bytes(UART_CH, pkt, 9);
    int n = uart_read_bytes(UART_CH, ack, 6, pdMS_TO_TICKS(20));

    return n == 6 && ack[4] == 0x00;     // all 6 bytes came, and the error byte is 0
}


// Writes one byte into one register (torque, mode), waits for the 6-byte ack.
static bool write_reg1(uint8_t reg, uint8_t value)
{
    uint8_t pkt[8] = {0xFF, 0xFF, 0x01, 0x04, 0x03, reg, value, 0x00};
    pkt[7] = feetech_checksum(pkt, 8);

    uint8_t ack[6];
    uart_flush_input(UART_CH);
    uart_write_bytes(UART_CH, pkt, 8);
    int n = uart_read_bytes(UART_CH, ack, 6, pdMS_TO_TICKS(20));

    return n == 6 && ack[4] == 0x00;
}


// Reads one byte from one register (to check the mode). Returns -1 if it failed.
static int read_reg1(uint8_t reg)
{
    uint8_t pkt[8] = {0xFF, 0xFF, 0x01, 0x04, 0x02, reg, 1, 0x00};   // READ, 1 byte
    pkt[7] = feetech_checksum(pkt, 8);

    uint8_t r[7];                                     // FF FF ID 03 ERR DATA CHK
    uart_flush_input(UART_CH);
    uart_write_bytes(UART_CH, pkt, 8);
    int n = uart_read_bytes(UART_CH, r, 7, pdMS_TO_TICKS(20));

    if (n != 7 || r[4] != 0x00) return -1;
    return r[5];
}


// Soft stop: duty 0, then torque off.
static void stop_motor(void)
{
    set_duty(0);
    write_reg1(Torque_enable, 0);
    printf("motor stopped\n");
}


void app_main(void){ //void becasue the main fucntion doe snot return anything it just runs


        //Set Up First

    uart_config_t config = {
        .baud_rate = 1000000,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,   // which clock the UART counts its bit times from
    };

    ESP_ERROR_CHECK(uart_param_config(UART_CH, &config));   // settings into the UART chip
    ESP_ERROR_CHECK(uart_driver_install(UART_CH, RX_BUF_SIZE, 0, 0, NULL, 0));  // RAM buffer + interrupt
    ESP_ERROR_CHECK(uart_set_pin(UART_CH, TX, RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    ESP_ERROR_CHECK(gpio_set_direction(Button, GPIO_MODE_INPUT));
    ESP_ERROR_CHECK(gpio_set_pull_mode(Button, GPIO_PULLUP_ONLY));

    printf("UART ready\n");


    // Ping now

    uint8_t reply[6];

    bool ping_ok = ping_servo(reply);

    if (ping_ok) {
        printf("Ping worked:");
        for (int i = 0; i < 6; i++) {
            printf(" %02X", reply[i]);      // show the 6 bytes in hex
        }
        printf("\n");
    }
    else {
        printf("Ping failed: no answer from servo. Stopping.\n");
        return;                             // end app_main here: nothing below runs
    }


    // gate: nothing below runs until you press and release BOOT

    printf("press BOOT to start\n");
    while (gpio_get_level(Button) == 1) { vTaskDelay(pdMS_TO_TICKS(10)); }   // wait for the press
    while (gpio_get_level(Button) == 0) { vTaskDelay(pdMS_TO_TICKS(10)); }   // wait for the release


    // servo setup: torque off, mode 2, read 33 back, duty 0, torque on

    write_reg1(Torque_enable, 0);           // motor unpowered while we change the rules
    write_reg1(Operating_mode, 2);          // direct drive

    int mode = read_reg1(Operating_mode);   // did it really change?
    if (mode != 2) {
        printf("mode is %d, not 2. Stopping (torque is off).\n", mode);
        return;
    }

    set_duty(0);                            // calm start: 0 before torque comes on
    write_reg1(Torque_enable, 1);
    printf("mode 2, torque on\n");


    // the big read: 56 to 62 in one go. The packet never changes, so build it once.

    uint8_t pkt[8] = {0xFF, 0xFF, 0x01, 0x04, 0x02, Present_Position, 7, 0x00};
    pkt[7] = feetech_checksum(pkt, 8);
    uint8_t r[13];                          // the reply: FF FF 01 09 00 posL posH spdL spdH loadL loadH volt chk


    // the run

    bool stop = false;                      // nobody pressed yet
    int64_t run_start = esp_timer_get_time();

    printf("level,t_us,pos,load,volt\n");   // header line for the data file

    for (int i = 0; i < N_LEVELS && !stop; i++) {      // big loop: 24 levels

        if (!set_duty(LEVELS[i])) {
            printf("duty %d not acknowledged\n", LEVELS[i]);
            break;                                     // go to the stop below
        }

        int64_t t0 = esp_timer_get_time();             // start of this level
        int count = 0;

        for (int k = 0; k < SAMPLES; k++) {            // inner loop: 600 samples

            // wait for the k-th 2 ms mark (counted from t0, so delays don't add up)
            while (esp_timer_get_time() < t0 + (int64_t)k * PERIOD_US) { }

            // BOOT pressed? remember it and leave
            if (gpio_get_level(Button) == 0) {
                stop = true;
                break;
            }

            // read 56..62
            int64_t now = esp_timer_get_time();
            uart_flush_input(UART_CH);
            uart_write_bytes(UART_CH, pkt, 8);
            int n = uart_read_bytes(UART_CH, r, 13, pdMS_TO_TICKS(20));

            time_us[k] = (uint32_t)(now - run_start);

            if (n == 13 && r[4] == 0x00) {
                // low byte + high byte * 256   =   low | (high << 8)
                position[k] = r[5] | (r[6] << 8);      // 56-57
                load[k]     = r[9] | (r[10] << 8);     // 60-61   (r[7], r[8] = speed, skipped)
                voltage[k]  = r[11];                   // 62
            }
            else {
                position[k] = 0xFFFF;                  // a failed read: marked, timing kept
                load[k]     = 0xFFFF;
                voltage[k]  = 0xFF;
            }

            count++;
        }

        // print this level's samples
        for (int k = 0; k < count; k++) {
            printf("%d,%lu,%u,%u,%u\n", LEVELS[i], (unsigned long)time_us[k],
                   position[k], load[k], voltage[k]);
        }

        vTaskDelay(1);                                 // let the system breathe between levels
    }

    stop_motor();                                      // always reached: all levels done, or BOOT
}
