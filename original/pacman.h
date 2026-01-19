#include <os21.h>
#include <os21/st40.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <osplus.h>
#include <osplus/device.h>
#include <osplus/timer.h>
#include <osplus/ioctls/usb.h>
#include <osplus/ioctls/joystick.h>
#include <osplus/ioctls/keyboard.h>
#include <osplus/ioctls/usb/audio.h>
#include <usblink.h>
#include <math.h>
#include <assert.h>

#ifdef DEBUG
void fire_assert (int line, char *desc);
  #define ASSERT(e) \
          do \
          { \
            if (!(e)) \
            { \
              fire_assert (__LINE__, #e); \
            } \
          } while (0)
#else
  #define ASSERT(e) do { } while (0)
#endif

#if defined (PAL) || defined (SECAM)
#define XRES 720
#define YRES 576
#else
#define XRES 720
#define YRES 480
#endif

#define SPRITE_WIDTH     28
#define SPRITE_HEIGHT    24
#define SPRITE_SIZE   (SPRITE_WIDTH * SPRITE_HEIGHT * sizeof (short))

#define MAX_SPRITES      8
#define MAX_BITMAPS      36

#define SAVE_BUFFER_SIZE (SPRITE_SIZE / sizeof (short))

#define BINARY_SYMBOLS(N)\
 extern int binary_##N##_size;\
 extern int binary_##N##_start

typedef struct
{
  unsigned char  design[20 * 16];
  unsigned short bitmap[20 * 16];

} char_t;

typedef struct
{
  unsigned char  design[28 * 24];
  unsigned short bitmap[28 * 24];
} bitmap_t;

typedef struct
{
  int       scr_x;
  int       scr_y;
  int       drawn_x;
  int       drawn_y;
  int       onscreen;
  int       start_frame;
  int       frames;
  unsigned short *bitmaps[MAX_BITMAPS];
  unsigned short save_buffer[SAVE_BUFFER_SIZE];

} sprite_t;

typedef struct
{
  unsigned short *frame_buffer;

} screen_t;

typedef struct
{
  int       x;
  int       y;
  int       direction_x;
  int       direction_y;
  int       speed;
  int       slow_flag;
  int       in_tunnel;
  sprite_t *sprite;

} pacman_t;

#define SCATTER_MODE    0
#define CHASE_MODE      1
#define FRIGHTENED_MODE 2
#define EYE_MODE        4

typedef struct
{
  int x;
  int y;
} target_t;

typedef struct
{
  int       x;
  int       y;
  int       direction_x;
  int       direction_y;
  int       speed;
  int       normal_speed;
  int       fright_speed;
  int       elroy_speed[2];
  int       mode;
  int       old_mode;
  int       image;
  int       in_house;
  int       entering_house;
  int       reverse;
  int       flash;
  int       dot_count;
  int       in_tunnel;
  int       direction;
  osclock_t head_home_time;
  target_t  target;
  sprite_t *sprite;

} ghost_t;

#define INTRO_TUNE   0
#define PACMAN_DIED  1
#define EAT_A_GHOST  2
#define INTERMISSION 3
#define CHOMP        4
#define EAT_BONUS    5
#define EXTRA_LIFE   6
#define SIREN        7
#define TURN_BLUE    8
#define GO_HOME      9
#define VOICES       10
#define AUDIO_VOICE_MASK ((1 << VOICES)-1)

typedef struct
{
  unsigned int cmd;    /* PLAY or STOP */
  unsigned int sample; /* 0 - 6 */
  unsigned int skip_if_playing;
  semaphore_t *sem;    /* Semaphore to post when sample done */

} audio_msg_t;

typedef struct audio_data_s {
  device_handle_t     *dev;
  unsigned int         sample_sizes[VOICES];
  short               *buffers[VOICES];
  unsigned int         buffer_sizes[VOICES];
  osclock_t            duration[VOICES];
  osclock_t            end_time[VOICES];

} audio_data_t;

extern audio_data_t  audio;
extern int active_buffer;
extern semaphore_t *sync_sem;
extern screen_t screen;

extern char_t *char_list [];
void gamma_set_display(void);

extern event_group_t   *voice_events;

void voice_task (void *p);
void audio_task (void *p);
