/*
 * Defines for the STi5528 gamma graphics cell
 *
 * (C) Copyright STMicroelectronics 2003.
 */

#ifndef _INC_STM5528_H_
#define _INC_STM5528_H_

#define MIXER_BASE           0xb9010000
#define GDP_BASE             0xb9010000
#define DENC_BASE            0xb9011000
#define VTG_BASE             0xb9011400
#define DVO_BASE             0xb9011800
#define VOS_BASE             0xb9011c00

/******************************************************************************
 * VTG registers
 *****************************************************************************/
#define VTG_VIDEO_TFO        (*((DU32 *)(VTG_BASE + 0x00000004)))
#define VTG_VIDEO_TFS        (*((DU32 *)(VTG_BASE + 0x00000008)))
#define VTG_VIDEO_BFO        (*((DU32 *)(VTG_BASE + 0x0000000c)))
#define VTG_VIDEO_BFS        (*((DU32 *)(VTG_BASE + 0x00000010)))
#define VTG_MOD              (*((DU32 *)(VTG_BASE + 0x00000024)))
#define VTG_CLKIN            (*((DU32 *)(VTG_BASE + 0x00000028)))
#define VTG_H_HD1            (*((DU32 *)(VTG_BASE + 0x0000002c)))
#define VTG_TOP_V_VD1        (*((DU32 *)(VTG_BASE + 0x00000030)))
#define VTG_BOT_V_VD1        (*((DU32 *)(VTG_BASE + 0x00000034)))
#define VTG_TOP_V_HD1        (*((DU32 *)(VTG_BASE + 0x00000038)))
#define VTG_BOT_V_HD1        (*((DU32 *)(VTG_BASE + 0x0000003c)))
#define VTG_HLFLN            (*((DU32 *)(VTG_BASE + 0x00000040)))
#define VTG_DRST             (*((DU32 *)(VTG_BASE + 0x00000048)))
#define VTG_H_HD2            (*((DU32 *)(VTG_BASE + 0x0000005C)))
#define VTG_TOP_V_VD2        (*((DU32 *)(VTG_BASE + 0x00000060)))
#define VTG_BOT_V_VD2        (*((DU32 *)(VTG_BASE + 0x00000064)))
#define VTG_TOP_V_HD2        (*((DU32 *)(VTG_BASE + 0x00000068)))
#define VTG_BOT_V_HD2        (*((DU32 *)(VTG_BASE + 0x0000006c)))
#define VTG_H_HD3            (*((DU32 *)(VTG_BASE + 0x0000007C)))
#define VTG_TOP_V_VD3        (*((DU32 *)(VTG_BASE + 0x00000080)))
#define VTG_BOT_V_VD3        (*((DU32 *)(VTG_BASE + 0x00000084)))
#define VTG_TOP_V_HD3        (*((DU32 *)(VTG_BASE + 0x00000088)))
#define VTG_BOT_V_HD3        (*((DU32 *)(VTG_BASE + 0x0000008c)))
#define VTG_ITM              (*((DU32 *)(VTG_BASE + 0x00000098)))
#define VTG_ITS              (*((DU32 *)(VTG_BASE + 0x0000009c)))
#define VTG_STA              (*((DU32 *)(VTG_BASE + 0x000000a0)))
#define VTG_LN_STAT          (*((DU32 *)(VTG_BASE + 0x000000a4)))
#define VTG_LN_INTERRUPT     (*((DU32 *)(VTG_BASE + 0x000000a8)))

#define VTG_TOP      0x10
#define VTG_BOTTOM   0x08

#define VOS_MISC_CTL          (*((DU32 *)(VOS_BASE + 0x00000000)))
#define VOS_MISC_VDAC0_CTL    (*((DU32 *)(VOS_BASE + 0x00000004)))
#define VOS_MISC_VDAC1_CTL    (*((DU32 *)(VOS_BASE + 0x00000008)))

#define DVO_CTL_656           (*((DU32 *)(DVO_BASE + 0x00000000)))
#define DVO_CTL_PADS          (*((DU32 *)(DVO_BASE + 0x00000004)))
#define DVO_VPO_656           (*((DU32 *)(DVO_BASE + 0x00000008)))
#define DVO_VPS_656           (*((DU32 *)(DVO_BASE + 0x0000000C)))


