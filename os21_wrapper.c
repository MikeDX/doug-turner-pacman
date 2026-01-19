/*
 * OS21/OSPlus to SDL2 Wrapper Implementation
 * Allows original pacman.c to run with SDL2
 */

#include "os21_wrapper.h"
#include "pacman.h"  // For screen_t and XRES/YRES
#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Direction constants (matching pacman.c usage)
// These are used as: NEUTRAL=0, UP=1, RIGHT=2, DOWN=3, LEFT=4
#define NEUTRAL 0
#define UP 1
#define RIGHT 2
#define DOWN 3
#define LEFT 4

// Forward declarations
extern screen_t screen;
extern semaphore_t sync_sem;

// Global input state (shared between input_task and device_ioctl)
static SDL_mutex *input_mutex = NULL;
static int joy_x = 128, joy_y = 128; // Centered joystick position
static int joy_btn_state = 0;
static int keyboard_count = 0;
static osplus_raw_key_t keyboard_key = {0, 0, 0};
static volatile int quit_requested = 0;

// Global mutex for task_lock/unlock
static SDL_mutex *task_mutex = NULL;

// Initialize wrapper system
void os21_wrapper_init(void) {
    task_mutex = SDL_CreateMutex();
    if (!task_mutex) {
        fprintf(stderr, "Failed to create task mutex: %s\n", SDL_GetError());
    }
    
    // Initialize input mutex early so input_task can use it
    input_mutex = SDL_CreateMutex();
    if (!input_mutex) {
        fprintf(stderr, "Failed to create input mutex: %s\n", SDL_GetError());
    }
}

// Cleanup wrapper system
void os21_wrapper_cleanup(void) {
    if (task_mutex) {
        SDL_DestroyMutex(task_mutex);
        task_mutex = NULL;
    }
}

// Semaphore functions
semaphore_t semaphore_create_fifo(int initial_value) {
    return SDL_CreateSemaphore(initial_value);
}

int semaphore_wait_timeout(semaphore_t sem, int timeout) {
    if (timeout == TIMEOUT_INFINITY) {
        return SDL_SemWait(sem);
    } else if (timeout == TIMEOUT_IMMEDIATE) {
        return SDL_SemTryWait(sem);
    } else {
        return SDL_SemWaitTimeout(sem, timeout);
    }
}

void semaphore_post(semaphore_t sem) {
    SDL_SemPost(sem);
}

// Task functions
struct task_wrapper {
    void (*func)(void *);
    void *arg;
};

static int task_wrapper_func(void *data) {
    struct task_wrapper *wrapper = (struct task_wrapper *)data;
    if (!wrapper) return 0;
    
    wrapper->func(wrapper->arg);
    free(wrapper);
    return 0;
}

task_t task_create(void (*func)(void *), void *arg, int stack_size, int priority, const char *name, int flags) {
    (void)stack_size; // SDL doesn't use explicit stack size
    (void)priority;   // SDL doesn't use explicit priority
    (void)flags;      // Ignore flags for now
    
    struct task_wrapper *wrapper = malloc(sizeof(struct task_wrapper));
    
    if (!wrapper) return NULL;
    
    wrapper->func = func;
    wrapper->arg = arg;
    
    return SDL_CreateThread(task_wrapper_func, name, wrapper);
}

void task_delay(int ticks) {
    // Convert ticks to milliseconds (assuming 1000 ticks per second)
    int ms = (ticks * 1000) / time_ticks_per_sec();
    SDL_Delay(ms);
}

void task_lock(void) {
    if (task_mutex) {
        SDL_LockMutex(task_mutex);
    }
}

void task_unlock(void) {
    if (task_mutex) {
        SDL_UnlockMutex(task_mutex);
    }
}

// Timer functions
struct timer_data {
    void (*callback)(osplus_timer_t *, void *);
    void *data;
    SDL_TimerID timer_id;
};

static Uint32 timer_callback_wrapper(Uint32 interval, void *param) {
    struct timer_data *td = (struct timer_data *)param;
    if (td && td->callback) {
        td->callback((osplus_timer_t *)td, td->data);
    }
    return interval;
}

