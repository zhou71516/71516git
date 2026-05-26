#include "sinfit.h"
#include "math.h"
#include "stdlib.h"
#include "usart.h"

#define pi 3.1415926535897932

void VectorAdd(float *a,float *b,float *c){
	  c[0]=a[0]+b[0];
	  c[1]=a[1]+b[1];
}
void VectorSub(float *a,float *b,float *c){
	  c[0]=a[0]-b[0];
	  c[1]=a[1]-b[1];
}
void VectorMultiply(float *a,float *b,float *c){
	  float d[2];
	  d[0]=a[0]*b[0]-a[1]*b[1];
	  d[1]=a[0]*b[1]+a[1]*b[0];
	  c[0]=d[0];
	  c[1]=d[1];
}
void VectorDivide(float *a,float *b,float *c){ //复数运算a+jb/c+jd
	  float d[2];
	  d[0]=(a[0]*b[0]+a[1]*b[1])/(b[0]*b[0]+b[1]*b[1]);
	  d[1]=(a[1]*b[0]-a[0]*b[1])/(b[0]*b[0]+b[1]*b[1]);
	  c[0]=d[0];
	  c[1]=d[1];
}
float VectorAmp(float *a)
{
    return sqrt(a[0]*a[0]+a[1]*a[1]);
}
void VectorZx(float *a,float *b,float *c,float *d,float *e)//ex1,ex2,out1,Z0,Zx
{
	
	float Z[5][2];
	VectorSub(b,c,Z[0]);//EX2-OUT1
	VectorSub(c,a,Z[1]);//OUT1-EX1
  VectorDivide(c,d,Z[3]);//OUT1/Z0
	VectorAdd(Z[1],Z[3],Z[4]);
	VectorDivide(Z[0],Z[4],e);
	
}
void VectorEX_2(float *a,float *b,float *c,float *d,float *e)//Z0,ZX,EX2,OUT1,new ex
{
	float A0[2]={1,0};
	float Z[5][2];
	VectorDivide(d,c,Z[0]);//OUT1/EX2
	Z[0][0]=-Z[0][0];
	Z[0][1]=-Z[0][1];
	VectorDivide(b,a,Z[1]);//Zx/Z0
	VectorAdd(b,Z[1],Z[2]);
	VectorAdd(Z[2],A0,Z[3]);
  VectorMultiply(Z[3],Z[0],e);
}

//二阶差分去除毛刺
//float SDifference()
//{
////	int j,k;
////	float var1=0;
////		      for(j=0;j<4000-2;j++)
////         {
////					diff2[j]=signal[0][j]+signal[0][j+2]-2*signal[0][j+1];//二次差分显示
////					var1+=diff2[j]*diff2[j];
////			   }
////				  var1=sqrt(var1/(4000-2));
////				 
////			  	 for(k=0;k<4000-2;k++)
////			   	 {
////						 if(fabs(diff2[k])>3*var1)
////						 {
////							 if(fabs(diff2[k+1])>fabs(diff2[k])&&fabs(diff2[k+1])>fabs(diff2[k+2]))
////									signal[0][k+1]=(signal[0][k]+signal[0][k+2])/2;
////						 }
////					 }
//}


// make serveral periods data into one period data  整周期
// p is the original data ; num is the number of periods; period is period size
//the result is placed in the first period of p
double sumxsin,sumxcos,sumcoscos=0,sumsincos=0,sumsinsin,sumsin,sumcos,sumx;

void  OnePeriod(float *p, uint16_t num, uint16_t period)	//p：所有的原始数据 num 周期的数量 period 一个周期的采样点数 //整周期拟合，将多个周期拟合到一个周期
{ 
	uint16_t i;
	uint16_t k;
  for(i=0;i<period;i++)
		{
        for (k=1;k<num; k++)
          {           
             p[i]=p[i]+p[k*period+i];//节约内存，把计算和放在一个周期内
           }
		}            
  for (i=0;i<period;i++)
		p[i]/=(float)num;  //得到的是平均值，更有利于计算
}
void HalfPeriodDiff2(float *arr,uint16_t num,uint16_t period)//2次差分损失一个周期 差分消除相位差
{
	static uint16_t k;
	uint16_t halfperiod;
	halfperiod=period/2;
	for(k=0;k<(num-period);k++)
      arr[k]=arr[k]-2*arr[k+halfperiod]+arr[k+period];
}

