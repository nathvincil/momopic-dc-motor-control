/*
 * GccApplication1.cpp
 *
 * Created: 2024-01-25 8:42:20 PM
 * Author : nesso
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>
#include <LiquidCrystal.h>


#define bitSet(reg, bit) (reg |= (1 << bit)) // Macro pour définir un bit dans un registre
#define bitClr(reg, bit) (reg &= ~(1 << bit)) // Macro pour effacer un bit dans un registre


// Initialiser l'écran LCD : rs, enable, d4, d5, d6, d7
LiquidCrystal lcd(22, 23, 24, 30, 31, 32, 33, 34, 35, 36, 37);

#define OA PL0
#define OB PL1

#define S1 PL2//, PL6
#define S2 PL3//, PL7
#define S3 PL4//, PG0
#define S4 PL5//, PG1

#define MA PB3
#define MB PB2
#define ME PB1


volatile unsigned int lasttimer5capture = 0;
volatile unsigned int newtimer5capture =0;
volatile unsigned int diffintime =0 ;

volatile int sense = 0;
volatile int increment = 255;



// Fonction pour initialiser le Timer5
void initTimer5() {
	
	
	TCCR5A = 0; //mode normal
	TCCR5B = (1 << CS52); // prescaler
	TCCR5B &= ~(1 << ICES5); // icp5 a zero pour front descendant
	TIMSK5 = (1 << ICIE5);
	TCNT5=0;//effacer pour avoir une meilleure précision
	
	
}



// programme de comparaison entre les différentes captures
//permettra de trouver la vitesse
ISR(TIMER5_CAPT_vect) {
	

	newtimer5capture = ICR5; //capture assigné au premier interrupt
	if(newtimer5capture >= lasttimer5capture) // soustraire ou additionner si la nouvelle valeur est plus grande ou plus petite que l'ancienne
	 {										// dans l'optique d'éviter un débordement
	diffintime = newtimer5capture - lasttimer5capture ;
}else
{
	diffintime = (65535 - lasttimer5capture) + newtimer5capture;
	
}
	lasttimer5capture = newtimer5capture; // rendre la nouvelle valeur, l'ancienne valeur pour la comparer à la prochaine

}

// calculer la vitesse
void speed()
{
	
		float temps;
	float vs;
	float RPM;
	
	temps = (diffintime*256.0)/16000000.0; // trouver le temps
	
	vs= 1.0/temps; // la transformer en fréquence 
	
	RPM = (0.1002 * vs) -7.772; // equation trouvée avec une banque de donnée apportée grace au techometre
	
	if ( 0 > RPM  ) // empêcher d'avoir une vitesse negative lors que le moteur est désactivé
	{
		RPM = 0;
		
	}else 
	{
		RPM = (0.1002 * vs) -7.772;
		
	}
	
	//vitesse ne peut être modifiée que lorsque un des deux interrupteurs est en marche
	if ((PINL & (1 <<S3))||(PINL & (1 <<S4)))
	{
				if (PINL & (1 <<S2)&&!(PINL & (1 <<S1))) // indicateur d'incrément ou de diminution de la vitesse
				{
					 lcd.begin(16, 2);
					lcd.setCursor(0, 1);
					
					lcd.print(" SPD_DECR ");
					
					if(increment < 0xFF) // minimum d'incrément pour éviter une boucle ou la vitesse repasse à zéro
					{					// ** est inversée à cause de la manîère dont fonctionne le timer, c'est le
						// front descendant qui augmente
						increment = increment + 1;
					}
					OCR0B = increment;
					lcd.print(RPM);
					
				}else if (PINL & (1 <<S1)&&!(PINL & (1 <<S2)))
				{
					
				
					// maximum d'incrément pour éviter une boucle ou la vitesse repasse au maximum.
					// ** est inversée à cause de la manîère dont fonctionne le timer, c'est le
					// front descendant qui diminue
					
					 lcd.begin(16, 2);
					lcd.setCursor(0, 1);
					
					lcd.print(" SPD_INCR ");
					if(increment > 1)
					{
						increment = increment - 1;
					}
					OCR0B = increment;
					lcd.print(RPM);
				}else if((PINL & (1 <<S2))&&(PINL & (1 <<S1)))
				{
					
					// empêcher le moteur de fonctionner si les deux switch sont activés en même temps
					 lcd.begin(16, 2);
					lcd.setCursor(0, 1);
					
					lcd.print("NO_MOTION ");
					increment =255;
					OCR0B = increment;
					
				}
				if (RPM < 5)
				{
					
					//établir un minimum fictif, car en dessous de cette fréquence le moteur ne tourne plus
					
					lcd.setCursor(0, 1);
					lcd.print("MIN ");
					OCR0B = 255;
					lcd.print(RPM);
					
				}else if (870 < RPM)
				{
					
					//établir un maximum fictif, car au dessus de cette fréquence le moteur n'augmentera pas
					 lcd.begin(16, 2);
					lcd.setCursor(0, 1);
					lcd.print("MAX ");
					OCR0B = 0;
					lcd.print(RPM);
				}
				else if (!((PINL & (1 <<S3))&&(PINL & (1 <<S4))))
				{
					
					//établir un maximum fictif, car au dessus de cette fréquence le moteur n'augmentera pas
					lcd.begin(16, 2);
					lcd.setCursor(0, 1);
					lcd.print("SPEED ");
					lcd.print(RPM);
				}
				

		
		
		
		
	}else{
	
	lcd.setCursor(0, 1);

	lcd.print("CHOOSE_SENSE ");
	
}
	

		
	
}

// Fonction pour initialiser le Timer4
void initTimer4() {
	
	
	TCCR4A = 0;//mode normal
	TCCR4B = (1 << CS42)| (1 << CS40); // prescale 
	TCCR4B &= ~(1 << ICES4);// icp4 a zero pour front descendant
	TIMSK4 = (1 << ICIE4);
	TCNT4=0; //effacer pour meilleure précision
	
	
}

// permet de connaitre le sens du moteur en comparant l'état logique des signaux
ISR(TIMER4_CAPT_vect)
{
	if (!( PINL & (1 << OB)))
	{
		sense = 1;
		
		}
		else
		{
		
			sense = 2;
		}
	
}


//fonction interprétant le sens  trouvé tout en y ajoutant des protections
void dir()
{

	
if (PINL & (1 <<S3)&&!(PINL & (1 <<S4)))
{
		
		bitClr(PORTB,PB2);
		 lcd.begin(16, 2);
		lcd.setCursor(0, 0);
		lcd.print("BACKWARD "); //indicateur de sens
		OCR0B=increment;
	
	
	
	
	
}else if (PINL & (1 <<S4)&&!(PINL & (1 <<S3)))
{
	
		
		bitSet(PORTB,PB2);
		 lcd.begin(16, 2);
		lcd.setCursor(0, 0);
		lcd.print("FORWARD");//indicateur de sens
		OCR0B=increment;
		
		
	
	
	
	// sécurtié pour éviter un bug causé par avoir les deux sens activés en même temps 
}else if((PINL & (1 <<S1))&&(PINL & (1 <<S2)))
{
	
	
	OCR0B=255;
	lcd.setCursor(0, 0);
	lcd.print("NO_MOTION ");

	
	
}
else if((PINL & (1 <<S3))&&(PINL & (1 <<S4)))
{
	
	OCR0B=255;
	
	lcd.setCursor(0, 0);
	
	lcd.print("NO_MOTION ");

	
	
}else if(!((PINL & (1 <<S3))&&(PINL & (1 <<S4))))
{
	
	OCR0B=255;
	
	lcd.setCursor(0, 0);
	
	lcd.print("NO_MOTION ");

	
	
	
}
	
}


//initialisation du PWM
void initTimer0() {
	
	
	TCCR0A =  (1 << WGM00)| (1 << COM0B1)| (1 << COM0B0);
	TCCR0B =(1 << CS00)| (1 << CS01);
	TCNT0 = 0;
	
	
}



// génération de fréquence 
ISR(TIMER0_COMPA_vect)
{
	
	if(PING& (1 <<PG5)){
		
		bitClr(PORTG,PG5);
	} else 
	{
		
		bitSet(PORTG,PG5);
	} 
	
	
	
}




int main() {
	 lcd.begin(16, 2); // Initialiser l'écran LCD avec 16 colonnes et 2 lignes
//initialiser les timers
	initTimer5();
	 initTimer4();
	initTimer0();
	//commncer le programme avec le moteur inactif
	OCR0B = 255; 
	
	// initialisation des pins
	bitClr(DDRB,PB0);
	bitClr(DDRL,PL1); 
	bitSet(DDRG,PG5);
	bitClr(DDRL,PL2);
	bitClr(DDRL,PL3);
	bitClr(DDRL,PL4);
	bitClr(DDRL,PL5);
	
	
	bitSet(DDRL,PL6);
	bitSet(DDRL,PL7);
	bitSet(DDRG,PG0);
	bitSet(DDRG,PG1);
	
	bitSet(DDRB,PB3);
	bitSet(DDRB,PB2);
	bitSet(DDRB,PB1);
	
	
	bitSet(PORTL, PL6);
	bitSet(PORTL, PL7);	
	bitSet(PORTG, PG0);		
	bitSet(PORTG, PG1);
	

	// ajout supplémentaire pour rendre la présentation plus conviviale
	lcd.setCursor(0, 0);
	lcd.print("Hello World! ");
	lcd.setCursor(0, 1);
	lcd.print("Touch Switch! ");
	
	

	sei();
    while (1) {
			
			dir();
		 speed(); 	
     
    }
}
