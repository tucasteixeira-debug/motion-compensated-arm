#pragma once                     // 1. paste this file at most once per .c file

#include <stdint.h>              // 2. so the compiler knows what uint8_t is

// in:  pkt = whole packet (FF FF ID Len ... checksum slot), len = its size in bytes
// out: checksum = 255 - (ID + Len + Instr + params), low 8 bits
uint8_t feetech_checksum(const uint8_t *pkt, int len);   // 3. the promise: shape only, ends in ;