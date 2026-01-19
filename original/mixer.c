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
 
message_queue_t *audio_queue;
event_group_t   *voice_events;

typedef struct audio_data_s {
  device_handle_t     *dev;
  unsigned int         sample_sizes[7];
           short      *buffers[7];
  unsigned int         buffer_sizes[7];
  unsigned int         buffer_offset;
  unsigned int         buffer_transferred;

} audio_data_t;

short audio_buffer[48000 * 2 * 10]; /* 10 second at 48KHz, 2 channels, PCM16 == 960000 samples*/
volatile size_t audio_head;


typedef struct
{
  unsigned char *start;
  unsigned int   size;
} pcm_samples_t;

static audio_data_t  audio;

BINARY_SYMBOLS(pacman_beginning_dat);
BINARY_SYMBOLS(pacman_death_dat);
BINARY_SYMBOLS(pacman_eatghost_dat);
BINARY_SYMBOLS(pacman_intermission_dat);
BINARY_SYMBOLS(pacman_extrapac_dat);
BINARY_SYMBOLS(pacman_chomp_dat);
BINARY_SYMBOLS(pacman_eatfruit_dat);

#ifdef DEBUG
static void fire_assert (int line, char *desc)
{
  printf ("Assert: line %d, %s\n", line, desc);
  exit (0);
}
#endif

/*
 * Set the capture/playback mute control for the specified device. The
 * 'attr' parameter will define if we are setting the capture/playback mute.
 */
void control_set_mute (device_handle_t *dev, unsigned int attr, int value)
{
  usb_audio_feature_t feature;
  int i;
  int rc;

  /* Set the control we are interested in (attr sets capture/playback) */
  feature.attributes  = OSPLUS_USB_AUDIO_ATTRIBUTE_MUTE;
  feature.attributes |= attr;

  /* Get the current control settings */
  rc=device_ioctl (dev, OSPLUS_IOCTL_USB_AUDIO_GET_FEATURE, &feature);
  ASSERT(rc==0);

  /* If control operates on the master channel then set up */
  if (feature.cn_mask == 0)
  {
    /* Disable mute for the master channel */
    feature.value_cur[0] = value;
  }
  else
  {
    /* Disable mute for each logical channel */
    for (i = 0; i < USB_AUDIO_MAX_CHANNELS; ++i)
    {
      if (feature.cn_mask & (1 << i))
      {
        feature.value_cur[i+1] = value;
      }
    }
  }

  /* Set the current control settings */
  rc=device_ioctl (dev, OSPLUS_IOCTL_USB_AUDIO_SET_FEATURE, &feature);
  ASSERT(rc==0);
}


/*
 * Set the capture/playback volume to maximum for the specified device. The
 * 'attr' parameter will define if we are setting the capture/playback volume.
 */
void control_set_volume (device_handle_t *dev, unsigned int attr)
{
  usb_audio_feature_t feature;
  int i;
  int rc;

  /* Set the control we are interested in (attr sets capture/playback) */
  feature.attributes  = OSPLUS_USB_AUDIO_ATTRIBUTE_VOLUME;
  feature.attributes |= attr;

  /* Get the current control settings */
  rc=device_ioctl (dev, OSPLUS_IOCTL_USB_AUDIO_GET_FEATURE, &feature);
  ASSERT(rc==0);

  /* If control operates on the master channel then set up */
  if (feature.cn_mask == 0)
  {
    /* Set master channel volume to full */
    feature.value_cur[0] = feature.value_max / 8;
  }
  else
  {
    /* Set each logical channel volume to full */
    for (i = 0; i < USB_AUDIO_MAX_CHANNELS; ++i)
    {
      if (feature.cn_mask & (1 << i))
      {
        feature.value_cur[i+1] = feature.value_max / 8;
      }
    }
  }

  /* Set the current control settings */
  rc=device_ioctl (dev, OSPLUS_IOCTL_USB_AUDIO_SET_FEATURE, &feature);
  ASSERT(rc==0);
}


/*
 * Set the volume for the mixer input specified to the maximum.
 */
