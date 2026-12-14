CXX      := g++
CXXFLAGS := -Iinclude -std=c++17 -O3 -fno-exceptions -fno-rtti \
            -mgeneral-regs-only -mno-sse -mno-avx \
            -Wall -Wextra -Werror -Wno-unused-function
LDFLAGS  :=

CORE_SRCS := src/dyadic_krawczyk.cpp src/swar_crt15_sos.cpp \
             src/lattice_gauge_smt.cpp src/morphisms.cpp
CORE_HDRS := include/zerofp_cap_abi.h include/zerofp_cap.hpp

TARGET    := libzerofp_cap.so
TEST_BIN  := tests/verify_zerofp_cap

.PHONY: all test verify clean

all: $(TARGET) $(TEST_BIN) verify

$(TARGET): $(CORE_SRCS) $(CORE_HDRS)
	$(CXX) $(CXXFLAGS) -fPIC -shared $(CORE_SRCS) -o $(TARGET) $(LDFLAGS)

$(TEST_BIN): tests/verify_zerofp_cap.cpp $(TARGET)
	$(CXX) $(CXXFLAGS) tests/verify_zerofp_cap.cpp -L. -Wl,-rpath,'$$ORIGIN/..' -lzerofp_cap $(LDFLAGS) -o $(TEST_BIN)

test: $(TARGET) $(TEST_BIN)
	./$(TEST_BIN)

verify: $(TARGET) $(TEST_BIN)
	@for bin in $(TARGET) $(TEST_BIN); do \
		hw_fp=$$(objdump -d "$$bin" | awk -F'\t' 'NF>=3{split($$3,a," "); print a[1]}' | grep -Eic '^(f(ld|st|add|sub|mul|div|com|chs|abs|sqrt|sin|cos)|v?(add|sub|mul|div|sqrt|min|max|fmadd|fmsub|cvt|comi|ucomi|mov)[sp][sd]$$)' || true); \
		blas=$$(nm -u "$$bin" 2>/dev/null | grep -Eic 'cblas_|dgemm_|LAPACKE_|openblas|libblas' || true); \
		echo "[ZERO-FP GATE] $$bin: HW_FP=$$hw_fp BLAS=$$blas"; \
		test "$$hw_fp" -eq 0 && test "$$blas" -eq 0; \
	done

clean:
	rm -f $(TARGET) $(TEST_BIN) *.o src/*.o tests/*.o
