#include "AS7341.h"
#include <stddef.h>

/*
 * STM32 HAL conversion of the supplied DFRobot_AS7341.cpp.
 *
 * Important:
 * - The supplied Arduino code uses Wire/TwoWire, delay(), INPUT/OUTPUT and
 *   C++ classes. This version replaces them with STM32 HAL I2C calls.
 * - HAL_I2C_Mem_Read/Write use the AS7341 7-bit address shifted left by 1.
 * - SMUX byte tables below are taken directly from the supplied source.
 */

static HAL_StatusTypeDef wr(AS7341_Handle_t *d, uint8_t reg,
                            const uint8_t *buf, uint16_t len)
{
    return HAL_I2C_Mem_Write(d->hi2c, AS7341_I2C_ADDR, reg,
                             I2C_MEMADD_SIZE_8BIT, (uint8_t *)buf, len, 100);
}

static HAL_StatusTypeDef rd(AS7341_Handle_t *d,
                            uint8_t reg,
                            uint8_t *buf,
                            uint16_t len)
{
    HAL_StatusTypeDef status;

    // Send register address
    status = HAL_I2C_Master_Transmit(
        d->hi2c,
        AS7341_I2C_ADDR,
        &reg,
        1,
        100
    );

    if (status != HAL_OK)
        return status;

    HAL_Delay(10);

    // Read register data
    status = HAL_I2C_Master_Receive(
        d->hi2c,
        AS7341_I2C_ADDR,
        buf,
        len,
        100
    );

    return status;
}

static HAL_StatusTypeDef wr8(AS7341_Handle_t *d, uint8_t reg, uint8_t value)
{
    return wr(d, reg, &value, 1);
}

static uint8_t rd8(AS7341_Handle_t *d, uint8_t reg)
{
    uint8_t value = 0;

    HAL_StatusTypeDef status;

    status = rd(d, reg, &value, 1);

    return value;
}

static void set_bank(AS7341_Handle_t *d, uint8_t bank)
{
    uint8_t v = rd8(d, AS7341_CFG_0);
    if (bank) v |= (1U << 4);
    else      v &= ~(1U << 4);
    (void)wr8(d, AS7341_CFG_0, v);
}

static void config_mode(AS7341_Handle_t *d, AS7341_Mode_t mode)
{
    set_bank(d, 1);
    uint8_t v = rd8(d, AS7341_CONFIG);
    v = (v & ~0x03U) | ((uint8_t)mode & 0x03U);
    (void)wr8(d, AS7341_CONFIG, v);
    set_bank(d, 0);
}

/* Direct conversion of DFRobot F1F4_Clear_NIR() */
static void smux_f1_f4_clear_nir(AS7341_Handle_t *d)
{
    static const uint8_t v[20] = {
        0x30,0x01,0x00,0x00,0x00,0x42,0x00,0x00,0x50,0x00,
        0x00,0x00,0x20,0x04,0x00,0x30,0x01,0x50,0x00,0x06
    };
    for (uint8_t i = 0; i < 20; ++i) (void)wr8(d, i, v[i]);
}

/* Direct conversion of DFRobot F5F8_Clear_NIR() */
static void smux_f5_f8_clear_nir(AS7341_Handle_t *d)
{
    static const uint8_t v[20] = {
        0x00,0x00,0x00,0x40,0x02,0x00,0x10,0x03,0x50,0x10,
        0x03,0x00,0x00,0x00,0x24,0x00,0x00,0x50,0x00,0x06
    };
    for (uint8_t i = 0; i < 20; ++i) (void)wr8(d, i, v[i]);
}

HAL_StatusTypeDef AS7341_Init(AS7341_Handle_t *dev, I2C_HandleTypeDef *hi2c,
                              AS7341_Mode_t mode)
{
    if (!dev || !hi2c) return HAL_ERROR;
    dev->hi2c = hi2c;
    dev->mode = mode;

    HAL_StatusTypeDef s =
        HAL_I2C_IsDeviceReady(hi2c, AS7341_I2C_ADDR, 3, 100);
    if (s != HAL_OK) return s;

    /* Datasheet specifies about 200 us after POR before I2C is usable. */
    HAL_Delay(1);

    return AS7341_Enable(dev, 1);
}

uint8_t AS7341_ReadID(AS7341_Handle_t *dev)
{
    return rd8(dev, AS7341_ID);
}

HAL_StatusTypeDef AS7341_Enable(AS7341_Handle_t *d, uint8_t on)
{
    uint8_t v = rd8(d, AS7341_ENABLE);
    if (on) v |= (1U << 0);
    else    v &= ~(1U << 0);
    return wr8(d, AS7341_ENABLE, v);
}

HAL_StatusTypeDef AS7341_EnableSpectral(AS7341_Handle_t *d, uint8_t on)
{
    uint8_t v = rd8(d, AS7341_ENABLE);
    if (on) v |= (1U << 1);
    else    v &= ~(1U << 1);
    return wr8(d, AS7341_ENABLE, v);
}

