# One command in, one CSV row out.
#
#   make bench KERNEL=gemm
#
# Requires vitis-run (Vivado/Vitis 2025.2) and GNU make on PATH.

SETTING ?= z7020_int16_n32
SETTING_VALUES := $(shell py scripts/settings.py --make $(SETTING))
ifeq ($(strip $(SETTING_VALUES)),)
$(error Unknown or unreadable SETTING: $(SETTING))
endif
PART   ?= $(word 1,$(SETTING_VALUES))
PERIOD ?= $(word 2,$(SETTING_VALUES))
N      ?= $(word 3,$(SETTING_VALUES))
DTYPE  ?= $(word 4,$(SETTING_VALUES))
# Auto-pipelining is permitted only for the dedicated unmodified baseline.
VITIS_DEFAULT ?= 0
ifeq ($(VITIS_DEFAULT),1)
ifneq ($(strip $(VARIANT)),)
$(error VITIS_DEFAULT=1 requires an empty VARIANT (unmodified gemm.cpp))
endif
endif

KERNEL  ?= gemm
VARIANT ?=
LABEL   ?= $(KERNEL)$(if $(filter 1,$(VITIS_DEFAULT)),_vitis_default,$(if $(VARIANT),_$(VARIANT),_naive))

KDIR   := kernels/$(KERNEL)
#SRC    := $(KDIR)/$(KERNEL).cpp  --> Changed to support variants of the kernel, e.g., gemm_optimized.cpp
SRC     := $(KDIR)/$(KERNEL)$(if $(VARIANT),_$(VARIANT)).cpp
TB     := $(KDIR)/tb_$(KERNEL).cpp
PROJ   := $(CURDIR)/build/$(SETTING)_$(KERNEL)_$(LABEL)
CSV    := $(CURDIR)/results/$(SETTING)/results.csv
SRC_ABS := $(CURDIR)/$(SRC)
TB_ABS := $(CURDIR)/$(TB)
HLS_SCRIPT := $(CURDIR)/scripts/run_hls.tcl

.PHONY: bench clean check-part print-paths

print-paths:
	@echo "project=$(PROJ)"
	@echo "kernel=$(SRC_ABS)"
	@echo "testbench=$(TB_ABS)"
	@echo "tcl=$(HLS_SCRIPT)"
	@echo "extractor=$(CURDIR)/scripts/extract_metrics.py"

# HLS 2025.2 rewrites the design-file path relative to the project dir but
# resolves it from the working dir, so we must run from inside the project.
# Each component stays directly under build/. Supply absolute paths because
# this Vitis Tcl runtime drops Desktop when normalizing the working directory.
bench: check-part
	@mkdir -p "$(PROJ)" "$(dir $(CSV))"
	cd "$(PROJ)" && \
	HLS_TOP=$(KERNEL) HLS_SRC="$(SRC_ABS)" HLS_TB="$(TB_ABS)" HLS_PART=$(PART) \
	HLS_PERIOD=$(PERIOD) HLS_PROJ="$(PROJ)" HLS_N=$(N) HLS_DTYPE=$(DTYPE) HLS_VITIS_DEFAULT=$(VITIS_DEFAULT) \
	vitis-run --mode hls --tcl "$(HLS_SCRIPT)"
	py "$(CURDIR)/scripts/extract_metrics.py" "$(PROJ)" $(KERNEL) $(LABEL) "$(CSV)"
	
check-part:
	@if [ "$(PART)" = "xc7a100tcsg324-1" ]; then \
		echo ">>> WARNING: PART is still the placeholder. Confirm your board's"; \
		echo ">>> actual part number and update the Makefile before trusting"; \
		echo ">>> any resource or power numbers."; \
	fi

clean:
	rm -rf build vitis_hls.log *.log