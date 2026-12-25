/*
Kitchen Crane test if Mill is working
  by Nikolay Krasilnikov
created 23.01.2026
updated 17.01.2026 19.12.2026
*/
void testMill()
{
  raw = analogRead(M_I); 
  med = medianFilter(raw);
  f = ewmaFilter(med); 
  updateDetector(f, curMi);
}

// Медианный фильтр
int medianFilter(int x) {
  medBuf[medIdx] = x;
  medIdx = (medIdx + 1) % T_MEDIAN_WIN;
  if (medFilled < T_MEDIAN_WIN) medFilled++;

  int tmp[7];
  for (int i = 0; i < medFilled; i++)
    tmp[i] = medBuf[i];
  // сортировка вставками
  for (int i = 1; i < medFilled; i++) 
  {
    int v = tmp[i], j = i - 1;
    while (j >= 0 && tmp[j] > v)
    {
      tmp[j + 1] = tmp[j]; j--; 
    }
    tmp[j + 1] = v;
  }
  return tmp[medFilled / 2];
}

//Экспоненциальным сглаживанием
float ewmaFilter(int x) 
{
  if (!ewmaInit)
  { 
    ewma = x; 
    ewmaInit = true;
    return ewma; 
  }
  ewma += EWMA_ALPHA * (x - ewma);
  return ewma;
}

// Детектор, изменяет состояние State_M
void updateDetector(float current, unsigned long now)
{
  bool wantOn;
  if (State_M) 
  {
    // сейчас ON: кандидат на выключение, если ниже M_OFF
    wantOn = !(current < M_OFF);
  } 
  else 
  {
    // сейчас OFF: кандидат на включение, если выше M_ON
    wantOn = (current > M_ON);
  }

  // условие не выполнено — сбрасываем кандидата
  if (wantOn == State_M )
   {
    candidateValid = false;
    return;
  }

  // Условие на смену состояния выполнено
  if (!candidateValid) 
  {
    candidateValid = true;
    candidateState = wantOn;
    tCandidate = now;
    return;
  }

  unsigned long need = (candidateState ? T_CONFIRM_ON : T_CONFIRM_OFF);
  if (now - tCandidate >= need) 
  {
    State_M = candidateState;
    candidateValid = false;
    return;
  }
}