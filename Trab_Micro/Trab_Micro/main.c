/*
* main.c
* Created: 11/26/2026 10:58:00 AM
*  Author: kauanelb e willianads-max*/
//Implementação de um sistema de controle com interface com a porta serial do computador que tem por objetivo acionar um motor DC com velocidade controlada.//Motor CC da bancada, CH5 - 5 e 6, liga em duas saidas PWM do arduino
#define F_CPU 16000000UL
#include <xc.h>

// CONFIGURACAO DO PWM
void PWM_config(){

	TCCR0A = (0<<COM0A0)|(1<<COM0A1)
	|(1<<WGM00)|(1<<WGM01);

	TCCR0B = (0<<WGM02)|(0<<CS02)
	|(0<<CS01)|(1<<CS00);

	OCR0A = 0;

	DDRD |= (1<<DDD6);
}

int main(void){
	PWM_config();
	while(1){
	}
}