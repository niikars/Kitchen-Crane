/*
Kitchen Crane by Nikolay Krasilnikov
Mega 2560
created 14-01-2024
updated 20.01.2024-21.01.2024 25.01.2024 27.01.2024 04.02.2024 04.03.2024
        08.03.2024 14.03.2024-18.03.2024 04.04.2024 06.04.2024-07.04.2024
        31.05.2024 03.06.2024 05.12.2025 21.01.2026 23.01.2026 17.07.2026
        19.12.2026-22.12.2026
*/
#include <avr/wdt.h>
#define  VERSION "версия 3.0 от 22.12.2026" 
/*
КОМАНДЫ
/d - печать диагностики(один раз), выключение мониторинга
/o<n> - включить печать диагностики, раз в n секунд
/m - иммитация включения мельницы
/c - включить/выключить холодную воду. 
*/
  //ВРЕМЯ
// Пауза для основной петли
#define MAIN_TOUT 200
//Пауза между операциями
#define OPER_TOUT 100
//Максимальное время удерживания крана для фиксации касания
#define TOUCH_TOUT 2500
//Минимальное время удерживания крана для фиксации касания
#define MIN_TOUCH_TOUT 600
// Пауза для компенсации звона контактов
#define BOUNCE 20000
// Время работы
#define Mill_TOUT 8000 
#define DEAD_LOCK 800
//Буфер команды
#define CBUFF 25
  //Разъёмы
// Разъём РГ6_1 Кнопки
#define B_Stop 40  //Чёрный стоп
#define B_Cr   38  //Синий кран 
#define B_Cold 42  //Красный холодная
#define B_FCr  48  //Жёлтыйполный кран
#define B_Dr   52  //Зелёный питьевая
#define B_FDr  50  //Белый полный питьевая
// Разъём РГ6_2 Светодиоды
#define D_Stop  9  //Красный стоп
#define D_Cold  4  //Зелёный холодная
#define D_Cr   15  //Синий кран
#define D_FCr   5  //Жёлтый полный кран
#define D_Dr   11  //Чёрный питьевая
#define D_FDr   6  //Белый полный питьевая

// Разъём РГ6_3 Клапана
#define V_M    35  //Синий мельница
#define V_Cold 32  //Жёлтый холодная
#define V_Cr   33  //Зелёный кран
#define V_FCr  36  //Белый полный кран
#define V_Dr   37  //Красный питьевая
#define V_FDr  34  //Чёрный полный питьевая

// Разъём РГ6_4 Питание
//Зелёный земля
//Жёлтый питание клапанов 12вольт
#define U_Int 2   //Синий Int3 прерывание по подаче силового питания (разрешение на работу)
#define B_Int 3   //Белый Int5 прерывание по нажатию одной из кнопок управления
//Красный питание 5вольт
//Чёрный земля

// Разъём РГ6_5 Сенсоры
// При отсоединённых сенсорах необходимо установить заглушку 
// выходов S_Cr, S_Dr на землю!
#define S_Cr 20    //Зелёный датчик крана
#define S_Dr 21    //Жёлтый датчик питьевая
//Синий земля
#define S_Cr_5 51  //Белый питание сенсора крана
#define S_Dr_5 53  //Красный питание сенсора питьевой воды
//Чёрный земля

//Вход измерителя тока мельницы
#define M_I A0  

//Порог включения
#define M_ON 25.0 
//Порог выключения
#define M_OFF 20.0
// мс условие должно держаться для ON
#define T_CONFIRM_ON 1000   
// мс для OFF (обычно дольше — хвосты)
#define T_CONFIRM_OFF 3000   
// окно медианы (нечётное)
#define T_MEDIAN_WIN 5   
#define EWMA_ALPHA 0.25


//Константы управления
//Управление клапанами
#define OPEN LOW
#define CLOSED HIGH


const char * IntBut_s = "BUTTONS";
const char * IntWorkPermition_s = "WorkPermition";
const char * NoInt = 0;

volatile char * IntBut = (char *)NoInt;
volatile char * IntWorkPermition = (char *)NoInt;

// Состояния кнопок
// При нажатии кнопки её режим изменяется на противоположный
// Кнопка проверяется на звон,
// а так же повторное нажатие детектируется лишь спустя DEAD_LOCK
volatile bool State_Cr = false;
volatile bool State_FCr = false;
volatile bool State_Dr = false;
volatile bool State_FDr = false;
volatile bool State_Cold = false;

// Click кухонным краном. Длительность касания в диапазоне обработки.
bool State_S_Crane = false;
// Касание кухонного крана (факт соприкосновения с кухонным краном)
bool State_T_Crane = false;
// Системное время прикосновения к кухонному крану
unsigned long mi_S_Cr = 0;
// Интервал от касания до отпускания кухонного крана
int d_mi_S_Cr;


// Касание питьевого крана (факт соприкосновения с питьевым краном)
bool State_S_Dr = false;
// Старое значение (используется для обнаружения факта отпускания)
bool Old_State_S_Dr = false;

