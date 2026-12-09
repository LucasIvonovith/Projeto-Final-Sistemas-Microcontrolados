
#include <xc.h>
#include <stdint.h>

#include "config.h"
#include "atraso.h"
#include "lcd.h"
#include "adc.h"

// ==================================================
// PICGENIOS - PIC18F4550
// ==================================================

#define RELE        PORTCbits.RC0
#define BUZZER      PORTCbits.RC1

#define BOTAO_TELA  PORTBbits.RB0

// Limites de protecao
#define LIMITE_TENSAO     2200  // 220,0 V
#define LIMITE_CORRENTE    100  // 10,0 A
#define LIMITE_POTENCIA   2000  // 2000 W

#define ENERGIA_MAXIMA 3599964000UL

// ==================================================
// VARIAVEIS
// ==================================================

volatile uint8_t ticks_100ms = 0;

uint16_t tensao = 0;
uint16_t corrente = 0;
uint16_t potencia = 0;

uint32_t energia_acumulada = 0;

uint8_t falha = 0;
uint8_t tela_atual = 0;

// Prototipos
void Atualizar_Display(void);
void Verificar_Protecao(void);
void Medir_Grandezas(void);
void Calcular_Energia(void);
void Verificar_Botao_Tela(void);

// ==================================================
// FUNCOES AUXILIARES DO LCD
// ==================================================

void LCD_Numero(uint16_t valor, uint8_t largura)
{
    uint16_t divisor = 1;
    uint8_t i;

    for(i = 1; i < largura; i++)
        divisor *= 10;

    for(i = 0; i < largura; i++)
    {
        lcd_dat('0' + ((valor / divisor) % 10));
        divisor /= 10;
    }
}

void LCD_Linha1(void)
{
    lcd_cmd(L_L1);
}

void LCD_Linha2(void)
{
    lcd_cmd(L_L2);
}

void LCD_Iniciar_Sistema(void)
{
    lcd_init();
    lcd_cmd(L_NCR);
    lcd_cmd(L_CLR);
}

void LCD_Mensagem_Inicial(void)
{
    lcd_cmd(L_CLR);

    LCD_Linha1();
    lcd_str("MONITOR ENERGIA");

    LCD_Linha2();
    lcd_str("Inicializando...");

    atraso_ms(1000);

    lcd_cmd(L_CLR);
}

// ==================================================
// LEITURA DOS POTENCIOMETROS
// ==================================================

void Medir_Grandezas(void)
{
    uint16_t leitura_tensao;
    uint16_t leitura_corrente;

    leitura_tensao = adc_amostra(0);
    leitura_corrente = adc_amostra(1);

    // Tensao: 0 a 250,0 V
    tensao = (uint16_t)(
        ((uint32_t)leitura_tensao * 2500UL) / 1023UL
    );

    // Corrente: 0 a 20,0 A
    corrente = (uint16_t)(
        ((uint32_t)leitura_corrente * 200UL) / 1023UL
    );

    // Potencia em watts
    potencia = (uint16_t)(
        ((uint32_t)tensao * corrente) / 100UL
    );
}

// ==================================================
// CALCULO DA ENERGIA
// ==================================================

void Calcular_Energia(void)
{
    if(!falha)
    {
        if(energia_acumulada < ENERGIA_MAXIMA - potencia)
        {
            energia_acumulada += potencia;
        }
        else
        {
            energia_acumulada = ENERGIA_MAXIMA;
        }
    }
}

// ==================================================
// SISTEMA DE PROTECAO AUTOMATICA
// ==================================================

void Verificar_Protecao(void)
{
    if(tensao > LIMITE_TENSAO ||
       corrente > LIMITE_CORRENTE ||
       potencia > LIMITE_POTENCIA)
    {
        falha = 1;
    }
    else
    {
        falha = 0;
    }

    if(falha)
    {
        // Falha: desliga o rele e liga o buzzer
        RELE = 0;
        BUZZER = 1;
    }
    else
    {
        // Normal: liga o rele e desliga o buzzer
        RELE = 1;
        BUZZER = 0;
    }
}

// ==================================================
// BOTAO RB0 - ALTERNANCIA DAS TELAS
// ==================================================

void Verificar_Botao_Tela(void)
{
    if(BOTAO_TELA == 0)
    {
        atraso_ms(30);

        if(BOTAO_TELA == 0)
        {
            tela_atual++;

            if(tela_atual >= 4)
                tela_atual = 0;

            while(BOTAO_TELA == 0)
                ;

            atraso_ms(30);

            Atualizar_Display();
        }
    }
}

