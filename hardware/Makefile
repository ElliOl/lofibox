# LO-BOX mk1 — Daisy Seed firmware Makefile

TARGET = lofi_box

CPP_SOURCES = \
    src/main.cpp \
    src/Sequencer.cpp \
    src/MutateEngine.cpp \
    src/SoundGen.cpp \
    src/HarmonySystem.cpp \
    src/Controls.cpp

C_INCLUDES = -Iinclude -IlibDaisy/src -IDaisySP/Source

# Daisy build system
SYSTEM_FILES_DIR = libDaisy/core
include $(SYSTEM_FILES_DIR)/Makefile
