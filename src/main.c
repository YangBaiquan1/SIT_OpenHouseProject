#include "config.h"
#include "system_state.h"
#include "actuators.h"
#include "sensors.h"
#include "telemetry.h"

// --- Global Variable Definitions (Allocation) ---
volatile float g_temp_c = 0.0f;
volatile float g_humidity = 0.0f;
volatile unsigned char g_soil_pct = 0;
volatile unsigned char g_light_pct = 0;

volatile unsigned char g_heater_on = 0;
volatile unsigned char g_fan1_on = 0;
volatile unsigned char g_fan2_on = 0;
volatile unsigned char g_pump_on = 0;

volatile float g_temp_setpoint = 25.0f;
volatile unsigned char g_moisture_setpoint = 50;
volatile unsigned char g_manual_fan = 0;
volatile unsigned char g_manual_heater = 0;
volatile unsigned char g_manual_pump = 0;
volatile system_mode_t g_mode = MODE_ACTIVE;

volatile unsigned long g_millis = 0;
volatile unsigned char g_tick_flag = 0;

// Expose millis
unsigned long millis(void) {
    unsigned long m;
    __disable_interrupt();
    m = g_millis;
    __enable_interrupt();
    return m;
}

int main(void) {
    WDTCTL = WDTPW | WDTHOLD; 

    // --- Init ---
    init_actuators();
    init_sensors();
    init_telemetry();

    // Timer Setup
    TA0CTL = TASSEL_1 | ID_3 | MC_1 | TACLR;
    TA0CCR0 = 409; 
    TA0CCTL0 = CCIE;

    __enable_interrupt();

    unsigned int sensor_counter = 0;
    unsigned int status_counter = 0;

    while (1) {
        if (g_tick_flag) {
            g_tick_flag = 0;
            sensor_counter++;
            status_counter++;

            // 1. Logic Loop (Every 1s approx)
            if (sensor_counter >= 10) {
                sensor_counter = 0;
                read_all_sensors();

                // Heater Logic
                if (!g_manual_heater) {
                    if (!g_heater_on && g_temp_c <= g_temp_setpoint) set_heater(1);
                    else if (g_heater_on && g_temp_c >= (g_temp_setpoint + 0.2f)) set_heater(0);
                }

                // Fan Logic
                if (!g_manual_fan) {
                    if (!g_fan1_on && g_temp_c >= (g_temp_setpoint + 0.5f)) set_fans(1, 1);
                    else if (g_fan1_on && g_temp_c <= g_temp_setpoint) set_fans(0, 0);
                }

                // Pump Logic
                if (!g_manual_pump) {
                    if (g_soil_pct < (g_moisture_setpoint - 10)) set_pump(1);
                    else if (g_soil_pct > g_moisture_setpoint) set_pump(0);
                }
            }

            // 2. Status Loop
            if (status_counter >= 10) {
                status_counter = 0;
                uart_send_status();
            }
        }

        // 3. Command Loop
        if (g_esp_rx_line_ready) {
            process_esp_command();
            g_esp_rx_line_ready = 0;
        }

        __bis_SR_register(LPM1_bits + GIE);
    }
}

#pragma vector = TIMER0_A0_VECTOR
__interrupt void TIMER0_A0_ISR(void) {
    g_millis += TICK_MS;
    g_tick_flag = 1;
    __bic_SR_register_on_exit(LPM1_bits);
}