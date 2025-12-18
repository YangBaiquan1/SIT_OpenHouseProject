#ifndef TELEMETRY_H_
#define TELEMETRY_H_

void init_telemetry(void);
void uart_send_status(void);
void process_esp_command(void);

#endif /* TELEMETRY_H_ */