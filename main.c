#include "rcc.h"
#include "gpio.h"
#include "systick.h"
#include "i2c.h"
#include "lcd_i2c.h"
#include "adc.h"

#include <stdio.h>

// BASE ADDR of HTU21
#define HTU21_ADDR 0x40


// Function prototype
float HTU21_ReadTemperature(I2C_Handle_t *hi2c);
float HTU21_ReadHumidity(I2C_Handle_t *hi2c);
float TEMT6000(ADC_Handle_t* hadc);

int main(void)
{
    /* Enable Clock */

    // GPIOB
    RCC_EnableAHB1Clock(RCC_AHB1ENR_GPIOAEN);
    RCC_EnableAHB1Clock(RCC_AHB1ENR_GPIOBEN);

    // Enable ADC1
    RCC_EnableAPB2Clock(RCC_APB2ENR_ADC1_EN);
    // Enable I2C1
    RCC_EnableAPB1Clock(RCC_APB1ENR_I2C1EN);


    // GPIO PB6, PB7 for HTU21 and LCD
    GPIO_Handle_t   GPIOB_Handle;
    GPIOB_Handle.Instance                  = GPIOB;
    GPIOB_Handle.GPIO_PinConfig.Pin        = GPIO_PIN_6 | GPIO_PIN_7;
    GPIOB_Handle.GPIO_PinConfig.Mode       = GPIO_MODE_ALTFUNC;
    GPIOB_Handle.GPIO_PinConfig.OType      = GPIO_OTYPE_OPENDRAIN;
    GPIOB_Handle.GPIO_PinConfig.Speed      = GPIO_SPEED_HIGH;
    GPIOB_Handle.GPIO_PinConfig.Pull       = GPIO_PULLUP;
    GPIOB_Handle.GPIO_PinConfig.AltFunc    = 4;

    GPIO_Init(&GPIOB_Handle);

    // GPIO PA1 for TEMT6000
    GPIO_Handle_t   GPIOA_Handle;
    GPIOA_Handle.Instance                  = GPIOA;
    GPIOA_Handle.GPIO_PinConfig.Pin        = GPIO_PIN_1;
    GPIOA_Handle.GPIO_PinConfig.Mode       = GPIO_MODE_ANALOG;
    GPIOA_Handle.GPIO_PinConfig.OType      = GPIO_OTYPE_PUSHPULL;
    GPIOA_Handle.GPIO_PinConfig.Speed      = GPIO_SPEED_HIGH;
    GPIOA_Handle.GPIO_PinConfig.Pull       = GPIO_NOPULL;
    GPIOA_Handle.GPIO_PinConfig.AltFunc    = 0;

    GPIO_Init(&GPIOA_Handle);

    // I2C Config
    I2C_Handle_t                    hi2c;
    hi2c.Instance                   = I2C1;
    hi2c.Init.PeriInputClock        = 16;
    hi2c.Init.ClockSpeed            = 100000;
    hi2c.Init.DutyCycle             = I2C_MASTER_FM_DUTY_2;

    I2C_Init(&hi2c);

    // ADC1 Config
    ADC_Handle_t                    hadc;
    hadc.Instance                   = ADC1;
    hadc.Channel                    = ADC_CHANNEL_1;
    hadc.Align                      = ADC_ALIGN_RIGHT;
    hadc.ConversionMode             = ADC_CONVERSION_CONTINUOUS;
    hadc.ExternalTrig               = ADC_EXTEN_DISABLED;
    hadc.Resolution                 = ADC_RESOLUTION_12;
    hadc.SampleTime                 = ADC_SAMPLETIME_480CYCLES;
    hadc.ScanConvMode               = ADC_SCAN_DISABLED;

    ADC_Init(&hadc);
    ADC_Start(&hadc);

    // Init SYS
    SysTick_Init(1000);

    // Init LCD
	LCD_I2C_Handle_t    hlcd;
    hlcd.hi2c           = &hi2c;
    hlcd.address        = LCD_I2C_ADDR;
    LCD_Init(&hlcd);
    char buffer[20];

    while(1){
        float temp  = HTU21_ReadTemperature(&hi2c);
        float hum   = HTU21_ReadHumidity(&hi2c);
		float light = TEMT6000(&hadc);
			
        LCD_SetCursor(&hlcd,0,0);
        sprintf(buffer,"T:%5.1fC L:%3.0f%%", temp,light);
        LCD_SendString(&hlcd, buffer);

        LCD_SetCursor(&hlcd,1,0);
        sprintf(buffer,"H:%5.1f%%", hum);
        LCD_SendString(&hlcd, buffer);

        // Delay 1s
        delay_ms(2000);
    }
}


float HTU21_ReadTemperature(I2C_Handle_t *hi2c)
{
    uint8_t cmd = 0xF3;
    uint8_t data[2];
    uint16_t raw;

    I2C_Master_Transmit(hi2c, HTU21_ADDR, &cmd, 1, 100);

    delay_ms(60);

    I2C_Master_Receive(hi2c, HTU21_ADDR, data, 2, 100);

    raw = (data[0] << 8) | data[1];
    raw &= 0xFFFC;

    float temp = -46.85 + 175.72 * raw / 65536.0;

    return temp;
}

float HTU21_ReadHumidity(I2C_Handle_t *hi2c)
{
    uint8_t cmd = 0xF5;
    uint8_t data[2];
    uint16_t raw;

    I2C_Master_Transmit(hi2c, HTU21_ADDR, &cmd, 1, 100);

    delay_ms(20);

    I2C_Master_Receive(hi2c, HTU21_ADDR, data, 2, 100);

    raw = (data[0] << 8) | data[1];
    raw &= 0xFFFC;

    float hum = -6 + 125 * raw / 65536.0;

    if(hum > 100) hum = 100;
    if(hum < 0) hum = 0;

    return hum;
}

float TEMT6000(ADC_Handle_t* hadc)
{
    uint16_t raw = ADC_Read(hadc);

    return (raw * 100.0f) / 4095.0f;
}
