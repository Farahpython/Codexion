#ifndef CODEXION_H
#define CODEXION_H

int init_scheduler(t_scheduler *scheduler, int total_coders);
int init_dongles(t_dongle **dongles, int total_coders);
int init_and_allocate_coder(t_coder **coders, int total_coders);
void free_all(t_coder **coders, t_simulation *simulation, t_scheduler *scheduler, int total_coders);
void *take_dongle(void *arg);

#endif