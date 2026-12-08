#ifndef INTERFAZ_H
#define INTERFAZ_H

#include "config.h"

// ==========================================
// IDENTIFICACION DE LOS BOTONES
// ==========================================

typedef enum
{
    BOTON_NINGUNO = 0,
    BOTON_CHICO,
    BOTON_MEDIANO,
    BOTON_GRANDE,
    BOTON_SABOR1,
    BOTON_SABOR2,
    BOTON_SABOR3,
    BOTON_CONFIRMAR

} Boton_t;

// ==========================================
// FUNCIONES DEL LCD
// ==========================================

void LCD_Init(void);
void LCD_Comando(uint8_t comando);
void LCD_Caracter(char caracter);
void LCD_Texto(const char *texto);
void LCD_Limpiar(void);
void LCD_Posicion(uint8_t fila, uint8_t columna);

// ==========================================
// FUNCIONES DE LOS BOTONES
// ==========================================

void Botones_Init(void);
Boton_t Botones_Leer(void);

// ==========================================
// FUNCIONES DE INTERFAZ
// ==========================================

void Interfaz_Init(void);

void Interfaz_Mensaje(const char *linea1,
                      const char *linea2);

#endif