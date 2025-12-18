#ifndef SENSORS_H_
#define SENSORS_H_

void init_sensors(void);
void read_all_sensors(void);
unsigned long millis(void); // Helper needed for SHT10 timeout

#endif /* SENSORS_H_ */