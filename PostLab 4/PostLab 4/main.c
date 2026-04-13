/*
 * NombreProgra.c
 *
 * Created: 6/04/2026 
 * Author: José Alfaro 
 * Description: Lab 4
 */
/****************************************/
// Encabezado (Libraries)
#include <avr/io.h>
#include <avr/interrupt.h>
/****************************************/
// Variables Globales
volatile uint8_t contador = 0;
volatile uint8_t estado_pasado = 0;
volatile uint8_t status = 0;
volatile uint8_t valor_ADC;

const uint8_t tabla_hex[16] =
{
	0x81, 0xCF, 0x92, 0x86, 0xCC, 0xA4, 0xA0, 0x8F, 0x80, 0x84, 0x88, 0xE0, 0xB1, 0xC2, 0xB0, 0xB8
};
/****************************************/
// Function prototypes
void setup();
void Counter_8bits();
void initADC();


/****************************************/
// Main Function
int main(void)
{
	cli();
	setup();
	initADC();
	sei();
	while (1)
	{
		Counter_8bits();
	}
}
/****************************************/
// NON-Interrupt subroutines
void setup()
{
	//CAMBIAMOS FRECUENCIA DEL SISTEMA A 1MHz
	CLKPR = (1<<CLKPCE);
	CLKPR = (1<<CLKPS2);
	
	//CONFIGURAMOS ENTRADAS Y SALIDAS
	//PORTD COMO SALIDAS (DISPLAY)
	DDRD = (1<<DDD0)|(1<<DDD1)|(1<<DDD2)|(1<<DDD3)|(1<<DDD4)|(1<<DDD5)|(1<<DDD6)|(1<<DDD7);
	PORTD = (1<<PORTD0)|(1<<PORTD1)|(1<<PORTD2)|(1<<PORTD3)|(1<<PORTD4)|(1<<PORTD5)|(1<<PORTD6);
	//INDICAMOS LAS SALIDAS PARA EL CONTADOR DE LEDS
	DDRB = (1<<DDB0)|(1<<DDB1)|(1<<DDB2)|(1<<DDB3);
	DDRC = (1<<DDC0)|(1<<DDC1)|(1<<DDC2)|(1<<DDC3);
	PORTB &= ~((1<<PORTB0)|(1<<PORTB1)|(1<<PORTB2)|(1<<PORTB3));
	PORTC &= ~((1<<PORTC0)|(1<<PORTC1)|(1<<PORTC2)|(1<<PORTC3));
	//INDICAMOS LAS SALIDAS DEL MULTIPLEXEO 
	DDRB |= (1<<DDB4)|(1<<DDB5);
	PORTB &= ~((1<<PORTB4)|(1<<PORTB5));
	//ACTIVAMOS EL PULL UP INTERNO DE LAS ENTRADAS
	PORTC |= (1<<PORTC4)|(1<<PORTC5);
	
	//APAGAMOS EL UART
	UCSR0B = 0X00;
	
	PCICR = (1<<PCIE1);
	PCMSK1 = (1<<PCINT12)|(1<<PCINT13);
	
	//CONFIGURAMOS TIMER0 A 5ms 
	TCCR0A = 0x00;
	TCCR0B = (1<<CS01)|(1<<CS00);
	TCNT0 = 177;
	TIMSK0 = (1<<TOIE0);
	
	//LECTURA DEL ESTADO INICIAL PARA LOS BOTONES
	estado_pasado = PINC;
	estado_pasado = (estado_pasado & 0x30);
	
}

void Counter_8bits()
{
	uint8_t valor = contador;
	uint8_t temp;
	/*ESTE PASO ES FUNDAMENTAL, DESACTIVO INTERRUPCIONES GLOBALES YA QUE DE ESTA FORMA
	LA RUTINA ACTUAL NO "PISA" LA ISR, YA QUE SI ESTO PASA PUEDE GENERAR UNA IMAGEN "SUCIA" DEL DISPLAY*/
	cli();
	temp = PORTB;
	temp = (temp & 0xF0) | (valor & 0x0F); //COLOCAMOS EL VALOR DEL CONTADOR EN LOS BITS DEL PUERTO B
	PORTB = temp;
	sei();
	PORTC = (PORTC & 0xF0) | ((valor >> 4) & 0x0F); //COLOCAMOS EL VALOR DEL CONTADOR EN LOS BITS DEL PUERTO C
	
}


