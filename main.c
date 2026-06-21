///*** PROGRAMA QUE CONFIGURA EL PERIFERICO I2C***
//*** EN EL TIVA TM4C1294 COMO MAESTRO Y ESCLAVO EL RTC DS1307***
//*** Escribe al esclavo con “poleo” ***
//*** Lee al esclavo con interrupciónes ***

//Librerias
#include<stdint.h>
#include<stdbool.h>
#include "inc/tm4c1294ncpdt.h"

//**Direcciones del DS1307
int AdreDS1307 =0x068;///Dirección del RTC DS1307
int AdreSec= 0x00;
int AdreMin=0x01;
int rutina=0;

/*El cálculo del Time Period Register (TPR) se especifica en la página 1284
 Asumiendo un reloj de 16 MHz y un modo de operación estándar (100 kbps):
*/
int TPR = 7;

// Variables para manejar los valores del RTC
uint8_t segundos=0x50;
uint8_t minutos=0x59;
uint8_t horas=0x23;
uint8_t dia=0x04;
uint8_t fecha=0x15;
uint8_t mes=0x12;
uint8_t anio=0x25;
uint8_t error;
uint32_t i;
uint32_t Count= 0, cargacompleta=0, entro=0;

//*** Función que inicializa los relojes, el GPIO y el I2C0 ***
void I2C_Init(void){
    //CONFIGURACIÓN DEL RELOJ
    SYSCTL_RCGCI2C_R |= 0x0001; // Activamos el reloj de I2C0 [I2C9 I2C8 I2C7 ... I2C0]<--Mapa de RCGCI2C
    SYSCTL_RCGCGPIO_R |= 0x01002; // Activamos el reloj GPIO_PORTB  Y N mientras se activa el reloj de I2C0
    while((SYSCTL_PRGPIO_R&0x0002) == 0){};//Espero a que se active el reloj del puerto B

    //CONFIGURACIÓN DE LOS GPIOS
    GPIO_PORTB_AHB_AFSEL_R |= 0x0C; // Activo la función alterna del PB2 y PB3
    GPIO_PORTB_AHB_ODR_R |= 0x08;   // Activo el OPEN DRAIN para el PB3, ya que el PB2 ya tiene uno por preconfig.
    GPIO_PORTB_AHB_DIR_R |= 0x0C;   //Activo al PB2 y al PB3 como OUTPUT
    GPIO_PORTB_AHB_DEN_R |= 0x0C;   //Activo la función digital de PB3 y PB2

    GPIO_PORTB_AHB_PCTL_R|=0x00002200;

    //ESCRIBO EN PUERTO N COMO ACCIÓN TESTIGO
    GPIO_PORTN_DIR_R |= 0xFF;    // puerto N de salida
    GPIO_PORTN_DEN_R |= 0xFF;    // habilita el puerto N
    GPIO_PORTN_DATA_R = 0x03;    // APAGO EL PUERTO N

    //CONFIGURACIÓN DEL MODULO I2C0
    I2C0_MCR_R = 0x00000010; // Habilitar función MASTER para el I2C0
    I2C0_MTPR_R = TPR; // Se establece una velocidad estándar de 100kbps
}

// Rutina de servicio de interrupción para leer fecha

