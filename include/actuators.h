#ifndef ACTUATORS_H_
#define ACTUATORS_H_

void init_actuators(void);
void set_pump(unsigned char state);
void set_fans(unsigned char f1_state, unsigned char f2_state);
void set_heater(unsigned char state);

#endif /* ACTUATORS_H_ */