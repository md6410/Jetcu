#ifndef DATA_CONVERTOR_H

#define DATA_CONVERTOR_H

#include "main.h"


date_Time_type MiladiToShamsi(date_Time_type miladiDate,int timeZoneH,int timeZoneM,bool AutoDayLight);
int calcDayOfWeek(int d, int m, int y);
#endif



