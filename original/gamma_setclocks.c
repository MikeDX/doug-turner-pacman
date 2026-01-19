#if defined(__espresso__) || \
    defined(__mb317a__) || \
    defined(__mb317b__) || \
    defined(__mb376__) || \
    defined(__mb379__) || \
    defined(__mb392__) || \
    defined(__mediaref__) || \
    defined(__tmmidr04__) || \
    defined(__tmmlr1__) || \
    defined(__tmmlr2__)

#include "pacman.h"

#define LONG_DELAY task_delay(time_ticks_per_sec())

#if defined(__mb317a__) || defined(__mb317b__) || defined(__mediaref__)

#include "gamma_newtypes.h"
#include "gamma_st40gx1.h"
#include <os21/st40/st40gx1.h>

#define read_longword(A) (A)

#elif defined(__mb376__) || defined(__espresso__)

#include "gamma_newtypes.h"
#include "gamma_sti5528.h"
#include <os21/st40/sti5528.h>

#define read_longword(A) (A)

#elif defined(__mb379__) || defined(__mb392__) || defined(__tmmidr04__) || defined(__tmmlr1__) || defined(__tmmlr2__)

#include "gamma_newtypes.h"
#include "gamma_stm8000.h"
#include <os21/st40/stm8000.h>

#define write_longword(A,V) *((volatile unsigned int *)(A)) = (V)
#define write_word(A,V)     *((volatile unsigned short *)(A)) = (V)
#define read_longword(A)    *((volatile unsigned int *)(A))

#endif

static tNode evenNode __attribute__ ((aligned(16)));
static tNode oddNode  __attribute__ ((aligned(16)));

static U16 usPitch;
volatile U32 vtg_shadow;

/*
 * We get an interrupt at the bottom of frame (gamma has finished displaying
 * this field, time to signal the VBI event.
 */
static int handler(void *param __attribute__((unused)))
{
  vtg_shadow = read_longword (VTG_ITS); /* clear interrupt */

  semaphore_signal (sync_sem);

  return (OS21_SUCCESS);
}

#if defined(__mb317a__) || defined(__mb317b__) || defined(__mediaref__)

/******************************************************************************/
/*                                                                            */
/* This function sets the display hardware to produce a picture.              */
/*                                                                            */
/******************************************************************************/

