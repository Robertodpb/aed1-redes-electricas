CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic -O2
PROGRAMA := redes
FUENTE := src/main.cpp

.PHONY: all descargar experimentos graficas clean

all: $(PROGRAMA)

$(PROGRAMA): $(FUENTE)
	$(CXX) $(CXXFLAGS) $(FUENTE) -o $(PROGRAMA)

descargar:
	python3 scripts/descargar_casos.py

experimentos: $(PROGRAMA)
	./$(PROGRAMA) --todo data results

graficas:
	python3 scripts/generar_graficas.py

clean:
	rm -f $(PROGRAMA)
	rm -rf data/*.graph results/*.csv results/*.png