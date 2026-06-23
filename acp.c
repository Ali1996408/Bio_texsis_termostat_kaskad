/*------------------------------------------------------------------------------------------------------------------------
	
	Проект А140Т от 15 сентября 2018 г.
	Файл   acp.c
	В файле реализована инициализация таймера в режиме ШИМ для управления включение нагрева и  охлаждения термостата
	и чтение данных с аналого-цифрового преобразователя
	
------------------------------------------------------------------------------------------------------------------------*/	

#include <MDR32F9Qx_port.h>
#include <MDR32F9Qx_rst_clk.h>
#include <MDR32F9Qx_timer.h>
#include <MDR32F9Qx_adc.h>
#include "main.h"

extern   uint8_t    cool;       //признак включённого вентилятора
extern   uint8_t    heat;       //признак включённого нагрева
extern   uint8_t    SetTemp_fl; //флаг установки нового значения температуры (1-новое значение)
extern   uint8_t    En;         //текущее значение температуры заданной - температуры измеренной
extern   uint8_t    En_1;       //предыдущее значение температуры заданной - температуры измеренной
extern   uint8_t    En_2;       //предыдущее(от En_1) значение температуры заданной - температуры измеренной
extern   uint32_t   Itemp;      //счётчик числа измерений температуры
extern   uint32_t   kItemp;     //количество измерений, необходимых для вычисления значения температуры
extern   uint8_t    PWM;        //разрешение ШИМ
extern   uint8_t    tim3_fl;    //признак включения(1)/выключения нагрева(0)
extern   uint32_t   CntInd;     //счётчик отображения значения температуры на индикаторе
extern   float      SetTemp;    //устанавливаемое значение температуры
extern   float      BufTemp;    //сумма значений 10-и измерений по температуре
extern   float      SetTemp;    //устанавливаемое значение температуры
extern   float      AdcTemp;    //текущее значение температуры, считанное с ацп
extern   float      BakAdcTemp; //копия значения температуры, считанной с ацп
extern   float      width, PID; //ширина имрульса width и коэффицент заполнения D
extern   float      Pn;         //значение разности текущего и заданного значения температуры и наооборот 
extern   float      In;         //сумма разности заданного и текущего значения температуры 
extern   float      Pn_1;       //предыдущее значение мощности для регулировки температуры
extern   float      In_1;
static   uint32_t   Res_ADC1;   //значение температуры, считанное с ацп1
static   uint32_t   Res_ADC2;   //значение температуры, считанное с ацп2
extern   float      tmp1;       //преобразованное в вещественное значение температуры, считанное с ацп1
extern   float  	  tmp2;       //преобразованное в вещественное значение температуры, считанное с ацп2

ADC_InitTypeDef sADC;                             //инициализация ацп
ADCx_InitTypeDef sADCx;
TIMER_CntInitTypeDef TimerInitStructure;          //структура для  инициализации таймера
TIMER_ChnInitTypeDef TimerChnInitStructure;       //структура для инициализации канала ШИМ:											
TIMER_ChnOutInitTypeDef TimerChnOutInitStructure; //инициализация выхода канала ШИМ	
	
uint16_t PrescalerValue;                          //инициализация предделителя частоты 

/*========================================================================================================================
		ЧТЕНИЕ ДАННЫХ С АЦП
========================================================================================================================*/				