//Состояния клапанов 
bool State_V_Cr = false;
bool State_V_FCr = false;
bool State_V_Dr = false;
bool State_V_FDr = false;
bool State_V_Cold = false;

//Признак наличия напряжения на клапанах - разрешение на работу.
volatile bool State_W12 = false;
bool OldState_W12 = false;
volatile bool New_State_W12 = false;
volatile unsigned long New_mi_12 = 0;

// Системное время текущего цикла
volatile unsigned long curMi = 0;
// Системное время включения питания
unsigned long mi_12 = 0;

//Признак Работы канала мельницы.
bool State_V_M = false;
//Признак Работы мельницы.
bool State_M = false;
// Время работы канала мельницы
unsigned long W_V_M = 0;
// Анализ включения/выключения мельницы
unsigned long tCandidate = 0;
bool candidateValid = false;
bool candidateState = false;
// исходное значение тока мельницы
int raw = 0; 
// Медианный буфер
int   medBuf[7];
int   medIdx = 0, medFilled = 0;
// Медиана
int med = 0;
// EWMA
float ewma = 0;
bool  ewmaInit = false;
float f =0;


// Признак состояния мониторинга (печати состояния)
bool State_Monitoring = false;
//Периодичность печати мониторинга
unsigned long Monitoring_interval = 10000;
//Время последней печатии состояния
unsigned long LastMonPrint = 0;

// Системное время изменения состояния кнопки
volatile unsigned long mi_B_Cr = 0;
volatile unsigned long mi_B_FCr = 0;
volatile unsigned long mi_B_Cold = 0;
volatile unsigned long mi_B_Dr = 0;
volatile unsigned long mi_B_FDr = 0;

// Блокировка всех функций при первоначальной настройке.
volatile bool Starting = true;
// Нажата кнопка STOP
volatile bool Must_Stop = false;

// Состояние ошибки
int ERROR_State = 0;

volatile int debug = 0;

void testMill();

// если нажата кнопка стоп, то сбрасываем все состояния
// и гасим все светодиоды кроме Stop и Cold
void MustStop()  
{
  digitalWrite(D_Cr, LOW);
  State_Cr = false;
  digitalWrite(D_FCr, LOW);
  State_FCr = false;
  digitalWrite(D_Dr, LOW);
  State_Dr = false; 
  digitalWrite(D_FDr, LOW);
  State_FDr = false; 
  State_T_Crane = false;
  State_S_Crane = false;
  State_S_Dr = false;   
}

// Опрос касания сенсора питьевой воды.
bool SensorDr()
{
  if (Starting || (mi_12 < MAIN_TOUT)) return false;
  int SDr = digitalRead(S_Dr);
  delayMicroseconds(BOUNCE);
  // Если не звон, то меняем соответствующее состояние.
  int i = 0;
  while (digitalRead(S_Dr) != SDr)
  {
    i++;
    if (i > 10) 
    {
      ERROR_State = ERROR_State > 0 ? 3 : 1;
      return false;
    } 
    SDr = digitalRead(S_Dr);
    delayMicroseconds(BOUNCE); 
  }
  return SDr == HIGH;
}

// Опрос касания сенсора кухонного крана.
// Фукция возвращает true, если если продолжительность касания укладывается
// в допустимый интервал менньше TOUCH_TOUT и больше MIN_TOUCH_TOUT
bool SensorCr(unsigned long * mi, int * d_mi, bool * State)
{
  //Игнорируем касание кухонного крана при полном напоре или работе
  // питьевого крана, а так же при включении питания или загрузке
  if (Starting || (mi_12 < MAIN_TOUT) || State_V_Dr || State_V_FCr)
  {
    * mi = 0;
    * d_mi = 0;
    return false;
  } 
  int SCr = digitalRead(S_Cr);
  delayMicroseconds(BOUNCE);
  // Если не звон, то фиксируем состояние касания.
  int i = 0;
  while (digitalRead(S_Cr) != SCr)
  {
    i++;
    if (i > 10) 
    {
      ERROR_State = ERROR_State > 0 ? 3 : 2;
      * mi = 0;
      * d_mi = 0;
      return false;
    } 
    SCr = digitalRead(S_Cr);
    delayMicroseconds(BOUNCE); 
  }
  if ( (SCr == HIGH) && !*State)
  {
    //Фиксируем время касания 
      * mi = curMi;
  }
  else if ((SCr == HIGH) && *State)
    // Рассчитываем время удержания крана
    * d_mi = curMi - * mi; 
  else if ((SCr == LOW) && *State)
  {
    // Рассчитываем время удержания крана, сбрасываем время касания
    * d_mi = curMi - * mi; 
    * mi = 0;
  }
  else if ((SCr == LOW) && !*State)
  {
    //сбрасываем устаревшее время удержания
    * d_mi = 0;
  }
  *State = SCr == HIGH;
  return (*d_mi > MIN_TOUCH_TOUT) && (*d_mi < TOUCH_TOUT) && (SCr == LOW); 
}