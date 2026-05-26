/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "math.h"
#include "tim.h"
	#include "dac.h"
#include "adc.h"
#include "usart.h"
#include <stdio.h>
#include "sinfit.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for myTask02 */
osThreadId_t myTask02Handle;
const osThreadAttr_t myTask02_attributes = {
  .name = "myTask02",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myTask03 */
osThreadId_t myTask03Handle;
const osThreadAttr_t myTask03_attributes = {
  .name = "myTask03",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myTask04 */
osThreadId_t myTask04Handle;
const osThreadAttr_t myTask04_attributes = {
  .name = "myTask04",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
osThreadId_t dataProcessTaskHandle;
const osThreadAttr_t processTask_attributes = {
  .name = "processingTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
void	dataProcessTask(void *argument);
osThreadId_t changeDACValTaskHandle;
const osThreadAttr_t changeDACValTask_attributes = {
  .name = "changeDACValTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal2,
};
void	changeDACValProcessTask(void *argument);
osThreadId_t measureTaskHandle;
const osThreadAttr_t measureTask_attributes = {
  .name = "measureTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal3,
};
void	measureTask(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);
void StartTask04(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of myTask02 */
  myTask02Handle = osThreadNew(StartTask02, NULL, &myTask02_attributes);

  /* creation of myTask03 */
  myTask03Handle = osThreadNew(StartTask03, NULL, &myTask03_attributes);

  /* creation of myTask04 */
  myTask04Handle = osThreadNew(StartTask04, NULL, &myTask04_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
	  /* add threads, ... */
	
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
	uint32_t temp;
	__HAL_FLASH_PREFETCH_BUFFER_DISABLE();
	for(int i=0;i<640;i++){
	   DACData[i]=2048+round(300.0*sin(2*3.1415926*i*11/640));   //  640个点数包含11个完整正弦周期，幅度放大120倍，将波形中心移到2048    640和 11互质
		  temp=2048+round(0*sin(2*3.1415926*i*11/640+3.14/3));    
		 DACData[i]=(temp<<16)+ DACData[i];                           //高16位通道2DAC2，低16位通道1 DAC1
	}  
   SET_BIT((&hdac)->Instance->CR,DAC_CR_DMAEN1);
   HAL_DMA_Start((&hdac)->DMA_Handle1,(uint32_t)DACData,(uint32_t)&DAC->DHR12RD,640);
	 __HAL_DAC_ENABLE(&hdac, DAC_CHANNEL_2);
   __HAL_DAC_ENABLE(&hdac, DAC_CHANNEL_1); 
	    TIM2->CNT=0;
   __HAL_TIM_ENABLE(&htim2);
	dataProcessTaskHandle = osThreadNew(dataProcessTask, NULL, &processTask_attributes);
	changeDACValTaskHandle = osThreadNew(changeDACValProcessTask, NULL, &changeDACValTask_attributes);
	 	measureTaskHandle = osThreadNew(measureTask, NULL, &changeDACValTask_attributes);
	HAL_UART_Receive_IT(&huart1, usart1RecInfo.rxBuffer, 1);
  /* Infinite loop */
  for(;;)
  {
    osDelay(100);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the myTask02 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the myTask03 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartTask03 */
}

/* USER CODE BEGIN Header_StartTask04 */
/**
* @brief Function implementing the myTask04 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask04 */
void StartTask04(void *argument)
{
  /* USER CODE BEGIN StartTask04 */
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartTask04 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
char buffer[150]={0};
float fitPara[3][3],amp;
uint8_t sendPCFlag=0;
void	changeDACValProcessTask(void *argument){
	  float ang;
	int length;	
	 uint32_t notification_value;
	for(;;){
		   length = snprintf(buffer, sizeof(buffer), "changeDACValProcessTask start\r\n");						
				HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);	
			  xTaskNotifyWait(0, 0xFFFFFFFF, &notification_value, portMAX_DELAY);
		    length = snprintf(buffer, sizeof(buffer), "receive the annoumce\r\n");						
				HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);
        usart1RecInfo.rxComplete=0;		
				for(int i=0;i<3200;i++)
			  fData[i]=(float)ADCShiftData[i];//DAC1的输出值送给ADC1采样的情况下         ADCShiftData[i]是 ADC1（PA3）采样的值，采样的是DAC1(PA4)涡流传感器激励信号
						 
//取中间的640个数计算
				 multi_sin_fit(&fData[1000],640, 2*3.1415926*77/640, fitPara[0]);	//得到DAC1采样的初相位  ADC1采样了385个周期，因为ADC采样速度没有DAC生成速度浚
				 ang=atan2(fitPara[0][0],fitPara[0][1]);
					amp=sqrt(fitPara[0][0]*fitPara[0][0]+fitPara[0][1]*fitPara[0][1]);
		     
				 for(int i=1000;i<1000+640;i++)   //取中间的一段       重构  小板子（ADC1)传感器输出信号  ？？？？  
							 newDAC1[(i-1000)*77%640]=ADCShiftData[i+3200];   //ADCShiftData[i+3200]是ADC2(PA1)采样的值，采样的是小板子（ADC1)传感器输出信号  采样77周期 
				 		
		
		for(int i=0;i<640;i++){
									newDAC2[i]=4096-newDAC1[i*11%640];		 //反向40.0/amp*  变回11个周期  
                  newDAC2[i]*=1.01;			             //因为消除效果不好，DAC2输出信号偏小，所以乘个系数
					}
//				 for(int i=0;i<640;i++){
//						 length = snprintf(buffer, sizeof(buffer), "%d  %d   %d    %d\r\n", i,newDAC2[i],newDAC1[i],ADCShiftData[i+3200]);						
//						 HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);
//				 }
					__HAL_TIM_DISABLE(&htim2);
					HAL_DMA_Abort((&hdac)->DMA_Handle1);
					for(int i=0;i<640;i++){
							 newDAC1[i]=2048+round(300.0*sin(2*3.1415926*i*11/640+ang));  //对齐相位 
							 DACData[i]=((uint32_t)newDAC2[i]<<16)+ newDAC1[i];
					} 
				 SET_BIT((&hdac)->Instance->CR,DAC_CR_DMAEN1);
				 HAL_DMA_Start((&hdac)->DMA_Handle1,(uint32_t)DACData,(uint32_t)&DAC->DHR12RD,640);
				 TIM2->CNT=0;
				 __HAL_TIM_ENABLE(&htim2); 
					
					
						myADCStartSample();                  //ADC采样
					
					for(int i=0;i<640;i++)
					 newADC[i*7%640]=ADCShiftData[i+3200];       //传感器输出OUT1
					
					 for(int i=0;i<640;i++){
						 length = snprintf(buffer, sizeof(buffer), "%d  %d   %d    %d\r\n", i,newADC[i],newDAC2[i],ADCShiftData[i+6400]);	//OUT1,DAC2,OUT3			
						 HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);
				 }
					
		}			
}
void	dataProcessTask(void *argument){
	 int length;	
	 uint32_t notification_value,startTime,endTime;
	float	result,result2;
   myADCStartSample();                  //ADC采样
		for(;;){
			 startTime=HAL_GetTick();
//    HAL_UART_Transmit(&huart1, (uint8_t*)"start\r\n", 8, HAL_MAX_DELAY);			
				xTaskNotifyWait(0, 0xFFFFFFFF, &notification_value, portMAX_DELAY);
			  for(int i=0;i<3200;i++){	
               ADCShiftData[i]=	ADCData[3*i];   //ADC1             激励信号DAC1
               ADCShiftData[i+3200]=	ADCData[3*i+1];	 //ADC2     传感器一级输出OUT1
   					  ADCShiftData[i+6400]=	ADCData[3*i+2];	  //ADC3     抵消放大之后的
					
						 } 
				 myADCStartSample(); 
         result=result+1;		 if(result>=10000) result =0;		
					for(int i=0;i<9600;i++)
										fData[i]=(float)ADCShiftData[i]-2048.0;	 
				 if(sendPCFlag==2){					     
//					     startTime=HAL_GetTick();
//					     for(int i=0;i<10000000;i++)
//					          fData[1]=fData[0]*fData[2];
//               		HAL_UART_Transmit(&huart1, (uint8_t*)"send\r\n", 8, HAL_MAX_DELAY);	 
								//DAC1的输出值送给ADC1采样的情况下 	
//                HAL_UART_Transmit(&huart1, (uint8_t*)"middle\r\n", 8, HAL_MAX_DELAY);						 
								 multi_sin_fit(fData,3200, 2*3.1415926*385/3200, fitPara[0]);	    //DAC1
								 multi_sin_fit(&fData[6400],3200, 2*3.1415926*385/3200, fitPara[1]);   //重构抵消放大后的   ADCShiftData[6400]之后采样的是ADC3，是抵消放大之后的
//					       endTime=HAL_GetTick();
//               	length = snprintf(buffer, sizeof(buffer), "%f     %ld\r\n",result, endTime-startTime);						
//							 HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);					 
//								 result=fitPara[0][0]*fitPara[0][0]+fitPara[0][1]*fitPara[0][1];	

					         result=fitPara[0][0]*fitPara[1][0]+fitPara[0][1]*fitPara[1][1];      //ac+bd
//                   result2=fitPara[0][0]*fitPara[1][1]-fitPara[0][1]*fitPara[1][0];     //ad-bc
//					 
//					 	 length = snprintf(buffer, sizeof(buffer), "%f   %f\r\n", result,result2);						
//						 HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);
								   HAL_UART_Transmit(&huart1, (uint8_t*)&result, 4, HAL_MAX_DELAY);
					 
					 
					       
					}//				 osDelay(100);	
				  else if(sendPCFlag==3){
					 HAL_UART_Transmit(&huart1, (uint8_t*)fData, 400, HAL_MAX_DELAY);
				 }
				  else if(sendPCFlag==4){
						 multi_sin_fit(&fData[1000],640, 2*3.1415926*77/640, fitPara[0]);	    //DAC1
								 multi_sin_fit(&fData[6400+1000],640, 2*3.1415926*77/640, fitPara[1]);   //重构抵消放大后的
//						 result=fitPara[0][0]*fitPara[0][0]+fitPara[0][1]*fitPara[0][1];	
					         result=fitPara[0][0]*fitPara[1][0]+fitPara[0][1]*fitPara[1][1];
								   HAL_UART_Transmit(&huart1, (uint8_t*)&result, 4, HAL_MAX_DELAY);
					}
					
				 
             					 
			}
	}
void	measureTask(void *argument){
	int length;
  
	 uint32_t notification_value;
	float x=0;
	for(;;){

			  xTaskNotifyWait(0, 0xFFFFFFFF, &notification_value, portMAX_DELAY);
		    if(sendPCFlag==0){
					if(notification_value==0xaa)
					   sendPCFlag=2;
					else if(notification_value==0xbb)
						sendPCFlag=3;
						else if(notification_value==0xcc)
						sendPCFlag=4;
				}				
		    else sendPCFlag=0;
		    usart1RecInfo.rxComplete=0;
//		    length = snprintf(buffer, sizeof(buffer), "start measure\r\n");						
//				HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);
//		
//		for(int j =0;j<100;j++)
//		{
//		    for(int i=0;i<6400;i++)
//							 fData[i]=(float)ADCShiftData[i]-2048.0;//DAC1的输出值送给ADC1采样的情况下 
//        x=0;
////        for(int i=0;i<640;i++)	
////			{
////		          x+=fData[i]*fData[i+1000]/640;
////			}
//			 multi_sin_fit(fData,3200, 2*3.1415926*385/3200, fitPara[0]);	
//			 multi_sin_fit(&fData[3200],3200, 2*3.1415926*385/3200, fitPara[1]);	
////		    length = snprintf(buffer, sizeof(buffer), "%d %f\r\n",j,x);		
////        length = snprintf(buffer, sizeof(buffer), "%d %f\r\n",j,fitPara[0][0]*fitPara[1][0]+fitPara[0][1]*fitPara[1][1]);			
////				HAL_UART_Transmit(&huart1, (uint8_t*)buffer, length, HAL_MAX_DELAY);
//			 result=fitPara[0][0]*fitPara[1][0]+fitPara[0][1]*fitPara[1][1];
//			 HAL_UART_Transmit(&huart1, (uint8_t*)&result, 4, HAL_MAX_DELAY);
//		    osDelay(20);	
//	}
}
}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc){
       
        __HAL_TIM_DISABLE(&htim3);
       __HAL_ADC_DISABLE(&hadc1);
        __HAL_ADC_DISABLE(&hadc2);
        __HAL_ADC_DISABLE(&hadc3);
//      if(osMutexWait(usartBusyHandle,osWaitForever)==osOK){
//			   HAL_UART_Transmit(&huart1, (uint8_t *)"int callback\r\n  ",15, 100);
//			osMutexRelease(usartBusyHandle);
//			}	
       BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    
//    // 1. 等待数据处理完成（超时保护避免死锁）
//    if (xSemaphoreTakeFromISR(xProcessDoneSemHandle, &xHigherPriorityTaskWoken) == pdTRUE) {//不等待，但是会释放xProcessDoneSemHandle
//        // 2. 拷贝数据到处理缓冲区（需缓存一致性操作）
////        SCB_CleanInvalidateDCache();  // 如果启用Cache
//       for(int i=0;i<currentADCInfo->samplePointNum;i++){
//						   currentADCInfo->shiftPtr[i]=currentADCInfo->dataPtr[i*3];
//						   currentADCInfo->shiftPtr[i+currentADCInfo->samplePointNum]=currentADCInfo->dataPtr[i*3+1];
//						   currentADCInfo->shiftPtr[i+currentADCInfo->samplePointNum*2]=currentADCInfo->dataPtr[i*3+2];	
//			 }				 
//        // 3. 通知任务数据就绪
//        xSemaphoreGiveFromISR(xDataReadySemHandle, &xHigherPriorityTaskWoken);           
//    }
//		else{
			 //释放信号量，让某个task去转移数据
//			 xSemaphoreGiveFromISR(xDataShiftSemHandle, &xHigherPriorityTaskWoken); 
//        xTaskNotifyGive(dataProcessingHandle);
				xTaskNotifyFromISR(dataProcessTaskHandle,  0xAA,  eSetValueWithOverwrite, &xHigherPriorityTaskWoken);
//				xTaskNotifyFromISR(dataProcessingHandle);
//       HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_SET);			 
//		}
    
    // 必要时触发上下文切换
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);			 

 }
/* USER CODE END Application */

