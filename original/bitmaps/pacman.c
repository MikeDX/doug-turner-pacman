/*
 * Copyright (C) STMicroelectronics Ltd. 2013.
 *
 * All rights reserved.
 *
 * OS21 / OSPlus pacman
 *
 * Requires the gamma graphics cell for a simple 
 * RGB565 display. All rendering is done entirely in software, so
 * porting to other displays should be easy.
 */

#include <errno.h>
#include <osplus.h>
#include <osplus/device.h>
#include <osplus/timer.h>
#include <osplus/ioctls/usb.h>
#include <osplus/ioctls/joystick.h>
#include <osplus/ioctls/usb/audio.h>
#include <usblink.h>
#include "pacman.h"
#include <math.h>
#include <assert.h>
 
#define Y_OFFS 0

#define FIXED_POINT 16
#define FIXED(X) ((int)((X) << FIXED_POINT))
#define INT(X)   ((int)((X) >> FIXED_POINT))
#define MUL(A,B) (int)((((long long)(A) * (B))) >> FIXED_POINT)
#define DIV(A,B) (int)((((long long)(A) << FIXED_POINT) / (B)))

#define MAX_PACMAN_SPEED        FIXED(4)
#define MAX_GHOST_SPEED         FIXED(4)
#define NEUTRAL                 0
#define UP                      1
#define RIGHT                   2
#define DOWN                    3
#define LEFT                    4

#define TILE_AT(X,Y)          play_field[(X)+((Y)*28)]
#define IS_DOT_HERE(X,Y)      ((TILE_AT(X,Y) == '.') || (TILE_AT(X,Y) == '@'))
#define IS_DOT_UP(X,Y)        ((TILE_AT(X,(Y)-1) == '.') || (TILE_AT(X,(Y)-1) == '@'))
#define IS_DOT_DOWN(X,Y)      ((TILE_AT(X,(Y)+1) == '.') || (TILE_AT(X,(Y)+1) == '@'))
#define IS_DOT_LEFT(X,Y)      ((TILE_AT((X)-1,Y) == '.') || (TILE_AT((X)-1,Y) == '@'))
#define IS_DOT_RIGHT(X,Y)     ((TILE_AT((X)+1,Y) == '.') || (TILE_AT((X)+1,Y) == '@'))

#define IS_CLEAR_TO_MOVE_HERE(X,Y)  ((TILE_AT(X,Y) == ' ') || IS_DOT_HERE(X,Y))
#define IS_CLEAR_TO_MOVE_UP(X,Y)    ((TILE_AT(X,(Y)-1) == ' ') || IS_DOT_UP(X,Y))
#define IS_CLEAR_TO_MOVE_DOWN(X,Y)  ((TILE_AT(X,(Y)+1) == ' ') || IS_DOT_DOWN(X,Y))
#define IS_CLEAR_TO_MOVE_LEFT(X,Y)  ((TILE_AT((X)-1,Y) == ' ') || IS_DOT_LEFT(X,Y))
#define IS_CLEAR_TO_MOVE_RIGHT(X,Y) ((TILE_AT((X)+1,Y) == ' ') || IS_DOT_RIGHT(X,Y))

#define IS_CENTRE_X(X)        ((((X) % 10) == 0) && (((X) % 20) != 0))
#define IS_CENTRE_Y(X)        ((((X) % 8) == 0) && (((X) % 16) != 0))
#define IS_LEFT_OF_CENTRE(X)  (((X) % 20) < 10)
#define IS_RIGHT_OF_CENTRE(X) (((X) % 20) > 10)
#define IS_ABOVE_CENTRE(X)    (((X) % 16) < 8)
#define IS_BELOW_CENTRE(X)    (((X) % 16) > 8)

#define ABS(X) (((X) < 0) ? -(X) : (X))

#define CALC_SPEED(MAX,PERCENT) DIV(MUL(MAX, FIXED(PERCENT)), FIXED(100))

message_queue_t * audio_queue;
message_queue_t * char_queue;

#include "audio.c"

/*
 * Public data
 */
semaphore_t *sync_sem;
screen_t screen;
volatile int joy_direction;
volatile int joy_buttons;
volatile int dots;
volatile int high_score;
volatile int level_cleared;
volatile int died;
volatile int elroy_mode;
volatile int bonus_active;
osclock_t bonus_expired;
volatile int want_sync_events;
volatile unsigned int frame=0;
volatile pacman_t pacman;
ghost_t  ghosts[4];
int      lives[2];
int      score[2];
int      level[2];
int      player;

typedef struct 
{
  int x;
  int y;
} power_pill_location_t;

power_pill_location_t power_pills[4];

typedef struct
{
  int   bonus;
  int   bonus_points;
  int   pacman_speed;
  int   ghost_speed;
  int   elroy_1_dots_left;
  int   elroy_1_speed;
  int   elroy_2_dots_left;
  int   elroy_2_speed;
  int   super_pacman_speed;
  int   frightened_ghost_speed;
  int   fright_time;
  int   flashes;

} level_info_t;

static level_info_t level_info[21] =
{
  { 0,  100,  80, 75,  20,  80, 10,  85,  90, 50, 6, 5 },
  { 1,  300,  90, 85,  30,  90, 15,  95,  95, 55, 5, 5 },
  { 2,  500,  90, 85,  40,  90, 20,  95,  95, 55, 4, 5 },
  { 2,  500,  90, 85,  40,  90, 20,  95,  95, 55, 3, 5 },
  { 3,  700, 100, 95,  40, 100, 20, 105, 100, 60, 2, 5 },
  { 3,  700, 100, 95,  50, 100, 25, 105, 100, 60, 5, 5 },
  { 4, 1000, 100, 95,  50, 100, 25, 105, 100, 60, 2, 5 },
  { 4, 1000, 100, 95,  50, 100, 25, 105, 100, 60, 2, 5 },
  { 5, 2000, 100, 95,  60, 100, 30, 105, 100, 60, 1, 3 },
  { 5, 2000, 100, 95,  60, 100, 30, 105, 100, 60, 5, 5 },
  { 6, 3000, 100, 95,  60, 100, 30, 105, 100, 60, 2, 5 },
  { 6, 3000, 100, 95,  80, 100, 40, 105, 100, 60, 1, 3 },
  { 7, 5000, 100, 95,  80, 100, 40, 105, 100, 60, 1, 3 },
  { 7, 5000, 100, 95,  80, 100, 40, 105, 100, 60, 3, 5 },
  { 7, 5000, 100, 95, 100, 100, 50, 105, 100, 60, 1, 3 },
  { 7, 5000, 100, 95, 100, 100, 50, 105, 100, 60, 1, 3 },
  { 7, 5000, 100, 95, 100, 100, 50, 105,   0,  0, 0, 0 },
  { 7, 5000, 100, 95, 100, 100, 50, 105, 100, 60, 1, 3 },
  { 7, 5000, 100, 95, 120, 100, 60, 105,   0,  0, 0, 0 },
  { 7, 5000, 100, 95, 120, 100, 60, 105,   0,  0, 0, 0 },
  { 7, 5000,  90, 95, 120, 100, 60, 105,   0,  0, 0, 0 }
};

typedef struct
{
  int scatter_times[4];
  int chase_times[4];
} ghost_time_t;

ghost_time_t ghost_times[3] =
{
  {
    {  7,  7,  5,  5 },
    { 20, 20, 20, -1 }
  },
  {
    {  7,  7,    5,  0 },
    { 20, 20, 1033, -1 }
  },
  {
    {  5,  5,    5,  0 },
    { 20, 20, 1037, -1 }
  }
};

typedef struct
{
  int x;
  int y;
  int ch;

} char_msg_t;

static int ghost_scores[4] = { 200, 400, 800, 1600 };

static osplus_timer_t *fright_timer;
static int             fright_flashes=0;
static osplus_timer_t *ghost_timer;
static int             ghost_timer_tick;
static ghost_time_t   *ghost_time_info;
static osplus_timer_t *dot_timer;
static int             dead_ghost_counter;

static unsigned char initial_maze[28*35] =
{
  " bristol  high score le mans"
  "      0         0         0 "
  "A==========================B"
  "#............||............%"
  "#.C--D.C---D.||.C---D.C--D.%"
  "#@|  |.|   |.||.|   |.|  |@%"
  "#.E--F.E---F.EF.E---F.E--F.%"
  "#..........................%"
  "#.C--D.CD.C------D.CD.C--D.%"
  "#.E--F.||.E--DC--F.||.E--F.%"
  "#......||....||....||......%"
  "G****N.|E--D || C--F|.O****H"
  "     #.|C--F EF E--D|.%     "
  "     #.||          ||.%     "
  "     #.|| A==~~==B ||.%     "
  "=====P.EF #      % EF.M====="
  "      .   #      %   .      "
  "*****N.CD #      % CD.O*****"
  "     #.|| G******H ||.%     "
  "     #.||  ready!  ||.%     "
  "     #.|| C------D ||.%     "
  "A====P.EF E--DC--F EF.M====B"
  "#............||............%"
  "#.C--D.C---D.||.C---D.C--D.%"
  "#.E-D|.E---F.EF.E---F.|C-F.%"
  "#@..||.......  .......||..@%"
  "I-D.||.CD.C------D.CD.||.C-J"
  "K-F.EF.||.E--DC--F.||.EF.E-L"
  "#......||....||....||......%"
  "#.C----FE--D.||.C--FE----D.%"
  "#.E--------F.EF.E--------F.%"
  "#..........................%"
  "G**************************H"
  "                            "
};

static unsigned char start_text[28*35] =
{
  " bristol  high score le mans"
  "      0         0         0 "
  "                            "
  "      character / nickname  "
  "                            "
  "      _shadow     blinky    "
  "                            "
  "                            "
  "      _speedy     pinky     "
  "                            "
  "                            "
  "      _bashful    inky      "
  "                            "
  "                            "
  "      _pokey      clyde     "
  "                            "
  "                            "
  "  @                         "
  "                            "
  "                            "
  "         . 10 pts           "
  "                            "
  "         @ 50 pts           "
  "                            "
  "                            "
  "     by st_bristol 2013     "
  "                            "
  "    goodbye and good luck!  "
  "                            "
  "  press any button to start "
  "                            "
  "                            "
  "                            "
  "                            "
};

static unsigned char play_field[28*35];
static unsigned char saved_fields[2][28*35];
static sprite_t pacman_sprite;
static sprite_t blinky_sprite;
static sprite_t inky_sprite;
static sprite_t pinky_sprite;
static sprite_t clyde_sprite;
static sprite_t bonus_sprite;

#include "chars.h"
#include "bitmaps.h"

#ifdef DEBUG
static void fire_assert (int line, char *desc)
{
  printf ("Assert: line %d, %s\n", line, desc);
  exit (0);
}
#endif

/*
 * Debug helper - format a fixed pt number for printing
 */
static char * format_fixed (int n, char *buf)
{
  int f;
  f = ((n & 0xffff) * 100) >> 16;

  sprintf (buf, "%d.%02d", n >> 16, f);

  return buf;
}

/*
 * Simply draw a bitmap on the screen, with no offset, saving whats
 * under, transparency etc - just put the bits on the screen!
 * Bitmaps are 28 x 24
 */
static void draw_raw_bitmap (unsigned short *p, int x, int y)
{
  int xx, yy;
  unsigned short *ptr = screen.frame_buffer;

  ASSERT((x >= 0) && (x <= (XRES-28)));
  ASSERT((y >= 0) && (y <= (YRES-24)));

  ptr += (y+Y_OFFS) * XRES + x;

  for (yy=0; yy<24; yy++)
  {
    for (xx=0;xx<28;xx++)
    {
      *ptr++ = *p++;
    }
    ptr += (XRES-28);
  }
}


static void draw_bitmap (bitmap_t *bm, int x, int y)
{
  draw_raw_bitmap (bm->bitmap, x, y);
}


/*
 * Draw a sprite on the screen, saving what's under it, and clipping
 * to edges of screen
 */
static void draw_sprite (sprite_t *sp)
{
  unsigned short *ptr      = screen.frame_buffer;
  unsigned short *sp_ptr;
  unsigned short *save_ptr = sp->save_buffer;
  int             x, y;
  int             scr_x;
  int             scr_y;
  int             w;
  int             offset;

  sp_ptr = sp->bitmaps[sp->start_frame + (frame % sp->frames)];

  /*
   * Convert logic sprite x,y to screen x,y
   *
   * Game grid is 28 x 35.
   * Grid is offset by 4,1 when mapping to screen x,y
   * Chars are 20x16, so offset is 4*20, 1*16.
   */
  scr_x = sp->scr_x;
  scr_y = sp->scr_y;
  w     = 28;
  offset= 0;
  sp->drawn_x = scr_x;
  sp->drawn_y = scr_y;

  if (scr_x < 0)
  {
    offset = -scr_x;
    w     += scr_x;
    scr_x  = 0;
    if (w < 0)
    {
      w = 0;
    }
  }
  else if ((scr_x+28) >= (28*20))
  {
    w = (28*20)-scr_x;
    if (w < 0)
    {
      w = 0;
    }
  }

  if (w)
  {
    sp_ptr += offset;
    scr_x  += 4*20;
    scr_y  += 1*16 + Y_OFFS;

    ptr += scr_x + (scr_y * XRES);

    for (y=0; y<24; y++)
    {
      for (x=0; x<w; x++)
      {
        *save_ptr++ = *ptr;
        if (*sp_ptr)
        {
          *ptr = *sp_ptr;
        }
        ptr++;
        sp_ptr++;
      }
      ptr    += (XRES-w);
      sp_ptr += 28-w;
    }
  }
  sp->onscreen = 1;
}

