#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "menu.h"
#include "Timer.h"
#include "Key.h"
#include "LED.h"

/**
  * 坐标轴定义：
  * 左上角为(0, 0)点
  * 横向向右为X轴，取值范围：0~127
  * 纵向向下为Y轴，取值范围：0~63
  * 
  *       0             X轴           127 
  *      .------------------------------->
  *    0 |
  *      |
  *      |
  *      |
  *  Y轴 |
  *      |
  *      |
  *      |
  *   63 |
  *      v
  * 
  */

int main(void)
{
	/*OLED初始化*/
	OLED_Init();
	Peripheral_Init();
	int clkflag1;
	
	extern int press_time;
	extern uint8_t Key_Num;
	
	Timer_Init();
	while (1)
	{
		
//		OLED_ShowNum(64, 0, press_time, 4, OLED_6X8);
//		OLED_ShowNum(64, 8, Key_Num, 1, OLED_6X8);
//		OLED_Update();
		clkflag1 = First_Page_Clock();
		if(clkflag1 == 1)  //主页模式选择
		{
			Menu();
		}
		else if(clkflag1 == 2)
		{
			SettingPage();
		}
	}
}

void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
	{
		Key_Tick();
		Key3_Tick();
		StopWatch_Tick();
		LED_SOS();
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
	}
}
