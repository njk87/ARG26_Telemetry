#include "can.h"

telemetry_can *telemetry_can::instance_ = nullptr;
telemetry_can g_can; // global to allow hardware interrupts

void telemetry_can::receivePush(const CAN_message_t &msg) {
    uint16_t next = (uint16_t)(ring_head_ + 1u) % QUEUE_DEPTH;

    // Drop oldest frame when full. Safe because pop() guards its tail update
    // with noInterrupts(), so this ISR cannot race against pop's tail write.
    if (next == ring_tail_) {
        ring_tail_ = (uint16_t)(ring_tail_ + 1u) % QUEUE_DEPTH;
    }

    ring_queue_[ring_head_].msg = msg;
    ring_queue_[ring_head_].t_us = micros();
    ring_head_ = next;
}

void telemetry_can::OnMailboxRX(const CAN_message_t &msg) {
    if (instance_ != nullptr) {
        instance_->receivePush(msg);
    }
}

void telemetry_can::initialize(uint32_t baud) {
    instance_ = this;

    can1_.begin();
    can1_.setBaudRate(baud);
    can1_.setMaxMB((uint8_t)NUM_MAILBOXES);

    for (int i = 0; i < NUM_MAILBOXES; i++) {
        can1_.setMB((FLEXCAN_MAILBOX)i, RX, STD);
    }

    can1_.setMBFilter(REJECT_ALL);
    can1_.enableMBInterrupts();

    can1_.onReceive(MB0,  OnMailboxRX);
    can1_.onReceive(MB1,  OnMailboxRX);
    can1_.onReceive(MB2,  OnMailboxRX);
    can1_.onReceive(MB3,  OnMailboxRX);
    can1_.onReceive(MB4,  OnMailboxRX);
    can1_.onReceive(MB5,  OnMailboxRX);
    can1_.onReceive(MB6,  OnMailboxRX);
    can1_.onReceive(MB7,  OnMailboxRX);
    can1_.onReceive(MB8,  OnMailboxRX);
    can1_.onReceive(MB9,  OnMailboxRX);
    can1_.onReceive(MB10, OnMailboxRX);
    can1_.onReceive(MB11, OnMailboxRX);
    can1_.onReceive(MB12, OnMailboxRX);
    can1_.onReceive(MB13, OnMailboxRX);
    can1_.onReceive(MB14, OnMailboxRX);
    can1_.onReceive(MB15, OnMailboxRX);
    can1_.onReceive(MB16, OnMailboxRX);
    can1_.onReceive(MB17, OnMailboxRX);

    can1_.setMBFilter(MB0, POSITION_ID);
    can1_.setMBFilter(MB1, ACCELERATION_ID);
    can1_.setMBFilter(MB2, VELOCITY_ID);
    can1_.setMBFilter(MB3, STATE_ID);
    can1_.setMBFilter(MB4, BMS_ID);

    can1_.setMBFilter(MB5,  FR_ACTUAL_1);
    can1_.setMBFilter(MB6,  FR_ACTUAL_2);
    can1_.setMBFilter(MB7,  FR_SETPOINT);

    can1_.setMBFilter(MB8,  FL_ACTUAL_1);
    can1_.setMBFilter(MB9,  FL_ACTUAL_2);
    can1_.setMBFilter(MB10, FL_SETPOINT);

    can1_.setMBFilter(MB11, RL_ACTUAL_1);
    can1_.setMBFilter(MB12, RL_ACTUAL_2);
    can1_.setMBFilter(MB13, RL_SETPOINT);

    can1_.setMBFilter(MB14, RR_ACTUAL_1);
    can1_.setMBFilter(MB15, RR_ACTUAL_2);
    can1_.setMBFilter(MB16, RR_SETPOINT);

    can1_.setMBFilter(MB17, CURRENT_ID);

    can1_.mailboxStatus();

    ring_head_ = 0;
    ring_tail_ = 0;
}

void telemetry_can::service() {
    can1_.events();
}

