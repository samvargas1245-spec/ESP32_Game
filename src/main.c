// Librerias
#include <stdio.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_sys.h"
#include "esp_random.h"



//-----------------------------Definicion de PINES----------------------------------------
int filas [8] = {12,13,14,2,16,17,25,26};
int columnas [8] = {15,4,5,18,19,21,22,23}; // Definir que gpio controla cada linea fisica

#define boton_izq  32
#define boton_der 33

// -----------------------------------Variables--------------------------------------------
int fila_mete = 0;
int columna_mete = 0;
int hueco = 4;

//memoria
int izq_actual = 0;
int izq_anterior = 0;

int der_actual = 0;
int der_anterior = 0;

// Tiempo
int tiempo_anterior = 0;

//MATRIZ
int pantalla [8][8]; // Pantalla virtual

//Configurar Pines
void configurar_pines()
{
for (int i = 0; i < 8; i++)
{
 gpio_set_direction(filas[i],GPIO_MODE_OUTPUT);
 gpio_set_direction(columnas[i],GPIO_MODE_OUTPUT);

}
gpio_set_direction(boton_izq, GPIO_MODE_INPUT);
gpio_set_pull_mode(boton_izq, GPIO_PULLUP_ONLY); // para no colocarle resistencias al boton

gpio_set_direction(boton_der, GPIO_MODE_INPUT);
gpio_set_pull_mode(boton_der, GPIO_PULLUP_ONLY);
}


// ------------------------------------MATRIZ------------------------------------------------


//Apagar todo (evita errores visuales)
void apagar_todo()
{
    for (int i = 0; i < 8; i++)
    {
        gpio_set_level(filas[i], 0);    // HIGH = fila inactiva (cátodo)
        gpio_set_level(columnas[i], 1); // LOW  = columna apagada (ánodo)
    }
}


void mostrar_fila(int fila)
{
    // 1. Apagar filas primero
    for (int i = 0; i < 8; i++)
        gpio_set_level(filas[i], 0);

    esp_rom_delay_us(50); // 50 microsegundos reales

    // 2. Apagar columnas
    for (int i = 0; i < 8; i++)
        gpio_set_level(columnas[i], 1);

    esp_rom_delay_us(50); // 50 microsegundos reales

    // 3. Activar nueva fila y columnas
    gpio_set_level(filas[fila], 1);
    for (int col = 0; col < 8; col++)
    {
        gpio_set_level(columnas[col], !pantalla[fila][col]);
    }

    esp_rom_delay_us(2000); // 2ms de encendido
}

// Limpiar Pantalla
void limpiar_pantalla()
{
    for (int i = 0; i < 8; i++)
    {
        for (int j = 0; j < 8; j++)
        {
            pantalla[i][j] = 1; 
        }
    }
}

// Ganaste 
void victoria()
{
    int temp[8][8] = {
        {1,1,1,1,1,1,1,1},  // · · · · · · · ·
        {1,0,0,1,1,0,0,1},  // · ✦ ✦ · · ✦ ✦ ·  (ojos)
        {1,0,0,1,1,0,0,1},  // · ✦ ✦ · · ✦ ✦ ·  (ojos)
        {1,1,1,1,1,1,1,1},  // · · · · · · · ·
        {1,1,1,1,1,1,1,1},  // · · · · · · · ·
        {1,0,1,1,1,1,0,1},  // · ✦ · · · · ✦ ·  (boca)
        {1,1,0,0,0,0,1,1},  // · · ✦ ✦ ✦ ✦ · ·  (boca)
        {1,1,1,1,1,1,1,1},
    };
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            pantalla[i][j] = temp[i][j];
}
// perdiste
void derrota()
{
    int temp[8][8] = {
        {1,1,1,1,1,1,1,1},  // · · · · · · · ·
        {1,0,0,1,1,0,0,1},  // · ✦ ✦ · · ✦ ✦ ·  (ojos)
        {1,0,0,1,1,0,0,1},  // · ✦ ✦ · · ✦ ✦ ·  (ojos)
        {1,1,1,1,1,1,1,1},  // · · · · · · · ·
        {1,1,1,1,1,1,1,1},  // · · · · · · · ·
        {1,1,0,0,0,0,1,1},  // · · ✦ ✦ ✦ ✦ · ·  
        {1,0,1,1,1,1,0,1},  // · ✦ · · · · ✦ ·  (boca)
        {1,1,1,1,1,1,1,1},  // · · · · · · · · (boca)
    };
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            pantalla[i][j] = temp[i][j];
}

// -----------------------------
// Programa principal
// -----------------------------


void app_main()
{
    configurar_pines();
    while(1)
    {
        // 1. Leer botones 
        izq_actual = gpio_get_level(boton_izq);
        der_actual = gpio_get_level(boton_der);

        // 2. Flanco de subida (detectar cuando se presiono el boton)
        if (izq_actual != izq_anterior && izq_actual == 0) // negativo por el pull_mode
        {
            columna_mete--;
        }

        if (der_actual != der_anterior && der_actual == 0) // negativo por el pull_mode
        {
            columna_mete++;
        }
        izq_anterior = izq_actual;
        der_anterior = der_actual;

        // 3. Limites (Que pasa si se sale de la matriz)
        if (columna_mete < 0) columna_mete = 0;
        if (columna_mete > 7) columna_mete = 7;

        // 4. Caida del meteorito
        int tiempo_actual = xTaskGetTickCount();
        int velocidad = 200;

        if (tiempo_actual - tiempo_anterior > velocidad)
        {
            fila_mete++;
            tiempo_anterior = tiempo_actual;
           
        }

        // 5. Choque del meteorito
        if (fila_mete == 7)
        {
            if (columna_mete == hueco || columna_mete == hueco + 1)
            {
                victoria();
                int inicio = xTaskGetTickCount();
                while (xTaskGetTickCount() - inicio < pdMS_TO_TICKS(3000))
                {
                    for (int fila = 0; fila < 8; fila++)
                    {
                        mostrar_fila(fila);
                    }
                }
            
            }
            else
            {
                derrota();
                int inicio = xTaskGetTickCount();
                while (xTaskGetTickCount() - inicio < pdMS_TO_TICKS(3000))
                {
                    for (int fila = 0; fila < 8; fila++)
                    {
                        mostrar_fila(fila);
                    }
                }
                velocidad = 200;
            }
    
            //reiniciar
            fila_mete = 0;
            columna_mete = esp_random() % 8;
            hueco = esp_random() % 7;
        }

        // 6. Dibujarlo
        limpiar_pantalla();

        //meteorito
        pantalla[fila_mete][columna_mete] = 0;

        //piso
        for (int i = 0; i < 8; i++)
        {
            pantalla[7][i] = 0;

        }
        pantalla [7][hueco] = 1;
        pantalla [7][hueco + 1] = 1;

        // multiplexado
        for (int fila = 0; fila < 8; fila++)
        {
            mostrar_fila(fila);
        }
    }
}

