CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
LDFLAGS  :=
BINDIR   := bin
GENDIR   := $(BINDIR)/.gen
TOOLLIST_INC := $(GENDIR)/toollist.inc

$(shell mkdir -p $(BINDIR))

TARGETS := \
	$(BINDIR)/install-tools \
	$(BINDIR)/toolscanner   \
	$(BINDIR)/build-pkg     \
	$(BINDIR)/isobuilder    \
	$(BINDIR)/kconfgen      \
	$(BINDIR)/thememanager  \
	$(BINDIR)/passcheck     \
	$(BINDIR)/netscanner    \
	$(BINDIR)/exploitsugg   \
	$(BINDIR)/vpnmanager    \
	$(BINDIR)/loganalyzer   \
	$(BINDIR)/payloadgen    \
	$(BINDIR)/hashcracker   \
	$(BINDIR)/wifidetect    \
	$(BINDIR)/bindiff       \
	$(BINDIR)/canarytoken   \
	$(BINDIR)/ssltls        \
	$(BINDIR)/dnsexfil      \
	$(BINDIR)/antiforensics \
	$(BINDIR)/osinttimeline \
	$(BINDIR)/persistwatch

TRAINERS := \
	$(BINDIR)/seclearn          \
	$(BINDIR)/passcrack-trainer \
	$(BINDIR)/relearn           \
	$(BINDIR)/malware-trainer   \
	$(BINDIR)/forensics-trainer

ALLBINS := $(TARGETS) $(TRAINERS)

.PHONY: all
all: $(ALLBINS)
	@echo ""
	@echo "  Build สำเร็จทั้งหมด! binaries อยู่ใน ./bin/"
	@echo ""

$(TOOLLIST_INC): tools/toollist.txt tools/toollist.awk
	@mkdir -p $(GENDIR)
	@awk -f tools/toollist.awk $< > $@ || { rm -f $@; exit 1; }

$(BINDIR)/install-tools:  tools/install-tools.cpp $(TOOLLIST_INC) ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -I$(GENDIR) -o $@ $< $(LDFLAGS)
$(BINDIR)/toolscanner:    tools/toolscanner.cpp $(TOOLLIST_INC)   ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -I$(GENDIR) -o $@ $< $(LDFLAGS)
$(BINDIR)/build-pkg:      repo/build-pkg.cpp        ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/isobuilder:     iso/isobuilder.cpp        ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/kconfgen:       kernel/kconfgen.cpp       ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/thememanager:   desktop/thememanager.cpp  ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/passcheck:      tools/passcheck.cpp       ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/netscanner:     tools/netscanner.cpp      ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/exploitsugg:    tools/exploitsugg.cpp     ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/vpnmanager:     tools/vpnmanager.cpp      ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/loganalyzer:    tools/loganalyzer.cpp     ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/payloadgen:     tools/payloadgen.cpp      ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/hashcracker:    tools/hashcracker.cpp     ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/wifidetect:     tools/wifidetect.cpp      ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/bindiff:        tools/bindiff.cpp         ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/canarytoken:    tools/canarytoken.cpp     ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/ssltls:         tools/ssltls.cpp          ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/dnsexfil:       tools/dnsexfil.cpp        ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/antiforensics:  tools/antiforensics.cpp   ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/osinttimeline:  tools/osinttimeline.cpp   ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/persistwatch:   tools/persistwatch.cpp    ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

$(BINDIR)/seclearn:          tools/seclearn.cpp          ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/passcrack-trainer: tools/passcrack-trainer.cpp ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/relearn:           tools/relearn.cpp           ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/malware-trainer:   tools/malware-trainer.cpp   ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)
$(BINDIR)/forensics-trainer: tools/forensics-trainer.cpp ; @echo "[BUILD] $@..."; $(CXX) $(CXXFLAGS) -o $@ $< $(LDFLAGS)

.PHONY: install-tools toolscanner build-pkg isobuilder kconfgen thememanager
.PHONY: passcheck netscanner exploitsugg vpnmanager loganalyzer payloadgen hashcracker
.PHONY: wifidetect bindiff canarytoken ssltls dnsexfil antiforensics osinttimeline persistwatch