osplus_timer_t osplus_timer_create(void (*callback)(osplus_timer_t *, void *), void *data, int flags, int period) {
    (void)flags; // Ignore flags for now
    
    struct timer_data *td = malloc(sizeof(struct timer_data));
    if (!td) return (osplus_timer_t)NULL;
    
    td->callback = callback;
    td->data = data;
    td->timer_id = SDL_AddTimer(period, timer_callback_wrapper, td);
    
    if (td->timer_id == 0) {
        free(td);
        return (osplus_timer_t)NULL;
    }
    
    return (osplus_timer_t)td;
}

void osplus_timer_period_set(osplus_timer_t timer, int period) {
    // SDL timers can't change period, need to recreate
    // For now, just store the period (would need to track this)
    (void)timer;
    (void)period;
}

void osplus_timer_start(osplus_timer_t timer) {
    // SDL timers start automatically, this is a no-op
    (void)timer;
}

void osplus_timer_stop(osplus_timer_t timer) {
    struct timer_data *td = (struct timer_data *)timer;
    if (td && td->timer_id) {
        SDL_RemoveTimer(td->timer_id);
        td->timer_id = 0;
    }
}

// Time functions
osclock_t time_now(void) {
    return SDL_GetTicks();
}

osclock_t time_plus(osclock_t base, osclock_t offset) {
    return base + offset;
}

int time_ticks_per_sec(void) {
    return 1000; // SDL uses milliseconds
}

int time_after(osclock_t now, osclock_t then) {
    return now >= then;
}

// Event group functions (simplified - would need full implementation)
static SDL_mutex *event_mutex = NULL;

event_group_t* event_group_create(int flags) {
    (void)flags;
    
    if (!event_mutex) {
        event_mutex = SDL_CreateMutex();
    }
    
    event_group_t *eg = malloc(sizeof(event_group_t));
    if (eg) {
        eg->bits = 0;
        eg->sem = NULL;  // Created on first wait
    }
    return eg;
}

void event_post(event_group_t *group, uint32_t bits) {
    if (group && event_mutex) {
        SDL_LockMutex(event_mutex);
        group->bits |= bits;
        // Signal waiting threads
        if (group->sem) {
            SDL_SemPost(group->sem);
        }
        SDL_UnlockMutex(event_mutex);
    }
}

int event_wait_any(event_group_t *group, uint32_t mask, uint32_t *bits, int timeout) {
    if (!group || !bits || !event_mutex) return -1;
    
    // Create semaphore for this group if needed
    if (!group->sem) {
        group->sem = SDL_CreateSemaphore(0);
        if (!group->sem) return -1;
    }
    
    int result = -1;
    Uint32 start_time = SDL_GetTicks();
    
    while (1) {
        SDL_LockMutex(event_mutex);
        if ((group->bits & mask) != 0) {
            *bits = (group->bits & mask);
            group->bits &= ~mask; // Clear the bits that matched
            SDL_UnlockMutex(event_mutex);
            result = 0;
            break;
        }
        SDL_UnlockMutex(event_mutex);
        
        if (timeout == TIMEOUT_IMMEDIATE) {
            result = -1;
            break;
        }
        
        // Wait on semaphore, then recheck bits
        int sem_result = SDL_SemWaitTimeout(group->sem, (timeout == TIMEOUT_INFINITY) ? -1 : timeout);
        if (sem_result == 0) {
            // Semaphore posted, loop will recheck bits
        } else if (sem_result == SDL_MUTEX_TIMEDOUT) {
            result = -1;
            break;
        } else {
            result = -1;
            break;
        }
        
        if (timeout != TIMEOUT_INFINITY && (int)(SDL_GetTicks() - start_time) >= timeout) {
            result = -1;
            break;
        }
    }
    
    return result;
}

// Message queue implementation using SDL mutexes and semaphores
typedef struct {
    int msg_size;
    int queue_size;
    int head;
    int tail;
    int count;
    void *buffer;
    SDL_mutex *mutex;
    SDL_sem *sem;
} message_queue_data_t;

