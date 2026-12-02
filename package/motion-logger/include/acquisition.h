#ifndef ACQUISITION_H
#define ACQUISITION_H

#define BUFFER_SIZE 256
#define GPS_DEV "/dev/ttyS0"
#define GPS_BAUD B9600

void *main_acquisition_thread(void *arg);
void *gps_acquisition_thread(void *arg);

#endif
