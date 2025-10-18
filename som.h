#ifndef SOM_H
#define SOM_H

#include <vector>
#include <string>
using namespace std;

void inicializarPesos(vector <vector<float>>& pesos, int coluna);
void TreinarModelo();
void usarRede(const string& caminhoEntrada, const string& caminhoSaida, const string& caminhoPesos);


#endif                  