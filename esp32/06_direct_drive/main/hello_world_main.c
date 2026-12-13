// Run 06: direct drive. The servo's own loop is taken out (mode 2, PWM open loop)
// and I set the duty myself, so I can measure speed against voltage.
//   1. Press BOOT: print the mode (box 33) and the lock (box 55). Nothing moves.
//   2. Press BOOT again: torque off, mode 2, torque on, then six duty levels,
//      1.2 s each, recording time, position, speed and load every 2 ms.
//   3. Watchdog test: 40 % once, then total silence on the wire for 5 s.
//   4. Duty 0, torque off, print everything.
// SOFT STOP: holding BOOT during 2 or 3 sends duty 0 and torque off.
// HARD STOP: unplug the 12 V. Keep a hand near it.
// Bare servo only: nothing on the horn, body held or clamped, cable free.

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "feetech.h"
#include "esp_timer.h"

#define SERVO_UART   UART_NUM_2
#define TX_PIN       33
#define RX_PIN       32
#define BAUD         1000000
#define RX_BUF_SIZE  256
#define STOP_BUTTON  GPIO_NUM_0      // BOOT button: 1 = released, 0 = pressed

#define BOX_MODE     0x21            // 33: operating mode (0 = position, 2 = PWM open loop)
#define BOX_TORQUE   0x28            // 40: torque on/off
#define BOX_DUTY     0x2C            // 44: PWM duty, bits 0-9 = size (0-1000), bit 10 = direction
#define BOX_LOCK     0x37            // 55: lock flag (1 = EEPROM writes not kept after power-off)
#define BOX_POS      0x38            // 56: position, then speed (58) and load (60)

#define SAMPLE_US    2000            // one sample every 2 ms
#define LEVEL_US     1200000         // 1.2 s per duty level: ~150 ms to settle + ~1 s of slope
#define N_MAX        4000            // 6 levels x 600 samples = 3600, plus margin

// Duty levels in 0.1 % (400 = 40 %). Negative = the other direction.
static const int LEVELS[] = {200, 400, 600, 800, 1000, -400};
#define N_LEVELS ((int)(sizeof(LEVELS) / sizeof(LEVELS[0])))

// ---------- the wire (same as run 3) ----------

// Ask for `count` boxes from box `addr`. Returns 1 if a complete, correct reply arrived.
static int read_boxes(uint8_t addr, uint8_t count, uint8_t *rx)
{
    uint8_t req[8] = {0xFF, 0xFF, 0x01, 0x04, 0x02, addr, count, 0x00};
    req[7] = feetech_checksum(req, 8);

    int expected = 6 + count;
    uart_flush_input(SERVO_UART);
    uart_write_bytes(SERVO_UART, req, 8);
    int n = uart_read_bytes(SERVO_UART, rx, expected, pdMS_TO_TICKS(20));

    if (n != expected)                                       return 0;
    if (rx[0] != 0xFF || rx[1] != 0xFF)                      return 0;
    if (feetech_checksum(rx, expected) != rx[expected - 1])  return 0;
    return 1;
}

// Send a ready-made write packet and read the 6-byte reply, so the wire is free again.
static void send_write(const uint8_t *pkt, int len)
{
    uint8_t reply[6];
    uart_flush_input(SERVO_UART);
    uart_write_bytes(SERVO_UART, pkt, len);
    uart_read_bytes(SERVO_UART, reply, 6, pdMS_TO_TICKS(20));
}

// ---------- new in run 6 ----------

// Write ONE byte into one box. Length = 4: instruction + box + 1 data byte + checksum.
static void write_byte(uint8_t box, uint8_t value)
{
    uint8_t pkt[8] = {0xFF, 0xFF, 0x01, 0x04, 0x03, box, value, 0x00};
    pkt[7] = feetech_checksum(pkt, 8);
    send_write(pkt, 8);
}

// Write a duty. duty is in 0.1 %, from -1000 to 1000. Sign-magnitude, NOT C's negative:
// size in bits 0-9, direction flag in bit 10.
static void send_duty(int duty)
{
    int size = duty;
    int flag = 0;
    if (duty < 0) {
        size = -duty;                  // the size is always positive
        flag = 1 << 10;                // the stencil with only switch 10 on (1024)
    }
    if (size > 1000) size = 1000;      // never more than 100 %

    int v = size | flag;               // switch 10 on if reverse; bits 0-9 untouched
    uint8_t pkt[9] = {0xFF, 0xFF, 0x01, 0x05, 0x03, BOX_DUTY, 0x00, 0x00, 0x00};
    pkt[6] = v & 0xFF;                 // low byte  -> box 44
    pkt[7] = v >> 8;                   // high byte -> box 45
    pkt[8] = feetech_checksum(pkt, 9);
    send_write(pkt, 9);
}

// Soft stop: no push first, then no torque.
static void stop_motor(void)
{
    send_duty(0);
    write_byte(BOX_TORQUE, 0);
}

static int boot_pressed(void)
{
    return gpio_get_level(STOP_BUTTON) == 0;
}