static void undraw_sprite (sprite_t *sp)
{
  unsigned short *ptr      = screen.frame_buffer;
  unsigned short *save_ptr = sp->save_buffer;
  int             x, y;
  int             scr_x;
  int             scr_y;
  int             w;

  if (sp->onscreen)
  {
    scr_x = sp->drawn_x;
    scr_y = sp->drawn_y;
    w     = 28;

    if (scr_x < 0)
    {
      w     += scr_x;
      scr_x  = 0;
      if (w < 0)
      {
        w = 0;
      }
    }
    else if ((scr_x+28) >= (28*20))
    {
      w = (28*20)-scr_x;
      if (w < 0)
      {
        w = 0;
      }
    }

    if (w)
    {
      scr_x  += 4*20;
      scr_y  += 1*16 + Y_OFFS;

      ptr += scr_x + (scr_y * XRES);

      for (y=0; y<24; y++)
      {
        for (x=0; x<w; x++)
        {
          *ptr++ = *save_ptr++;
        }
        ptr += (XRES-w);
      }

    }
    sp->onscreen = 0;
  }
}

static void draw_char (int scr_x, int scr_y, unsigned char ch)
{
  unsigned short *ptr = screen.frame_buffer;
  unsigned short *ch_ptr;
  int             x, y;

  /*
   * Convert logical x,y to screen x,y
   */
  scr_x += 4;
  scr_y += 1;

  switch (ch)
  {
  case ' ': ch_ptr = ch_0.bitmap;                           break;
  case '/': ch_ptr = ch_15.bitmap;                          break;
  case '(': ch_ptr = ch_8.bitmap;                           break;
  case ')': ch_ptr = ch_9.bitmap;                           break;
  case '_': ch_ptr = ch_13.bitmap;                          break;
  case '\'': ch_ptr = ch_7.bitmap;                          break;
  case '.': ch_ptr = dot.bitmap;                            break;
  case '@': ch_ptr = big_dot.bitmap;                        break;
  case '|': ch_ptr = v_line.bitmap;                         break;
  case '-': ch_ptr = h_line.bitmap;                         break;
  case '#': ch_ptr = double_v_line_left.bitmap;             break;
  case '%': ch_ptr = double_v_line_right.bitmap;            break;
  case '=': ch_ptr = double_h_line_top.bitmap;              break;
  case '*': ch_ptr = double_h_line_bottom.bitmap;           break;
  case 'A': ch_ptr = top_left_double_outer.bitmap;          break;
  case 'B': ch_ptr = top_right_double_outer.bitmap;         break;
  case 'G': ch_ptr = bottom_left_double_outer.bitmap;       break;
  case 'H': ch_ptr = bottom_right_double_outer.bitmap;      break;
  case 'C': ch_ptr = single_top_left.bitmap;                break;
  case 'D': ch_ptr = single_top_right.bitmap;               break;
  case 'E': ch_ptr = single_bottom_left.bitmap;             break;
  case 'F': ch_ptr = single_bottom_right.bitmap;            break;
  case 'I': ch_ptr = vertical_curl_top_right.bitmap;        break;
  case 'J': ch_ptr = vertical_curl_top_left.bitmap;         break;
  case 'K': ch_ptr = vertical_curl_bottom_right.bitmap;     break;
  case 'L': ch_ptr = vertical_curl_bottom_left.bitmap;      break;
  case 'M': ch_ptr = bottom_left_double_inner.bitmap;       break;
  case 'N': ch_ptr = bottom_right_double_inner.bitmap;      break;
  case 'O': ch_ptr = top_left_double_inner.bitmap;          break;
  case 'P': ch_ptr = top_right_double_inner.bitmap;         break;
  case '~': ch_ptr = ghost_gate.bitmap;                     break;
  case '0' ... '9': ch_ptr = char_list[ch-'0'+41]->bitmap;  break;
  case 'a' ... 'z': ch_ptr = char_list[ch-'a'+58]->bitmap;  break;
  case '!': ch_ptr = ch_1.bitmap;                           break;
  default:  ch_ptr = ch_0.bitmap;
  }

  ptr += (scr_x*20) + (((scr_y*16)+Y_OFFS) * XRES);

  for (y=0; y<16; y++)
  {
    for (x=0; x<20; x++)
    {
      *ptr++ = *ch_ptr++;
    }
    ptr += (XRES-20);
  }
}

static void expand_char (char_t *ch)
{
  int x,y;
  unsigned short *ptr = ch->bitmap;
  unsigned short colour = 0;

  for (y=0; y<16; y++)
  {
    for (x=0; x<20; x++)
    {
      switch (ch->design[x+(y*20)])
      {
      case ' ' : colour = 0x0000; break;
      case 'b' : colour = 0x493f; break;
      case 'g' : colour = 0x07e0; break;
      case 'r' : colour = 0xf800; break;
      case 'w' : colour = 0xffff; break;
      case 'y' : colour = 0xffe0; break;
      case 'p' : colour = 0xf81f; break;
      }
      *ptr++ = colour;
    }
  }
}


static void expand_bitmap (bitmap_t *bm)
{
  int x,y;
  unsigned short *ptr = bm->bitmap;
  unsigned short colour = 0;

  for (y=0; y<24; y++)
  {
    for (x=0; x<28; x++)
    {
      switch (bm->design[x+(y*28)])
      {
      case ' ' : colour = 0x0000; break;
      case 'b' : colour = 0x18ff; break;
      case 'g' : colour = 0x07e0; break;
      case 'r' : colour = 0xf800; break;
      case 'w' : colour = 0xffff; break;
      case 'y' : colour = 0xffe0; break;
      case 'p' : colour = 0xf81f; break;
      case 'c' : colour = 0x07ff; break;
      case 'P' : colour = 0xfaff; break;
      case 'B' : colour = 0xfc00; break;
      case 'o' : colour = 0xff00; break;
      case 'G' : colour = 0x97f2; break;
      case 'j' : colour = 0x528a; break;
      }
      *ptr++ = colour;
    }
  }
}

static void expand_chars (void)
{
  int i;
  for (i=0; char_list[i]; i++)
  {
    expand_char (char_list[i]);
  }
}

