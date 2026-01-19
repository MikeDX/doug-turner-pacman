/******************************************************************************/
/*                        NEWTYPES.H - Defaults types                         */
/******************************************************************************/

#ifndef _NEWTYPES_H_
#define _NEWTYPES_H_

/* C++ support */
/* ----------- */
#ifdef __cplusplus
extern "C" {
#endif

/* Declaration of new defines */
/* -------------------------- */
#define TRUE  1
#define FALSE 0

/* Declaration of new types */
/* ------------------------ */
typedef unsigned int BOOL;
typedef unsigned int DWORD;
typedef signed int S32;
typedef unsigned int U32;
typedef unsigned short U16;
typedef unsigned char U8;
typedef char BYTE;
typedef unsigned short int WORD;
typedef unsigned char UCHAR;
typedef signed long SL32;
typedef char I8;
typedef short I16;
typedef int I32;
typedef long IL32;
typedef volatile unsigned int DU32;
typedef volatile unsigned short DU16;
typedef volatile unsigned char DU8;
typedef volatile signed int DS32;
typedef volatile signed short DS16;
typedef volatile signed char DS8;
typedef volatile int DI32;
typedef volatile short DI16;
typedef volatile char DI8;

/* Definition of STAPI types */
/* ------------------------- */

#define ST_MAX_DEVICE_NAME 16

enum
{
  ST_NO_ERROR = 0,
  ST_ERROR_BAD_PARAMETER,         /* Bad parameter passed */
  ST_ERROR_NO_MEMORY,             /* Memory allocation failed */
  ST_ERROR_UNKNOWN_DEVICE,        /* Unknown device name */
  ST_ERROR_ALREADY_INITIALIZED,   /* Device already initialized */
  ST_ERROR_NO_FREE_HANDLES,       /* Cannot open device again */
  ST_ERROR_OPEN_HANDLE,           /* At least one open handle */
  ST_ERROR_INVALID_HANDLE,        /* Handle is not valid */
  ST_ERROR_FEATURE_NOT_SUPPORTED, /* Feature unavailable */
  ST_ERROR_INTERRUPT_INSTALL,     /* Interrupt install failed */
  ST_ERROR_INTERRUPT_UNINSTALL,   /* Interrupt uninstall failed */
  ST_ERROR_TIMEOUT,               /* Timeout occured */
  ST_ERROR_DEVICE_BUSY            /* Device is currently busy */
};

typedef char *ST_String_t;         /* General purpose string type */
typedef U32 ST_ErrorCode_t;        /* Function return error code */
typedef const char *ST_Revision_t; /* Revision structure */
typedef char ST_DeviceName_t[16];  /* Device name */
typedef int ST_Partition_t;        /* Partition type */
#define STTBX_Report(a)

/* Definition of simple macros */
/* --------------------------- */
#define POKE1(a,v) (*(unsigned char *)a = v)
#define POKE2(a,v) (*(unsigned short *)a = v)
#define POKE4(a,v) (*(int *)a = v)
#define PEEK1(a)   (*(unsigned char *)a)
#define PEEK2(a)   (*(unsigned short *)a)
#define PEEK4(a)   (*(int *)a)

/* Definition of boolean type */
/* -------------------------- */
typedef enum
{
  false = 0,
  true = 1
}
boolean;

/* Definition of clocks */
/* -------------------- */
typedef struct
{
  U32 CPU_clk;
  U32 STBUS_clk;
  U32 PER_clk;
  U32 PCIBUS_clk;
  U32 USB_clk;
  U32 PCISS_clk;
  U32 EMISS_clk;
  U32 LMI_clk;
  U32 PIX_clk;
}
clock_dectect_t;

/* Global variables */
/* ---------------- */
extern clock_dectect_t clocks;

/* C++ support */
/* ----------- */
#ifdef __cplusplus
}
#endif
#endif