bool telemetry_can::pop(CanRxFrame &popped) {
    noInterrupts();
    if (ring_tail_ == ring_head_) {
        interrupts();
        return false;
    }
    popped = ring_queue_[ring_tail_];
    ring_tail_ = (uint16_t)(ring_tail_ + 1u) % QUEUE_DEPTH;
    interrupts();
    return true;
}

void telemetry_can::parse(const CAN_message_t &msg) {
    switch (msg.id) {
        case POSITION_ID:
            parsePosition(msg);
            break;
        case ACCELERATION_ID:
            parseAcceleration(msg);
            break;
        case VELOCITY_ID:
            parseVelocity(msg);
            break;
        case STATE_ID:
            parseState(msg);
            break;
        case BMS_ID:
            parseBMS(msg);
            break;
        case FR_ACTUAL_1:
            parseFrActual1(msg);
            break;
        case FL_ACTUAL_1:
            parseFlActual1(msg);
            break;
        case RL_ACTUAL_1:
            parseRlActual1(msg);
            break;
        case RR_ACTUAL_1:
            parseRrActual1(msg);
            break;
        case FR_ACTUAL_2:
            parseFrActual2(msg);
            break;
        case FL_ACTUAL_2:
            parseFlActual2(msg);
            break;
        case RL_ACTUAL_2:
            parseRlActual2(msg);
            break;
        case RR_ACTUAL_2:
            parseRrActual2(msg);
            break;
        case FR_SETPOINT:
            parseFrSetpoints1(msg);
            break;
        case FL_SETPOINT:
            parseFlSetpoints1(msg);
            break;
        case RL_SETPOINT:
            parseRlSetpoints1(msg);
            break;
        case RR_SETPOINT:
            parseRrSetpoints1(msg);
            break;
        case CURRENT_ID:
            parseCurrentSensorCurrent(msg);
            break;
        default:
            break;
    }
}

void telemetry_can::parsePosition(const CAN_message_t &msg) {
    uint32_t latitude = ((uint32_t)msg.buf[0] << 24) |
                        ((uint32_t)msg.buf[1] << 16) |
                        ((uint32_t)msg.buf[2] << 8) |
                        (uint32_t)msg.buf[3];
    uint32_t longitude = ((uint32_t)msg.buf[4] << 24) |
                         ((uint32_t)msg.buf[5] << 16) |
                         ((uint32_t)msg.buf[6] << 8) |
                         (uint32_t)msg.buf[7];

    Serial2.print("position: ");
    Serial2.print(latitude);
    Serial2.print(",");
    Serial2.println(longitude);
}

void telemetry_can::parseVelocity(const CAN_message_t &msg) {
    int16_t x_velocity = ((int16_t)msg.buf[0] << 8) | (int16_t)msg.buf[1];
    int16_t y_velocity = ((int16_t)msg.buf[2] << 8) | (int16_t)msg.buf[3];
    int16_t z_velocity = ((int16_t)msg.buf[4] << 8) | (int16_t)msg.buf[5];

    Serial2.print("velocity: ");
    Serial2.print(x_velocity / 1000.0);
    Serial2.print(",");
    Serial2.print(y_velocity / 1000.0);
    Serial2.print(",");
    Serial2.println(z_velocity / 1000.0);
}

void telemetry_can::parseAcceleration(const CAN_message_t &msg) {
    int16_t x_acceleration = ((int16_t)msg.buf[0] << 8) | (int16_t)msg.buf[1];
    int16_t y_acceleration = ((int16_t)msg.buf[2] << 8) | (int16_t)msg.buf[3];
    int16_t z_acceleration = ((int16_t)msg.buf[4] << 8) | (int16_t)msg.buf[5];

    Serial2.print("acceleration: ");
    Serial2.print(x_acceleration / 1000.0);
    Serial2.print(",");
    Serial2.print(y_acceleration / 1000.0);
    Serial2.print(",");
    Serial2.println(z_acceleration / 1000.0);
}