static void create_sprites (void)
{
  expand_bitmap (&blank);
  expand_bitmap (&pacman_0);
  expand_bitmap (&pacman_1);
  expand_bitmap (&pacman_1_a);
  expand_bitmap (&pacman_2);
  expand_bitmap (&pacman_2_a);
  expand_bitmap (&pacman_3);
  expand_bitmap (&pacman_3_a);
  expand_bitmap (&pacman_3_b);
  expand_bitmap (&pacman_3_c);
  expand_bitmap (&pacman_3_d);
  expand_bitmap (&pacman_3_e);
  expand_bitmap (&pacman_3_f);
  expand_bitmap (&pacman_3_g);
  expand_bitmap (&pacman_3_h);
  expand_bitmap (&pacman_3_i);
  expand_bitmap (&pacman_3_j);
  expand_bitmap (&pacman_3_k);
  expand_bitmap (&pacman_3_l);
  expand_bitmap (&pacman_3_m);
  expand_bitmap (&pacman_3_n);
  expand_bitmap (&pacman_4);
  expand_bitmap (&pacman_4_a);
  expand_bitmap (&blinky_l_0);
  expand_bitmap (&blinky_l_1);
  expand_bitmap (&blinky_r_0);
  expand_bitmap (&blinky_r_1);
  expand_bitmap (&blinky_u_0);
  expand_bitmap (&blinky_u_1);
  expand_bitmap (&blinky_d_0);
  expand_bitmap (&blinky_d_1);
  expand_bitmap (&inky_l_0);
  expand_bitmap (&inky_l_1);
  expand_bitmap (&inky_r_0);
  expand_bitmap (&inky_r_1);
  expand_bitmap (&inky_u_0);
  expand_bitmap (&inky_u_1);
  expand_bitmap (&inky_d_0);
  expand_bitmap (&inky_d_1);
  expand_bitmap (&pinky_l_0);
  expand_bitmap (&pinky_l_1);
  expand_bitmap (&pinky_r_0);
  expand_bitmap (&pinky_r_1);
  expand_bitmap (&pinky_u_0);
  expand_bitmap (&pinky_u_1);
  expand_bitmap (&pinky_d_0);
  expand_bitmap (&pinky_d_1);
  expand_bitmap (&clyde_l_0);
  expand_bitmap (&clyde_l_1);
  expand_bitmap (&clyde_r_0);
  expand_bitmap (&clyde_r_1);
  expand_bitmap (&clyde_u_0);
  expand_bitmap (&clyde_u_1);
  expand_bitmap (&clyde_d_0);
  expand_bitmap (&clyde_d_1);
  expand_bitmap (&scared_l_0);
  expand_bitmap (&scared_l_1);
  expand_bitmap (&scared_r_0);
  expand_bitmap (&scared_r_1);
  expand_bitmap (&scared_u_0);
  expand_bitmap (&scared_u_1);
  expand_bitmap (&scared_d_0);
  expand_bitmap (&scared_d_1);
  expand_bitmap (&whitey_l_0);
  expand_bitmap (&whitey_l_1);
  expand_bitmap (&whitey_r_0);
  expand_bitmap (&whitey_r_1);
  expand_bitmap (&whitey_u_0);
  expand_bitmap (&whitey_u_1);
  expand_bitmap (&whitey_d_0);
  expand_bitmap (&whitey_d_1);
  expand_bitmap (&eyes_u);
  expand_bitmap (&eyes_d);
  expand_bitmap (&eyes_l);
  expand_bitmap (&eyes_r);
  expand_bitmap (&two_hundred);
  expand_bitmap (&four_hundred);
  expand_bitmap (&eight_hundred);
  expand_bitmap (&sixteen_hundred);
  expand_bitmap (&cherries);
  expand_bitmap (&strawberries);
  expand_bitmap (&peach);
  expand_bitmap (&apple);
  expand_bitmap (&ST_logo);
  expand_bitmap (&galaxian);
  expand_bitmap (&bell);
  expand_bitmap (&key);

  pacman_sprite.frames = 4;
  pacman_sprite.bitmaps[0] = pacman_3.bitmap;
  pacman_sprite.bitmaps[1] = pacman_3_a.bitmap;
  pacman_sprite.bitmaps[2] = pacman_0.bitmap;
  pacman_sprite.bitmaps[3] = pacman_3_a.bitmap;

  pacman_sprite.bitmaps[4] = pacman_1.bitmap;
  pacman_sprite.bitmaps[5] = pacman_1_a.bitmap;
  pacman_sprite.bitmaps[6] = pacman_0.bitmap;
  pacman_sprite.bitmaps[7] = pacman_1_a.bitmap;

  pacman_sprite.bitmaps[8]  = pacman_4.bitmap;
  pacman_sprite.bitmaps[9]  = pacman_4_a.bitmap;
  pacman_sprite.bitmaps[10] = pacman_0.bitmap;
  pacman_sprite.bitmaps[11] = pacman_4_a.bitmap;

  pacman_sprite.bitmaps[12] = pacman_2.bitmap;
  pacman_sprite.bitmaps[13] = pacman_2_a.bitmap;
  pacman_sprite.bitmaps[14] = pacman_0.bitmap;
  pacman_sprite.bitmaps[15] = pacman_2_a.bitmap;

  pacman_sprite.bitmaps[16] = pacman_0.bitmap; /* Death sequence */
  pacman_sprite.bitmaps[17] = pacman_3_b.bitmap;
  pacman_sprite.bitmaps[18] = pacman_3_c.bitmap;
  pacman_sprite.bitmaps[19] = pacman_3_d.bitmap;
  pacman_sprite.bitmaps[20] = pacman_3_e.bitmap;
  pacman_sprite.bitmaps[21] = pacman_3_f.bitmap;
  pacman_sprite.bitmaps[22] = pacman_3_g.bitmap;
  pacman_sprite.bitmaps[23] = pacman_3_h.bitmap;
  pacman_sprite.bitmaps[24] = pacman_3_i.bitmap;
  pacman_sprite.bitmaps[25] = pacman_3_j.bitmap;
  pacman_sprite.bitmaps[26] = pacman_3_k.bitmap;
  pacman_sprite.bitmaps[27] = pacman_3_l.bitmap;
  pacman_sprite.bitmaps[28] = pacman_3_m.bitmap;
  pacman_sprite.bitmaps[29] = pacman_3_n.bitmap;
  pacman_sprite.bitmaps[30] = pacman_3_m.bitmap;
  pacman_sprite.bitmaps[31] = pacman_3_n.bitmap;
  pacman_sprite.bitmaps[32] = pacman_3_m.bitmap;
  pacman_sprite.bitmaps[33] = pacman_3_n.bitmap;
  pacman_sprite.bitmaps[34] = pacman_3_m.bitmap;
  pacman_sprite.bitmaps[35] = pacman_3_n.bitmap;

  blinky_sprite.frames = 2;
  blinky_sprite.bitmaps[0] = blinky_l_0.bitmap;
  blinky_sprite.bitmaps[1] = blinky_l_1.bitmap;
  blinky_sprite.bitmaps[2] = blinky_r_0.bitmap;
  blinky_sprite.bitmaps[3] = blinky_r_1.bitmap;
  blinky_sprite.bitmaps[4] = blinky_u_0.bitmap;
  blinky_sprite.bitmaps[5] = blinky_u_1.bitmap;
  blinky_sprite.bitmaps[6] = blinky_d_0.bitmap;
  blinky_sprite.bitmaps[7] = blinky_d_1.bitmap;
  blinky_sprite.bitmaps[8] = scared_l_0.bitmap;
  blinky_sprite.bitmaps[9] = scared_l_1.bitmap;
  blinky_sprite.bitmaps[10] = scared_r_0.bitmap;
  blinky_sprite.bitmaps[11] = scared_r_1.bitmap;
  blinky_sprite.bitmaps[12] = scared_u_0.bitmap;
  blinky_sprite.bitmaps[13] = scared_u_1.bitmap;
  blinky_sprite.bitmaps[14] = scared_d_0.bitmap;
  blinky_sprite.bitmaps[15] = scared_d_1.bitmap;
  blinky_sprite.bitmaps[16] = whitey_l_0.bitmap;
  blinky_sprite.bitmaps[17] = whitey_l_1.bitmap;
  blinky_sprite.bitmaps[18] = whitey_r_0.bitmap;
  blinky_sprite.bitmaps[19] = whitey_r_1.bitmap;
  blinky_sprite.bitmaps[20] = whitey_u_0.bitmap;
  blinky_sprite.bitmaps[21] = whitey_u_1.bitmap;
  blinky_sprite.bitmaps[22] = whitey_d_0.bitmap;
  blinky_sprite.bitmaps[23] = whitey_d_1.bitmap;
  blinky_sprite.bitmaps[24] = eyes_u.bitmap;
  blinky_sprite.bitmaps[25] = eyes_r.bitmap;
  blinky_sprite.bitmaps[26] = eyes_d.bitmap;
  blinky_sprite.bitmaps[27] = eyes_l.bitmap;
  blinky_sprite.bitmaps[28] = two_hundred.bitmap;
  blinky_sprite.bitmaps[29] = four_hundred.bitmap;
  blinky_sprite.bitmaps[30] = eight_hundred.bitmap;
  blinky_sprite.bitmaps[31] = sixteen_hundred.bitmap;

  inky_sprite.frames = 2;
  inky_sprite.bitmaps[0] = inky_l_0.bitmap;
  inky_sprite.bitmaps[1] = inky_l_1.bitmap;
  inky_sprite.bitmaps[2] = inky_r_0.bitmap;
  inky_sprite.bitmaps[3] = inky_r_1.bitmap;
  inky_sprite.bitmaps[4] = inky_u_0.bitmap;
  inky_sprite.bitmaps[5] = inky_u_1.bitmap;
  inky_sprite.bitmaps[6] = inky_d_0.bitmap;
  inky_sprite.bitmaps[7] = inky_d_1.bitmap;
  inky_sprite.bitmaps[8] = scared_l_0.bitmap;
  inky_sprite.bitmaps[9] = scared_l_1.bitmap;
  inky_sprite.bitmaps[10] = scared_r_0.bitmap;
  inky_sprite.bitmaps[11] = scared_r_1.bitmap;
  inky_sprite.bitmaps[12] = scared_u_0.bitmap;
  inky_sprite.bitmaps[13] = scared_u_1.bitmap;
  inky_sprite.bitmaps[14] = scared_d_0.bitmap;
  inky_sprite.bitmaps[15] = scared_d_1.bitmap;
  inky_sprite.bitmaps[16] = whitey_l_0.bitmap;
  inky_sprite.bitmaps[17] = whitey_l_1.bitmap;
  inky_sprite.bitmaps[18] = whitey_r_0.bitmap;
  inky_sprite.bitmaps[19] = whitey_r_1.bitmap;
  inky_sprite.bitmaps[20] = whitey_u_0.bitmap;
  inky_sprite.bitmaps[21] = whitey_u_1.bitmap;
  inky_sprite.bitmaps[22] = whitey_d_0.bitmap;
  inky_sprite.bitmaps[23] = whitey_d_1.bitmap;
  inky_sprite.bitmaps[24] = eyes_u.bitmap;
  inky_sprite.bitmaps[25] = eyes_r.bitmap;
  inky_sprite.bitmaps[26] = eyes_d.bitmap;
  inky_sprite.bitmaps[27] = eyes_l.bitmap;
  inky_sprite.bitmaps[28] = two_hundred.bitmap;
  inky_sprite.bitmaps[29] = four_hundred.bitmap;
  inky_sprite.bitmaps[30] = eight_hundred.bitmap;
  inky_sprite.bitmaps[31] = sixteen_hundred.bitmap;

  pinky_sprite.frames = 2;
  pinky_sprite.bitmaps[0] = pinky_l_0.bitmap;
  pinky_sprite.bitmaps[1] = pinky_l_1.bitmap;
  pinky_sprite.bitmaps[2] = pinky_r_0.bitmap;
  pinky_sprite.bitmaps[3] = pinky_r_1.bitmap;
  pinky_sprite.bitmaps[4] = pinky_u_0.bitmap;
  pinky_sprite.bitmaps[5] = pinky_u_1.bitmap;
  pinky_sprite.bitmaps[6] = pinky_d_0.bitmap;
  pinky_sprite.bitmaps[7] = pinky_d_1.bitmap;
  pinky_sprite.bitmaps[8] = scared_l_0.bitmap;
  pinky_sprite.bitmaps[9] = scared_l_1.bitmap;
  pinky_sprite.bitmaps[10] = scared_r_0.bitmap;
  pinky_sprite.bitmaps[11] = scared_r_1.bitmap;
  pinky_sprite.bitmaps[12] = scared_u_0.bitmap;
  pinky_sprite.bitmaps[13] = scared_u_1.bitmap;
  pinky_sprite.bitmaps[14] = scared_d_0.bitmap;
  pinky_sprite.bitmaps[15] = scared_d_1.bitmap;
  pinky_sprite.bitmaps[16] = whitey_l_0.bitmap;
  pinky_sprite.bitmaps[17] = whitey_l_1.bitmap;
  pinky_sprite.bitmaps[18] = whitey_r_0.bitmap;
  pinky_sprite.bitmaps[19] = whitey_r_1.bitmap;
  pinky_sprite.bitmaps[20] = whitey_u_0.bitmap;
  pinky_sprite.bitmaps[21] = whitey_u_1.bitmap;
  pinky_sprite.bitmaps[22] = whitey_d_0.bitmap;
  pinky_sprite.bitmaps[23] = whitey_d_1.bitmap;
  pinky_sprite.bitmaps[24] = eyes_u.bitmap;
  pinky_sprite.bitmaps[25] = eyes_r.bitmap;
  pinky_sprite.bitmaps[26] = eyes_d.bitmap;
  pinky_sprite.bitmaps[27] = eyes_l.bitmap;
  pinky_sprite.bitmaps[28] = two_hundred.bitmap;
  pinky_sprite.bitmaps[29] = four_hundred.bitmap;
  pinky_sprite.bitmaps[30] = eight_hundred.bitmap;
  pinky_sprite.bitmaps[31] = sixteen_hundred.bitmap;

  clyde_sprite.frames = 2;
  clyde_sprite.bitmaps[0] = clyde_l_0.bitmap;
  clyde_sprite.bitmaps[1] = clyde_l_1.bitmap;
  clyde_sprite.bitmaps[2] = clyde_r_0.bitmap;
  clyde_sprite.bitmaps[3] = clyde_r_1.bitmap;
  clyde_sprite.bitmaps[4] = clyde_u_0.bitmap;
  clyde_sprite.bitmaps[5] = clyde_u_1.bitmap;
  clyde_sprite.bitmaps[6] = clyde_d_0.bitmap;
  clyde_sprite.bitmaps[7] = clyde_d_1.bitmap;
  clyde_sprite.bitmaps[8] = scared_l_0.bitmap;
  clyde_sprite.bitmaps[9] = scared_l_1.bitmap;
  clyde_sprite.bitmaps[10] = scared_r_0.bitmap;
  clyde_sprite.bitmaps[11] = scared_r_1.bitmap;
  clyde_sprite.bitmaps[12] = scared_u_0.bitmap;
  clyde_sprite.bitmaps[13] = scared_u_1.bitmap;
  clyde_sprite.bitmaps[14] = scared_d_0.bitmap;
  clyde_sprite.bitmaps[15] = scared_d_1.bitmap;
  clyde_sprite.bitmaps[16] = whitey_l_0.bitmap;
  clyde_sprite.bitmaps[17] = whitey_l_1.bitmap;
  clyde_sprite.bitmaps[18] = whitey_r_0.bitmap;
  clyde_sprite.bitmaps[19] = whitey_r_1.bitmap;
  clyde_sprite.bitmaps[20] = whitey_u_0.bitmap;
  clyde_sprite.bitmaps[21] = whitey_u_1.bitmap;
  clyde_sprite.bitmaps[22] = whitey_d_0.bitmap;
  clyde_sprite.bitmaps[23] = whitey_d_1.bitmap;
  clyde_sprite.bitmaps[24] = eyes_u.bitmap;
  clyde_sprite.bitmaps[25] = eyes_r.bitmap;
  clyde_sprite.bitmaps[26] = eyes_d.bitmap;
  clyde_sprite.bitmaps[27] = eyes_l.bitmap;
  clyde_sprite.bitmaps[28] = two_hundred.bitmap;
  clyde_sprite.bitmaps[29] = four_hundred.bitmap;
  clyde_sprite.bitmaps[30] = eight_hundred.bitmap;
  clyde_sprite.bitmaps[31] = sixteen_hundred.bitmap;

  bonus_sprite.frames = 1;
  bonus_sprite.bitmaps[0] = cherries.bitmap;
  bonus_sprite.bitmaps[1] = strawberries.bitmap;
  bonus_sprite.bitmaps[2] = peach.bitmap;
  bonus_sprite.bitmaps[3] = apple.bitmap;
  bonus_sprite.bitmaps[4] = ST_logo.bitmap;
  bonus_sprite.bitmaps[5] = galaxian.bitmap;
  bonus_sprite.bitmaps[6] = bell.bitmap;
  bonus_sprite.bitmaps[7] = key.bitmap;
  bonus_sprite.scr_x = 14*20-14;
  bonus_sprite.scr_y = 19*16;
}

static void draw_bonus (void)
{
  if (dots <= 74)
  {
    draw_bitmap (&blank, 2*20, 5*24);
    draw_bitmap (&blank, 2*20, 6*24);
  }
  else if (dots <= 174)
  {
    draw_raw_bitmap (bonus_sprite.bitmaps[bonus_sprite.start_frame], 2*20, 5*24);
    draw_bitmap (&blank, 2*20, 6*24);
  }
  else
  {
    draw_raw_bitmap (bonus_sprite.bitmaps[bonus_sprite.start_frame], 2*20, 5*24);
    draw_raw_bitmap (bonus_sprite.bitmaps[bonus_sprite.start_frame], 2*20, 6*24);
  }
}

static void draw_lives_and_bonus (void)
{
  int p;

  for (p=0; p<lives[player]; p++)
  {
    draw_bitmap (&pacman_1, 2*20, (p+2)*24);
  }

  for (; p<3; p++)
  {
    draw_bitmap (&blank, 2*20, (p+2)*24);
  }

  draw_bonus ();
}

/*
 * Start up the display, and initialise for this level
 */
