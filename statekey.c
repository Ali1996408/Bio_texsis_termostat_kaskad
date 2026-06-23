/*------------------------------------------------------------------------------------------------------------------------
	
	Проект А140Т от 15 сентября 2018 г.
	Файл   statekey.c
	В файле реализован опрос состояния (нажата/отжата) кнопок "<", "ввод" и ">"
	
------------------------------------------------------------------------------------------------------------------------*/	

/*========================================================================================================================
		ОПРОС СОСТОЯНИЯ КЛАВИШ ТЕРМОСТАТА
========================================================================================================================*/				

#include <MDR32F9Qx_port.h>
#include <MDR32F9Qx_eeprom.h>
#include "main.h"

#define   PRES_KEY_VVOD    PORT_ReadInputDataBit(MDR_PORTE, PORT_Pin_6) //кнопка "ввод"
#define   PRES_KEY_INCR    PORT_ReadInputDataBit(MDR_PORTF,PORT_Pin_4)  //кнопка увеличение значения температуры
#define   PRES_KEY_DECR    PORT_ReadInputDataBit(MDR_PORTF, PORT_Pin_5) //кнопка уменьшение значения температуры

extern   uint8_t   VvodKey;     //признак изменения значения температуры
extern   uint8_t   SetTemp_fl;  //флаг установки нового значения температуры (1-новое значение)
extern   float     SetTemp;     //устанавливаемое значение температуры
extern   uint32_t  CntEeprom;   //счётчик числа записей в EEPROM

uint8_t   FlagEeprom;           //признак сохранения значения в EEPROM

void StateKey(void)
{
		uint32_t var;
		float var1;

//---------------------------------------------------------------------------------------- если нажата кнопка "ввод"
	
		if ( PRES_KEY_VVOD == 0 )
		{
				VvodKey = 1;
//если нажата кнопка "увеличение температуры" и при этом заданное значение температуры SetTemp меньше максимально
//допустимого значения температуры MaxTemp, тогда выполняем изменение текущего заданного значения температуры на
//новое значение температуры SetTemp и устанавливаем признак ввода нового значения температуры NewTemp
				if ( PRES_KEY_INCR == 0 )
				{
							if ( SetTemp == MaxTemp ) SetTemp = MaxTemp;
							if ( SetTemp < MaxTemp  ) SetTemp += 0.01;
							Delay(50);
							FlagEeprom = 1;
				}
//если нажата кнопка "уменьшение температуры" и при этом заданное значение температуры SetTemp больше минимально
//допустимого значения температуры MinTemp, тогда выполняем изменение текущего заданного значения температуры на
//новое значение температуры SetTemp и устанавливаем признак ввода нового значения температуры NewTemp
				else if ( PRES_KEY_DECR != 0 )
				{
							if ( SetTemp == MinTemp ) SetTemp = MinTemp;
							if ( SetTemp > MinTemp  ) SetTemp -= 0.01;
							Delay(50);
							FlagEeprom = 1;
				}					
		}
	
//---------------------------------------------------------------------------------------- если отжата кнопка "ввод"
		
		else if ( PRES_KEY_VVOD == 1 )
		{
				if ((FlagEeprom==1)&&(CntEeprom<8000))
	 			{
							__disable_irq();
							EEPROM_ErasePage(0x00000000,EEPROM_Info_Bank_Select);
							Delay(8000);
							var1 = SetTemp*10;
							var = (uint32_t)var1;
							EEPROM_ProgramWord(0x00000004,EEPROM_Info_Bank_Select, var);
							Delay(8000);
							CntEeprom++;
							EEPROM_ProgramWord(0x00000008,EEPROM_Info_Bank_Select,CntEeprom);
							Delay(8000);
							__enable_irq();
							SetTemp_fl = 1;
							
							IND_RAZRYAD->RXTX &= ~( D0 | D1 | D2 | D3 ); //выключаем все разряды
							IND_SEGMENT->RXTX &= ~SEG_ALL;               //выключаем все сегменты
							Delay(400);
							FlagEeprom = 0;
				}
				VvodKey = 0;
		}
}
