/*========================================================================================================================	
		Значения констант, для которых имеется большая верояность, что их значения
		будут изменены в процессе отладки программы		
========================================================================================================================*/

//степень, в которую возводится мощьность в формуле вычисления коэффицента заполнения
//редактируемые значения коэффицентов, используемых для вычисления значения мощности, необходимой
//для установки(поддержания) заданного значения температуры
#define   kP         1000    //коэффицент пропорциональной составляющей
#define   kI         0      //коэффицент интегрирующей составляющей
#define   kD         0      //коэффицент дифференциональной составляющей
//редактируемые значения объёмов емкостей с:
#define   volumePM   5    //посевным материалом
#define   volumePS   150  //питательной средой

//========================================================================================================================

void Delay(float _DELAY);
void StateKey(void);
void ReadAdc(void);
void Ports_Init(void);
void Main_Init(void);
void Indicator(void);

#define COUNT_VALUE		  0
#define ALARM_VALUE		  16884         //14756 (32768 / 2) - ���� ���������, ������ ������, ������� ������
#define PRESC_VALUE_LS  0	
#define ALL_PORTS_CLK  (RST_CLK_PCLK_PORTA | RST_CLK_PCLK_PORTB | RST_CLK_PCLK_PORTC | RST_CLK_PCLK_PORTD | RST_CLK_PCLK_PORTE | RST_CLK_PCLK_PORTF)
#define IWDG_RST() MDR_IWDG->KR = 0xAAAA; //сброс IWDG
#define EEPROM_ADDR_START   0x00000010		// адрес куда копировать данные
//инициализация портов к которым подключены:
#define IND_SEGMENT  MDR_PORTA   //сегменты индикатора
#define IND_RAZRYAD  MDR_PORTF   //разряды индикатора
//инициализация констант
#define TIM1          8000       //таймер 1 = 1 миллисекунда
#define indUpd        10         //период обновления данных для вывода на индикатор
#define MinTemp    	  2          //минимальное значение температуры
#define MaxTemp	  	  45         //максимальное значение температуры
#define d_temp0       -2.5       //юстировка температуры (было 1.5)
//общие выводы индикатора
#define   D0      PORT_Pin_3     //разряд 0 порт F контакт №0 : разряды считаем справа налево
#define   D1      PORT_Pin_2     //разряд 1 порт F контакт №1
#define   D2      PORT_Pin_1     //разряд 2 порт F контакт №2
#define   D3      PORT_Pin_0     //разряд 3 порт F контакт №3
//к какой ноге какой сегмент подключен
#define   SEG_A   PORT_Pin_0
#define   SEG_B   PORT_Pin_1
#define   SEG_C   PORT_Pin_2
#define   SEG_D   PORT_Pin_3
#define   SEG_E   PORT_Pin_4
#define   SEG_F   PORT_Pin_5
#define   SEG_G   PORT_Pin_6
#define   SEG_H   PORT_Pin_7
//признак выработки ресурса перезаписи EEPROM
#define   EEP    ( SEG_A | SEG_F | SEG_G | SEG_E | SEG_D )
//собираем цифры из сегментов
#define   DIG0     ( SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F )
#define   DIG1     ( SEG_B | SEG_C )
#define   DIG2     ( SEG_A | SEG_B | SEG_G | SEG_E | SEG_D )
#define   DIG3     ( SEG_A | SEG_B | SEG_G | SEG_C | SEG_D )
#define   DIG4     ( SEG_F | SEG_G | SEG_B | SEG_C)
#define   DIG5     ( SEG_A | SEG_F | SEG_G | SEG_C | SEG_D )
#define   DIG6     ( SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G )
#define   DIG7     ( SEG_A | SEG_B | SEG_C )
#define   DIG8     ( SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G )
#define   DIG9     ( SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G )
#define   SEG_ALL  ( SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G | SEG_H )
#define   COMM     ( SEG_H )
#define   ALL_PINS ( DIG8 | D0 | D1 | D2 )
#define   DIG_TIRE ( SEG_G )

//частота импульсов ШИМ, Гц
#define   PWM_PULSE_F   32000
//коэффициент заполнения импульсов в процентах
#define   PWM_PULSE_WIDTH_PERCENT   100
// Частота импульсов, подаваемых на таймер (CLK), Гц
#define   PWM_TIMER_CLK   8000000

//#define   U_PWM_Set_Pulse_Width_Percent PWM_PULSE_WIDTH_PERCENT;

#define PWM_PULSE_PERIOD(F) ((uint16_t)((uint32_t)(PWM_TIMER_CLK) /(uint32_t)(F)) -1)
#define PWM_TIMER_CLK 8000000

void CPU_Init(void); //������������� ������ ����������
void Erase__Info( void );
