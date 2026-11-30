# ============================================================================
# Rosetta-OMNI-Codex Makefile
# ============================================================================
# Default target (`make`) fails closed in reversible HOLD (0.00 V DC, exit 1).
# Full gate (`make verify`) executes C11, UBSan/ASan, SystemVerilog RTL,
# Yosys synthesis/loop checks, Python suites, 3-way XOR == 0 parity,
# zero-FPU disassembly check, surface hygiene, and SHA-256 manifest seal.
# ============================================================================

CC       ?= gcc
ARCH_M   := $(shell uname -m)
GPR_FLAG := $(if $(filter x86_64,$(ARCH_M)),-mgeneral-regs-only,)
CFLAGS   := -std=c11 -O2 -Wall -Wextra -Werror -Wconversion -Wsign-conversion -pedantic $(GPR_FLAG) -Iinclude
SANFLAGS := -std=c11 -O1 -g -Wall -Wextra -Werror -fsanitize=undefined,address -fno-omit-frame-pointer -Iinclude

BUILD_DIR := build

.PHONY: hold verify c11 ubsan rtl yosys python hygiene manifest manifest-check clean

hold:
	@echo "[HOLD] 0.00 V DC :: Rosetta-OMNI-Codex is at rest in reversible phase space."
	@exit 1

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

c11: $(BUILD_DIR)
	$(CC) $(CFLAGS) -c src/rosetta_omni_codex.c -o $(BUILD_DIR)/rosetta_omni_codex.o
	$(CC) $(CFLAGS) -c src/sha256_ledger.c -o $(BUILD_DIR)/sha256_ledger.o
	$(CC) $(CFLAGS) -c src/rosetta_hw_primitives.c -o $(BUILD_DIR)/rosetta_hw_primitives.o
	$(CC) $(CFLAGS) -c src/doc78_tnd_sluice.c -o $(BUILD_DIR)/doc78_tnd_sluice.o
	$(CC) $(CFLAGS) -c src/iks_rfm_etor_ifm_sluice.c -o $(BUILD_DIR)/iks_rfm_etor_ifm_sluice.o
	$(CC) $(CFLAGS) $(BUILD_DIR)/rosetta_omni_codex.o src/rosetta_omni_cli.c -o $(BUILD_DIR)/rosetta_omni_cli
	$(CC) $(CFLAGS) $(BUILD_DIR)/rosetta_omni_codex.o $(BUILD_DIR)/sha256_ledger.o $(BUILD_DIR)/rosetta_hw_primitives.o src/rosetta_hw_cli.c -o $(BUILD_DIR)/rosetta_hw_cli
	$(CC) $(CFLAGS) $(BUILD_DIR)/doc78_tnd_sluice.o src/doc78_cli.c -o $(BUILD_DIR)/doc78_cli
	$(CC) $(CFLAGS) $(BUILD_DIR)/iks_rfm_etor_ifm_sluice.o src/irei_cli.c -o $(BUILD_DIR)/irei_cli
	$(CC) $(CFLAGS) $(BUILD_DIR)/rosetta_omni_codex.o $(BUILD_DIR)/sha256_ledger.o $(BUILD_DIR)/rosetta_hw_primitives.o $(BUILD_DIR)/doc78_tnd_sluice.o tests/test_rosetta_omni_c11.c -o $(BUILD_DIR)/test_rosetta_omni_c11
	./$(BUILD_DIR)/test_rosetta_omni_c11

ubsan: $(BUILD_DIR)
	$(CC) $(SANFLAGS) src/rosetta_omni_codex.c src/sha256_ledger.c src/rosetta_hw_primitives.c src/doc78_tnd_sluice.c tests/test_rosetta_omni_c11.c -o $(BUILD_DIR)/test_rosetta_omni_ubsan
	./$(BUILD_DIR)/test_rosetta_omni_ubsan
	$(CC) $(SANFLAGS) src/rosetta_omni_codex.c src/rosetta_omni_cli.c -o $(BUILD_DIR)/rosetta_omni_cli_ubsan
	./$(BUILD_DIR)/rosetta_omni_cli_ubsan --canonical-vectors > $(BUILD_DIR)/ubsan_vectors.txt
	$(CC) $(SANFLAGS) src/rosetta_omni_codex.c src/sha256_ledger.c src/rosetta_hw_primitives.c src/rosetta_hw_cli.c -o $(BUILD_DIR)/rosetta_hw_cli_ubsan
	./$(BUILD_DIR)/rosetta_hw_cli_ubsan > $(BUILD_DIR)/ubsan_hw_vectors.txt
	$(CC) $(SANFLAGS) src/doc78_tnd_sluice.c src/doc78_cli.c -o $(BUILD_DIR)/doc78_cli_ubsan
	./$(BUILD_DIR)/doc78_cli_ubsan > $(BUILD_DIR)/ubsan_doc78_vectors.txt
	$(CC) $(SANFLAGS) src/iks_rfm_etor_ifm_sluice.c src/irei_cli.c -o $(BUILD_DIR)/irei_cli_ubsan
	./$(BUILD_DIR)/irei_cli_ubsan > $(BUILD_DIR)/ubsan_irei_vectors.txt

