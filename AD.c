#include "STC8G.h"

uint8_t ADC_POWER = 0x80;   //电源
uint8_t ADC_START = 0x40;   //开始转换,转换完成后自动清零
uint8_t ADC_FLAG  = 0;      //转换完成标志位置1,需软件清零
uint8_t ADC_EPWMT = 0;      //使能PWM实时触发ADC
uint8_t ADC_CHS = 0x02;     //选择P32IO口输入

//ADC 11 12 7    0011 1011  1100

uint16_t ADC_value;
void AD_Init(void)
{
    ADCTIM = 0x3f;  //ADC时序控制寄存器
    ADCCFG = 0x2f;  //ADC配置寄存器:数据右对齐,ADC时钟频率为SYSclk/2/16;ADC_RES保存结果的高8位,ADC_RESL,保存结果的低2位
    ADC_CONTR = ADC_POWER | ADC_START | ADC_CHS;//ADC控制寄存器:上电,开始转换,通道
    EADC = 1;       //打开ADC中断开关
}


void ADC_Handler(void)  interrupt 5
{
	//ADC控制寄存器:上电,开始转换,清除中断标志位,不使用PWM触发,通道.  
	ADC_CONTR = ADC_POWER|ADC_START|ADC_FLAG|ADC_EPWMT|ADC_CHS;
	ADC_value = (ADC_RES<<8)|ADC_RESL;
}