void gamma_set_display(void)
{
  U32 pll2cr, loop_counter;
  unsigned char *bitmap;
  unsigned short *pBitmap;
  void *physAddr;
  U16 usXPos, usYPos, usHSize, usVSize;

  /* Set the pix clock to 27 Mhz by using ClockGenB_PLL2 */
  /* =================================================== */

  /* Stop ClockgenB_PLL2 */
  pll2cr = CLOCKGENB_PLL2CR;
  pll2cr = pll2cr & 0x8FFFFFFF;
  CLOCKGENB_PLL2CR = pll2cr;

  /* Set ClockgenB_PLL2 set to 27Mhz = 0x793B6C1B */
  pll2cr = 0x793B6C1B;
  CLOCKGENB_PLL2CR = pll2cr;

  /* Start PLL - PllPowerOn = 1 */
  pll2cr = CLOCKGENB_PLL2CR;
  pll2cr = pll2cr | (1 << 28);
  CLOCKGENB_PLL2CR = pll2cr;

  /* Wait for PLL2 to Lock */
  loop_counter = 0;
  while (loop_counter < 1000)
  {
    pll2cr = CLOCKGENB_PLL2CR;
    /* If PLL is locked */
    if ((pll2cr & 0x80000000) == 0x80000000)
      break;
    else
      loop_counter++;
  }

  /* If the PLL has failed, return error */
  if (loop_counter == 1000)
  {
    printf("Loop counter exceeded\n");
    exit(1);
  }

  /* Set PLL output enable */
  pll2cr = CLOCKGENB_PLL2CR;
  pll2cr = pll2cr | (1 << 29);
  CLOCKGENB_PLL2CR = pll2cr;

  /* Set lock select */
  pll2cr = CLOCKGENB_PLL2CR;
  pll2cr = pll2cr | (1 << 30);
  CLOCKGENB_PLL2CR = pll2cr;

  /* Set Ratio to 1:1 */
  CLOCKGENB_PLL2_MUXCR = 3;

  /* Set the DAC */
  /* =========== */

  /* Default is Bit 1 = 0 : TTXT from DMA; Bit 0 = 1 : enable pixclk */
  PIXCLKCON_CONTROL = 0x1;

  /* Default = 10 cycles */
  DENC_DAC_IF_TIMING = 0x06;

#if defined(__mediaref__)
  /* Set Triple DAC 1 input to CVBS */
  DENC_DAC_IF_CONTROL1 = 0x20;

  /* Set Triple DAC 2 input to RGB */
  DENC_DAC_IF_CONTROL2 = 0x00;
#else
  /* Set Triple DAC 1 input to RGB */
  /* (Default: bit 5=0) */
  DENC_DAC_IF_CONTROL1 = 0x00;

  /* Set Triple DAC 2 input to CVBS */
  DENC_DAC_IF_CONTROL2 = 0x20;
#endif

  /* Set VTG in MASTER */
  /* ================= */
  VTG_MOD = 0;
#if defined(PAL) || defined(SECAM)
  VTG_CLKLN = 2 * 864;
#else
  VTG_CLKLN = 2 * 858;
#endif
#if defined(PAL) || defined(SECAM)
  VTG_HLFLN = 625;
#else
  VTG_HLFLN = 525;
#endif
  VTG_SRST = 1;

  /* Set DENC default values */
  /* ======================= */
#if defined(PAL) || defined(SECAM)
  DENC_CFG0 = 0x14; /* Slave mode */
  DENC_CFG1 = 0x60;
  DENC_CFG2 = 0x71;
#else
  DENC_CFG0 = 0x94; /* Slave mode */
  DENC_CFG1 = 0x40;
  DENC_CFG2 = 0x70;
#endif
  DENC_CFG3 = 0x00;
  DENC_CFG4 = 0x48;
  DENC_CFG5 = 0x00;
#if defined(SECAM)
  DENC_CFG7 = 0x80;
#else
  DENC_CFG7 = 0x00;
#endif
  DENC_CFG8 = 0x20;
  DENC_CFG9 = 0x2A; /* Enable composite output also */
  DENC_CFG6 = 0x80;

  usHSize = XRES;
  usVSize = YRES;
  usPitch = usHSize * sizeof(short);

  bitmap = (unsigned char *) calloc(usHSize * usVSize * 2 + 4095, 1);
  if (bitmap == NULL)
  {
    printf("bitmap alloc failed\n");
    exit(1);
  }
  bitmap = (unsigned char *) (((unsigned int) bitmap + 4095) & ~4095);
  if (vmem_virt_to_phys(bitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of bitmap\n");
    exit(1);
  }
  if (!(bitmap = vmem_create(physAddr, usHSize * usVSize * 2 + 4095, NULL, VMEM_CREATE_CACHED)))
  {
    printf("could not get uncached mapping of bitmap\n");
    exit(1);
  }

  screen.frame_buffer = (unsigned short *) bitmap;

  pBitmap = screen.frame_buffer;

  /* Initialize Mixer */
  /* ---------------- */
  MIX_BKC = 0x00FFCC44;
#if defined(PAL) || defined(SECAM)
  MIX_BCO = 0x00300084;
  MIX_BCS = 0x026f0353;
  MIX_AVO = 0x00300084;
  MIX_AVS = 0x026f0353;
#else
  MIX_BCO = 0x0022007a;
  MIX_BCS = 0x02010349;
  MIX_AVO = 0x0022007a;
  MIX_AVS = 0x02010349;
#endif
  MIX_CTL = 0x00000001;

  LONG_DELAY;

  /* Create node for GDP1 */
  /* -------------------- */

  /* Position and size */
#if defined(PAL) || defined(SECAM)
  usXPos = 132;
  usYPos = 48;
#else
  usXPos = 122;
  usYPos = 34;
#endif

  /* Node Top */
  evenNode.GDP_CTL = 0x80000000;
  evenNode.GDP_AGC = 0x00808080;
  evenNode.GDP_HSRC = 0x00000000;
  evenNode.GDP_VSRC = 0x00000000;
  evenNode.GDP_VPO = ((usYPos) << 16) | (usXPos);
  evenNode.GDP_VPS = ((usYPos + usVSize - 1) << 16) | (usXPos + usHSize - 1);
  if (vmem_virt_to_phys(pBitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of pBitmap\n");
    exit(1);
  }
  evenNode.GDP_PML = (U32)physAddr;
  evenNode.GDP_PMP = (usPitch) * 2; /* Skip one line, field base */
  evenNode.GDP_SIZE = ((usVSize / 2) << 16) | (usHSize);
  if (vmem_virt_to_phys(&oddNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &oddNode\n");
    exit(1);
  }
  evenNode.GDP_NVN = (U32)physAddr;
  evenNode.GDP_KEY1 = 0x00000000;
  evenNode.GDP_KEY2 = 0x00000000;
  evenNode.GDP_HFP = 0x00000000;

  /* Node Bottom */
  oddNode.GDP_CTL = 0x80000000;
  oddNode.GDP_AGC = 0x00808080;
  oddNode.GDP_HSRC = 0x00000000;
  oddNode.GDP_VSRC = 0x00000000;
  oddNode.GDP_VPO = ((usYPos + 1) << 16) | (usXPos);
  oddNode.GDP_VPS = ((usYPos + 1 + usVSize - 1) << 16) | (usXPos + usHSize - 1);
  oddNode.GDP_PML = evenNode.GDP_PML + usPitch;
  oddNode.GDP_PMP = (usPitch) * 2; /* Skip one line, field base */
  oddNode.GDP_SIZE = ((usVSize / 2) << 16) | (usHSize);
  if (vmem_virt_to_phys(&evenNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &evenNode\n");
    exit(1);
  }
  oddNode.GDP_NVN = (U32)physAddr;
  oddNode.GDP_KEY1 = 0x00000000;
  oddNode.GDP_KEY2 = 0x00000000;
  oddNode.GDP_HFP = 0x00000000;

  cache_flush_data_all();

  /*
   * Install interrupt handler & enable the interrupt
   */
  {
    interrupt_t *handle = interrupt_handle(OS21_INTERRUPT_VSYNC_VTG);

    interrupt_install(handle, handler, NULL);
    interrupt_enable(handle);
    VTG_ITM = VTG_TOP;
  }

  /* Start GDP1 */
  /* ---------- */
  GDP1_NVN = (U32)physAddr;

  LONG_DELAY;
  MIX_CTL = 0x00000011; /* GDP1 + Background color */
}

#elif defined(__mb379__) || defined(__mb392__)|| defined(__tmmidr04__) || defined(__tmmlr1__) || defined(__tmmlr2__)

#if defined(PAL) || defined(SECAM)
void gamma_set_display(void)
{
  unsigned short *bitmap = NULL;
  void *physAddr;

  usPitch   = XRES * sizeof(short);

  bitmap = (unsigned short *) calloc(XRES * YRES * 2 + 4095, 1);
  if (bitmap == NULL)
  {
    printf("bitmap alloc failed\n");
    exit(1);
  }
  bitmap = (unsigned short *) (((unsigned int) bitmap + 4095) & ~4095);
  if (vmem_virt_to_phys(bitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of bitmap\n");
    exit(1);
  }
  if (!(bitmap = vmem_create(physAddr, XRES * YRES * 2 + 4095, NULL, VMEM_CREATE_CACHED)))
  {
    printf("could not get uncached mapping of bitmap\n");
    exit(1);
  }

  screen.frame_buffer = bitmap;

  bitmap = screen.frame_buffer;

  write_longword(VTG_H_HD1, 0x00020000);
  write_longword(VTG_TOP_V_VD1, 0x00010001);
  write_longword(VTG_BOT_V_VD1, 0x00000000);
  write_longword(VTG_TOP_V_HD1, 0x00020000);
  write_longword(VTG_BOT_V_HD1, 0x03620360);
  write_longword(VTG_H_HD2, 0x00020000);
  write_longword(VTG_TOP_V_VD2, 0x00010001);
  write_longword(VTG_BOT_V_VD2, 0x00000000);
  write_longword(VTG_TOP_V_HD2, 0x00020000);
  write_longword(VTG_BOT_V_HD2, 0x03620360);
  write_longword(VTG_CLKIN, 0x000006c1);
  write_longword(VTG_HLFLN, 0x00000271);
  write_word(VTG_MOD, 0x0180);
  write_word(VTG_DRST, 0xffff);
  write_word(VTG_ITM, 0x0000);
  write_longword(DENC_CFG6, 0x80);
#if defined(PAL)
  write_longword(DENC_CFG7, 0x00);
#else
  write_longword(DENC_CFG7, 0x80);
#endif
  write_longword(DENC_CFG11, 0x68);
  write_longword(DENC_CFG0, 0x10);
#if defined(PAL)
  write_longword(DENC_CFG1, 0x60);
#else
  write_longword(DENC_CFG1, 0x64);
#endif
  write_longword(DENC_CFG2, 0x20);
#if defined(PAL)
  write_longword(DENC_CFG3, 0x00);
#else
  write_longword(DENC_CFG3, 0x20);
#endif
  write_longword(DENC_CFG14, 0x42);
#if defined(PAL)
  write_longword(DENC_CFG0, 0x10);
  write_longword(DENC_CFG8, 0x20);
#else
  write_longword(DENC_CFG5, 0x00);
#endif
  /* Set up the nodes */
  evenNode.GDP_CTL  = 0x80000000;
  evenNode.GDP_AGC  = 0x00808080;
  evenNode.GDP_HSRC = 0x00000000;
  evenNode.GDP_VPO  = 0x002a0090;
  evenNode.GDP_VPS  = 0x0269035f;
  if (vmem_virt_to_phys(bitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of bitmap\n");
    exit(1);
  }
  evenNode.GDP_PML  = (U32)physAddr;
  evenNode.GDP_PMP  = XRES * 4;
  evenNode.GDP_SIZE = ((YRES / 2) << 16) | (XRES - 1);
  evenNode.GDP_VSRC = 0x00000000;
  if (vmem_virt_to_phys(&oddNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &oddNode\n");
    exit(1);
  }
  evenNode.GDP_NVN  = (U32)physAddr;
  evenNode.GDP_KEY1 = 0x00000000;
  evenNode.GDP_KEY2 = 0x00000000;
  evenNode.GDP_HFP  = 0x000fff80;
  evenNode.GDP_PPT  = 0x00000000;

  oddNode.GDP_CTL  = 0x80000000;
  oddNode.GDP_AGC  = 0x00808080;
  oddNode.GDP_HSRC = 0x00000000;
  oddNode.GDP_VPO  = 0x002a0090;
  oddNode.GDP_VPS  = 0x0269035f;
  oddNode.GDP_PML  = evenNode.GDP_PML + XRES*2;
  oddNode.GDP_PMP  = XRES * 4;
  oddNode.GDP_SIZE = ((YRES / 2) << 16) | (XRES - 1);
  oddNode.GDP_VSRC = 0x00000000;
  if (vmem_virt_to_phys(&evenNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &evenNode\n");
    exit(1);
  }
  oddNode.GDP_NVN  = (U32)physAddr;
  oddNode.GDP_KEY1 = 0x00000000;
  oddNode.GDP_KEY2 = 0x00000000;
  oddNode.GDP_HFP  = 0x000fff80;
  oddNode.GDP_PPT  = 0x00000000;

  cache_flush_data_all();

  /*
   * Install interrupt handler & enable the interrupt
   */
  {
    interrupt_t *handle    = interrupt_handle(OS21_INTERRUPT_DISP_0);

    interrupt_install(handle, handler, NULL);
    interrupt_enable(handle);
    write_word(VTG_ITM, VTG_BOTTOM);
  }

  /* Enable GDP 1 and background */
  write_longword (GDPx_NVN(1), (U32)physAddr);
  write_longword (GDPx_PKZ(1), 0x00000000);

  while ((read_longword (VTG_ITS) & 0x10) != 0x10);
  while ((read_longword (VTG_ITS) & 0x8) != 0x8);

  write_longword(MIXERx_CTL(1), 0x8);
  write_longword(MIXERx_BKC(1), 0x00);
  write_longword(MIXERx_BCO(1), 0x00300090);
  write_longword(MIXERx_BCS(1), 0x026f035f);
  write_longword(MIXERx_AVO(1), 0x002a0090);
  write_longword(MIXERx_AVS(1), 0x0269035f);
  write_longword(MIXERx_CRB(1), 0x3);
  write_longword(MIXERx_ACT(1), 0x0);
}

#elif defined(NTSC)

void gamma_set_display(void)
{
  unsigned short *bitmap = NULL;

  usPitch = XRES * sizeof(short);

  bitmap = (unsigned short *) calloc(XRES * YRES * 2 + 4095, 1);
  if (bitmap == NULL)
  {
    printf("bitmap alloc failed\n");
    exit(1);
  }

  bitmap = (unsigned short *) (((unsigned int) bitmap + 4095) & ~4095);
  if (vmem_virt_to_phys(bitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of bitmap\n");
    exit(1);
  }
  if (!(bitmap = vmem_create(physAddr, XRES * YRES * 2 + 4095, NULL, VMEM_CREATE_CACHED)))
  {
    printf("could not get uncached mapping of bitmap\n");
    exit(1);
  }

  screen.frame_buffer = bitmap;

  bitmap = screen.frame_buffer;

  write_longword(VTG_H_HD1, 0x00020000);
  write_longword(VTG_TOP_V_VD1, 0x00010001);
  write_longword(VTG_BOT_V_VD1, 0x00000000);
  write_longword(VTG_TOP_V_HD1, 0x00020000);
  write_longword(VTG_BOT_V_HD1, 0x035c035a);
  write_longword(VTG_H_HD2, 0x00020000);
  write_longword(VTG_TOP_V_VD2, 0x00010001);
  write_longword(VTG_BOT_V_VD2, 0x00000000);
  write_longword(VTG_TOP_V_HD2, 0x00020000);
  write_longword(VTG_BOT_V_HD2, 0x035c035a);
  write_longword(VTG_CLKIN, 0x000006b4);
  write_longword(VTG_HLFLN, 0x0000020d);
  write_word(VTG_MOD, 0x0180);
  write_word(VTG_DRST, 0xffff);
  write_word(VTG_ITM, 0x0000);
  write_longword(DENC_CFG0, 0x90);
  write_longword(DENC_CFG1, 0x44);
  write_longword(DENC_CFG2, 0x20);
  write_longword(DENC_CFG3, 0x20);
  write_longword(DENC_CFG14, 0x42);
  write_longword(DENC_CFG8, 0x20);

  /* Set up the nodes */
  evenNode.GDP_CTL  = 0x80000000;
  evenNode.GDP_AGC  = 0x00808080;
  evenNode.GDP_HSRC = 0x00000000;
  evenNode.GDP_VPO  = 0x00260070;
  evenNode.GDP_VPS  = 0x0205033f;
  if (vmem_virt_to_phys(bitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of bitmap\n");
    exit(1);
  }
  evenNode.GDP_PML  = (U32)physAddr;
  evenNode.GDP_PMP  = XRES * 4;
  evenNode.GDP_SIZE = ((YRES / 2) << 16) | (XRES - 1);
  evenNode.GDP_VSRC = 0x00000000;
  if (vmem_virt_to_phys(&oddNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &oddNode\n");
    exit(1);
  }
  evenNode.GDP_NVN  = (U32)physAddr;
  evenNode.GDP_KEY1 = 0x00000000;
  evenNode.GDP_KEY2 = 0x00000000;
  evenNode.GDP_HFP  = 0x000fff80;
  evenNode.GDP_PPT  = 0x00000000;

  oddNode.GDP_CTL  = 0x80000000;
  oddNode.GDP_AGC  = 0x00808080;
  oddNode.GDP_HSRC = 0x00000000;
  oddNode.GDP_VPO  = 0x00260070;
  oddNode.GDP_VPS  = 0x0205033f;
  oddNode.GDP_PML  = evenNode.GDP_PML + XRES*2;
  oddNode.GDP_PMP  = XRES * 4;
  oddNode.GDP_SIZE = ((YRES / 2) << 16) | (XRES - 1);
  oddNode.GDP_VSRC = 0x00000000;
  if (vmem_virt_to_phys(&evenNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &evenNode\n");
    exit(1);
  }
  oddNode.GDP_NVN  = (U32)physAddr;
  oddNode.GDP_KEY1 = 0x00000000;
  oddNode.GDP_KEY2 = 0x00000000;
  oddNode.GDP_HFP  = 0x000fff80;
  oddNode.GDP_PPT  = 0x00000000;

  cache_flush_data_all();

  /*
   * Install interrupt handler & enable the interrupt
   */
  {
    interrupt_t *handle = interrupt_handle(OS21_INTERRUPT_DISP_0);

    interrupt_install(handle, handler, NULL);
    interrupt_enable(handle);
    write_word(VTG_ITM, VTG_BOTTOM);
  }

  /* Enable GDP 1 and background */
  write_longword (GDPx_NVN(1), (U32)physAddr);
  write_longword (GDPx_PKZ(1), 0x00000000);

  while ((read_longword (VTG_ITS) & 0x10) != 0x10);
  while ((read_longword (VTG_ITS) & 0x8) != 0x8);

  write_longword(MIXERx_CTL(1), 0x9);
  write_longword(MIXERx_BKC(1), 0xff);
  write_longword(MIXERx_BCO(1), 0x00260070);
  write_longword(MIXERx_BCS(1), 0x0205033f);
  write_longword(MIXERx_AVO(1), 0x00260070);
  write_longword(MIXERx_AVS(1), 0x0205033f);
  write_longword(MIXERx_CRB(1), 0x3);
  write_longword(MIXERx_ACT(1), 0x0);
}
#endif

#elif defined(__mb376__) || defined(__espresso__)

/******************************************************************************/
/*                                                                            */
/* This function sets the display hardware to produce a picture.              */
/*                                                                            */
/******************************************************************************/

void gamma_set_display(void)
{
  unsigned char *bitmap;
  unsigned short *pBitmap;
  void* physAddr;
  U16 usXPos, usYPos, usHSize, usVSize;

  /* Position and size */
#if defined(PAL) || defined(SECAM)
  usXPos = 176;
  usYPos = 48;
#else
  usXPos = 164;
  usYPos = 34;
#endif

  /* Set the DAC */
  /* =========== */
  VOS_MISC_CTL       = 1;
  VOS_MISC_VDAC0_CTL = 0;
  VOS_MISC_VDAC1_CTL = 0;

  /* Set VTG in MASTER */
  /* ================= */
  VTG_MOD = 0;
#if defined(PAL) || defined(SECAM)
  VTG_CLKIN = 2 * 864;
  VTG_HLFLN = 625;
#else
  VTG_CLKIN = 2 * 858;
  VTG_HLFLN = 525;
#endif
  VTG_DRST = 1;

  /* Set DENC default values */
  /* ======================= */
#if defined(PAL) || defined(SECAM)
  DENC_CFG0 = 0x10;
  DENC_CFG1 = 0x60;
  DENC_CFG2 = 0x71;
  DENC_CFG10 = 0x68;
#else
  DENC_CFG0 = 0x90;
  DENC_CFG1 = 0x40;
  DENC_CFG2 = 0x70;
  DENC_CFG10 = 0x48;
#endif
  DENC_CFG3 = 0x00;
  DENC_CFG4 = 0x48;
  DENC_CFG5 = 0x00;
#if defined(SECAM)
  DENC_CFG7 = 0x80;
#else
  DENC_CFG7 = 0x00;
#endif
  DENC_CFG8 = 0x20;
  DENC_CFG9 = 0x22;
  DENC_CFG13 = 0x17;
  DENC_CFG6 = 0x80;

  usHSize = XRES;
  usVSize = YRES;
  usPitch = usHSize * sizeof(short);

  bitmap = (unsigned char *) calloc(usHSize * usVSize * 2 + 4095, 1);
  if (bitmap == NULL)
  {
    printf("bitmap alloc failed\n");
    exit(1);
  }
  bitmap = (unsigned char *) (((unsigned int) bitmap + 4095) & ~4095);
  if (vmem_virt_to_phys(bitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of bitmap\n");
    exit(1);
  }
  if (!(bitmap = vmem_create(physAddr, usHSize * usVSize * 2 + 4095, NULL, VMEM_CREATE_CACHED)))
  {
    printf("could not get uncached mapping of bitmap\n");
    exit(1);
  }

  screen.frame_buffer = (unsigned short *) bitmap;

  pBitmap = screen.frame_buffer;

  /* Create node for GDP1 */
  /* -------------------- */
  DVO_CTL_656   = 0x10201;
  DVO_CTL_PADS  = 0;
  DVO_VPO_656   = ((usYPos) << 16) | (usXPos);
  DVO_VPS_656   = ((usYPos + usVSize - 1) << 16) | (usXPos + usHSize - 1);

  /* Node Top */
  evenNode.GDP_CTL = 0x80000000;
  evenNode.GDP_AGC = 0x00808080;
  evenNode.GDP_HSRC = 0x00000000;
  evenNode.GDP_VSRC = 0x00000000;
  evenNode.GDP_VPO = ((usYPos) << 16) | (usXPos);
  evenNode.GDP_VPS = ((usYPos + usVSize - 1) << 16) | (usXPos + usHSize - 1);
  if (vmem_virt_to_phys(pBitmap, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of pBitmap\n");
    exit(1);
  }
  evenNode.GDP_PML = (U32)physAddr;
  evenNode.GDP_PMP = (usPitch) * 2; /* Skip one line, field base */
  evenNode.GDP_SIZE = ((usVSize / 2) << 16) | (usHSize);
  if (vmem_virt_to_phys(&oddNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &oddNode\n");
    exit(1);
  }
  evenNode.GDP_NVN = (U32)physAddr;
  evenNode.GDP_KEY1 = 0x00000000;
  evenNode.GDP_KEY2 = 0x00000000;
  evenNode.GDP_HFP = 0x00000000;

  /* Node Bottom */
  oddNode.GDP_CTL = 0x80000000;
  oddNode.GDP_AGC = 0x00808080;
  oddNode.GDP_HSRC = 0x00000000;
  oddNode.GDP_VSRC = 0x00000000;
  oddNode.GDP_VPO = ((usYPos + 1) << 16) | (usXPos);
  oddNode.GDP_VPS = ((usYPos + 1 + usVSize - 1) << 16) | (usXPos + usHSize - 1);
  oddNode.GDP_PML = evenNode.GDP_PML + usPitch;
  oddNode.GDP_PMP = (usPitch) * 2; /* Skip one line, field base */
  oddNode.GDP_SIZE = ((usVSize / 2) << 16) | (usHSize);
  if (vmem_virt_to_phys(&evenNode, &physAddr) == OS21_FAILURE)
  {
    printf("could not get physical address of &evenNode\n");
    exit(1);
  }
  oddNode.GDP_NVN = (U32)physAddr;
  oddNode.GDP_KEY1 = 0x00000000;
  oddNode.GDP_KEY2 = 0x00000000;
  oddNode.GDP_HFP = 0x00000000;

  cache_flush_data_all();

  /* Start GDP1 */
  /* ---------- */
  GDPx_NVN(1) = (U32)physAddr;
  GDPx_PKZ(1) = 0x10;

  while ((VTG_ITS & 0x10) != 0x10);
  while ((VTG_ITS & 0x8) != 0x8);

  MIXERx_BKC(1) = 0x005288FF;
  MIXERx_BCO(1) = ((usYPos + 1) << 16) | (usXPos - 0x20);
  MIXERx_BCS(1) = ((usYPos + usVSize - 1) << 16) | (usXPos + usHSize - 0x21);
  MIXERx_AVO(1) = ((usYPos + 1) << 16) | (usXPos - 0x20);
  MIXERx_AVS(1) = ((usYPos+usVSize - 1) << 16) | (usXPos + usHSize - 0x21);
  MIXERx_ACT(1) = 0x0;
  MIXERx_CTL(1) = 0x9;

  /*
   * Install interrupt handler & enable the interrupt
   */
  {
    interrupt_t *handle = interrupt_handle(OS21_INTERRUPT_VTG_1);

    interrupt_install(handle, handler, NULL);
    interrupt_enable(handle);
    VTG_ITM = VTG_TOP;
  }
}

#endif

#else

void gamma_set_display(void)
{
  /* Empty */
}

#endif