void HalfPeriodDiff4(float *data,uint16_t num,uint16_t period)//这应该是4次差分的结果
{
	uint16_t k;
	uint16_t halfperiod;
	halfperiod=period/2;
	for(k=0;k<num-2*period;k++)
   	data[k]=data[k]-4*data[k+halfperiod]+6*data[k+period]-4*data[k+period+halfperiod]+data[k+period*2];	
}
//此函数直接利用的是FFT算法的精神，因为它正好满足整周期的要求
void  one_sin_fit(float *arr,uint16_t N,  float *para)//arr:原始数据  N：一个周期的采样点数  para：输出的结果
{
		 float sin_val,cos_val,sum_sin,sum_cos,sin_next,cos_next,temp_sin, temp_cos;
		 uint16_t k;
		 sin_val=sin(2*pi/N); cos_val=cos(2*pi/N);//代表该次拟合为整周期拟合，也表示频谱图中的分辨率为2pi/N
		 sum_sin=0;		sum_cos=0;
		 sin_next=0;  cos_next=1;//起始点坐标，sin从0开始，cos从1开始；
			for(k=0;k<N;k++)
				{
					sum_sin+=arr[k]*sin_next;//sin做累加的过程，且类似DFT找出相关最大的k值，辅助确定频率，不丢失信息
					sum_cos+=arr[k]*cos_next;//cos做累加的过程，类似DFT找相关最大的k值，确定频率
					//	printf("%f %f,%f\r\n",arr[k],sum_sin,sum_cos);
					temp_sin=sin_next; //将sin第n次的坐标信息传递给第n+1次点的坐标信息
					temp_cos=cos_next; //将cos第n次的坐标信息传递给第n+1次点的坐标信息
					sin_next = temp_sin*cos_val+temp_cos*sin_val;   //计算频谱图中下一个点的坐标信息
					cos_next = temp_cos* cos_val - temp_sin*sin_val;//计算频谱图中下一个点的坐标信息 
			}
			para[0]=2*sum_sin/N; //a 通过这两个值，可以计算出拟合曲线的幅值与相位，结合DFT，可确定拟合曲线公式的相关信息
      para[1]=2*sum_cos/N; //b			
//			para[1]=atan2(-sum_sin,sum_cos);							
//			sum_sin=sum_sin/N;
//			sum_sin*=sum_sin;
//			sum_cos=sum_cos/N;
//			sum_cos*=sum_cos;
//			para[0]= 2*sqrt((sum_sin+sum_cos));
}
 void MoreToOneSinFit(float *arr,uint16_t N,uint16_t period, float *para) //arr:原始数据  N：周期数量 period：一个周期的ADC的采样点数  para：输出的结果
{
	 HalfPeriodDiff2(arr, N, period);	 //2次半差分消除相位差，但是会损失一个周期，在整周期拟合时，需要减1
	 OnePeriod(arr, N-1, period); //将多周期整合为单周期
	 one_sin_fit(arr, period, para);//一次整周期fit
	
}
//此函数直接利用的是FFT算法的精神，因为它正好满足多个整周期的要求
//数据量N，共隐含n个整周期，采样相位步长为interval,可能每个周期的采样数为非整周期
//float sin_val,cos_val,sum_sin,sum_cos,sin_next,cos_next,temp_sin,temp_cos;
//uint16_t k;
void  multi_sin_fit(float *arr,uint16_t N, float interval, float *para)//arr:原始数据  N：总数据量  interval：采样相位步长  para：输出的结果
{		
	   float sin_val,cos_val,sum_sin,sum_cos,sin_next,cos_next,temp_sin,temp_cos;
      uint16_t k;
		 sin_val=sin(interval); cos_val=cos(interval);
		 sum_sin=0;		sum_cos=0;
		 sin_next=0;  cos_next=1;sumx=0;
			for(k=0;k<N;k++)
				{
					sumx+=arr[k];
					sum_sin+=arr[k]*sin_next;
					sum_cos+=arr[k]*cos_next;
					//	printf("%f %f,%f\r\n",arr[k],sum_sin,sum_cos);
					temp_sin=sin_next; 
					temp_cos=cos_next;
					sin_next = temp_sin*cos_val+temp_cos*sin_val;
					cos_next = temp_cos* cos_val - temp_sin*sin_val;
			}
			para[1]=2*sum_sin/N;  //cos初相位的值  //a
      para[0]=2*sum_cos/N;  //sin初相位的值   //b
			para[2]=sumx/N; 
		//	printf("%f ",para[2]);
//     sumxsin=sum_sin;
//     sumxcos=sum_cos;	
//     sumcoscos=N/2,sumsincos=0,sumsinsin=N/2;	sumsin=0;sumcos=0;	
   // para[0]=sqrt(para[0]*para[0]+para[1]*para[1]);			
}
//下面的函数采用非整周期的拟合，来自于赵治俊的算法的改善：认为直流部分为零
float NonPeriodSitFit(float *data,float interval,uint16_t num,float *para){
	 static double mid_cos,mid_sin,tempdet,sumxx,para2;
   static double sin_val,cos_val,sin_next,cos_next,temp_sin, temp_cos;
	  uint16_t m=0;
	 sin_val=sin(interval); cos_val=cos(interval);
	  sin_next=0;  cos_next=1;
	  sumsin=0;sumcos=0;sumxsin=0;sumxcos=0;sumcoscos=0;sumsincos=0,sumx=0,sumxx=0;
	   for(m=0;m<num;m++)
			{
					sumsin+=sin_next;  //sini+
					sumcos+=cos_next;   //cosi+
					sumx+=data[m];      //y+
					sumxx+=data[m]*fData[m];
					sumxsin+=data[m]*sin_next;     //yisini+
					sumxcos+=data[m]*cos_next;     //yicosi+
					sumcoscos+=cos_next*cos_next;   //cosicosi+
					sumsincos+=sin_next*cos_next;     //sinicosi+
					temp_sin=sin_next;  
					temp_cos=cos_next;
					sin_next = temp_sin*cos_val+temp_cos*sin_val;
					cos_next = temp_cos* cos_val - temp_sin*sin_val;			//cos(n&)=cos&cos(n-1)&-sin&sin(n-1)&		
			}
				sumsinsin=num-sumcoscos;
			  tempdet=sumcoscos*sumsinsin*num+2*sumsincos*sumsin*sumcos-sumcos*sumcos*sumsinsin-sumsincos*sumsincos*num-sumsin*sumsin*sumcoscos;      //|A|
			  mid_cos=((sumsinsin*num-sumsin*sumsin)*sumxcos+(sumcos*sumsin-sumsincos*num)*sumxsin+(sumsincos*sumsin-sumcos*sumsinsin)*sumx)/tempdet;  //a
			  mid_sin=((sumcos*sumsin-sumsincos*num)*sumxcos+(sumcoscos*num-sumcos*sumcos)*sumxsin+(sumsincos*sumcos-sumcoscos*sumsin)*sumx)/tempdet;    //b
			  para2=((sumsincos*sumsin-sumcos*sumsinsin)*sumxcos+(sumsincos*sumcos-sumcoscos*sumsin)*sumxsin+(sumcoscos*sumsinsin-sumsincos*sumsincos)*sumx)/tempdet;   //c
        para[0]=(float)mid_cos;   //实部
			  para[1]=(float)-mid_sin;   //虚部
       sumxx=sumxx+para[0]* para[0]*sumcoscos+para[1]*para[1]*sumsinsin+num*para2*para2-2*para[0]*sumxcos+2*para[1]*sumxsin-2*para2*sumx-\
					2*para[0]*para[1]*sumsincos+2*para[0]*para2*sumcos-2*para[1]*para2*sumsin;  
   return 	(float)sumxx;		
}
//下面的函数是剔去粗大误差后的拟合结果，函数重新写，因为调用前面的函数没有必要
//falg=0 非整周期调用；flag=1整周期调用，注意这里的调用都认为直流量为0
//void NoGrossErrorSitFit(float *data,float interval,uint16_t num,float errorRange,float *para,uint8_t flag){
//	double mid_cos,mid_sin,tempdet;
//	double sin_val,cos_val,sin_next,cos_next,temp_sin, temp_cos,fitdata,fiterror=0;
//	double errorStd;	
//	uint16_t k,realNum;
//	if(flag==0)
//		 NonPeriodSitFit(data,interval,num,para);
//	else 
//		multi_sin_fit(data,num, interval, para);
//	sin_val=sin(interval); cos_val=cos(interval);
//	sin_next=0;  cos_next=1;
//	for(k=0;k<num;k++)
//				{
//					fitdata=para[0]*cos_next-para[1]*sin_next+para[2]; //计算拟合值
//					fiterror+=(data[k]-fitdata)*(data[k]-fitdata);
//					temp_sin=sin_next; 
//					temp_cos=cos_next;
//					sin_next = temp_sin*cos_val+temp_cos*sin_val;
//					cos_next = temp_cos* cos_val - temp_sin*sin_val;
//			}	
//    	errorStd=sqrt(fiterror/num)*errorRange;
//  //再次拟合，这次拟合要去掉粗大值点
//	    sin_next=0;  cos_next=1;
//			realNum=num; //实际拟合数据量，初始默认为就是整个数据量
//   	for(k=0;k<num;k++)
//				{
//					fitdata=para[0]*cos_next-para[1]*sin_next+para[2]; //计算拟合值
//					fiterror=fabs(data[k]-fitdata);//计算拟合误差
//					//下面通过减法运算，把那些原先参与拟合计算的粗大值所得到的结果用拟合值替代
//					if(fiterror>errorStd){
//					   	sumxsin-=(data[k]-fitdata)*sin_next;
//				    	sumxcos-=(data[k]-fitdata)*cos_next;
//						//因为用拟合值替代了粗大值，因此下面的两个语句就不要求了
////				     	sumcoscos-=cos_next*cos_next;
////				     	sumsincos-=sin_next*cos_next;
//					  realNum--;  //得到实际参加的拟合数据量
//					}
//								//	printf("%f %f,%f\r\n",arr[k],sum_sin,sum_cos);
//					temp_sin=sin_next; 
//					temp_cos=cos_next;
//					sin_next = temp_sin*cos_val+temp_cos*sin_val;
//					cos_next = temp_cos* cos_val - temp_sin*sin_val;
//			}
//				if(flag==0){
//					sumsinsin=num-sumcoscos;
//					tempdet=sumcoscos*sumsinsin*num+2*sumsincos*sumsin*sumcos-sumcos*sumcos*sumsinsin-sumsincos*sumsincos*num-sumsin*sumsin*sumcoscos;      
//					mid_cos=((sumsinsin*num-sumsin*sumsin)*sumxcos+(sumcos*sumsin-sumsincos*num)*sumxsin+(sumsincos*sumsin-sumcos*sumsinsin)*sumx)/tempdet;
//					mid_sin=((sumcos*sumsin-sumsincos*num)*sumxcos+(sumcoscos*num-sumcos*sumcos)*sumxsin+(sumsincos*sumcos-sumcoscos*sumsin)*sumx)/tempdet;
//					para[2]=((sumsincos*sumsin-sumcos*sumsinsin)*sumxcos+(sumsincos*sumcos-sumcoscos*sumsin)*sumxsin+(sumcoscos*sumsinsin-sumsincos*sumsincos)*sumx)/tempdet; 
//					 para[0]=mid_cos;
//			    para[1]=-mid_sin;	
//				}
//				else{
//					para[1]=-2*sumxsin/num;
//          para[0]=2*sumxcos/num;
//			    para[2]=sumx/num;
//			//		printf("p=%f ",sqrt(para[0]*para[0]+para[1]*para[1]));
//			//		printf("e=%f ",errorStd/errorRange/4);//sqrt(num/2)/sqrt(para[0]*para[0]+para[1]*para[1]));
//				}
//			 	
//}