void ReadAdc(void)
{	
//если завершено преобразование данных на ацп1
		
		if (ADC1_GetFlagStatus(ADCx_FLAG_END_OF_CONVERSION) == SET)
		{ 
					Res_ADC1 = ADC1_GetResult();       //считали № канала и значение температуры
					tmp1 = (float)(Res_ADC1 & 0xFFFF); //выделили значение темперауры
		}
		
//если преобразование данных на ацп2 не завершено, то завершаем работу процедуры
		
		if (ADC2_GetFlagStatus(ADCx_FLAG_END_OF_CONVERSION) != SET) return;		
			
//считываем значение с ацп2 и накпливаем сууму измеренных значений температуры
		
		Res_ADC2 = ADC2_GetResult();
		tmp2 = (float)(Res_ADC2 & 0xFFFF);
		BufTemp = BufTemp+((-0.612*(tmp2-tmp1)*0.805861+60.214)+d_temp0);	
		Itemp++;
		if ( Itemp != kItemp ) return;
		
//если накопили сумму из тридцати двух измерений	
					
		Itemp = 0;			
		AdcTemp = BufTemp / kItemp;
		
//обнуляем значение буфера с накопленными значениями температуры

		BufTemp = 0;

//если значение температуры меньше либо равно заданному значению        
		
		if ( AdcTemp <= SetTemp )
		{
				PORT_SetBits(MDR_PORTE, PORT_Pin_2);   //выключаем вентилятор  
				cool = 0;	
				heat = 1;
				tim3_fl = 1;
				SetTemp_fl = 0;
				In = 0;
		}
		
//если значение температуры больше заданного значения
		
		if ( AdcTemp > SetTemp )
		{
				PORT_ResetBits(MDR_PORTE, PORT_Pin_2); //включаем вентилятор   
				cool = 1;	
				heat = 0;
				tim3_fl = 1;
				SetTemp_fl = 0;
				In = 0;
		}
		
//если выявлен перегрев
		
		if (AdcTemp > MaxTemp)
		{
				heat = 0;
				cool = 1;				
				PORT_ResetBits(MDR_PORTE, PORT_Pin_2);   //включаем вентилятор
				PORT_SetBits(MDR_PORTC, PORT_Pin_0);   //включаем индикатор "перегрев"
		}
														
//если включён вентилятор ( охлаждение )
		
		if (cool == 1)
		{
				if (tim3_fl == 1)
				{
    //настройка выхода канала таймера 3
						TIMER_Cmd (MDR_TIMER3, DISABLE);
						TIMER_ChnOutStructInit (&TimerChnOutInitStructure);
						TimerChnOutInitStructure.TIMER_CH_Number = TIMER_CHANNEL3;
						TimerChnOutInitStructure.TIMER_CH_DirOut_Polarity =	TIMER_CHOPolarity_NonInverted;
						TimerChnOutInitStructure.TIMER_CH_DirOut_Source = TIMER_CH_OutSrc_Only_0;
						TimerChnOutInitStructure.TIMER_CH_DirOut_Mode = TIMER_CH_OutMode_Output;
						TimerChnOutInitStructure.TIMER_CH_NegOut_Polarity = TIMER_CHOPolarity_NonInverted;
		  			TimerChnOutInitStructure.TIMER_CH_NegOut_Source = TIMER_CH_OutSrc_REF;
						TimerChnOutInitStructure.TIMER_CH_NegOut_Mode = TIMER_CH_OutMode_Output;
						TIMER_ChnOutInit (MDR_TIMER3, &TimerChnOutInitStructure);
						TIMER_Cmd (MDR_TIMER3, ENABLE);
						tim3_fl = 0;
				}
				Pn = AdcTemp - SetTemp;
				In += Pn;    
				if (++In > 16256) In = 16256;
				PID = kP * (Pn + In*kI + kD*(Pn - Pn_1));            //коэффицент заполнения 
				width = PWM_PULSE_PERIOD(PWM_PULSE_F)*(1-(PID/100)); //ширина импульса
		}
						
//если включён нагрев
		
		if (heat == 1)
		{
				if (tim3_fl == 1)
				{
    //настройка выхода канала таймера 3
						TIMER_Cmd (MDR_TIMER3, DISABLE);       
						TIMER_ChnOutStructInit (&TimerChnOutInitStructure);
						TimerChnOutInitStructure.TIMER_CH_Number = TIMER_CHANNEL3;
						TimerChnOutInitStructure.TIMER_CH_DirOut_Polarity =	TIMER_CHOPolarity_NonInverted;
						TimerChnOutInitStructure.TIMER_CH_DirOut_Source = TIMER_CH_OutSrc_REF;
						TimerChnOutInitStructure.TIMER_CH_DirOut_Mode = TIMER_CH_OutMode_Output;
						TimerChnOutInitStructure.TIMER_CH_NegOut_Polarity = TIMER_CHOPolarity_NonInverted;
						TimerChnOutInitStructure.TIMER_CH_NegOut_Source = TIMER_CH_OutSrc_Only_0;
						TimerChnOutInitStructure.TIMER_CH_NegOut_Mode = TIMER_CH_OutMode_Output;
						TIMER_ChnOutInit (MDR_TIMER3, &TimerChnOutInitStructure);
						TIMER_Cmd (MDR_TIMER3, ENABLE);
						tim3_fl = 0;
				}
				Pn = SetTemp - AdcTemp ;
				In += Pn; 
				if (++In > 16256) In = 16256;
				PID = kP * (Pn + In*kI + kD*(Pn - Pn_1));           //коэффицент заполнения
				width = PWM_PULSE_PERIOD(PWM_PULSE_F)*((PID/100));  //ширина импульса
		}
		
//если считанное с АЦП значение температуры меньше установленного значения то выключаем индикатор "перегрев"
		
		if (AdcTemp <= MaxTemp) PORT_ResetBits(MDR_PORTC, PORT_Pin_0);        
		
//пересчёт ПИД-коэффицентов для регулирования мощности для задания температуры
		
		In_1 = In;  
		Pn_1 = Pn;                  //сохраняем значение мощности как предыдущее					
		if (PID > 1000) PID = 1000;
		if (PID < 1)  PID = 1;
		if ((cool | heat) != 0)
		{	
				TIMER_SetChnCompare(MDR_TIMER3,TIMER_CHANNEL3,width);	//значение ШИМ исходя из ширины импульса								
		}
		else TIMER_SetChnCompare(MDR_TIMER3,TIMER_CHANNEL3,(PWM_PULSE_PERIOD(PWM_PULSE_F)*2));
					
//если накоплено 64 измерения, то отображаем на индикаторе новое значение температуры
		
		BakAdcTemp = AdcTemp;
}


