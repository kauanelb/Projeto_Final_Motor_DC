#define F_CPU 16000000UL      // Clock de 16 MHz usado no cálculo dos atrasos.

#include <avr/io.h>          // Registradores e bits do ATmega328P.
#include <avr/interrupt.h>   // Funções e macros de interrupção, reservadas para a leitura do sensor.
#include <util/delay.h>      // Função _delay_ms().
#include <stdlib.h>          // Funções de conversão de texto, como atoi().
#include <string.h>          // Funções para comparar e manipular texto, como strcmp().
#include <stdio.h>           // Funções de formatação de texto, como snprintf().
#include <stdint.h>          // Tipos de tamanho definido, como uint16_t.


int main(void) {
	
	DDRD |= (1 << PD6);       // D6 (OC0A) como saída do Timer0.
	DDRB |= (1 << PB3);       // D11 (OC2A) como saída do Timer2.

	// Timer0 em Fast PWM de 8 bits, com saída não invertida no D6.
	TCCR0A = (1 << COM0A1) | (1 << WGM01) | (1 << WGM00);
	TCCR0B = (1 << CS01) | (1 << CS00);  // Inicia o Timer0 com prescaler de 64.

	// Timer2 em Fast PWM de 8 bits, com saída não invertida no D11.
	TCCR2A = (1 << COM2A1) | (1 << WGM21) | (1 << WGM20);
	TCCR2B = (1 << CS22);                // Inicia o Timer2 com prescaler de 64.

	OCR0A = 0;  // Começa a rampa no menor valor do PWM do D6.
	OCR2A = 0;  // Mantém o D11 com pulsos estreitos, sem participar da rampa.

	// A cada 10 ms, aumenta um passo na largura do pulso do D6.
	for (int i = 0; i <= 255; i++) {
		OCR0A = i;       // Atualiza a razão cíclica do D6.
		_delay_ms(10);   // O Timer0 continua gerando o PWM durante a espera.
	}

	while (1) {
		// OCR0A permanece em 255, deixando o D6 em nível alto contínuo.
	}
} // Fim do main.

// Configuração da UART a 9600 baud, com 8 bits, sem paridade e 1 bit de parada.
// A função está disponível para ser chamada pelo main quando a serial for usada.

void UART_init(void) {
	uint16_t ubrr = 103;  // Divisor para 16 MHz e U2X0 = 0 (modo normal).

	UBRR0H = ubrr >> 8;   // Grava a parte alta do divisor. Para 103, vale 0.
	UBRR0L = ubrr;        // Grava a parte baixa do divisor. Para 103, vale 103.

	UCSR0B = (1 << RXEN0) | (1 << TXEN0);    // Habilita RX no D0 e TX no D1.
	UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);  // Seleciona o formato 8N1.
}