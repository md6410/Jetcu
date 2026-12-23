#include "main.h"

float applyDeadbandF(const float value, const float deadband){
    if (fabsf(value) < deadband) {
        return 0;
    }

    return value >= 0 ? value - deadband : value + deadband;
}
int32_t applyDeadband(const int32_t value, const int32_t deadband){
    if (abs(value) < deadband) {
        return 0;
    }

    return value >= 0 ? value - deadband : value + deadband;
}

float pushToNumber(float number,float aim,float step){
	
	if(fabsf(number-aim)<=step)number=aim;
	else if(number>aim){
		number-=step;
	}else if(number<aim){
			number+=step;
	}
	
	return number;
}

// Converts degrees to radians.
float degreesToRadiansF(float angleRadians){		
	return (angleRadians * 0.0174533f);
}
// Converts radians to degrees.
float radiansToDegreesF(float angleRadians){		
	return (angleRadians * 57.29578f);
}


// Converts degrees to radians.
float degreesToRadiansD(float angleRadians){		
	return (angleRadians * 0.0174533f);
}
// Converts radians to degrees.
float radiansToDegreesD(float angleRadians){		
	return (angleRadians * 57.29578f);
}


int8_t deadBoundSet(int8_t val, int8_t deadBound){
	if(abs(val)< deadBound)val=0;
	else {
		val=(val>0)?(val-deadBound):(val+deadBound);
	}
	return val;
}

void sortNumberF(float data[],uint8_t* index){

	if(data[0]>data[1]){
		
		if(data[0]>data[2]){
			index[0]=0;
			if(data[1]>data[2]){
				index[1]=1;
				index[2]=2;		
			}else{
				index[1]=2;
				index[2]=1;
			}
		}else{
			index[0]=2;
			index[1]=0;
			index[2]=1;
		}
		
	}else{
		if(data[1]>data[2]){
			index[0]=1;			
			if(data[0]>data[2]){
				index[1]=0;
				index[2]=2;
			}else{
				index[1]=2;
				index[2]=0;			
			}		
		}else{
			index[0]=2;
			index[1]=1;
			index[2]=0;
		}
	}
	//ddebug("\r\n InD1 %d %d %d ",index[0],index[1],index[2]);	
}
void sortNumber(int data[],uint8_t* index){

	if(data[0]>data[1]){
		
		if(data[0]>data[2]){
			index[0]=0;
			if(data[1]>data[2]){
				index[1]=1;
				index[2]=2;		
			}else{
				index[1]=2;
				index[2]=1;
			}
		}else{
			index[0]=2;
			index[1]=0;
			index[2]=1;
		}
		
	}else{
		if(data[1]>data[2]){
			index[0]=1;			
			if(data[0]>data[2]){
				index[1]=0;
				index[2]=2;
			}else{
				index[1]=2;
				index[2]=0;			
			}		
		}else{
			index[0]=2;
			index[1]=1;
			index[2]=0;
		}
	}
	//ddebug("\r\n InD1 %d %d %d ",index[0],index[1],index[2]);	
}


float constrainF(float number,float max,float min){
	
	if(number>max)return max;
	else if(number<min)return min;
	else return number;
	
}
uint32_t constrainU(uint32_t number,uint32_t max,uint32_t min){
	
	if(number>max)return max;
	else if(number<min)return min;
	else return number;
	
}
int32_t constrain(int32_t number,int32_t max,int32_t min){
	
	if(number>max)return max;
	else if(number<min)return min;
	else return number;
	
}

