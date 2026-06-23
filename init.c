#include <MDR32F9Qx_port.h>
#include <MDR32F9Qx_rst_clk.h>
#include <MDR32F9Qx_adc.h>
#include <MDR32F9Qx_timer.h>
#include <MDR32F9Qx_bkp.h>
#include "main.h"

extern   uint8_t cifra[10];
  
/*========================================================================================================================
		ИНИЦИАЛИЗАЦИЯ ЧАСТОТ ПРОЦЕССОРА
========================================================================================================================*/				

void CPU_Init(void)
{     	
  RST_CLK_HSEconfig(RST_CLK_HSE_ON);
  while (RST_CLK_HSEstatus() != SUCCESS);  
  MDR_RST_CLK->CPU_CLOCK |= ((2 << 0)      //источник для CPU_C1
                         | (0 << 2)        //источник для CPU_C2 (C2 = C1)
                         | (0 << 4)        //предделитель для CPU_C3 (C3 = C2/1)
                         | (1 << 8));      //источник для HCLK (C3)
  MDR_RST_CLK->ADC_MCO_CLOCK |= ((2 << 0)  //источник для ADC_C1
                             | (0 << 4)    //источник для ADC_C2
                             | (0 << 8)    //предделитель для ADC_C3
                             | (1 << 13)); //разрешение тактирования ADC CLK
  //MDR_RST_CLK->RTC_CLOCK |= ((0 << 0)      //выбора делителя для HSE_C1
                         //| (0 << 4)        //выбора делителя для HSI_C1
                         //| (1 << 8)        //бит разрешения HSE RTC
                         //| (0 << 9));      //бит разрешения HSI RTC 
  MDR_RST_CLK->PER_CLOCK |= 0x08;		   //EEPROM_CTRL Clock enable
  Delay(8000);                           //необходимая пауза для работы Flash-памяти программ
  MDR_EEPROM->CMD |= (0 << 3);  
  MDR_RST_CLK->PER_CLOCK = (1 << 4);	
  RST_CLK_PCLKcmd(RST_CLK_PCLK_EEPROM, ENABLE);
}

/*========================================================================================================================
		ИНИЦИАЛИЗАЦИЯ ВСЕХ ПОРТОВ
========================================================================================================================*/