static void setup_level (void)
{
  int x,y,p=0;

  /*
   * Draw initial maze
   * Screen is 720 x 576
   * Chars are 20 x 16, so we get a grid of 36 x 36 chars.
   * Maze is 28 x 35, so offset down 1 line, across 4
   */

  dots = 0;

  for (y=0; y<35; y++)
  {
    for (x=0; x<28; x++)
    {
      unsigned char ch = saved_fields[player][x+(y*28)];
      
      draw_char (x, y, ch);
      if (ch == '@')
      {
        power_pills[p].x = x;
        power_pills[p].y = y;
        p++;
      }
      if ((ch == '.') || (ch == '@'))
      {
        dots++;
      }
    }
  }

  draw_lives_and_bonus ();

  memcpy (play_field, saved_fields[player], sizeof (play_field));

  pacman.x            = FIXED(13*20 + 19);
  pacman.y            = FIXED(25*16 + 8);
  pacman.speed        = CALC_SPEED(MAX_PACMAN_SPEED, level_info[level[player]].pacman_speed);
  pacman.slow_flag    = 0;
  pacman.direction_x  = -1;
  pacman.direction_y  = 0;
  pacman.in_tunnel    = 0;

  frame = 2;
  pacman_sprite.start_frame = 12;
  pacman_sprite.scr_x = INT(pacman.x) - (28/2);
  pacman_sprite.scr_y = INT(pacman.y) - (24/2);

  pacman.sprite       = &pacman_sprite;

  ghosts[0].x         = FIXED(13*20 + 19);
  ghosts[0].y         = FIXED(13*16 + 8);
  ghosts[0].direction_x = -1;
  ghosts[0].direction_y = 0;
  ghosts[0].direction = LEFT;
  ghosts[0].sprite    = &blinky_sprite;
  ghosts[0].mode      = SCATTER_MODE;
  ghosts[0].normal_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].ghost_speed);
  ghosts[0].fright_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].frightened_ghost_speed);
  ghosts[0].elroy_speed[0] = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].elroy_1_speed);
  ghosts[0].elroy_speed[1] = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].elroy_2_speed);
  ghosts[0].speed     = ghosts[0].normal_speed;
  ghosts[0].in_house  = 0;
  ghosts[0].entering_house = 0;
  ghosts[0].reverse   = 0;
  ghosts[0].flash     = 0;
  ghosts[0].dot_count = 0;
  ghosts[0].in_tunnel = 0;

  blinky_sprite.start_frame = 0;
  blinky_sprite.scr_x = INT(ghosts[0].x) - (28/2);
  blinky_sprite.scr_y = INT(ghosts[0].y) - (24/2);

  ghosts[1].x         = FIXED(14*20);
  ghosts[1].y         = FIXED(16*16 + 8);
  ghosts[1].direction_x = 0;
  ghosts[1].direction_y = -1;
  ghosts[1].direction = UP;
  ghosts[1].sprite    = &pinky_sprite;
  ghosts[1].mode      = SCATTER_MODE;
  ghosts[1].normal_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].ghost_speed);
  ghosts[1].fright_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].frightened_ghost_speed);
  ghosts[1].elroy_speed[0] = 0;
  ghosts[1].elroy_speed[1] = 0;
  ghosts[1].speed     = ghosts[1].normal_speed;
  ghosts[1].in_house  = 1;
  ghosts[1].entering_house = 0;
  ghosts[1].reverse   = 0;
  ghosts[1].flash     = 0;
  ghosts[1].dot_count = 0;
  ghosts[1].in_tunnel = 0;

  pinky_sprite.start_frame = 4;
  pinky_sprite.scr_x = INT(ghosts[1].x) - (28/2);
  pinky_sprite.scr_y = INT(ghosts[1].y) - (24/2);

  ghosts[2].x         = FIXED(12*20 + 10);
  ghosts[2].y         = FIXED(16*16 + 8);
  ghosts[2].direction_x = 0;
  ghosts[2].direction_y = -1;
  ghosts[2].direction = UP;
  ghosts[2].sprite    = &inky_sprite;
  ghosts[2].mode      = SCATTER_MODE;
  ghosts[2].normal_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].ghost_speed);
  ghosts[2].fright_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].frightened_ghost_speed);
  ghosts[2].speed     = ghosts[2].normal_speed;
  ghosts[2].elroy_speed[0] = 0;
  ghosts[2].elroy_speed[1] = 0;
  ghosts[2].in_house  = 1;
  ghosts[2].entering_house = 0;
  ghosts[2].reverse   = 0;
  ghosts[2].flash     = 0;
  ghosts[2].in_tunnel = 0;
  if (level == 0)
  {
    if (dots >= 214)
    {
      ghosts[2].dot_count = dots-214;
    }
    else
    {
      ghosts[2].dot_count = 0;
    }
  }
  else
  {
    ghosts[2].dot_count = 0;
  }

  inky_sprite.start_frame = 4;
  inky_sprite.scr_x = INT(ghosts[2].x) - (28/2);
  inky_sprite.scr_y = INT(ghosts[2].y) - (24/2);

  ghosts[3].x         = FIXED(15*20 + 10);
  ghosts[3].y         = FIXED(16*16 + 8);
  ghosts[3].direction_x = 0;
  ghosts[3].direction_y = -1;
  ghosts[3].direction = UP;
  ghosts[3].sprite    = &clyde_sprite;
  ghosts[3].mode      = SCATTER_MODE;
  ghosts[3].normal_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].ghost_speed);
  ghosts[3].fright_speed = CALC_SPEED(MAX_GHOST_SPEED, level_info[level[player]].frightened_ghost_speed);
  ghosts[3].elroy_speed[0] = 0;
  ghosts[3].elroy_speed[1] = 0;
  ghosts[3].speed     = ghosts[3].normal_speed;
  ghosts[3].in_house  = 1;
  ghosts[3].entering_house = 0;
  ghosts[3].reverse   = 0;
  ghosts[3].flash     = 0;
  ghosts[3].in_tunnel = 0;
  if (level[player] == 0)
  {
    if (dots >= 184)
    {
      ghosts[3].dot_count = dots-184;
    }
    else
    {
      ghosts[3].dot_count = 0;
    }
  }
  else if (level[player] == 1)
  {
    if (dots >= 194)
    {
      ghosts[3].dot_count = dots-194;
    }
    else
    {
      ghosts[3].dot_count = 0;
    }
  }
  else
  {
    ghosts[3].dot_count = 0;
  }

  clyde_sprite.start_frame = 4;
  clyde_sprite.scr_x = INT(ghosts[3].x) - (28/2);
  clyde_sprite.scr_y = INT(ghosts[3].y) - (24/2);

  elroy_mode = 0;
}


void draw_scores (void)
{
  char ascii_score[10];
  int i;

  sprintf (ascii_score, "%7d", score[0]);
  for (i=0; i<7; i++)
  {
    draw_char (i, 1, ascii_score[i]);
  }

  sprintf (ascii_score, "%7d", high_score);
  for (i=0; i<7; i++)
  {
    draw_char (i+11, 1, ascii_score[i]);
  }

  sprintf (ascii_score, "%7d", score[1]);
  for (i=0; i<7; i++)
  {
    draw_char (i+20, 1, ascii_score[i]);
  }

}

void add_score (int points)
{
  score[player] += points;

  if (score[player] > high_score)
  {
    high_score = score[player];
  }

  draw_scores ();
}


void input_task (void *p)
{
  device_handle_t *handle;
  int joy_x;
  int joy_y;

  printf ("Input task running\n");
  (void)p;

  while (1==1)
  {
    unsigned int features;
    int x, y;

    printf ("Waiting for a joystick...\n");
    handle = device_open_timeout ("/usb/joystick0", OSPLUS_O_RDWR, TIMEOUT_INFINITY);
    printf ("Got joystick...\n");

    if (device_ioctl (handle,OSPLUS_IOCTL_GET_FEATURES,(void *)&features) == 0)
    {
      if ((features & (OSPLUS_FEATURE_JOYSTICK_Y | OSPLUS_FEATURE_JOYSTICK_X)) != (OSPLUS_FEATURE_JOYSTICK_Y | OSPLUS_FEATURE_JOYSTICK_X))
      {
        printf ("Joystick does not have required controls\n");
      }
      else
      {
        while (1==1)
        {
          if (device_ioctl (handle, OSPLUS_IOCTL_WAIT, TIMEOUT_INFINITY) == -1)
          {
            break;
          }

          if (device_ioctl (handle,
                            OSPLUS_IOCTL_JOYSTICK_GET_X,
                            (void *) &x) == -1)
          {
            printf ("Error getting the joystick X value\n");
            break;
          }

          if (device_ioctl (handle,
                            OSPLUS_IOCTL_JOYSTICK_GET_Y,
                            (void *) &y) == -1)
          {
            printf ("Error getting the joystick Y value\n");
            break;
          }

          if (device_ioctl (handle,
                            OSPLUS_IOCTL_JOYSTICK_GET_BTN_BITMAP,
                            (void *) &joy_buttons) == -1)
          {
            printf ("Error getting the joystick buttons\n");
            break;
          }

          joy_x = (x-128)/64; /* de-sensitize */
          joy_y = (y-128)/64;

          /* Convert to a single up, down, left, right, neutral value */
          if (ABS(joy_x) > ABS(joy_y))
          {
            if (joy_x < 0)
            {
              joy_direction = LEFT;
            }
            else
            {
              joy_direction = RIGHT;
            }
          }
          else /* |Y| >= |X| */
          {
            if (joy_y == 0)
            {
              joy_direction = NEUTRAL;
            }
            else if (joy_y < 0)
            {
              joy_direction = UP;
            }
            else
            {
              joy_direction = DOWN;
            }
          }
        }
      }
    }

    device_close(handle);
  }
}

/*
 * Move ghost towards current tile.
 * Rules are simple:
 * 1  keep moving in current direction until you are aligned on centre line of tile
 * 2  work out the straight line distance of each of the 4 surrounding tiles to target tile
 * 3  discard the following tiles from those 4:
 *     the one that would mean going backwards
 *     any that are blocked
 * 4  pick the direction that has the shortest distance
 */
typedef struct
{
  int distance;
  int valid;
} decision_t;

