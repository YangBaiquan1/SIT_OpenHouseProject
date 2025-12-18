#ifndef CONFIG_H_
#define CONFIG_H_
#include <msp430.h>

// --- Actuator Pins ---
#define RELAY_PUMP_DIR      P2DIR
#define RELAY_PUMP_OUT      P2OUT
#define RELAY_PUMP_PIN      BIT4

#define FAN1_DIR            P3DIR
#define FAN1_OUT            P3OUT
#define FAN1_PIN            BIT5

#define FAN2_DIR            P3DIR
#define FAN2_OUT            P3OUT
#define FAN2_PIN            BIT6

#define HEATER_DIR          P3DIR
#define HEATER_OUT          P3OUT
#define HEATER_PIN          BIT7

// --- Sensor Pins ---
#define SHT10_DIR           P1DIR
#define SHT10_OUT           P1OUT
#define SHT10_IN            P1IN
#define SHT10_REN           P1REN
#define SHT10_DATA_PIN      BIT5
#define SHT10_CLK_PIN       BIT6

// --- ADC Settings ---
#define SOIL_DRY_ADC        3600
#define SOIL_WET_ADC        850
#define ADC_VREF_V          5.0f
#define ADC_FULL_SCALE      4095.0f
#define LDR_RFIX_OHMS       15000.0f
#define LDR_CAL_DARK_RAW    300
#define LDR_CAL_BRIGHT_RAW  3500

// --- Timing ---
#define TICK_MS                 100
#define SHT10_DELAY()           __delay_cycles(100)
#define SHT10_MEAS_TIMEOUT_MS   10000UL

#endif /* CONFIG_H_ */