message_queue_t* message_create_queue(int msg_size, int queue_size) {
    message_queue_t *mq = malloc(sizeof(message_queue_t));
    if (!mq) return NULL;
    
    message_queue_data_t *data = malloc(sizeof(message_queue_data_t));
    if (!data) {
        free(mq);
        return NULL;
    }
    
    data->msg_size = msg_size;
    data->queue_size = queue_size;
    data->head = 0;
    data->tail = 0;
    data->count = 0;
    data->buffer = malloc(msg_size * queue_size);
    data->mutex = SDL_CreateMutex();
    data->sem = SDL_CreateSemaphore(0);
    
    if (!data->buffer || !data->mutex || !data->sem) {
        if (data->buffer) free(data->buffer);
        if (data->mutex) SDL_DestroyMutex(data->mutex);
        if (data->sem) SDL_DestroySemaphore(data->sem);
        free(data);
        free(mq);
        return NULL;
    }
    
    mq->queue = data;
    return mq;
}

void* message_claim_timeout(message_queue_t *queue, int timeout) {
    if (!queue || !queue->queue) return NULL;
    
    message_queue_data_t *data = (message_queue_data_t *)queue->queue;
    
    // Wait for available slot - claim gets a free buffer slot
    if (timeout == TIMEOUT_INFINITY) {
        while (1) {
            SDL_LockMutex(data->mutex);
            if (data->count < data->queue_size) {
                // Find a free slot (simple approach: use tail as next available)
                void *msg = (char *)data->buffer + (data->tail * data->msg_size);
                SDL_UnlockMutex(data->mutex);
                return msg;
            }
            SDL_UnlockMutex(data->mutex);
            SDL_Delay(1); // Yield
        }
    } else if (timeout == TIMEOUT_IMMEDIATE) {
        SDL_LockMutex(data->mutex);
        if (data->count < data->queue_size) {
            // Find a free slot
            void *msg = (char *)data->buffer + (data->tail * data->msg_size);
            SDL_UnlockMutex(data->mutex);
            return msg;
        }
        SDL_UnlockMutex(data->mutex);
        return NULL;
    } else {
        // Timeout not fully implemented - just try immediate
        return message_claim_timeout(queue, TIMEOUT_IMMEDIATE);
    }
}

void* message_receive_timeout(message_queue_t *queue, int timeout) {
    if (!queue || !queue->queue) return NULL;
    
    message_queue_data_t *data = (message_queue_data_t *)queue->queue;
    
    if (timeout == TIMEOUT_IMMEDIATE) {
        SDL_LockMutex(data->mutex);
        if (data->count > 0) {
            void *msg = (char *)data->buffer + (data->head * data->msg_size);
            data->head = (data->head + 1) % data->queue_size;
            data->count--;
            SDL_UnlockMutex(data->mutex);
            return msg;
        }
        SDL_UnlockMutex(data->mutex);
        return NULL;
    } else {
        // Wait for message
        if (SDL_SemWaitTimeout(data->sem, timeout == TIMEOUT_INFINITY ? -1 : timeout) == 0) {
            SDL_LockMutex(data->mutex);
            if (data->count > 0) {
                void *msg = (char *)data->buffer + (data->head * data->msg_size);
                data->head = (data->head + 1) % data->queue_size;
                data->count--;
                SDL_UnlockMutex(data->mutex);
                return msg;
            }
            SDL_UnlockMutex(data->mutex);
        }
        return NULL;
    }
}

void message_send(message_queue_t *queue, void *msg) {
    if (!queue || !queue->queue || !msg) return;
    
    message_queue_data_t *data = (message_queue_data_t *)queue->queue;
    
    SDL_LockMutex(data->mutex);
    if (data->count < data->queue_size) {
        void *dest = (char *)data->buffer + (data->tail * data->msg_size);
        memcpy(dest, msg, data->msg_size);
        data->tail = (data->tail + 1) % data->queue_size;
        data->count++;
        SDL_SemPost(data->sem);
    }
    SDL_UnlockMutex(data->mutex);
}

void message_release(message_queue_t *queue, void *msg) {
    (void)queue;
    (void)msg;
    // In OS21, release returns the message to the pool
    // For simplicity, we don't need to do anything here
    // as the message buffer is reused
}

