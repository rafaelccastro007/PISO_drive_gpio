#!/bin/sh
set -e

mkdir -p resultados_repeticao

if [ -d /sys/module/bbbgpio ]; then
    echo 0 > /dev/bbbgpio
    rmmod bbbgpio
fi

insmod ./bbbgpio.ko irq_mode=0

./teste polling > resultados_repeticao/polling_sem_carga.csv 2> resultados_repeticao/polling_sem_carga_cpu.txt &
pid=$!

sleep 1

for i in $(seq 1 30); do
    echo 1 > /dev/bbbgpio
    sleep 1
    echo 0 > /dev/bbbgpio
    sleep 1
done

wait "$pid"

cat resultados_repeticao/polling_sem_carga.csv
cat resultados_repeticao/polling_sem_carga_cpu.txt