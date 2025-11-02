#include "stm32f10x.h"
#include "stm32f10x_rcc.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_usart.h"
#include <stdio.h>
#define LM75_ADDR 0x90 // LM75 address
/* LM75 register */
#define LM75_REG_TEMP 0x00 // Temperature

GPIO_InitTypeDef GPIO_InitStructure;
TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
TIM_OCInitTypeDef TIM_OCInitStructure;
NVIC_InitTypeDef NVIC_InitStructure;
ADC_InitTypeDef ADC_InitStructure;
USART_InitTypeDef USART_InitStructure;
I2C_InitTypeDef I2C_InitStructure;
EXTI_InitTypeDef EXTI_InitStructure;


void GPIO_Config(void);  		// those functions defined
void ADC_Config(void);
void TIM2_Config(void);
void USART_Config(void);
void UART_Transmit(char *string); 
void I2C_Config(void);
float LM75_Temperature(void);	
void ON_OFF_System(void);      // at the bottom part								
void EXTI_Config(void);														

float digi;  // Value of potantiometer
float b1;		//Value of Remapped potentiometer
int time=0;



char alldata[20];
int transmitData=0;
double y = 0;
uint16_t data=0;
uint16_t dataBuffer[];
float ref=0;
int state=0;
float fark=0;
int pwm=0;
float os=0;
float temperature=0;
int toggle = 0;

void USART1_IRQHandler(void){
	char data;
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET) // UART data receive
	{	
		USART_ClearITPendingBit(USART1, USART_IT_RXNE); // Clear interrupt flag
	}
}

void EXTI3_IRQHandler(void)    // External handler function
{
	if(EXTI_GetITStatus(EXTI_Line3)!=RESET)
	{
		for(int time; time < 1;) {}  // Waiting for the button to complete debouncing
	if(!GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_3)) // Checking if the button's state is zero
	{
		toggle=!toggle;
	}
	if(GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_3)) {}
	EXTI_ClearITPendingBit(EXTI_Line3);	
 }
	
		
}


void TIM2_IRQHandler(void) {
	time++;	// time counter for timer interrupt
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
	{
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update); // Clear interrupt flag
	}
	if(TIM_GetITStatus(TIM2, TIM_IT_CC1) == SET)
	{
		TIM_ClearITPendingBit(TIM2, TIM_IT_CC1); // Clear interrupt flag
	}
}



int main(void){
	
GPIO_Config();  		
TIM2_Config();
ADC_Config();
USART_Config();
I2C_Config();	
LM75_Temperature();
ON_OFF_System();
EXTI_Config();

	while(1){
			
			ON_OFF_System();	
			digi=ADC_GetConversionValue(ADC1);	// Reading Potentiometer value Analog to Digital

			
			if (toggle==1)
			{
				if(b1>=0 && b1<40)  //if the potentiometer value is between 20-40, it will switch to state 1.
			{
				state=1;

			}
			else if(b1>=40 && b1<65)  //if the potentiometer value is between 40-65, it will switch to state 2.
			{
			state=2;
			GPIO_ResetBits(GPIOA,GPIO_Pin_5);
			GPIO_ResetBits(GPIOA,GPIO_Pin_1);
			GPIO_ResetBits(GPIOA,GPIO_Pin_2);
			GPIO_ResetBits(GPIOA,GPIO_Pin_3);
			}
			else if(b1>=65 && b1<=100)   //if the potentiometer value is between 65-100, it will switch to state 3.
			{
				state=3;
				GPIO_ResetBits(GPIOA,GPIO_Pin_6);
				GPIO_ResetBits(GPIOA,GPIO_Pin_1);
				GPIO_ResetBits(GPIOA,GPIO_Pin_2);
				GPIO_ResetBits(GPIOA,GPIO_Pin_3);
			}
			b1= (digi/4090)*100;	// Remapping of Potentiometer Value: 0-4050 to 0-100
			toggle = 0;
			}
				
		
		if(time==10)	// -> 0.1 sec
		{
			//Sending Data to PC via USART for every 0.1 second
			temperature=LM75_Temperature();
			
			sprintf(alldata,"%0.2f\r\n",(temperature));
			UART_Transmit(alldata);
			time=0;
		}
		
		temperature=LM75_Temperature();
		
		switch(state){
			
			case 1:
				ref=35;
				fark=ref-temperature;  // difference between reference and sensor's temperature value
				GPIO_ResetBits(GPIOA,GPIO_Pin_6);
				GPIO_ResetBits(GPIOA,GPIO_Pin_7);
				GPIO_SetBits(GPIOA,GPIO_Pin_5);  //GREEN LED ON for state 1 (ref=35)
									
				break;
			
			
			
			
			case 2:
				
				ref=40;
				fark=ref-temperature;      
				GPIO_ResetBits(GPIOA,GPIO_Pin_7);
				GPIO_ResetBits(GPIOA,GPIO_Pin_5);
				GPIO_SetBits(GPIOA,GPIO_Pin_6); //YELLOW LED ON for state 2 (ref=40)
						
				
			
				break;
				
			case 3:
				
				ref=45;
				fark=ref-temperature;
				GPIO_ResetBits(GPIOA,GPIO_Pin_5);
				GPIO_ResetBits(GPIOA,GPIO_Pin_6);
				GPIO_SetBits(GPIOA,GPIO_Pin_7);    //RED LED ON for state 3 (ref=45)
				
				
				break;
				
			
			default:
				//pwm=35999/2;
				//TIM_OCInitStructure.TIM_Pulse = pwm;
				//TIM_OC1Init(TIM2, &TIM_OCInitStructure);
				GPIO_ResetBits(GPIOA,GPIO_Pin_1);
				GPIO_ResetBits(GPIOA,GPIO_Pin_2);
				GPIO_ResetBits(GPIOA,GPIO_Pin_3);
				GPIO_ResetBits(GPIOA,GPIO_Pin_5);
				GPIO_ResetBits(GPIOA,GPIO_Pin_6);
				GPIO_ResetBits(GPIOA,GPIO_Pin_7);
				
				break;
							
		}
			
	}
}	