// Graphics wrapper - SDL2 implementation
static SDL_Window *sdl_window = NULL;
static SDL_Renderer *sdl_renderer = NULL;
static SDL_Texture *sdl_texture = NULL;
static SDL_TimerID vsync_timer = 0;

// VSYNC callback
static Uint32 vsync_timer_callback(Uint32 interval, void *param) {
    (void)interval;
    (void)param;
    extern semaphore_t sync_sem;
    if (sync_sem) {
        SDL_SemPost(sync_sem);
    }
    return interval;
}

void sdl2_set_display(void) {
    // Initialize SDL2
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_EVENTS) < 0) {
        fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        exit(1);
    }
    
    // Create window - use actual XRES/YRES from pacman.h
    sdl_window = SDL_CreateWindow("Pacman",
                                  SDL_WINDOWPOS_UNDEFINED,
                                  SDL_WINDOWPOS_UNDEFINED,
                                  XRES, YRES,
                                  SDL_WINDOW_SHOWN);
    if (!sdl_window) {
        fprintf(stderr, "Window creation failed: %s\n", SDL_GetError());
        exit(1);
    }
    
    // Make sure window is shown and raised
    SDL_ShowWindow(sdl_window);
    SDL_RaiseWindow(sdl_window);
    
    // Create renderer
    sdl_renderer = SDL_CreateRenderer(sdl_window, -1, 
                                      SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!sdl_renderer) {
        fprintf(stderr, "Renderer creation failed: %s\n", SDL_GetError());
        exit(1);
    }
    
    // Set logical size to match actual resolution (prevents scaling artifacts)
    SDL_RenderSetLogicalSize(sdl_renderer, XRES, YRES);
    
    // Create texture for frame buffer (RGB565 format)
    // Use actual XRES/YRES from pacman.h (720x480)
    sdl_texture = SDL_CreateTexture(sdl_renderer,
                                     SDL_PIXELFORMAT_RGB565,
                                     SDL_TEXTUREACCESS_STREAMING,
                                     XRES, YRES);
    if (!sdl_texture) {
        fprintf(stderr, "Texture creation failed: %s\n", SDL_GetError());
        exit(1);
    }
    
    // Allocate frame buffer
    screen.frame_buffer = (unsigned short *)calloc(XRES * YRES, sizeof(unsigned short));
    if (!screen.frame_buffer) {
        fprintf(stderr, "Frame buffer allocation failed\n");
        exit(1);
    }
    
    // Clear frame buffer to black initially
    memset(screen.frame_buffer, 0, XRES * YRES * sizeof(unsigned short));
    
    // Do an initial render to show the window
    SDL_UpdateTexture(sdl_texture, NULL, screen.frame_buffer, XRES * sizeof(unsigned short));
    SDL_RenderClear(sdl_renderer);
    SDL_RenderCopy(sdl_renderer, sdl_texture, NULL, NULL);
    SDL_RenderPresent(sdl_renderer);
    
    // Setup VSYNC timer (60 FPS)
    vsync_timer = SDL_AddTimer(1000 / 60, vsync_timer_callback, NULL);
    if (!vsync_timer) {
        fprintf(stderr, "VSYNC timer creation failed: %s\n", SDL_GetError());
    }
    
    fprintf(stderr, "SDL2 display initialized - window should be visible\n");
}

