/*
 * File:   rfidproject.c
 * Author: adithyan
 *
 * Created on 5 March, 2026, 11:43 AM
 */


#include <xc.h>

#define _XTAL_FREQ 20000000

#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = OFF
#pragma config BOREN = OFF
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF


// LCD control pins
#define RS RB0
#define EN RB1


// ---------------- UART ----------------

void UART_Init()
{
    TRISC6 = 0;
    TRISC7 = 1;

    SPBRG = 129;      // 9600 baud @20MHz
    BRGH = 1;

    SYNC = 0;
    SPEN = 1;

    TXEN = 1;
    CREN = 1;
}

char UART_Read()
{
    while(!RCIF);
    return RCREG;
}

void UART_Write(char data)
{
    while(!TXIF);
    TXREG = data;
}


// ---------------- LCD ----------------

void LCD_Enable()
{
    EN = 1;
    __delay_ms(2);
    EN = 0;
}

void LCD_Command(char cmd)
{
    RS = 0;

    PORTB = (PORTB & 0x0F) | (cmd & 0xF0);
    LCD_Enable();

    PORTB = (PORTB & 0x0F) | (cmd << 4);
    LCD_Enable();

    __delay_ms(2);
}

void LCD_Char(char data)
{
    RS = 1;

    PORTB = (PORTB & 0x0F) | (data & 0xF0);
    LCD_Enable();

    PORTB = (PORTB & 0x0F) | (data << 4);
    LCD_Enable();
}

void LCD_String(const char *str)
{
    while(*str)
        LCD_Char(*str++);
}

void LCD_Init()
{
    TRISB = 0x00;

    __delay_ms(20);

    LCD_Command(0x02);
    LCD_Command(0x28);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);
}


// ---------------- SERVO ----------------

void servo_lock()
{
    for(int i=0;i<50;i++)
    {
        RC2 = 1;
        __delay_us(1000);
        RC2 = 0;
        __delay_ms(20);
    }
}

void servo_unlock()
{
    for(int i=0;i<50;i++)
    {
        RC2 = 1;
        __delay_us(2000);
        RC2 = 0;
        __delay_ms(20);
    }
}


// ---------------- MAIN ----------------

void main()
{
    char uid[4];
    char valid[4] = {'1','2','3','4'};
    int i;

    TRISC2 = 0;
    PORTC = 0;

    UART_Init();
    LCD_Init();

    servo_lock();

    while(1)
    {
        LCD_Command(0x01);
        LCD_String("Scan Card");

        LCD_Command(0xC0);
        LCD_String("UID:");

        for(i=0;i<4;i++)
        {
            uid[i] = UART_Read();
            UART_Write(uid[i]);     // echo to terminal
            LCD_Char(uid[i]);       // show on LCD
        }

        char trash = UART_Read();   // clear ENTER
        UART_Write(trash);

        if(uid[0]==valid[0] &&
           uid[1]==valid[1] &&
           uid[2]==valid[2] &&
           uid[3]==valid[3])
        {
            LCD_Command(0x01);
            LCD_String("Access Granted");

            servo_unlock();

            __delay_ms(3000);

            servo_lock();
        }
        else
        {
            LCD_Command(0x01);
            LCD_String("Access Denied");

            __delay_ms(2000);
        }
    }
}