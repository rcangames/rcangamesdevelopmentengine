# RGDE - RCAN Games Development Engine
# Cekirdek (motor-bagimsiz) kutuphane, testler ve CLI icin derleme kurallari.
#
# Kullanim:
#   make          -> cekirdek kutuphane, testler ve CLI
#   make test     -> testleri derle ve calistir
#   make clean    -> ciktilari sil
#
# UE5 entegrasyonu bu Makefile ile yapilmaz; UE modulleri UnrealBuildTool ile
# derlenir (bkz. Documentation/Setup.md). Bu dosya UE olmadan dogrulanabilen
# katmani uretir.

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic
INCLUDES := -IEngine/Core/Include
LDFLAGS  :=

# Cikti dizini UBT platform adiyla ayni olmali; RCANCore.Build.cs bu yolu arar.
OUT      := Build/Native/Linux
OBJDIR   := $(OUT)/obj
CORE_SRC := $(wildcard Engine/Core/Private/RGDE/Core/*.cpp)
CORE_OBJ := $(patsubst Engine/Core/Private/RGDE/Core/%.cpp,$(OBJDIR)/%.o,$(CORE_SRC))
LIB      := $(OUT)/libRGDE_CORE.a
TESTS    := $(OUT)/rgde-tests
CLI      := $(OUT)/rgde-cli

.PHONY: all test clean

all: $(LIB) $(TESTS) $(CLI)

$(OBJDIR)/%.o: Engine/Core/Private/RGDE/Core/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -MMD -MP -c $< -o $@

$(LIB): $(CORE_OBJ)
	@mkdir -p $(@D)
	ar rcs $@ $^

$(TESTS): Tests/test_main.cpp $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(LIB) $(LDFLAGS) -o $@

$(CLI): Tools/rgde-cli/main.cpp $(LIB)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< $(LIB) $(LDFLAGS) -o $@

test: $(TESTS)
	./$(TESTS)

clean:
	rm -rf $(OUT)

-include $(CORE_OBJ:.o=.d)
