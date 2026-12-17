#define F_CPU 16000000UL

#include <xc.h>             
#include <stdint.h>
#include <avr/interrupt.h>

// Tamanho do buffer de recepcao (maximo de 19 caracteres + 1 para o '\0')
#define RX_BUFFER_SIZE 20

// Recepcao da UART
volatile char gMensagem[RX_BUFFER_SIZE]; // Vetor onde o texto recebido é montado
volatile uint8_t gContadorRecepcao = 0;  // Posição atual de escrita no vetor
volatile uint8_t gMensagemPronta = 0;    // 1 = chegou uma linha completa (terminada em \n)

//Sensor
volatile uint16_t gContadorPulsos = 0;
volatile uint32_t gRPM = 0;

// Variáveis PWM
volatile uint8_t gCicloPWM = 0;
volatile uint8_t gCicloPWMAlvo = 0;
volatile uint8_t gEnviaRelatorio = 0;

// CONFIGURACAO DA UART

void UART_config(){

	UCSR0A = (0<<U2X0);  //Registrador de controle e status A da UART, habilita para trabalhar em modo normal

	UCSR0B = (1<<RXEN0)|(1<<TXEN0)|(1<<RXCIE0);

	UCSR0C = (0<<UMSEL01)|(0<<UMSEL00)
	|(0<<UPM01)|(0<<UPM00)|(0<<USBS0)
	|(1<<UCSZ01)|(1<<UCSZ00);

	UBRR0 = 103;
}


// CONFIGURACAO DO PWM

void PWM_config(){

	TCCR0A = (0<<COM0A0)|(1<<COM0A1)
	|(1<<WGM00)|(1<<WGM01);

	TCCR0B = (0<<WGM02)|(0<<CS02)
	|(0<<CS01)|(1<<CS00);

	OCR0A = 0;

	DDRD |= (1<<DDD6);
}


// DEFINIR PERCENTUAL DO PWM

void PWM_setDuty(uint8_t percentual){

	if(percentual == 0){
		OCR0A = 0;
	}
	else if(percentual >= 100){
		OCR0A = 255;
	}
	else{
		OCR0A = (uint8_t)((percentual * 255) / 100);
	}
}


// CONFIGURACAO DO SENSOR

void Sensor_config(){

	DDRD &= ~(1<<DDD2);

	EICRA = (1<<ISC01)|(0<<ISC00);

	EIFR = (1<<INTF0);

	EIMSK |= (1<<INT0);
}


// CONFIGURACAO DO TIMER1

void Timer1_config(){

	TCCR1A = 0;

	TCCR1B = (1<<WGM12);

	TCCR1B |= (1<<CS12)|(1<<CS10);

	TCNT1 = 0;

	OCR1A = 15624;

	TIMSK1 |= (1<<OCIE1A);
}


// ENVIAR UM BYTE PELA UART

void UART_send_byte(uint8_t byte){

	while((UCSR0A & (1<<UDRE0)) == 0);
	UDR0 = byte;
}


// ENVIAR UMA STRING PELA UART

void UART_send_string(const char *texto){

	const char *ponteiroMensagem = texto;

	while(*ponteiroMensagem != 0){

		UART_send_byte(*ponteiroMensagem);

		ponteiroMensagem++;
	}
}


// ENVIAR NUMERO PELA UART

void UART_send_number(uint32_t numero){

	char bufferNumero[10];
	uint8_t indice = 0;

	do{
		bufferNumero[indice] = '0' + (numero % 10);
		numero = numero / 10;
		indice++;

	}while(numero > 0 && indice < 10);
	while(indice > 0){
		indice--;
		UART_send_byte(bufferNumero[indice]);
	}
}


// INTERRUPCAO DO SENSOR

ISR(INT0_vect){
	gContadorPulsos++;
}

// INTERRUPCAO DA UART

ISR(USART_RX_vect){

	char caractereRecebido = UDR0;

	if(gMensagemPronta == 0){

		if(caractereRecebido == '\n'){
			gMensagem[gContadorRecepcao] = '\0';
			gMensagemPronta = 1;
			gContadorRecepcao = 0;
		}

		else if(caractereRecebido != '\r'){

			if(gContadorRecepcao < RX_BUFFER_SIZE - 1){
				gMensagem[gContadorRecepcao] = caractereRecebido;
				gContadorRecepcao++;
			}
		}
	}
}

// INTERRUPÇÃO DO TIMER1
ISR(TIMER1_COMPA_vect){

	gRPM = (uint32_t)gContadorPulsos * 60;
	gContadorPulsos = 0;

	if(gCicloPWM < gCicloPWMAlvo){

		if(gCicloPWMAlvo - gCicloPWM >= 5){
			gCicloPWM += 5;
		}
		else{
			gCicloPWM = gCicloPWMAlvo;
		}
	}
	else if(gCicloPWM > gCicloPWMAlvo){
		if(gCicloPWM - gCicloPWMAlvo >= 5){
			gCicloPWM -= 5;
		}
		else{
			gCicloPWM = gCicloPWMAlvo;
		}
	}

	PWM_setDuty(gCicloPWM);

	gEnviaRelatorio = 1;
}

int main(void){

    // Configura os perifericos
    UART_config();
    PWM_config();
    Sensor_config();
    Timer1_config();
	
	sei();
	
	while(1){
		
		 if(gMensagemPronta){

			 uint16_t percentualRecebido = 0;
			 uint8_t indice = 0;
			 uint8_t negativo = 0;
			 uint8_t valido = 1;

			 if(gMensagem[0] == '-'){
				 negativo = 1;
				 indice = 1;
			 }

			 if(gMensagem[indice] == '\0'){
				 valido = 0;
			 }

			 while(gMensagem[indice] != '\0'){

				 if(gMensagem[indice] >= '0' && gMensagem[indice] <= '9'){

					 if(percentualRecebido <= 100){
						 percentualRecebido = percentualRecebido * 10
						 + (gMensagem[indice] - '0');
					 }
				 }
				 else{
					 valido = 0;
				 }
				 indice++;
			 }

			 if(valido == 0){
				 UART_send_string("Comando invalido\r\n");
			 }
			 else if(negativo){
				 UART_send_string("Percentual inferior a 0%\r\n");
			 }
			 else if(percentualRecebido > 100){
				 UART_send_string("Percentual maior que 100%\r\n");
			 }
			 else{
				 gCicloPWMAlvo = (uint8_t)percentualRecebido;
				 UART_send_string("PWM atualizado! Aceleracao gradual ativada.\r\n");
			 }
			 gMensagemPronta = 0;
		 }
		  if(gEnviaRelatorio){
			  uint8_t percentualAtual;
			  uint32_t velocidadeAtual;
			   
			   cli();
			   
			   percentualAtual = gCicloPWM;
			   velocidadeAtual = gRPM;
			   gEnviaRelatorio = 0;
			   
			   sei();
			   
			   UART_send_string("PWM: ");
			   UART_send_number(percentualAtual);
			   UART_send_string("% | RPM: ");
			   UART_send_number(velocidadeAtual);
			   UART_send_string("\r\n");
		   }
	}
}
	
	