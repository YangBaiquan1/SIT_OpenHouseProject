#include "config.h"
#include "sensors.h"
#include "system_state.h"

// --- SHT10 Static Helpers (Internal) ---
static void sht10_data_high(void) { SHT10_DIR &= ~SHT10_DATA_PIN; SHT10_OUT |= SHT10_DATA_PIN; }
static void sht10_data_low(void)  { SHT10_DIR |= SHT10_DATA_PIN;  SHT10_OUT &= ~SHT10_DATA_PIN; }
static void sht10_clk_high(void)  { SHT10_OUT |= SHT10_CLK_PIN;   SHT10_DELAY(); }
static void sht10_clk_low(void)   { SHT10_OUT &= ~SHT10_CLK_PIN;  SHT10_DELAY(); }

static void sht10_transmission_start(void) {
    sht10_data_high(); sht10_clk_high(); SHT10_DELAY();
    sht10_data_low();  SHT10_DELAY();
    sht10_clk_low();   SHT10_DELAY();
    sht10_clk_high();  SHT10_DELAY();
    sht10_data_high(); SHT10_DELAY();
    sht10_clk_low();   SHT10_DELAY();
}

static void sht10_send_byte(unsigned char byte) {
    unsigned char i;
    for (i = 0; i < 8; i++) {
        if (byte & 0x80) sht10_data_high(); else sht10_data_low();
        byte <<= 1;
        sht10_clk_high(); sht10_clk_low();
    }
    sht10_data_high(); sht10_clk_high(); sht10_clk_low();
}

static unsigned char sht10_read_byte(unsigned char ack) {
    unsigned char i, val = 0;
    sht10_data_high();
    for (i = 0; i < 8; i++) {
        val <<= 1;
        sht10_clk_high();
        if (SHT10_IN & SHT10_DATA_PIN) val |= 1;
        sht10_clk_low();
    }
    if (ack) sht10_data_low(); else sht10_data_high();
    sht10_clk_high(); sht10_clk_low(); sht10_data_high();
    return val;
}

static unsigned int sht10_read_raw(unsigned char cmd) {
    unsigned char msb, lsb;
    sht10_transmission_start();
    sht10_send_byte(cmd);
    sht10_data_high();
    
    unsigned long start = millis();
    while ((SHT10_IN & SHT10_DATA_PIN) && (millis() - start < SHT10_MEAS_TIMEOUT_MS));
    
    msb = sht10_read_byte(1);
    lsb = sht10_read_byte(0);
    return ((unsigned int)msb << 8) | lsb;
}

// --- Public Functions ---
void init_sensors(void) {
    // SHT10
    SHT10_DIR |= SHT10_CLK_PIN; SHT10_OUT &= ~SHT10_CLK_PIN;
    SHT10_DIR |= SHT10_DATA_PIN; SHT10_OUT |= SHT10_DATA_PIN; SHT10_REN |= SHT10_DATA_PIN;

    // ADC
    ADC12CTL0 = ADC12SHT0_8 | ADC12ON | ADC12MSC; 
    ADC12CTL1 = ADC12SHP | ADC12CONSEQ_1;
    ADC12MCTL0 = ADC12SREF_0 | ADC12INCH_0; // Soil
    ADC12MCTL1 = ADC12SREF_0 | ADC12INCH_1 | ADC12EOS; // Light
    ADC12CTL0 |= ADC12ENC;
}

void read_all_sensors(void) {
    // 1. ADC
    ADC12CTL0 |= ADC12SC;
    while (!(ADC12IFG & BIT1));
    
    unsigned int soil_raw = ADC12MEM0;
    unsigned int light_raw = ADC12MEM1;
    
    // Soil Calc
    if (soil_raw >= SOIL_DRY_ADC) g_soil_pct = 0;
    else if (soil_raw <= SOIL_WET_ADC) g_soil_pct = 100;
    else {
        unsigned long span = SOIL_DRY_ADC - SOIL_WET_ADC;
        unsigned long pos = SOIL_DRY_ADC - soil_raw;
        g_soil_pct = (unsigned char)((pos * 100UL) / span);
    }
    if (g_soil_pct > 100) g_soil_pct = 100;

    // Light Calc (Simplified)
    if (light_raw <= LDR_CAL_DARK_RAW) g_light_pct = 0;
    else if (light_raw >= LDR_CAL_BRIGHT_RAW) g_light_pct = 100;
    else {
        unsigned int span = LDR_CAL_BRIGHT_RAW - LDR_CAL_DARK_RAW;
        g_light_pct = (unsigned char)(((light_raw - LDR_CAL_DARK_RAW) * 100U) / span);
    }

    // 2. SHT10
    unsigned int raw_t = sht10_read_raw(0x03); // Temp
    g_temp_c = 0.01f * (float)raw_t - 39.7f;
    
    unsigned int raw_h = sht10_read_raw(0x05); // Humidity
    float so = (float)raw_h;
    float rh_lin = -2.0468f + 0.0367f * so - 0.0000015955f * so * so;
    g_humidity = rh_lin + (g_temp_c - 25.0f) * (0.01f + 0.00008f * so);
    if(g_humidity > 100) g_humidity = 100;
    if(g_humidity < 0) g_humidity = 0;
}