void control_set_mixer_volume (device_handle_t *dev, int input)
{
  usb_audio_mixer_t      mixer;
  usb_audio_mixer_info_t mixer_info;
  int                    i, j;
  int rc;

  /* Get the mixer channel info */
  rc=device_ioctl (dev, OSPLUS_IOCTL_USB_AUDIO_GET_MIXER_INFO, &mixer_info);
  ASSERT(rc==0);

  /* For all input channels 'previous' uses */
  for (i = 0; i < mixer_info.icn_count[input]; ++i)
  {
    /* Set up the mixer get request */
    mixer.icn = mixer_info.icn_start[input] + i;

    /* Get the mixer channel to determine the output channel mask */
    rc=device_ioctl(dev, OSPLUS_IOCTL_USB_AUDIO_GET_MIXER, &mixer);
    ASSERT(rc==0);

    /* Set the volume for each output channel to full */
    for (j = 0; j < USB_AUDIO_MAX_CHANNELS; ++j)
    {
      if (mixer.ocn_mask & (1 << j))
      {
        mixer.value_cur[j+1] = mixer.value_max;
      }
    }

    /* Set the mixer channel to the new values */
    rc=device_ioctl(dev, OSPLUS_IOCTL_USB_AUDIO_SET_MIXER, &mixer);
    ASSERT(rc==0);
  }
}


/*
 * Set the selector to the input specified.
 */
void control_set_selector (device_handle_t *dev, int input)
{
  usb_audio_selector_t selector;
  int rc;

  /* Set the selctor value we want */
  selector.value_cur = input;

  /* Set the selector to the new value */
  rc=device_ioctl (dev, OSPLUS_IOCTL_USB_AUDIO_SET_SELECTOR, &selector);
  ASSERT(rc==0);
}

int find_pcm_playback_device (const char *name, char **pcm)
{
  device_handle_t  *dev;
  usb_audio_unit_t  unit;
  usb_audio_names_t inputs;
  int               i = -1, status = -1;

  /* Open the audio device with the sepcified name */
  if ((dev = device_open_timeout (name, OSPLUS_O_RDWR, TIMEOUT_INFINITY)) == NULL)
  {
    printf ("ERROR: Failed to open device \"%s\"\n", name);
    return -1;
  }

  /* Read the audio device unit information */
  if (device_ioctl (dev, OSPLUS_IOCTL_USB_AUDIO_GET_UNIT_INFO, &unit) == -1)
  {
    printf ("ERROR: Failed to get audio unit info\n");
    device_close (dev);
    return -1;
  }

  /* Ensure the device unit has the playback attribute */
  if (!(unit.attributes & OSPLUS_USB_AUDIO_ATTRIBUTE_PLAYBACK))
  {
    device_close (dev);
    return -1;
  }

  /* If audio device is pcm then we have hopefully a match */
  if (unit.utype == OSPLUS_USB_AUDIO_TYPE_USB_STREAMING)
  {
    /* Copy the name of the current pcm audio device */
    *pcm = osplus_strdup (name);
    status = 0;
  }
  else
  {
    /* Read the list of inputs this unit has */
    if (device_ioctl (dev,OSPLUS_IOCTL_USB_AUDIO_GET_UNIT_INPUTS,&inputs) == -1)
    {
      printf ("ERROR: Failed to get audio unit inputs\n");
      device_close (dev);
      return -1;
    }

    /* Recurse each input device to find the pcm device */
    for (i = 0; i < (int)inputs.count; ++i)
    {
      if ((status = find_pcm_playback_device (inputs.names[i], pcm)) == 0)
      {
        break;
      }
    }
  }

  /* If we have found pcm device, enable any controls on this device */
  if (status == 0)
  {
    /* If audio device has any mixer controls then set to full */
    if (unit.utype == OSPLUS_USB_AUDIO_TYPE_MIXER_UNIT)
    {
      /* Set the volume for the mixer input to maximum */
      control_set_mixer_volume (dev, i);
    }
      
    /* If audio device has any selector controls then select input */
    if (unit.utype == OSPLUS_USB_AUDIO_TYPE_SELECTOR_UNIT)
    {
      /* Set the selector input */
      control_set_selector (dev, i);
    }

    /* If audio device has any mute controls then disable mute */
    if (unit.playback_features & OSPLUS_USB_AUDIO_ATTRIBUTE_MUTE)
    {
      /* Unmute the audio device */
      control_set_mute(dev, OSPLUS_USB_AUDIO_ATTRIBUTE_PLAYBACK, 0);
    }

    /* If pcm audio device has any volume control, then set to full */
    if (unit.playback_features & OSPLUS_USB_AUDIO_ATTRIBUTE_VOLUME)
    {
      /* Set the audio device volume to maximum */
      control_set_volume (dev, OSPLUS_USB_AUDIO_ATTRIBUTE_PLAYBACK);
    }
  }

  /* Close the audio device before we return */
  device_close (dev);

  return status;
}


