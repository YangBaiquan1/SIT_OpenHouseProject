#include "config.h"
#include "telemetry.h"
#include "system_state.h"
#include "actuators.h"
#include <string.h>

#define ESP_RX_BUF_SIZE 64
volatile char g_esp_rx_buf[ESP_RX_BUF_SIZE];
volatile unsigned char g_esp_rx_idx = 0;
volatile unsigned char g_esp_rx_line_ready = 0;

void init_telemetry(void) {
    P3SEL |= BIT3 | BIT4;
    P3DIR &= ~BIT4; P3DIR |= BIT3;
    P3REN |= BIT4; P3OUT |= BIT4;

    UCA0CTL1 |= UCSWRST;
    UCA0CTL1 = UCSSEL_2 | UCSWRST;
    UCA0BR0 = 109; // 9600 Baud
    UCA0BR1 = 0;
    UCA0MCTL = UCBRS_2;
    UCA0CTL1 &= ~UCSWRST;
    UCA0IE |= UCRXIE;
}

void uart_tx_char(char c) {
    while (!(UCA0IFG & UCTXIFG));
    UCA0TXBUF = c;
}

void uart_print(const char *str) {
    while (*str) uart_tx_char(*str++);
}

void u16_to_str(unsigned int value, char *buf) {
    char tmp[5];
    int i = 0;
    if (value == 0) { buf[0] = '0'; buf[1] = '\0'; return; }
    while (value > 0 && i < 5) {
        tmp[i++] = '0' + (value % 10);
        value /= 10;
    }
    int j = 0;
    while (i > 0) { buf[j++] = tmp[--i]; }
    buf[j] = '\0';
}

void float_to_str(float value, char *buf) {
    int v = (int)(value * 10.0f);
    int neg = 0;
    if (v < 0) { neg = 1; v = -v; }
    int dec = v % 10;
    int n   = v / 10;
    char tmp[5];
    int i = 0;
    if (n == 0) { tmp[i++] = '0'; } else {
        while (n > 0 && i < 5) {
            tmp[i++] = '0' + (n % 10);
            n /= 10;
        }
    }
    int pos = 0;
    if (neg) { buf[pos++] = '-'; }
    while (i > 0) { buf[pos++] = tmp[--i]; }
    buf[pos++] = '.';
    buf[pos++] = '0' + dec;
    buf[pos]   = '\0';
}

void uart_send_status(void) {
    char buf[8];
    char fbuf[8];

    uart_print("S;");
    uart_print("T="); float_to_str(g_temp_c, fbuf); uart_print(fbuf);
    uart_print(";H="); float_to_str(g_humidity, fbuf); uart_print(fbuf);
    uart_print(";M="); u16_to_str(g_soil_pct, buf); uart_print(buf);
    uart_print(";L="); u16_to_str(g_light_pct, buf); uart_print(buf);
    
    uart_print(";F=");
    unsigned int fan_any = (g_fan1_on || g_fan2_on) ? 1 : 0;
    u16_to_str(fan_any, buf); uart_print(buf);

    uart_print(";R="); u16_to_str(g_heater_on, buf); uart_print(buf);
    uart_print(";P="); u16_to_str(g_pump_on, buf); uart_print(buf);
    uart_print(";TS="); float_to_str(g_temp_setpoint, fbuf); uart_print(fbuf);
    uart_print(";MS="); u16_to_str(g_moisture_setpoint, buf); uart_print(buf);
    
    uart_print(";MODE=");
    if (g_manual_fan || g_manual_heater || g_manual_pump) uart_print("MAN");
    else uart_print("AUTO");
    
    uart_print(";LPM=");
    u16_to_str((g_mode == MODE_SLEEP) ? 1 : 0, buf); uart_print(buf);
    uart_print("\r\n");
}

void process_esp_command(void) {
    char line[ESP_RX_BUF_SIZE];
    strcpy(line, (char*)g_esp_rx_buf);

    char device;
    const char *colon, *bang, *p;
    int value;

    if (line[0] == '\0') return;
    device = line[0];
    colon = strchr(line, ':');
    bang  = strchr(line, '!');
    if (!colon || !bang || bang <= (colon + 1)) return;

    value = 0;
    for (p = colon + 1; p < bang; ++p) {
        if (*p < '0' || *p > '9') continue;
        value = value * 10 + (*p - '0');
    }

    switch (device) {
    case 'F':
        g_manual_fan = 1;
        set_fans((value != 0), (value != 0));
        break;
    case 'R':
        g_manual_heater = 1;
        set_heater(value != 0);
        break;
    case 'P':
        g_manual_pump = 1;
        set_pump(value != 0);
        break;
    case 'T':
        g_temp_setpoint = (float)value;
        g_manual_fan = 0; g_manual_heater = 0; g_manual_pump = 0;
        break;
    case 'M':
        if (value < 0) value = 0; 
        if (value > 100) value = 100;
        g_moisture_setpoint = (unsigned char)value;
        g_manual_fan = 0; g_manual_heater = 0; g_manual_pump = 0;
        break;
    }
}

#pragma vector=USCI_A0_VECTOR
__interrupt void USCI_A0_ISR(void) {
    switch (UCA0IV) {
    case 2: { // RX Data
        char c = UCA0RXBUF;
        if (c == '\r' || c == '\n') {
            if (g_esp_rx_idx > 0) {
                g_esp_rx_buf[g_esp_rx_idx] = '\0';
                g_esp_rx_line_ready = 1;
                g_esp_rx_idx = 0;
                __bic_SR_register_on_exit(LPM1_bits);
            }
        } else {
            if (g_esp_rx_idx < (ESP_RX_BUF_SIZE - 1)) {
                g_esp_rx_buf[g_esp_rx_idx++] = c;
            }
        }
        break;
    }
    }
}