// Wait for one full press of BOOT (down, then up again).
static void wait_for_press(void)
{
    while (!boot_pressed()) vTaskDelay(pdMS_TO_TICKS(10));
    while (boot_pressed())  vTaskDelay(pdMS_TO_TICKS(10));
    vTaskDelay(pdMS_TO_TICKS(200));    // let the button settle (contact bounce)
}

// Read one box. Returns its value, or -1 if the servo did not answer.
static int read_one(uint8_t box)
{
    uint8_t rx[8];
    if (!read_boxes(box, 1, rx)) return -1;
    return rx[5];
}

void app_main(void)
{
    // 1. UART2 = the servo wire, 1 Mbaud 8N1; BOOT as input (as in run 3)
    uart_config_t cfg = {
        .baud_rate  = BAUD,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(SERVO_UART, RX_BUF_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(SERVO_UART, &cfg));
    ESP_ERROR_CHECK(uart_set_pin(SERVO_UART, TX_PIN, RX_PIN,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(gpio_set_direction(STOP_BUTTON, GPIO_MODE_INPUT));

    static uint32_t s_time[N_MAX];   // us since the first level started
    static uint16_t s_pos[N_MAX];    // position, counts (wraps 4095 -> 0)
    static uint16_t s_vel[N_MAX];    // speed, raw (bit 15 = direction)
    static uint16_t s_load[N_MAX];   // load = applied duty, raw (bit 10 = direction)
    static int16_t  s_duty[N_MAX];   // the duty I had commanded at that moment
    int n = 0;
    int aborted = 0;

    // 2. First press: only look, nothing moves. (Also the reset test: after a power cycle
    //    of the 12 V, MODE must read 0 again if the lock did its job.)
    printf("Press BOOT once: read mode and lock (nothing moves)\n");
    wait_for_press();
    printf("MODE_BEFORE,%d\n", read_one(BOX_MODE));
    printf("LOCK,%d\n",        read_one(BOX_LOCK));

    // 3. Second press: the motor run
    printf("Press BOOT again to start the motor run. Hold BOOT to stop.\n");
    wait_for_press();

    write_byte(BOX_TORQUE, 0);       // change the mode with the motor off
    write_byte(BOX_MODE, 2);         // 2 = PWM open loop
    int mode = read_one(BOX_MODE);
    printf("MODE_AFTER,%d\n", mode);
    if (mode != 2) {
        printf("mode 2 did not take, stopping\n");
        stop_motor();
        return;
    }
    send_duty(0);                    // start from zero push
    write_byte(BOX_TORQUE, 1);

    // 4. The duty levels
    uint8_t rx[16];
    int64_t t0 = esp_timer_get_time();
    for (int k = 0; k < N_LEVELS && !aborted; k++) {
        send_duty(LEVELS[k]);
        int64_t t_level = esp_timer_get_time();
        int64_t next = t_level;

        while (esp_timer_get_time() - t_level < LEVEL_US) {
            if (boot_pressed()) { aborted = 1; break; }
            if (n >= N_MAX) break;

            int ok = read_boxes(BOX_POS, 6, rx);
            s_time[n] = (uint32_t)(esp_timer_get_time() - t0);
            s_duty[n] = LEVELS[k];
            if (ok) {
                s_pos[n]  = rx[5] + rx[6] * 256;
                s_vel[n]  = rx[7] + rx[8] * 256;
                s_load[n] = rx[9] + rx[10] * 256;
            } else {
                s_pos[n] = s_vel[n] = s_load[n] = 65535;   // marker: not valid
            }
            n++;

            next += SAMPLE_US;                           // the next sample's time
            while (esp_timer_get_time() < next) { }      // wait for it (busy wait)
        }
        vTaskDelay(1);   // give the idle task 10 ms, so the task watchdog stays quiet
    }

    // 5. Watchdog test: one command, then nothing on the wire for 5 s
    if (!aborted) {
        send_duty(400);
        vTaskDelay(pdMS_TO_TICKS(500));                    // let it reach speed
        if (read_boxes(BOX_POS, 6, rx)) {
            printf("WD_BEFORE,speed_raw,%u\n", rx[7] + rx[8] * 256);
        }
        printf("WD silence starts: watch the horn\n");
        int64_t t_silence = esp_timer_get_time();
        while (esp_timer_get_time() - t_silence < 5000000) {
            if (boot_pressed()) { aborted = 1; break; }
            vTaskDelay(pdMS_TO_TICKS(10));               // no UART traffic at all here
        }
        if (read_boxes(BOX_POS, 6, rx)) {
            printf("WD_AFTER_5S,speed_raw,%u\n", rx[7] + rx[8] * 256);
        }
    }

    // 6. Safe state. The mode stays 2 in RAM (lock = 1), so the power-cycle test can check it.
    stop_motor();
    if (aborted) printf("ABORTED by BOOT\n");

    // 7. Print: duty, time, position, speed, load
    printf("duty,time_us,pos,vel_raw,load_raw\n");
    for (int i = 0; i < n; i++) {
        printf("%d,%lu,%u,%u,%u\n", s_duty[i], (unsigned long)s_time[i],
               s_pos[i], s_vel[i], s_load[i]);
        if (i % 100 == 0) vTaskDelay(1);
    }
    printf("Done: %d samples, duty 0 and torque off sent\n", n);
}
