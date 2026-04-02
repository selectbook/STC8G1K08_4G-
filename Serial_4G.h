#ifndef __Serial_4G_H
#define __Serial_4G_H

extern uint8_t Serial_Flag;
extern uint32_t Sleep_num;	
extern uint8_t m_4G_Len;
extern	unsigned char	m_GNGGA[];	


void Serial_4G_Init(void);
void Serial_SendString(char *String);
void Serial_TX(unsigned char Byte);

void Serial_Num(unsigned long d,unsigned char len);
#endif
