#include "main.h"

char dayOfWeekToStr[7][10]={
	"WED",
	"THU",
	"FRI",
	"SAT",
	"SUN",
	"MON",
	"TUE"
};
int MiladiIsLeap(int miladiYear){
if(((miladiYear % 100)!= 0 && (miladiYear % 4) == 0) || ((miladiYear % 100)== 0 && (miladiYear % 400) == 0))
  return 1;
else
  return 0;
}

int calcDayOfWeek(int d, int m, int y){
	
	int dn=0;
  m = (m + 9) % 12;
  y -= m / 10;
  dn = 365*y + y/4 - y/100 + y/400 + (m*306 + 5)/10 + (d - 1);

  return dn% 7;
}

date_Time_type MiladiToShamsi(date_Time_type miladiDate,int timeZoneH,int timeZoneM,bool AutoDayLight){

    int  shamsiDay, shamsiMonth, shamsiYear;
    int  dayCount,farvardinDayDiff,deyDayDiff ;
    int  sumDayMiladiMonth[] = {0,31,59,90,120,151,181,212,243,273,304,334};
    int  sumDayMiladiMonthLeap[]= {0,31,60,91,121,152,182,213,244,274,305,335};
    date_Time_type  shamsidate;

 farvardinDayDiff=79;

if (MiladiIsLeap(miladiDate.Year))
 {
    dayCount = sumDayMiladiMonthLeap[miladiDate.Month-1] + miladiDate.Day;
 }
else
 {
    dayCount = sumDayMiladiMonth[miladiDate.Month-1] + miladiDate.Day;
 }
if((MiladiIsLeap(miladiDate.Year - 1)))
 {
    deyDayDiff = 11;
 }
else
 {
    deyDayDiff = 10;
 }
if (dayCount > farvardinDayDiff)
{
    dayCount = dayCount - farvardinDayDiff;
    if (dayCount <= 186)
     {
      switch (dayCount%31)
       {
    case 0:
     shamsiMonth = dayCount / 31;
     shamsiDay = 31;
    break;
    default:
     shamsiMonth = (dayCount / 31) + 1;
     shamsiDay = (dayCount%31);
    break;
      }
      shamsiYear = miladiDate.Year - 621;
     }
   else
     {
    dayCount = dayCount - 186;
    switch (dayCount%30)
      {
       case 0:
    shamsiMonth = (dayCount / 30) + 6;
    shamsiDay = 30;
       break;
     default:
       shamsiMonth = (dayCount / 30) + 7;
       shamsiDay = (dayCount%30);
       break;
     }
      shamsiYear = miladiDate.Year - 621;
    }
  }
else
  {
    dayCount = dayCount + deyDayDiff;

    switch (dayCount%30)
    {
    case 0 :
      shamsiMonth = (dayCount / 30) + 9;
      shamsiDay = 30;
     break;
    default:
      shamsiMonth = (dayCount / 30) + 10;
      shamsiDay = (dayCount%30);
     break;
    }
    shamsiYear = miladiDate.Year - 622;

  }
	 
	shamsidate.Hour=miladiDate.Hour+timeZoneH;
	shamsidate.Minute=miladiDate.Minute+(int)timeZoneM;
	shamsidate.Second=miladiDate.Second;
	shamsidate.Year = shamsiYear;
  shamsidate.Month = shamsiMonth;
  shamsidate.Day = shamsiDay;

	
	if(AutoDayLight&& shamsidate.Month<7)shamsidate.Hour+=1;
	if(shamsidate.Minute>=60){
		shamsidate.Minute-=60;
		shamsidate.Hour+=1;
	}
	if(shamsidate.Hour>=24){
		shamsidate.Hour-=24;
	}
	/*shamsiMonth=1;
	shamsidate.Hour=miladiDate.Hour+timeZoneH;
	if(AutoDayLight&& shamsiMonth<7)miladiDate.Hour+=1;
	
	if(miladiDate.Minute+timeZoneM>=60){
		
		if(shamsidate.Hour+1>23){
			shamsidate.Hour-=24;
			shamsidate.Minute=miladiDate.Minute+timeZoneM-60;
		}else{
			shamsidate.Hour+=1;
			shamsidate.Minute=miladiDate.Minute+timeZoneM-60;
			
		}
		
	}else shamsidate.Minute=miladiDate.Minute+(int)timeZoneM;
	
	
	*/
	
	//timeZone
    

	
//	shamsidate.DayOfWeek  =dayofweek(miladiDate.Day,miladiDate.Month,miladiDate.Year);
	//	ddebug("\r\n %d %d %d",shamsidate.Year,shamsidate.Month,shamsidate.Day);
	//ddebug("\t%d %d %d",shamsidate.Hour,shamsidate.Minute,shamsidate.Second);
  return shamsidate ;
}