//void GetHalfPeriodDifference(float *x,uint16_t T,uint16_t m,uint16_t n) {
//	 //
//	float sum1,sum2,xtemp1,xtemp2,sum3,sum4;
//	//float  y[2000];
//	 uint16_t i,j,k,halfT;
////	for(i=0;i<1200;i++)
////				  printf("%d  %f\r\n",i,x[i]);
////			   	printf("\r\n\r\n");
////	printf("T=%d, m=%d, n=%d",T,m,n);
//	   halfT=T/2;
//	   for(i=0;i<halfT;i++){
//		   sum1=x[i]+x[n*T+i];
//		   sum2=2*x[halfT+i];
//		   sum3=x[i+halfT]+x[n*T+halfT+i]; 
//		   sum4=2*x[T+i];
//		   for(k=1;k<n;k++){
//			   sum1+=2*x[k*T+i];
//			   sum2+=2*x[k*T+halfT+i];
//			   sum3+=2*x[k*T+i+halfT];
//			   sum4+=2* x[k*T+T+i];  			   
//		   }
//		   xtemp1=x[i];
//		   xtemp2=x[i+halfT];
//		   x[i]=sum1-sum2;
//		   x[i+T/2]=sum3-sum4;
//		   for(j=1;j<m;j++){
//			   sum1+=x[(j+n-1)*T+i]+x[(j+n)*T+i]-xtemp1-x[j*T+i];
//			   sum2+=2*(x[(j+n-1)*T+halfT+i]-xtemp2);
//			   sum3+= x[(j+n-1)*T+halfT+i]+x[(j+n)*T+halfT+i]-xtemp2-x[j*T+halfT+i]; 
//			   sum4+=2*(x[(j+n)*T+i]-x[j*T+i]); 
//			   xtemp1= x[j*T+i];
//		     xtemp2= x[j*T+i+halfT];
//			   x[j*T+i]=sum1-sum2;
//			   x[j*T+i+halfT]=sum3-sum4;    //
//		   }
//		   
//	   }
//	   return;  
//}

