#!/bin/bash

# Rutas a los archivos de configuración
MEMORIA="/home/utnso/tp-2025-1c-La-Br-jula-Binaria/memoria/Configs/configs.config"
CPU="/home/utnso/tp-2025-1c-La-Br-jula-Binaria/cpu/src/configs.config"
KERNEL="/home/utnso/tp-2025-1c-La-Br-jula-Binaria/kernel/src/Communication/configs.config"

# Validar argumento
if [ -z "$1" ]; then
    echo "Uso: $0 <numero_de_prueba>"
    exit 1
fi

# Configurar según número de prueba
case "$1" in
  1)
    # Prueba Planificación Corto Plazo
    echo "Aplicando configuración para prueba 1: Planificación Corto Plazo"
    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=4096/' "$MEMORIA"
    sed -i 's/^TAM_PAGINA=.*/TAM_PAGINA=64/' "$MEMORIA"
    sed -i 's/^ENTRADAS_POR_TABLA=.*/ENTRADAS_POR_TABLA=2/' "$MEMORIA"
    sed -i 's/^CANTIDAD_NIVELES=.*/CANTIDAD_NIVELES=2/' "$MEMORIA"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=500/' "$MEMORIA"
    sed -i 's/^RETARDO_SWAP=.*/RETARDO_SWAP=15000/' "$MEMORIA"

    sed -i 's/^ENTRADAS_TLB=.*/ENTRADAS_TLB=4/' "$CPU"
    sed -i 's/^REEMPLAZO_TLB=.*/REEMPLAZO_TLB=LRU/' "$CPU"
    sed -i 's/^ENTRADAS_CACHE=.*/ENTRADAS_CACHE=2/' "$CPU"
    sed -i 's/^REEMPLAZO_CACHE=.*/REEMPLAZO_CACHE=CLOCK/' "$CPU"
    sed -i 's/^RETARDO_CACHE=.*/RETARDO_CACHE=250/' "$CPU"

    sed -i 's/^ALGORITMO_CORTO_PLAZO=.*/ALGORITMO_CORTO_PLAZO=FIFO/' "$KERNEL"
    sed -i 's/^ALGORITMO_INGRESO_A_READY=.*/ALGORITMO_INGRESO_A_READY=FIFO/' "$KERNEL"
    sed -i 's/^ALFA=.*/ALFA=1/' "$KERNEL"
    sed -i 's/^ESTIMACION_INICIAL=.*/ESTIMACION_INICIAL=1000/' "$KERNEL"
    sed -i 's/^TIEMPO_SUSPENSION=.*/TIEMPO_SUSPENSION=120000/' "$KERNEL"
    ;;
  2)
    # Prueba Planificación Mediano/Largo Plazo
    echo "Aplicando configuración para prueba 2: Planificación Mediano/Largo Plazo"
    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=256/' "$MEMORIA"
    sed -i 's/^TAM_PAGINA=.*/TAM_PAGINA=16/' "$MEMORIA"
    sed -i 's/^ENTRADAS_POR_TABLA=.*/ENTRADAS_POR_TABLA=4/' "$MEMORIA"  
    sed -i 's/^CANTIDAD_NIVELES=.*/CANTIDAD_NIVELES=2/' "$MEMORIA"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=500/' "$MEMORIA"
    sed -i 's/^RETARDO_SWAP=.*/RETARDO_SWAP=3000/' "$MEMORIA"

    sed -i 's/^ENTRADAS_TLB=.*/ENTRADAS_TLB=4/' "$CPU"
    sed -i 's/^REEMPLAZO_TLB=.*/REEMPLAZO_TLB=LRU/' "$CPU"
    sed -i 's/^ENTRADAS_CACHE=.*/ENTRADAS_CACHE=2/' "$CPU"
    sed -i 's/^REEMPLAZO_CACHE=.*/REEMPLAZO_CACHE=CLOCK/' "$CPU"
    sed -i 's/^RETARDO_CACHE=.*/RETARDO_CACHE=250/' "$CPU"

    sed -i 's/^ALGORITMO_CORTO_PLAZO=.*/ALGORITMO_CORTO_PLAZO=FIFO/' "$KERNEL"
    sed -i 's/^ALGORITMO_INGRESO_A_READY=.*/ALGORITMO_INGRESO_A_READY=FIFO/' "$KERNEL"
    sed -i 's/^ALFA=.*/ALFA=1/' "$KERNEL"
    sed -i 's/^ESTIMACION_INICIAL=.*/ESTIMACION_INICIAL=10000/' "$KERNEL"
    sed -i 's/^TIEMPO_SUSPENSION=.*/TIEMPO_SUSPENSION=3000/' "$KERNEL"
    ;;
  3)
    # Prueba Memoria SWAP
    echo "Aplicando configuración para prueba 3: Memoria SWAP"
    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=512/' "$MEMORIA"
    sed -i 's/^TAM_PAGINA=.*/TAM_PAGINA=32/' "$MEMORIA"
    sed -i 's/^ENTRADAS_POR_TABLA=.*/ENTRADAS_POR_TABLA=32/' "$MEMORIA"  
    sed -i 's/^CANTIDAD_NIVELES=.*/CANTIDAD_NIVELES=1/' "$MEMORIA"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=500/' "$MEMORIA"
    sed -i 's/^RETARDO_SWAP=.*/RETARDO_SWAP=2500/' "$MEMORIA"

    sed -i 's/^ENTRADAS_TLB=.*/ENTRADAS_TLB=0/' "$CPU"
    sed -i 's/^REEMPLAZO_TLB=.*/REEMPLAZO_TLB=FIFO/' "$CPU"
    sed -i 's/^ENTRADAS_CACHE=.*/ENTRADAS_CACHE=0/' "$CPU"
    sed -i 's/^REEMPLAZO_CACHE=.*/REEMPLAZO_CACHE=CLOCK/' "$CPU"
    sed -i 's/^RETARDO_CACHE=.*/RETARDO_CACHE=250/' "$CPU"

    sed -i 's/^ALGORITMO_CORTO_PLAZO=.*/ALGORITMO_CORTO_PLAZO=FIFO/' "$KERNEL"
    sed -i 's/^ALGORITMO_INGRESO_A_READY=.*/ALGORITMO_INGRESO_A_READY=FIFO/' "$KERNEL"
    sed -i 's/^ALFA=.*/ALFA=1/' "$KERNEL"
    sed -i 's/^ESTIMACION_INICIAL=.*/ESTIMACION_INICIAL=10000/' "$KERNEL"
    sed -i 's/^TIEMPO_SUSPENSION=.*/TIEMPO_SUSPENSION=1000/' "$KERNEL"
    ;;
  4)
    # Prueba Memoria Cache
    echo "Aplicando configuración para prueba 4: Memoria CACHE"
    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=2048/' "$MEMORIA"
    sed -i 's/^TAM_PAGINA=.*/TAM_PAGINA=32/' "$MEMORIA"
    sed -i 's/^ENTRADAS_POR_TABLA=.*/ENTRADAS_POR_TABLA=4/' "$MEMORIA"  
    sed -i 's/^CANTIDAD_NIVELES=.*/CANTIDAD_NIVELES=3/' "$MEMORIA"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=500/' "$MEMORIA"
    sed -i 's/^RETARDO_SWAP=.*/RETARDO_SWAP=5000/' "$MEMORIA"

    sed -i 's/^ENTRADAS_TLB=.*/ENTRADAS_TLB=0/' "$CPU"
    sed -i 's/^REEMPLAZO_TLB=.*/REEMPLAZO_TLB=FIFO/' "$CPU"
    sed -i 's/^ENTRADAS_CACHE=.*/ENTRADAS_CACHE=2/' "$CPU"
    sed -i 's/^REEMPLAZO_CACHE=.*/REEMPLAZO_CACHE=CLOCK/' "$CPU"
    sed -i 's/^RETARDO_CACHE=.*/RETARDO_CACHE=250/' "$CPU"

    sed -i 's/^ALGORITMO_CORTO_PLAZO=.*/ALGORITMO_CORTO_PLAZO=FIFO/' "$KERNEL"
    sed -i 's/^ALGORITMO_INGRESO_A_READY=.*/ALGORITMO_INGRESO_A_READY=FIFO/' "$KERNEL"
    sed -i 's/^ALFA=.*/ALFA=1/' "$KERNEL"
    sed -i 's/^ESTIMACION_INICIAL=.*/ESTIMACION_INICIAL=10000/' "$KERNEL"
    sed -i 's/^TIEMPO_SUSPENSION=.*/TIEMPO_SUSPENSION=3000/' "$KERNEL"
    ;;
  5)
    # Prueba Memoria TLB
    echo "Aplicando configuración para prueba 5: Memoria TLB"
    sed -i 's/^TAM_MEMORIA=.*/TAM_MEMORIA=2048/' "$MEMORIA"
    sed -i 's/^TAM_PAGINA=.*/TAM_PAGINA=32/' "$MEMORIA"
    sed -i 's/^ENTRADAS_POR_TABLA=.*/ENTRADAS_POR_TABLA=4/' "$MEMORIA"  
    sed -i 's/^CANTIDAD_NIVELES=.*/CANTIDAD_NIVELES=3/' "$MEMORIA"
    sed -i 's/^RETARDO_MEMORIA=.*/RETARDO_MEMORIA=500/' "$MEMORIA"
    sed -i 's/^RETARDO_SWAP=.*/RETARDO_SWAP=5000/' "$MEMORIA"

    sed -i 's/^ENTRADAS_TLB=.*/ENTRADAS_TLB=4/' "$CPU"
    sed -i 's/^REEMPLAZO_TLB=.*/REEMPLAZO_TLB=FIFO/' "$CPU"
    sed -i 's/^ENTRADAS_CACHE=.*/ENTRADAS_CACHE=0/' "$CPU"
    sed -i 's/^REEMPLAZO_CACHE=.*/REEMPLAZO_CACHE=CLOCK/' "$CPU"
    sed -i 's/^RETARDO_CACHE=.*/RETARDO_CACHE=250/' "$CPU"

    sed -i 's/^ALGORITMO_CORTO_PLAZO=.*/ALGORITMO_CORTO_PLAZO=FIFO/' "$KERNEL"
    sed -i 's/^ALGORITMO_INGRESO_A_READY=.*/ALGORITMO_INGRESO_A_READY=FIFO/' "$KERNEL"
    sed -i 's/^ALFA=.*/ALFA=1/' "$KERNEL"
    sed -i 's/^ESTIMACION_INICIAL=.*/ESTIMACION_INICIAL=10000/' "$KERNEL"
    sed -i 's/^TIEMPO_SUSPENSION=.*/TIEMPO_SUSPENSION=3000/' "$KERNEL"    
    ;;
  *)
    echo "Número de prueba no reconocido."
    exit 1
    ;;
esac

echo "✔ Configuración actualizada correctamente."
