/*
 * SoftwareUART.c
 *
 * Created: 16/12/2021 20:32:08
 *  Author: david
 */ 
#include "SoftwareUART.h"


void SoftwareUART_Init(uint8_t pinTx, uint8_t pinRx, uint8_t modeUART, uint8_t enIntRec)
{
	_pinTx = pinTx;
	_pinRx = pinRx;
	_modeUART = modeUART;
	
	if ((_modeUART==ONLY_TX) | (_modeUART==TX_AND_RX))
	{
		DDRB |= (1<<_pinTx);
		PORTB |= (1<<_pinTx);
	}
	if ((_modeUART==ONLY_RX) | (_modeUART==TX_AND_RX))
	{
		DDRB &= ~(1<<_pinRx);
		//Se activa el pull-up RX aunque no es necesario cuando RX esta conectado
		MCUCR &= ~(1<<PUD);
		PORTB |= (1<<_pinRx);
		//Se habilita la interrupcion por recepcion
		if (enIntRec)
		{
			cli();
			GIMSK |= (1<<PCIE);
			GIFR &= (1<<PCIF);
			PCMSK |= (1<<_pinRx);
			sei();
		}
	}
	_delay_ms(10);
}


void SoftwareUART_Write(char Data)
{
	if(_modeUART == ONLY_RX) return;
	PORTB &=~(1<<_pinTx);//replace by one for inverted
	_delay_us(BITPERIOD);

	for (char mask=0x01; mask!=0; mask=mask<<1)
	{
		if(Data&mask) PORTB |= (1<<_pinTx);//replace by zero for inverted
		else PORTB &=~(1<<_pinTx);//replace by one for inverted
		_delay_us(BITPERIOD);
	}
	PORTB |= (1<<_pinTx);//replace by zero for inverted
	_delay_us(BITPERIOD);
}

uint8_t SoftwareUART_Read(void)
{
	if(_modeUART == ONLY_TX) return 0;
	dataRec = 0;
	while(PINB & (1<<_pinRx));
	_delay_us(HALFBITPERIOD);
	for(mask=0x01; mask!=0; mask=mask<<1)
	{
		_delay_us(BITPERIOD);
		if(PINB & (1<<_pinRx))dataRec |= mask;//replace by (!SoftWare_Uart_Rx) for inverted
	}
	_delay_us(BITPERIOD);
	_delay_us(HALFBITPERIOD);
	return dataRec;
}

void SoftwareUART_Print(char *text){
	while(*text != '\0'){
		SoftwareUART_Write(*text);
		text++;
	}
}

void SoftwareUART_Println(char *text){
	SoftwareUART_Print(text);
	SoftwareUART_Write('\r');
	SoftwareUART_Write('\n');
}

void SoftwareUART_PrintNumber(int32_t n, uint8_t baseN)
{
	char buf[8 * sizeof(long) + 1]; // Assumes 8-bit chars plus zero byte.
	char *str = &buf[sizeof(buf) - 1];
	*str = '\0';
	
	if (baseN == 0){
		SoftwareUART_Write('0');
		}else{
		//Conserva el signo si la base es 10
		if (n < 0 && baseN == 10) {
			SoftwareUART_Write('-');
			n = -n;
		}
		
		// prevent crash if called with base == 1
		if (baseN < 2) baseN = 10;
		do {
			char c = n % baseN;
			n /= baseN;

			*--str = c < 10 ? c + '0' : c + 'A' - 10;

		} while(n);
		
		while (*str!='\0') {
			SoftwareUART_Write(*str);
			str++;
		}
	}
}

void SoftwareUART_PrintNumberln(int32_t n, uint8_t baseN){
	SoftwareUART_PrintNumber(n, baseN);
	SoftwareUART_Write('\r');
	SoftwareUART_Write('\n');
}

uint8_t SoftwareUART_ReadInt(void){
	if(_modeUART == ONLY_TX) return 0;
	if (flagRecInt)
	{
		flagRecInt = 0;
		return dataRecInt;
	}
	return 0x00;
}

ISR(PCINT0_vect){
	if (~(PINB & (1<<_pinRx)))
	{
		//Solo para probar la recepcion de datos por interrupcion
		//DDRB |= (1<<PB0);
		//PORTB ^= (1<<PB0); //Toogle

		dataRecInt = 0;
		_delay_us(HALFBITPERIOD);
		for(maskInt=0x01; maskInt!=0; maskInt=maskInt<<1)
		{
			_delay_us(BITPERIOD);
			if(PINB & (1<<_pinRx))dataRecInt |= maskInt;//replace by (!SoftWare_Uart_Rx) for inverted
		}
		_delay_us(BITPERIOD);
		_delay_us(BITPERIOD);
		GIFR &= (1<<PCIF);
		flagRecInt = 1;
	}
}