void playback_set_format (audio_data_t *audio, int sample)
{
  usb_audio_format_t format;
  int rc;

  format.format_tag    = OSPLUS_USB_AUDIO_FORMAT_TAG_PCM;
  format.channel_count = 2;
  format.sample_size   = 16;
  format.sample_rate   = 48000;

  rc=device_ioctl (audio->dev,OSPLUS_IOCTL_USB_AUDIO_SET_FORMAT,&format);
  ASSERT(rc==0);

  /* Work out the size of an audio sample in bytes */
  audio->sample_sizes[sample] = format.channel_count * (format.sample_size / 8);
}


void playback_audio_data (audio_data_t *audio, int sample, semaphore_t *sem)
{
  usb_audio_transfer_status_t status;
  int bytes, size;
  int rc;

  /* Initialise the buffer offset and amount of data transferred */
  audio->buffer_offset = audio->buffer_transferred = 0;

  /* Start the audio device transfer */
  rc=device_ioctl(audio->dev,OSPLUS_IOCTL_USB_AUDIO_TRANSFER_START,NULL);
  ASSERT(rc==0);

  /* Loop whilst our internal buffer is not empty */
  while (audio->buffer_offset < audio->buffer_sizes[sample])
  {
    /* Work out how much data to try and read */
    size = audio->buffer_sizes[sample] - audio->buffer_offset;
    size = (size > 4096) ? 4096 : size;

    /* Attempt to write data */
    bytes = device_write (audio->dev, audio->buffers[sample]+audio->buffer_offset, size);

    /* Check for error */
    ASSERT (bytes != -1);

    if (bytes > 0)
    {
      /* Increment the amount of audio we have just played */
      audio->buffer_transferred += bytes;
      audio->buffer_offset      += bytes;
    }
    else
    {
      task_reschedule ();
    }
  }

  /* Wait until the internal buffers empty */
  if (sem)
  {
    while (1 == 1)
    {
      /* Get the transfer status */
      rc=device_ioctl (audio->dev,OSPLUS_IOCTL_USB_AUDIO_TRANSFER_STATUS,&status);
      ASSERT(rc==0);

      if (status.processing == 0)
      {
        break;
      }

      task_delay (time_ticks_per_sec () / 10);
    }
    semaphore_signal (sem);
  }
}


/*
 * Player task - keep feeding samples to hardware.
 */
void player_task (void *p)
{
  char  *pcm;

  printf ("Audio player task running\n");
  (void)p;

  while (1==1)
  {
    int rc = find_pcm_playback_device ("/usb/audio/speakers0", &pcm);
    ASSERT (rc==0);
    ASSERT (pcm);

    printf ("Found PCM device %s\n", pcm);

    /* Open the pcm audio device */
    audio.dev = device_open (pcm, OSPLUS_O_RDWR);
    ASSERT (audio.dev != NULL);

    /* Free off the pcm device name as it is no longer required */
    free (pcm);
    
    playback_set_format (&audio, 0); /* All the same format */

    /*
     * Our job is to keep on pumping data to the audio hardware
     * We have a big buffer (1 second of data), which we just treat
     * as a circular buffer, and send it out to the hardware.
     * We send 40ms of data at a time
     * 96 samples per ms, so 40ms is 96*40 == 3840 samples
     */
    rc = device_ioctl (audio.dev,OSPLUS_IOCTL_USB_AUDIO_TRANSFER_START, NULL);
    ASSERT(rc==0);

    while (1==1)
    {
      int size;

      size = device_write (audio.dev, audio_buffer+audio_head, 3840*sizeof(short));
      ASSERT (size == 3840*2);

      memset (audio_buffer + audio_head, 0, 3840*sizeof(short)); /* Back fill with silence */

      task_lock();
      audio_head = (audio_head + 3840) % 960000;
      task_unlock ();

      task_delay ((time_ticks_per_sec () * 38) / 1000); /* Wait just under 40 ms */
    }
  }
}

