#ifndef KERNEL_KEYBOARD_SIGNAL_HANDLERS_H_
#define KERNEL_KEYBOARD_SIGNAL_HANDLERS_H_

#include <signal.h>
#include <unistd.h>
#include <commons/log.h>
#include <stdio.h>


int setup_signal_handlers(t_log *logger);
void wait_for_exit_signal(void);

#endif /* KERNEL_KEYBOARD_SIGNAL_HANDLERS_H_ */