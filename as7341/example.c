/* Example for STM32CubeIDE / HAL */

#include "main.h"
#include "AS7341.h"

extern I2C_HandleTypeDef hi2c1;

AS7341_Handle_t sensor;

void AS7341_Example(void)
{
    if (AS7341_Init(&sensor, &hi2c1, AS7341_MODE_SPM) != HAL_OK) {
        /* Sensor not detected */
        return;
    }

    uint8_t id = AS7341_ReadID(&sensor);

    /* Example settings */
    AS7341_SetATIME(&sensor, 29);
    AS7341_SetASTEP(&sensor, 599);
    AS7341_SetAGAIN(&sensor, 7);

    /* First measurement: F1-F4 + Clear + NIR */
    AS7341_StartMeasure(&sensor, AS7341_CH_F1_F4_CLEAR_NIR);

    AS7341_Data6_t data1;
    AS7341_ReadSpectralDataOne(&sensor, &data1);

    /* Second measurement: F5-F8 + Clear + NIR */
    AS7341_StartMeasure(&sensor, AS7341_CH_F5_F8_CLEAR_NIR);

    AS7341_Data6b_t data2;
    AS7341_ReadSpectralDataTwo(&sensor, &data2);

    (void)id;
}