install-tools  : $(BINDIR)/install-tools
toolscanner    : $(BINDIR)/toolscanner
build-pkg      : $(BINDIR)/build-pkg
isobuilder     : $(BINDIR)/isobuilder
kconfgen       : $(BINDIR)/kconfgen
thememanager   : $(BINDIR)/thememanager
passcheck      : $(BINDIR)/passcheck
netscanner     : $(BINDIR)/netscanner
exploitsugg    : $(BINDIR)/exploitsugg
vpnmanager     : $(BINDIR)/vpnmanager
loganalyzer    : $(BINDIR)/loganalyzer
payloadgen     : $(BINDIR)/payloadgen
hashcracker    : $(BINDIR)/hashcracker
wifidetect     : $(BINDIR)/wifidetect
bindiff        : $(BINDIR)/bindiff
canarytoken    : $(BINDIR)/canarytoken
ssltls         : $(BINDIR)/ssltls
dnsexfil       : $(BINDIR)/dnsexfil
antiforensics  : $(BINDIR)/antiforensics
osinttimeline  : $(BINDIR)/osinttimeline
persistwatch   : $(BINDIR)/persistwatch

.PHONY: seclearn passcrack-trainer relearn malware-trainer forensics-trainer trainers
seclearn          : $(BINDIR)/seclearn
passcrack-trainer : $(BINDIR)/passcrack-trainer
relearn           : $(BINDIR)/relearn
malware-trainer   : $(BINDIR)/malware-trainer
forensics-trainer : $(BINDIR)/forensics-trainer
trainers          : $(TRAINERS)

.PHONY: install
install: all
	@for t in $(ALLBINS); do \
		name=$$(basename $$t); \
		install -m 755 $$t /usr/local/bin/secarch-$$name; \
		echo "  installed: secarch-$$name"; \
	done
	@echo "  Install สำเร็จ!"

.PHONY: uninstall
uninstall:
	@for t in $(ALLBINS); do \
		name=$$(basename $$t); \
		rm -f /usr/local/bin/secarch-$$name; \
	done
	@echo "  Uninstall สำเร็จ!"

.PHONY: clean
clean:
	rm -rf $(BINDIR)
	@echo "  Clean สำเร็จ!"

.PHONY: rebuild
rebuild: clean all

ISO_ARGS ?=

.PHONY: iso
iso:
	@bash iso/build-iso.sh $(ISO_ARGS)

.PHONY: status
status:
	@echo "SecArch Build Status ($(words $(TARGETS)) tools + $(words $(TRAINERS)) trainers):"
	@for t in $(ALLBINS); do \
		if [ -f $$t ]; then echo "  v $$t"; \
		else echo "  x $$t"; fi \
	done

