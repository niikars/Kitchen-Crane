/*
Kitchen Crane main loop by Nikolay Krasilnikov
created 14-01-2024
updated 20.01.2024-21.01.2024 25.01.2024 27.01.2024 04.02.2024 04.03.2024
        08.03.2024 14.03.2024-18.03.2024 04.04.2024 06.04.2024 31.05.2024
        02.06.2024-03.06.2024 14.06.2024 05.12.2025 21.01.2026 23.01.2026
        19.12.2026-21.12.2026
*/

/*
>---Прерывания---------|XXXXX Запрет прерываний XXX   |---Прерывания----->
1 Задержка             |1 Определение касаний 
2 Определение признака |2 Корректировка режимов работы| 1 Применение                                                           
  работы мельницы      |  на основе состояния касания,|   состояний каналов
  и управление её      |  управление светодиодами,    |   к клапанам
  каналом              |  изненение состояния каналов | 2 Приём команд
                       |  клапанов                    | 3 Печать
*/

void loop() 
{
  // Ждём паузу  
  delay(MAIN_TOUT);
  curMi = millis();

//МЕЛЬНИЦА  
  // Проверяем, работает ли мельница
  testMill();
  // Добавляем время работы канала мельницы пока он работает
  if (State_V_M) W_V_M += MAIN_TOUT;
  //Мельница включилась - включаем канал
  if (State_M && !State_V_M) 
  {
    digitalWrite(V_M, OPEN);
    State_V_M = true;
  }
  //Пока мельница работает - обнуляем время работы канала
  if (State_M && State_V_M)  W_V_M = 0;
  //Мельница выключена и время канала более времени пролива воды, то выключаем канал
  if (!State_M && (W_V_M > Mill_TOUT))
  {
    digitalWrite(V_M, CLOSED);
    State_V_M = false;
  }
  delay(OPER_TOUT);
  curMi = millis();
  noInterrupts(); 

//СЕНСОРЫ
  Old_State_S_Dr = State_S_Dr;
  State_S_Dr = SensorDr();
  State_S_Crane = SensorCr(&mi_S_Cr, &d_mi_S_Cr, &State_T_Crane);
   
// КОРРЕКТИРОВКА РЕДИМОВ РАБОТЫ  
  // Если нет питания, но оно не пропало, то ничего не делаем
  // иначе: питание есть или было
  if (OldState_W12 || State_W12)
  {
    //Если выключилось силовое питание, 
    if (OldState_W12 && !State_W12)
    {
      OldState_W12 = false;
      // светодиоды 
      digitalWrite(D_Dr, LOW);
      digitalWrite(D_FDr, LOW);
      digitalWrite(D_Cr, LOW);
      digitalWrite(D_FCr, LOW);
      digitalWrite(D_Cold, LOW);
      digitalWrite(D_Stop, LOW);
      // и питание сенсоров.
      digitalWrite(S_Dr_5, LOW);
      digitalWrite(S_Cr_5, LOW); 
     
      //Сбрасываем состояния работы и состояния кнопок,
      //кроме холодной воды
      State_V_Cr = false;
      State_V_Cold = false;
      State_V_FCr = false;
      State_V_Dr = false;
      State_V_FDr = false;
      State_Cr = false;
      State_FCr = false;
      State_Dr = false;
      State_FDr = false;
      State_T_Crane = false;
      State_S_Crane = false;
      State_S_Dr = false;
      d_mi_S_Cr = 0;
    }  
    // Иначе Если появилось питание,
    else if (!OldState_W12 && State_W12)
    {
      //то включаем сенсоры и светодиод "Stop" 
      digitalWrite(D_Stop, HIGH);
      digitalWrite(S_Dr_5, HIGH);
      digitalWrite(S_Cr_5, HIGH);
      //и сведодиод "Cold", если соответствующее состояние 
      if (State_Cold)  digitalWrite(D_Cold, HIGH);
      OldState_W12 = true;
      mi_12 = 0;
    }
    // Иначе (питание есть), изменяем состояния и перестраиваем каналы 
    else
    {
      mi_12 += MAIN_TOUT;
    }
  }
  if (Must_Stop) 
  {
    MustStop();
    Must_Stop = false;
    //Serial.print("Must_Stop = "); Serial.println(Must_Stop?"true":"false");
  } 
//КУХОННЫЙ КРАН
  // Если нет полного напора и был click крана, то включаем / выключаем режим вода
  if ( State_S_Crane  && !State_V_FCr)
  {
    State_Cr = !State_Cr;
  }
  // полный напор -> включаем воду и полный напор
  if (State_FCr)
  {
    State_V_FCr = true;
    State_Cr = true;
  }
  else 
  {
    State_V_FCr = false; 
  }
  // вода включена 
  if (State_Cr)
  {
    if(State_Cold )
    {
      State_V_Cold = true;
      State_V_Cr = false;
    }
    else
    {
      State_V_Cold = false;
      State_V_Cr = true;
    }
  }
  //иначе всё выключаем
  else
  {
    State_V_Cold = false;
    State_V_Cr = false;
  }
  // Кран удерживается и ещё не отпущен, а диапазон времени подходит для кликаю
  bool suitableTouch = (d_mi_S_Cr > MIN_TOUCH_TOUT)  && (d_mi_S_Cr < TOUCH_TOUT)
                       && State_T_Crane;

  digitalWrite(D_Cr,   (( State_V_Cold ||  State_V_Cr) && !suitableTouch)
                    || ((!State_V_Cold && !State_V_Cr) &&  suitableTouch )
                      ? HIGH : LOW);
  digitalWrite(D_FCr, State_V_FCr ? HIGH : LOW);
  digitalWrite(D_Cold, State_Cold ? HIGH : LOW);

//ПИТЬЕВАЯ 
  //Если полный напор, то устанавливаем состояние питьевая
  if(State_FDr)
  {
    State_Dr = true;
    State_V_FDr = true;
  }
  else
    State_V_FDr = false;
  //Если полный напор и кран удерживается,
  //то переходим к обычному напору
  if (State_S_Dr)
  {
    State_Dr = true;
    State_V_FDr = false;
    State_FDr = false;
  }
  //Если кран отпущен, то выключаем воду.
  if (!State_S_Dr && Old_State_S_Dr && !State_FDr)
    State_Dr = false;
  State_V_Dr = State_Dr;
  digitalWrite(D_Dr, State_V_Dr ? HIGH  : LOW);
  digitalWrite(D_FDr, State_V_FDr ? HIGH  : LOW);

  interrupts();

// КАНАЛЫ  
  digitalWrite(V_Cr, State_V_Cr ? OPEN : CLOSED);
  delay(OPER_TOUT);
  digitalWrite(V_Cold, State_V_Cold ? OPEN : CLOSED); 
  delay(OPER_TOUT);
  digitalWrite(V_FCr, State_V_FCr ? OPEN : CLOSED);
  delay(OPER_TOUT);
  digitalWrite(V_Dr, State_V_Dr ? OPEN : CLOSED);
  delay(OPER_TOUT);
  digitalWrite(V_FDr, State_V_FDr ? OPEN : CLOSED);   

  // Обрабатываем команды
  parseCommand(curMi);
  // Печатаем если пришло время
  if (State_Monitoring && ((curMi - LastMonPrint) > Monitoring_interval)) 
  {
    dprint();
    LastMonPrint = curMi;
  }
}
