
#include <xc.h>
#include <stdint.h>

#include "config.h"
#include "adc.h"
#include "display7s.h"

/* =========================================================
   PINOS
   ========================================================= */

// Rele
#define RELE        LATAbits.LATA3

// Buzzer
#define BUZZER      LATCbits.LATC1

// Botao B1
#define BOTAO_TELA  PORTBbits.RB0

// Selecao dos displays
#define DISP1       LATEbits.LATE0
#define DISP2       LATEbits.LATE1
#define DISP3       LATEbits.LATE2
#define DISP4       LATAbits.LATA5

/* =========================================================
   LIMITES DE PROTECAO
   ========================================================= */

#define LIMITE_TENSAO      2200
#define LIMITE_CORRENTE    100
#define LIMITE_POTENCIA    2000

/* =========================================================
   VARIAVEIS GLOBAIS
   ========================================================= */

volatile unsigned int contador_ms = 0;
volatile unsigned char ticks_100ms = 0;

volatile unsigned char digito_atual = 0;

volatile unsigned char display_buffer[4] = {0, 0, 0, 1};
volatile unsigned char display_ponto = 0;

unsigned int tensao = 0;
unsigned int corrente = 0;
unsigned int potencia = 0;

unsigned long energia_acumulada = 0;

unsigned char tela = 0;
unsigned char falha = 0;

/* =========================================================
   PROTOTIPOS
   ========================================================= */

void Portas_Iniciar(void);
void Timer0_Iniciar(void);

void Medir_Grandezas(void);
void Calcular_Energia(void);
void Verificar_Protecao(void);

void Atualizar_Display(void);
void Verificar_Botao_Tela(void);

/* =========================================================
   INTERRUPCAO
   TIMER0 - APROXIMADAMENTE 1 ms
   ========================================================= */

void __interrupt() Interrupcao(void)
{
    if (INTCONbits.TMR0IF)
    {
        // Recarga do Timer0
        TMR0H = 0xFA;
        TMR0L = 0x24;

        INTCONbits.TMR0IF = 0;

        // Contagem de tempo
        contador_ms++;

        if (contador_ms >= 100)
        {
            contador_ms = 0;

            if (ticks_100ms < 255)
            {
                ticks_100ms++;
            }
        }

        // Desliga todos os displays
        DISP1 = 0;
        DISP2 = 0;
        DISP3 = 0;
        DISP4 = 0;

        // Atualiza os segmentos
        LATD = display7s(display_buffer[digito_atual]);

        // Ponto decimal
        if (display_ponto & (1 << digito_atual))
        {
            LATDbits.LATD7 = 1;
        }

        // Seleciona o display atual
        switch (digito_atual)
        {
            case 0:
                DISP1 = 1;
                break;

            case 1:
                DISP2 = 1;
                break;

            case 2:
                DISP3 = 1;
                break;

            case 3:
                DISP4 = 1;
                break;
        }

        // Proximo digito
        digito_atual++;

        if (digito_atual >= 4)
        {
            digito_atual = 0;
        }
    }
}

/* =========================================================
   CONFIGURACAO DAS PORTAS
   ========================================================= */

void Portas_Iniciar(void)
{
    // Desabilita comparadores
    CMCON = 0x07;

    // RA0 e RA1: entradas analogicas
    // RA3: rele
    // RA5: quarto display
    TRISA = 0x83;

    // RB0: botao B1
    TRISB = 0x03;

    // RC1: buzzer
    TRISC = 0xFC;

    // PORTD: segmentos dos displays
    TRISD = 0x00;

    // RE0, RE1 e RE2: selecao dos displays
    TRISE = 0x00;

    // Inicializacao das saidas
    LATA = 0x00;
    LATB = 0x00;
    LATC = 0x00;
    LATD = 0x00;
    LATE = 0x00;

    // Pull-ups internos desabilitados
    // A placa utiliza acionamento fisico do botao
    INTCON2bits.RBPU = 1;

    // Estado inicial dos atuadores
    RELE = 0;
    BUZZER = 0;

    // Displays desligados
    DISP1 = 0;
    DISP2 = 0;
    DISP3 = 0;
    DISP4 = 0;
}

/* =========================================================
   CONFIGURACAO DO TIMER0
   ========================================================= */

void Timer0_Iniciar(void)
{
    RCONbits.IPEN = 0;

    // Timer0 de 16 bits
    // Clock interno Fosc/4
    // Prescaler 1:8
    T0CON = 0x02;

    TMR0H = 0xFA;
    TMR0L = 0x24;

    INTCONbits.TMR0IF = 0;
    INTCONbits.TMR0IE = 1;

    INTCONbits.GIE = 1;

    // Liga Timer0
    T0CONbits.TMR0ON = 1;
}