// ==================================================
// ATUALIZACAO DO DISPLAY
// ==================================================

void Atualizar_Display(void)
{
    uint32_t energia_mil_kWh;
    uint16_t energia_inteira;
    uint16_t energia_decimal;

    // Nao utiliza LCD_CLR durante a atualizacao.
    // Cada linha recebe exatamente 16 caracteres.

    switch(tela_atual)
    {
        // ------------------------------------------
        // TELA 0 - TENSAO
        // ------------------------------------------

        case 0:

            LCD_Linha1();
            lcd_str("TENSAO MEDIDA   ");

            LCD_Linha2();

            LCD_Numero(tensao / 10, 3);
            lcd_dat('.');
            lcd_dat('0' + (tensao % 10));

            lcd_str(" V L:220   ");

            break;

        // ------------------------------------------
        // TELA 1 - CORRENTE
        // ------------------------------------------

        case 1:

            LCD_Linha1();
            lcd_str("CORRENTE MEDIDA ");

            LCD_Linha2();

            LCD_Numero(corrente / 10, 2);
            lcd_dat('.');
            lcd_dat('0' + (corrente % 10));

            lcd_str(" A L:10.0   ");

            break;

        // ------------------------------------------
        // TELA 2 - POTENCIA
        // ------------------------------------------

        case 2:

            LCD_Linha1();
            lcd_str("POTENCIA MEDIDA ");

            LCD_Linha2();

            lcd_str("P:");

            LCD_Numero(potencia, 4);

            lcd_str(" W L:2000 ");

            break;

        // ------------------------------------------
        // TELA 3 - ENERGIA
        // ------------------------------------------

        case 3:

            energia_mil_kWh = energia_acumulada / 36000UL;

            energia_inteira =
                (uint16_t)(energia_mil_kWh / 1000UL);

            energia_decimal =
                (uint16_t)(energia_mil_kWh % 1000UL);

            LCD_Linha1();
            lcd_str("ENERGIA         ");

            LCD_Linha2();

            LCD_Numero(energia_inteira, 2);

            lcd_dat('.');

            LCD_Numero(energia_decimal, 3);

            lcd_str(" kWh      ");

            break;
    }
}

// ==================================================
// TIMER0 - INTERRUPCAO DE 100 ms
// ==================================================

void Timer0_Iniciar(void)
{
    RCONbits.IPEN = 0;

    T0CON = 0x82;

    TMR0H = 0x9E;
    TMR0L = 0x58;

    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;

    INTCONbits.GIE = 1;
}

void __interrupt() Interrupcao(void)
{
    if(INTCONbits.TMR0IF)
    {
        TMR0H = 0x9E;
        TMR0L = 0x58;

        INTCONbits.TMR0IF = 0;

        if(ticks_100ms < 255)
            ticks_100ms++;
    }
}

// ==================================================
// CONFIGURACAO DAS PORTAS
// ==================================================

void Portas_Iniciar(void)
{
    TRISA = 0xC3;
    TRISB = 0x03;
    TRISC = 0xFC;
    TRISD = 0x00;
    TRISE = 0x00;

    CMCON = 0x07;

    INTCON2bits.RBPU = 0;

    PORTA = 0x00;
    PORTB = 0x00;
    PORTC = 0x00;
    PORTD = 0x00;
    PORTE = 0x00;

    // Buzzer desligado
    BUZZER = 0;

    // Rele desligado inicialmente
    RELE = 0;
}

// ==================================================
// PROGRAMA PRINCIPAL
// ==================================================

void main(void)
{
    uint8_t contador_display = 0;

    Portas_Iniciar();

    adc_init();

    LCD_Iniciar_Sistema();

    LCD_Mensagem_Inicial();

    Timer0_Iniciar();

    Atualizar_Display();

    while(1)
    {
        if(ticks_100ms > 0)
        {
            ticks_100ms--;

            // Leitura das grandezas
            Medir_Grandezas();

            // Verificacao automatica da protecao
            Verificar_Protecao();

            // Acumulacao de energia
            Calcular_Energia();

            // Atualizacao do LCD a cada 500 ms
            contador_display++;

            if(contador_display >= 5)
            {
                contador_display = 0;
                Atualizar_Display();
            }
        }

        // Alternancia das telas
        Verificar_Botao_Tela();
    }
}
