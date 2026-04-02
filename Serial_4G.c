//金角大王: 4G模块驱动,2025-03-25
#include "STC8G.h"
#include <stdio.h>
#include <stdarg.h>
#include "string.h"
#include "delay.h"
#include "Serial_4G.h"

uint32_t Sleep_num;		//睡眠时间
uint8_t Serial_Flag = 0;
uint8_t m_4G_Len = 0;
uint8_t m_4G_i = 0;		//游标
unsigned char 	m_4G_Data[255];	//数据区
unsigned char	m_GNGGA[100];	//GPS  这个数组设置255会出现异常?
	
void Serial_4G_Isr(void) interrupt 4
{	
	unsigned char Byte;
	if (RI)				//检测串口1接收中断
	{		
		Byte = SBUF;
		RI = 0;			//清除串口1接收中断请求位	
//************************************************************************	
//判断字符串		
		if(Byte=='+' || Byte=='$')
		{
			memset(m_4G_Data, '\0',sizeof(m_4G_Data));	
			m_4G_i = 0;								
		}
		m_4G_Data[m_4G_i] = Byte;
		m_4G_i++;

//************************************************************************		
		//接收GPS消息
		if(m_4G_Data[1]=='G' && m_4G_Data[2]=='N' && m_4G_Data[3]=='G' && m_4G_Data[4]=='G' && m_4G_Data[5]=='A' && Serial_Flag==108)
		{
			if(Byte==0x0a)
			{
				memset(m_GNGGA, '\0',sizeof(m_GNGGA));
				memcpy(m_GNGGA, m_4G_Data, m_4G_i); 	//保存数据
				m_4G_Len = m_4G_i;
				Serial_Flag=8;
			}				
		}	
//************************************************************************	
		//接收TCP服务器定位周期消息: +*%:10~65535
		if(m_4G_Data[1]=='*' && m_4G_Data[2]=='%' && Serial_Flag==109)
		{		
			if(m_4G_i==7)
			{
				Sleep_num=0;
				Sleep_num = (m_4G_Data[3] << 24) | (m_4G_Data[4] << 16) | (m_4G_Data[5] << 8) | m_4G_Data[6];
				Serial_Flag=9;
			}	
		}
//************************************************************************			
		//上电标识符
		if(m_4G_Data[1]=='N' && m_4G_Data[2]=='I' && m_4G_Data[3]=='T' && m_4G_Data[4]=='Z')
		{	
			Serial_Flag=1;
		}
//************************************************************************			
		//开启TCP服务//+NETOPEN:SUCCESS
		if(m_4G_Data[1]=='N' && m_4G_Data[2]=='E' && m_4G_Data[3]=='T' && m_4G_Data[4]=='O' && m_4G_Data[5]=='P' && m_4G_Data[6]=='E' && m_4G_Data[7]=='N'
			&& m_4G_Data[8]==':' && m_4G_Data[9]=='S' && m_4G_Data[10]=='U'  && m_4G_Data[11]=='C')
		{
			Serial_Flag=2;
		}		
		
//************************************************************************			
		//开启TCP服务//ERROR: 902
		if(m_4G_i>=7)
		{
			if(m_4G_Data[m_4G_i-1] == '2' && m_4G_Data[m_4G_i-2] == '0' && m_4G_Data[m_4G_i-3] == '9' && m_4G_Data[m_4G_i-4] == ' '
				 && m_4G_Data[m_4G_i-5] == ':' && m_4G_Data[m_4G_i-6] == 'R' && m_4G_Data[m_4G_i-7] == 'O')
			{
				Serial_Flag=4;
			}			
		}
//************************************************************************				
		//防止溢出
		if(m_4G_i>=230)
		{
			memset(m_4G_Data, '\0',sizeof(m_4G_Data));	//没找到包头则清空缓冲区
			m_4G_i = 0;									//游标归零
		}		
//************************************************************************	
			
	}
}

void Serial_4G_Init(void)	//115200bps@12.000MHz
{
	SCON = 0x50;		//8位数据,可变波特率
	AUXR |= 0x40;		//定时器时钟1T模式
	AUXR &= 0xFE;		//串口1选择定时器1为波特率发生器
	TMOD &= 0x0F;		//设置定时器模式
	TL1 = 0xE6;			//设置定时初始值
	TH1 = 0xFF;			//设置定时初始值
	ET1 = 0;			//禁止定时器中断
	TR1 = 1;			//定时器1开始计时
	ES = 1;				//使能串口1中断
	
	Serial_Flag=0;
	m_4G_i = 0;	
	memset(m_4G_Data, '\0',sizeof(m_4G_Data));
}

void Serial_TX(unsigned char Byte)
{
    SBUF = Byte;
    while(TI==0);
    TI = 0;
}

//发送AT命令,参数:AT指令;要查询的返回值
void Serial_SendString(char *String)
{
	uint8_t i;

	for(i=0; String[i]!='\0';i++)
	{
		Serial_TX(String[i]);
	}	
	Serial_TX(0x0d);
	Serial_TX(0x0A);	//发送新行
}


unsigned long GetPow(unsigned long x,unsigned char y)
{
	unsigned long t=1;
	while(y--)
	{
		t=t*x;
	}
	return t;
}

void Serial_Num(unsigned long d,unsigned char len)
{
	unsigned char i;
	for(i=0;i<len;i++)
	{
		Serial_TX(d/GetPow(10,len-i-1)%10 + '0');
	}
	Serial_TX("30");
}




