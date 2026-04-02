/*
金角大王:QQ584220308 2025-04-01
MCU使用 STC8G1K08A 8个引脚
*/

#include "STC8G.h"
#include "Delay.h"
#include "Serial_4G.h"
#include "AD.h"
#include <stdio.h>
#include <stdarg.h>
#include "string.h"
#include "intrins.h"

//4G
#define ATE0			"ATE0"													//关闭回显
#define APN 			"AT+QICSGP=1,1,\"cmnbiot\",\"\",\"\""					//配置APN
#define NEWOPEN			"AT+NETOPEN"											//开启移动网络
#define NEWOPEN_STOP	"AT+NETCLOSE"											//关闭移动网络

#define URL			"AT+CIPOPEN=1,\"TCP\",\"47.93.190.155\",19730"				//URL和端口
#define TCP_READY	"AT+CIPSEND=1"												//请求输入后,输入消息
#define TCP_SEND	0x1A														//发送数据			
#define TCP_STOP	"AT+CIPCLOSE=1"												//断开TCP

//GPS
#define GPS_ON			"AT+MGPSC=1"												//打开GPS开关
#define GPS_OFF			"AT+MGPSC=0"												//关闭GPS开关
#define GPS_GPSST		"AT+GPSST"													//查询GPS数据
#define GPS_AGNSSGET_DW	"AT+AGNSSGET=pos.asrmicro.com"								//下载星历数据
#define GPS_AGNSSSET	"AT+AGNSSSET"												//星历数据发送至GPS
//4G模块开关
#define SW_4G		P33

uint16_t _delay;
char TX_DATA[255];
char *ID;
uint16_t GPS_OutTime;		//GPS获取失败次数,唤醒时清空
uint8_t GPS_GET;			//GSP是否有效
uint8_t GPS_RECV_Num;		//GPS接收次数,大于10次才上传至服务器,以免卫星数量太少,定位不精准
uint32_t m_num;				//待机计数
uint32_t abcd;

void led(uint8_t x)
{
	if(x==1)P55=0;
	else    P55=1;	
}


void GPS_4G_Init(void)
{
//1. 打开模块3极管开关
	SW_4G=1;
	delay_ms(50);
//*********************************************************************************	
//2.led单闪等待手机卡信号
	Serial_Flag=0;
	_delay = 60;											//等待60秒
	while(Serial_Flag==0 && _delay>0)
	{
		led(1);delay_ms(100);led(0);delay_ms(900);
		_delay--;
	}
	led(0);
//*********************************************************************************	
//3. 打开gps,关闭回显
	Serial_SendString(ATE0);	delay_ms(100);				//关闭回显
	Serial_SendString(GPS_ON);	delay_ms(500);				//打开GPS
	Serial_SendString(GPS_ON);	delay_ms(500);				//打开GPS
//*********************************************************************************	
//4.下载星历文件且发送文件至GPS
	Serial_SendString(GPS_AGNSSGET_DW);	delay_ms(1000);
	Serial_SendString(GPS_AGNSSSET);	delay_ms(500);	
//*********************************************************************************	
//5. led双闪开启数据网络中
	Serial_SendString(APN);				delay_ms(300);		//配置APN
	Serial_Flag=0;											//清空标志位
	Serial_SendString(NEWOPEN);								//开启移动网络(返回SUCCESS或者902都行)
	_delay = 60;											//等待60秒
	while(Serial_Flag==0 && _delay>0)
	{
		led(1);delay_ms(100);led(0);delay_ms(100);
		led(1);delay_ms(100);led(0);delay_ms(700);
		_delay--;
	}
	led(0);
}



