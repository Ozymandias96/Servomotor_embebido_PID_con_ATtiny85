/*
 * SoftwareUART.h
 *
 * Created: 16/12/2021 20:31:40
 *  Author: david
 */ 


#ifndef SOFTWAREUART_H_
#define SOFTWAREUART_H_

#define F_CPU 8000000UL

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h> //Aqui esta para estructuras
#include <string.h>


#define BAUDRATE 9600       //<--------BPS
#define BITPERIOD ((1000000/BAUDRATE)-2)//dont change this
#define HALFBITPERIOD (BITPERIOD/2)//dont change this
#define DISABLE_INTERRUPT 0
#define ENABLE_INTERRUPT 1
#define NO_PIN 10
#define TX_AND_RX 0
#define ONLY_TX 1
#define ONLY_RX 2


uint8_t _pinTx, _pinRx, _modeUART;
uint8_t dataRec, mask;
volatile uint8_t dataRecInt, maskInt, flagRecInt;

void SoftwareUART_Init(uint8_t pinTx, uint8_t pinRx, uint8_t modeUART, uint8_t enIntRec);
void SoftwareUART_Write(char Data);
uint8_t SoftwareUART_Read(void);
void SoftwareUART_Print(char *text);
void SoftwareUART_Println(char *text);
void SoftwareUART_PrintNumber(int32_t n, uint8_t baseN);
void SoftwareUART_PrintNumberln(int32_t n, uint8_t baseN);
uint8_t SoftwareUART_ReadInt(void);



#endif /* SOFTWAREUART_H_ */