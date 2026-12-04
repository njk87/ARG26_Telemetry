#pragma once

#include <Arduino.h>
#include <FlexCAN_T4.h>
#include "config.h"

struct CanRxFrame {
    CAN_message_t msg{};
    uint32_t t_us = 0;
};

class telemetry_can {
public:
    void initialize(uint32_t baud);
    void service();
    bool pop(CanRxFrame &popped);

    void parse(const CAN_message_t &msg);
    void print(const CAN_message_t &msg);
    void mailboxStatus();

private:
    static void OnMailboxRX(const CAN_message_t &msg);
    void receivePush(const CAN_message_t &msg);

    void parsePosition(const CAN_message_t &msg);
    void parseVelocity(const CAN_message_t &msg);
    void parseAcceleration(const CAN_message_t &msg);
    void parseState(const CAN_message_t &msg);
    void parseBMS(const CAN_message_t &msg);

    void parseFrActual1(const CAN_message_t &msg);
    void parseFlActual1(const CAN_message_t &msg);
    void parseRrActual1(const CAN_message_t &msg);
    void parseRlActual1(const CAN_message_t &msg);

    void parseFrActual2(const CAN_message_t &msg);
    void parseFlActual2(const CAN_message_t &msg);
    void parseRrActual2(const CAN_message_t &msg);
    void parseRlActual2(const CAN_message_t &msg);

    void parseFrSetpoints1(const CAN_message_t &msg);
    void parseFlSetpoints1(const CAN_message_t &msg);
    void parseRrSetpoints1(const CAN_message_t &msg);
    void parseRlSetpoints1(const CAN_message_t &msg);

    void parseCurrentSensorCurrent(const CAN_message_t &msg);

    static telemetry_can *instance_;

    FlexCAN_T4<CAN1, RX_SIZE_256, TX_SIZE_16> can1_{};
    volatile uint16_t ring_head_ = 0;
    volatile uint16_t ring_tail_ = 0;
    CanRxFrame ring_queue_[QUEUE_DEPTH]{};
};

extern telemetry_can g_can;