void move_to_target (ghost_t *ghost)
{
  int ghost_x   = INT(ghost->x); /* Pixel position */
  int ghost_y   = INT(ghost->y);
  int direction = NEUTRAL;

  ASSERT(ghost->speed);

  /* Rule 1 - if we're not on a centre line, move in current direction
   *          Can only move in X or Y, not both
   */

  if (ghost->direction_x)
  {
    ASSERT (ghost->direction_y==0);

    switch (ghost->direction_x)
    {
    case -1:
      /* Going left */
      if (IS_LEFT_OF_CENTRE(ghost_x) || IS_CENTRE_X(ghost_x))
      {
        ghost->x -= ghost->speed;
        ghost_x = INT(ghost->x);
      }
      else
      {
        /* If we will cross the centre line, snap to centre line */
        ghost->x -= ghost->speed;
        ghost_x = INT(ghost->x);

        if (IS_LEFT_OF_CENTRE(ghost_x))
        {
          ghost_x = ghost_x + (10-(ghost_x%20));
          ghost->x = FIXED(ghost_x);
        }
      }
    break;

    case 0:
    break;

    case 1:
      /* Going right */
      if (IS_RIGHT_OF_CENTRE(ghost_x) || IS_CENTRE_X(ghost_x))
      {
        ghost->x += ghost->speed;
        ghost_x = INT(ghost->x);
      }
      else
      {
        /* If we will cross the centre line, snap to centre line */
        ghost->x += ghost->speed;
        ghost_x = INT(ghost->x);

        if (IS_RIGHT_OF_CENTRE(ghost_x))
        {
          ghost_x = ghost_x + (20-(ghost_x%20)-10);
          ghost->x = FIXED(ghost_x);
        }
      }
    break;
    }

    if (IS_CENTRE_X(ghost_x))
    {
      ghost->direction_x = 0; /* Stop */
    }
  }

  if (ghost->direction_y)
  {
    ASSERT (ghost->direction_x==0);

    switch (ghost->direction_y)
    {
    case -1:
      /* Going UP */
      if (IS_ABOVE_CENTRE(ghost_y) || IS_CENTRE_Y(ghost_y))
      {
        ghost->y -= ghost->speed;
        ghost_y = INT(ghost->y);
      }
      else
      {
        /* If we will cross the centre line, snap to centre line */
        ghost->y -= ghost->speed;
        ghost_y = INT(ghost->y);

        if (IS_ABOVE_CENTRE(ghost_y))
        {
          ghost_y = ghost_y + (8-(ghost_y%16));
          ghost->y = FIXED(ghost_y);
        }
      }
    break;

    case 0:
    break;

    case 1:
      /* Going down */
      if (IS_BELOW_CENTRE(ghost_y) || IS_CENTRE_Y(ghost_y))
      {
        ghost->y += ghost->speed;
        ghost_y = INT(ghost->y);
      }
      else
      {
        /* If we will cross the centre line, snap to centre line */
        ghost->y += ghost->speed;
        ghost_y = INT(ghost->y);

        if (IS_BELOW_CENTRE(ghost_y))
        {
          ghost_y = ghost_y + (16-(ghost_y%16)-8);
          ghost->y = FIXED(ghost_y);
        }
      }
    break;
    }

    if (IS_CENTRE_Y(ghost_y))
    {
      ghost->direction_y = 0; /* Stop */
    }
  }

  /* If we're aligned on both X & Y centre's need to decide on new direction */
  if ((ghost->direction_x == 0) && (ghost->direction_y == 0))
  {
    static int vectors[4][2] = {
      {  0, -1 }, /* UP */
      {  1,  0 }, /* RIGHT */
      {  0,  1 }, /* DOWN */
      { -1,  0 }  /* LEFT */
    };
    decision_t decisions[4];
    int x, y, dx, dy, i;
    int shortest = 1000000;

    /* convert ghost_x & ghost_y to char locations now */
    ghost_x /= 20;
    ghost_y /= 16;

    /* Rule 2 - work out distances for all surrounding squares to target */
    for (i=0; i<4; i++)
    {
      x = ghost_x + vectors[i][0];
      y = ghost_y + vectors[i][1];

      dx = x - ghost->target.x;
      dy = y - ghost->target.y;
      
      decisions[i].distance = (dx*dx) + (dy*dy); /* Leave distances as squares */
      decisions[i].valid = 1;
    }

    /* Rule 3 - trim options
     *
     * Discard the reverse direction.
     * If not heading into a tunnel, pick only the open ways.
     * For tunnels, we just get sucked in.
     * For 100% emulation of the arcade game, there are 4 special
     * locations where the ghosts cannot turn up or down if in SCATTER
     * or CHASE mode too...
     */
    switch (ghost->direction)
    {
    case UP:
      decisions[DOWN-1].valid = 0;
    break;

    case RIGHT:
      decisions[LEFT-1].valid = 0;
    break;

    case DOWN:
      decisions[UP-1].valid = 0;
    break;

    case LEFT:
      decisions[RIGHT-1].valid = 0;
    break;
    }

    /* If we're about to enter the tunnel, commit to it */
    if (ghost_y == 16)
    {
      if ((ghost_x == 0) && (ghost->direction == LEFT))
      {
        ghost->in_tunnel = 1;
        direction = LEFT;
      }
      else if ((ghost_x == 27) && (ghost->direction == RIGHT))
      {
        ghost->in_tunnel = 1;
        direction = RIGHT;
      }
    }

    /* Otherwise, eliminate closed off options */
    if (direction == NEUTRAL)
    {
      for (i=0; i<4; i++)
      {
        if (decisions[i].valid)
        {
          x = ghost_x + vectors[i][0];
          y = ghost_y + vectors[i][1];

          if (!IS_CLEAR_TO_MOVE_HERE(x,y))
          {
            decisions[i].valid = 0;
          }
        }
      }

      /* Look for special places where vertical turns are pre-cluded */
      if (ghost->mode <= CHASE_MODE)
      {
        if ((ghost_x == 12) || (ghost_x == 15))
        {
          if ((ghost_y == 13) || (ghost_y == 25))
          {
            decisions[UP-1].valid = 0;
          }
        }
      }

      /* Rule 5 move in the shortest direction if not alread picked above */
      for (i=0; i<4; i++)
      {
        if (decisions[i].valid && (decisions[i].distance < shortest))
        {
          direction = i+1;
          shortest = decisions[i].distance;
        }
      }
    }

    /* Latch direction */
    ghost->direction = direction;

    switch (direction)
    {
    case UP:
      ghost->direction_x = 0;
      ghost->direction_y = -1;
    break;

    case RIGHT:
      ghost->direction_x = 1;
      ghost->direction_y = 0;
    break;

    case DOWN:
      ghost->direction_x = 0;
      ghost->direction_y = 1;
    break;

    case LEFT:
      ghost->direction_x = -1;
      ghost->direction_y = 0;
    break;

    default:
      ASSERT (0);
    }
  }

  /* Update sprite with our new position */
  ghost->sprite->scr_x = INT(ghost->x) - (28/2);
  ghost->sprite->scr_y = INT(ghost->y) - (24/2);

  if (ghost->mode != EYE_MODE)
  {
    ghost->sprite->frames = 2;
  }

  if (ghost->direction_x < 0)
  {
    if (ghost->mode == EYE_MODE)
    {
      ghost->sprite->start_frame = 27;
    }
    else
    {
      ghost->sprite->start_frame = 0;
    }
  }
  else if (ghost->direction_x > 0)
  {
    if (ghost->mode == EYE_MODE)
    {
      ghost->sprite->start_frame = 25;
    }
    else
    {
      ghost->sprite->start_frame = 2;
    }
  }
  else if (ghost->direction_y < 0)
  {
    if (ghost->mode == EYE_MODE)
    {
      ghost->sprite->start_frame = 24;
    }
    else
    {
      ghost->sprite->start_frame = 4;
    }
  }
  else if (ghost->direction_y > 0)
  {
    if (ghost->mode == EYE_MODE)
    {
      ghost->sprite->start_frame = 26;
    }
    else
    {
      ghost->sprite->start_frame = 6;
    }
  }

  if (ghost->mode == FRIGHTENED_MODE)
  {
    ghost->sprite->start_frame += 8 + 8*ghost->flash;
  }
}

/*
 * Execute an about turn for a ghost (mode change)
 */
static void move_ghost_in_reverse (ghost_t *ghost)
{
  /* Clear flag */
  ghost->reverse = 0;

  if (ghost->direction_x)
  {
    int x = INT(ghost->x)/20;
    int y = INT(ghost->y)/16;

    ASSERT(ghost->direction_y == 0);

    if (((ghost->direction == RIGHT) && IS_CLEAR_TO_MOVE_LEFT(x,y)) ||
        ((ghost->direction == LEFT) && IS_CLEAR_TO_MOVE_RIGHT(x,y)))
    {
      ghost->direction_x = -ghost->direction_x;
      ghost->direction  ^= 6;     /* flip between left & right */
    }
  }
  else if (ghost->direction_y)
  {
    int x = INT(ghost->x)/20;
    int y = INT(ghost->y)/16;

    ASSERT(ghost->direction_x == 0);

    if (((ghost->direction == UP) && IS_CLEAR_TO_MOVE_DOWN(x,y)) ||
        ((ghost->direction == DOWN) && IS_CLEAR_TO_MOVE_UP(x,y)))
    {
      ghost->direction_y = -ghost->direction_y;
      ghost->direction  ^= 2;     /* flip between up & down */
    }
  }

  return;
}

/*
 * Move a ghost through the tunnel
 */
static void move_ghost_in_tunnel (ghost_t *ghost)
{
  /* Move through tunnel */
  ASSERT (ghost->direction_y == 0);

  if (ghost->direction_x < 0)
  {
    ghost->x -= ghost->speed;

    if (ghost->x <= FIXED(-4*20)) /* Disappeared off to the left */
    {
      ghost->x = FIXED((28+4)*20);
    }
    else if ((INT(ghost->x) > 0) && (INT(ghost->x) <= (27*20)))
    {
      ghost->x = FIXED(27*20);
      ghost->in_tunnel = 0;  /* Emerged from right */
      ghost->direction_x = 0;
    }
  }
  else
  {
    ghost->x += ghost->speed;
    if (ghost->x >= FIXED((28+4)*20)) /* Disappeared off to the right */
    {
      ghost->x = FIXED(-4*20);
    }
    else if ((INT(ghost->x) > 0) && (INT(ghost->x) <= 10))
    {
      ghost->x = FIXED(10);
      ghost->in_tunnel = 0;  /* Emerged from left */
      ghost->direction_x = 0;
    }
  }

  ghost->sprite->scr_y = INT(ghost->y) - (24/2);
  ghost->sprite->scr_x = INT(ghost->x) - (28/2);

  return;
}

/*
 * Movement rules for a ghost in the house
 *
 * 1 if dot count is not zero, bounce up & down.
 * 2 if dot count is zero, start movement out...
 * 
 * Movement out:
 *    if not on centre V line, move to that position
 *    once on both lines, glide up till we're out
 *    once out, clear in house flag & move of in a rando direction.
 */

void move_ghost_in_house (ghost_t *ghost)
{
  int ghost_x = INT(ghost->x);

  if (ghost->dot_count)
  {
    ASSERT(ghost->direction_x == 0);

    /* Trapped in house, so bounce up & down.... */
    if (ghost->direction_y < 0)
    {
      ghost->y -= ghost->speed;
      if (INT(ghost->y) <= ((15*16) + (24/2)))
      {
        ghost->direction = DOWN;
        ghost->direction_y = 1;
        ghost->sprite->start_frame = 6;
      }
    }
    else
    {
      ghost->y += ghost->speed;
      if (INT(ghost->y) >= ((17*16) + (24/2)))
      {
        ghost->direction = UP;
        ghost->direction_y = -1;
        ghost->sprite->start_frame = 4;
      }
    }

    ghost->sprite->scr_x = INT(ghost->x) - (28/2);
    ghost->sprite->scr_y = INT(ghost->y) - (24/2);

    return;
  }

  /* We can exit... */
  if (ghost_x < (14 * 20))
  {
    /* Need to drift right */
    ghost->direction_y = 0;
    ghost->direction_x = 1;
    ghost->direction   = RIGHT;
    ghost->x += ghost->speed;
    ghost->sprite->start_frame = 2;

    if (INT(ghost->x) >= (14*20))
    {
      ghost->x = FIXED (14*20);
      ghost->direction_x = 0;
      ghost->direction_y = -1;
      ghost->direction   = UP;
    }
  }
  else if (ghost_x > (14 * 20))
  {
    /* Need to drift left */
    ghost->direction_x = -1;
    ghost->direction_y = 0;
    ghost->direction   = LEFT;
    ghost->x -= ghost->speed;
    ghost->sprite->start_frame = 0;

    if (INT(ghost->x) <= (14*20))
    {
      ghost->x = FIXED (14*20);
      ghost->direction_x = 0;
      ghost->direction_y = -1;
      ghost->direction   = UP;
    }
  }
  else
  {
    /* Move up & out of ghost house */

    ghost->direction_x = 0;
    ghost->direction_y = -1;
    ghost->direction   = UP;
    ghost->y -= ghost->speed;
    ghost->sprite->start_frame = 6;

    if (INT(ghost->y) <= ((13*16)+8))
    {
      ghost->y = FIXED((13*16)+8);
      ghost->direction_y = 0;
      ghost->direction_x = (rand() & 1) ? -1 : 1;
      ghost->direction = (ghost->direction_x < 0) ? LEFT : RIGHT;
      ghost->reverse   = 0;
      ghost->in_house  = 0;  /* We've left */
    }
  }

  ghost->sprite->scr_y = INT(ghost->y) - (24/2);
  ghost->sprite->scr_x = INT(ghost->x) - (28/2);

  return;
}

/*
 * Main move ghost routine
 */

void move_ghost (int gh)
{
  static target_t scatter_targets[4] = 
  {
    { 26,  1 },  /* Blinky */
    {  2,  1 },  /* Pinky */
    { 26, 33 },  /* Inky */
    {  2, 33 }   /* Clyde */
  };
  ghost_t *ghost = &ghosts[gh];

  /* If in ghost house & dot count is zero, move up till we're not */
  if (ghost->in_house) 
  {
    move_ghost_in_house (ghost);
    return;
  }

  /* If in the tunnel, complete the tunnel transition */
  if (ghost->in_tunnel)
  {
    move_ghost_in_tunnel (ghost);
    return;
  }

  /* If there's been a mode change, execute the reverse */
  if (ghost->reverse)
  {
    move_ghost_in_reverse (ghost);
  }

  switch (ghost->mode)
  {
  case SCATTER_MODE:
    ghost->target = scatter_targets[gh];
    move_to_target (ghost);
  break;

  case CHASE_MODE:
    switch (gh)
    {
    case 0: /* blinky */
      ghost->target.x = INT(pacman.x)/20;
      ghost->target.y = INT(pacman.y)/16;
    break;

    case 1: /* pinky */
      ghost->target.x = INT(pacman.x)/20;
      ghost->target.y = INT(pacman.y)/16;
      switch (pacman.sprite->start_frame)
      {
      case 0:                   /* up */
        ghost->target.y -= 4;
      break;

      case 4:
        ghost->target.x += 4;   /* right */
      break;

      case 8:                   /* down */
        ghost->target.y += 4;
      break;

      case 12:                  /* left */
        ghost->target.x -= 4;
      break;
      }
    break;

    case 2: /* inky */
    {
      int dx, dy;

      ghost->target.x = INT(pacman.x)/20;
      ghost->target.y = INT(pacman.y)/16;
      switch (pacman.sprite->start_frame)
      {
      case 0:                   /* up */
        ghost->target.y -= 2;
      break;

      case 4:                   /* right */
        ghost->target.x += 2;
      break;

      case 8:                   /* down */
        ghost->target.y += 2;
      break;

      case 12:                  /* left */
        ghost->target.x -= 2;
      break;
      }
      dx = INT(ghosts[0].x)/20 - ghost->target.x;
      dy = INT(ghosts[0].y)/16 - ghost->target.y;
      ghost->target.x += 2*dx;
      ghost->target.y += 2*dy;
    }
    break;

    case 3: /* clyde */
    {
      int dx, dy;
      dx = INT(pacman.x)/20 - (INT(ghost->x)/20);
      dy = INT(pacman.y)/16 - (INT(ghost->y)/16);
      if ((dx*dx) + (dy*dy) < 64)
      {
        ghost->target = scatter_targets[gh];
      }
      else
      {
        ghost->target.x = INT(pacman.x)/20;
        ghost->target.y = INT(pacman.y)/16;
      }
    }
    break;
    }
    move_to_target (ghost);
  break;

  case FRIGHTENED_MODE:
    ghost->target.x = rand() % 28;
    ghost->target.y = rand() % 35;

    move_to_target (ghost);
  break;

  case EYE_MODE:
    {
      int ghost_x = INT(ghost->x);
      int ghost_y = INT(ghost->y);

      if (time_after (time_now(), ghost->head_home_time))
      {
        ghost->target.x = 13;
        ghost->target.y = 13;

        /* If we're at the centre of the entrance, go in */
        if (((ghost_x >= 276) && (ghost_x <= 284)) && (ghost_y/16 == 13))
        {
          ghost->entering_house = 1;
        }

        if (ghost->entering_house)
        {
          if (ghost_y/16 == 16)
          {
            ghost->mode           = ghost->old_mode;
            ghost->in_house       = 1;
            ghost->entering_house = 0;
            ghost->speed          = ghost->normal_speed;
            if ((gh == 0) && elroy_mode)
            {
              ghost->speed = ghost->elroy_speed[elroy_mode-1];
              ghost->mode  = CHASE_MODE;
            }
          }
          else
          {
            ghost->direction_y = 1;
            ghost->y += ghost->speed;
            ghost->sprite->scr_y = INT(ghost->y) - (24/2);
            ghost->sprite->scr_x = INT(ghost->x) - (28/2);
          }
        }
        else
        {
          move_to_target (ghost);
        }
      }
    }
  break;
  }
}