/* =========================================================
   MEDICAO DAS GRANDEZAS
   ========================================================= */

void Medir_Grandezas(void)
{
    unsigned int leitura_tensao;
    unsigned int leitura_corrente;

    // Leitura dos canais analogicos
    leitura_tensao = adc_amostra(0);
    leitura_corrente = adc_amostra(1);

    // Tensao: 0 a 250,0 V
    tensao = (unsigned int)
             (((unsigned long)leitura_tensao * 2500UL) / 1023UL);

    // Corrente: 0 a 20,0 A
    corrente = (unsigned int)
               (((unsigned long)leitura_corrente * 200UL) / 1023UL);

    // Potencia em watts
    potencia = (unsigned int)
               (((unsigned long)tensao * corrente) / 100UL);
}

/* =========================================================
   CALCULO DA ENERGIA
   ========================================================= */

void Calcular_Energia(void)
{
    if (falha == 0)
    {
        energia_acumulada += potencia;

        // Limite aproximado de 99,9 kWh
        if (energia_acumulada > 3599964000UL)
        {
            energia_acumulada = 3599964000UL;
        }
    }
}

/* =========================================================
   VERIFICACAO DAS PROTECOES
   ========================================================= */

void Verificar_Protecao(void)
{
    falha = 0;

    if (tensao > LIMITE_TENSAO)
    {
        falha = 1;
    }

    if (corrente > LIMITE_CORRENTE)
    {
        falha = 1;
    }

    if (potencia > LIMITE_POTENCIA)
    {
        falha = 1;
    }

    if (falha)
    {
        RELE = 0;
        BUZZER = 1;
    }
    else
    {
        RELE = 1;
        BUZZER = 0;
    }
}

/* =========================================================
   ATUALIZACAO DO DISPLAY
   ========================================================= */

void Atualizar_Display(void)
{
    unsigned int valor;

    unsigned char d1;
    unsigned char d2;
    unsigned char d3;
    unsigned char identificador;

    unsigned char ponto = 0;

    switch (tela)
    {
        // TELA 1: TENSAO
        case 0:

            valor = tensao / 10;
            identificador = 1;

            break;

        // TELA 2: CORRENTE
        case 1:

            valor = corrente;
            identificador = 2;

            ponto = 0x02;

            break;

        // TELA 3: POTENCIA
        case 2:

            valor = potencia / 100;
            identificador = 3;

            ponto = 0x02;

            break;

        // TELA 4: ENERGIA
        case 3:

            valor = (unsigned int)
                    (energia_acumulada / 3600000UL);

            identificador = 4;

            ponto = 0x02;

            break;

        default:

            valor = 0;
            identificador = 1;

            break;
    }

    // Separa os tres digitos
    d1 = (valor / 100) % 10;
    d2 = (valor / 10) % 10;
    d3 = valor % 10;

    // Atualiza o buffer de forma protegida
    INTCONbits.GIE = 0;

    display_buffer[0] = d1;
    display_buffer[1] = d2;
    display_buffer[2] = d3;
    display_buffer[3] = identificador;

    display_ponto = ponto;

    INTCONbits.GIE = 1;
}

/* =========================================================
   BOTAO DE TROCA DAS TELAS
   ========================================================= */

void Verificar_Botao_Tela(void)
{
    static unsigned char estado_anterior = 0;
    unsigned char estado_atual;

    estado_atual = BOTAO_TELA;

    // Detecta borda de subida: botao pressionado
    if ((estado_atual == 1) && (estado_anterior == 0))
    {
        __delay_ms(30);

        if (BOTAO_TELA == 1)
        {
            tela++;

            if (tela >= 4)
            {
                tela = 0;
            }

            Atualizar_Display();
        }
    }

    estado_anterior = estado_atual;
}

/* =========================================================
   FUNCAO PRINCIPAL
   ========================================================= */

void main(void)
{
    Portas_Iniciar();

    adc_init();

    Timer0_Iniciar();

    Atualizar_Display();

    while (1)
    {
        Verificar_Botao_Tela();

        if (ticks_100ms > 0)
        {
            INTCONbits.GIE = 0;
            ticks_100ms--;
            INTCONbits.GIE = 1;

            Medir_Grandezas();

            Verificar_Protecao();

            Calcular_Energia();

            Atualizar_Display();
        }
    }
}