CPP_SRCS := $(wildcard tools/*.cpp iso/*.cpp kernel/*.cpp repo/*.cpp desktop/*.cpp)
SH_SRCS  := $(wildcard configs/*.sh tools/*.sh iso/*.sh kernel/*.sh repo/*.sh repo/PKGBUILDs/*/PKGBUILD desktop/*.sh tests/*.sh)
STRICT   ?= 1
REQUIRE_SHELLCHECK ?= 0

.PHONY: check check-cpp check-sh check-shellcheck check-stubs
check: check-cpp check-sh check-shellcheck check-stubs
	@printf '\033[0;32m[+]\033[0m make check เสร็จสิ้น\n'

check-cpp: $(TOOLLIST_INC)
	@printf '\033[0;36m[*]\033[0m syntax check: %s ไฟล์ .cpp\n' "$(words $(CPP_SRCS))"
	@fail=0; for f in $(CPP_SRCS); do \
		if $(CXX) -std=c++17 -Wall -Wextra -I$(GENDIR) -fsyntax-only $$f; then \
			printf '  \033[0;32m[+]\033[0m %s\n' "$$f"; \
		else \
			printf '  \033[0;31m[x]\033[0m %s\n' "$$f"; fail=$$((fail+1)); \
		fi; \
	done; \
	if [ $$fail -ne 0 ]; then printf '\033[0;31m[x]\033[0m .cpp ไม่ผ่าน %s ไฟล์\n' "$$fail"; exit 1; fi

check-sh:
	@printf '\033[0;36m[*]\033[0m bash -n: %s ไฟล์ .sh\n' "$(words $(SH_SRCS))"
	@fail=0; for f in $(SH_SRCS); do \
		if bash -n $$f; then \
			printf '  \033[0;32m[+]\033[0m %s\n' "$$f"; \
		else \
			printf '  \033[0;31m[x]\033[0m %s\n' "$$f"; fail=$$((fail+1)); \
		fi; \
	done; \
	if [ $$fail -ne 0 ]; then printf '\033[0;31m[x]\033[0m .sh ไม่ผ่าน %s ไฟล์\n' "$$fail"; exit 1; fi

check-shellcheck:
	@if ! command -v shellcheck >/dev/null 2>&1; then \
		if [ "$(REQUIRE_SHELLCHECK)" = "1" ]; then \
			printf '\033[0;31m[x]\033[0m ไม่พบ shellcheck (REQUIRE_SHELLCHECK=1)\n'; exit 1; \
		fi; \
		printf '\033[1;33m[!]\033[0m ไม่พบ shellcheck — ข้ามขั้นนี้ (ติดตั้งด้วย pacman -S shellcheck)\n'; exit 0; \
	fi; \
	printf '\033[0;36m[*]\033[0m shellcheck: %s ไฟล์\n' "$(words $(SH_SRCS))"; \
	fail=0; for f in $(SH_SRCS); do \
		case $$f in */PKGBUILD) skip="-e SC2034,SC2154" ;; *) skip="" ;; esac; \
		if shellcheck -s bash -S warning $$skip $$f; then \
			printf '  \033[0;32m[+]\033[0m %s\n' "$$f"; \
		else \
			printf '  \033[0;31m[x]\033[0m %s\n' "$$f"; fail=$$((fail+1)); \
		fi; \
	done; \
	if [ $$fail -ne 0 ]; then printf '\033[0;31m[x]\033[0m shellcheck ไม่ผ่าน %s ไฟล์\n' "$$fail"; exit 1; fi

.PHONY: test-detect
test-detect:
	@bash tests/run-detect-tests.sh

check-stubs:
	@printf '\033[0;36m[*]\033[0m ตรวจไฟล์ว่าง 0-byte\n'
	@stubs=$$(find . -type f -empty -not -path './bin/*' -not -path './.git/*' | sort); \
	if [ -z "$$stubs" ]; then \
		printf '\033[0;32m[+]\033[0m ไม่พบไฟล์ว่าง\n'; \
	else \
		for s in $$stubs; do printf '  \033[1;33m[!]\033[0m stub: %s\n' "$$s"; done; \
		if [ "$(STRICT)" = "1" ]; then \
			printf '\033[0;31m[x]\033[0m พบไฟล์ว่าง (STRICT=1)\n'; exit 1; \
		fi; \
		printf '\033[1;33m[!]\033[0m พบไฟล์ว่าง (เตือนเท่านั้น เพราะ STRICT=0)\n'; \
	fi

.PHONY: help
help:
	@echo ""
	@echo "  make              build ทุก tools + trainers ($(words $(TARGETS)) tools, $(words $(TRAINERS)) trainers)"
	@echo "  make trainers     build เฉพาะ trainer tools (seclearn, malware-trainer, forensics-trainer, ...)"
	@echo "  make install      install ไปที่ /usr/local/bin"
	@echo "  make uninstall    ลบออกจาก /usr/local/bin"
	@echo "  make clean        ลบ ./bin/"
	@echo "  make rebuild      clean + build ใหม่"
	@echo "  make iso          build package + ISO ครบวงจร (ISO_ARGS=\"-y --work /path/secarch-work --skip-pkg\")"
	@echo "  make status       ดูสถานะ build"
	@echo "  make check        syntax check (.cpp, .sh) + shellcheck + ตรวจไฟล์ว่าง (fail เมื่อพบ stub, STRICT=0 เพื่อเตือนเฉยๆ)"
	@echo "                    REQUIRE_SHELLCHECK=1 ให้ fail ถ้าไม่มี shellcheck (ใช้ใน CI)"
	@echo "  make test-detect  ทดสอบ detection (loganalyzer) กับ log สังเคราะห์ใน tests/data"
	@echo "  make <toolname>   build แค่ tool เดียว"
	@echo ""