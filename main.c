#include "rcc.h"
#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "lcd_i2c.h"

#include <stdio.h>

// BASE ADDR of HTU21
#define HTU21_ADDR 0x40


// Function prototype
float HTU21_ReadTemperature(I2C_Handle_t *hi2c);
float HTU21_ReadHumidity(I2C_Handle_t *hi2c);


int main(void)
{
    /* Enable Clock */

    // GPIOB
    RCC_EnableAHB1Clock(RCC_AHB1ENR_GPIOBEN);

    // I2C1
    RCC_EnableAPB1Clock(RCC_APB1ENR_I2C1EN);

    // GPIO PB6, PB7 for I2C
    GPIO_Handle_t   hGPIO;
    hGPIO.Instance                  = GPIOB;
    hGPIO.GPIO_PinConfig.Pin        = GPIO_PIN_6 | GPIO_PIN_7;
    hGPIO.GPIO_PinConfig.Mode       = GPIO_MODE_ALTFUNC;
    hGPIO.GPIO_PinConfig.OType      = GPIO_OTYPE_OPENDRAIN;
    hGPIO.GPIO_PinConfig.Speed      = GPIO_SPEED_HIGH;
    hGPIO.GPIO_PinConfig.Pull       = GPIO_PULLUP;
    hGPIO.GPIO_PinConfig.AltFunc    = 4;

    GPIO_Init(&hGPIO);

    // I2C Config
    I2C_Handle_t    hi2c;
    hi2c.Instance                   = I2C1;
    hi2c.Init.PeriInputClock        = 16;
    hi2c.Init.ClockSpeed            = 100000;
    hi2c.Init.DutyCycle             = I2C_MASTER_FM_DUTY_2;

    I2C_Init(&hi2c);

    // Init SYS
    SysTick_Init(1000);

    // Init LCD
		LCD_I2C_Handle_t    hlcd;
    hlcd.hi2c           = &hi2c;
    hlcd.address        = LCD_I2C_ADDR;
    LCD_Init(&hlcd);
    char buffer[20];

    while(1){
        float temp = HTU21_ReadTemperature(&hi2c);
        float hum  = HTU21_ReadHumidity(&hi2c);

        LCD_SetCursor(&hlcd,0,0);
        sprintf(buffer,"Temp: %.2f C", temp);
        LCD_SendString(&hlcd, buffer);

        LCD_SetCursor(&hlcd,1,0);
        sprintf(buffer,"Hum: %.2f %%", hum);
        LCD_SendString(&hlcd, buffer);

        // Delay 1s
        delay_ms(500);
    }
}


float HTU21_ReadTemperature(I2C_Handle_t *hi2c)
{
    uint8_t cmd = 0xE3;
    uint8_t data[2];
    uint16_t raw;

    I2C_Master_Transmit(hi2c, HTU21_ADDR, &cmd, 1, 100);

    delay_ms(50);

    I2C_Master_Receive(hi2c, HTU21_ADDR, data, 2, 100);

    // 16 bit data: data[0] data[1]
    raw = (data[0] << 8) | data[1];

    // Clear Status: raw[0] and raw[1]
    raw &= 0xFFFC;

    return -46.85 + 175.72 * raw / 65536.0;
}

float HTU21_ReadHumidity(I2C_Handle_t *hi2c)
{
    uint8_t cmd = 0xE5;
    uint8_t data[2];
    uint16_t raw;

    I2C_Master_Transmit(hi2c, HTU21_ADDR, &cmd, 1, 100);

    delay_ms(20);

    I2C_Master_Receive(hi2c, HTU21_ADDR, data, 2, 100);

    raw = (data[0] << 8) | data[1];
    raw &= 0xFFFC;

    return -6 + 125 * raw / 65536.0;
}