void sdl2_wait_for_vbi(void) {
    // Poll SDL events on main thread (required on macOS)
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        // input_mutex should already be initialized in os21_wrapper_init()
        if (!input_mutex) continue;
        
        SDL_LockMutex(input_mutex);
        
        switch (e.type) {
        case SDL_QUIT:
            // Window close - exit application completely
            quit_requested = 1;
            {
                extern int exit_demo;
                exit_demo = 1; // Also exit game
            }
            // Signal to exit main loop
            SDL_UnlockMutex(input_mutex);
            exit(0);
            break;
            
        case SDL_KEYDOWN:
            // Map keys to directions (matching original: a=left, s=right, p=up, l=down)
            switch (e.key.keysym.sym) {
            case SDLK_ESCAPE:
                // Escape key - quit game (exit_demo) but stay in app
                {
                    extern int exit_demo;
                    exit_demo = 1;
                }
                break;
            case SDLK_LEFT:
            case SDLK_a:
                {
                    extern volatile int joy_direction[2];
                    joy_direction[0] = LEFT;
                    joy_direction[1] = NEUTRAL;
                }
                break;
            case SDLK_RIGHT:
            case SDLK_s:
                {
                    extern volatile int joy_direction[2];
                    joy_direction[0] = RIGHT;
                    joy_direction[1] = NEUTRAL;
                }
                break;
            case SDLK_UP:
            case SDLK_p:
                {
                    extern volatile int joy_direction[2];
                    joy_direction[0] = UP;
                    joy_direction[1] = NEUTRAL;
                }
                break;
            case SDLK_DOWN:
            case SDLK_l:
                {
                    extern volatile int joy_direction[2];
                    joy_direction[0] = DOWN;
                    joy_direction[1] = NEUTRAL;
                }
                break;
            default:
                // Any other key is a button press
                {
                    extern volatile int joy_buttons;
                    joy_buttons = 1;
                    keyboard_count = 1;
                    keyboard_key.ascii = (e.key.keysym.sym >= 32 && e.key.keysym.sym < 127) ? e.key.keysym.sym : 0;
                    keyboard_key.key = e.key.keysym.sym;
                    keyboard_key.state = 1;
                }
                break;
            }
            break;
            
        case SDL_KEYUP:
            // Reset direction on key release (only if it was that key)
            if (e.key.keysym.sym == SDLK_LEFT || e.key.keysym.sym == SDLK_a ||
                e.key.keysym.sym == SDLK_RIGHT || e.key.keysym.sym == SDLK_s ||
                e.key.keysym.sym == SDLK_UP || e.key.keysym.sym == SDLK_p ||
                e.key.keysym.sym == SDLK_DOWN || e.key.keysym.sym == SDLK_l) {
                extern volatile int joy_direction[2];
                joy_direction[0] = NEUTRAL;
                joy_direction[1] = NEUTRAL;
            }
            {
                extern volatile int joy_buttons;
                joy_buttons = 0;
            }
            break;
            
        case SDL_JOYAXISMOTION:
            // Joystick axis motion
            if (e.jaxis.axis == 0) { // X axis
                joy_x = 128 + (e.jaxis.value / 256); // Scale to 0-255
            } else if (e.jaxis.axis == 1) { // Y axis
                joy_y = 128 + (e.jaxis.value / 256); // Scale to 0-255
            }
            break;
            
        case SDL_JOYBUTTONDOWN:
            joy_btn_state = 1;
            {
                extern volatile int joy_buttons;
                joy_buttons = 1;
            }
            break;
            
        case SDL_JOYBUTTONUP:
            joy_btn_state = 0;
            {
                extern volatile int joy_buttons;
                joy_buttons = 0;
            }
            break;
        }
        
        SDL_UnlockMutex(input_mutex);
    }
    
    // Update texture from frame buffer
    if (sdl_texture && screen.frame_buffer && sdl_renderer) {
        SDL_UpdateTexture(sdl_texture, NULL, screen.frame_buffer, XRES * sizeof(unsigned short));
        SDL_RenderClear(sdl_renderer);
        // Use integer scaling to maintain pixel-perfect rendering
        SDL_RenderCopy(sdl_renderer, sdl_texture, NULL, NULL);
        SDL_RenderPresent(sdl_renderer);
    }
    
    // Wait for VSYNC semaphore
    if (sync_sem) {
        SDL_SemWait(sync_sem);
    } else {
        SDL_Delay(16); // Fallback: ~60 FPS
    }
}

void gamma_set_display(void) {
    sdl2_set_display();
}

void wait_for_vbi(void) {
    sdl2_wait_for_vbi();
}

// Cache functions (no-ops for SDL2)
void cache_flush_data(void *addr, int size) {
    (void)addr;
    (void)size;
    // No-op on SDL2
}

void cache_purge_data_all(void) {
    // No-op on SDL2
}