void Ports_Init(void)
{
  PORT_InitTypeDef PORT_InitStructure;    //инициализация структуры портов
  RST_CLK_PCLKcmd(RST_CLK_PCLK_PORTA | RST_CLK_PCLK_PORTB | RST_CLK_PCLK_PORTC | RST_CLK_PCLK_PORTD | RST_CLK_PCLK_PORTE | RST_CLK_PCLK_PORTF, ENABLE);
  
//настройка порта A для управления 7-сегментным индикатором (PA0...PA7)
  PORT_InitStructure.PORT_Pin   = (PORT_Pin_0 | PORT_Pin_1 | PORT_Pin_2 | PORT_Pin_3 |
                                   PORT_Pin_4 | PORT_Pin_5 | PORT_Pin_6 | PORT_Pin_7 );
  PORT_InitStructure.PORT_OE    = PORT_OE_OUT;           //направление передачи данных - выход;
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_PORT;        //режим работы вывода порта - Порт
  PORT_InitStructure.PORT_PD    = PORT_PD_DRIVER;        //сделали пин цифровым выходом  
  PORT_InitStructure.PORT_MODE  = PORT_MODE_DIGITAL;     //задали цифровой режим работы пина (линии)
  PORT_InitStructure.PORT_SPEED = PORT_SPEED_FAST;       //скорость работы порта - передатчик отключён
  PORT_Init(MDR_PORTA, &PORT_InitStructure);             //передаем структуру порту A
//настройка порта B для управления нагревом (PB5) и охлаждением (PB6)
  PORT_InitStructure.PORT_Pin   = (PORT_Pin_5 | PORT_Pin_6);
  PORT_InitStructure.PORT_OE    = PORT_OE_OUT;           //направление передачи данных - выход;
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_OVERRID;     //для линии используется альтернативная функция
  PORT_InitStructure.PORT_PD    = PORT_PD_DRIVER;        //сделали пин цифровым выходом
  PORT_InitStructure.PORT_MODE  = PORT_MODE_DIGITAL;     //задали цифровой режим работы пина (линии)
  PORT_InitStructure.PORT_SPEED = PORT_SPEED_FAST;       //скорость работы порта - передатчик отключён 
  PORT_Init(MDR_PORTB, &PORT_InitStructure);             //передаем структуру порту B
//настройка порта C для управления светодиодом (PС0)
  PORT_InitStructure.PORT_Pin   = (PORT_Pin_0);
  PORT_InitStructure.PORT_OE    = PORT_OE_OUT;           //направление передачи данных - выход;
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_PORT;        //режим работы вывода порта - Порт
  PORT_InitStructure.PORT_PD    = PORT_PD_DRIVER;        //сделали пин цифровым выходом
  PORT_InitStructure.PORT_MODE  = PORT_MODE_DIGITAL;     //задали цифровой режим работы пина (линии)
  PORT_InitStructure.PORT_SPEED = PORT_SPEED_FAST;       //скорость работы порта - передатчик отключён 
  PORT_Init(MDR_PORTC, &PORT_InitStructure);             //передаем структуру порту C
//настройка порта D для управления АЦП1 (PD0) и АЦП2 (PD1)
  PORT_InitStructure.PORT_Pin   = (PORT_Pin_0 | PORT_Pin_1); //устанавливаем номер вывода порта
  PORT_InitStructure.PORT_OE    = PORT_OE_IN;                //направление передачи данных = Вход
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_PORT;  
  PORT_InitStructure.PORT_MODE  = PORT_MODE_ANALOG;
  PORT_InitStructure.PORT_PULL_DOWN = PORT_PULL_DOWN_ON;
  PORT_InitStructure.PORT_PULL_UP = PORT_PULL_UP_OFF;
  PORT_InitStructure.PORT_GFEN = PORT_GFEN_ON;
  PORT_Init(MDR_PORTD, &PORT_InitStructure);	             //передаем структуру порту D  
//настройка порта E для работы с клавишей "ввод" (PE6)
  PORT_InitStructure.PORT_Pin = PORT_Pin_6;                //устанавливаем номер вывода портов
  PORT_InitStructure.PORT_OE    = PORT_OE_IN;              //направление передачи данных - Вход;
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_PORT;          //режим работы вывода порта - Порт
  PORT_InitStructure.PORT_MODE  = PORT_MODE_DIGITAL;       //режим работы контроллера - Цифровой
  PORT_InitStructure.PORT_PULL_DOWN = PORT_PULL_DOWN_ON;
  PORT_InitStructure.PORT_GFEN = PORT_GFEN_ON;             //входной фильтр включен
  PORT_Init(MDR_PORTE, &PORT_InitStructure);               //передаем структуру порту E
//настройка порта E для включения вентилятора (PE2)
  PORT_InitStructure.PORT_Pin = PORT_Pin_2;                //устанавливаем номер вывода портов
  PORT_InitStructure.PORT_OE    = PORT_OE_OUT;             //направление передачи данных - Выход;
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_PORT;          //режим работы вывода порта - Порт
  PORT_InitStructure.PORT_MODE  = PORT_MODE_DIGITAL;       //режим работы контроллера - Цифровой
  PORT_InitStructure.PORT_SPEED = PORT_SPEED_FAST;         //скорость работы порта - передатчик отключён
  PORT_Init(MDR_PORTE, &PORT_InitStructure);               //передаем структуру порту E
  PORT_SetBits(MDR_PORTE, PORT_Pin_2);  
//настройка порта F для включения/выключения разрядов индикатора (PF0,..,PF3)
  PORT_InitStructure.PORT_Pin   = (PORT_Pin_0 | PORT_Pin_1 | PORT_Pin_2 | PORT_Pin_3);													
  PORT_InitStructure.PORT_OE    = PORT_OE_OUT;             //направление передачи данных - выход;
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_PORT;          //режим работы вывода порта - Порт
  PORT_InitStructure.PORT_MODE  = PORT_MODE_DIGITAL;       //режим работы контроллера - Цифровой
  PORT_InitStructure.PORT_SPEED = PORT_SPEED_FAST;         //скорость работы порта - передатчик отключён
  PORT_Init(MDR_PORTF, &PORT_InitStructure);               //передаем структуру порту F	  
//настройка порта F для работы с клавишами "увеличение температуры" (PF4), "уменьшение температуры" (PF5)
  PORT_InitStructure.PORT_Pin = (PORT_Pin_4 | PORT_Pin_5); //устанавливаем номер вывода портов
  PORT_InitStructure.PORT_OE    = PORT_OE_IN;              //направление передачи данных - Вход;
  PORT_InitStructure.PORT_FUNC  = PORT_FUNC_PORT;          //режим работы вывода порта - Порт
  PORT_InitStructure.PORT_MODE  = PORT_MODE_DIGITAL;       //режим работы контроллера - Цифровой
  PORT_InitStructure.PORT_PULL_DOWN = PORT_PULL_DOWN_ON;
  PORT_InitStructure.PORT_GFEN = PORT_GFEN_ON;             //входной фильтр включен
  PORT_Init(MDR_PORTF, &PORT_InitStructure);               //передаем структуру порту E	
}

