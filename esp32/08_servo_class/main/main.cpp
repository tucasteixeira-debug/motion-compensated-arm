#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "servo.h"

#define TX 33
#define RX 32
#define RX_BUF_SIZE 256              // ring buffer in RAM, must be > 128 (the chip's FIFO)
#define Button GPIO_NUM_0            // BOOT button: released 1, pressed 0

const int N_LEVELS   = 13;
const int SAMPLES    = 120;          // 120 x 10 ms = 1.2 s per level
const int MAX_MISSED = 10;           // this many missed readings in a row: stop

const int Levels[N_LEVELS] = {200, 400, 600, 800, 840, 860, 880, 900, 920, 940, 960, 980, 1000};


extern "C" void app_main(void)
{
    // 1. Set up the UART and the BOOT button (same as run 2)
        uart_config_t config = {};                       // every setting starts at 0
    config.baud_rate  = 1000000;
    config.data_bits  = UART_DATA_8_BITS;
    config.parity     = UART_PARITY_DISABLE;
    config.stop_bits  = UART_STOP_BITS_1;
    config.flow_ctrl  = UART_HW_FLOWCTRL_DISABLE;
    config.source_clk = UART_SCLK_DEFAULT;

    ESP_ERROR_CHECK(uart_param_config(UART_CH, &config));
    ESP_ERROR_CHECK(uart_driver_install(UART_CH, RX_BUF_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_set_pin(UART_CH, TX, RX, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));

    ESP_ERROR_CHECK(gpio_set_direction(Button, GPIO_MODE_INPUT));
    ESP_ERROR_CHECK(gpio_set_pull_mode(Button, GPIO_PULLUP_ONLY));


    // 2. Make the servo and the box for its readings
    Servo wrist(1, 970);
    Reading now;


    // 3. Direct drive, motor still off
    Status answer = wrist.set_mode(Mode::direct_drive);
    printf("set_mode: ");
    wrist.print_status();
    if (answer != Status::ok) {return;}


    // 4. Nothing moves until BOOT is pressed and released
    printf("press BOOT to start\n");
    while (gpio_get_level(Button) == 1) {vTaskDelay(pdMS_TO_TICKS(10));}
    while (gpio_get_level(Button) == 0) {vTaskDelay(pdMS_TO_TICKS(10));}


    // 5. The test
    bool stop = false;
    int missed = 0;

    if (wrist.torque_on() != Status::ok) {stop = true;}

    printf("level,t_us,pos,load,volt\n");

    for (int i = 0; i < N_LEVELS && !stop; i++) {

        answer = wrist.send_duty(Levels[i]);
        printf("duty %d: ", Levels[i]);
        wrist.print_status();
        if (answer != Status::ok && answer != Status::limited) {stop = true;}

        for (int k = 0; k < SAMPLES && !stop; k++) {

            if (gpio_get_level(Button) == 0) {stop = true;}         // BOOT = stop now

            int64_t t = esp_timer_get_time();                       // us since the ESP32 started

            if (wrist.read_servo(&now) == Status::ok) {
                missed = 0;
                printf("%d,%lld,%d,%d,%d\n", Levels[i], (long long)t, now.position, now.load, now.voltage);
            }
            else {
                missed++;
                if (missed >= MAX_MISSED) {stop = true;}
            }

            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }


    // 6. Always reached: motor off
    wrist.send_duty(0);
    wrist.torque_off();
    printf("motor off: ");
    wrist.print_status();
}