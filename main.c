#include "stm32f4xx.h"

/* ================= DEFINES ================= */
#define SERVO_ON    2000
#define SERVO_OFF   1500

/* ================= SYSTEM MODE ================= */
typedef enum {
    MODE_OFF = 0,
    MODE_MANUAL,
    MODE_AUTO
} SystemMode;

SystemMode mode = MODE_OFF;

/* ================= VARIABLES ================= */
uint16_t adc_value;
float temperature;
char where = 'O';

/* ================= DELAY ================= */
void delay_ms(int ms)
{
    for (int i = 0; i < ms * 4000; i++);
}

/* ================= ADC INIT (LM35 PA1) ================= */
void ADC1_Init(void)
{
    RCC->APB2ENR |= (1 << 8);
    RCC->AHB1ENR |= (1 << 0);

    GPIOA->MODER |= (3 << 2);    // PA1 analog

    ADC->CCR |= (1 << 16);
    ADC1->SQR3 = 1;
    ADC1->SMPR2 |= (7 << 3);

    ADC1->CR2 |= (1 << 0);
    delay_ms(10);
}

uint16_t ADC1_Read(void)
{
    ADC1->CR2 |= (1 << 30);
    while (!(ADC1->SR & (1 << 1)));
    return ADC1->DR;
}

/* ================= GPIO INIT ================= */
void GPIO_Init(void)
{
    RCC->AHB1ENR |= (1 << 0);
    RCC->AHB1ENR |= (1 << 2);

    // LEDs
    GPIOC->MODER |= (1 << 16); // PC8 Yellow
    GPIOC->MODER |= (1 << 18); // PC9 Red

    // Buttons
    GPIOA->MODER &= ~(3 << 4); // PA2
    GPIOA->PUPDR |=  (2 << 4); // pull-down

    GPIOA->MODER &= ~(3 << 6); // PA3
    GPIOA->PUPDR |=  (2 << 6); // pull-down
}

/* ================= PWM INIT ================= */
void PWM_Init(void)
{
    RCC->APB1ENR |= (1 << 0);
    RCC->AHB1ENR |= (1 << 0);

    GPIOA->MODER &= ~(3 << 0);
    GPIOA->MODER |=  (2 << 0);
		GPIOA->AFR[0] &= ~(0xF << 0);
    GPIOA->AFR[0] |=  (1 << 0);

    TIM2->PSC = 16 -1;
    TIM2->ARR = 20000 - 1;
	
		TIM2->CCMR1 &= ~(7 << 4);

    TIM2->CCMR1 |= (6 << 4);
    TIM2->CCER  |= (1 << 0);
    TIM2->CR1   |= (1 << 0);

    TIM2->CCR1 = SERVO_OFF;
}

/* ================= MAIN ================= */
int main(void)
{
    ADC1_Init();
    GPIO_Init();
    PWM_Init();
		mode = MODE_MANUAL;

    while (1)
    {
        /* ===== MANUAL BUTTON (PA2) ===== */
				if (GPIOA->IDR & (1 << 2))
				{
						if (mode == MODE_MANUAL){
								mode = MODE_OFF;
						}
						else if (mode == MODE_OFF){
								mode = MODE_MANUAL;
						}
						while (GPIOA->IDR & (1 << 2));
				}

        /* ===== AUTO BUTTON (PA3) ===== */
        else if (GPIOA->IDR & (1 << 3))
        {
            delay_ms(20);
            if (GPIOA->IDR & (1 << 3))
            {
                if (mode == MODE_AUTO)
                    mode = MODE_OFF;
                else
                    mode = MODE_AUTO;

                while (GPIOA->IDR & (1 << 3));
            }
        }

        /* ===== TEMPERATURE ===== */
        adc_value = ADC1_Read();
        temperature = ((adc_value * 3.3f) / 4095.0f) * 100.0f;

        /* ===== LED (TEMP ONLY) ===== */
        if (temperature > 37.0f)
        {
            GPIOC->ODR |=  (1 << 9);
            GPIOC->ODR &= ~(1 << 8);
        }
        else
        {
            GPIOC->ODR |=  (1 << 8);
            GPIOC->ODR &= ~(1 << 9);
        }

        /* ===== SERVO CONTROL ===== */
        switch (mode)
        {
            case MODE_MANUAL:
                TIM2->CCR1 = SERVO_ON;
						where = 'M';
                break;

            case MODE_AUTO:
							where = 'A';
                if (temperature > 37.0f)
                    TIM2->CCR1 = SERVO_ON;
                else
                    TIM2->CCR1 = SERVO_OFF;
                break;
						case MODE_OFF:
							where = 'O';
								TIM2->CCR1 = SERVO_OFF;
								break;

            default:
                TIM2->CCR1 = SERVO_OFF;
        }
    }
}