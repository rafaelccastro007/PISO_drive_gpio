
KDIR ?= $(HOME)/Documentos/SEMESTRE4/tpse2/lab/pratica05/buildroot/output/build/linux-5.10.168-ti-r81

ARCH = arm
CROSS_COMPILE = $(HOME)/toolchains/linux/bin/arm-linux-

obj-m := bbbgpio.o

ccflags-y := -I$(src)/../include

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) ARCH=$(ARCH) CROSS_COMPILE=$(CROSS_COMPILE) modules

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
