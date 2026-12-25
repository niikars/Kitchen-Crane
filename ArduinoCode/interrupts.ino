/*
Interrupts functions for Kitchen Crane by Nikolay Krasilnikov
created 14-01-2024
updated 20.01.2024-21.01.2024 25.01.2024 27.01.2024 04.02.2024 04.03.2024
        08.03.2024 14.03.2024-18.03.2024 04.04.2024 06.04.2024 31.05.2024
        02.06.2024-03.06.2024 14.06.2024 21.01.2026 19.12.2026-22.12.2026
*/

// функция прерывания по нажатию одной из кнопок
void BUTTONS()
{
  if (Starting) return;
  IntBut =  (char *)IntBut_s;
  if (! State_W12 ) return;
  // если нажата кнопка стоп и cold, то сброс микроконтроллера
  bool reset = digitalRead(B_Cold) == HIGH;
  if (digitalRead(B_Stop) == HIGH)
  {
    delayMicroseconds(BOUNCE);
    if (reset)
    {
      if( digitalRead(B_Cold) == HIGH)
      {
        // Включить сторожевой таймер, время ожидания 15 мс
        wdt_enable(WDTO_15MS);  
        while (1) {} 
      }
    }
    Must_Stop = digitalRead(B_Stop) == HIGH;  
    if (Must_Stop) return;   
  } 
  int BCr = digitalRead(B_Cr);
  int BFCr = digitalRead(B_FCr);
  int BDr = digitalRead(B_Dr);
  int BFDr = digitalRead(B_FDr);
  int BCold = digitalRead(B_Cold);
  delayMicroseconds(BOUNCE);
  // Для каждой кнопки.
  // Если нажата кнопка и прошло более DEAD_LOCK,
  // то меняем соответствующее состояние 
  if (   (digitalRead(B_Cr) == HIGH)
      && (BCr == HIGH) 
      && (abs(curMi-mi_B_Cr) > DEAD_LOCK))
  {
    mi_B_Cr = curMi;
    State_Cr = !State_Cr; 
    if(State_Cr) 
      State_FCr = false;
    return;
  }
  if (   (digitalRead(B_FCr) == HIGH)
      && (BFCr == HIGH) 
      && (abs(curMi-mi_B_FCr) > DEAD_LOCK))
  {
    mi_B_FCr = curMi;
    State_FCr = !State_FCr;
    if (State_FCr) State_Cr = true;
    return;
  }
  if (   (digitalRead(B_Dr) == HIGH)
      && (BDr == HIGH) 
      && (abs(curMi-mi_B_Dr) > DEAD_LOCK))
  {
    mi_B_Dr = curMi;
    State_Dr = !State_Dr;
    if(State_Dr) 
      State_FDr = false;
    return;
  }
  if (   (digitalRead(B_FDr) == HIGH)
      && (BFDr == HIGH) 
      && (abs(curMi-mi_B_FDr) > DEAD_LOCK))
  {
    mi_B_FDr = curMi;
    State_FDr = !State_FDr;
    if (State_FDr) State_Dr = true;
    return;
  }
  if (   (digitalRead(B_Cold) == HIGH)
      && (BCold == HIGH) 
      && (abs(curMi-mi_B_Cold) > DEAD_LOCK))
  {
    mi_B_Cold = curMi;
    State_Cold = !State_Cold;
  }
}//BUTTONS

// функция прерывания по включению (выключению) силового питания.
void WorkPermition()
{
  if (Starting) return;
  IntWorkPermition =  (char *)IntWorkPermition_s;
  int UInt = digitalRead(U_Int);
  delayMicroseconds(BOUNCE);
  // Если не звон, то меняем соответствующее состояние.
  if (digitalRead(U_Int) == UInt)
  {
    State_W12 = digitalRead(U_Int) == HIGH;
  }
}

