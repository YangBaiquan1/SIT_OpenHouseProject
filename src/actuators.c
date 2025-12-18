#include "config.h"
#include "actuators.h"
#include "system_state.h"

void init_actuators(void) {
    // Configure Pump
    RELAY_PUMP_DIR |= RELAY_PUMP_PIN;
    RELAY_PUMP_OUT &= ~RELAY_PUMP_PIN;

    // Configure Fans
    FAN1_DIR |= FAN1_PIN;
    FAN1_OUT &= ~FAN1_PIN;
    FAN2_DIR |= FAN2_PIN;
    FAN2_OUT &= ~FAN2_PIN;

    // Configure Heater
    HEATER_DIR |= HEATER_PIN;
    HEATER_OUT &= ~HEATER_PIN;
}

void set_pump(unsigned char state) {
    g_pump_on = state;
    if (state) RELAY_PUMP_OUT |= RELAY_PUMP_PIN;
    else       RELAY_PUMP_OUT &= ~RELAY_PUMP_PIN;
}

void set_fans(unsigned char f1_state, unsigned char f2_state) {
    g_fan1_on = f1_state;
    g_fan2_on = f2_state;

    if (f1_state) FAN1_OUT |= FAN1_PIN; else FAN1_OUT &= ~FAN1_PIN;
    if (f2_state) FAN2_OUT |= FAN2_PIN; else FAN2_OUT &= ~FAN2_PIN;
}

void set_heater(unsigned char state) {
    g_heater_on = state;
    if (state) HEATER_OUT |= HEATER_PIN; else HEATER_OUT &= ~HEATER_PIN;
}