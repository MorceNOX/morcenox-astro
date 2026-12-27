#
# MorceNOX-ASTRO™
# Copyright (C) 2026 Amilcar Antonio Mesquita Rizk amilcar.rizk@gmail.com
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Affero General Public License as
# published by the Free Software Foundation, either version 3 of the
# License, or (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU Affero General Public License for more details.
#
# You should have received a copy of the GNU Affero General Public License
# along with this program.  If not, see <https://gnu.org>.
#
#
VERSION = 1.65.11

APP_NAME = MorceNOX-Astro
DB_SQL   = astro.db.sql

# ==============================================================================
# DETECÇÃO DE PLATAFORMA (Linux, macOS, Windows MSYS2)
# ==============================================================================
UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)

CC       ?= gcc
LDFLAGS  ?=

ifeq ($(UNAME_S),Darwin)
    PLATFORM := macos
    TARGET   := astro
    BREW_PREFIX := $(shell brew --prefix 2>/dev/null || echo "/opt/homebrew")
    MAC_PKG_PATH := $(BREW_PREFIX)/opt/ncurses/lib/pkgconfig:$(BREW_PREFIX)/opt/icu4c/lib/pkgconfig

    # Cria link simbólico local para resolver #include <ncursesw/curses.h> no macOS
    $(shell mkdir -p build_inc && ln -sfn $(BREW_PREFIX)/opt/ncurses/include build_inc/ncursesw)

    IS_CLANG := $(shell $(CC) --version 2>/dev/null | grep -i clang)
    ifneq ($(IS_CLANG),)
        STRICT_MATH_FLAGS = -O0 -frounding-math -fno-associative-math -fno-fast-math
    else
        STRICT_MATH_FLAGS = -O0 -frounding-math -fexcess-precision=standard -ffloat-store -fno-associative-math -fno-fast-math
    endif

    NCURSES_CFLAGS := -Ibuild_inc -I$(BREW_PREFIX)/opt/ncurses/include $(shell PKG_CONFIG_PATH="$(MAC_PKG_PATH)" pkg-config --cflags ncursesw 2>/dev/null)
    NCURSES_LIBS   := -L$(BREW_PREFIX)/opt/ncurses/lib -lncursesw -lmenuw
    ICU_CFLAGS     := $(shell PKG_CONFIG_PATH="$(MAC_PKG_PATH)" pkg-config --cflags icu-uc icu-i18n 2>/dev/null || echo "-I$(BREW_PREFIX)/opt/icu4c/include")
    ICU_LIBS       := $(shell PKG_CONFIG_PATH="$(MAC_PKG_PATH)" pkg-config --libs icu-uc icu-i18n 2>/dev/null || echo "-L$(BREW_PREFIX)/opt/icu4c/lib -licui18n -licuuc -licudata")
    INTL_CFLAGS    := -I$(BREW_PREFIX)/opt/gettext/include
    INTL_LIBS      := -L$(BREW_PREFIX)/opt/gettext/lib -lintl

    LIBS := -lm $(NCURSES_LIBS) $(ICU_LIBS) $(INTL_LIBS) -lpthread
	WIN_RES_OBJ := 

else ifneq (,$(findstring MINGW,$(UNAME_S))$(findstring MSYS,$(UNAME_S)))
    PLATFORM := windows
    TARGET   := astro.exe
    WIN_RES_OBJ := build_win_res.o

    # Detecta se está no ambiente CLANGARM64 (arm64) ou UCRT64 (x86_64)
    ifeq ($(MSYSTEM),CLANGARM64)
        WIN_ARCH   := arm64
        WIN_PREFIX := /clangarm64
        STRICT_MATH_FLAGS = -O0 -frounding-math -fno-associative-math -fno-fast-math -DWIN32_LEAN_AND_MEAN
    else
        WIN_ARCH   := x86_64
        WIN_PREFIX := /ucrt64
        STRICT_MATH_FLAGS = -O0 -frounding-math -fexcess-precision=standard -ffloat-store -fno-associative-math -fno-fast-math -DWIN32_LEAN_AND_MEAN
    endif

    NCURSES_CFLAGS := $(shell pkg-config --cflags ncursesw 2>/dev/null || echo "-I$(WIN_PREFIX)/include/ncursesw")
    NCURSES_LIBS   := $(shell pkg-config --libs ncursesw menuw 2>/dev/null || echo "-lncursesw -lmenuw")
    ICU_CFLAGS     := $(shell pkg-config --cflags icu-uc icu-i18n 2>/dev/null)
    ICU_LIBS       := $(shell pkg-config --libs icu-uc icu-i18n 2>/dev/null || echo "-licuin -licuuc -licudt")
    INTL_CFLAGS    :=
    INTL_LIBS      := -lintl

    LIBS := -lm $(NCURSES_LIBS) $(ICU_LIBS) $(INTL_LIBS) -lpthread

else
    PLATFORM := linux
    TARGET   := astro
    STRICT_MATH_FLAGS = -O0 -frounding-math -fexcess-precision=standard -ffloat-store -fno-associative-math -fno-fast-math

    NCURSES_CFLAGS := $(shell pkg-config --cflags ncursesw 2>/dev/null || echo "-I/usr/include/ncursesw -I/usr/include/ncurses")
    ICU_CFLAGS     := $(shell pkg-config --cflags icu-uc icu-i18n 2>/dev/null)
    INTL_CFLAGS    :=

    LIBS := -lm -lncursesw -lmenuw -licui18n -licuuc -licudata -lpthread -ldl
	WIN_RES_OBJ := 
endif

ifneq ($(PLATFORM),windows)
    PIC_FLAG := -fPIC
else
    PIC_FLAG :=
endif


# ==============================================================================
# CAMINHOS DE INSTALAÇÃO E DEFINIÇÕES DE COMPILAÇÃO
# ==============================================================================
PREFIX    ?= /usr
BINDIR    := $(PREFIX)/bin
LOCALEDIR := $(PREFIX)/share/locale
DATADIR   ?= $(PREFIX)/share/$(APP_NAME)

