#include "sensores.h"

// ==========================================
// VARIABLES INTERNAS
// ==========================================

static volatile uint32_t pulsos_flujo = 0;
static bool color_disponible = false;

// ==========================================
// SENSOR DE PRESENCIA FC-51
// ==========================================

bool Vaso_Presente(void)
{
    return (SENSOR_VASO == VASO_DETECTADO);
}

// ==========================================
// CAUDALIMETRO YF-S201 - INT2
// ==========================================

void Flujo_Init(void)
{
    TRISBbits.TRISB2 = 1;

    pulsos_flujo = 0;

    // Deshabilitar prioridades
    RCONbits.IPEN = 0;

    // Interrupcion por flanco ascendente
    INTCON2bits.INTEDG2 = 1;

    // Limpiar bandera
    INTCON3bits.INT2IF = 0;

    // Habilitar interrupcion INT2
    INTCON3bits.INT2IE = 1;

    // Habilitar interrupciones globales
    INTCONbits.GIE = 1;
}

void Flujo_Interrupcion(void)
{
    if (INTCON3bits.INT2IF &&
        INTCON3bits.INT2IE)
    {
        INTCON3bits.INT2IF = 0;
        pulsos_flujo++;
    }
}

void Flujo_Reiniciar(void)
{
    uint8_t estado = INTCONbits.GIE;

    INTCONbits.GIE = 0;

    pulsos_flujo = 0;
    INTCON3bits.INT2IF = 0;

    INTCONbits.GIE = estado;
}

uint32_t Flujo_LeerPulsos(void)
{
    uint32_t resultado;
    uint8_t estado = INTCONbits.GIE;

    INTCONbits.GIE = 0;

    resultado = pulsos_flujo;

    INTCONbits.GIE = estado;

    return resultado;
}

uint32_t Flujo_LeerML(void)
{
    return (Flujo_LeerPulsos() * 1000UL)
           / PULSOS_POR_LITRO;
}

uint32_t Flujo_MLaPulsos(uint16_t ml)
{
    return (((uint32_t)ml * PULSOS_POR_LITRO)
            + 500UL) / 1000UL;
}

// ==========================================
// I2C POR SOFTWARE EN RB0 (SDA) Y RB1 (SCL)
// Las lineas se manejan en drenador abierto:
// TRIS=1 libera la linea; TRIS=0 la lleva a 0.
// Requiere pull-ups externas o del modulo.
// ==========================================

#if USAR_SENSOR_COLOR

#define I2C_ESPERA_US       (1000000UL / (2UL * I2C_FRECUENCIA))
#define I2C_TIMEOUT_CICLOS  1000U

static void I2C_SDA_Liberar(void)
{
    LATBbits.LATB0 = 0;
    I2C_SDA_TRIS = 1;
}

static void I2C_SDA_Bajo(void)
{
    LATBbits.LATB0 = 0;
    I2C_SDA_TRIS = 0;
}

static void I2C_SCL_Liberar(void)
{
    LATBbits.LATB1 = 0;
    I2C_SCL_TRIS = 1;
}

static void I2C_SCL_Bajo(void)
{
    LATBbits.LATB1 = 0;
    I2C_SCL_TRIS = 0;
}

static void I2C_Init(void)
{
    // Mantener ambas salidas en cero y liberar las lineas.
    // Nunca se conduce un nivel alto desde el PIC.
    I2C_SDA_Liberar();
    I2C_SCL_Liberar();
}

static bool I2C_Esperar(void)
{
    uint16_t timeout = I2C_TIMEOUT_CICLOS;

    // Permitir que el esclavo estire el reloj.
    while (I2C_SCL == 0)
    {
        if (timeout == 0)
            return false;

        timeout--;
        __delay_us(I2C_ESPERA_US);
    }

    return true;
}