/*
 * Periodic timer that fires to force the ghosts out of the
 * ghost house, if they've not already left.
 */
static void dot_timer_callback (osplus_timer_t *timer, void *p)
{
  int i;
  (void)p;
  (void)timer;

  if (!died)
  {
    task_lock();
    for (i=0; i<4; i++)
    {
      ghosts[i].dot_count = 0;
    }
    task_unlock();
  }
}

/*
 * Periodic timer that fires when the ghosts are in 'frightened' mode.
 * 1st time we fire the ghosts have been blue for a while.
 * We arrange for the timer to fire more freqently to make them flash
 * white
 */
static void fright_timer_callback (osplus_timer_t *timer, void *p)
{
  int i;
  (void)p;
  (void)timer;

  if (!died)
  {
    if (fright_flashes == 0)
    {
      /* Start flashing process */
      fright_flashes = 1;
      for (i=0; i<4; i++)
      {
        ghosts[i].flash = 1;
      }
      osplus_timer_period_set (fright_timer, time_ticks_per_sec()/4);
      osplus_timer_start (fright_timer);
    }
    else if (fright_flashes < (level_info[level[player]].flashes*2))
    {
      /* Continue flashing process */
      fright_flashes++;
      for (i=0; i<4; i++)
      {
        if (ghosts[i].mode == FRIGHTENED_MODE)
        {
          ghosts[i].flash ^= 1;
        }
      }
      osplus_timer_period_set (fright_timer, time_ticks_per_sec()/4);
      osplus_timer_start (fright_timer);
    }
    else
    {
      /* Exit flash mode */
      for (i=0; i<4; i++)
      {
        if (ghosts[i].mode == FRIGHTENED_MODE)
        {
          ghosts[i].mode    = ghosts[i].old_mode;
          ghosts[i].reverse = 1;
          ghosts[i].speed   = ((i == 0) && elroy_mode) ? ghosts[i].elroy_speed[elroy_mode-1] : ghosts[i].normal_speed;
          ghosts[i].flash   = 0;
        }
      }
      dead_ghost_counter = 0;

      fright_flashes = 0;

      /* Restart ghost mode timer */
      osplus_timer_start (ghost_timer);

      /* Back to normal speed */
      pacman.speed = CALC_SPEED(MAX_PACMAN_SPEED, level_info[level[player]].pacman_speed);
    }
  }
}

/*
 * Periodic timer that fires to change the ghost modes between
 * chase and scatter.
 */
static void ghost_timer_callback (osplus_timer_t *timer, void *p)
{
  int i;

  (void)p;
  (void)timer;

  if (!died)
  {
    if (ghost_timer_tick < 7)
    {
      ghost_timer_tick++;
    }

    for (i=0; i<4; i++)
    {
      if ((ghosts[i].mode <= CHASE_MODE) && (ghosts[i].in_house == 0))
      {
        if (elroy_mode && (i==0))
        {
          ghosts[i].mode = CHASE_MODE; /* Elroy stays in chase mode */
        }
        else
        {
          ghosts[i].mode ^= 1; /* Flip between scatter & chase */
        }
        ghosts[i].reverse = 1; /* Reverse direction */
      }
    }

    /* Restart timer if more changes to come */
    if (ghost_timer_tick < 7)
    {
      int time;

      if ((ghost_timer_tick & 1) == 0)
      {
        time = ghost_time_info->scatter_times[ghost_timer_tick/2];
      }
      else
      {
        time = ghost_time_info->chase_times[ghost_timer_tick/2];
      }

      if (time)
      {
        osplus_timer_period_set (timer, time * time_ticks_per_sec());
      }
      else
      {
        osplus_timer_period_set (timer, time_ticks_per_sec()/60);
      }

      osplus_timer_start (ghost_timer);
    }
  }
}

/*
 * Note on joystick reading:
 * in the original game the joystick could be one direction (up,down,left,right)
 * or neutral. With the analog stick we get multiple directions, so we pick the
 * biggest.
 *
 * pacman rules:
 * 
 * 1) always moving in the direction he's facing, unless hard up against a wall
 * 2) we don't wait to be on the center line of a grid to change direction - we
 *    let him turn and move before this (gives pacman an edge over the ghosts who
 *    must wait for the center line).
 * 3) if we're going through the tunnel, keep going till we emerge.
 *
 * pacman's (x,y) co-ordinates and speed are in fixed point format, so we can move
 * fractions of pixels.
 * pacman's (x,y) co-oridinate is for his centre.
 * Characters are 20x16, so the centre line is when ((x % 10) == 0) && (x % 20) != 0).
 * For y its ((y % 8) == 0) && (y % 16 != 0)).
 */