// Kernel functions (stubs for SDL2)
void kernel_initialize(void *arg) {
    (void)arg;
    os21_wrapper_init();
}

void kernel_start(void) {
    // SDL2 doesn't need kernel start
}

void task_priority_set(task_t task, int priority) {
    (void)task;
    (void)priority;
    // SDL2 doesn't support thread priorities
}

// USB/Input stubs
int USBLINK_Initialize(void *uncached, int size) {
    (void)uncached;
    (void)size;
    // Input handled by SDL2, return success
    return 0;
}

void* osplus_cache_safe_allocate(void *pool, int size) {
    (void)pool;
    return malloc(size);
}

void osplus_uncached_register(void *addr, int size) {
    (void)addr;
    (void)size;
    // No-op on SDL2
}

// Device I/O implementation (input handled by SDL2)
int device_ioctl(device_handle_t *dev, int cmd, void *arg) {
    (void)dev;
    
    if (!input_mutex) return -1;
    
    SDL_LockMutex(input_mutex);
    
    switch (cmd) {
    case OSPLUS_IOCTL_JOYSTICK_GET_BTN_BITMAP:
        if (arg) {
            *(int *)arg = joy_btn_state;
        }
        SDL_UnlockMutex(input_mutex);
        return 0;
        
    case OSPLUS_IOCTL_JOYSTICK_GET_X:
        if (arg) {
            *(int *)arg = joy_x;
        }
        SDL_UnlockMutex(input_mutex);
        return 0;
        
    case OSPLUS_IOCTL_JOYSTICK_GET_Y:
        if (arg) {
            *(int *)arg = joy_y;
        }
        SDL_UnlockMutex(input_mutex);
        return 0;
        
    case OSPLUS_IOCTL_KEYBOARD_COUNT:
        if (arg) {
            *(int *)arg = keyboard_count;
            keyboard_count = 0; // Consume the key
        }
        SDL_UnlockMutex(input_mutex);
        return 0;
        
    case OSPLUS_IOCTL_KEYBOARD_GET_RAW:
        if (arg && keyboard_count > 0) {
            *(osplus_raw_key_t *)arg = keyboard_key;
            keyboard_count = 0; // Consume the key
        }
        SDL_UnlockMutex(input_mutex);
        return (keyboard_count > 0) ? 0 : -1;
        
    default:
        SDL_UnlockMutex(input_mutex);
        return -1;
    }
}

device_handle_t* device_open_timeout(const char *path, int flags, int timeout) {
    (void)path;
    (void)flags;
    (void)timeout;
    // Input is handled by SDL2, return dummy handle
    // The path determines if it's joystick or keyboard
    static device_handle_t dummy_handle_joystick;
    static device_handle_t dummy_handle_keyboard;
    
    if (strstr(path, "joystick")) {
        return &dummy_handle_joystick;
    } else if (strstr(path, "keyboard")) {
        return &dummy_handle_keyboard;
    }
    return &dummy_handle_keyboard; // Default to keyboard
}

void device_close(device_handle_t *dev) {
    (void)dev;
    // No-op for SDL2
}

// Note: input_task is implemented in pacman.c
// SDL event polling happens on main thread in sdl2_wait_for_vbi()

// SDL2 Audio implementation
#define SAMPLE_HZ 48000
#define CHANNELS 2
#define AUDIO_BUFFER_SIZE (SAMPLE_HZ * CHANNELS * 10) // 10 seconds
#define CHUNK_SIZE (SAMPLE_HZ * CHANNELS * 40 / 1000) // 40ms chunks (3840 samples)

static short audio_buffer[AUDIO_BUFFER_SIZE];
static volatile size_t audio_head = 0;
static SDL_AudioDeviceID audio_device = 0;
static SDL_mutex *audio_mutex = NULL;

// Audio callback - SDL2 calls this when it needs more audio data
void audio_callback(void *userdata, Uint8 *stream, int len) {
    (void)userdata;
    
    int samples_needed = len / sizeof(short);
    short *output = (short *)stream;
    
    if (!audio_mutex) return;
    
    SDL_LockMutex(audio_mutex);
    
    // Copy samples from circular buffer
    for (int i = 0; i < samples_needed; i++) {
        output[i] = audio_buffer[audio_head];
        audio_buffer[audio_head] = 0; // Clear after reading (backfill with silence)
        audio_head = (audio_head + 1) % AUDIO_BUFFER_SIZE;
    }
    
    SDL_UnlockMutex(audio_mutex);
}

