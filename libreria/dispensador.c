#include "dispensador.h"

// ==========================================
// PARAMETROS INTERNOS
// ==========================================

#define INTERVALO_CONTROL_MS 10UL
#define APERTURA_VALVULA_MS  200U
#define CIERRE_VALVULA_MS    100U

// ==========================================
// CONTROL DE BOMBAS R385
// ==========================================

void Bomba_Encender(uint8_t numero)
{
    switch (numero)
    {
        case 1:
            BOMBA1 = ACTUADOR_ON;
            break;

        case 2:
            BOMBA2 = ACTUADOR_ON;
            break;

        case 3:
            BOMBA3 = ACTUADOR_ON;
            break;

        default:
            break;
    }
}

void Bomba_Apagar(uint8_t numero)
{
    switch (numero)
    {
        case 1:
            BOMBA1 = ACTUADOR_OFF;
            break;

        case 2:
            BOMBA2 = ACTUADOR_OFF;
            break;

        case 3:
            BOMBA3 = ACTUADOR_OFF;
            break;

        default:
            break;
    }
}

// ==========================================
// CONTROL DE ELECTROVALVULAS
// ==========================================

void Valvula_Abrir(uint8_t numero)
{
    switch (numero)
    {
        case 1:
            VALVULA1 = ACTUADOR_ON;
            break;

        case 2:
            VALVULA2 = ACTUADOR_ON;
            break;

        case 3:
            VALVULA3 = ACTUADOR_ON;
            break;

        default:
            break;
    }
}

void Valvula_Cerrar(uint8_t numero)
{
    switch (numero)
    {
        case 1:
            VALVULA1 = ACTUADOR_OFF;
            break;

        case 2:
            VALVULA2 = ACTUADOR_OFF;
            break;

        case 3:
            VALVULA3 = ACTUADOR_OFF;
            break;

        default:
            break;
    }
}

// ==========================================
// DETENCION GENERAL
// ==========================================

void Dispensador_Detener(void)
{
    // Primero apagar todas las bombas
    BOMBA1 = ACTUADOR_OFF;
    BOMBA2 = ACTUADOR_OFF;
    BOMBA3 = ACTUADOR_OFF;

    // Despues cerrar todas las valvulas
    VALVULA1 = ACTUADOR_OFF;
    VALVULA2 = ACTUADOR_OFF;
    VALVULA3 = ACTUADOR_OFF;
}

// ==========================================
// INICIALIZACION
// ==========================================

void Dispensador_Init(void)
{
    Dispensador_Detener();

    TRISCbits.TRISC0 = 0;
    TRISCbits.TRISC1 = 0;
    TRISCbits.TRISC2 = 0;

    TRISCbits.TRISC6 = 0;
    TRISCbits.TRISC7 = 0;
    TRISAbits.TRISA2 = 0;
}

// ==========================================
// CONTAR SABORES SELECCIONADOS
// ==========================================

uint8_t Dispensador_ContarSabores(uint8_t sabores)
{
    uint8_t cantidad = 0;

    if (sabores & SABOR_1)
        cantidad++;

    if (sabores & SABOR_2)
        cantidad++;

    if (sabores & SABOR_3)
        cantidad++;

    return cantidad;
}

// ==========================================
// ESPERA CON SUPERVISION DEL VASO
// ==========================================

static bool EsperarConVaso(uint16_t tiempo_ms)
{
    while (tiempo_ms > 0)
    {
        if (!Vaso_Presente())
        {
            Dispensador_Detener();
            return false;
        }

        __delay_ms(1);
        tiempo_ms--;
    }

    if (!Vaso_Presente())
    {
        Dispensador_Detener();
        return false;
    }

    return true;
}

// ==========================================
// SERVIR UN SABOR
// ==========================================

