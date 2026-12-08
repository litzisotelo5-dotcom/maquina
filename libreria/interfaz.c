#include "interfaz.h"

// ==========================================
// VARIABLES INTERNAS
// ==========================================

static Boton_t ultimo_boton = BOTON_NINGUNO;

// ==========================================
// CONTROL DEL LCD EN 4 BITS
// ==========================================

static void LCD_Pulso(void)
{
    LCD_EN = 1;
    __delay_us(2);

    LCD_EN = 0;
    __delay_us(50);
}

static void LCD_Enviar4Bits(uint8_t dato)
{
    LCD_D4 = (dato >> 0) & 0x01;
    LCD_D5 = (dato >> 1) & 0x01;
    LCD_D6 = (dato >> 2) & 0x01;
    LCD_D7 = (dato >> 3) & 0x01;

    LCD_Pulso();
}

void LCD_Comando(uint8_t comando)
{
    LCD_RS = 0;

    LCD_Enviar4Bits(comando >> 4);
    LCD_Enviar4Bits(comando & 0x0F);

    if (comando == 0x01 || comando == 0x02)
    {
        __delay_ms(2);
    }
}

void LCD_Caracter(char caracter)
{
    LCD_RS = 1;

    LCD_Enviar4Bits((uint8_t)caracter >> 4);
    LCD_Enviar4Bits((uint8_t)caracter & 0x0F);
}

void LCD_Init(void)
{
    LCD_RS = 0;
    LCD_EN = 0;

    __delay_ms(50);

    // Secuencia de inicializacion HD44780

    LCD_Enviar4Bits(0x03);
    __delay_ms(5);

    LCD_Enviar4Bits(0x03);
    __delay_us(150);

    LCD_Enviar4Bits(0x03);
    __delay_us(150);

    LCD_Enviar4Bits(0x02);

    // Modo de 4 bits, dos filas
    LCD_Comando(0x28);

    // Pantalla apagada
    LCD_Comando(0x08);

    // Limpiar pantalla
    LCD_Comando(0x01);

    // Incremento automatico del cursor
    LCD_Comando(0x06);

    // Pantalla encendida, cursor apagado
    LCD_Comando(0x0C);
}

void LCD_Limpiar(void)
{
    LCD_Comando(0x01);
}

void LCD_Posicion(uint8_t fila, uint8_t columna)
{
    uint8_t direccion;

    if (fila < 1 || fila > 2 ||
        columna < 1 || columna > 16)
    {
        return;
    }

    if (fila == 1)
    {
        direccion = 0x80;
    }
    else
    {
        direccion = 0xC0;
    }

    direccion += columna - 1;

    LCD_Comando(direccion);
}

void LCD_Texto(const char *texto)
{
    while (*texto != '\0')
    {
        LCD_Caracter(*texto);
        texto++;
    }
}

// ==========================================
// CONTROL DE LOS BOTONES
// ==========================================

void Botones_Init(void)
{
    ultimo_boton = BOTON_NINGUNO;
}

static Boton_t Botones_Estado(void)
{
    if (BTN_CHICO == BOTON_PRESIONADO)
        return BOTON_CHICO;

    if (BTN_MEDIANO == BOTON_PRESIONADO)
        return BOTON_MEDIANO;

    if (BTN_GRANDE == BOTON_PRESIONADO)
        return BOTON_GRANDE;

    if (BTN_SABOR1 == BOTON_PRESIONADO)
        return BOTON_SABOR1;

    if (BTN_SABOR2 == BOTON_PRESIONADO)
        return BOTON_SABOR2;

    if (BTN_SABOR3 == BOTON_PRESIONADO)
        return BOTON_SABOR3;

    if (BTN_CONFIRMAR == BOTON_PRESIONADO)
        return BOTON_CONFIRMAR;

    return BOTON_NINGUNO;
}

Boton_t Botones_Leer(void)
{
    Boton_t actual = Botones_Estado();

    // No repetir si sigue presionado
    if (actual == ultimo_boton)
    {
        return BOTON_NINGUNO;
    }

    // Antirrebote
    __delay_ms(ANTIRREBOTE_MS);

    if (actual != Botones_Estado())
    {
        return BOTON_NINGUNO;
    }

    ultimo_boton = actual;

    return actual;
}

// ==========================================
// INTERFAZ GENERAL
// ==========================================

void Interfaz_Init(void)
{
    LCD_Init();
    Botones_Init();
}

void Interfaz_Mensaje(const char *linea1,
                      const char *linea2)
{
    uint8_t i;

    LCD_Limpiar();

    LCD_Posicion(1, 1);

    for (i = 0; i < 16 && linea1[i] != '\0'; i++)
    {
        LCD_Caracter(linea1[i]);
    }

    LCD_Posicion(2, 1);

    for (i = 0; i < 16 && linea2[i] != '\0'; i++)
    {
        LCD_Caracter(linea2[i]);
    }
}