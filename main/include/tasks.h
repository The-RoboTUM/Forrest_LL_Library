#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <stdint.h>
#include <stdatomic.h>

#define COLOR_RED     "\033[0;31m"
#define COLOR_GREEN   "\033[0;32m"
#define COLOR_YELLOW  "\033[0;33m"
#define COLOR_BLUE    "\033[0;34m"
#define COLOR_MAGENTA "\033[0;35m"
#define COLOR_CYAN    "\033[0;36m"
#define COLOR_RESET   "\033[0m"

#define STATS_VARS

#ifdef STATS_VARS
    extern int64_t ecat_cs_cb_start ;
    extern int64_t ecat_cs_cb_duration ;
#endif

extern SemaphoreHandle_t ll_semaphore;
extern bool imu_stats;
extern bool ethercat_stats;


void imu_task(void * params);
void etherCat_task(void * params);

void led_init();
void led_task(void * params);



extern _Atomic uint32_t led_period;


