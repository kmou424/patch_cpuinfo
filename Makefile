obj-m += patch_cpuinfo.o

KVER ?= $(shell uname -r)
KERNEL_SRC ?= /lib/modules/$(KVER)/build

.PHONY: all modules clean

all: modules

modules:
	$(MAKE) -C $(KERNEL_SRC) M=$(CURDIR) modules

clean:
	$(MAKE) -C $(KERNEL_SRC) M=$(CURDIR) clean
