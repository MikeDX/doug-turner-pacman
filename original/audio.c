#include "pacman.h"

typedef struct
{
  unsigned char *start;
  unsigned int   size;
} pcm_samples_t;

volatile size_t audio_head;

#define SAMPLE_HZ          48000
#define CHANNELS           2
#define AUDIO_BUFFER_SIZE (SAMPLE_HZ * CHANNELS * 10) /* 10 second of audio */
short audio_buffer[AUDIO_BUFFER_SIZE];

/*
 * Set the capture/playback mute control for the specified device. The
 * 'attr' parameter will define if we are setting the capture/playback mute.
 */
void control_set_mute (device_handle_t *dev, unsigned int attr, int value)
{
  usb_audio_feature_t feature;
  int i;
  int rc;

  (void)rc; /* Avoid compilation warnings on non-debug systems */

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

  (void)rc; /* Avoid compilation warnings on non-debug systems */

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
    feature.value_cur[0] = feature.value_max;
  }
  else
  {
    /* Set each logical channel volume to full */
    for (i = 0; i < USB_AUDIO_MAX_CHANNELS; ++i)
    {
      if (feature.cn_mask & (1 << i))
      {
        feature.value_cur[i+1] = feature.value_max;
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

  (void)rc; /* Avoid compilation warnings on non-debug systems */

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

  (void)rc; /* Avoid compilation warnings on non-debug systems */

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

  (void)rc; /* Avoid compilation warnings on non-debug systems */

  format.format_tag    = OSPLUS_USB_AUDIO_FORMAT_TAG_PCM;
  format.channel_count = 2;
  format.sample_size   = 16;
  format.sample_rate   = SAMPLE_HZ;

  rc=device_ioctl (audio->dev,OSPLUS_IOCTL_USB_AUDIO_SET_FORMAT,&format);
  ASSERT(rc==0);

  /* Work out the size of an audio sample in bytes */
  audio->sample_sizes[sample] = format.channel_count * (format.sample_size / 8);
}


void audio_task (void *p)
{
  char  *pcm;

  printf ("Audio task running\n");
  (void)p;

  while (1==1)
  {
    int rc = find_pcm_playback_device ("/usb/audio/speakers0", &pcm);
    ASSERT (rc==0);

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
      int size = device_write (audio.dev, audio_buffer+audio_head, 3840*sizeof(short));
      
      while (size == 0)
      {
        task_delay ((time_ticks_per_sec () * 40) / 1000);
        size = device_write (audio.dev, audio_buffer+audio_head, 3840*sizeof(short));
      }

      ASSERT((audio_head+3840) <= AUDIO_BUFFER_SIZE);

      memset (audio_buffer + audio_head, 0, 3840*sizeof(short)); /* Back fill with silence */

      task_lock();
      audio_head = (audio_head + 3840) % AUDIO_BUFFER_SIZE;
      task_unlock ();

      task_delay ((time_ticks_per_sec () * 40) / 1000);
    }
  }
}

static void mix_in_voice (int voice)
{
  unsigned int mixer = audio_head;
  unsigned int i;
  short *samples = audio.buffers[voice];

  /* Add new data to buffer */
  for (i=0; i<audio.buffer_sizes[voice]; i++)
  {
    audio_buffer[mixer] = (short)(((int)audio_buffer[mixer] + (int)*samples++)>>1);
    mixer = (mixer+1) % AUDIO_BUFFER_SIZE;
  }

  /* Workout when this sound will be over */
  audio.end_time[voice] = time_plus (time_now(), audio.duration[voice]);
}

void voice_task (void *p)
{
  printf ("Voice task running\n");
  (void)p;

  while (1==1)
  {
    unsigned int voices;
    int i;

    event_wait_any (voice_events, AUDIO_VOICE_MASK, &voices, TIMEOUT_INFINITY);

    for (i=0; i<VOICES; i++)
    {
      if ((voices & (1<<i)) && time_after (time_now(), audio.end_time[i]))
      {
        mix_in_voice (i);
      }
    }
  }
}