/******************************************************************************
 * DENC registers
 *****************************************************************************/
#define DENC_SHIFT(x)        ((x) << 2)

#define DENC_CFG0            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x00))))
#define DENC_CFG1            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x01))))
#define DENC_CFG2            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x02))))
#define DENC_CFG3            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x03))))
#define DENC_CFG4            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x04))))
#define DENC_CFG5            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x05))))
#define DENC_CFG6            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x06))))
#define DENC_CFG7            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x07))))
#define DENC_CFG8            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x08))))
#define DENC_CFG9            (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x51))))
#define DENC_CFG10           (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x5c))))
#define DENC_CFG11           (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x5d))))
#define DENC_CFG12           (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x5e))))
#define DENC_CFG13           (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x5f))))
#define DENC_CFG14           (*((DU32 *)(DENC_BASE + DENC_SHIFT(0x60))))


/******************************************************************************
 * Mixer registers (x may be 1-2 only)
 *****************************************************************************/
#define MIXERx_BASE(x)       (MIXER_BASE + 0x00000c00 + (0x100 * ((x) - 1)))

#define MIXERx_CTL(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x00000000)))
#define MIXERx_BKC(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x00000004)))
#define MIXERx_BCO(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x0000000c)))
#define MIXERx_BCS(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x00000010)))
#define MIXERx_AVO(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x00000028)))
#define MIXERx_AVS(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x0000002c)))
#define MIXERx_CRB(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x00000034)))
#define MIXERx_ACT(x)        (*((DU32 *)(MIXERx_BASE(x) + 0x00000038)))


/******************************************************************************
 * GDPx registers (x may be 1-2 only)
 *****************************************************************************/
#define GDPx_BASE(x)         (GDP_BASE + (0x100 * (x)))

#define GDPx_CTL(x)          (*((DU32 *)(GDPx_BASE(x) + 0x00000000)))
#define GDPx_AGC(x)          (*((DU32 *)(GDPx_BASE(x) + 0x00000004)))
#define GDPx_HSRC(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000008)))
#define GDPx_VSRC(x)         (*((DU32 *)(GDPx_BASE(x) + 0x0000000c)))
#define GDPx_VPO(x)          (*((DU32 *)(GDPx_BASE(x) + 0x00000010)))
#define GDPx_VPS(x)          (*((DU32 *)(GDPx_BASE(x) + 0x00000014)))
#define GDPx_PML(x)          (*((DU32 *)(GDPx_BASE(x) + 0x00000018)))
#define GDPx_PMP(x)          (*((DU32 *)(GDPx_BASE(x) + 0x0000001c)))
#define GDPx_SIZE(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000020)))
#define GDPx_NVN(x)          (*((DU32 *)(GDPx_BASE(x) + 0x00000024)))
#define GDPx_KEY1(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000028)))
#define GDPx_KEY2(x)         (*((DU32 *)(GDPx_BASE(x) + 0x0000002c)))
#define GDPx_HFP(x)          (*((DU32 *)(GDPx_BASE(x) + 0x00000030)))
#define GDPx_HFC0(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000040)))
#define GDPx_HFC1(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000044)))
#define GDPx_HFC2(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000048)))
#define GDPx_HFC3(x)         (*((DU32 *)(GDPx_BASE(x) + 0x0000004c)))
#define GDPx_HFC4(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000050)))
#define GDPx_HFC5(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000054)))
#define GDPx_HFC6(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000058)))
#define GDPx_HFC7(x)         (*((DU32 *)(GDPx_BASE(x) + 0x0000005c)))
#define GDPx_HFC8(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000060)))
#define GDPx_HFC9(x)         (*((DU32 *)(GDPx_BASE(x) + 0x00000064)))
#define GDPx_PKZ(x)          (*((DU32 *)(GDPx_BASE(x) + 0x000000fc)))

/*
 * GPD video node
 */
typedef struct 
{
 U32 GDP_CTL;
 U32 GDP_AGC;
 U32 GDP_HSRC;
 U32 GDP_VPO;
 U32 GDP_VPS;
 U32 GDP_PML;
 U32 GDP_PMP;
 U32 GDP_SIZE;
 U32 GDP_VSRC;
 U32 GDP_NVN;
 U32 GDP_KEY1;
 U32 GDP_KEY2;
 U32 GDP_HFP;
} tNode;

#endif
