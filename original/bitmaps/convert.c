#include <stdio.h>
#include <fcntl.h>

#include "bitmaps.h"
#include "chars.h"

/*
 * Just build me with gcc, and run on the host
 */
static char * expand_bitmap (int fd, char *ptr)
{
  int x,y;
  unsigned short buffer[24*28];
  unsigned short *p = buffer;
  unsigned short colour = 0;

  for (y=0; y<24; y++)
  {
    for (x=0; x<28; x++)
    {
      switch (*ptr++)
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
      *p++ = colour;
    }
  }

  if (write (fd, buffer, 28*24*2) != 28*24*2)
  {
    printf ("Failed to write to file\n");
  }

  return ptr;
}

static char *expand_char (int fd, char *ptr)
{
  int x,y;
  unsigned short  buffer[20*16];
  unsigned short *p = buffer;
  unsigned short colour = 0;

  for (y=0; y<16; y++)
  {
    for (x=0; x<20; x++)
    {
      switch (*ptr++)
      {
      case ' ' : colour = 0x0000; break;
      case 'b' : colour = 0x493f; break;
      case 'g' : colour = 0x07e0; break;
      case 'r' : colour = 0xf800; break;
      case 'w' : colour = 0xffff; break;
      case 'y' : colour = 0xffe0; break;
      case 'p' : colour = 0xf81f; break;
      }
      *p++ = colour;
    }
  }

  if (write (fd, buffer, 20*16*sizeof(short)) != 20*16*sizeof(short))
  {
    printf ("Failed to write to file\n");
  }

  return ptr;
}


int main (void)
{
  int fd = open ("bitmaps.dat", O_CREAT | O_RDWR, 0777);
  unsigned char *ptr;
  int count=0;

  if (fd == -1)
  {
    printf ("Failed to open bitmaps.dat\n");
    return 1;
  }

  ptr = bitmaps;

  while (*ptr)
  {
    ptr = expand_bitmap (fd, ptr);
    count++;
  }

  printf ("Created bitmaps.dat, %d bitmaps\n", count);
  close (fd);

  fd = open ("charset.dat", O_CREAT | O_RDWR, 0777);
  count=0;

  if (fd == -1)
  {
    printf ("Failed to open charset.dat\n");
    return 1;
  }

  ptr = chars;

  while (*ptr)
  {
    ptr = expand_char (fd, ptr);
    count++;
  }

  printf ("Created charset.dat, %d characters\n", count);
  close (fd);

  return 0;
}
