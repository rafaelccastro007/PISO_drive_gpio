
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <sys/ioctl.h>

#include "bbbgpio.h"

#define SAMPLES 30

/** @brief Retorna o tempo em nanossegundos. */
static uint64_t now(clockid_t clock)
{
    struct timespec ts;
    clock_gettime(clock, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + ts.tv_nsec;
}

/** @brief Aguarda um nivel logico por polling. */
static int wait_level(int fd, int level)
{
    __u32 value;
    uint64_t start = now(CLOCK_MONOTONIC);

    do {
        if (ioctl(fd, GET_BUTTON, &value) < 0)
            return -1;
        if (value == level)
            return 0;

        usleep(1000);
    } while (now(CLOCK_MONOTONIC) - start < 5000000000ULL);

    return -1;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        printf("Uso: %s read|poll|state|irq|polling\n", argv[0]);
        return 1;
    }

    int fd = open(DEVICE_PATH, O_RDONLY);

    if (fd < 0) {
        perror("open");
        return 1;
    }

    char value;
    __u32 state;
    __u64 start;

    struct pollfd pfd = {fd, POLLIN, 0};

    int ret = 0;
    int polling = !strcmp(argv[1], "polling");
    int irq = !strcmp(argv[1], "irq");

    if (!strcmp(argv[1], "read")) {
        printf("Aguardando botao...\n");
        ret = read(fd, &value, 1) == 1 ? 0 : -1;

    } else if (!strcmp(argv[1], "poll")) {
        printf("Aguardando evento...\n");
        ret = poll(&pfd, 1, -1) > 0 &&
              (pfd.revents & POLLIN) &&
              read(fd, &value, 1) == 1 ? 0 : -1;

    } else if (!strcmp(argv[1], "state")) {
        ret = ioctl(fd, GET_BUTTON, &state);
        if (!ret)
            printf("Botao: %u\n", state);

    } else if (irq || polling) {
        uint64_t cpu = now(CLOCK_PROCESS_CPUTIME_ID);
        uint64_t wall = now(CLOCK_MONOTONIC);

        printf("amostra,latencia_us\n");

        for (int i = 1; i <= SAMPLES; i++) {
            if (irq) {
                if (poll(&pfd, 1, 5000) <= 0 ||
                    !(pfd.revents & POLLIN) ||
                    read(fd, &value, 1) != 1)
                    goto error;
            } else {
                if (wait_level(fd, 0) || wait_level(fd, 1))
                    goto error;
            }

            uint64_t end = now(CLOCK_MONOTONIC);

            if (ioctl(fd, GET_TIME, &start) < 0 ||
                !start || end < start)
                goto error;

            printf("%d,%.3f\n", i, (end - start) / 1000.0);
        }

        fprintf(stderr, "CPU: %.2f%%\n",
            100.0 * (now(CLOCK_PROCESS_CPUTIME_ID) - cpu) /
                    (now(CLOCK_MONOTONIC) - wall));
    } else {
        ret = -1;
    }

    if (ret)
        goto error;

    close(fd);
    return 0;

error:
    fprintf(stderr, "Falha no teste\n");
    close(fd);
    return 1;
}
