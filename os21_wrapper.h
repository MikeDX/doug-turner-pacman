/*
 * OS21/OSPlus to SDL2 Wrapper Header
 * This allows the original pacman.c to be used with minimal changes
 */

#ifndef OS21_WRAPPER_H
#define OS21_WRAPPER_H

#include <SDL.h>
#include <stdint.h>
#include <stdio.h>

// Type mappings
typedef SDL_sem* semaphore_t;
typedef SDL_Thread* task_t;
typedef void* osplus_timer_t; // Pointer to timer_data struct
typedef uint32_t osclock_t;
typedef struct {
    uint32_t bits;
    SDL_sem *sem;  // Semaphore for waiting threads
} event_group_t;
typedef struct {
    void *queue;
} message_queue_t;
typedef void* device_handle_t; // Placeholder for audio device

// Constants
#define TIMEOUT_INFINITY -1
#define TIMEOUT_IMMEDIATE 0
#define OS21_MAX_USER_PRIORITY 100
#define osplus_timer_flags_one_shot 0
#define event_auto_clear 0
#define SCC_OSPLUS_NONCACHED_MEM_POOL_SIZE (1024*1024)
#define OSPLUS_UNCACHED_ADDR(addr) (addr)

// Semaphore functions
semaphore_t semaphore_create_fifo(int initial_value);
int semaphore_wait_timeout(semaphore_t sem, int timeout);
void semaphore_post(semaphore_t sem);

// Task functions  
task_t task_create(void (*func)(void *), void *arg, int stack_size, int priority, const char *name, int flags);
void task_delay(int ticks);
void task_lock(void);
void task_unlock(void);
void task_priority_set(task_t task, int priority);

// Timer functions
osplus_timer_t osplus_timer_create(void (*callback)(osplus_timer_t *, void *), void *data, int flags, int period);
void osplus_timer_period_set(osplus_timer_t timer, int period);
void osplus_timer_start(osplus_timer_t timer);
void osplus_timer_stop(osplus_timer_t timer);

// Time functions
osclock_t time_now(void);
osclock_t time_plus(osclock_t base, osclock_t offset);
int time_ticks_per_sec(void);
int time_after(osclock_t now, osclock_t then);

// Event group functions
event_group_t* event_group_create(int flags);
void event_post(event_group_t *group, uint32_t bits);

// Message queue functions
message_queue_t* message_create_queue(int msg_size, int queue_size);
void* message_claim_timeout(message_queue_t *queue, int timeout);
void* message_receive_timeout(message_queue_t *queue, int timeout);
void message_send(message_queue_t *queue, void *msg);
void message_release(message_queue_t *queue, void *msg);

// Graphics wrapper
void gamma_set_display(void);
void wait_for_vbi(void);

// Cache functions (no-ops for SDL2)
void cache_flush_data(void *addr, int size);
void cache_purge_data_all(void);

// Wrapper initialization
void os21_wrapper_init(void);
void os21_wrapper_cleanup(void);

// Kernel functions
void kernel_initialize(void *arg);
void kernel_start(void);

// USB/Input stubs
int USBLINK_Initialize(void *uncached, int size);
void* osplus_cache_safe_allocate(void *pool, int size);
void osplus_uncached_register(void *addr, int size);

// Device I/O functions
int device_ioctl(device_handle_t *dev, int cmd, void *arg);
device_handle_t* device_open_timeout(const char *path, int flags, int timeout);
void device_close(device_handle_t *dev);

// IOCTL constants (stubs - input handled by SDL2)
#define OSPLUS_IOCTL_JOYSTICK_GET_BTN_BITMAP 0
#define OSPLUS_IOCTL_JOYSTICK_GET_X 1
#define OSPLUS_IOCTL_JOYSTICK_GET_Y 2
#define OSPLUS_IOCTL_KEYBOARD_COUNT 3
#define OSPLUS_IOCTL_KEYBOARD_GET_RAW 4

// Device open flags
#define OSPLUS_O_RDWR 0

// Input types
typedef struct {
    int ascii;
    int key;
    int state;
} osplus_raw_key_t;

// SDL2 graphics functions (implemented in wrapper)
void sdl2_set_display(void);
void sdl2_wait_for_vbi(void);

// Missing functions that need to be implemented
int event_wait_any(event_group_t *group, uint32_t mask, uint32_t *bits, int timeout);
int device_write(device_handle_t *dev, void *buf, int size);
device_handle_t* device_open(const char *path, int flags);
char* osplus_strdup(const char *s);
void draw_lives_and_bonus(void);
void draw_bonus(void);
void setup_level(void);
void add_score(int points);

// Input task (implemented in pacman.c, SDL events polled on main thread)

// Audio task stubs (declared in pacman.h)
void audio_task(void *p);
void voice_task(void *p);

#endif // OS21_WRAPPER_H

