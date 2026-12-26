// THE SERVO CLASS: torque, mode, duty, position, and reading position, speed, load, voltage.
#pragma once

#include <stdio.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "driver/uart.h"


extern "C" {
    #include "feetech.h"
}

#define UART_CH UART_NUM_2           // the UART the servo is on


// Numbers with a name
const int REG_MODE     = 33;         // 0 = position, 2 = direct drive
const int REG_TORQUE   = 40;         // 0 = off, 1 = on
const int REG_POSITION = 42;
const int REG_DUTY     = 44;
const int REG_PRESENT  = 56;         // 56-57 position, 58-59 speed, 60-61 load, 62 voltage

// The list of answers
enum class Status {ok, limited, no_reply, servo_error};

// The list of modes
enum class Mode {position, direct_drive};


// One reading of the servo: one box with four compartments
struct Reading {
    int position = 0;           // counts, 4096 = one turn
    int speed = 0;              // counts per second
    int load = 0;               // 0.1 % duty
    int voltage = 0;            // 0.1 V
};


class Servo {

public:                                 // UPSTAIRS: what main may press

    Servo(int intended_id, int intended_duty_limit) {

        if (intended_duty_limit > 1000) {
            duty_limit = 1000;
        }
        else if (intended_duty_limit < 0) {
            duty_limit = 0;
        }
        else {
            duty_limit = intended_duty_limit;
        }

        if (intended_id < 0) {id = 0;}
        else {id = intended_id;}
    }


    Status torque_on() {
        write_one_byte(REG_TORQUE, 1);
        return state;
    }


    Status torque_off() {
        write_one_byte(REG_TORQUE, 0);
        return state;
    }


    // Changes the mode with the motor off, and LEAVES it off: call torque_on() after it.
    Status set_mode(Mode wanted) {

        torque_off();
        if (state != Status::ok) {return state;}                // motor maybe still on: stop here

        if (wanted == Mode::direct_drive) {
            write_one_byte(REG_MODE, 2);
            if (state != Status::ok) {return state;}
            write_two_bytes(REG_DUTY, 0);                       // calm start: no old duty waiting
        }
        else {
            write_one_byte(REG_MODE, 0);
        }

        return state;
    }


    // Only does something in direct drive mode.
    Status send_duty(int duty) {

        bool cut = false;

        if (duty < 0) {duty = 0; cut = true;}
        else if (duty > duty_limit) {duty = duty_limit; cut = true;}

        write_two_bytes(REG_DUTY, duty);

        if (state == Status::ok && cut) {state = Status::limited;}
        return state;
    }


    // Only does something in position mode.
    Status send_position(int wanted) {

        bool cut = false;

        if (wanted < 0) {wanted = 0; cut = true;}
        else if (wanted > 4095) {wanted = 4095; cut = true;}

        write_two_bytes(REG_POSITION, wanted);

        if (state == Status::ok && cut) {state = Status::limited;}
        return state;
    }


    void print_status() {

        if (state == Status::ok) {printf("ok\n");}
        else if (state == Status::limited) {printf("limited\n");}
        else if (state == Status::no_reply) {printf("no reply\n");}
        else {printf("servo error\n");}
    }

    // Ask, listen, unpack. p = the address of main's box: it is filled only if a good reply came.
    Status read_servo(Reading *p) {

        uint8_t read_request[8] = {0xFF, 0xFF, (uint8_t)id, 0x04, 0x02, (uint8_t)REG_PRESENT, 0x07, 0x00};
        read_request[7] = feetech_checksum(read_request, 8);

        uint8_t answer[13];

        uart_flush_input(UART_CH);
        uart_write_bytes(UART_CH, read_request, 8);
        int n = uart_read_bytes(UART_CH, answer, 13, pdMS_TO_TICKS(20));

        if (n < 13) {state = Status::no_reply;}
        else if (answer[4] != 0) {state = Status::servo_error;}
        else {
            state = Status::ok;
            p->position = answer[5] | (answer[6] << 8);
            p->speed    = answer[7] | (answer[8] << 8);
            p->load     = answer[9] | (answer[10] << 8);
            p->voltage  = answer[11];
        }

        return state;                                           // how it went
    }


private:                                // DOWNSTAIRS: only for the class

    int duty_limit;
    int id;
    Status state = Status::no_reply;

    // Only for registers of two bytes: 42 position, 44 duty.
    void write_two_bytes(int reg, int value) {                  // void: the answer goes into state

        // Builds the package
        uint8_t packet[9] = {0xFF, 0xFF, (uint8_t)id, 0x05, 0x03, (uint8_t)reg,
                             (uint8_t)(value & 0xFF), (uint8_t)(value >> 8), 0x00};
        packet[8] = feetech_checksum(packet, 9);

        uint8_t rep[6];                                         // the reply: FF FF ID 02 error checksum

        uart_flush_input(UART_CH);
        uart_write_bytes(UART_CH, packet, 9);
        int n = uart_read_bytes(UART_CH, rep, 6, pdMS_TO_TICKS(20));

        if (n < 6) {state = Status::no_reply;}
        else if (rep[4] != 0) {state = Status::servo_error;}
        else {state = Status::ok;}
    }


    // Only for registers of one byte: 33 mode, 40 torque.
    void write_one_byte(int reg, int value) {

        uint8_t packet[8] = {0xFF, 0xFF, (uint8_t)id, 0x04, 0x03, (uint8_t)reg, (uint8_t)value, 0x00};
        packet[7] = feetech_checksum(packet, 8);

        uint8_t rep[6];

        uart_flush_input(UART_CH);
        uart_write_bytes(UART_CH, packet, 8);
        int n = uart_read_bytes(UART_CH, rep, 6, pdMS_TO_TICKS(20));

        if (n < 6) {state = Status::no_reply;}
        else if (rep[4] != 0) {state = Status::servo_error;}
        else {state = Status::ok;}
    }
};