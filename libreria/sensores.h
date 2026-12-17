#ifndef SENSORES_H
#define SENSORES_H

#include "config.h"

// ==========================================
// ESTRUCTURA DE DATOS DEL SENSOR DE COLOR
// ==========================================

typedef struct
{
    uint16_t rojo;
    uint16_t verde;
    uint16_t azul;
    uint16_t claro;

} Color_t;

// ==========================================
// INICIALIZACION GENERAL
// ==========================================

void Sensores_Init(void);

// ==========================================
// SENSOR DE PRESENCIA FC-51
// ==========================================

bool Vaso_Presente(void);

// ==========================================
// CAUDALIMETRO YF-S201
// ==========================================

void Flujo_Init(void);
void Flujo_Interrupcion(void);
void Flujo_Reiniciar(void);

uint32_t Flujo_LeerPulsos(void);
uint32_t Flujo_LeerML(void);
uint32_t Flujo_MLaPulsos(uint16_t ml);

// ==========================================
// SENSOR DE COLOR TCS34725
// En esta placa se usa I2C por software:
// RB0 (pin fisico 33) = SDA; RB1 (pin 34) = SCL.
// ==========================================

bool Color_Init(void);
bool Color_Disponible(void);
bool Color_Leer(Color_t *color);

#endif