HAL_StatusTypeDef AS7341_EnableWait(AS7341_Handle_t *d, uint8_t on)
{
    uint8_t v = rd8(d, AS7341_ENABLE);
    if (on) v |= (1U << 3);
    else    v &= ~(1U << 3);
    return wr8(d, AS7341_ENABLE, v);
}

HAL_StatusTypeDef AS7341_EnableSMUX(AS7341_Handle_t *d, uint8_t on)
{
    uint8_t v = rd8(d, AS7341_ENABLE);
    if (on) v |= (1U << 4);
    else    v &= ~(1U << 4);
    return wr8(d, AS7341_ENABLE, v);
}

HAL_StatusTypeDef AS7341_EnableFlicker(AS7341_Handle_t *d, uint8_t on)
{
    uint8_t v = rd8(d, AS7341_ENABLE);
    if (on) v |= (1U << 6);
    else    v &= ~(1U << 6);
    return wr8(d, AS7341_ENABLE, v);
}

HAL_StatusTypeDef AS7341_StartMeasure(AS7341_Handle_t *d,
                                      AS7341_ChannelMode_t mode)
{
    uint8_t v = rd8(d, AS7341_CFG_0);
    v &= ~(1U << 4);
    if (wr8(d, AS7341_CFG_0, v) != HAL_OK) return HAL_ERROR;

    if (AS7341_EnableSpectral(d, 0) != HAL_OK) return HAL_ERROR;

    /* Required by the supplied DFRobot implementation before SMUX setup. */
    if (wr8(d, 0xAF, 0x10) != HAL_OK) return HAL_ERROR;

    if (mode == AS7341_CH_F1_F4_CLEAR_NIR)
        smux_f1_f4_clear_nir(d);
    else
        smux_f5_f8_clear_nir(d);

    if (AS7341_EnableSMUX(d, 1) != HAL_OK) return HAL_ERROR;

    config_mode(d, d->mode);

    if (AS7341_EnableSpectral(d, 1) != HAL_OK) return HAL_ERROR;

    if (d->mode == AS7341_MODE_SPM) {
        while (!AS7341_MeasureComplete(d))
            HAL_Delay(1);
    }

    return HAL_OK;
}

uint8_t AS7341_MeasureComplete(AS7341_Handle_t *d)
{
    return (rd8(d, AS7341_STATUS_2) & (1U << 6)) ? 1U : 0U;
}