void telemetry_can::parseState(const CAN_message_t &msg) {
    Serial2.print("state: ");
    Serial2.println(msg.buf[4]);
}

void telemetry_can::parseBMS(const CAN_message_t &msg) {
    uint16_t pack_voltage_raw = ((uint16_t)msg.buf[0] << 8) | (uint16_t)msg.buf[1];
    uint16_t min_cell_voltage_raw = ((uint16_t)msg.buf[2] << 8) | (uint16_t)msg.buf[3];
    uint16_t max_cell_voltage_raw = ((uint16_t)msg.buf[4] << 8) | (uint16_t)msg.buf[5];
    uint8_t max_cell_temp = msg.buf[6];
    uint8_t bms_fault_code = msg.buf[7];

    Serial2.print("pack_voltage: ");
    Serial2.println(pack_voltage_raw / 100.0);

    Serial2.print("cell_voltages: ");
    Serial2.print(min_cell_voltage_raw / 1000.0);
    Serial2.print(",");
    Serial2.println(max_cell_voltage_raw / 1000.0);

    Serial2.print("max_cell_temp: ");
    Serial2.println(max_cell_temp);

    Serial2.print("bms_fault_code: ");
    Serial2.println(bms_fault_code);
}

void telemetry_can::parseFrActual1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t fr_rpm =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("fr_rpm: ");
        Serial2.println(fr_rpm);
    }
}

void telemetry_can::parseFlActual1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t fl_rpm =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("fl_rpm: ");
        Serial2.println(fl_rpm);
    }
}

void telemetry_can::parseRlActual1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t rl_rpm =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("rl_rpm: ");
        Serial2.println(rl_rpm);
    }
}

void telemetry_can::parseRrActual1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t rr_rpm =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("rr_rpm: ");
        Serial2.println(rr_rpm);
    }
}

void telemetry_can::parseFrActual2(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t fr_motor_temp_raw =
        (int16_t)((uint16_t)msg.buf[0] |
                 ((uint16_t)msg.buf[1] << 8));

    int16_t fr_inv_temp_raw =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    int16_t fr_igbt_temp_raw =
        (int16_t)((uint16_t)msg.buf[6] |
                 ((uint16_t)msg.buf[7] << 8));

    if (++c >= 50) {
        c = 0;

        Serial2.print("fr_motor_temp: ");
        Serial2.println(fr_motor_temp_raw / 10.0);

        Serial2.print("fr_inv_temp: ");
        Serial2.println(fr_inv_temp_raw / 10.0);

        Serial2.print("fr_igbt_temp: ");
        Serial2.println(fr_igbt_temp_raw / 10.0);
    }
}

void telemetry_can::parseFlActual2(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t fl_motor_temp_raw =
        (int16_t)((uint16_t)msg.buf[0] |
                 ((uint16_t)msg.buf[1] << 8));

    int16_t fl_inv_temp_raw =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    int16_t fl_igbt_temp_raw =
        (int16_t)((uint16_t)msg.buf[6] |
                 ((uint16_t)msg.buf[7] << 8));

    if (++c >= 50) {
        c = 0;

        Serial2.print("fl_motor_temp: ");
        Serial2.println(fl_motor_temp_raw / 10.0);

        Serial2.print("fl_inv_temp: ");
        Serial2.println(fl_inv_temp_raw / 10.0);

        Serial2.print("fl_igbt_temp: ");
        Serial2.println(fl_igbt_temp_raw / 10.0);
    }
}

void telemetry_can::parseRlActual2(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t rl_motor_temp_raw =
        (int16_t)((uint16_t)msg.buf[0] |
                 ((uint16_t)msg.buf[1] << 8));

    int16_t rl_inv_temp_raw =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    int16_t rl_igbt_temp_raw =
        (int16_t)((uint16_t)msg.buf[6] |
                 ((uint16_t)msg.buf[7] << 8));

    if (++c >= 50) {
        c = 0;

        Serial2.print("rl_motor_temp: ");
        Serial2.println(rl_motor_temp_raw / 10.0);

        Serial2.print("rl_inv_temp: ");
        Serial2.println(rl_inv_temp_raw / 10.0);

        Serial2.print("rl_igbt_temp: ");
        Serial2.println(rl_igbt_temp_raw / 10.0);
    }
}