void initADC()
{
	ADMUX = 0;
	//aref = AVcc; Justificación a la izquierda; Selección de ADC6
	ADMUX |= (1<<REFS0)|(1<<ADLAR)|(1<<MUX1)|(1<<MUX2);
	ADCSRA = 0;
	//AQUI HABILITAMOS ADC, PRESCALER, INTERRUPCIÓN Y EMPEZAMOS CONVERSIÓN 
	ADCSRA = (1<<ADEN)|(1<<ADIE)|(1<<ADPS1)|(1<<ADPS0)|(1<<ADSC);
}
/****************************************/
// Interrupt routines
ISR(PCINT1_vect)
{
	uint8_t estado_actual = PINC;
	estado_actual = (estado_actual & 0x30);
	/*ESTA LINEA ES LA CLAVE, AQUI SE VERIFICA SI SE CUMPLEN DOS ASPECTOS, EL PRIMERO ES QUE EL ESTADO PASADO PASÓ DE 1 A 0 (FLANCO NEGATIVO)
	Y EL SEGUNDO ES SI HUBO CAMBIO UNICAMENTE EN EN EL PINC5*/
	if ((estado_pasado & 0b00100000) && !(estado_actual & 0b00100000))
	   {
	    contador++;
        }
	/*ESTA LINEA ES LA CLAVE, AQUI SE VERIFICA SI SE CUMPLEN DOS ASPECTOS, EL PRIMERO ES QUE EL ESTADO PASADO PASÓ DE 1 A 0 (FLANCO NEGATIVO)
	Y EL SEGUNDO ES SI HUBO CAMBIO UNICAMENTE EN EN EL PINC4*/
        if ( (estado_pasado & 0b00010000) && !(estado_actual & 0b00010000) )
        {
	        contador--;  
        }

     //ACTUALIZAMOS EL ESTADO 
        estado_pasado = estado_actual;	
}
ISR(ADC_vect)
{
	valor_ADC = ADCH; //COPIAMOS EL VALOR DEL ADC
	ADCSRA |= (1<<ADSC); //INDICAMOS QUE VUELVA A EMPEZAR LA CONVERSIÓN 
}
ISR(TIMER0_OVF_vect)
{
	//INDICAMOS LAS VARIABLES QUE USAREMOS EN ESTA INTERRUPCION
	uint8_t valor_tabla;
	uint8_t patron;
	uint8_t valor_ADC_nibbleL = 0;
	uint8_t valor_ADC_nibbleH = 0;
	
	
	status++;
	TCNT0 = 177; //CARGAMOS EL VALOR NUEVAMENTE

	//ASIGNAMOS LOS VALORES DEL ADC A CADA UNA DE LAS VARIABLES PARA MOSTRARLAS EN EL PORTD
	valor_ADC_nibbleL = (valor_ADC & 0x0F);
	valor_ADC_nibbleH = (valor_ADC & 0xF0);
	valor_ADC_nibbleH = (valor_ADC_nibbleH >> 4);
	
	PORTB &= ~((1<<PORTB4)|(1<<PORTB5)); //PRIMERO LIMPIAMOS AMBOS DISPLAYS

	if (status == 0)
	{
		valor_tabla = tabla_hex[valor_ADC_nibbleL];
		patron = valor_tabla;

		if (valor_ADC > contador) //SI EL VALOR ADC ES MAYOR SE LE ACTIVA EL PIN7 QUE ES EL DEL LED
		patron |= (1<<PORTD7);
		else //SI EL VALOR ADC ES MENOR SE APAGA PIN7 QUE ES EL DEL LED
		patron &= ~(1<<PORTD7);

		PORTD = patron;
		PORTB |= (1<<PORTB5); //PRENDEMOS EL DISPLAY DEL NIBBLE BAJO
	}
	else
	{
		valor_tabla = tabla_hex[valor_ADC_nibbleH];
		patron = valor_tabla;

		if (valor_ADC > contador) //LA MISMA LOGICA QUE EL ANTERIOR
		patron |= (1<<PORTD7);
		else
		patron &= ~(1<<PORTD7);

		PORTD = patron;
		PORTB |= (1<<PORTB4);
		status = 0xFF; //REINICIAMOS EL VALOR DE STATUS PARA QUE A LA SIGUIENTE INTERRUPCIÒN EMPIECE EN 0
	}
}


