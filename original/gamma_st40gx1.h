/******************************************************************************/
/*                        ST40GX1.H - Defaults types                          */
/******************************************************************************/

#ifndef _INC_ST40GX1_H_
#define _INC_ST40GX1_H_

/* C++ support */
/* ----------- */
#ifdef __cplusplus
extern "C" {
#endif

/* The upper 32Mbytes of LMI are used to store datas, access via P2 */
/* ---------------------------------------------------------------- */
#define GFX_MEMORY_ADDRESS 0xAA000000
#define GFX_MEMORY_SIZE    32*1024*1024       

/* Miscellaneous */
/* ------------- */
#define SYSCONF_SYS_CON2  (*((DU32 *)0xBB190018))
#define PIXCLKCON_CONTROL (*((DU32 *)0xBB450008))

/* DAC registers */
/* ------------- */
#define DENC_DAC_IF_TIMING   (*((DU32 *)0xBB440800))
#define DENC_DAC_IF_CONTROL1 (*((DU32 *)0xBB440010))
#define DENC_DAC_IF_CONTROL2 (*((DU32 *)0xBB440020))

/* DENC registers */
/* -------------- */
#define DENC_CFG0 (*((DU32 *)0xBB430000))
#define DENC_CFG1 (*((DU32 *)0xBB430008))
#define DENC_CFG2 (*((DU32 *)0xBB430010))
#define DENC_CFG3 (*((DU32 *)0xBB430018))
#define DENC_CFG4 (*((DU32 *)0xBB430020))
#define DENC_CFG5 (*((DU32 *)0xBB430028))
#define DENC_CFG6 (*((DU32 *)0xBB430030))
#define DENC_CFG7 (*((DU32 *)0xBB430038))
#define DENC_CFG8 (*((DU32 *)0xBB430040))
#define DENC_CFG9 (*((DU32 *)0xBB430288))

/* ClockGen A Registers */
/* -------------------- */
#define CLOCKGENA_PLL1CR1	(*((DU32 *)0xBB040000))
#define CLOCKGENA_PLL1CR2	(*((DU32 *)0xBB040008))
#define CLOCKGENA_PLL2CR	(*((DU32 *)0xBB040010))
#define CLOCKGENA_STBREQCR	(*((DU32 *)0xBB040018))
#define CLOCKGENA_STBREQCR_SET	(*((DU32 *)0xBB040020))
#define CLOCKGENA_STBREQCR_CLR	(*((DU32 *)0xBB040028))
#define CLOCKGENA_STBACKCR	(*((DU32 *)0xBB040030))
#define CLOCKGENA_CLK4CR	(*((DU32 *)0xBB040038))
#define CLOCKGENA_CPG_BYPASS	(*((DU32 *)0xBB040040))
#define CLOCKGENA_PLL2_MUXCR	(*((DU32 *)0xBB040048))
#define CLOCKGENA_CLK1CR	(*((DU32 *)0xBB040050))
#define CLOCKGENA_CLK2CR	(*((DU32 *)0xBB040058))
#define CLOCKGENA_CLK3CR	(*((DU32 *)0xBB040060))

/* ClockGen B Registers */
/* -------------------- */
#define CLOCKGENB_PLL1CR1	(*((DU32 *)0xBB100000))
#define CLOCKGENB_PLL1CR2	(*((DU32 *)0xBB100008))
#define CLOCKGENB_PLL2CR	(*((DU32 *)0xBB100010))
#define CLOCKGENB_STBREQCR	(*((DU32 *)0xBB100018))
#define CLOCKGENB_STBREQCR_SET	(*((DU32 *)0xBB100020))
#define CLOCKGENB_STBREQCR_CLR	(*((DU32 *)0xBB100028))
#define CLOCKGENB_STBACKCR	(*((DU32 *)0xBB100030))
#define CLOCKGENB_CPG_BYPASS	(*((DU32 *)0xBB100040))
#define CLOCKGENB_PLL2_MUXCR	(*((DU32 *)0xBB100048))
#define CLOCKGENB_CLK1CR	(*((DU32 *)0xBB100050))
#define CLOCKGENB_CLK2CR	(*((DU32 *)0xBB100058))
#define CLOCKGENB_CLK_SELCR	(*((DU32 *)0xBB100068))

/* Timer registers */
/* --------------- */
#define TMU_TOCR  (*((DU8  *)0xBFD80000))
#define TMU_TSTR  (*((DU8  *)0xBFD80004))
#define TMU_TCOR0 (*((DU32 *)0xBFD80008))
#define TMU_TCNT0 (*((DU32 *)0xBFD8000C))
#define TMU_TCR0  (*((DU16 *)0xBFD80010))
#define TMU_TCOR1 (*((DU32 *)0xBFD80014))
#define TMU_TCNT1 (*((DU32 *)0xBFD80018))
#define TMU_TCR1  (*((DU16 *)0xBFD8001C))
#define TMU_TCOR2 (*((DU32 *)0xBFD80020))
#define TMU_TCNT2 (*((DU32 *)0xBFD80024))
#define TMU_TCR2  (*((DU16 *)0xBFD80028))
#define TMU_TCPR2 (*((DU32 *)0xBFD8002C))

/* VTG registers */
/* ------------- */
#define VTG_MOD      (*(DU32 *)(0xBB420224))
#define VTG_CLKLN    (*(DU32 *)(0xBB420228))
#define VTG_H_HD     (*(DU32 *)(0xBB42022C))
#define VTG_TOP_V_VD (*(DU32 *)(0xBB420230))
#define VTG_BOT_V_VD (*(DU32 *)(0xBB420234))
#define VTG_TOP_V_HD (*(DU32 *)(0xBB420238))
#define VTG_BOT_V_HD (*(DU32 *)(0xBB42023C))
#define VTG_HLFLN    (*(DU32 *)(0xBB420240))
#define VTG_SRST     (*(DU32 *)(0xBB420248))
#define VTG_ITM      (*(DU32 *)(0xBB420298))
#define VTG_ITS      (*(DU32 *)(0xBB42029C))
#define VTG_STA      (*(DU32 *)(0xBB4202A0))
#define VTG_TOP      0x10
#define VTG_BOTTOM   0x08

/* Interrupt registers */
/* ------------------- */
#define INTEVT         (*(DU32 *)(0xFF000028))
#define INTC2_PRI00    (*(DU32 *)(0xBE080000))
#define INTC2_PRI04    (*(DU32 *)(0xBE080004))
#define INTC2_PRI08    (*(DU32 *)(0xBE080008))
#define INTC2_REQ00    (*(DU32 *)(0xBE080020))
#define INTC2_REQ04    (*(DU32 *)(0xBE080024))
#define INTC2_REQ08    (*(DU32 *)(0xBE080028))
#define INTC2_MSK00    (*(DU32 *)(0xBE080040))
#define INTC2_MSK04    (*(DU32 *)(0xBE080044))
#define INTC2_MSK08    (*(DU32 *)(0xBE080048))
#define INTC2_MSKCLR00 (*(DU32 *)(0xBE080060))
#define INTC2_MSKCLR04 (*(DU32 *)(0xBE080064))
#define INTC2_MSKCLR08 (*(DU32 *)(0xBE080068))
#define INTC2_MODE     (*(DU32 *)(0xBE080080))
#define INTC_ICR       (*(DU16 *)(0xBFD00000))
#define INTC_IPRA      (*(DU16 *)(0xBFD00004))
#define INTC_IPRB      (*(DU16 *)(0xBFD00008))
#define INTC_IPRC      (*(DU32 *)(0xBFD0000C))
#define INTC_IPRD      (*(DU16 *)(0xBFD00010))

/* List of event interrupts */
/* ------------------------ */
#define EVT_TMU0           0x0400
#define EVT_TMU1           0x0420
#define EVT_VTG            0x1780
#define EVT_DVP0           0x17A0
#define EVT_DVP1           0x17C0
#define EVT_BLIT_COMPLETED 0x1200
#define EVT_BLIT_2         0x1220
#define EVT_BLIT_3         0x1240
#define EVT_BLIT_4         0x1260

/* GAMMA CELL Interface Registers */
/* ------------------------------ */

/* DVP0 registers */
#define DVP0_CTL   (*(DU32 *)(0xBB420000))
#define DVP0_TFO   (*(DU32 *)(0xBB420004))
#define DVP0_TFS   (*(DU32 *)(0xBB420008))
#define DVP0_BFO   (*(DU32 *)(0xBB42000C))
#define DVP0_BFS   (*(DU32 *)(0xBB420010))
#define DVP0_VTP   (*(DU32 *)(0xBB420014))
#define DVP0_VBP   (*(DU32 *)(0xBB420018))
#define DVP0_VMP   (*(DU32 *)(0xBB42001C))
#define DVP0_CVS   (*(DU32 *)(0xBB420020))
#define DVP0_VSD   (*(DU32 *)(0xBB420024))
#define DVP0_HSD   (*(DU32 *)(0xBB420028))
#define DVP0_HLL   (*(DU32 *)(0xBB42002C))
#define DVP0_HSRC  (*(DU32 *)(0xBB420030))
#define DVP0_HFC   (*(DU32 *)(0xBB420034))            
#define DVP0_VSRC  (*(DU32 *)(0xBB420060))            
#define DVP0_VFC   (*(DU32 *)(0xBB420064))            
#define DVP0_ITM   (*(DU32 *)(0xBB420098))            
#define DVP0_ITS   (*(DU32 *)(0xBB42009C))            
#define DVP0_STA   (*(DU32 *)(0xBB4200A0))            
#define DVP0_LNSTA (*(DU32 *)(0xBB4200A4))            
#define DVP0_HLFLN (*(DU32 *)(0xBB4200A8))            
#define DVP0_ABA   (*(DU32 *)(0xBB4200AC))            
#define DVP0_AEA   (*(DU32 *)(0xBB4200B0))            
#define DVP0_APS   (*(DU32 *)(0xBB4200B4))            
#define DVP0_PKZ   (*(DU32 *)(0xBB4200FC))            
                                          
/* DVP1 registers */                      
#define DVP1_CTL   (*(DU32 *)(0xBB420100))
#define DVP1_TFO   (*(DU32 *)(0xBB420104))
#define DVP1_TFS   (*(DU32 *)(0xBB420108))
#define DVP1_BFO   (*(DU32 *)(0xBB42010C))
#define DVP1_BFS   (*(DU32 *)(0xBB420110))
#define DVP1_VTP   (*(DU32 *)(0xBB420114))
#define DVP1_VBP   (*(DU32 *)(0xBB420118))
#define DVP1_VMP   (*(DU32 *)(0xBB42011C))
#define DVP1_CVS   (*(DU32 *)(0xBB420120))
#define DVP1_VSD   (*(DU32 *)(0xBB420124))
#define DVP1_HSD   (*(DU32 *)(0xBB420128))
#define DVP1_HLL   (*(DU32 *)(0xBB42012C))
#define DVP1_HSRC  (*(DU32 *)(0xBB420130))
#define DVP1_HFC   (*(DU32 *)(0xBB420134))
#define DVP1_VSRC  (*(DU32 *)(0xBB420160))
#define DVP1_VFC   (*(DU32 *)(0xBB420164))
#define DVP1_ITM   (*(DU32 *)(0xBB420198))
#define DVP1_ITS   (*(DU32 *)(0xBB42019C))
#define DVP1_STA   (*(DU32 *)(0xBB4201A0))
#define DVP1_LNSTA (*(DU32 *)(0xBB4201A4))
#define DVP1_HLFLN (*(DU32 *)(0xBB4201A8))
#define DVP1_ABA   (*(DU32 *)(0xBB4201AC))
#define DVP1_AEA   (*(DU32 *)(0xBB4201B0))
#define DVP1_APS   (*(DU32 *)(0xBB4201B4))
#define DVP1_PKZ   (*(DU32 *)(0xBB4201FC))

/* VTG registers */
#define VTG_MOD      (*(DU32 *)(0xBB420224))
#define VTG_CLKLN    (*(DU32 *)(0xBB420228))
#define VTG_H_HD     (*(DU32 *)(0xBB42022C))
#define VTG_TOP_V_VD (*(DU32 *)(0xBB420230))
#define VTG_BOT_V_VD (*(DU32 *)(0xBB420234))
#define VTG_TOP_V_HD (*(DU32 *)(0xBB420238))
#define VTG_BOT_V_HD (*(DU32 *)(0xBB42023C))
#define VTG_HLFLN    (*(DU32 *)(0xBB420240))
#define VTG_SRST     (*(DU32 *)(0xBB420248))
#define VTG_ITM      (*(DU32 *)(0xBB420298))
#define VTG_ITS      (*(DU32 *)(0xBB42029C))
#define VTG_STA      (*(DU32 *)(0xBB4202A0))

/* Mixer registers */
#define MIX_CTL  (*(DU32 *)(0xBB410500))
#define MIX_BKC  (*(DU32 *)(0xBB410504))
#define MIX_BCO  (*(DU32 *)(0xBB41050C))
#define MIX_BCS  (*(DU32 *)(0xBB410510))
#define MIX_AVO  (*(DU32 *)(0xBB410528))
#define MIX_AVS  (*(DU32 *)(0xBB41052C))

/* Cursor registers */
#define CUR_CTL  (*(DU32 *)(0xBB410000))
#define CUR_VPO  (*(DU32 *)(0xBB41000C))
#define CUR_PML  (*(DU32 *)(0xBB410014))
#define CUR_PMP  (*(DU32 *)(0xBB410018))
#define CUR_SIZE (*(DU32 *)(0xBB41001C))
#define CUR_CML  (*(DU32 *)(0xBB410020))
#define CUR_AWS  (*(DU32 *)(0xBB410028))
#define CUR_AWE  (*(DU32 *)(0xBB41002C))
#define CUR_PKZ  (*(DU32 *)(0xBB4100FC))

/* GDP registers */
#define GDP1_NVN (*(DU32 *)(0xBB410124))
#define GDP2_NVN (*(DU32 *)(0xBB410224))
#define GDP3_NVN (*(DU32 *)(0xBB410324))
#define GDP4_NVN (*(DU32 *)(0xBB410424))

/* Node structure */
typedef struct stNode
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

/* Blitter structure */
typedef struct stBlit
{
 U32 BLT_NIP;
 U32 BLT_USER;
 U32 BLT_INS;
 U32 BLT_S1BA;
 U32 BLT_S1TY;
 U32 BLT_S1XY;
 U32 BLT_S1SZ;
 U32 BLT_S1CF;
 U32 BLT_S2BA;
 U32 BLT_S2TY;
 U32 BLT_S2XY;
 U32 BLT_S2SZ;
 U32 BLT_S2CF;
 U32 BLT_TBA;
 U32 BLT_TTY;
 U32 BLT_TXY;
 U32 BLT_CWO;
 U32 BLT_CWS;
 U32 BLT_CCO;
 U32 BLT_CML;
 U32 BLT_RZC;
 U32 BLT_HFP;
 U32 BLT_VFP;
 U32 BLT_RSF;
 U32 BLT_FF0;
 U32 BLT_FF1;
 U32 BLT_FF2;
 U32 BLT_FF3;
 U32 BLT_ACK;
 U32 BLT_KEY1;
 U32 BLT_KEY2;
 U32 BLT_PMK;
 U32 BLT_RST;
 U32 BLT_XYL;
 U32 BLT_XYP;
} tBlit;

/* Blitter registers */
#define BLIT_CTL  (*(DU32 *)(0xBB400A00))
#define BLIT_STA1 (*(DU32 *)(0xBB400A04))
#define BLIT_STA2 (*(DU32 *)(0xBB400A08))
#define BLIT_STA3 (*(DU32 *)(0xBB400A0C))
#define BLIT_NIP  (*(DU32 *)(0xBB400A10))
#define BLIT_USR  (*(DU32 *)(0xBB400A14))
#define BLIT_INS  (*(DU32 *)(0xBB400A18))
#define BLIT_S1BA (*(DU32 *)(0xBB400A1C))
#define BLIT_S1TY (*(DU32 *)(0xBB400A20))
#define BLIT_S1XY (*(DU32 *)(0xBB400A24))
#define BLIT_S1SZ (*(DU32 *)(0xBB400A28))
#define BLIT_TSZ  (*(DU32 *)(0xBB400A28))
#define BLIT_S1CF (*(DU32 *)(0xBB400A2C))
#define BLIT_S2BA (*(DU32 *)(0xBB400A30))
#define BLIT_S2TY (*(DU32 *)(0xBB400A34))
#define BLIT_S2XY (*(DU32 *)(0xBB400A38))
#define BLIT_S2SZ (*(DU32 *)(0xBB400A3C))
#define BLIT_S2CF (*(DU32 *)(0xBB400A40))
#define BLIT_TBA  (*(DU32 *)(0xBB400A44))
#define BLIT_TTY  (*(DU32 *)(0xBB400A48))
#define BLIT_TXY  (*(DU32 *)(0xBB400A4C))
#define BLIT_CWO  (*(DU32 *)(0xBB400A50))
#define BLIT_CWS  (*(DU32 *)(0xBB400A54))
#define BLIT_CCO  (*(DU32 *)(0xBB400A58))
#define BLIT_CML  (*(DU32 *)(0xBB400A5C))
#define BLIT_RZC  (*(DU32 *)(0xBB400A60))
#define BLIT_HFP  (*(DU32 *)(0xBB400A64))
#define BLIT_VFP  (*(DU32 *)(0xBB400A68))
#define BLIT_RSF  (*(DU32 *)(0xBB400A6C))
#define BLIT_FF0  (*(DU32 *)(0xBB400A70))
#define BLIT_FF1  (*(DU32 *)(0xBB400A74))
#define BLIT_FF2  (*(DU32 *)(0xBB400A78))
#define BLIT_FF3  (*(DU32 *)(0xBB400A7C))
#define BLIT_ACK  (*(DU32 *)(0xBB400A80))
#define BLIT_KEY1 (*(DU32 *)(0xBB400A84))
#define BLIT_KEY2 (*(DU32 *)(0xBB400A88))
#define BLIT_PMK  (*(DU32 *)(0xBB400A8C))
#define BLIT_RST  (*(DU32 *)(0xBB400A90))
#define BLIT_XYL  (*(DU32 *)(0xBB400A94))
#define BLIT_XYP  (*(DU32 *)(0xBB400A98))
#define BLIT_PKZ  (*(DU32 *)(0xBB400AFC))

/* C++ support */
/* ----------- */
#ifdef __cplusplus
}
#endif
#endif
