#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>

int main (void)
{
  int fd_in, fd_out, y, x;
  unsigned short v;
  unsigned char rgb[3];

  fd_in = open ("bristol.raw", O_RDONLY);
  fd_out = open ("../bristol.dat", O_RDWR | O_CREAT, 0777);

  for (y=0; y<363; y++)
  {
    for (x=0; x<610; x++)
    {
      read (fd_in, rgb, 3);
      v = (rgb[0] >> 3) << 11;
      v |= ((rgb[1] >> 2) << 5);
      v |= ((rgb[2] >> 3));
      write (fd_out, &v, 2);
    }
  }

  return 0;
}