//系统待机
void MCU_SLEEP(void)
{
//*********************************
//进入待机模式
	Serial_SendString(TCP_STOP);		delay_ms(100);	//断开TCP连接
	Serial_SendString(NEWOPEN_STOP);	delay_ms(100);	//断开移动网络
	Serial_SendString(GPS_OFF);			delay_ms(100);	//关闭GPS
	
	m_num=0;
	EA=1;		//所有中断不能关闭, 否则无法按键唤醒
	delay_ms(100);
	SW_4G = 0;	//关闭3极管
	while(m_num<Sleep_num)
	{
		m_num+=19;
		_nop_();
		_nop_();
		_nop_();
		_nop_();
		PCON = 0x02; 				//MCU进入掉电模式
		_nop_(); 					//掉电唤醒后立即进入中断函数,然后回到此处!!
		_nop_(); 
		_nop_();
		_nop_();
	}
	if(m_num==65536)				//按键激活闪4下
	{
		led(1);delay_ms(100);led(0);delay_ms(100);led(1);delay_ms(100);led(0);delay_ms(100);
		led(1);delay_ms(100);led(0);delay_ms(100);led(1);delay_ms(100);led(0);delay_ms(100);
	}
//*********************************
//唤醒
	delay_ms(100);	
	P3M0 = 0x08; P3M1 = 0x04;  
	P5M0 = 0x20; P5M1 = 0x00; 
	GPS_OutTime=0;					//定位失败次数默认0
	SW_4G = 0;						//默认关闭3极管
	led(0);							//默认关闭LED
	INTCLKO = 0x10; 				//使能 INT2 下降沿中断
	EA = 1;							//打开所有中断
	WKTCL = 0xfe; 					//设定掉电唤醒时钟约为16秒唤醒一次
	WKTCH = 0x7f|0x80;
	ID = (char code *)0x1ff9; 		//F7 94 C5 DA 0F F7 4B 
//************************************************
	AD_Init();						//检测电压
	Serial_4G_Init();				//波特率115200	
//************************************************
	GPS_4G_Init();					//初始化GPS_4G模块,函数内部打开3极管
}
//P54唤醒中断函数,有按键按下,直接唤醒
void INT2_Isr() interrupt 10 
{ 
	m_num=65536;
} 