void move_pacman (void)
{
  int x, y;
  int pac_x, pac_y;

  /*
   * Workout where are we (the centre of pacman).
   */
  pac_x = INT(pacman.x);
  pac_y = INT(pacman.y);
  x = (pac_x / 20);
  y = (pac_y / 16);

  /*
   * If he's in the tunnel, he stays there till he's out.
   */
  if (pacman.in_tunnel)
  {
    ASSERT (pacman.direction_y == 0);
    ASSERT (pacman.direction_x);
    ASSERT (IS_CENTRE_Y(pac_y));

    if (pacman.direction_x < 0)
    {
      /* Move left through tunnel */

      pacman.x -= pacman.speed;

      if ((INT(pacman.x) / 20) <= -1) /* Disappeared off to the left */
      {
        pacman.x = FIXED((28+1)*20);  /* Move to right */
      }
      else if (((INT(pacman.x)/20) > 0) && ((INT(pacman.x)/20) <= 27))
      {
        pacman.in_tunnel = 0;        /* Emerged from right */
      }
    }
    else
    {
      /* Move right through tunnel */
      pacman.x += pacman.speed;

      if ((INT(pacman.x)/20) >= (28+1)) /* Disappeared off to the right */
      {
        pacman.x = FIXED(-1*20);        /* Move to left */
      }
      else if (((INT(pacman.x)/20) >= 0) && ((INT(pacman.x)/20) <= 1))
      {
        pacman.in_tunnel = 0;           /* Emerged from left */
      }
    }

    pacman.sprite->scr_x = INT(pacman.x) - (28/2);
    pacman.sprite->scr_y = INT(pacman.y) - (24/2);

    return;
  }

  /*
   * Not in the tunnel, so we need to handle the normal movement stuff.
   * He will keep moving in the direction he's going, till he is blocked.
   * Our aim is to glide from char centre line to char centre line. We handle
   * X & Y motion independently. Unlike ghosts (who must on the centre line before
   * considering their next move) we let pacman move in one of the perpendicular
   * directions as soon as see that the square above is clear.
   * 
   * 1st job is to check the joy stick direction, and see if we need to change his
   * direction (X or Y).
   */
  switch (joy_direction)
  {
  case UP:
    if (IS_CLEAR_TO_MOVE_UP(x,y))
    {
      if (IS_CENTRE_X(pac_x))
      {
        pacman.direction_x = 0;          /* On centre line, so no more X motion */
      }
      else if (IS_LEFT_OF_CENTRE(pac_x)) /* Need to move right to centre up */
      {
        pacman.direction_x = 1;
      }
      else
      {
        pacman.direction_x = -1;         /* Need to move left to centre up */
      }

      pacman.direction_y = -1;           /* We're now heading up */
      pacman.sprite->start_frame = 0;    /* Facing up picture */
    }
  break;

  case RIGHT:
    if (IS_CLEAR_TO_MOVE_RIGHT(x,y))
    {
      if (IS_CENTRE_Y(pac_y))
      {
        pacman.direction_y = 0;          /* On centre line, so no more Y motion */
      }
      else if (IS_ABOVE_CENTRE(pac_y))
      {
        pacman.direction_y = 1;          /* Need to move down to centre up */
      }
      else
      {
        pacman.direction_y = -1          /* Need to move up to centre up */;
      }
      pacman.direction_x = 1;            /* Now heading right */
      pacman.sprite->start_frame = 4;    /* Facing right picture */
    }
  break;

  case DOWN:
    if (IS_CLEAR_TO_MOVE_DOWN(x,y))
    {
      if (IS_CENTRE_X(pac_x))
      {
        pacman.direction_x = 0;          /* On centre line, so no more X motion */
      }
      else if (IS_LEFT_OF_CENTRE(pac_x))
      {
        pacman.direction_x = 1;          /* Need to move right to centre up */
      }
      else
      {
        pacman.direction_x = -1;         /* Need to move left to centre up */
      }
      pacman.direction_y         = 1;    /* Now heading down */
      pacman.sprite->start_frame = 8;    /* Facing down picture */
    }
  break;

  case LEFT:
    if (IS_CLEAR_TO_MOVE_LEFT(x,y))
    {
      if (IS_CENTRE_Y(pac_y))
      {
        pacman.direction_y = 0;          /* On centre line, so no more Y motion */
      }
      else if (IS_ABOVE_CENTRE(pac_y))
      {
        pacman.direction_y = 1;          /* Need to move down to centre up */
      }
      else
      {
        pacman.direction_y = -1;         /* Need to move up to centre up */
      }
      pacman.direction_x = -1;           /* Now heading left */
      pacman.sprite->start_frame = 12;   /* Facing left picture */
    }
  break;

  case NEUTRAL:
  break;

  default:
    ASSERT (0);
  }

  /*
   * Move in current direction(s) (if we can)
   */
move_x:
  switch (pacman.direction_x)
  {
  case -1:
    /* Going left */
    if (IS_CENTRE_X(pac_x))
    {
      if ((x == 0) && (y == 16))
      {
        pacman.in_tunnel = 1;         /* Entering tunnel */
        pacman.x -= pacman.speed;
      }
      else if (IS_CLEAR_TO_MOVE_LEFT(x,y))
      {
        pacman.x -= pacman.speed;     /* Carry on */
      }
      else
      {
        pacman.direction_x = 0;      /* Stop */
      }
    }
    else if (IS_LEFT_OF_CENTRE(pac_x))
    {
      if (IS_CLEAR_TO_MOVE_LEFT(x,y))
      {
        pacman.x -= pacman.speed;     /* Carry on */
      }
      else
      {
        /* Need to backtrack */
        pacman.direction_x = 1;
        goto move_x;
      }
    }
    else
    {
      /* If we will cross the centre line, snap to centre line */
      int new_x = pacman.x - pacman.speed;
      int int_x = INT(new_x);

      if (IS_LEFT_OF_CENTRE(int_x))
      {
        new_x = int_x + (10-(int_x%20));
        new_x = FIXED(new_x);
      }

      pacman.x = new_x;
    }
  break;

  case 0:
    /* Stationary */
  break;

  case 1:
    /* Going right */
    if (IS_CENTRE_X(pac_x))
    {
      if ((x == 27) && (y == 16))
      {
        pacman.in_tunnel = 1;         /* Entering tunnel */
        pacman.x += pacman.speed;
      }
      else if (IS_CLEAR_TO_MOVE_RIGHT(x,y))
      {
        pacman.x += pacman.speed;     /* Carry on */
      }
      else
      {
        pacman.direction_x = 0;      /* Stop */
      }
    }
    else if (IS_RIGHT_OF_CENTRE(pac_x))
    {
      if (IS_CLEAR_TO_MOVE_RIGHT(x,y))
      {
        pacman.x += pacman.speed;     /* Carry on */
      }
      else
      {
        /* Need to backtrack */
        pacman.direction_x = -1;
      }
    }
    else
    {
      /* If we will cross the centre line, snap to centre line */
      int new_x = pacman.x + pacman.speed;
      int int_x = INT(new_x);

      if (IS_RIGHT_OF_CENTRE(int_x))
      {
        new_x = int_x + (20-(int_x%20)-10);
        new_x = FIXED(new_x);
      }

      pacman.x = new_x;
    }
  break;
  }

move_y:
  switch (pacman.direction_y)
  {
  case -1:
    /* Going up */
    if (IS_CENTRE_Y(pac_y))
    {
      if (IS_CLEAR_TO_MOVE_UP(x,y))
      {
        pacman.y -= pacman.speed;     /* Carry on */
      }
      else
      {
        pacman.direction_y = 0;      /* Stop */
      }
    }
    else if (IS_ABOVE_CENTRE(pac_y))
    {
      if(IS_CLEAR_TO_MOVE_UP(x,y))
      {
        pacman.y -= pacman.speed;     /* Carry on */
      }
      else
      {
        /* Need to backtrack */
        pacman.direction_y = 1;
        goto move_y;
      }
    }
    else
    {
      /* If we will cross the centre line, snap to centre line */
      int new_y = pacman.y - pacman.speed;
      int int_y = INT(new_y);

      if (IS_ABOVE_CENTRE(int_y))
      {
        new_y = int_y + (8-(int_y%16));
        new_y = FIXED(new_y);
      }

      pacman.y = new_y;
    }
  break;

  case 0:
    /* Stationary */
  break;

  case 1:
    /* Going down */
    if (IS_CENTRE_Y(pac_y))
    {
      if (IS_CLEAR_TO_MOVE_DOWN(x,y))
      {
        pacman.y += pacman.speed;     /* Carry on */
      }
      else
      {
        pacman.direction_y = 0;      /* Stop */
      }
    }
    else if (IS_BELOW_CENTRE(pac_y))
    {
      if (IS_CLEAR_TO_MOVE_DOWN(x,y))
      {
        pacman.y += pacman.speed;     /* Carry on */
      }
      else
      {
        /* Need to back track */
        pacman.direction_y = -1;
        goto move_y;
      }
    }
    else
    {
      /* If we will cross the centre line, snap to centre line */
      int new_y = pacman.y + pacman.speed;
      int int_y = INT(new_y);

      if (IS_BELOW_CENTRE(int_y))
      {
        new_y = int_y + (16-(int_y%16)-8);
        new_y = FIXED(new_y);
      }

      pacman.y = new_y;
    }
  break;
  }

  /* Update sprite with our new position */
  pacman.sprite->scr_x = INT(pacman.x) - (28/2);
  pacman.sprite->scr_y = INT(pacman.y) - (24/2);

  /* Our new location */
  pac_x = INT(pacman.x);
  pac_y = INT(pacman.y);
  x = (pac_x / 20);
  y = (pac_y / 16);

  /* If we've stopped, stop animation */
  if ((pacman.direction_x) == 0 && (pacman.direction_y == 0))
  {
    pacman.sprite->frames = 1;

    /*
     * Debug checks:
     * If we're stopped then:
     * 1 We're on X & Y centre lines
     * 2 We're over a space or a dot
     */
    ASSERT (IS_CENTRE_X(pac_x));
    ASSERT (IS_CENTRE_Y(pac_y));
    ASSERT ((TILE_AT(x,y) == ' ') || (TILE_AT(x,y) == '.') || (TILE_AT(x,y) == '@'));
  }
  else
  {
    pacman.sprite->frames = 4;
  }


  /*
   * Check for dots
   */
  if (IS_DOT_HERE(x,y))
  {
    audio_msg_t *audio_msg;
    char_msg_t  *char_msg;
    int i;
    int skip_rest_of_dot_counts = 0;

    /* At a dot or a power pill */
    play_field[x + (y * 28)] = ' ';

    char_msg = message_claim_timeout (char_queue, TIMEOUT_INFINITY);
    char_msg->x = x;
    char_msg->y = y;
    char_msg->ch = ' ';

    message_send (char_queue, (void *)char_msg);

    audio_msg = message_claim_timeout (audio_queue, TIMEOUT_INFINITY);
    audio_msg->cmd    = PLAY_SAMPLE;
    audio_msg->sample = 4;
    audio_msg->sem    = 0;
    audio_msg->skip_if_playing = 1;

    message_send (audio_queue, (void *)audio_msg);

    /*
     * Process dot counts in individual ghosts - dictate when ghosts
     * exit the ghost house
     */
    task_lock();                     /* Serialise with dot_timer */
    for (i=0; (i<4) && !skip_rest_of_dot_counts; i++)
    {
      if (ghosts[i].in_house && !skip_rest_of_dot_counts)
      {
        if (ghosts[i].dot_count > 0)
        {
          ghosts[i].dot_count--;
          skip_rest_of_dot_counts = 1; /* Don't process more ghost dot counts */
        }
      }
    }
    task_unlock();

    if (initial_maze[x + (y * 28)] == '.')
    {
      add_score (10);
    }
    else
    {
      /*
       * Ate a power pill - ghosts are becoming scared!
       */
      if (level_info[level[player]].fright_time)
      {
        osplus_timer_stop (ghost_timer);

        for (i=0; i<4; i++)
        {
          if (ghosts[i].mode <= CHASE_MODE) /* Only scared if in scatter or chase mode */
          {
            ghosts[i].old_mode = ghosts[i].mode;
            ghosts[i].mode     = FRIGHTENED_MODE;
            ghosts[i].reverse  = 1;
            ghosts[i].speed    = ghosts[i].fright_speed;
            ghosts[i].flash    = 0;
          }
          else if (ghosts[i].mode == FRIGHTENED_MODE) /* If already frightened */
          {
            ghosts[i].reverse  = 1;
            ghosts[i].flash    = 0;
          }
        }

        fright_flashes = 0;
        osplus_timer_period_set (fright_timer, time_ticks_per_sec () * level_info[level[player]].fright_time);
        osplus_timer_start (fright_timer);

        pacman.speed = CALC_SPEED(MAX_PACMAN_SPEED, level_info[level[player]].super_pacman_speed);
      }

      add_score (50);
    }

    dots--;

    /*
     * First bonus after 70 dots (174 remaining)
     * Second after 100 more dots (170 eaten, 74 remaining)
     */
    if (!bonus_active)
    {
      if ((dots == 174) || (dots == 74))
      {
        bonus_active = 1;
        bonus_expired = time_plus (time_now(), time_ticks_per_sec() * 10);
        draw_bonus ();
      }
    }

    if (dots == 0)
    {
      level_cleared = 1;
    }

    /* Should Blinky turn into Elroy now? */
    if ((dots <= level_info[level[player]].elroy_2_dots_left) && (elroy_mode == 1))
    {
      ghosts[0].normal_speed = ghosts[0].elroy_speed[1];
      elroy_mode = 2;
    }
    else if ((dots <= level_info[level[player]].elroy_1_dots_left) && (elroy_mode == 0))
    {
      ghosts[0].normal_speed = ghosts[0].elroy_speed[0];
      elroy_mode = 1;
    }

    /* Slow down for spots */
    pacman.slow_flag = 1; /* Don't move next time */
  }
}

void move_sprites (void)
{
  int i;

  /*
   * Move the sprites
   * Is the pacman in the middle of move? If so continue....
   */
  if (pacman.slow_flag == 0)
  {
    move_pacman ();
  }
  else
  {
    pacman.slow_flag = 0;
  }

  for (i=0; i<4; i++)
  {
    move_ghost (i);
  }

  /* Did pacman hit the bonus ? */
  if (bonus_active)
  {
    if (time_after (time_now(), bonus_expired))
    {
      bonus_active = 0;
    }
    else if ((INT(pacman.y) == (19*16+8)) &&
             ((INT(pacman.x) >= (13*20+17)) &&
              (INT(pacman.x) <= (14*20+3))))
    {
      audio_msg_t *audio_msg;

      bonus_active = 0;
      add_score (level_info[level[player]].bonus_points);

      audio_msg = message_claim_timeout (audio_queue, TIMEOUT_INFINITY);
      audio_msg->cmd    = PLAY_SAMPLE;
      audio_msg->sample = 4;
      audio_msg->sem    = 0;
      audio_msg->skip_if_playing = 1;

      message_send (audio_queue, (void *)audio_msg);
    }
  }

  /* Did pacman hit a ghost */
  for (i=0; i<4; i++)
  {
    int pac_x   = INT(pacman.x);
    int pac_y   = INT(pacman.y);
    int ghost_x = INT(ghosts[i].x);
    int ghost_y = INT(ghosts[i].y);

    if ((ABS (pac_x - ghost_x) < 8) && (ABS (pac_y - ghost_y) < 8))
    {
      /* If ghost frightened - kill it */
      if (ghosts[i].mode == FRIGHTENED_MODE)
      {
        ghosts[i].mode = EYE_MODE;

        /* Change sprite to the score for 1 second, then head home */
        ghosts[i].head_home_time = time_plus (time_now(), time_ticks_per_sec());
        ghosts[i].sprite->frames = 1;
        ghosts[i].sprite->start_frame = 28 + dead_ghost_counter;
        add_score (ghost_scores[dead_ghost_counter++]);
      }
      else if (ghosts[i].mode != EYE_MODE)
      {
        died = 1;
      }
    }
  }
}

void game_task (void *p)
{
  printf ("Game task running\n");
  (void)p;

  while (1==1)
  {
    task_delay (time_ticks_per_sec() / 60);
    if (!died)
    {
      move_sprites ();
    }
  }
}

static void draw_player (int text)
{
  if (player)
  {
    if (text)
    {
      draw_char (21,0,'l');
      draw_char (22,0,'e');
      draw_char (23,0,' ');
      draw_char (24,0,'m');
      draw_char (25,0,'a');
      draw_char (26,0,'n');
      draw_char (27,0,'s');
    }
    else
    {
      draw_char (21,0,' ');
      draw_char (22,0,' ');
      draw_char (23,0,' ');
      draw_char (24,0,' ');
      draw_char (25,0,' ');
      draw_char (26,0,' ');
      draw_char (27,0,' ');
    }
  }
  else
  {
    if (text)
    {
      draw_char (1,0,'b');
      draw_char (2,0,'r');
      draw_char (3,0,'i');
      draw_char (4,0,'s');
      draw_char (5,0,'t');
      draw_char (6,0,'o');
      draw_char (7,0,'l');
    }
    else
    {
      draw_char (1,0,' ');
      draw_char (2,0,' ');
      draw_char (3,0,' ');
      draw_char (4,0,' ');
      draw_char (5,0,' ');
      draw_char (6,0,' ');
      draw_char (7,0,' ');
    }
  }
}