//void  FastMultiPeriodSinFit(float *arr,uint16_t N, float interval, float *para){
//	static uint8_t flag=0;	
//	static float cosVal[75],sinVal[75]; //where 75==N, if change N, 75 must be changed
//	int i;
//	float temp_sin,temp_cos,sin_val,cos_val,initAngle;
//	if(flag==1){
//		para[0]=0;para[1]=0;
//		for(i=0;i<N;i++){
//			para[0]+=arr[i]*sinVal[i];
//			para[1]+=arr[i]*cosVal[i];
//		}
//		para[0]*=2.0/N;
//		para[1]*=2.0/N;
//	}
//	else if(flag==0){	
//     flag=1;
//    initAngle=-N*interval/2+interval/2;		
//	  sinVal[0]=sin(initAngle);  cosVal[0]=cos(initAngle);
//		sin_val=sin(interval); cos_val=cos(interval);  
//    for(i=1;i<N;i++)
//		{
//			temp_sin=sinVal[i-1]; 
//			temp_cos=cosVal[i-1];
//			sinVal[i] = temp_sin*cos_val+temp_cos*sin_val;
//			cosVal[i]= temp_cos* cos_val - temp_sin*sin_val; 
//		}
//	}		
//}
//void RestrainSinFit(float *arr,uint16_t N, float interval, float *para){
//	static uint8_t flag=0;	
//	static float cosVal[75],sinVal[75]; //where 75==N, if change N, 75 must be changed
//	int i;
//	float temp_sin,temp_cos,sin_val,cos_val,initAngle,sum[5],delta;
//	if(flag==1){
//		delta=-(N-1)*0.01/2;
//		for(i=0;i<5;i++)
//		    sum[i]=0;	
//		for(i=0;i<N;i++){
//				sum[0]+=arr[i]*sinVal[i];
//		    sum[1]+=arr[i]*cosVal[i];
//		    sum[2]+=arr[i];
//		    sum[3]+=arr[i]*delta;
//		    sum[4]+=arr[i]*delta*delta; 
//			  delta+=0.01;
//		}
//	//	printf("sum=%f %f %f %f %f\r\n",sum[0],sum[1],sum[2],sum[3],sum[4]);
//	 para[0]=0.027730399933600*sum[0]+0.017739746376670*sum[3];
//	 para[1]=0.026762430349807*sum[1]+0.001265957329502*sum[2]-0.027011891810143*sum[4];
//	}
//	else if(flag==0){	
//     flag=1;
//    initAngle=-N*interval/2+interval/2;		
//	  sinVal[0]=sin(initAngle);  cosVal[0]=cos(initAngle);
//		sin_val=sin(interval); cos_val=cos(interval);  
//    for(i=1;i<N;i++)
//		{
//			temp_sin=sinVal[i-1]; 
//			temp_cos=cosVal[i-1];
//			sinVal[i] = temp_sin*cos_val+temp_cos*sin_val;
//			cosVal[i]= temp_cos* cos_val - temp_sin*sin_val; 
//		}
//	}		
//}
void mySmooth(float *a,uint16_t n,uint16_t m,float *b){
	int i;
	float currentVal,lastVal=a[0];
	 b[0]=a[0];
  for(i=1;i<m;i++)
        b[0]+=a[i];
	for(i=1;i<n-m+1;i++){
		  currentVal=a[i];
		  b[i]=b[i-1]+a[i-1+m]-lastVal;
		  lastVal=currentVal;
	}
}
void getDiffVal(float *a, uint16_t n,float *b){
   uint16_t i;
   for(i=0;i<n-1;i++)
     b[i]=a[i+1]-a[i];
//	for(i=1;i<n;i++)
//     b[i-1]=a[i-1]-a[i];
}
void getDiffVal2(float *a, uint16_t n,float *b){
   uint16_t i;
   for(i=0;i<n-1;i++)
     b[i]=a[i+1]-a[i];
	for(i=1;i<n-1;i++)
	b[i]=0.5*(b[i]+b[i-1]);
	
}
void getTwoAve(float *a,uint16_t n,float *b){
   uint16_t i;
   for(i=0;i<n-1;i++)
     b[i]=(a[i+1]+a[i])/2;
//	   for(i=1;i<n;i++)
//     b[i]=(a[i]+a[i-1])/2;
	
}
void getArraySub(float *a, float *b, uint16_t n,float *c){
   uint16_t i;
   for(i=0;i<n; i++)
     c[i]= a[i]-b[i];
}
float getAveArrayProduct(float *a, float *b, uint16_t n){
   double sum=0;
	uint16_t i;
   for(i=0;i<n; i++)
     sum+= a[i]*b[i];
   return sum/n;
}