void mix_in (int voice)
{
  unsigned int mixer = (audio_head + 3840) % 960000;
  unsigned int i;
  short *samples = audio.buffers[voice];

  /* Add new data to buffer */
  for (i=0; i<audio.buffer_sizes[voice]; i++)
  {
    audio_buffer[mixer] = (audio_buffer[mixer] + *samples++)>>1;
    mixer = (mixer+1) % 960000;
  }
}

void voice_task (void *p)
{
  printf ("Voice thread running\n");
  (void)p;

  while (1==1)
  {
    unsigned int voices;
    int i;

    event_wait_any (voice_events, 0x3f, &voices, TIMEOUT_INFINITY);

    for (i=0; i<6; i++)
    {
      if (voices & (1<<i))
      {
        mix_in (i);
      }
    }
  }
}

int main (void)
{
  void  *uncached;
  int   i;

  printf ("Here we go\n");

  kernel_initialize(NULL);
  kernel_start();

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

  audio_queue = message_create_queue (sizeof (audio_msg_t), 10);
  ASSERT (audio_queue);
  voice_events = event_group_create (event_auto_clear);
  ASSERT (voice_events);

  memset (&audio, 0, sizeof (audio_data_t));
#define SETUP_PCM(X,NAME) audio.buffers[X]      = (short*)&binary_##NAME##_dat_start;\
                          audio.buffer_sizes[X] = ((unsigned int )&binary_##NAME##_dat_size)/2;

/* Divide by 2 because we want sizes to be in samples, not bytes 2 bytes per sample */

  SETUP_PCM(0, pacman_beginning);
  printf ("sample 0 - %d samples, %d seconds\n", audio.buffer_sizes[0], audio.buffer_sizes[0] / 48000);
  SETUP_PCM(1, pacman_death);
  printf ("sample 1 - %d samples, %d seconds\n", audio.buffer_sizes[1], audio.buffer_sizes[1] / 48000);
  SETUP_PCM(2, pacman_eatghost);
  printf ("sample 2 - %d samples, %d seconds\n", audio.buffer_sizes[2], audio.buffer_sizes[2] / 48000);
  SETUP_PCM(3, pacman_intermission);
  printf ("sample 3 - %d samples, %d seconds\n", audio.buffer_sizes[3], audio.buffer_sizes[3] / 48000);
  SETUP_PCM(4, pacman_chomp);
  printf ("sample 4 - %d samples, %d seconds\n", audio.buffer_sizes[4], audio.buffer_sizes[4] / 48000);
  SETUP_PCM(5, pacman_eatfruit);
  printf ("sample 5 - %d samples, %d seconds\n", audio.buffer_sizes[5], audio.buffer_sizes[5] / 48000);
  SETUP_PCM(6, pacman_extrapac);
  printf ("sample 6 - %d samples, %d seconds\n", audio.buffer_sizes[6], audio.buffer_sizes[6] / 48000);

  audio_head = 0;
  for (i=0; i<960000; i++)
  {
    audio_buffer[i] = 0x0000; /* Silence */
  }

  task_create (player_task, NULL, 32768, OS21_MAX_USER_PRIORITY, "player", 0);
  task_create (voice_task, NULL, 32768, OS21_MAX_USER_PRIORITY, "voices", 0);

  /* Now mix in some audio to the playback buffer */

  while (1)
  {
    int v = rand () % 7;
    int periods = (rand() % 25) + 1;

    event_post (voice_events, 1 << v);
    task_delay (((40 * time_ticks_per_sec ()) / 1000) * periods);
  }

  return 0;
}
