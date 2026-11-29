#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "feetech.h"

#define SERVO_UART   UART_NUM_2
#define TX_PIN       33
#define RX_PIN       32
#define BAUD         1000000
#define RX_BUF_SIZE  256
#define STOP_BUTTON  GPIO_NUM_0      // BOOT button: 1 = released, 0 = pressed

void app_main(void)
{
    // 1. UART2 = the servo wire: 1 Mbaud, 8N1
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

    // 2. BOOT button as the stop signal
    ESP_ERROR_CHECK(gpio_set_direction(STOP_BUTTON, GPIO_MODE_INPUT));

    // 3. Packets (ID 1)
    uint8_t ping[6]       = {0xFF, 0xFF, 0x01, 0x02, 0x01, 0xFB};
    uint8_t torque_off[8] = {0xFF, 0xFF, 0x01, 0x04, 0x03, 0x28, 0x00, 0x00};
    torque_off[7] = feetech_checksum(torque_off, 8);   // fill the last slot
    printf("torque_off checksum = %02X\n", torque_off[7]);

    uint8_t rx[16];   // my array: uart_read_bytes copies the reply in here

    // 4. Ask once per second until BOOT is pressed
    while (gpio_get_level(STOP_BUTTON) == 1) {
        uart_flush_input(SERVO_UART);                     // throw away old bytes
        uart_write_bytes(SERVO_UART, ping, sizeof(ping)); // ask
        int n = uart_read_bytes(SERVO_UART, rx, sizeof(rx), pdMS_TO_TICKS(20)); // listen

        printf("n = %d: ", n);
        for (int i = 0; i < n; i++) {
            printf("%02X ", rx[i]);
        }
        printf("\n");

        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    // 5. Safe state
    uart_write_bytes(SERVO_UART, torque_off, sizeof(torque_off));
    uart_wait_tx_done(SERVO_UART, pdMS_TO_TICKS(10));   // make sure it has left the pin
    printf("BOOT pressed: torque off sent, stopped\n");
}