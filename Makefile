# Makefile do trabalho de van Emde Boas + tabela de dispersao 5-universal.
#
#   make build              compila e gera programa.exe
#   make run                executa com o arquivo padrao ($(INPUT))
#   make run INPUT=arq.txt  executa com outro arquivo de entrada
#   make clean              remove o executavel

CXX      = g++
CXXFLAGS = -O2 -std=c++17 -Wall
SRC      = main.cpp veb.cpp
INPUT    = entrada.txt

build: $(SRC) hash_table.hpp veb.hpp
	$(CXX) $(CXXFLAGS) $(SRC) -o programa.exe

run:
	./programa.exe $(INPUT)

clean:
	rm -f programa.exe