static bool I2C_Start(void)
{
    I2C_SDA_Liberar();
    I2C_SCL_Liberar();

    if (!I2C_Esperar())
        return false;

    __delay_us(I2C_ESPERA_US);

    // Un SDA bajo con SCL alto indica que el bus esta ocupado.
    if (I2C_SDA == 0)
        return false;

    I2C_SDA_Bajo();
    __delay_us(I2C_ESPERA_US);
    I2C_SCL_Bajo();

    return true;
}

static bool I2C_Restart(void)
{
    I2C_SDA_Liberar();
    I2C_SCL_Liberar();

    if (!I2C_Esperar())
        return false;

    __delay_us(I2C_ESPERA_US);
    I2C_SDA_Bajo();
    __delay_us(I2C_ESPERA_US);
    I2C_SCL_Bajo();

    return true;
}

static bool I2C_Stop(void)
{
    I2C_SCL_Bajo();
    I2C_SDA_Bajo();
    __delay_us(I2C_ESPERA_US);
    I2C_SCL_Liberar();

    if (!I2C_Esperar())
    {
        I2C_SDA_Liberar();
        return false;
    }

    __delay_us(I2C_ESPERA_US);
    I2C_SDA_Liberar();
    __delay_us(I2C_ESPERA_US);

    return (I2C_SDA != 0);
}

static bool I2C_Escribir(uint8_t dato)
{
    uint8_t i;
    uint16_t timeout;

    for (i = 0; i < 8; i++)
    {
        I2C_SCL_Bajo();

        if (dato & 0x80)
            I2C_SDA_Liberar();
        else
            I2C_SDA_Bajo();

        __delay_us(I2C_ESPERA_US);
        I2C_SCL_Liberar();

        timeout = I2C_TIMEOUT_CICLOS;
        while (I2C_SCL == 0)
        {
            if (timeout == 0)
                return false;

            timeout--;
            __delay_us(I2C_ESPERA_US);
        }

        __delay_us(I2C_ESPERA_US);
        dato <<= 1;
    }

    // El esclavo confirma llevando SDA a cero durante el noveno pulso.
    I2C_SCL_Bajo();
    I2C_SDA_Liberar();
    __delay_us(I2C_ESPERA_US);
    I2C_SCL_Liberar();

    timeout = I2C_TIMEOUT_CICLOS;
    while (I2C_SCL == 0)
    {
        if (timeout == 0)
            return false;

        timeout--;
        __delay_us(I2C_ESPERA_US);
    }

    __delay_us(I2C_ESPERA_US);
    i = (I2C_SDA == 0);
    I2C_SCL_Bajo();

    return (i != 0);
}

static bool I2C_Leer(uint8_t *dato, bool ack)
{
    uint8_t i;
    uint8_t recibido = 0;
    uint16_t timeout;

    if (dato == 0)
        return false;

    I2C_SDA_Liberar();

    for (i = 0; i < 8; i++)
    {
        I2C_SCL_Bajo();
        __delay_us(I2C_ESPERA_US);
        I2C_SCL_Liberar();

        timeout = I2C_TIMEOUT_CICLOS;
        while (I2C_SCL == 0)
        {
            if (timeout == 0)
                return false;

            timeout--;
            __delay_us(I2C_ESPERA_US);
        }

        __delay_us(I2C_ESPERA_US);
        recibido <<= 1;
        if (I2C_SDA)
            recibido |= 1;
    }

    // El maestro envia ACK salvo despues del ultimo byte.
    I2C_SCL_Bajo();
    if (ack)
        I2C_SDA_Bajo();
    else
        I2C_SDA_Liberar();

    __delay_us(I2C_ESPERA_US);
    I2C_SCL_Liberar();

    timeout = I2C_TIMEOUT_CICLOS;
    while (I2C_SCL == 0)
    {
        if (timeout == 0)
            return false;

        timeout--;
        __delay_us(I2C_ESPERA_US);
    }

    __delay_us(I2C_ESPERA_US);
    I2C_SCL_Bajo();
    I2C_SDA_Liberar();

    *dato = recibido;
    return true;
}

// ==========================================
// REGISTROS DEL TCS34725
// ==========================================

