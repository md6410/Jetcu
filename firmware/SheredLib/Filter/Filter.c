#include "main.h"
 
//angle = (1-alpha)*(angle + gyro * dt) + (alpha)*(acc)



//0<Alfa<1
float complementryFilterD(double* preData,double noisyValue,double driftAbleValueRate,double dT,float alfa){
	
	*preData=((1-alfa)*(*preData+(driftAbleValueRate*dT)))+(alfa*noisyValue);
	
	return  *preData;
}
double lowPassFilterD(double Data,double *preData,float Coefficient ){
	 // LPF: Y(n) = (1-ß)*Y(n-1) + (ß*X(n))) = Y(n-1) - (ß*(Y(n-1)-X(n)));
	double Out=0;
	Out=*preData-(Coefficient*(double)(*preData-Data));
	*preData=Out;	
	
	return Out;
}


//0<Alfa<1
float complementryFilter(float* preData,float noisyValue,float driftAbleValueRate,float dT,float alfa){
	
	*preData=((1-alfa)*(*preData+(driftAbleValueRate*dT)))+(alfa*noisyValue);
	
	return  *preData;
}
float lowPassFilterF(float Data,float *preData,float Coefficient ){
	 // LPF: Y(n) = (1-ß)*Y(n-1) + (ß*X(n))) = Y(n-1) - (ß*(Y(n-1)-X(n)));
	float Out=0;
	Out=*preData-(Coefficient*(float)(*preData-Data));
	*preData=Out;	
	
	return Out;
}

/*int16_t lowPassFilter(int16_t Data,int16_t *preData,float Coefficient ){
	 // LPF: Y(n) = (1-ß)*Y(n-1) + (ß*X(n))) = Y(n-1) - (ß*(Y(n-1)-X(n)));
	int16_t Out=0;
	Out=*preData-(Coefficient*(float)(*preData-Data));
	*preData=Out;	
	
	return Out;
}*/

int8_t lowPass8Filter(int8_t Data,int8_t *preData,float Coefficient ){
	 // LPF: Y(n) = (1-ß)*Y(n-1) + (ß*X(n))) = Y(n-1) - (ß*(Y(n-1)-X(n)));
	int8_t Out=0;
	Out=*preData-(Coefficient*(float)(*preData-Data));
	*preData=Out;	
	
	return Out;
}
int16_t lowPass16Filter(int16_t Data,int16_t *preData,float Coefficient ){
	 // LPF: Y(n) = (1-ß)*Y(n-1) + (ß*X(n))) = Y(n-1) - (ß*(Y(n-1)-X(n)));
	int16_t Out=0;
	Out=*preData-(Coefficient*(float)(*preData-Data));
	*preData=Out;	
	
	return Out;
}
uint16_t lowPass16UFilter(uint16_t Data,uint16_t *preData,float Coefficient ){
	 // LPF: Y(n) = (1-ß)*Y(n-1) + (ß*X(n))) = Y(n-1) - (ß*(Y(n-1)-X(n)));
	uint16_t Out=0;
	Out=*preData-(Coefficient*(float)(*preData-Data));
	*preData=Out;	
	
	return Out;
}
int lowPassFilter(int Data,int *preData,float Coefficient ){
	 // LPF: Y(n) = (1-ß)*Y(n-1) + (ß*X(n))) = Y(n-1) - (ß*(Y(n-1)-X(n)));
	int Out=0;
	Out=*preData-(Coefficient*(float)(*preData-Data));
	*preData=Out;	
	
	return Out;
}