// Mix a voice/sound effect into the audio buffer
static void mix_in_voice(int voice) {
    extern audio_data_t audio;
    extern osclock_t time_now(void);
    extern osclock_t time_plus(osclock_t base, osclock_t offset);
    
    if (!audio_mutex || voice < 0 || voice >= 10) return;
    if (!audio.buffers[voice] || audio.buffer_sizes[voice] == 0) return;
    
    SDL_LockMutex(audio_mutex);
    
    unsigned int mixer = audio_head;
    unsigned int i;
    short *samples = audio.buffers[voice];
    
    // Mix new data into buffer (average mixing: (buffer + sample) >> 1)
    // Note: Original samples are stereo (2 channels), so buffer_sizes is already in stereo samples
    // The audio_buffer is also stereo, so we mix directly
    for (i = 0; i < audio.buffer_sizes[voice]; i++) {
        short sample = *samples++;
        audio_buffer[mixer] = (short)(((int)audio_buffer[mixer] + (int)sample) >> 1);
        mixer = (mixer + 1) % AUDIO_BUFFER_SIZE;
    }
    
    // Calculate when this sound will be over
    audio.end_time[voice] = time_plus(time_now(), audio.duration[voice]);
    
    SDL_UnlockMutex(audio_mutex);
}

// Audio task - initializes SDL2 audio
void audio_task(void *p) {
    (void)p;
    
    printf("Audio task running\n");
    
    // Initialize audio mutex
    if (!audio_mutex) {
        audio_mutex = SDL_CreateMutex();
        if (!audio_mutex) {
            fprintf(stderr, "Failed to create audio mutex\n");
            return;
        }
    }
    
    // Initialize SDL audio subsystem
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "SDL audio initialization failed: %s\n", SDL_GetError());
        return;
    }
    
    // Set up audio spec
    SDL_AudioSpec desired, obtained;
    SDL_zero(desired);
    desired.freq = SAMPLE_HZ;
    desired.format = AUDIO_S16SYS; // 16-bit signed samples, system byte order
    desired.channels = CHANNELS;
    desired.samples = 4096; // Buffer size in samples
    desired.callback = audio_callback;
    desired.userdata = NULL;
    
    // Open audio device
    audio_device = SDL_OpenAudioDevice(NULL, 0, &desired, &obtained, 0);
    if (audio_device == 0) {
        fprintf(stderr, "Failed to open audio device: %s\n", SDL_GetError());
        return;
    }
    
    // Clear audio buffer
    memset(audio_buffer, 0, sizeof(audio_buffer));
    
    // Start audio playback
    SDL_PauseAudioDevice(audio_device, 0);
    
    printf("SDL2 audio initialized: %d Hz, %d channels, %d samples\n", 
           obtained.freq, obtained.channels, obtained.samples);
    
    // Keep task alive (audio is handled by callback)
    while (1) {
        SDL_Delay(1000);
    }
}

// Voice task - mixes sound effects when events are posted
void voice_task(void *p) {
    (void)p;
    
    printf("Voice task running\n");
    
    extern event_group_t *voice_events;
    extern audio_data_t audio;
    extern osclock_t time_now(void);
    extern int time_after(osclock_t now, osclock_t then);
    
    if (!voice_events) {
        fprintf(stderr, "voice_events not initialized\n");
        return;
    }
    
    while (1) {
        unsigned int voices;
        int i;
        
        // Wait for voice events
        if (event_wait_any(voice_events, AUDIO_VOICE_MASK, &voices, TIMEOUT_INFINITY) == 0) {
            // Mix in sounds for voices that have events and are ready
            for (i = 0; i < 10; i++) {
                if ((voices & (1 << i)) && time_after(time_now(), audio.end_time[i])) {
                    mix_in_voice(i);
                }
            }
        }
    }
}