static void start_screen (void)
{
  int x,y,i;
  int demo_state;
  int expired[4] = {0};
  int expiring[4] = {0};
  osclock_t expire_time[4] = {0};

  lives[0] = 0;
  lives[1] = 0;
  dots     = 0;
  draw_lives_and_bonus ();

  for (y=0; y<35; y++)
  {
    for (x=0; x<28; x++)
    {
      unsigned char ch = start_text[x+(y*28)];
      
      draw_char (x, y, ch);
    }
  }

  draw_scores();

  draw_bitmap (&blinky_r_0, (4+4)*20, (5+1)*16);
  draw_bitmap (&pinky_r_0,  (4+4)*20, (8+1)*16);
  draw_bitmap (&inky_r_0,   (4+4)*20, (11+1)*16);
  draw_bitmap (&clyde_r_0,  (4+4)*20, (14+1)*16);

  /* demo state:
   * 0 - setup for a new pass
   * 1 - heading left to hit the dot
   * 2 - ate dot, pacman chasing now
   */
  demo_state = 0;

  while (1)
  {
    semaphore_wait_timeout (sync_sem, TIMEOUT_INFINITY);
    frame++;

    if (joy_buttons)
    {
      break;
    }

    /* Remove sprites */
    undraw_sprite (&pacman_sprite);
    undraw_sprite (&clyde_sprite);
    undraw_sprite (&inky_sprite);
    undraw_sprite (&pinky_sprite);
    undraw_sprite (&blinky_sprite);

    /* what next */
    switch (demo_state)
    {
    case 0: /* setup */
      expired[0]  = expired[1]  = expired[2]  = expired[3] = 0;
      expiring[0] = expiring[1] = expiring[2] = expiring[3] = 0;
      pacman.x = FIXED(32*20);
      pacman.y = FIXED(17*16)-4;
      pacman.speed = CALC_SPEED(MAX_PACMAN_SPEED,65);

      pacman_sprite.frames = 4;
      pacman_sprite.start_frame = 12;
      for (i=0; i<4; i++)
      {
        ghosts[i].x = FIXED(36*20 + (i*28));
        ghosts[i].y = FIXED(17*16)-4;
        ghosts[i].speed = CALC_SPEED(MAX_GHOST_SPEED,(70-i));
      }
      ghosts[0].sprite = &blinky_sprite;
      blinky_sprite.start_frame = 0;
      blinky_sprite.frames = 2;
      ghosts[1].sprite = &pinky_sprite;
      pinky_sprite.start_frame = 0;
      pinky_sprite.frames = 2;
      ghosts[2].sprite = &inky_sprite;
      inky_sprite.start_frame = 0;
      inky_sprite.frames = 2;
      ghosts[3].sprite = &clyde_sprite;
      clyde_sprite.start_frame = 0;
      clyde_sprite.frames = 2;
      demo_state = 1;
      draw_char (2, 17, '@');
    break;

    case 1:
      /* Ghosts chasing */
      pacman.x -= pacman.speed;
      for (i=0; i<4; i++)
      {
        ghosts[i].x -= ghosts[i].speed;
      }
      if ((INT(pacman.x) / 20) == 1)
      {
        draw_char (2, 17, ' ');
        pacman_sprite.start_frame = 4;
        pacman.speed = CALC_SPEED(MAX_PACMAN_SPEED,70);
        demo_state = 2;
        pacman.speed = CALC_SPEED(MAX_PACMAN_SPEED,95);
        for (i=0; i<4; i++)
        {
          ghosts[i].sprite->start_frame = 10;
          ghosts[i].speed = CALC_SPEED(MAX_GHOST_SPEED,50);
        }
      }
    break;

    case 2:
      /* Pacman chasing */
      pacman.x += pacman.speed;
      for (i=0; i<4; i++)
      {
        if (!expired[i] && !expiring[i])
        {
          ghosts[i].x += ghosts[i].speed;

          if ((INT(pacman.x) / 20 == (INT(ghosts[i].x) / 20)))
          {
            expiring[i] = 1;
            expire_time[i] = time_plus (time_now(), time_ticks_per_sec());
            ghosts[i].sprite->start_frame = i + 28;
            ghosts[i].sprite->frames = 1;
          }
        }

        if (expiring[i] && time_after (time_now (), expire_time[i]))
        {
          expiring[i] = 0;
          expired[i] = 1;
        }
      }

      /* Re-start demo condition */
      if ((INT(pacman.x) / 20) == 32)
      {
        demo_state = 0;
      }
    break;
    }

    pacman_sprite.scr_x = INT(pacman.x);
    pacman_sprite.scr_y = INT(pacman.y);
    for (i=0; i<4; i++)
    {
      ghosts[i].sprite->scr_x = INT(ghosts[i].x);
      ghosts[i].sprite->scr_y = INT(ghosts[i].y);
    }

    /* Redraw sprites */
    if (!expired[0]) draw_sprite (&blinky_sprite);
    if (!expired[1]) draw_sprite (&pinky_sprite);
    if (!expired[2]) draw_sprite (&inky_sprite);
    if (!expired[3]) draw_sprite (&clyde_sprite);
    draw_sprite (&pacman_sprite);
  }

  undraw_sprite (&pacman_sprite);
  undraw_sprite (&clyde_sprite);
  undraw_sprite (&inky_sprite);
  undraw_sprite (&pinky_sprite);
  undraw_sprite (&blinky_sprite);
}


/*
 * Program entry point
 */
int main(void)
{
  void        *uncached;
  semaphore_t *music_sem;

  /*
   * Initialize the OS21 kernel
   */
  kernel_initialize(NULL);
  kernel_start();

  /*
   * Create the event group and the semaphore 
   */
  sync_sem = semaphore_create_fifo(0);
  ASSERT (sync_sem);
  music_sem = semaphore_create_fifo(0);
  ASSERT (music_sem);

  /*
   * Program up the gamma display
   */
  gamma_set_display();

  /*
   * Create charset & sprites
   */
  expand_chars();

  create_sprites();

  /*
   * Create timers
   */
  ghost_timer = osplus_timer_create (ghost_timer_callback, 0, osplus_timer_flags_one_shot, 0);
  ASSERT (ghost_timer);

  fright_timer = osplus_timer_create (fright_timer_callback, 0, osplus_timer_flags_one_shot, 0);
  ASSERT (fright_timer);

  dot_timer = osplus_timer_create (dot_timer_callback, 0, osplus_timer_flags_one_shot, 0);
  ASSERT (dot_timer);

  /*
   * Start USB stack
   */
  uncached = osplus_cache_safe_allocate (NULL, SCC_OSPLUS_NONCACHED_MEM_POOL_SIZE);
  ASSERT (uncached);
  uncached = OSPLUS_UNCACHED_ADDR(uncached);
  cache_purge_data_all ();
  osplus_uncached_register (uncached, SCC_OSPLUS_NONCACHED_MEM_POOL_SIZE);

  if (USBLINK_Initialize (uncached, SCC_OSPLUS_NONCACHED_MEM_POOL_SIZE) != 0)
  {
    printf ("ERROR: Failed to initialise the USB stack\n");
    return EXIT_FAILURE;
  }

  ASSERT ((audio_queue = message_create_queue (sizeof (audio_msg_t), 10)));
  ASSERT ((char_queue  = message_create_queue (sizeof (char_msg_t), 10)));

  task_priority_set (NULL, OS21_MAX_USER_PRIORITY);

  task_create (input_task, NULL, 32768, OS21_MAX_USER_PRIORITY-1, "input", 0);
  task_create (audio_task, NULL, 32768, OS21_MAX_USER_PRIORITY-1, "audio", 0);
  task_create (game_task , NULL, 32768, OS21_MAX_USER_PRIORITY-1, "game", 0);

  high_score = 0;

  /*
   * Main display loop
   *   Flip display buffer
   *   Wait signal from ISR that it is safe to draw in new buffer
   *   Signal tasks to move their sprites/stars
   *   Wait for them to have moved
   *   Redraw in their new positions
   */
  while (1)
  {
    score[0] = 0;
    score[1] = 0;
    level[0] = 0;
    level[1] = 0;

    want_sync_events = 1;
    died             = 1;
    bonus_active     = 0;
    bonus_sprite.start_frame = level_info[level[player]].bonus;

    start_screen ();

    lives[0] = 3;
    lives[1] = 3;
    player = 0;
    memcpy (saved_fields[0], initial_maze, sizeof(initial_maze));
    memcpy (saved_fields[1], initial_maze, sizeof(initial_maze));

    while (lives[0] && lives[1])
    {
      int i;
      int player_flash_count;
      int player_on_screen;
      audio_msg_t *msg;

      bonus_active       = 0;
      level_cleared      = 0;
      died               = 1;
      dead_ghost_counter = 0;
      bonus_sprite.start_frame = level_info[level[player]].bonus;

      /*
       * Setup the display, and load the bitmaps
       */
      setup_level();
      draw_scores();

      msg = message_claim_timeout (audio_queue, TIMEOUT_INFINITY);
      msg->cmd    = PLAY_SAMPLE;
      msg->sample = 0;            /* Intro */
      msg->sem    = music_sem;
      msg->skip_if_playing = 0;

      message_send (audio_queue, (void *)msg);

      draw_sprite (&pacman_sprite);
      draw_sprite (&blinky_sprite);
      draw_sprite (&inky_sprite);
      draw_sprite (&pinky_sprite);
      draw_sprite (&clyde_sprite);

      player_flash_count = 20;
      player_on_screen   = 1;

      /* Wait for intro music to stop */
      while (1)
      {
        semaphore_wait_timeout (sync_sem, TIMEOUT_INFINITY);

        if (semaphore_wait_timeout (music_sem, TIMEOUT_IMMEDIATE) == 0)
        {
          draw_char (11, 19, ' '); /* Erase 'ready!' */
          draw_char (12, 19, ' ');
          draw_char (13, 19, ' ');
          draw_char (14, 19, ' ');
          draw_char (15, 19, ' ');
          draw_char (16, 19, ' ');
          play_field[19*28 + 11] = ' ';
          play_field[19*28 + 12] = ' ';
          play_field[19*28 + 13] = ' ';
          play_field[19*28 + 14] = ' ';
          play_field[19*28 + 15] = ' ';
          play_field[19*28 + 16] = ' ';
          break;
        }

        if (--player_flash_count == 0)
        {
          player_flash_count = 20;
          player_on_screen ^= 1;
          draw_player (player_on_screen);
        }
      }

      draw_player (1);

      /* Start ghost timer (mode changing timer) */
      if (level[player] == 0)
      {
        ghost_time_info = &ghost_times[0];
      }
      else if (level[player] < 4)
      {
        ghost_time_info = &ghost_times[1];
      }
      else
      {
        ghost_time_info = &ghost_times[2];
      }

      ghost_timer_tick = 0;
      osplus_timer_period_set (ghost_timer, ghost_time_info->scatter_times[0] * time_ticks_per_sec ());

      /* Dot timer - how long to keep ghosts in house if no dots eaten */
      if (level[player] < 4)
      {
        osplus_timer_period_set (dot_timer, 4 * time_ticks_per_sec ());
      }
      else
      {
        osplus_timer_period_set (dot_timer, 3 * time_ticks_per_sec ());
      }

      osplus_timer_start (ghost_timer);
      osplus_timer_start (dot_timer);

      died = 0;

      while (!level_cleared && !died)
      {
        char_msg_t *msg;

        semaphore_wait_timeout (sync_sem, TIMEOUT_INFINITY);

        /* Erase sprites */
        undraw_sprite (&clyde_sprite);
        undraw_sprite (&pinky_sprite);
        undraw_sprite (&inky_sprite);
        undraw_sprite (&blinky_sprite);
        undraw_sprite (&pacman_sprite);
        undraw_sprite (&bonus_sprite);

        /* Bump frame number */
        frame++;

        /* Do any pending char draws */
        msg = message_receive_timeout (char_queue, TIMEOUT_IMMEDIATE);
        if (msg)
        {
          draw_char (msg->x, msg->y, msg->ch);

          message_release (char_queue, (void*)msg);
        }

        /* Animation of chars */

        if ((frame % 3) == 0)
        {
          for (i=0; i<4; i++)
          {
            unsigned char ch = play_field[(power_pills[i].x) + (power_pills[i].y * 28)];

            if (ch == '.')
            {
              play_field[(power_pills[i].x) + (power_pills[i].y * 28)] = '@';
              draw_char (power_pills[i].x, power_pills[i].y, '@');
            }
            else if (ch == '@')
            {
              play_field[(power_pills[i].x) + (power_pills[i].y * 28)] = '.';
              draw_char (power_pills[i].x, power_pills[i].y, '.');
            }
          }
        }

        /* Draw sprites */
        if (bonus_active)
        {
          draw_sprite (&bonus_sprite);
        }

        draw_sprite (&pacman_sprite);
        draw_sprite (&blinky_sprite);
        draw_sprite (&inky_sprite);
        draw_sprite (&pinky_sprite);
        draw_sprite (&clyde_sprite);
      }

      osplus_timer_stop (ghost_timer);
      osplus_timer_stop (fright_timer);

      /* Died, or cleared a level ? */
      if (died)
      {
        audio_msg_t *msg;
        int frames, i;

        /* Pacman death sequence... */
        semaphore_wait_timeout (sync_sem, TIMEOUT_INFINITY);

        /* Erase sprites */
        undraw_sprite (&clyde_sprite);
        undraw_sprite (&pinky_sprite);
        undraw_sprite (&inky_sprite);
        undraw_sprite (&blinky_sprite);
        undraw_sprite (&pacman_sprite);
        undraw_sprite (&bonus_sprite);

        /* Play death tune */
        msg = message_claim_timeout (audio_queue, TIMEOUT_INFINITY);
        msg->cmd    = PLAY_SAMPLE;
        msg->sample = 1;            /* Death */
        msg->sem    = music_sem;
        msg->skip_if_playing = 0;

        message_send (audio_queue, (void *)msg);

        pacman.sprite->frames      = 1;
        pacman.sprite->start_frame = 16;

        draw_sprite (&pacman_sprite);

        for (frames = 0; frames < 19; frames++)
        {
          for (i=0; i<3; i++)
          {
            semaphore_wait_timeout (sync_sem, TIMEOUT_INFINITY);
          }

          undraw_sprite (&pacman_sprite);

          pacman.sprite->start_frame++;

          draw_sprite (&pacman_sprite);
        }

        /* In-case music still playing... */
        semaphore_wait_timeout (music_sem, TIMEOUT_INFINITY);

        lives[player]--;

        /* Snapshot maze state */
        memcpy (saved_fields[player], play_field, sizeof(play_field));

        /* If other player has lives - flip player */
        if (lives[player^1])
        {
          player ^= 1;
        }
      }
      else
      {
        /* Cleared level */
        if (level[player] < 20)
        {
          level[player]++;
        }
        memcpy (saved_fields[player], initial_maze, sizeof(initial_maze));
      }
    }
  }

  return 0;
}
