#ifndef DISPENSADOR_H
#define DISPENSADOR_H

#include "config.h"
#include "sensores.h"

// ==========================================
// MASCARAS DE SELECCION DE SABORES
// ==========================================

#define SABOR_1 0x01
#define SABOR_2 0x02
#define SABOR_3 0x04

// ==========================================
// ESTADOS DEL DISPENSADOR
// ==========================================

typedef enum
{
    DISP_OK = 0,
    DISP_SIN_VASO,
    DISP_SIN_FLUJO,
    DISP_TIEMPO_EXCEDIDO,
    DISP_ERROR_SELECCION

} EstadoDispensador_t;

// ==========================================
// FUNCIONES GENERALES
// ==========================================

void Dispensador_Init(void);
void Dispensador_Detener(void);

// ==========================================
// CONTROL DE BOMBAS Y VALVULAS
// ==========================================

void Bomba_Encender(uint8_t numero);
void Bomba_Apagar(uint8_t numero);

void Valvula_Abrir(uint8_t numero);
void Valvula_Cerrar(uint8_t numero);

// ==========================================
// FUNCIONES DE DISPENSADO
// ==========================================

uint8_t Dispensador_ContarSabores(uint8_t sabores);

EstadoDispensador_t Dispensador_Servir(
    uint16_t volumen_ml,
    uint8_t sabores
);

#endif