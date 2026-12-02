#ifndef THREADS_H_
#define THREADS_H_

void thread_vessel_master(void *params);

void thread_vessel_slave(void *params);

void thread_spaceship(void *params);

void thread_bullet(void *params);

void thread_data_transmission(void *params);

void thread_trace_transmission(void *params);


#endif /* THREADS_H_ */