override CFLAGS := -Wall -Wextra $(STRICT_MATH_FLAGS) $(PIC_FLAG) \
                   -Iinclude -Ivendor/sqlite -Ivendor/swisseph \
                   $(NCURSES_CFLAGS) $(ICU_CFLAGS) $(INTL_CFLAGS) \
                   -D_DEFAULT_SOURCE -Wno-format-security \
                   -DVERSION=\"$(VERSION)\" -DAPPLICATION_NAME=\"$(APP_NAME)\" \
                   -DAPP_DATADIR=\"$(DATADIR)\" -DLOCALEDIR=\"$(LOCALEDIR)\"

SQLITE_SRC := vendor/sqlite/sqlite3.c
SQLITE_OBJ := vendor/sqlite/sqlite3.o

SWE_SRCS := $(wildcard vendor/swisseph/*.c)
SWE_OBJS := $(SWE_SRCS:.c=.o)

# ==============================================================================
# CONFIGURAÇÕES DO GETTEXT
# ==============================================================================
DOMAIN     = astro
PO_DIR     = po
LOCALES    = pt es en
POT_FILE   = $(PO_DIR)/$(DOMAIN).pot

# Caminhos do Usuário (Configuração e Banco de Dados no XDG)
CONFIG_HOME    := $(HOME)/.config
APP_CONFIG_DIR := $(CONFIG_HOME)/$(APP_NAME)
DB_FILE        := $(APP_CONFIG_DIR)/astro.db

# Encontra automaticamente todos os arquivos .c na pasta src/
SRCS     = $(wildcard src/*.c)
OBJS     = $(SRCS:.c=.o)

PACKAGE_NAME = $(APP_NAME)-v$(VERSION)-linux.tar.gz
PKG_DIR      = release_dist

.PHONY: all clean distclean init-db reset-db install uninstall setup-dir translate

# Regra principal (padrão - apenas compila o binário localmente)
all: $(TARGET) translate

# 1. Regra específica do SQLite (sem warnings e compatível com ICU/GCC recente)
vendor/sqlite/%.o: vendor/sqlite/%.c
	$(CC) -O2 -w -std=gnu11 $(PIC_FLAG) -DSQLITE_ENABLE_ICU -DTRUE=1 -DFALSE=0 $(ICU_CFLAGS) -Ivendor/sqlite -c $< -o $@

# 2. Regra específica da Swiss Ephemeris (sem warnings e compatível com GCC 14+)
vendor/swisseph/%.o: vendor/swisseph/%.c
	$(CC) $(STRICT_MATH_FLAGS) -w -std=gnu11 $(PIC_FLAG) -Ivendor/swisseph -c $< -o $@

# Compila o ícone .ico dentro do objeto de recurso do Windows
build_win_res.o: packaging/astro.rc packaging/morcenox-astro.png
	@if command -v magick >/dev/null 2>&1; then \
		magick packaging/morcenox-astro.png -define icon:auto-resize=256,64,48,32,16 packaging/morcenox-astro.ico && \
		windres packaging/astro.rc -o $@; \
	elif [ -x $(WIN_PREFIX)/bin/magick.exe ]; then \
		$(WIN_PREFIX)/bin/magick.exe packaging/morcenox-astro.png -define icon:auto-resize=256,64,48,32,16 packaging/morcenox-astro.ico && \
		windres packaging/astro.rc -o $@; \
	else \
		echo "" | windres -o $@; \
	fi

# Regra para linkar o binário final
$(TARGET): $(OBJS) $(SQLITE_OBJ) $(SWE_OBJS) $(WIN_RES_OBJ)
	$(CC) $(OBJS) $(SQLITE_OBJ) $(SWE_OBJS) $(WIN_RES_OBJ) -o $(TARGET) $(LDFLAGS) $(LIBS)


# Regra para criar a estrutura de diretórios e injetar o banco no $HOME do usuário
setup-dir:
	@echo "Criando diretórios de configuração em $(APP_CONFIG_DIR)..."
	@mkdir -p $(CONFIG_HOME)
	@sleep 0.1
	@mkdir -p $(APP_CONFIG_DIR)
	@sleep 0.1
	@mkdir -p $(APP_CONFIG_DIR)/export
	@sleep 0.1
	@mkdir -p $(APP_CONFIG_DIR)/ephe
	@sleep 0.1 # Pequena pausa de segurança para o sistema operacional consolidar as pastas no disco
	@if [ -z "$$(ls -A $(APP_CONFIG_DIR)/ephe 2>/dev/null)" ]; then \
	    echo "Pasta ephe vazia. Copiando arquivos da Swiss Ephemeris..." ; \
	    cp -r ephe/* $(APP_CONFIG_DIR)/ephe/ ; \
	else \
	    echo "Arquivos da Swiss Ephemeris já existem em $(APP_CONFIG_DIR)/ephe/. Pulando cópia." ; \
	fi
	@sleep 0.1
	@mkdir -p $(APP_CONFIG_DIR)/database
	@if [ -z "$$(ls -A $(APP_CONFIG_DIR)/database 2>/dev/null)" ]; then \
	    echo "Pasta database vazia. Copiando arquivos de banco de dados da ZoneDetect..." ; \
	    cp -r database/* $(APP_CONFIG_DIR)/database/ ; \
	else \
	    echo "Arquivos da ZoneDetect já existem em $(APP_CONFIG_DIR)/database/. Pulando cópia." ; \
	fi
	@if [ ! -f "$(APP_CONFIG_DIR)/help_en.txt" ]; then \
	    cp help_en.txt $(APP_CONFIG_DIR)/; \
	    cp topics_en.txt $(APP_CONFIG_DIR)/; \
	    cp help_pt.txt $(APP_CONFIG_DIR)/; \
	    cp topics_pt.txt $(APP_CONFIG_DIR)/; \
	fi
	@if [ ! -f "$(APP_CONFIG_DIR)/.env" ]; then \
	    cp .env $(APP_CONFIG_DIR)/; \
	fi
	@if [ ! -f "$(DB_FILE)" ]; then \
	    echo "Criando o banco de dados estruturado em $(DB_FILE)..."; \
	    if [ -f "$(DB_SQL)" ]; then \
	        sqlite3 "$(DB_FILE)" "VACUUM;" && sqlite3 "$(DB_FILE)" < "$(DB_SQL)"; \
	        echo "Banco de dados inicializado com sucesso a partir de $(DB_SQL)."; \
	    else \
	        echo "ERRO CRÍTICO: $(DB_SQL) não encontrado! Impossível estruturar as tabelas."; \
	        exit 1; \
	    fi \
	else \
	    echo "Banco de dados já existe em $(DB_FILE). Mantendo arquivo atual."; \
	fi


# ==============================================================================
# SEÇÃO AUTOMATIZADA: TRADUÇÕES E INSTALAÇÃO (GETTEXT FIXO)
# ==============================================================================

translate: $(POT_FILE)
	@mkdir -p locale/pt/LC_MESSAGES
	@mkdir -p locale/en/LC_MESSAGES
	@mkdir -p locale/es/LC_MESSAGES
	@if [ -f $(PO_DIR)/pt.po ]; then msgfmt $(PO_DIR)/pt.po -o locale/pt/LC_MESSAGES/pt.mo; fi
	@if [ -f $(PO_DIR)/en.po ]; then msgfmt $(PO_DIR)/en.po -o locale/en/LC_MESSAGES/en.mo; fi
	@if [ -f $(PO_DIR)/es.po ]; then msgfmt $(PO_DIR)/es.po -o locale/es/LC_MESSAGES/es.mo; fi

$(POT_FILE): $(SRCS)
	@mkdir -p $(PO_DIR)
	@echo "Atualizando modelo de tradução (POT)..."
	xgettext --keyword=_  --keyword=N_ --language=C --from-code=UTF-8 --output=$(POT_FILE) $(SRCS)
	@echo "Mesclando novidades nos arquivos .po..."
	@if [ -f $(PO_DIR)/pt.po ]; then msgmerge --update $(PO_DIR)/pt.po $(POT_FILE); else msginit --no-translator --input=$(POT_FILE) --locale=pt --output=$(PO_DIR)/pt.po; fi
	@if [ -f $(PO_DIR)/en.po ]; then msgmerge --update $(PO_DIR)/en.po $(POT_FILE); else msginit --no-translator --input=$(POT_FILE) --locale=en --output=$(PO_DIR)/en.po; fi
	@if [ -f $(PO_DIR)/es.po ]; then msgmerge --update $(PO_DIR)/es.po $(POT_FILE); else msginit --no-translator --input=$(POT_FILE) --locale=es --output=$(PO_DIR)/es.po; fi

install: all
	@echo "Instalando o executável em $(DESTDIR)$(BINDIR)..."
	@install -d $(DESTDIR)$(BINDIR)
	@install -m 755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)

	@echo "Instalando recursos e bases de dados em $(DESTDIR)$(DATADIR)..."
	@install -d $(DESTDIR)$(DATADIR)
	@if [ -f ".env" ]; then install -m 644 .env $(DESTDIR)$(DATADIR)/default.env; fi
	@if [ -f "$(DB_SQL)" ]; then install -m 644 $(DB_SQL) $(DESTDIR)$(DATADIR)/$(DB_SQL); fi

	@cp -f help_en.txt help_pt.txt help_es.txt topics_en.txt topics_pt.txt topics_es.txt $(DESTDIR)$(DATADIR)/ 2>/dev/null || true

	@if [ -d "ephe" ]; then cp -r ephe $(DESTDIR)$(DATADIR)/; fi
	@if [ -d "database" ]; then cp -r database $(DESTDIR)$(DATADIR)/; fi
	@if [ -d "migrations" ]; then cp -r migrations $(DESTDIR)$(DATADIR)/; fi

	@echo "Instalando arquivos de tradução fixa do Gettext..."
	@for lang in pt en es; do \
		if [ -f locale/$$lang/LC_MESSAGES/$$lang.mo ]; then \
			install -d $(DESTDIR)$(LOCALEDIR)/$$lang/LC_MESSAGES; \
			install -m 644 locale/$$lang/LC_MESSAGES/$$lang.mo $(DESTDIR)$(LOCALEDIR)/$$lang/LC_MESSAGES/$$lang.mo; \
		fi; \
	done

ifeq ($(PLATFORM),linux)
	@install -d $(DESTDIR)$(PREFIX)/share/applications
	@install -m 644 packaging/morcenox-astro.desktop $(DESTDIR)$(PREFIX)/share/applications/morcenox-astro.desktop
	@install -d $(DESTDIR)$(PREFIX)/share/icons/hicolor/256x256/apps
	@install -m 644 packaging/morcenox-astro.png $(DESTDIR)$(PREFIX)/share/icons/hicolor/256x256/apps/morcenox-astro.png
endif

ifeq ($(PLATFORM),macos)
	@mkdir -p "$(DESTDIR)/Applications/MorceNOX Astro.app/Contents/MacOS" "$(DESTDIR)/Applications/MorceNOX Astro.app/Contents/Resources"
	@if [ -f "packaging/morcenox-astro.png" ]; then \
		ICONSET_DIR=$$(mktemp -d)/AppIcon.iconset; \
		mkdir -p "$$ICONSET_DIR"; \
		sips -z 16 16 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_16x16.png" >/dev/null 2>&1; \
		sips -z 32 32 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_16x16@2x.png" >/dev/null 2>&1; \
		sips -z 32 32 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_32x32.png" >/dev/null 2>&1; \
		sips -z 64 64 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_32x32@2x.png" >/dev/null 2>&1; \
		sips -z 128 128 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_128x128.png" >/dev/null 2>&1; \
		sips -z 256 256 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_128x128@2x.png" >/dev/null 2>&1; \
		sips -z 256 256 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_256x256.png" >/dev/null 2>&1; \
		sips -z 512 512 packaging/morcenox-astro.png --out "$$ICONSET_DIR/icon_256x256@2x.png" >/dev/null 2>&1; \
		iconutil -c icns "$$ICONSET_DIR" -o "$(DESTDIR)/Applications/MorceNOX Astro.app/Contents/Resources/AppIcon.icns" >/dev/null 2>&1 || true; \
		rm -rf "$$(dirname "$$ICONSET_DIR")"; \
	fi
	@printf '<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://apple.com">\n<plist version="1.0">\n<dict>\n<key>CFBundleName</key><string>MorceNOX Astro</string>\n<key>CFBundleDisplayName</key><string>MorceNOX Astro</string>\n<key>CFBundleIdentifier</key><string>com.morcenox.astro</string>\n<key>CFBundleVersion</key><string>$(VERSION)</string>\n<key>CFBundlePackageType</key><string>APPL</string>\n<key>CFBundleExecutable</key><string>MorceNOX-Astro</string>\n<key>CFBundleIconFile</key><string>AppIcon</string>\n</dict>\n</plist>\n' > "$(DESTDIR)/Applications/MorceNOX Astro.app/Contents/Info.plist"
	@printf '#!/usr/bin/env bash\nopen -a Terminal "$(BINDIR)/$(TARGET)"\n' > "$(DESTDIR)/Applications/MorceNOX Astro.app/Contents/MacOS/MorceNOX-Astro"
	@chmod +x "$(DESTDIR)/Applications/MorceNOX Astro.app/Contents/MacOS/MorceNOX-Astro"
endif

uninstall:
	@echo "Removendo o executável de $(DESTDIR)$(BINDIR)..."
	@rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	@echo "Removendo recursos de $(DESTDIR)$(DATADIR)..."
	@rm -rf $(DESTDIR)$(DATADIR)
	@echo "Removendo arquivos de tradução..."
	@rm -f $(DESTDIR)$(LOCALEDIR)/pt/LC_MESSAGES/pt.mo
	@rm -f $(DESTDIR)$(LOCALEDIR)/en/LC_MESSAGES/en.mo
	@rm -f $(DESTDIR)$(LOCALEDIR)/es/LC_MESSAGES/es.mo
	@rm -f $(DESTDIR)$(PREFIX)/share/applications/morcenox-astro.desktop
	@rm -f $(DESTDIR)$(PREFIX)/share/icons/hicolor/256x256/apps/morcenox-astro.png

clean:
	rm -f src/*.o $(TARGET)
	rm -rf build_inc
	rm -f build_win_res.o packaging/morcenox-astro.ico

distclean: clean
	rm -f $(SQLITE_OBJ) $(SWE_OBJS)

reset-db: clean
	@if [ -f "$(DB_FILE)" ]; then \
		echo "Removendo o banco de dados do usuário em $(DB_FILE)..."; \
		rm -f "$(DB_FILE)"; \
	fi

.PHONY: package

package: all translate
	@echo "Packaging version $(VERSION) into $(PKG_DIR)..."
	@rm -rf $(PKG_DIR)/bin $(PKG_DIR)/locale $(PKG_DIR)/assets $(PKG_DIR)/astro.sh
	@mkdir -p $(PKG_DIR)/bin
	@mkdir -p $(PKG_DIR)/locale
	@mkdir -p $(PKG_DIR)/assets

	@cp $(TARGET) $(PKG_DIR)/bin/
	@cp -r locale/* $(PKG_DIR)/locale/ 2>/dev/null || true

	@if [ -f ".env" ]; then cp .env $(PKG_DIR)/assets/ ; fi
	@if [ -f "$(DB_SQL)" ]; then cp $(DB_SQL) $(PKG_DIR)/assets/ ; fi
	@cp help_en.txt help_pt.txt help_es.txt $(PKG_DIR)/assets/ 2>/dev/null || true
	@cp topics_en.txt topics_pt.txt topics_es.txt $(PKG_DIR)/assets/ 2>/dev/null || true
	@if [ -d "ephe" ]; then cp -r ephe $(PKG_DIR)/assets/ ; fi
	@if [ -d "database" ]; then cp -r database $(PKG_DIR)/assets/ ; fi
	@if [ -d "migrations" ]; then cp -r migrations $(PKG_DIR)/assets/ ; fi

	@mkdir -p $(PKG_DIR)/assets/export 2>/dev/null || true

	@if [ -f "astro.sh" ]; then \
		cp astro.sh $(PKG_DIR)/; \
		chmod +x $(PKG_DIR)/astro.sh; \
	else \
		echo "ERROR: astro.sh not found! Package creation failed."; exit 1; \
	fi

	@if [ -f "packaging/morcenox-astro.png" ]; then cp packaging/morcenox-astro.png $(PKG_DIR)/assets/ ; fi
	@if [ -f "packaging/morcenox-astro.desktop" ]; then cp packaging/morcenox-astro.desktop $(PKG_DIR)/assets/ ; fi
	chmod +x $(PKG_DIR)/assets/morcenox-astro.desktop

	# Compacta diretamente dentro de $(PKG_DIR)/$(PACKAGE_NAME) e limpa os temporários
	tar -czf $(PKG_DIR)/$(PACKAGE_NAME) -C $(PKG_DIR) bin locale assets astro.sh
	@rm -rf $(PKG_DIR)/bin $(PKG_DIR)/locale $(PKG_DIR)/assets $(PKG_DIR)/astro.sh
	
	@echo "======================================================================="
	@echo " Package created: $(PKG_DIR)/$(PACKAGE_NAME)"
	@echo "======================================================================="

RPM_TMP_DIR   := build_rpm_tmp
SPEC_FEDORA   := packaging/$(APP_NAME).spec
SPEC_OPENSUSE := packaging/$(APP_NAME)-opensuse.spec

.PHONY: rpm rpm-arm64 rpm-opensuse rpm-opensuse-arm64 _rpm_prep _rpm_clean

# -----------------------------------------------------------------------
# 1. Alvos Públicos
# -----------------------------------------------------------------------

# Fedora Nativo (x86_64)
rpm:
	@$(MAKE) _rpm_prep SPEC_TARGET=$(SPEC_FEDORA) LABEL="Fedora (x86_64)"
	@rpmbuild --define "_topdir $(abspath $(RPM_TMP_DIR))" \
	          --define "_version $(VERSION)" \
	          -ba $(RPM_TMP_DIR)/SPECS/$(APP_NAME).spec
	@cp -f $(RPM_TMP_DIR)/RPMS/x86_64/$(APP_NAME)-$(VERSION)-*.rpm $(PKG_DIR)/
	@$(MAKE) _rpm_clean PATTERN="*.fc*.x86_64.rpm"

# Fedora via Podman (aarch64)
rpm-arm64:
	@$(MAKE) _rpm_prep SPEC_TARGET=$(SPEC_FEDORA) LABEL="Fedora (aarch64)"
	@podman run --rm --platform linux/arm64 -v $(abspath $(RPM_TMP_DIR)):/rpmbuild:Z \
		registry.fedoraproject.org/fedora:latest bash -c "\
		dnf install -y -q rpm-build gcc make gettext ncurses-devel libicu-devel && \
		rpmbuild --define '_topdir /rpmbuild' --define '_version $(VERSION)' -ba /rpmbuild/SPECS/$(APP_NAME).spec"
	@cp -f $(RPM_TMP_DIR)/RPMS/aarch64/$(APP_NAME)-$(VERSION)-*.aarch64.rpm $(PKG_DIR)/
	@$(MAKE) _rpm_clean PATTERN="*.fc*.aarch64.rpm"

# openSUSE Tumbleweed via Podman (x86_64)
rpm-opensuse:
	@$(MAKE) _rpm_prep SPEC_TARGET=$(SPEC_OPENSUSE) LABEL="openSUSE (x86_64)"
	@podman run --rm --platform linux/amd64 -v $(abspath $(RPM_TMP_DIR)):/rpmbuild:Z \
		registry.opensuse.org/opensuse/tumbleweed bash -c "\
		zypper -n -q install rpm-build gcc make gettext-tools ncurses-devel libicu-devel pkgconf-pkg-config hicolor-icon-theme update-desktop-files && \
		rpmbuild --define '_topdir /rpmbuild' --define '_version $(VERSION)' --define 'dist .suse' -ba /rpmbuild/SPECS/$(APP_NAME).spec"
	@cp -f $(RPM_TMP_DIR)/RPMS/x86_64/$(APP_NAME)-$(VERSION)-*.suse.x86_64.rpm $(PKG_DIR)/
	@$(MAKE) _rpm_clean PATTERN="*.suse.x86_64.rpm"

# openSUSE Tumbleweed via Podman (aarch64)
rpm-opensuse-arm64:
	@$(MAKE) _rpm_prep SPEC_TARGET=$(SPEC_OPENSUSE) LABEL="openSUSE (aarch64)"
	@podman run --rm --platform linux/arm64 -v $(abspath $(RPM_TMP_DIR)):/rpmbuild:Z \
		registry.opensuse.org/opensuse/tumbleweed bash -c "\
		zypper -n -q install rpm-build gcc make gettext-tools ncurses-devel libicu-devel pkgconf-pkg-config hicolor-icon-theme update-desktop-files && \
		rpmbuild --define '_topdir /rpmbuild' --define '_version $(VERSION)' --define 'dist .suse' -ba /rpmbuild/SPECS/$(APP_NAME).spec"
	@cp -f $(RPM_TMP_DIR)/RPMS/aarch64/$(APP_NAME)-$(VERSION)-*.suse.aarch64.rpm $(PKG_DIR)/
	@$(MAKE) _rpm_clean PATTERN="*.suse.aarch64.rpm"

# -----------------------------------------------------------------------
# 2. Rotinas Internas Compartilhadas
# -----------------------------------------------------------------------

_rpm_prep:
	@echo "======================================================================="
	@echo " Gerando pacote RPM [$(LABEL)] para $(APP_NAME) v$(VERSION)..."
	@echo "======================================================================="
	@rm -rf $(RPM_TMP_DIR)
	@mkdir -p $(RPM_TMP_DIR)/{BUILD,RPMS,SOURCES,SPECS,SRPMS} $(PKG_DIR)
	@tar --transform 's,^\.,$(APP_NAME)-$(VERSION),' \
	     -czf $(RPM_TMP_DIR)/SOURCES/$(APP_NAME)-$(VERSION).tar.gz \
	     --exclude=.git --exclude=$(PKG_DIR) --exclude=$(RPM_TMP_DIR) \
	     --exclude=$(DEB_TMP_DIR) --exclude=$(ARCH_TMP_DIR) \
	     --exclude='*.o' --exclude='vendor/*/*.o' --exclude=$(TARGET) .
	@cp -f $(SPEC_TARGET) $(RPM_TMP_DIR)/SPECS/$(APP_NAME).spec

_rpm_clean:
	@rm -rf $(RPM_TMP_DIR)
	@echo "======================================================================="
	@echo " RPM gerado com sucesso em: $(PKG_DIR)/"
	@ls -lh $(PKG_DIR)/$(APP_NAME)-$(VERSION)-$(PATTERN)
	@echo "======================================================================="

DEB_TMP_DIR  := build_deb_tmp
ARCH_TMP_DIR := build_arch_tmp
PKGBUILD_TPL := packaging/PKGBUILD

.PHONY: deb arch release-all

# ==============================================================================
# GERADOR DE PACOTE .DEB (DEBIAN / UBUNTU) VIA PODMAN
# ==============================================================================
deb:
	@echo "======================================================================="
	@echo " Gerando pacote DEB para $(APP_NAME) v$(VERSION) via Podman..."
	@echo "======================================================================="
	@rm -rf $(DEB_TMP_DIR)
	@mkdir -p $(DEB_TMP_DIR)/src $(PKG_DIR)
	@tar --exclude=.git --exclude=$(PKG_DIR) --exclude=$(RPM_TMP_DIR) \
	     --exclude=$(DEB_TMP_DIR) --exclude=$(ARCH_TMP_DIR) \
	     --exclude='*.o' --exclude='vendor/*/*.o' --exclude=$(TARGET) -cf - . | tar -xf - -C $(DEB_TMP_DIR)/src
	@podman run --rm -v $(abspath $(DEB_TMP_DIR)):/build:Z -w /build/src docker.io/library/ubuntu:24.04 bash -c "\
		export DEBIAN_FRONTEND=noninteractive && \
		apt-get update -qq && \
		apt-get install -y -qq apt-utils gcc make gettext libncurses-dev libicu-dev dpkg-dev >/dev/null && \
		make PREFIX=/usr -j\$$(nproc) && \
		make install DESTDIR=/build/pkg PREFIX=/usr && \
		mkdir -p /build/pkg/DEBIAN debian && \
		printf 'Source: morcenox-astro\nSection: science\nPriority: optional\nMaintainer: MorceNOX <morcenox@example.com>\n\nPackage: morcenox-astro\nArchitecture: amd64\n' > debian/control && \
		DEPS=\$$(dpkg-shlibdeps -O /build/pkg/usr/bin/$(TARGET) | sed 's/shlibs:Depends=//') && \
		printf 'Package: morcenox-astro\nVersion: $(VERSION)\nSection: science\nPriority: optional\nArchitecture: amd64\nDepends: %s\nMaintainer: MorceNOX <morcenox@example.com>\nDescription: Traditional Astrology calculation engine and TUI\n Terminal-based Traditional Astrology suite written in C and ncurses,\n powered by Swiss Ephemeris, ZoneDetect, and SQLite.\n' \"\$$DEPS\" > /build/pkg/DEBIAN/control && \
		dpkg-deb --root-owner-group --build /build/pkg /build/morcenox-astro_$(VERSION)_amd64.deb && \
		rm -rf /build/pkg /build/src"
	@cp -f $(DEB_TMP_DIR)/morcenox-astro_$(VERSION)_amd64.deb $(PKG_DIR)/
	@rm -rf $(DEB_TMP_DIR)
	@echo "======================================================================="
	@echo " DEB gerado com sucesso em: $(PKG_DIR)/"
	@ls -lh $(PKG_DIR)/morcenox-astro_$(VERSION)_amd64.deb
	@echo "======================================================================="

# ==============================================================================
# GERADOR DE PACOTE ARCH LINUX (.PKG.TAR.ZST) VIA PODMAN
# ==============================================================================
arch:
	@echo "======================================================================="
	@echo " Gerando pacote Arch Linux para $(APP_NAME) v$(VERSION) via Podman..."
	@echo "======================================================================="
	@podman unshare rm -rf $(ARCH_TMP_DIR) 2>/dev/null || rm -rf $(ARCH_TMP_DIR)
	@mkdir -p $(ARCH_TMP_DIR) $(PKG_DIR)
	@tar --transform 's,^\.,$(APP_NAME)-$(VERSION),' \
	     -czf $(ARCH_TMP_DIR)/$(APP_NAME)-$(VERSION).tar.gz \
	     --exclude=.git --exclude=$(PKG_DIR) --exclude=$(RPM_TMP_DIR) \
	     --exclude=$(DEB_TMP_DIR) --exclude=$(ARCH_TMP_DIR) \
	     --exclude='*.o' --exclude='vendor/*/*.o' --exclude=$(TARGET) .
	@sed 's/^pkgver=.*/pkgver=$(VERSION)/' $(PKGBUILD_TPL) > $(ARCH_TMP_DIR)/PKGBUILD
	@podman run --rm -v $(abspath $(ARCH_TMP_DIR)):/build:Z -w /build docker.io/library/archlinux:latest bash -c "\
		pacman -Sy --noconfirm archlinux-keyring && \
		pacman -Syu --noconfirm --needed base-devel gettext ncurses icu && \
		ln -sfn /usr/include /usr/include/ncursesw && \
		useradd -m builder && \
		chown -R builder:builder /build && \
		su builder -c 'makepkg -f' && \
		chown -R 0:0 /build"
	@cp -f $(ARCH_TMP_DIR)/morcenox-astro-$(VERSION)-*.pkg.tar.zst $(PKG_DIR)/
	@podman unshare rm -rf $(ARCH_TMP_DIR) 2>/dev/null || rm -rf $(ARCH_TMP_DIR)
	@echo "======================================================================="
	@echo " Pacote Arch gerado com sucesso em: $(PKG_DIR)/"
	@ls -lh $(PKG_DIR)/morcenox-astro-$(VERSION)-*.pkg.tar.zst
	@echo "======================================================================="

release-all:
	@rm -rf $(PKG_DIR)
	@$(MAKE) package rpm deb arch
	@echo "======================================================================="
	@echo " TODOS OS PACOTES DA VERSAO $(VERSION) FORAM GERADOS EM $(PKG_DIR)/:"
	@ls -lh $(PKG_DIR)/*
	@echo "======================================================================="

.PHONY: package-arm64 deb-arm64 arch-arm64 release-arm64

# ==============================================================================
# 1. PACOTE PORTÁTIL .TAR.GZ (AARCH64) VIA PODMAN + QEMU
# ==============================================================================
package-arm64:
	@echo "======================================================================="
	@echo " Gerando pacote portátil TAR.GZ (aarch64) para $(APP_NAME) v$(VERSION)..."
	@echo "======================================================================="
	@rm -rf $(DEB_TMP_DIR)
	@mkdir -p $(DEB_TMP_DIR)/src $(PKG_DIR)
	@tar --exclude=.git --exclude=$(PKG_DIR) --exclude=$(RPM_TMP_DIR) \
	     --exclude=$(DEB_TMP_DIR) --exclude=$(ARCH_TMP_DIR) \
	     --exclude='*.o' --exclude='vendor/*/*.o' --exclude=$(TARGET) -cf - . | tar -xf - -C $(DEB_TMP_DIR)/src
	@podman run --rm --platform linux/arm64 -v $(abspath $(DEB_TMP_DIR)):/build:Z -w /build/src registry.fedoraproject.org/fedora:latest bash -c "\
		dnf install -y -q gcc make gettext ncurses-devel libicu-devel && \
		make all translate -j\$$(nproc) && \
		make package PACKAGE_NAME=$(APP_NAME)-v$(VERSION)-linux-aarch64.tar.gz && \
		cp -f $(PKG_DIR)/$(APP_NAME)-v$(VERSION)-linux-aarch64.tar.gz /build/"
	@cp -f $(DEB_TMP_DIR)/$(APP_NAME)-v$(VERSION)-linux-aarch64.tar.gz $(PKG_DIR)/
	@rm -rf $(DEB_TMP_DIR)
	@ls -lh $(PKG_DIR)/$(APP_NAME)-v$(VERSION)-linux-aarch64.tar.gz

# ==============================================================================
# 3. PACOTE .DEB (ARM64) VIA PODMAN + QEMU
# ==============================================================================
deb-arm64:
	@echo "======================================================================="
	@echo " Gerando pacote DEB (arm64) para $(APP_NAME) v$(VERSION)..."
	@echo "======================================================================="
	@rm -rf $(DEB_TMP_DIR)
	@mkdir -p $(DEB_TMP_DIR)/src $(PKG_DIR)
	@tar --exclude=.git --exclude=$(PKG_DIR) --exclude=$(RPM_TMP_DIR) \
	     --exclude=$(DEB_TMP_DIR) --exclude=$(ARCH_TMP_DIR) \
	     --exclude='*.o' --exclude='vendor/*/*.o' --exclude=$(TARGET) -cf - . | tar -xf - -C $(DEB_TMP_DIR)/src
	@podman run --rm --platform linux/arm64 -v $(abspath $(DEB_TMP_DIR)):/build:Z -w /build/src docker.io/library/ubuntu:24.04 bash -c "\
		export DEBIAN_FRONTEND=noninteractive && \
		apt-get update -qq && \
		apt-get install -y -qq apt-utils gcc make gettext libncurses-dev libicu-dev dpkg-dev >/dev/null && \
		make PREFIX=/usr -j\$$(nproc) && \
		make install DESTDIR=/build/pkg PREFIX=/usr && \
		mkdir -p /build/pkg/DEBIAN debian && \
		printf 'Source: morcenox-astro\nSection: science\nPriority: optional\nMaintainer: MorceNOX <morcenox@example.com>\n\nPackage: morcenox-astro\nArchitecture: arm64\n' > debian/control && \
		DEPS=\$$(dpkg-shlibdeps -O /build/pkg/usr/bin/$(TARGET) | sed 's/shlibs:Depends=//') && \
		printf 'Package: morcenox-astro\nVersion: $(VERSION)\nSection: science\nPriority: optional\nArchitecture: arm64\nDepends: %s\nMaintainer: MorceNOX <morcenox@example.com>\nDescription: Traditional Astrology calculation engine and TUI\n Terminal-based Traditional Astrology suite written in C and ncurses,\n powered by Swiss Ephemeris, ZoneDetect, and SQLite.\n' \"\$$DEPS\" > /build/pkg/DEBIAN/control && \
		dpkg-deb --root-owner-group --build /build/pkg /build/morcenox-astro_$(VERSION)_arm64.deb && \
		rm -rf /build/pkg /build/src"
	@cp -f $(DEB_TMP_DIR)/morcenox-astro_$(VERSION)_arm64.deb $(PKG_DIR)/
	@rm -rf $(DEB_TMP_DIR)
	@ls -lh $(PKG_DIR)/morcenox-astro_$(VERSION)_arm64.deb

# ==============================================================================
# 4. PACOTE ARCH LINUX (AARCH64) VIA PODMAN + QEMU
# ==============================================================================
arch-arm64:
	@echo "======================================================================="
	@echo " Gerando pacote Arch Linux (aarch64) para $(APP_NAME) v$(VERSION)..."
	@echo "======================================================================="
	@podman unshare rm -rf $(ARCH_TMP_DIR) 2>/dev/null || rm -rf $(ARCH_TMP_DIR)
	@mkdir -p $(ARCH_TMP_DIR) $(PKG_DIR)
	@tar --transform 's,^\.,$(APP_NAME)-$(VERSION),' \
	     -czf $(ARCH_TMP_DIR)/$(APP_NAME)-$(VERSION).tar.gz \
	     --exclude=.git --exclude=$(PKG_DIR) --exclude=$(RPM_TMP_DIR) \
	     --exclude=$(DEB_TMP_DIR) --exclude=$(ARCH_TMP_DIR) \
	     --exclude='*.o' --exclude='vendor/*/*.o' --exclude=$(TARGET) .
	@sed 's/^pkgver=.*/pkgver=$(VERSION)/' $(PKGBUILD_TPL) > $(ARCH_TMP_DIR)/PKGBUILD
	@podman run --rm --privileged --platform linux/arm64 -v $(abspath $(ARCH_TMP_DIR)):/build:Z -w /build docker.io/menci/archlinuxarm:latest bash -c "\
		sed -i 's/^DownloadUser/#DownloadUser/' /etc/pacman.conf && \
		pacman -Sy --noconfirm --disable-sandbox archlinuxarm-keyring && \
		pacman -Syu --noconfirm --disable-sandbox --needed base-devel gettext ncurses icu && \
		ln -sfn /usr/include /usr/include/ncursesw && \
		useradd -m builder && \
		chown -R builder:builder /build && \
		su builder -c 'makepkg -f' && \
		chown -R 0:0 /build"
	@cp -f $(ARCH_TMP_DIR)/morcenox-astro-$(VERSION)-*-aarch64.pkg.tar.* $(PKG_DIR)/
	@podman unshare rm -rf $(ARCH_TMP_DIR) 2>/dev/null || rm -rf $(ARCH_TMP_DIR)
	@ls -lh $(PKG_DIR)/morcenox-astro-$(VERSION)-*-aarch64.pkg.tar.*

# Gera todos os pacotes ARM64 de uma só vez
release-arm64: package-arm64 rpm-arm64 rpm-opensuse-arm64 deb-arm64 arch-arm64
	@echo "======================================================================="
	@echo " PACOTES ARM64 (AARCH64) DA VERSAO $(VERSION) PRONTOS EM $(PKG_DIR)/:"
	@ls -lh $(PKG_DIR)/*aarch64* $(PKG_DIR)/*arm64*
	@echo "======================================================================="

.PHONY: package-macos package-win

# ==============================================================================
# PACOTE PORTÁTIL MACOS (.TAR.GZ) - EXECUTADO NATIVAMENTE NO MACOS / GITHUB ACTIONS
# ==============================================================================
package-macos: all translate
	@echo "======================================================================="
	@echo " Gerando pacote portátil macOS ($(UNAME_M)) para $(APP_NAME) v$(VERSION)..."
	@echo "======================================================================="
	@rm -rf $(PKG_DIR)/mac_tmp
	@mkdir -p $(PKG_DIR)/mac_tmp/bin $(PKG_DIR)/mac_tmp/locale $(PKG_DIR)/mac_tmp/assets/export

	@cp $(TARGET) $(PKG_DIR)/mac_tmp/bin/
	@cp -r locale/* $(PKG_DIR)/mac_tmp/locale/ 2>/dev/null || true

	@if [ -f ".env" ]; then cp .env $(PKG_DIR)/mac_tmp/assets/ ; fi
	@if [ -f "$(DB_SQL)" ]; then cp $(DB_SQL) $(PKG_DIR)/mac_tmp/assets/ ; fi
	@cp help_en.txt help_pt.txt help_es.txt $(PKG_DIR)/mac_tmp/assets/ 2>/dev/null || true
	@cp topics_en.txt topics_pt.txt topics_es.txt $(PKG_DIR)/mac_tmp/assets/ 2>/dev/null || true
	@if [ -d "ephe" ]; then cp -r ephe $(PKG_DIR)/mac_tmp/assets/ ; fi
	@if [ -d "database" ]; then cp -r database $(PKG_DIR)/mac_tmp/assets/ ; fi
	@if [ -d "migrations" ]; then cp -r migrations $(PKG_DIR)/mac_tmp/assets/ ; fi
	@if [ -f "packaging/morcenox-astro.png" ]; then cp packaging/morcenox-astro.png $(PKG_DIR)/mac_tmp/assets/ ; fi

	@if [ -f "astro.sh" ]; then \
		cp astro.sh $(PKG_DIR)/mac_tmp/; \
		chmod +x $(PKG_DIR)/mac_tmp/astro.sh; \
	fi

	@tar -czf $(PKG_DIR)/$(APP_NAME)-v$(VERSION)-macos-$(UNAME_M).tar.gz -C $(PKG_DIR)/mac_tmp .
	@rm -rf $(PKG_DIR)/mac_tmp build_inc
	@echo "======================================================================="
	@echo " Pacote macOS gerado com sucesso em: $(PKG_DIR)/$(APP_NAME)-v$(VERSION)-macos-$(UNAME_M).tar.gz"
	@ls -lh $(PKG_DIR)/$(APP_NAME)-v$(VERSION)-macos-$(UNAME_M).tar.gz
	@echo "======================================================================="

# ==============================================================================
# PACOTE PORTÁTIL WINDOWS (.ZIP) - EXECUTADO NO MSYS2 (UCRT64) / GITHUB ACTIONS
# ==============================================================================
package-win: all translate
	@echo "======================================================================="
	@echo " Gerando pacote portátil Windows ($(WIN_ARCH)) para $(APP_NAME) v$(VERSION)..."
	@echo "======================================================================="
	@rm -rf $(PKG_DIR)/win_tmp
	@mkdir -p $(PKG_DIR)/win_tmp/locale $(PKG_DIR)/win_tmp/export

	@cp $(TARGET) $(PKG_DIR)/win_tmp/
	@ldd $(TARGET) | grep -i '$(WIN_PREFIX)/bin/' | awk '{print $$3}' | xargs -r -I{} cp -f "{}" $(PKG_DIR)/win_tmp/

	@cp -r locale/* $(PKG_DIR)/win_tmp/locale/ 2>/dev/null || true
	@if [ -f ".env" ]; then cp .env $(PKG_DIR)/win_tmp/ ; fi
	@if [ -f "$(DB_SQL)" ]; then cp $(DB_SQL) $(PKG_DIR)/win_tmp/ ; fi
	@cp help_en.txt help_pt.txt help_es.txt $(PKG_DIR)/win_tmp/ 2>/dev/null || true
	@cp topics_en.txt topics_pt.txt topics_es.txt $(PKG_DIR)/win_tmp/ 2>/dev/null || true
	@if [ -d "ephe" ]; then cp -r ephe $(PKG_DIR)/win_tmp/ ; fi
	@if [ -d "database" ]; then cp -r database $(PKG_DIR)/win_tmp/ ; fi
	@if [ -d "migrations" ]; then cp -r migrations $(PKG_DIR)/win_tmp/ ; fi

	@cd $(PKG_DIR)/win_tmp && zip -rq ../$(APP_NAME)-v$(VERSION)-windows-$(WIN_ARCH).zip .
	@rm -rf $(PKG_DIR)/win_tmp
	@echo "======================================================================="
	@echo " Pacote Windows gerado com sucesso em: $(PKG_DIR)/$(APP_NAME)-v$(VERSION)-windows-$(WIN_ARCH).zip"
	@ls -lh $(PKG_DIR)/$(APP_NAME)-v$(VERSION)-windows-$(WIN_ARCH).zip
	@echo "======================================================================="