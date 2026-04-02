#include <REG51.H>

void delay_ms(unsigned int x)		//@12.000MHz
{
	unsigned char i, j;

	while(x--)
	{
		i = 16;
		j = 147;
		do
		{
			while (--j);
		} while (--i);
	}

}
