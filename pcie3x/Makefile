## TRUE or FALSE
BUILD_FOR_CENTOS  := FALSE

CONFIG_MODULE_SIG=n

KERNEL_VERSION := $(shell uname -r)
ifeq ($(BUILD_FOR_CENTOS),TRUE)
KDIR_M = /lib/modules/4.19.0-arm64-server/build
EXTRA_CFLAGS += -DCONFIG_BUILD_FOR_CENTOS
else
KDIR_M = /lib/modules/$(KERNEL_VERSION)/build
endif
PWD_M := $(shell pwd)
API_D := output/pcie_api
DRI_D := output/pcie_dri

obj-m += pcie3x_dri.o
obj_u := demo

LIB_SOURCE := wtapi_pci.c
LIB := wtapi

all:$(obj_u)
	make -C $(KDIR_M) M=$(PWD_M) modules
	mkdir ${DRI_D} -p && cp pcie3x_dri.ko install.sh ${DRI_D} -f

$(obj_u):
	gcc -Wall -std=gnu99 -I ./ ${LIB_SOURCE} -o lib${LIB}.so -shared -fPIC
	gcc -Wall -std=gnu99 -O0 -g ${LIB_SOURCE} $(obj_u).c -o ${obj_u} -pthread
	mkdir ${API_D} -p && cp libwtapi.so wtapi_pci.h Public.h pcie3x_api_explain.c ${API_D} -f

clean:
	make -C $(KDIR_M) M=$(PWD_M) clean
	rm -f ${obj_u} *.o *.so
	rm output -rf
