#ifndef __MLOOP_H__
#define __MLOOP_H__

#include <stdint.h>

int main_loop_init(void);
int main_loop(void);
void cpu_periodic_callback(void);

#endif /* __MLOOP_H__ */