static EstadoDispensador_t ServirSabor(
    uint8_t sabor,
    uint32_t pulsos_objetivo,
    uint32_t *tiempo_total)
{
    uint32_t pulsos_actuales = 0;
    uint32_t pulsos_anteriores = 0;
    uint32_t tiempo_sin_flujo = 0;

    if (!Vaso_Presente())
    {
        Dispensador_Detener();
        return DISP_SIN_VASO;
    }

    if (pulsos_objetivo == 0)
        return DISP_OK;

    // Reiniciar contador del caudalimetro
    Flujo_Reiniciar();

    // Abrir primero la electrovalvula
    Valvula_Abrir(sabor);

    if (!EsperarConVaso(APERTURA_VALVULA_MS))
        return DISP_SIN_VASO;

    // Encender la bomba correspondiente
    Bomba_Encender(sabor);

    // Controlar el volumen dispensado
    while (1)
    {
        // Seguridad: verificar vaso
        if (!Vaso_Presente())
        {
            Dispensador_Detener();
            return DISP_SIN_VASO;
        }

        pulsos_actuales = Flujo_LeerPulsos();

        // Comprobar volumen objetivo
        if (pulsos_actuales >= pulsos_objetivo)
            break;

        // Comprobar circulacion del liquido
        if (pulsos_actuales != pulsos_anteriores)
        {
            tiempo_sin_flujo = 0;
            pulsos_anteriores = pulsos_actuales;
        }

        if (tiempo_sin_flujo >= TIMEOUT_FLUJO_MS)
        {
            Dispensador_Detener();
            return DISP_SIN_FLUJO;
        }

        // Limite general de funcionamiento
        if (*tiempo_total >= TIMEOUT_DISPENSADO_MS)
        {
            Dispensador_Detener();
            return DISP_TIEMPO_EXCEDIDO;
        }

        __delay_ms(10);

        tiempo_sin_flujo += INTERVALO_CONTROL_MS;
        *tiempo_total += INTERVALO_CONTROL_MS;
    }

    // Apagar primero la bomba
    Bomba_Apagar(sabor);

    // Esperar antes de cerrar la valvula
    if (!EsperarConVaso(CIERRE_VALVULA_MS))
        return DISP_SIN_VASO;

    Valvula_Cerrar(sabor);

    return DISP_OK;
}

// ==========================================
// DISPENSADO GENERAL Y MEZCLA DE SABORES
// ==========================================

EstadoDispensador_t Dispensador_Servir(
    uint16_t volumen_ml,
    uint8_t sabores)
{
    uint8_t cantidad;
    uint8_t sabor;
    uint8_t mascara;

    uint32_t pulsos_totales;
    uint32_t pulsos_por_sabor;
    uint32_t pulsos_restantes;
    uint32_t pulsos_objetivo;
    uint32_t tiempo_total = 0;

    EstadoDispensador_t estado;

    Dispensador_Detener();

    // Validar seleccion
    if ((sabores & 0xF8) != 0 ||
        volumen_ml == 0)
    {
        return DISP_ERROR_SELECCION;
    }

    cantidad = Dispensador_ContarSabores(sabores);

    if (cantidad == 0)
        return DISP_ERROR_SELECCION;

    if (!Vaso_Presente())
        return DISP_SIN_VASO;

    // Convertir volumen total a pulsos
    pulsos_totales = Flujo_MLaPulsos(volumen_ml);

    // Repartir pulsos entre los sabores
    pulsos_por_sabor = pulsos_totales / cantidad;
    pulsos_restantes = pulsos_totales % cantidad;

    // Servir los sabores consecutivamente
    for (sabor = 1; sabor <= 3; sabor++)
    {
        mascara = (uint8_t)(1U << (sabor - 1));

        if (sabores & mascara)
        {
            pulsos_objetivo = pulsos_por_sabor;

            // Distribuir pulsos sobrantes
            if (pulsos_restantes > 0)
            {
                pulsos_objetivo++;
                pulsos_restantes--;
            }

            estado = ServirSabor(
                sabor,
                pulsos_objetivo,
                &tiempo_total
            );

            if (estado != DISP_OK)
            {
                Dispensador_Detener();
                return estado;
            }

            if (!EsperarConVaso(
                    PAUSA_ENTRE_SABORES_MS))
            {
                return DISP_SIN_VASO;
            }
        }
    }

    Dispensador_Detener();

    return DISP_OK;
}