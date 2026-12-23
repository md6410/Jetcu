#ifndef ACS37800_H
#define ACS37800_H

#include "main.h"




//EEPROM Registers : Bit Field definitions

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t qvo_fine : 9;
      uint32_t sns_fine : 10;
      uint32_t crs_sns : 3;
      uint32_t iavgselen : 1;
      uint32_t pavgselen : 1;
      uint32_t reserved : 2;
      uint32_t ECC : 6;
    } bits;
  } data;
} ACS37800_REGISTER_0B_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t rms_avg_1 : 7;
      uint32_t rms_avg_2 : 10;
      uint32_t vchan_offset_code : 8;
      uint32_t reserved : 1;
      uint32_t ECC : 6;
    } bits;
  } data;
} ACS37800_REGISTER_0C_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t reserved1 : 7;
      uint32_t ichan_del_en : 1;
      uint32_t reserved2 : 1;
      uint32_t chan_del_sel : 3;
      uint32_t reserved3 : 1;
      uint32_t fault : 8;
      uint32_t fltdly : 3;
      uint32_t reserved4 : 2;
      uint32_t ECC : 6;
    } bits;
  } data;
} ACS37800_REGISTER_0D_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t vevent_cycs : 6;
      uint32_t reserved1 : 2;
      uint32_t overvreg : 6;
      uint32_t undervreg : 6;
      uint32_t delaycnt_sel : 1;
      uint32_t halfcycle_en : 1;
      uint32_t squarewave_en : 1;
      uint32_t zerocrosschansel : 1;
      uint32_t zerocrossedgesel : 1;
      uint32_t reserved2 : 1;
      uint32_t ECC : 6;
    } bits;
  } data;
} ACS37800_REGISTER_0E_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t reserved1 : 2;
      uint32_t i2c_slv_addr : 7;
      uint32_t i2c_dis_slv_addr : 1;
      uint32_t dio_0_sel : 2;
      uint32_t dio_1_sel : 2;
      uint32_t n : 10;
      uint32_t bypass_n_en : 1;
      uint32_t reserved2 : 1;
      uint32_t ECC : 6;
    } bits;
  } data;
} ACS37800_REGISTER_0F_t;

//Volatile Registers : Bit Field definitions

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t vrms : 16;
      uint32_t irms : 16;
    } bits;
  } data;
} ACS37800_REGISTER_20_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t pactive : 16;
      uint32_t pimag : 16;
    } bits;
  } data;
} ACS37800_REGISTER_21_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t papparent : 16;
      uint32_t pfactor : 11;
      uint32_t posangle : 1;
      uint32_t pospf : 1;
    } bits;
  } data;
} ACS37800_REGISTER_22_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t numptsout : 10;
    } bits;
  } data;
} ACS37800_REGISTER_25_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t vrmsavgonesec : 16;
      uint32_t irmsavgonesec : 16;
    } bits;
  } data;
} ACS37800_REGISTER_26_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t vrmsavgonemin : 16;
      uint32_t irmsavgonemin : 16;
    } bits;
  } data;
} ACS37800_REGISTER_27_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t pactavgonesec : 16;
    } bits;
  } data;
} ACS37800_REGISTER_28_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t pactavgonemin : 16;
    } bits;
  } data;
} ACS37800_REGISTER_29_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t vcodes : 16;
      uint32_t icodes : 16;
    } bits;
  } data;
} ACS37800_REGISTER_2A_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t pinstant : 16;
    } bits;
  } data;
} ACS37800_REGISTER_2C_t;

typedef struct
{
  union
  {
    uint32_t all;
    struct
    {
      uint32_t vzerocrossout : 1;
      uint32_t faultout : 1;
      uint32_t faultlatched : 1;
      uint32_t overvoltage : 1;
      uint32_t undervoltage : 1;
    } bits;
  } data;
} ACS37800_REGISTER_2D_t;

//Register Field Enums

typedef enum
{
  ACS37800_CRS_SNS_1X = 0,
  ACS37800_CRS_SNS_2X,
  ACS37800_CRS_SNS_3X,
  ACS37800_CRS_SNS_3POINT5X,
  ACS37800_CRS_SNS_4X,
  ACS37800_CRS_SNS_4POINT5X, // This appears to be the default
  ACS37800_CRS_SNS_5POINT5X,
  ACS37800_CRS_SNS_8X
} ACS37800_CRS_SNS_e; //Coarse gain for the current channel


typedef enum
{
  ACS37800_FLTDLY_0000 = 0,
  ACS37800_FLTDLY_0475 = 2, //4.75 microseconds
  ACS37800_FLTDLY_0925, //9.25 microseconds
  ACS37800_FLTDLY_1375,
  ACS37800_FLTDLY_1850,
  ACS37800_FLTDLY_2325,
  ACS37800_FLTDLY_2775 //27.75 microseconds
} ACS37800_FLTDLY_e; //Fault Delay

typedef enum
{
  ACS37800_DIO0_FUNC_ZERO_CROSSING = 0,
  ACS37800_DIO0_FUNC_OVERVOLTAGE,
  ACS37800_DIO0_FUNC_UNDERVOLTAGE,
  ACS37800_DIO0_FUNC_OV_OR_UV
} ACS37800_DIO0_FUNC_e; //DIO_0 Function

typedef enum
{
  ACS37800_DIO1_FUNC_OVERCURRENT = 0,
  ACS37800_DIO1_FUNC_UNDERVOLTAGE,
  ACS37800_DIO1_FUNC_OVERVOLTAGE,
  ACS37800_DIO1_FUNC_OV_OR_UV_OR_OCF_LAT
} ACS37800_DIO1_FUNC_e; //DIO_1 Function

typedef enum
{
  ACS37800_EEPROM_ECC_NO_ERROR = 0,
  ACS37800_EEPROM_ECC_ERROR_CORRECTED,
  ACS37800_EEPROM_ECC_ERROR_UNCORRECTABLE,
  ACS37800_EEPROM_ECC_NO_MEANING
} ACS37800_EEPROM_ECC_e; //EEPROM ECC Errors

bool acsInit(void);
bool readInstantaneous(float *vInst, float *iInst, float *pInst);
#endif

