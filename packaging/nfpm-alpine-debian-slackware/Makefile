include ../../Makefile.vars

export MODNAME
export VERSION

DATE_SLUG := $(shell date -u +%Y%m%d%H%M%S)
GIT_SLUG := $(shell git rev-parse --short HEAD)
export RELEASE := $(DATE_SLUG)git$(GIT_SLUG)
export DKMS_VERSION := $(VERSION).$(RELEASE)
export PACKAGE_PAYLOAD := .package/root/usr/src/$(MODNAME)-$(DKMS_VERSION)
export PACKAGE_RELEASE = $(RELEASE)

DEB_PACKAGE := $(MODNAME)-dkms_$(VERSION)-$(RELEASE).deb
APK_PACKAGE := $(MODNAME)-dkms-$(VERSION)-$(RELEASE).apk
SLACKWARE_PACKAGE := $(MODNAME)-dkms-$(VERSION)-x86_64-$(RELEASE).txz
SOURCES := Makefile Makefile.vars msi-ec.c ec_memory_configuration.h msi-ec-config.h dkms.conf LICENSE README.md docs

CS_ORG = msi-ec
CS_REPO = msi-ec
# Using any-distro/any-version because DKMS is universal.
CS_TARGET = $(CS_ORG)/$(CS_REPO)/any-distro/any-version

.PHONY: package-all prepare-build deb slackware alpine clean-pkg publish

package-all: deb alpine slackware

define render-hook
	sed -e 's|@MODNAME@|$(MODNAME)|g' -e 's|@DKMS_VERSION@|$(DKMS_VERSION)|g' $(1) > $(2)
	chmod 0755 $(2)
endef

prepare-build:
	rm -rf .package
	mkdir -p "$(PACKAGE_PAYLOAD)/scripts" .package/root/install
	cp -R $(addprefix ../../,$(SOURCES)) "$(PACKAGE_PAYLOAD)/"
	install -m 0755 ../../scripts/dkms.sh "$(PACKAGE_PAYLOAD)/scripts/dkms.sh"
	$(call render-hook,scripts/postinstall.sh.in,.package/postinstall.sh)
	$(call render-hook,scripts/preremove.sh.in,.package/preremove.sh)
	$(call render-hook,scripts/postinstall_slackware.sh.in,.package/root/install/doinst.sh)
	$(call render-hook,scripts/postremove_slackware.sh.in,.package/root/install/douninst.sh)
	install -m 0644 scripts/slack-desc .package/root/install/slack-desc

deb: prepare-build
	nfpm pkg --target "$(DEB_PACKAGE)"

# APK requires a numeric -r revision. The DKMS version still includes the full release.
alpine: prepare-build
	PACKAGE_RELEASE="$(firstword $(subst git, ,$(RELEASE)))" nfpm pkg --target "$(APK_PACKAGE)"

slackware: prepare-build
	tar --format=gnu --owner=0 --group=0 -cJf "$(SLACKWARE_PACKAGE)" -C .package/root .

clean-pkg:
	rm -rf .package
	rm -f *.deb *.apk *.txz

publish: package-all
	@if [ -z "$(CLOUDSMITH_API_KEY)" ]; then \
		echo "❌ Error: CLOUDSMITH API KEY not defined."; \
		exit 1; \
	fi
	@echo "🚀 Pushing Cloudsmith..."
	cloudsmith push deb $(CS_TARGET) "$(DEB_PACKAGE)"
	cloudsmith push alpine msi-ec/msi-ec/alpine/any-version "$(APK_PACKAGE)"
	cloudsmith push raw msi-ec/msi-ec "$(SLACKWARE_PACKAGE)"
