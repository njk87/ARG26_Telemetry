#pragma once

#include <Arduino.h>

constexpr uint32_t CAN_BAUD      = 500000;
constexpr uint8_t  NUM_MAILBOXES = 18;
constexpr uint16_t QUEUE_DEPTH   = 64;

// General CAN IDs
constexpr uint16_t POSITION_ID      = 0x435;
constexpr uint16_t ACCELERATION_ID  = 0x433;
constexpr uint16_t VELOCITY_ID      = 0x434;
constexpr uint16_t STATE_ID         = 0x432;
constexpr uint16_t BMS_ID           = 0x100;
constexpr uint16_t CURRENT_ID       = 0x301;

// Inverter CAN IDs
constexpr uint16_t FR_ACTUAL_1 = 0x283;
constexpr uint16_t FR_ACTUAL_2 = 0x285;
constexpr uint16_t FR_SETPOINT = 0x184;

constexpr uint16_t FL_ACTUAL_1 = 0x284;
constexpr uint16_t FL_ACTUAL_2 = 0x286;
constexpr uint16_t FL_SETPOINT = 0x185;

constexpr uint16_t RL_ACTUAL_1 = 0x287;
constexpr uint16_t RL_ACTUAL_2 = 0x289;
constexpr uint16_t RL_SETPOINT = 0x188;

constexpr uint16_t RR_ACTUAL_1 = 0x288;
constexpr uint16_t RR_ACTUAL_2 = 0x28A;
constexpr uint16_t RR_SETPOINT = 0x189;