void GPIO_Config(void)
{	
	

	// Enabling clock for PortA, PortB, ADC1, I2C and Timer 
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1 |  RCC_APB2Periph_USART1 | RCC_APB2Periph_AFIO, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
	// Configuring A1 as output for LEDS; 
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 ;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
		// Configuring A1 as output for LEDS; 
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// Configuring PA3 as input for Button 
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// Configuring PA4 as input for Potentiometer
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	// Configure pins (SDA, SCL)
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	// Configue UART RX
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	// Configue UART TX
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	 }

void TIM2_Config(void)
{
	// Configuring timer interrupt 
TIM_ITConfig(TIM2, TIM_IT_Update | TIM_IT_CC1, ENABLE);
TIM_TimeBaseStructure.TIM_Period = 35999;		  
TIM_TimeBaseStructure.TIM_Prescaler = 19; 				// frequency = 100Hz 
TIM_TimeBaseStructure.TIM_ClockDivision = 0;
TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);	
TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
TIM_Cmd(TIM2, ENABLE);
	
TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 
TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High; 
TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
TIM_OCInitStructure.TIM_Pulse = 0;
TIM_OC1Init(TIM2, &TIM_OCInitStructure);

TIM_Cmd(TIM2, ENABLE);


// Configuring nested vector interrupt controller for timer interrupt
NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
NVIC_Init(&NVIC_InitStructure);
}

void EXTI_Config(void)
{
// Configuring external interrupt
	GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource3); 
	EXTI_DeInit();
	EXTI_InitStructure.EXTI_Line = EXTI_Line3;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
	EXTI_Init(&EXTI_InitStructure);
	
	// Configuring nested vector interrupt controller for external interrupt 4
	NVIC_InitStructure.NVIC_IRQChannel = EXTI3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	

	
	}

void ADC_Config(void)
{
		// Set ADC clock 
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);
	// Configuring ADC 
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfChannel=1;
	ADC_Init(ADC1,&ADC_InitStructure);
	ADC_RegularChannelConfig(ADC1,ADC_Channel_4,1,ADC_SampleTime_7Cycles5);
	ADC_Cmd(ADC1,ENABLE);
	
	ADC_ResetCalibration(ADC1);
	while(ADC_GetResetCalibrationStatus(ADC1));
	ADC_StartCalibration(ADC1);
	while(ADC_GetCalibrationStatus(ADC1));
	
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);
	}


void I2C_Config(void){
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
	// Init I2C
	// Configure pins (SDA, SCL)
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	
 
 I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
 I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
 I2C_InitStructure.I2C_OwnAddress1 = 0x00;
 I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
 I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
 I2C_InitStructure.I2C_ClockSpeed = 100000;
 I2C_Init(I2C1, &I2C_InitStructure);
 I2C_Cmd(I2C1, ENABLE);
 while (I2C_GetFlagStatus(I2C1,I2C_FLAG_BUSY)); // Wait until I2C free
}

//read the data from temperature register
uint16_t lm75a_rx(void){
 uint16_t value;
 // Enable I2C acknowledgment

 I2C_AcknowledgeConfig(I2C1,ENABLE);
I2C_GenerateSTART(I2C1,ENABLE);
 // Wait for EV5
while (!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_MODE_SELECT));
	

 // Send slave address
