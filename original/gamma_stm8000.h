/*
 * Defines for the STm8000 gamma graphics cell
 *
 * (C) Copyright STMicroelectronics 2003.
 */

#ifndef _INC_STM8000_H_
#define _INC_STM8000_H_

#define MIXER_BASE           0xb4002000
#define GDP_BASE             0xb4002000
#define DENC_BASE            0xb4003000
#define VTG_BASE             0xb4003400

/******************************************************************************
 * VTG registers
 *****************************************************************************/
#define VTG_VIDEO_TFO        (VTG_BASE + 0x00000004)
#define VTG_VIDEO_TFS        (VTG_BASE + 0x00000008)
#define VTG_VIDEO_BFO        (VTG_BASE + 0x0000000c)
#define VTG_VIDEO_BFS        (VTG_BASE + 0x00000010)
#define VTG_MOD              (VTG_BASE + 0x00000024)
#define VTG_CLKIN            (VTG_BASE + 0x00000028)
#define VTG_H_HD1            (VTG_BASE + 0x0000002c)
#define VTG_TOP_V_VD1        (VTG_BASE + 0x00000030)
#define VTG_BOT_V_VD1        (VTG_BASE + 0x00000034)
#define VTG_TOP_V_HD1        (VTG_BASE + 0x00000038)
#define VTG_BOT_V_HD1        (VTG_BASE + 0x0000003c)
#define VTG_HLFLN            (VTG_BASE + 0x00000040)
#define VTG_DRST             (VTG_BASE + 0x00000048)
#define VTG_H_HD2            (VTG_BASE + 0x0000005C)
#define VTG_TOP_V_VD2        (VTG_BASE + 0x00000060)
#define VTG_BOT_V_VD2        (VTG_BASE + 0x00000064)
#define VTG_TOP_V_HD2        (VTG_BASE + 0x00000068)
#define VTG_BOT_V_HD2        (VTG_BASE + 0x0000006c)
#define VTG_H_HD3            (VTG_BASE + 0x0000007C)
#define VTG_TOP_V_VD3        (VTG_BASE + 0x00000080)
#define VTG_BOT_V_VD3        (VTG_BASE + 0x00000084)
#define VTG_TOP_V_HD3        (VTG_BASE + 0x00000088)
#define VTG_BOT_V_HD3        (VTG_BASE + 0x0000008c)
#define VTG_ITM              (VTG_BASE + 0x00000098)
#define VTG_ITS              (VTG_BASE + 0x0000009c)
#define VTG_STA              (VTG_BASE + 0x000000a0)
#define VTG_LN_STAT          (VTG_BASE + 0x000000a4)
#define VTG_LN_INTERRUPT     (VTG_BASE + 0x000000a8)

#define VTG_TOP      0x10
#define VTG_BOTTOM   0x08

/******************************************************************************
 * DENC registers
 *****************************************************************************/
#define DENC_SHIFT(x)        ((x) << 2)

#define DENC_CFG0            (DENC_BASE + DENC_SHIFT(0x00))
#define DENC_CFG1            (DENC_BASE + DENC_SHIFT(0x01))
#define DENC_CFG2            (DENC_BASE + DENC_SHIFT(0x02))
#define DENC_CFG3            (DENC_BASE + DENC_SHIFT(0x03))
#define DENC_CFG4            (DENC_BASE + DENC_SHIFT(0x04))
#define DENC_CFG5            (DENC_BASE + DENC_SHIFT(0x05))
#define DENC_CFG6            (DENC_BASE + DENC_SHIFT(0x06))
#define DENC_CFG7            (DENC_BASE + DENC_SHIFT(0x07))
#define DENC_CFG8            (DENC_BASE + DENC_SHIFT(0x08))
#define DENC_CFG9            (DENC_BASE + DENC_SHIFT(0x51))
#define DENC_CFG10           (DENC_BASE + DENC_SHIFT(0x5c))
#define DENC_CFG11           (DENC_BASE + DENC_SHIFT(0x5d))
#define DENC_CFG12           (DENC_BASE + DENC_SHIFT(0x5e))
#define DENC_CFG13           (DENC_BASE + DENC_SHIFT(0x5f))
#define DENC_CFG14           (DENC_BASE + DENC_SHIFT(0x60))


/******************************************************************************
 * Mixer registers (x may be 1-2 only)
 *****************************************************************************/