void leerFecha(void){

         Count = Count + 0x01;

       if(cargacompleta==0 && ((I2C0_MRIS_R&0x01)==0x01))
       {
           switch(Count)
           {
                   case 0x01:
                       entro++;
                       I2C0_MDR_R=segundos; //Envio el valor de "segundos"
                       I2C0_MCS_R=(I2C_MCS_RUN); // Condición de START y corro
                   break;
                   case 0x02:
                       entro++;
                       I2C0_MDR_R=minutos; //Envio el valor de "segundos"
                       I2C0_MCS_R=(I2C_MCS_RUN); // Condición de START y corro
                   break;

                   case 0x03:
                       entro++;
                       I2C0_MDR_R=horas; //Envio el valor de "segundos"
                       I2C0_MCS_R=(I2C_MCS_RUN); // Condición de START y corro
                   break;

                   case 0x04:
                       entro++;
                       I2C0_MDR_R=dia; //Envio el valor de "segundos"
                       I2C0_MCS_R=(I2C_MCS_RUN); // Condición de START y corro
                   break;

                   case 0x05:
                       entro++;
                       I2C0_MDR_R=fecha; //Envio el valor de "segundos"
                       I2C0_MCS_R=(I2C_MCS_RUN); // Condición de START y corro
                   break;

                   case 0x06:
                       entro++;
                       I2C0_MDR_R=mes; //Envio el valor de "segundos"
                       I2C0_MCS_R=(I2C_MCS_RUN); // Condición de START y corro
                   break;

                   case 0x07:
                       entro++;
                       I2C0_MDR_R=anio; //Envio el valor de "segundos"
                       I2C0_MCS_R=(I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START y corro
                       Count=0x00;
                       cargacompleta=1;
                   break;
           }
       }
       else if(cargacompleta==1 && ((I2C0_MRIS_R&0x41)==0x41))
       {
           rutina++;
           switch (Count) {
                   case 0x01:
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //Cargo la dirección del DS1207 e indico "SEND", es decir, el Slave va a recibir
                       I2C0_MDR_R=AdreSec&0x0FF; //Envio la Subdirección( dirección del registro interno "segundos") al DS1307
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP);// Condición de START, y corro
                   break;

                   case 0x02:
                       //Solicito al esclavo que envie información
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //La dirección del DS1307 en el Master Slave Adress
                       I2C0_MSA_R|=0x01; //Indico "RECIEVE", es decir, el Slave va a transmitir
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START, corro
                   break;

                   case 0x03:
                       segundos= I2C0_MDR_R;  //El Master lee lo que envía el DS1307
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //La dirección del DS1307 en el Master Slave Adress
                       I2C0_MSA_R|=0x01; //Indico "RECIEVE", es decir, el Slave va a transmitir
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START, corro
                   break;

                   case 0x04:
                       minutos=(I2C0_MDR_R&0xFF); //El Master lee lo que envía el DS1307
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //La dirección del DS1307 en el Master Slave Adress
                       I2C0_MSA_R|=0x01; //Indico "RECIEVE", es decir, el Slave va a transmitir
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START, corro
                   break;

                   case 0x05:
                       horas=(I2C0_MDR_R&0xFF); //El Master lee lo que envía el DS1307
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //La dirección del DS1307 en el Master Slave Adress
                       I2C0_MSA_R|=0x01; //Indico "RECIEVE", es decir, el Slave va a transmitir
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START, corro
                   break;

                   case 0x06:
                       dia=(I2C0_MDR_R&0xFF); //El Master lee lo que envía el DS1307
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //La dirección del DS1307 en el Master Slave Adress
                       I2C0_MSA_R|=0x01; //Indico "RECIEVE", es decir, el Slave va a transmitir
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START, corro
                   break;

                   case 0x07:
                       fecha=(I2C0_MDR_R&0xFF); //El Master lee lo que envía el DS1307
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //La dirección del DS1307 en el Master Slave Adress
                       I2C0_MSA_R|=0x01; //Indico "RECIEVE", es decir, el Slave va a transmitir
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START, corro
                   break;

                   case 0x08:
                       mes=(I2C0_MDR_R&0xFF); //El Master lee lo que envía el DS1307
                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //La dirección del DS1307 en el Master Slave Adress
                       I2C0_MSA_R|=0x01; //Indico "RECIEVE", es decir, el Slave va a transmitir
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP); // Condición de START, corro
                   break;

                   case 0x09:
                       anio=(I2C0_MDR_R&0xFF); //El Master lee lo que envía el DS1307

                       I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //Cargo la dirección del DS1207 e indico "SEND", es decir, el Slave va a recibir
                       I2C0_MDR_R=AdreSec&0x0FF; //Envio la Subdirección( dirección del registro interno "segundos") al DS1307
                       I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN|I2C_MCS_STOP);// Condición de START, y corro

                       Count = 0x01;
                   break;
                }
       }
       I2C0_MICR_R =0x41;          // limpio la bandera de interrupción
}
//*** PROGRAMA PRINCIPAL ****
void main(){

    I2C_Init(); //Función que inicializa los relojes, el GPIO y el I2C0

    //Inicializo Slave
    while(I2C0_MCS_R&0x00000001){}; // espera que el I2C esté listo

    //Inicializo interrupción
    I2C0_MICR_R =0x41;          // limpio la bandera de interrupción
    I2C0_MIMR_R|= 0x41;       // Se desenmascara la interrupcion de STOP y RIS
    NVIC_EN0_R= 1<<(8-0);          // habilita la interrupción 8 en NVIC (p. 154)

    //Disparo de interrupcion
    I2C0_MSA_R=(AdreDS1307<<1)&0xFE; //Cargo la dirección del DS1207 e indico "SEND", es decir, el Slave va a recibir
    I2C0_MDR_R=AdreSec&0x0FF; //Envio la Subdirección( dirección del registro interno "segundos") al DS1307
    I2C0_MCS_R=(I2C_MCS_START|I2C_MCS_RUN);// Condición de START, y corro

   while(1);

}
