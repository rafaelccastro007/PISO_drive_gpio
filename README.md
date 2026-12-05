# Driver GPIO – BeagleBone Black

## Descrição

Projeto desenvolvido para a disciplina de PISO do curso de Engenharia de Computação da UFC – Campus Quixadá.

Consiste na implementação de um driver de caractere para o kernel Linux, utilizando GPIOs da BeagleBone Black para comparar o desempenho entre interrupção e polling, considerando a latência e o consumo de CPU com e sem carga no sistema.

## Pinagem

| Pino | GPIO | Função |
|---|---|---|
| P8_12 | GPIO 44 | Saída digital |
| P8_16 | GPIO 46 | Entrada digital |
| P9_1 | GND | Terra do circuito do LED |

## Circuito Loopback GPIO

O circuito consiste na conexão do GPIO 44 ao GPIO 46 através de um resistor de 1 kΩ.

Essa configuração permite gerar estímulos elétricos automaticamente, dispensando o acionamento manual de um botão durante os experimentos.

O LED é conectado ao GPIO 44 através de um resistor em série de 330 Ω, permitindo visualizar as mudanças de estado da saída.

```text
P8_12 ──────[ 1 kΩ ]────── P8_16
   │
 [330 Ω]
   │
  LED
   │
  GND
```

Foram coletadas 120 amostras de latência, distribuídas entre quatro cenários experimentais: interrupção e polling, ambos com e sem carga artificial na CPU.