#define TCS_COMMAND 0x80
#define TCS_AUTO_INC 0x20

#define TCS_ENABLE  0x00
#define TCS_ATIME   0x01
#define TCS_CONTROL 0x0F
#define TCS_ID      0x12
#define TCS_STATUS  0x13
#define TCS_CDATAL  0x14

static bool TCS_EscribirRegistro(uint8_t reg,
                                 uint8_t dato)
{
    bool correcto;

    correcto =
        I2C_Start() &&
        I2C_Escribir(TCS34725_ADDR << 1) &&
        I2C_Escribir(TCS_COMMAND | reg) &&
        I2C_Escribir(dato);

    if (!I2C_Stop())
        correcto = false;

    if (!correcto)
        I2C_Init();

    return correcto;
}

static bool TCS_LeerRegistros(uint8_t reg,
                              uint8_t *datos,
                              uint8_t cantidad)
{
    uint8_t i;

    bool correcto =
        I2C_Start() &&
        I2C_Escribir(TCS34725_ADDR << 1) &&
        I2C_Escribir(TCS_COMMAND |
                     TCS_AUTO_INC | reg) &&
        I2C_Restart() &&
        I2C_Escribir((TCS34725_ADDR << 1) | 1);

    if (correcto)
    {
        for (i = 0; i < cantidad; i++)
        {
            if (!I2C_Leer(&datos[i],
                         i < (cantidad - 1)))
            {
                correcto = false;
                break;
            }
        }
    }

    if (!I2C_Stop())
        correcto = false;

    if (!correcto)
        I2C_Init();

    return correcto;
}

#endif

// ==========================================
// INICIALIZACION DEL SENSOR DE COLOR
// ==========================================

bool Color_Init(void)
{
    color_disponible = false;

#if USAR_SENSOR_COLOR

    uint8_t id;

    I2C_Init();

    if (!TCS_LeerRegistros(TCS_ID, &id, 1))
        return false;

    // Identificacion del TCS34725
    if (id != 0x44 && id != 0x4D)
        return false;

    // Tiempo de integracion: 50.4 ms
    if (!TCS_EscribirRegistro(TCS_ATIME, 0xEB))
        return false;

    // Ganancia de 4X
    if (!TCS_EscribirRegistro(TCS_CONTROL, 0x01))
        return false;

    // Encender sensor
    if (!TCS_EscribirRegistro(TCS_ENABLE, 0x01))
        return false;

    __delay_ms(3);

    // Habilitar conversion de color
    if (!TCS_EscribirRegistro(TCS_ENABLE, 0x03))
        return false;

    __delay_ms(60);

    color_disponible = true;

#endif

    return color_disponible;
}

bool Color_Disponible(void)
{
    return color_disponible;
}

// ==========================================
// LECTURA DE COLOR RGBC
// ==========================================

bool Color_Leer(Color_t *color)
{
#if USAR_SENSOR_COLOR

    uint8_t datos[8];
    uint8_t estado;

    if (!color_disponible || color == 0)
        return false;

    if (!TCS_LeerRegistros(TCS_STATUS, &estado, 1))
    {
        color_disponible = false;
        return false;
    }

    // Verificar que exista una lectura valida
    if (!(estado & 0x01))
        return false;

    if (!TCS_LeerRegistros(TCS_CDATAL, datos, 8))
    {
        color_disponible = false;
        return false;
    }

    color->claro =
        ((uint16_t)datos[1] << 8) | datos[0];

    color->rojo =
        ((uint16_t)datos[3] << 8) | datos[2];

    color->verde =
        ((uint16_t)datos[5] << 8) | datos[4];

    color->azul =
        ((uint16_t)datos[7] << 8) | datos[6];

    return true;

#else

    return false;

#endif
}

// ==========================================
// INICIALIZACION GENERAL DE LOS SENSORES
// ==========================================

void Sensores_Init(void)
{
    TRISAbits.TRISA1 = 1;

    Flujo_Init();

    Color_Init();
}