#define MIXERx_BASE(x)       (MIXER_BASE + 0x00000c00 + (0x100 * ((x) - 1)))

#define MIXERx_CTL(x)        (MIXERx_BASE(x) + 0x00000000)
#define MIXERx_BKC(x)        (MIXERx_BASE(x) + 0x00000004)
#define MIXERx_BCO(x)        (MIXERx_BASE(x) + 0x0000000c)
#define MIXERx_BCS(x)        (MIXERx_BASE(x) + 0x00000010)
#define MIXERx_AVO(x)        (MIXERx_BASE(x) + 0x00000028)
#define MIXERx_AVS(x)        (MIXERx_BASE(x) + 0x0000002c)
#define MIXERx_CRB(x)        (MIXERx_BASE(x) + 0x00000034)
#define MIXERx_ACT(x)        (MIXERx_BASE(x) + 0x00000038)


/******************************************************************************
 * GDPx registers (x may be 1-2 only)
 *****************************************************************************/
#define GDPx_BASE(x)         (GDP_BASE + (0x100 * (x)))

#define GDPx_CTL(x)          (GDPx_BASE(x) + 0x00000000)
#define GDPx_AGC(x)          (GDPx_BASE(x) + 0x00000004)
#define GDPx_HSRC(x)         (GDPx_BASE(x) + 0x00000008)
#define GDPx_VSRC(x)         (GDPx_BASE(x) + 0x0000000c)
#define GDPx_VPO(x)          (GDPx_BASE(x) + 0x00000010)
#define GDPx_VPS(x)          (GDPx_BASE(x) + 0x00000014)
#define GDPx_PML(x)          (GDPx_BASE(x) + 0x00000018)
#define GDPx_PMP(x)          (GDPx_BASE(x) + 0x0000001c)
#define GDPx_SIZE(x)         (GDPx_BASE(x) + 0x00000020)
#define GDPx_NVN(x)          (GDPx_BASE(x) + 0x00000024)
#define GDPx_KEY1(x)         (GDPx_BASE(x) + 0x00000028)
#define GDPx_KEY2(x)         (GDPx_BASE(x) + 0x0000002c)
#define GDPx_HFP(x)          (GDPx_BASE(x) + 0x00000030)
#define GDPx_HFC0(x)         (GDPx_BASE(x) + 0x00000040)
#define GDPx_HFC1(x)         (GDPx_BASE(x) + 0x00000044)
#define GDPx_HFC2(x)         (GDPx_BASE(x) + 0x00000048)
#define GDPx_HFC3(x)         (GDPx_BASE(x) + 0x0000004c)
#define GDPx_HFC4(x)         (GDPx_BASE(x) + 0x00000050)
#define GDPx_HFC5(x)         (GDPx_BASE(x) + 0x00000054)
#define GDPx_HFC6(x)         (GDPx_BASE(x) + 0x00000058)
#define GDPx_HFC7(x)         (GDPx_BASE(x) + 0x0000005c)
#define GDPx_HFC8(x)         (GDPx_BASE(x) + 0x00000060)
#define GDPx_HFC9(x)         (GDPx_BASE(x) + 0x00000064)
#define GDPx_PKZ(x)          (GDPx_BASE(x) + 0x000000fc)

/*
 * GPD video node
 */
typedef struct
{
  unsigned int GDP_CTL;     /* Control Register */
  unsigned int GDP_AGC;     /* Alpha Gain Constant */
  unsigned int GDP_HSRC;    /* Horizontal Sample Rate Converter */
  unsigned int GDP_VPO;     /* Viewport Offset */
  unsigned int GDP_VPS;     /* Viewport Stop */
  unsigned int GDP_PML;     /* Pixmap Memory Location */
  unsigned int GDP_PMP;     /* Pixmap Memory Pitch */
  unsigned int GDP_SIZE;    /* Pixmap Size */
  unsigned int GDP_VSRC;    /* Vertical Sample Rate Converter */
  unsigned int GDP_NVN;     /* Next Viewport Node */
  unsigned int GDP_KEY1;    /* Key 1 */
  unsigned int GDP_KEY2;    /* Key 2 */
  unsigned int GDP_HFP;     /* Horizontal Filter Pointer */
  unsigned int GDP_PPT;     /* GDP properties */
  unsigned int GDP_DUMMY2;  /* Padding so structure is multiple of 128-bit */
  unsigned int GDP_DUMMY3;  /* Padding so structure is multiple of 128-bit */
} tNode;

#endif