/*========================================================================================================================
		ИНИЦИАЛИЗАЦИЯ ТАЙМЕРА В РЕЖИМЕ ШИМ ДЛЯ ЧТЕНИЯ ДАННЫХ С АЦП
========================================================================================================================*/				

void Init_Timer(void)
{
//разрешаем тактирование таймера 3									
  RST_CLK_PCLKcmd (RST_CLK_PCLK_TIMER3, ENABLE);
  TIMER_DeInit(MDR_TIMER3);                  //сброс настроек используемого таймера	
  PrescalerValue = 0;                        //вычислили предделитель частоты			//PrescalerValue = (uint16_t)(PWM_System_Core_Clock / PWM_TIMER_CLK) - 1;
//выполняем конфигурирование таймера 3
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
//конфигурирование канала таймера
  TIMER_ChnStructInit(&TimerChnInitStructure);
  TimerChnInitStructure.TIMER_CH_Number = TIMER_CHANNEL3;
  TimerChnInitStructure.TIMER_CH_Mode = TIMER_CH_MODE_PWM;          //режим работы канала - ШИМ 
//TimerChnInitStructure.TIMER_CH_EventSource = TIMER_CH_EvSrc_PE; 
  TimerChnInitStructure.TIMER_CH_REF_Format = TIMER_CH_REF_Format6;
  TIMER_ChnInit (MDR_TIMER3, &TimerChnInitStructure);
//разрешили работу таймера
  TIMER_BRGInit(MDR_TIMER3, TIMER_HCLKdiv1); //задали тактирование таймера
  //TIMER_Cmd (MDR_TIMER3, ENABLE);
}
