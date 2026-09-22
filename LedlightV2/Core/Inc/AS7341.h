#ifndef AS7341_H
#define AS7341_H

#include "stm32f4xx_hal_def.h"  /* Change this include for your STM32 family */

#ifdef __cplusplus
extern "C" {
#endif

/* AS7341 uses 7-bit I2C address 0x39.
 * STM32 HAL expects the address shifted left by one.
 */
#define AS7341_I2C_ADDR       (0x39U << 1)

/* Device registers */
#define AS7341_ENABLE         0x80
#define AS7341_ATIME          0x81
#define AS7341_WTIME          0x83
#define AS7341_ID             0x92

#define AS7341_CH0_DATA_L     0x95
#define AS7341_CH0_DATA_H     0x96

#define AS7341_STATUS         0x71
#define AS7341_STATUS_1       0xA0
#define AS7341_STATUS_2       0xA3
#define AS7341_STATUS_3       0xAF
#define AS7341_STATUS_6       0xB0

#define AS7341_CONFIG         0x70
#define AS7341_CFG_0          0xBF
#define AS7341_CFG_1          0xAA
#define AS7341_CFG_12         0xBC
#define AS7341_PERS            0xBD
#define AS7341_CONTROL        0xFA
#define AS7341_INTENAB        0xF9
#define AS7341_CPIO           0x6B
#define AS7341_GPIO_2         0x6A
#define AS7341_LED            0x74
#define AS7341_ASTEP_L        0xCA
#define AS7341_ASTEP_H        0xCB

/* Spectral threshold registers */
#define AS7341_SP_TH_L_LSB    0xD6
#define AS7341_SP_TH_L_MSB    0xD7
#define AS7341_SP_TH_H_LSB    0xD8
#define AS7341_SP_TH_H_MSB    0xD9

typedef enum {
    AS7341_MODE_SPM  = 0x00,
    AS7341_MODE_SYNS = 0x01,
    AS7341_MODE_SYND = 0x03
} AS7341_Mode_t;

typedef enum {
    AS7341_CH_F1_F4_CLEAR_NIR = 0,
    AS7341_CH_F5_F8_CLEAR_NIR = 1
} AS7341_ChannelMode_t;

typedef struct {
    uint16_t F1;
    uint16_t F2;
    uint16_t F3;
    uint16_t F4;
    uint16_t CLEAR;
    uint16_t NIR;
} AS7341_Data6_t;

typedef struct {
    uint16_t F5;
    uint16_t F6;
    uint16_t F7;
    uint16_t F8;
    uint16_t CLEAR;
    uint16_t NIR;
} AS7341_Data6b_t;

typedef struct {
    I2C_HandleTypeDef *hi2c;
    AS7341_Mode_t mode;
} AS7341_Handle_t;

HAL_StatusTypeDef AS7341_Init(AS7341_Handle_t *dev, I2C_HandleTypeDef *hi2c,
                              AS7341_Mode_t mode);
uint8_t AS7341_ReadID(AS7341_Handle_t *dev);

HAL_StatusTypeDef AS7341_Enable(AS7341_Handle_t *dev, uint8_t on);
HAL_StatusTypeDef AS7341_EnableSpectral(AS7341_Handle_t *dev, uint8_t on);
HAL_StatusTypeDef AS7341_EnableWait(AS7341_Handle_t *dev, uint8_t on);
HAL_StatusTypeDef AS7341_EnableSMUX(AS7341_Handle_t *dev, uint8_t on);
HAL_StatusTypeDef AS7341_EnableFlicker(AS7341_Handle_t *dev, uint8_t on);

HAL_StatusTypeDef AS7341_StartMeasure(AS7341_Handle_t *dev,
                                      AS7341_ChannelMode_t mode);
uint8_t AS7341_MeasureComplete(AS7341_Handle_t *dev);

uint16_t AS7341_GetChannelData(AS7341_Handle_t *dev, uint8_t channel);
void AS7341_ReadSpectralDataOne(AS7341_Handle_t *dev, AS7341_Data6_t *data);
void AS7341_ReadSpectralDataTwo(AS7341_Handle_t *dev, AS7341_Data6b_t *data);

HAL_StatusTypeDef AS7341_SetATIME(AS7341_Handle_t *dev, uint8_t value);
HAL_StatusTypeDef AS7341_SetAGAIN(AS7341_Handle_t *dev, uint8_t value);
HAL_StatusTypeDef AS7341_SetASTEP(AS7341_Handle_t *dev, uint16_t value);
HAL_StatusTypeDef AS7341_SetWTIME(AS7341_Handle_t *dev, uint8_t value);

float AS7341_GetIntegrationTime(AS7341_Handle_t *dev);
float AS7341_GetWTIME_ms(AS7341_Handle_t *dev);

HAL_StatusTypeDef AS7341_EnableLED(AS7341_Handle_t *dev, uint8_t on);
HAL_StatusTypeDef AS7341_ControlLED(AS7341_Handle_t *dev, uint8_t current);

HAL_StatusTypeDef AS7341_SetThreshold(AS7341_Handle_t *dev,
                                      uint16_t low, uint16_t high);
uint16_t AS7341_GetLowThreshold(AS7341_Handle_t *dev);
uint16_t AS7341_GetHighThreshold(AS7341_Handle_t *dev);

HAL_StatusTypeDef AS7341_ClearInterrupt(AS7341_Handle_t *dev);
HAL_StatusTypeDef AS7341_EnableSpectralInterrupt(AS7341_Handle_t *dev, uint8_t on);
uint8_t AS7341_InterruptActive(AS7341_Handle_t *dev);
uint8_t AS7341_GetInterruptSource(AS7341_Handle_t *dev);

HAL_StatusTypeDef AS7341_SetIntChannel(AS7341_Handle_t *dev, uint8_t channel);
HAL_StatusTypeDef AS7341_SetAPERS(AS7341_Handle_t *dev, uint8_t value);

#ifdef __cplusplus
}
#endif

#endif