void telemetry_can::parseRrActual2(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t rr_motor_temp_raw =
        (int16_t)((uint16_t)msg.buf[0] |
                 ((uint16_t)msg.buf[1] << 8));

    int16_t rr_inv_temp_raw =
        (int16_t)((uint16_t)msg.buf[2] |
                 ((uint16_t)msg.buf[3] << 8));

    int16_t rr_igbt_temp_raw =
        (int16_t)((uint16_t)msg.buf[6] |
                 ((uint16_t)msg.buf[7] << 8));

    if (++c >= 50) {
        c = 0;

        Serial2.print("rr_motor_temp: ");
        Serial2.println(rr_motor_temp_raw / 10.0);

        Serial2.print("rr_inv_temp: ");
        Serial2.println(rr_inv_temp_raw / 10.0);

        Serial2.print("rr_igbt_temp: ");
        Serial2.println(rr_igbt_temp_raw / 10.0);
    }
}

void telemetry_can::parseFrSetpoints1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t fr_torque_request =
        (int16_t)((uint16_t)msg.buf[4] |
                 ((uint16_t)msg.buf[5] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("fr_torque_request: ");
        Serial2.println(fr_torque_request * 9.8 / 1000.0);
    }
}

void telemetry_can::parseFlSetpoints1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t fl_torque_request =
        (int16_t)((uint16_t)msg.buf[4] |
                 ((uint16_t)msg.buf[5] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("fl_torque_request: ");
        Serial2.println(fl_torque_request * 9.8 / 1000.0);
    }
}

void telemetry_can::parseRlSetpoints1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t rl_torque_request =
        (int16_t)((uint16_t)msg.buf[4] |
                 ((uint16_t)msg.buf[5] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("rl_torque_request: ");
        Serial2.println(rl_torque_request * 9.8 / 1000.0);
    }
}

void telemetry_can::parseRrSetpoints1(const CAN_message_t &msg) {
    static uint8_t c = 0;

    int16_t rr_torque_request =
        (int16_t)((uint16_t)msg.buf[4] |
                 ((uint16_t)msg.buf[5] << 8));

    if (++c >= 50) {
        c = 0;
        Serial2.print("rr_torque_request: ");
        Serial2.println(rr_torque_request * 9.8 / 1000.0);
    }
}

void telemetry_can::parseCurrentSensorCurrent(const CAN_message_t &msg) {
    static uint8_t c = 0;
    
    uint8_t current_unit = (msg.buf[1] >> 6) & 0x01;

    int32_t tractive_current_raw =
        (int32_t)((uint32_t)msg.buf[5] |
                 ((uint32_t)msg.buf[4] << 8) |
                 ((uint32_t)msg.buf[3] << 16) |
                 ((uint32_t)msg.buf[2] << 24));

    // current_unit 0 = mA, 1 = uA
    float divisor = (current_unit == 0) ? 1000.0f : 1000000.0f;

    if (++c >= 50) {
        c = 0;
        Serial2.print("tractive_current: ");
        Serial2.println(tractive_current_raw / divisor);
    }
}

// for debugging

void telemetry_can::print(const CAN_message_t &msg) {
    Serial.print("MB: ");
    Serial.print(msg.mb);
    Serial.print(" Length: ");
    Serial.print(msg.len);
    Serial.print(" ID 0x");
    Serial.print(msg.id, HEX);
    Serial.print(" Data ");

    for (uint8_t i = 0; i < msg.len; i++) {
        uint8_t b = msg.buf[i];

        if (b < 0x10) {
            Serial.print('0');
        }

        Serial.print(b, HEX);
        Serial.print(' ');
    }
    Serial.println();
}

void telemetry_can::mailboxStatus() {
    can1_.mailboxStatus();
}