bool medianFilterU(uint32_t* data,uint32_t* returnData,uint32_t len,int boundRange){
	uint32_t temp=0,i,index=0;
	float medianVal=0,medianValF=0;
	
	for(i=0;i<len;i++){
		medianVal+=(float)data[i]/(float)len;
	}

	for(i=0;i<len;i++){
		if(abs((int)data[i]-(int)medianVal)<(medianVal/3.0f)){
			temp+=data[i];
			index++;	
		}else{
			data[i]=0x71FFFFFF;
		}
		
	}
	if((i==len)&&(index!=0))medianValF=(float)temp/(float)index;
	else{
		*returnData=medianVal;
		return false;
	}
	temp=0;
	index=0;
	
	for(i=0;i<len;i++){
		
		if((abs((int)data[i]-(int)medianValF)<boundRange)&&(data[i]!=0x71FFFFFF)){
			temp+=data[i];
			index++;	
		}
		
		/*if(temp>4047483647U){//check for temp overflow
			temp=temp/index;
			temp=0;
			index=0;
			break;
		}*/
		
	}
		
	if((i==len)&&(index!=0))temp=temp/index;
	else{
		*returnData=medianVal;
		return false;
	}
	//ddebug("\r\n%f,%f,%d,%d",medianVal,medianValF,index,temp);
	
	
	*returnData= temp;//=medianValF;
	return true;
}
bool medianFilterR(int32_t* data,int32_t* returnData,uint32_t len,int boundRange){
	uint32_t i,index=0;
	int32_t temp=0;
	float medianVal=0,medianValF=0;
	
	for(i=0;i<len;i++){
		medianVal+=(float)data[i]/(float)len;
	}

	for(i=0;i<len;i++){
		if(abs((int)data[i]-(int)medianVal)<fabsf(medianVal/3.0f)){
			temp+=data[i];
			index++;	
		}else{
			data[i]=0x71FFFFFF;
		}
		
	}
	if((i==len)&&(index!=0))medianValF=(float)temp/(float)index;
	else{
		*returnData=medianVal;
		
	//	ddebug("\r\nG1");

		return false;
	}
	temp=0;
	index=0;
	
	for(i=0;i<len;i++){
		
		if((abs((int)data[i]-(int)medianValF)<boundRange)&&(data[i]!=0x71FFFFFF)){
			temp+=data[i];
			index++;	
		}
		
		/*if(temp>4047483647U){//check for temp overflow
			temp=temp/index;
			temp=0;
			index=0;
			break;
		}*/
		
	}
		
	if((i==len)&&(index!=0))temp=temp/index;
	else{
		*returnData=medianVal;
		
		//ddebug("\r\nG2");

		return false;
	}
	//ddebug("\r\n%f,%f,%d,%d",medianVal,medianValF,index,temp);
	
	
	*returnData= temp;//=medianValF;
	return true;
}

int32_t medianFilter(int32_t* data,uint32_t len,int boundRange){
		uint32_t i,index=0;
	int32_t temp=0;
	float medianVal=0;
	
	for(i=0;i<len;i++){
		medianVal+=(float)data[i]/(float)len;
	}
	
	for(i=0;i<len;i++){
		
		if(abs(data[i]-(int)medianVal)<boundRange){
			temp+=data[i];
			index++;	
		}
		
		if(temp>2047483647U){//check for temp overflow
			temp=temp/index;
			temp=0;
			index=0;
			break;
		}
		
	}
	
	if(i==len)temp=temp/index;
	
	
	
	return temp;
}

 


#define QMF_SORT(a,b) { if ((a)>(b)) QMF_SWAP((a),(b)); }
#define QMF_SWAP(a,b) { int32_t temp=(a);(a)=(b);(b)=temp; }
#define QMF_COPY(p,v,n) { int32_t i; for (i=0; i<n; i++) p[i]=v[i]; }
#define QMF_SORTF(a,b) { if ((a)>(b)) QMF_SWAPF((a),(b)); }
#define QMF_SWAPF(a,b) { float temp=(a);(a)=(b);(b)=temp; }

int32_t quickMedianFilter3(int32_t * v){
    int32_t p[3];
    QMF_COPY(p, v, 3);

    QMF_SORT(p[0], p[1]);
	QMF_SORT(p[1], p[2]);
 QMF_SORT(p[0], p[1]) ;
    return p[1];
}
int16_t quickMedianFilter3Int16(int16_t * v){
    int16_t p[3];
    QMF_COPY(p, v, 3);

    QMF_SORT(p[0], p[1]);
	QMF_SORT(p[1], p[2]);
 QMF_SORT(p[0], p[1]) ;
    return p[1];
}

float quickMedianFilter3F(float * v){
    float p[3];
    QMF_COPY(p, v, 3);

    QMF_SORTF(p[0], p[1]);
	QMF_SORTF(p[1], p[2]);
 QMF_SORTF(p[0], p[1]) ;
    return p[1];
}

