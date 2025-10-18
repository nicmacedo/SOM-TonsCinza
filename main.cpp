#include <iostream>
#include <vector>
#include "som.h"
using namespace std;

int main() {
    TreinarModelo();
    string entrada = "entrada.png";
    string saida = "saida_reduzida.png";
    string pesos = "pesos_som.csv";
    usarRede(entrada, saida, pesos);

    return 0;
}