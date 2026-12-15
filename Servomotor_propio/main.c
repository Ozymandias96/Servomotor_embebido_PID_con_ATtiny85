/*
 * Servomotor_propio.c
 *
 * Created: 15/12/2021 16:10:12
 * Author : david
 */ 

/*
SELFPRGEN = [ ]
RSTDISBL = [ ]
DWEN = [ ]
SPIEN = [X]
WDTON = [ ]
EESAVE = [ ]
BODLEVEL = 1V8
CKDIV8 = [ ]
CKOUT = [ ]
SUT_CKSEL = INTRCOSC_8MHZ_6CK_14CK_64MS

EXTENDED = 0xFF (valid)
HIGH = 0xDE (valid)
LOW = 0xE2 (valid)
*/

#define F_CPU 8000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include "SoftwareUART.h"

#define CHANNEL_3 3 //PB3

#define MOTOR_RIGTH OCR0A
#define MOTOR_LEFT OCR0B


void ConfiguracionPines(void);
uint16_t ReadADC(uint8_t channel);
void Timer1CTC_Int(void);

uint8_t cmd=0;
volatile uint32_t millis = 0;
uint32_t prevMillis, actualMillis;
float elapsedTime;
uint16_t sensorValue = 0, ajustePot=0;        // value read from the pot
float inputAngle, setPoint = 90.0;
float pid, error, previous_error;
int16_t pwmLeft, pwmRight;
float pid_p=0.0;
float pid_i=0.0;
float pid_d=0.0;
/////////////////PID CONSTANTS/////////////////
float kp=13.0;
float ki=0.5;
float kd=0.4;
///////////////////////////////////////////////

//NOTA: Se esta trabajando con ADC max = 1023
int main(void)
{
	ConfiguracionPines();
	SoftwareUART_Init(NO_PIN, PINB4, ONLY_RX, ENABLE_INTERRUPT);
	Timer1CTC_Int();
	//SoftwareUART_Println("Sistema Inicializado !");
	actualMillis = millis;
	while (1)
	{
		//ajustePot = ReadADC(CHANNEL_2);
		//setPoint = (float)ajustePot*0.175953;
		cmd = SoftwareUART_ReadInt();
		if ((cmd>0) & (cmd<182)) //El dato recibido debe ser mayor de 0 y menor de 182
		{
			cmd-=1;
			setPoint = (float)cmd;
		}else if(cmd == 200){
			PORTB ^= (1<<PB2);
		}
		
		sensorValue = ReadADC(CHANNEL_3);
		inputAngle = (float)sensorValue*0.175953;

		error = inputAngle - setPoint;
		
		pid_p = kp*error;
		
		pid_i += ki*error;
		if (pid_i > 255.0)
		{
			pid_i = 255.0;
		}else if (pid_i < -255.0)
		{
			pid_i = -255.0;
		}
		 
		prevMillis = actualMillis;
		actualMillis = millis;
		elapsedTime = (float)(actualMillis - prevMillis) / 1000.0;
		
		pid_d = kd*((error - previous_error)/elapsedTime);

		/*The final PID values is the sum of each of this 3 parts*/
		pid = pid_p + pid_i + pid_d;

		if(pid < -255.0)
		{
			pid = -255.0;
		}
		if(pid > 255.0)
		{
			pid = 255.0;
		}

		pwmLeft = (int16_t)pid;
		pwmRight = -1*(int16_t)pid;

		//Right
		if(pwmRight < 0)
		{
			pwmRight= 0;
		}
		if(pwmRight > 255)
		{
			pwmRight=255;
		}
		//Left
		if(pwmLeft < 0)
		{
			pwmLeft= 0;
		}
		if(pwmLeft > 255)
		{
			pwmLeft=255;
		}

		if(pid < 0.0)
		{
			MOTOR_RIGTH = (uint8_t)pwmRight;
			MOTOR_LEFT = 0;
		}else{
			MOTOR_RIGTH = 0;
			MOTOR_LEFT = (uint8_t)pwmLeft;
		}
		
		previous_error = error;
		_delay_ms(5);
	}
}


void ConfiguracionPines(void){
	DDRB |= (1<<DDB0) | (1<<DDB1) | (1<<DDB2); //PB0 y PB1 como salida
	
	//Configuracion del timer 0 para PWM fase correcta
	TCCR0A = (1<<COM0A1)|(1<<COM0B1)|(1<<WGM00);//PWM por el pin OC0A y OC0B no invertido, modo fase correcta
	TCCR0B = (1<<CS00);	//Prescaler de 1, Fpwm"hz"=Fcpu"hz"/(prescaler*510)

	MOTOR_RIGTH = 0;
	MOTOR_LEFT = 0;
}


uint16_t ReadADC(uint8_t channel){
	//DIDR0 = 0B00111100;
	ADMUX = 0;
	ADMUX |= channel; //Solo configura el canal
	//Los calculos se hicieron en base a 8Mhz y prescaler 64
	ADCSRA = 0;
	ADCSRA |= (1<<ADEN) | (1<<ADPS2) | (1<<ADPS1);
	ADCSRB = 0;
	//ADCSRA &= ~(1<<ADIF);
	ADCSRA |= (1<<ADSC);
	while((ADCSRA & (1<<ADIF)) == 0);
	ADCSRA &= ~(1<<ADIF);
	return ADC;
}

/********Temporizacion por comparacion e interrupcion*******/
void Timer1CTC_Int(void){
	cli();
	TCCR1 = (1<<CTC1)|(1<<CS12)|(1<<CS11); //Clear timer, Preescaler CK/32
	TIMSK = (1<<OCIE1A); //Timer/Counter1 Output Compare Interrupt Enable
	OCR1A = 124; //Se setea el tiempo: OCR1x = (Tdeseado"us"*(F"mhz"/(2*prescaler)) - 1)
	TCNT1 = 0;
	sei();
}

ISR(TIMER1_COMPA_vect){
	millis++;
}