float getStd(float *a, uint16_t n,float *ave){
   double sum=0;
	uint16_t i;
   for(i=0;i<n; i++){
			sum+= a[i]*a[i];
			ave[0]+=a[i];
  }     
   return sqrt((sum-ave[0]*ave[0]/n)/n);
}
void ridOfSurpriseVal(float *a, float *b, uint16_t n){ //a??????,b??????
		float stdVal,ave;
	  uint16_t i=0;
		getArraySub(a, b, n,b); //?????b?????b=a-b;
		stdVal =getStd(b, n,&ave);
		getArraySub(a, b, n,b); //????,????b
		for(i=0;i<n; i++){
				if(b[i]>3*stdVal||b[i]<-3*stdVal)
				a[i]= b[i];  
    }     
}
float myMean(float *a,uint16_t n){
	int i;
	float tempVal=0;
	for(i=0;i<n;i++)
	  tempVal+=a[i];
	return tempVal/n;
}
//0,1,2
float getRatioFitstOrder(float *inData,float *outData,uint16_t n,uint8_t diffFlag,float *errorVal,uint8_t fitFlag){
    float *diffPtr=outData, *avePtr=inData,*fitPtr;
    float ratioVal,mid1,mid2,mid3,xmean,ymean;
	  uint16_t i;
		getArraySub(inData, outData, n, inData);
	   getDiffVal(outData, n, diffPtr);
	  if(2==diffFlag)
		   getTwoAve(inData, n, avePtr);
	  if((0==diffFlag)||(2==diffFlag)){
      if(fitFlag==0){      
				mid1= getAveArrayProduct(avePtr, diffPtr, n-1);
				mid2= getAveArrayProduct(avePtr, avePtr, n-1); 
			}	
      else{
				xmean=myMean(avePtr,n-1);
				ymean=myMean(diffPtr,n-1);
				mid1=getAveArrayProduct(avePtr, diffPtr, n-1)-(n-1)*xmean*ymean;
				mid2= getAveArrayProduct(avePtr, avePtr, n-1)-(n-1)*xmean*xmean;
			}			
		}
		else{	
       if(fitFlag==0){			
					mid1= getAveArrayProduct(&avePtr[1], diffPtr, n-1);//?
					mid2= getAveArrayProduct(&avePtr[1], &avePtr[1], n-1); //? 				
					avePtr=avePtr+1;
			 }
			 else{
				 xmean=myMean(avePtr+1,n-1);
				ymean=myMean(diffPtr,n-1);
				mid1=getAveArrayProduct(avePtr+1, diffPtr, n-1)-(n-1)*xmean*ymean;
				mid2= getAveArrayProduct(avePtr+1, avePtr+1, n-1)-(n-1)*xmean*xmean;
			}	
		}
    mid3=	getAveArrayProduct(diffPtr, diffPtr, n-1); 				
//		fitPtr=avePtr;
		ratioVal=mid1/mid2;	
    *errorVal=	mid3-ratioVal*mid1;	
//		for(i=0;i<n-1; i++)
//		   fitPtr[i]= ratioVal* avePtr[i];
//		ridOfSurpriseVal(diffPtr, fitPtr, n-1);//????????,??????
//		for(i=0;i<n-1; i++)
//		    avePtr[i]=fitPtr[i]/ ratioVal; //??????
//		mid1= getAveArrayProduct(avePtr, diffPtr, n-1); //????????????????
//		ratioVal=mid1/mid2;
		return ratioVal;
}
float getRatioFitstOrder2(float *inData,float *outData,uint16_t n){
    float *diffPtr=outData, *avePtr=inData,*fitPtr;
    float ratioVal,mid1,mid2;
	  uint16_t i;
		getArraySub(inData, outData, n, inData);
		getTwoAve(inData, n, avePtr);

      getDiffVal2(outData, n, diffPtr);
			mid1= getAveArrayProduct(&avePtr[1], &diffPtr[1], n-2);
			mid2= getAveArrayProduct(&avePtr[1], &avePtr[1], n-2); 
	
		ratioVal=mid1/mid2;
		fitPtr=avePtr;
		for(i=0;i<n-1; i++)
		   fitPtr[i]= ratioVal* avePtr[i];
		ridOfSurpriseVal(diffPtr, fitPtr, n-1);//????????,??????
		for(i=0;i<n-1; i++)
		    avePtr[i]=fitPtr[i]/ ratioVal; //??????
		mid1= getAveArrayProduct(avePtr, diffPtr, n-1); //????????????????
		ratioVal=mid1/mid2;
		return ratioVal;
}