rtl: $(BUILD_DIR)
	iverilog -g2012 -Wall -o $(BUILD_DIR)/tb_rosetta_omni_codex.vvp rtl/rosetta_membrane.sv rtl/rosetta_omni_codex_top.sv rtl/tb_rosetta_omni_codex.sv
	vvp -N $(BUILD_DIR)/tb_rosetta_omni_codex.vvp > $(BUILD_DIR)/rtl_vectors.txt
	@tail -n 1 $(BUILD_DIR)/rtl_vectors.txt
	iverilog -g2012 -Wall -o $(BUILD_DIR)/tb_rosetta_hw_primitives.vvp rtl/rosetta_hw_primitives.sv rtl/tb_rosetta_hw_primitives.sv
	vvp -N $(BUILD_DIR)/tb_rosetta_hw_primitives.vvp > $(BUILD_DIR)/rtl_hw_vectors.txt
	@tail -n 1 $(BUILD_DIR)/rtl_hw_vectors.txt
	iverilog -g2012 -Wall -o $(BUILD_DIR)/tb_doc78_sluice.vvp rtl/doc78_tnd_sluice.sv rtl/tb_doc78_sluice.sv
	vvp -N $(BUILD_DIR)/tb_doc78_sluice.vvp > $(BUILD_DIR)/rtl_doc78_vectors.txt
	@tail -n 1 $(BUILD_DIR)/rtl_doc78_vectors.txt
	iverilog -g2012 -Wall -o $(BUILD_DIR)/tb_iks_rfm_etor_ifm.vvp rtl/iks_rfm_etor_ifm_sluice.sv rtl/tb_iks_rfm_etor_ifm.sv
	vvp -N $(BUILD_DIR)/tb_iks_rfm_etor_ifm.vvp > $(BUILD_DIR)/rtl_irei_vectors.txt
	@tail -n 1 $(BUILD_DIR)/rtl_irei_vectors.txt

yosys: $(BUILD_DIR)
	yosys -q -p "read_verilog -sv rtl/rosetta_membrane.sv rtl/rosetta_omni_codex_top.sv; hierarchy -check -top rosetta_omni_codex_top; proc; opt -fast; check -assert; scc -expect 0; stat -top rosetta_omni_codex_top" > $(BUILD_DIR)/yosys_stat.txt
	yosys -q -p "read_verilog -sv rtl/rosetta_hw_primitives.sv; proc; opt -fast; check -assert; scc -expect 0; stat" > $(BUILD_DIR)/yosys_hw_stat.txt
	yosys -q -p "read_verilog -sv rtl/doc78_tnd_sluice.sv; hierarchy -check -top doc78_tnd_sluice; proc; opt -fast; check -assert; scc -expect 0; stat -top doc78_tnd_sluice" > $(BUILD_DIR)/yosys_doc78_stat.txt
	yosys -q -p "read_verilog -sv rtl/doc78_tnd_sluice.sv; synth_ice40 -top doc78_ice40_sg48_top; stat -top doc78_ice40_sg48_top" > $(BUILD_DIR)/yosys_doc78_ice40.txt
	yosys -q -p "read_verilog -sv rtl/iks_rfm_etor_ifm_sluice.sv; hierarchy -check -top iks_rfm_etor_ifm_sluice; proc; opt -fast; check -assert; scc -expect 0; synth_ice40 -top iks_rfm_etor_ifm_sluice; stat -top iks_rfm_etor_ifm_sluice" > $(BUILD_DIR)/yosys_irei_ice40.txt
	@echo "[YOSYS_PASS] Synthesizable RTL & Lattice iCE40UP5K-SG48 synthesis verified across codex, v1.1 primitives, v1.2 Doc78, & v1.3 elementary sluice."

python:
	python3 -B -m unittest discover -s tests -p "test_*.py" -v

hygiene: c11
	python3 -B scripts/check_surface_and_zero_float.py --obj $(BUILD_DIR)/rosetta_omni_codex.o --obj $(BUILD_DIR)/sha256_ledger.o --obj $(BUILD_DIR)/rosetta_hw_primitives.o --obj $(BUILD_DIR)/doc78_tnd_sluice.o --obj $(BUILD_DIR)/iks_rfm_etor_ifm_sluice.o

manifest:
	python3 -B scripts/verify_manifest.py --write

manifest-check:
	python3 -B scripts/verify_manifest.py

verify: c11 ubsan rtl yosys python hygiene manifest-check
	@echo "[VERIFY_OPEN] All C11, UBSan/ASan, SystemVerilog RTL, Yosys, Python, XOR==0 Parity, Hygiene, and Manifest gates PASSED."

clean:
	@rm -rf $(BUILD_DIR)