uint16_t AS7341_GetChannelData(AS7341_Handle_t *d, uint8_t channel)
{
    uint8_t b[2] = {0,0};
    if (channel > 5) return 0;
    if (rd(d, AS7341_CH0_DATA_L + (uint8_t)(channel * 2U), b, 2) != HAL_OK)
        return 0;
    return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

void AS7341_ReadSpectralDataOne(AS7341_Handle_t *d, AS7341_Data6_t *data)
{
    if (!data) return;
    data->F1    = AS7341_GetChannelData(d, 0);
    data->F2    = AS7341_GetChannelData(d, 1);
    data->F3    = AS7341_GetChannelData(d, 2);
    data->F4    = AS7341_GetChannelData(d, 3);
    data->CLEAR = AS7341_GetChannelData(d, 4);
    data->NIR   = AS7341_GetChannelData(d, 5);
}

void AS7341_ReadSpectralDataTwo(AS7341_Handle_t *d, AS7341_Data6b_t *data)
{
    if (!data) return;
    data->F5    = AS7341_GetChannelData(d, 0);
    data->F6    = AS7341_GetChannelData(d, 1);
    data->F7    = AS7341_GetChannelData(d, 2);
    data->F8    = AS7341_GetChannelData(d, 3);
    data->CLEAR = AS7341_GetChannelData(d, 4);
    data->NIR   = AS7341_GetChannelData(d, 5);
}

HAL_StatusTypeDef AS7341_SetATIME(AS7341_Handle_t *d, uint8_t value)
{
    return wr8(d, AS7341_ATIME, value);
}

HAL_StatusTypeDef AS7341_SetAGAIN(AS7341_Handle_t *d, uint8_t value)
{
    if (value > 10) value = 10;
    return wr8(d, AS7341_CFG_1, value);
}

HAL_StatusTypeDef AS7341_SetASTEP(AS7341_Handle_t *d, uint16_t value)
{
    uint8_t b[2] = {(uint8_t)(value & 0xFF), (uint8_t)(value >> 8)};
    return wr(d, AS7341_ASTEP_L, b, 2);
}

HAL_StatusTypeDef AS7341_SetWTIME(AS7341_Handle_t *d, uint8_t value)
{
    return wr8(d, AS7341_WTIME, value);
}

float AS7341_GetIntegrationTime(AS7341_Handle_t *d)
{
    uint8_t atime = rd8(d, AS7341_ATIME);
    uint8_t b[2] = {0,0};
    if (rd(d, AS7341_ASTEP_L, b, 2) != HAL_OK) return 0.0f;

    uint16_t astep = (uint16_t)b[0] | ((uint16_t)b[1] << 8);

    /* Datasheet: tint = (ATIME + 1) * (ASTEP + 1) * 2.78 us. */
    return ((float)(atime + 1U) * (float)(astep + 1U) * 2.78f) / 1000.0f;
}

float AS7341_GetWTIME_ms(AS7341_Handle_t *d)
{
    uint8_t v = rd8(d, AS7341_WTIME);
    if (v == 0) return 2.78f;
    if (v == 1) return 5.56f;
    if (v == 255) return 711.0f;
    return 2.78f * (float)(v + 1U);
}

HAL_StatusTypeDef AS7341_EnableLED(AS7341_Handle_t *d, uint8_t on)
{
    set_bank(d, 1);
    uint8_t cfg = rd8(d, AS7341_CONFIG);
    uint8_t led = rd8(d, AS7341_LED);

    if (on) {
        cfg |= (1U << 3);
        led |= (1U << 7);
    } else {
        cfg &= ~(1U << 3);
        led &= ~(1U << 7);
    }

    HAL_StatusTypeDef s1 = wr8(d, AS7341_CONFIG, cfg);
    HAL_StatusTypeDef s2 = wr8(d, AS7341_LED, led);
    set_bank(d, 0);
    return (s1 == HAL_OK && s2 == HAL_OK) ? HAL_OK : HAL_ERROR;
}

HAL_StatusTypeDef AS7341_ControlLED(AS7341_Handle_t *d, uint8_t current)
{
    if (current < 1) current = 1;
    current--;
    if (current > 19) current = 19;

    set_bank(d, 1);
    uint8_t v = (uint8_t)(0x80U | (current & 0x7FU));
    HAL_StatusTypeDef s = wr8(d, AS7341_LED, v);
    HAL_Delay(100);
    set_bank(d, 0);
    return s;
}

HAL_StatusTypeDef AS7341_SetThreshold(AS7341_Handle_t *d,
                                      uint16_t low, uint16_t high)
{
    if (low >= high) return HAL_ERROR;

    uint8_t b[2];
    b[0] = (uint8_t)(high >> 8); b[1] = (uint8_t)high;
    if (wr(d, AS7341_SP_TH_H_MSB, b, 1) != HAL_OK) return HAL_ERROR;
    if (wr(d, AS7341_SP_TH_H_LSB, &b[1], 1) != HAL_OK) return HAL_ERROR;

    b[0] = (uint8_t)(low >> 8); b[1] = (uint8_t)low;
    if (wr(d, AS7341_SP_TH_L_MSB, b, 1) != HAL_OK) return HAL_ERROR;
    return wr(d, AS7341_SP_TH_L_LSB, &b[1], 1);
}

uint16_t AS7341_GetLowThreshold(AS7341_Handle_t *d)
{
    uint8_t b[2];
    if (rd(d, AS7341_SP_TH_L_LSB, b, 2) != HAL_OK) return 0;
    return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

uint16_t AS7341_GetHighThreshold(AS7341_Handle_t *d)
{
    uint8_t b[2];
    if (rd(d, AS7341_SP_TH_H_LSB, b, 2) != HAL_OK) return 0;
    return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

HAL_StatusTypeDef AS7341_ClearInterrupt(AS7341_Handle_t *d)
{
    return wr8(d, AS7341_STATUS_1, 0xFF);
}

HAL_StatusTypeDef AS7341_EnableSpectralInterrupt(AS7341_Handle_t *d, uint8_t on)
{
    uint8_t v = rd8(d, AS7341_INTENAB);
    if (on) v |= (1U << 3);
    else    v &= ~(1U << 3);
    return wr8(d, AS7341_INTENAB, v);
}

uint8_t AS7341_InterruptActive(AS7341_Handle_t *d)
{
    return (rd8(d, AS7341_STATUS_1) & 0x80U) ? 1U : 0U;
}

uint8_t AS7341_GetInterruptSource(AS7341_Handle_t *d)
{
    return rd8(d, AS7341_STATUS_3);
}

HAL_StatusTypeDef AS7341_SetIntChannel(AS7341_Handle_t *d, uint8_t channel)
{
    if (channel >= 5) return HAL_ERROR;
    uint8_t v = rd8(d, AS7341_CFG_12);
    v = (v & ~0x07U) | channel;
    return wr8(d, AS7341_CFG_12, v);
}

HAL_StatusTypeDef AS7341_SetAPERS(AS7341_Handle_t *d, uint8_t value)
{
    uint8_t v = rd8(d, AS7341_PERS);
    v = (v & ~0x0FU) | (value & 0x0FU);
    return wr8(d, AS7341_PERS, v);
}
