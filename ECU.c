/*
 * File:   ECU.c
 * Author: SINGAPORE
 *
 * Created on December 26, 2025, 4:01 PM
 */

// PIC16F887 Configuration Bit Settings

// 'C' source line config statements

// CONFIG1
#pragma config FOSC = INTRC_NOCLKOUT// Oscillator Selection bits (INTOSCIO oscillator: I/O function on RA6/OSC2/CLKOUT pin, I/O function on RA7/OSC1/CLKIN)
#pragma config WDTE = OFF       // Watchdog Timer Enable bit (WDT disabled and can be enabled by SWDTEN bit of the WDTCON register)
#pragma config PWRTE = ON       // Power-up Timer Enable bit (PWRT enabled)
#pragma config MCLRE = ON       // RE3/MCLR pin function select bit (RE3/MCLR pin function is MCLR)
#pragma config CP = OFF         // Code Protection bit (Program memory code protection is disabled)
#pragma config CPD = OFF        // Data Code Protection bit (Data memory code protection is disabled)
#pragma config BOREN = OFF      // Brown Out Reset Selection bits (BOR disabled)
#pragma config IESO = ON        // Internal External Switchover bit (Internal/External Switchover mode is enabled)
#pragma config FCMEN = ON       // Fail-Safe Clock Monitor Enabled bit (Fail-Safe Clock Monitor is enabled)
#pragma config LVP = OFF        // Low Voltage Programming Enable bit (RB3 pin has digital I/O, HV on MCLR must be used for programming)

// CONFIG2
#pragma config BOR4V = BOR40V   // Brown-out Reset Selection bit (Brown-out Reset set to 4.0V)
#pragma config WRT = OFF        // Flash Program Memory Self Write Enable bits (Write protection off)

// #pragma config statements should precede project file includes.
// Use project enums instead of #define for ON and OFF.

#include <xc.h>
 int count1=0;
 char add1=0,add2=1,add3=2;
 int count=0;
 char sec=0,min=0,hour=0,s=0,m=0,h=0,s1=0,m1=0,h1=0;
void delay(unsigned int t)
{
    while(t--);
}
void start()
{
    SEN=1;
    while(SSPIF==0);
    SSPIF=0;
}
void address(char add)
{
    SSPBUF=add;
    while(BF==1);
    while(ACKSTAT==1);
    SSPIF=0;
}
void write(char a)
{
    ACKSTAT=1;
    SSPBUF=a;
    while(SSPIF==0);
    SSPIF=0;
}
void stop()
{
    PEN=1;
    while(SSPIF==0);
    SSPIF=0;
}
void repeatstart()
{
    RSEN=1;
    while(SSPIF==0);
    SSPIF=0;
}
char read(unsigned char ack ) //master act as receiver/slave so read the data
{
    char d;
    RCEN=1;   //Receive enable receiver mode
    ACKDT=ack; //Acknowledge data bit
    while(BF==0); //Buffer register until then empty stage so using 0
    
    d=SSPBUF;
    ACKEN=1;    //Acknowledge sequence enable bit - acknowledge 1
    while(SSPIF==0);
    SSPIF=0;
    return d; 
}
void enable()
{
    RE1=1;
    delay(20);
    RE1=0;
    delay(20);
}
void lcd(char rs ,char data)
{
    RE0=rs;
    PORTD=data;
    enable();
}
void string(char *ptr)
{
    while(*ptr)
    {
        lcd(1,*ptr++);
    }
}
void timer1(int limit)
{
    count = 0;
    while(count < 2 * limit)
    {
        if(TMR1IF)
        {
            count++;
            TMR1 = 3035;
            TMR1IF = 0;
        }
    }
}
void main(void) 
{
    PORTA=PORTC=PORTD=PORTE=0X00;
    TRISD=TRISE=ANSEL=ANSELH=0X00;
     TMR1=3036;
    INTCON=0XC0;
    PIE1=0X01;
    T1CON=0X31;
    TRISA=0X07;
    TRISC=0X18;
    SSPCON=0X28;
    SSPSTAT=0X80;
    SSPCON2=0X00;
    lcd(0,0X38);
    lcd(0,0X0E);
    //lcd(0,0X80);
    start();
    address(0XD0);   //SLAVE ADDRESS
    address(0X00);   //MEMORY ADDRESS Starts from 00H
    write(0X10); //Sec
    write(0X20); //min
    write(0X08); //hours
    stop();
    delay(10000);
    while(1)
    {
        start();
        address(0XD0);
        address(0X00);
        repeatstart();
        address(0XD1);
        s=read(0);
        m=read(0);
        h=read(1);
        stop();
        delay(100);
        lcd(0,0x87);
        lcd(1,((h&0XF0)>>4)+48);
        lcd(1,(h&0X0F)+48);
        lcd(1,':');
        lcd(1,((m&0XF0)>>4)+48);
        lcd(1,(m&0X0F)+48);
        lcd(1,':');
        lcd(1,((s&0XF0)>>4)+48);
        lcd(1,(s&0X0F)+48);
        if(RA0 == 1)
        {
            lcd(0,0x80);
            timer1(1);
            if(count1 == 0)     
            {
                if(count1==5)
                {
                    count1=0;
                    sec++;
                    if(sec==60)
                    {
                        sec=0;
                        min++;
                        if(min==60)
                        { 
                            min=0;
                            hour++;
                            if(hour==24)
                           {
                                hour=0;
                            }
                        }
                    }
                }
                sec = min = hour = 0;
                RC0=1;
                hour = eeprom_read(add1);
                min  = eeprom_read(add2);
                sec  = eeprom_read(add3);
                count1 = 1;         
            }
            else if(count1 == 1)    
            {
                eeprom_write(add1, hour);
                eeprom_write(add2, min);
                eeprom_write(add3, sec);
                count1 = 2;        
            }
            else if(count1 == 2)   
            {
                hour = eeprom_read(add1);
                min  = eeprom_read(add2);
                sec  = eeprom_read(add3);
                count1 = 1;         
            }        
        }
          if(RA1==1)
        {
            eeprom_write(add1, h);
            eeprom_write(add2, m);
            eeprom_write(add3, s);
        }
        lcd(0, 0x80);
        if(count1 == 1)
        {
            string("RUN ");
        }
        else if(count1 == 2)
        {
            string("hold  ");
        }
        else
        {
            string("STOP ");
        }
        lcd(0, 0xC0);
        lcd(1, (hour/10) + '0');
        lcd(1, (hour%10) + '0');
        lcd(1, ':');
        lcd(1, (min/10) + '0');
        lcd(1, (min%10) + '0');
        lcd(1, ':');
        lcd(1, (sec/10) + '0');
        lcd(1, (sec%10) + '0');
        if(count1 == 1)
        {
            timer1(1);
            sec++;
            if(sec==60)
            {
                sec = 0;
                min++;
                if(min==60)
                {
                    min = 0;
                    hour++;
                    if(hour==24)
                        hour = 0;
                }
            }
        }
    }
}