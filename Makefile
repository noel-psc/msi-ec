include $(if $(src),$(src),.)/Makefile.vars

ifneq ($(KERNELRELEASE),)

MSI_EC_BUILD_VERSION ?= $(VERSION)
ccflags-y += -std=gnu11 -Wno-declaration-after-statement -DMSI_EC_VERSION=\"$(MSI_EC_BUILD_VERSION)\"
obj-m += $(MODNAME).o

else

TARGET_KERNEL ?= $(shell uname -r)
KDIR ?= /lib/modules/$(TARGET_KERNEL)/build
KMOD_DIR := /lib/modules/$(TARGET_KERNEL)/updates/drivers/platform/x86
DKMS_VERSION ?= $(VERSION)

.PHONY: all modules clean load load-debug unload reload reload-debug install uninstall \
        dkms-install dkms-update dkms-uninstall dkms-remove-version dkms-rollback dev rpm

all: modules

modules:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)" modules

clean:
	$(MAKE) -C "$(KDIR)" M="$(CURDIR)" clean

load:
	insmod msi-ec.ko

load-debug:
	insmod msi-ec.ko debug=1

unload:
	-rmmod msi-ec

reload: unload
	insmod msi-ec.ko

reload-debug: unload
	insmod msi-ec.ko debug=1

install: modules
	mkdir -p "$(KMOD_DIR)"
	cp msi-ec.ko "$(KMOD_DIR)"
	depmod -a "$(TARGET_KERNEL)"
	bash scripts/dkms.sh autoload

uninstall:
	rm -f "$(KMOD_DIR)/msi-ec.ko"
	depmod -a "$(TARGET_KERNEL)"

dkms-install dkms-uninstall dkms-remove-version dkms-rollback:
	@bash scripts/dkms.sh "$(patsubst dkms-%,%,$@)" "$(DKMS_VERSION)" "$(TARGET_KERNEL)"

dkms-update: dkms-install

dev: modules
	$(MAKE) reload

rpm:
	$(MAKE) -C packaging/rpm-akmod/ srpm

endif
