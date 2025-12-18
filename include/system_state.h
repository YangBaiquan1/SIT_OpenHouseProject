#ifndef SYSTEM_STATE_H_
#define SYSTEM_STATE_H_

// Sensor Readings
extern volatile float g_temp_c;
extern volatile float g_humidity;
extern volatile unsigned char g_soil_pct;
extern volatile unsigned char g_light_pct;

// Actuator States (0 = OFF, 1 = ON)
extern volatile unsigned char g_heater_on;
extern volatile unsigned char g_fan1_on;
extern volatile unsigned char g_fan2_on;
extern volatile unsigned char g_pump_on;

// Control Setpoints & Manual Overrides
extern volatile float g_temp_setpoint;
extern volatile unsigned char g_moisture_setpoint;
extern volatile unsigned char g_manual_fan;
extern volatile unsigned char g_manual_heater;
extern volatile unsigned char g_manual_pump;

// System Modes
typedef enum { MODE_ACTIVE = 0, MODE_SLEEP = 1 } system_mode_t;
extern volatile system_mode_t g_mode;

// UART Flags
extern volatile unsigned char g_esp_rx_line_ready;

#endif /* SYSTEM_STATE_H_ */