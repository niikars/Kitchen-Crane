/*
Parse commands for Kitchen Crane by Nikolay Krasilnikov
created 05.12.2025
updated 21.01.2026 17.07.2026
*/
void parseCommand(unsigned long curMI)
{
  //Буфер для команды
  char inp[CBUFF]; 
  int i;
  //Буфер для параметра
  char str[CBUFF];
  //Проверяем сообщение от службы
  int n = Serial.available();
  if (n > 0)
  {
    //Читаем сообщение
    for (int i = 0; i < n; i++ )
    {
      if (i<CBUFF)
        inp[i] = Serial.read();
      else
        // вычитываем остаток буфера вхолостую
        Serial.read();
    }
    //Дописываем 0 в конец сообщения
    if (n < CBUFF)
    {
      inp[n] = 0;
    }
    else
    {
      inp[CBUFF-1] = 0;
      n = CBUFF;
    }
    //Определяем команду, заполняем параметры и выполняем.
    if (inp[0] == '/')
    {
      switch (inp[1])
      {
//o - установка вывода диагностики         
        case 'o':
          i = 2;
          while (inp[i] != 0)
          {
            str[i-2] = inp[i];
            i++;
          } 
          str[i-2] = 0;
          Monitoring_interval = 1000*atoi(str);
          State_Monitoring = true;
          break;
//m - mill        
        case 'm':
          State_M = true;
          digitalWrite(V_M, OPEN);
          break;
//с - cold          
        case 'c':
          State_Cold = !State_Cold;
          if(State_Cold) digitalWrite(D_Cold, HIGH);
          else digitalWrite(D_Cold, LOW);
          break;
//d - print state          
        case 'd':
          State_Monitoring = false;
          dprint();
          break;          
        default:
        Serial.println("Недопустимая команда!!!"); 
      }
    }
  }
}