void main(void)
{
	uint8_t i,j;
	
	delay_ms(100);	
	P3M0 = 0x08; P3M1 = 0x04;  
	P5M0 = 0x20; P5M1 = 0x00; 
	Sleep_num=10;					//定位周期默认10S
	GPS_OutTime=0;					//定位失败次数默认0
	SW_4G = 0;						//默认关闭3极管
	led(0);							//默认关闭LED
	EA = 1;							//打开所有中断
	INTCLKO = 0x10; 				//使能 INT2 下降沿中断
	WKTCL = 0xfe; 					//设定掉电唤醒时钟约为16秒唤醒一次
	WKTCH = 0x7f|0x80;
	ID = (char code *)0x1ff9; 		//F7 94 C5 DA 0F F7 4B 
//************************************************
	AD_Init();						//检测电压
	Serial_4G_Init();				//波特率115200	
//************************************************
//程序刚启动时串口打印你的设备ID
	Serial_TX(ID[0]);Serial_TX(ID[1]);Serial_TX(ID[2]);Serial_TX(ID[3]);
	Serial_TX(ID[4]);Serial_TX(ID[5]);Serial_TX(ID[6]);delay_ms(100);
	Serial_TX(ID[0]);Serial_TX(ID[1]);Serial_TX(ID[2]);Serial_TX(ID[3]);
	Serial_TX(ID[4]);Serial_TX(ID[5]);Serial_TX(ID[6]);delay_ms(100);
//************************************************
//初始化GPS_4G模块
	GPS_4G_Init();
//*********************************************************************************
	while(1)
	{
//*********************************************************************************
		GPS_GET=0;							//gps获取成功=1
		Serial_Flag=108;					//设置获取gps标志位
		delay_ms(3400);
		led(1);delay_ms(500);led(0);delay_ms(100);
		led(1);delay_ms(100);led(0);delay_ms(100);	
//*********************************************************************************		
		if(Serial_Flag!=8)					//GPS模块可能因为磕碰触摸导致没有接收gps信息,这里我把gps关闭重新打开
		{	
			Serial_SendString(GPS_OFF);		//关闭GPS
			_delay = 10;
			while(_delay--)					//LED快闪10次
			{
				led(1);delay_ms(100);led(0);delay_ms(100);
			}
			Serial_SendString(GPS_ON);		//重新打开GPS
		}
		if(Serial_Flag==8)					//收到GPS消息
		{			
			//收到GPS数据且无效;LED 1长2短
			led(1);delay_ms(100);led(0);delay_ms(100);
			if(m_4G_Len>50)
			{
				//GPS数据有效;LED 1长3短
				led(1);delay_ms(100);led(0);delay_ms(100);
				m_4G_Len=0;					//GPS数据长度清零
				GPS_RECV_Num++;				//GPS数据有效次数
				GPS_OutTime=0;				//GPS超时清零
				if(GPS_RECV_Num>5 || Sleep_num<=180)	//成功获取5次GPS才认定获取成功;或者定位周期小于180秒
				{
					GPS_RECV_Num=0;		
					GPS_GET=1;			
				}
			}
		}
		GPS_OutTime=GPS_OutTime+4;		//GPS超时
//*********************************************************************************		
//GPS获取成功或者超时: 开始组包 GPS|USERID|adc|m_GNGGA
		if(GPS_GET==1 || GPS_OutTime>180)
		{	
			GPS_OutTime=0;				//GPS超时清零
			memset(TX_DATA, '\0',sizeof(TX_DATA));
			TX_DATA[0] = 'G';
			TX_DATA[1] = 'P';
			TX_DATA[2] = 'S';
			TX_DATA[3] = '|';
			//设备ID
			TX_DATA[4] = ID[0];
			TX_DATA[5] = ID[1];
			TX_DATA[6] = ID[2];
			TX_DATA[7] = ID[3];
			TX_DATA[8] = ID[4];
			TX_DATA[9] = ID[5];
			TX_DATA[10] = ID[6];
			TX_DATA[11] = '|';
			//ADC
			TX_DATA[12] = ADC_value>>8;
			TX_DATA[13] = ADC_value;
			TX_DATA[14] = '|';
			//GPS
			i=0;
			j=15;
			while(m_GNGGA[i] != '\0' && j<240)
			{
				TX_DATA[j] = m_GNGGA[i];
				i++;
				j++;
			}
				
//*********************************************************************************		
//组包完成,开始发送TCP消息 (定位周期默认20秒)
			Serial_SendString(NEWOPEN);	 delay_ms(4000);
			Serial_SendString(URL);		 delay_ms(200);
			Serial_SendString(TCP_READY);delay_ms(200);	
			Serial_SendString(TX_DATA);  delay_ms(200);
			Serial_Flag=109;					//设置获取服务器返回定位周期标志位
			Serial_TX(TCP_SEND);
			_delay=3000;						//超时3000毫秒
			while(Serial_Flag==109 && _delay>0)	//等待接收数据,等待获取定位周期,如果获取失败,说明联网异常,上面数据也发送失败
			{
				_delay--;
				delay_ms(1);
			}
			
			if(Serial_Flag==9)						//等待接收定位周期	
			{		
				if(Sleep_num<10 || Sleep_num>65535)	//限制定位周期大小
				{
					Sleep_num=20;
				}	
				
				if(Sleep_num<=180)					//定位周期小于180秒不进入待机
				{
					delay_ms((Sleep_num-10)*1000);	//-10延时会更精准一些,看情况再调整
				}
				else
				{
					MCU_SLEEP();					//定位周期大于180秒进入待机
				}	
			}
			else
			{
				MCU_SLEEP();						//获取定位周期失败,进入待机
			}
				
		}
		
			

				

		
		

	}//while 花括号
}