/*========================================================================================================================
		ИНИЦИАЛИЗАЦИЯ АЦП, ТАЙМЕРА И ИНДИКАТОРА
========================================================================================================================*/				

void Main_Init(void)
{
  ADC_InitTypeDef sADC;                             //инициализация ацп
  ADCx_InitTypeDef sADCx;
  uint16_t PrescalerValue;                          //
  TIMER_CntInitTypeDef TimerInitStructure;          //
  TIMER_ChnInitTypeDef TimerChnInitStructure;       //
//  TIMER_ChnOutInitTypeDef TimerChnOutInitStructure; //
		
//  static uint32_t  Res_ADC1, Res_ADC2;
  //static uint16_t ch1, ch2, ch3, ch, tmp;
  
//----------------------------------------------------------------------------- инициализация работы с аЦП
  
  RST_CLK_PCLKcmd(RST_CLK_PCLK_ADC, ENABLE);
  ADC_DeInit();
  ADC_StructInit(&sADC);
//общие настройки
  sADC.ADC_SynchronousMode = ADC_SyncMode_Independent;
  sADC.ADC_StartDelay = 0;
  sADC.ADC_TempSensor = ADC_TEMP_SENSOR_Disable;
  sADC.ADC_TempSensorAmplifier = ADC_TEMP_SENSOR_AMPLIFIER_Disable;
  sADC.ADC_TempSensorConversion = ADC_TEMP_SENSOR_CONVERSION_Disable;
  sADC.ADC_IntVRefConversion = ADC_VREF_CONVERSION_Disable;
  sADC.ADC_IntVRefTrimming = 0;
  ADC_Init (&sADC);  
//настройка ADC1
  ADCx_StructInit (&sADCx);
  sADCx.ADC_ClockSource = ADC_CLOCK_SOURCE_CPU;
  sADCx.ADC_SamplingMode = ADC_SAMPLING_MODE_CICLIC_CONV;
  sADCx.ADC_ChannelSwitching = ADC_CH_SWITCHING_Enable;
  sADCx.ADC_ChannelNumber = ADC_CH_ADC0;
  sADCx.ADC_Channels |= (ADC_CH_ADC0_MSK);
  sADCx.ADC_LevelControl = ADC_LEVEL_CONTROL_Disable;
  sADCx.ADC_LowLevel = 0;
  sADCx.ADC_HighLevel = 0;
  sADCx.ADC_VRefSource = ADC_VREF_SOURCE_INTERNAL;
  sADCx.ADC_IntVRefSource = ADC_INT_VREF_SOURCE_INEXACT;
  sADCx.ADC_Prescaler = ADC_CLK_div_4096;
  sADCx.ADC_DelayGo = 7;
  ADC1_Init (&sADCx);    
//настройка ADC2
  ADCx_StructInit (&sADCx);
  sADCx.ADC_ClockSource = ADC_CLOCK_SOURCE_CPU;
  sADCx.ADC_SamplingMode = ADC_SAMPLING_MODE_CICLIC_CONV;
  sADCx.ADC_ChannelSwitching = ADC_CH_SWITCHING_Enable;
  sADCx.ADC_ChannelNumber = ADC_CH_ADC1;
  sADCx.ADC_Channels |= (ADC_CH_ADC1_MSK);
  sADCx.ADC_LevelControl = ADC_LEVEL_CONTROL_Disable;
  sADCx.ADC_LowLevel = 0;
  sADCx.ADC_HighLevel = 0;
  sADCx.ADC_VRefSource = ADC_VREF_SOURCE_INTERNAL;
  sADCx.ADC_IntVRefSource = ADC_INT_VREF_SOURCE_INEXACT;
  sADCx.ADC_Prescaler = ADC_CLK_div_4096;
  sADCx.ADC_DelayGo = 7;
  ADC2_Init (&sADCx);    
//выключение генерации события при окончании преобразования
  ADC1_ITConfig(ADCx_IT_END_OF_CONVERSION, DISABLE);
//выключение генерации события при окончании преобразования
  ADC2_ITConfig(ADCx_IT_END_OF_CONVERSION, DISABLE);
//включение ADC1  
  ADC1_Cmd(ENABLE);
  ADC1_Start();
//включение ADC2
  ADC2_Cmd(ENABLE);
  ADC2_Start();

//---------------------------------------------------------------------------------- инициализация таймера

//��������� ������������ ������� 3									
	RST_CLK_PCLKcmd (RST_CLK_PCLK_TIMER3, ENABLE);
	TIMER_DeInit(MDR_TIMER3);                  //����� �������� ������������� �������
	
	PrescalerValue = 0;                        //��������� ������������ �������
				//PrescalerValue = (uint16_t)(PWM_System_Core_Clock / PWM_TIMER_CLK) - 1;
//��������� ���������������� ������� 3
  TimerInitStructure.TIMER_IniCounter = 0x0000;
	TimerInitStructure.TIMER_Prescaler = PrescalerValue;
  TimerInitStructure.TIMER_Period = PWM_PULSE_PERIOD (PWM_PULSE_F);
  TimerInitStructure.TIMER_CounterDirection = TIMER_CntDir_Up;
  TimerInitStructure.TIMER_CounterMode = TIMER_CntMode_ClkFixedDir;
  TimerInitStructure.TIMER_EventSource = TIMER_EvSrc_None;
  TimerInitStructure.TIMER_FilterSampling = TIMER_FDTS_TIMER_CLK_div_1;
  TimerInitStructure.TIMER_ARR_UpdateMode = TIMER_ARR_Update_Immediately;
  TimerInitStructure.TIMER_ETR_FilterConf = TIMER_Filter_1FF_at_TIMER_CLK;
  TimerInitStructure.TIMER_ETR_Prescaler = TIMER_ETR_Prescaler_None;
  TimerInitStructure.TIMER_ETR_Polarity = TIMER_ETRPolarity_NonInverted;
  TimerInitStructure.TIMER_BRK_Polarity = TIMER_BRKPolarity_NonInverted;
  TIMER_CntInit (MDR_TIMER3,&TimerInitStructure);
//���������������� ������ �������
	TIMER_ChnStructInit(&TimerChnInitStructure);
	TimerChnInitStructure.TIMER_CH_Number = TIMER_CHANNEL3;
	TimerChnInitStructure.TIMER_CH_Mode = TIMER_CH_MODE_PWM;          //����� ������ ������ - ��� 
  //TimerChnInitStructure.TIMER_CH_EventSource = TIMER_CH_EvSrc_PE;
	TimerChnInitStructure.TIMER_CH_REF_Format = TIMER_CH_REF_Format6;
	TIMER_ChnInit (MDR_TIMER3, &TimerChnInitStructure);

//��������� ������ �������
  TIMER_BRGInit(MDR_TIMER3, TIMER_HCLKdiv1); //������ ������������ �������
	//TIMER_Cmd (MDR_TIMER3, ENABLE);

//------------------------------------------------------------------------------- инициализация индикатора  

  IND_RAZRYAD->RXTX |= ( D0 | D1 | D2 | D3 );  //включаем все разряды
  IND_SEGMENT->RXTX |= SEG_ALL;                //включаем все сегменты
  Delay(80000);                                //небольшая задержка. Пусть цифра горит некоторое время (мсек)
  IND_RAZRYAD->RXTX &= ~( D0 | D1 | D2 | D3 ); //выключаем все разряды
  IND_SEGMENT->RXTX &= ~SEG_ALL;               //выключаем все сегменты
  Delay(5000);
}

