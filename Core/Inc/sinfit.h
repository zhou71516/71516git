#ifndef __SINFIT_H
#define	__SINFIT_H	   
#include "main.h"
typedef struct{
	float real,imag;
} COMPLEX_NUMBER;
typedef struct{
	 float *fptr;
	 uint16_t num;
} FLOAT_ARRAY;

void one_sin_fit(float *p,uint16_t num,float *aac);
void MoreToOneSinFit(float *arr,uint16_t N,uint16_t period, float *para);
void multi_sin_fit(float *arr,uint16_t N, float interval, float *para);
void HalfPeriodDiff2(float *arr,uint16_t num,uint16_t period);
void HalfPeriodDiff4(float *data,uint16_t num,uint16_t period);
void OnePeriod(float *p, uint16_t num, uint16_t period);
float NonPeriodSitFit(float*data,float interval,uint16_t num,float *para);
void NoGrossErrorSitFit(float *data,float interval,uint16_t num,float errorRange,float *para,uint8_t flag);
void GetHalfPeriodDifference(float *x,uint16_t T,uint16_t m,uint16_t n);

void VectorAdd(float *a,float *b,float *c);	 
void VectorSub(float *a,float *b,float *c);
void VectorMultiply(float *a,float *b,float *c);
void VectorDivide(float *a,float *b,float *c);
float VectorAmp(float *a);
void VectorZx(float *a,float *b,float *c,float *d,float *e);
void VectorEX_2(float *a,float *b,float *c,float *d,float *e);


void	FastMultiPeriodSinFit(float *arr,uint16_t N, float interval, float *para);
void	RestrainSinFit(float *arr,uint16_t N, float interval, float *para);
void mySmooth(float *a,uint16_t n,uint16_t m,float *b);
void getDiffVal(float *a, uint16_t n,float *b);
void getDiffVal2(float *a, uint16_t n,float *b);
void getTwoAve(float *a,uint16_t n,float *b);
void getArraySub(float *a, float *b, uint16_t n,float *c);
float getAveArrayProduct(float *a, float *b, uint16_t n);

float getStd(float *a, uint16_t n,float *ave);
void ridOfSurpriseVal(float *a, float *b, uint16_t n);
float myMean(float *a,uint16_t n);
//0,1,2
float getRatioFitstOrder(float *inData,float *outData,uint16_t n,uint8_t diffFlag,float *errorVal,uint8_t fitFlag);
float getRatioFitstOrder2(float *inData,float *outData,uint16_t n);
	
#endif