I2C_Send7bitAddress(I2C1,LM75_ADDR,I2C_Direction_Transmitter);
 // Wait for EV6

while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
	

 // Send register address
I2C_SendData(I2C1,LM75_REG_TEMP);
 // Wait for EV8
while (!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_TRANSMITTED));
	

 // Send repeated START condition
I2C_GenerateSTART(I2C1,ENABLE);
 // Wait for EV5
while (!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_MODE_SELECT));
	

 // Send slave address for READ
I2C_Send7bitAddress(I2C1,LM75_ADDR,I2C_Direction_Receiver);
 // Wait for EV6
while (!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED));

 // Wait for EV7
while (!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_RECEIVED));
 // Receive high byte
value = (I2C_ReceiveData(I2C1) << 8);
 // Disable I2C acknowledgment
I2C_AcknowledgeConfig(I2C1,DISABLE);
 // Send STOP condition
I2C_GenerateSTOP(I2C1,ENABLE);
 // Wait for EV7
while (!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_RECEIVED));
 // Receive low byte
value |= I2C_ReceiveData(I2C1);
 return value;
}
//float temperature value
float LM75_Temperature(void) {
 //shift 7 bits to eliminate undefined bits on temperature register
uint16_t raw = lm75a_rx() >> 6;
return raw /4.0;
}

void UART_Transmit(char *string)
{
	while(*string)
	{
		while(!(USART1->SR & 0x00000040));
		USART_SendData(USART1,*string);
		*string++;
	}
}

void USART_Config(void){
	// USART settings
	USART_InitStructure.USART_BaudRate = 9600;
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;
	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	USART_InitStructure.USART_Parity = USART_Parity_No;
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
	USART_Init(USART1, &USART_InitStructure);
	// Enable data receive interrupt & USART1
	USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
	USART_Cmd(USART1, ENABLE);
	
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
}

void ON_OFF_System(void)
{
		 if(fark<=0 || temperature>=ref-2)  // for accuracy purposes, i have determined "ref-2 value" for cutting off the current
				{																	//it will cut off the current if the difference between reference and the sensor value is negative
				pwm=35999;
				TIM_OCInitStructure.TIM_Pulse = pwm;
				TIM_OC1Init(TIM2, &TIM_OCInitStructure);
				os=-fark/ref;
					
				if(temperature==ref-1 || temperature==ref-2)  
				{os=fark/ref;}
					if(os<=0.02) //Overshoot is below %2
					{
					GPIO_ResetBits(GPIOA,GPIO_Pin_2);
					GPIO_ResetBits(GPIOA,GPIO_Pin_3);
					GPIO_SetBits(GPIOA,GPIO_Pin_1); // GREEN LED ON
					}
					
					if(os>0.02 && os<0.1)  //Overshoot is between %2 and %10
					{
					GPIO_ResetBits(GPIOA,GPIO_Pin_1);
					GPIO_ResetBits(GPIOA,GPIO_Pin_3);
					GPIO_SetBits(GPIOA,GPIO_Pin_2); // YELLOW LED ON
					}
					if(os>=0.1)			//Overshoot is above %10
					{
					GPIO_ResetBits(GPIOA,GPIO_Pin_1);
					GPIO_ResetBits(GPIOA,GPIO_Pin_2);
					GPIO_SetBits(GPIOA,GPIO_Pin_3); // RED LED ON
					}
					
				
				}
				
				else if(fark>0)
				{
				pwm=0;
				TIM_OCInitStructure.TIM_Pulse = pwm;
				TIM_OC1Init(TIM2, &TIM_OCInitStructure);
				os=fark/ref;
					if(os<=0.02)  //Overshoot is below %2
					{
					GPIO_ResetBits(GPIOA,GPIO_Pin_2);
					GPIO_ResetBits(GPIOA,GPIO_Pin_3);
					GPIO_SetBits(GPIOA,GPIO_Pin_1);   // GREEN LED ON
					}
					
					if(os>0.02 && os< 0.1)  //Overshoot is between %2 and %10
					{
					GPIO_ResetBits(GPIOA,GPIO_Pin_1);
					GPIO_ResetBits(GPIOA,GPIO_Pin_3);
					GPIO_SetBits(GPIOA,GPIO_Pin_2); // YELLOW LED ON
					}
					if(os>=0.1)    //Overshoot is above %10
					{
					GPIO_ResetBits(GPIOA,GPIO_Pin_1);
					GPIO_ResetBits(GPIOA,GPIO_Pin_2);
					GPIO_SetBits(GPIOA,GPIO_Pin_3); // RED LED ON
					}
				
				}
}

