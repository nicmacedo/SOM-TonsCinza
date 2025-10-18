#include "som.h"
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iostream>
#include <cmath> 
#include <limits> 
#include <cstdlib>
#include <ctime>
// Bibliotecas para ler/salvar PNG
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

using namespace std;

// Quantidade de neurônios na grade SOM (5x5)
const int NUM_NEURONIOS = 25;
const float taxaAprendizadoInicial = 0.3f;
const float sigmaInicial = 2.0f;
float taxaAprendizado = taxaAprendizadoInicial;
float sigma = sigmaInicial;

// Inicializa os pesos dos neurônios com valores aleatórios entre 0 e 1
void inicializarPesos(vector<vector<float>>& pesos, int coluna) {
    pesos.clear();
    pesos.reserve(NUM_NEURONIOS);

    for (int i = 0; i < NUM_NEURONIOS; i++) {
        vector<float> peso;
        peso.reserve(coluna);

        for (int j = 0; j < coluna; j++) {
            // Gera um número aleatório 'r' no intervalo [0.0, 1.0]
            float r = static_cast<float>(rand()) / RAND_MAX;
            peso.push_back(r);
        }
        pesos.push_back(peso);
    }
}

void TreinarModelo() {
    //gerar a entrada normalizada
    vector<vector<float>> treino;
    treino.reserve(256);
    for (int i = 0; i < 256; i++) {
        treino.push_back({ i / 255.0f });
    }

    int coluna = 1;
    vector<vector<float>> pesos;

    srand(static_cast<unsigned int>(time(NULL)));
    inicializarPesos(pesos, coluna);

    int numAmostras = static_cast<int>(treino.size());
    if (numAmostras <= 0) {
        cout << "Sem amostras para treinar.\n";
        return;
    }

    int numEpocas = 200;
    // Cálculo do Tau baseado no número total de iterações para um decaimento suave.
    float totalIteracoes = static_cast<float>(numEpocas * numAmostras);
    float tau = totalIteracoes / 2.0f; 

    int k = 0; // Contador global de iterações

    for(int epoca = 0; epoca < numEpocas; epoca++){
        for (int i = 1; i < static_cast<int>(treino.size()); i++) {
            k++; // Incrementa o contador global a cada amostra
            
            vector<float> entrada = treino[i];

            // --------- Encontrar o neurônio vencedor (distância euclidiana) ---------
            float menorDistancia = numeric_limits<float>::max();
            int indiceVencedor = -1;

            for (int n = 0; n < NUM_NEURONIOS; n++) {
                float soma = 0.0f;
                for (int c = 0; c < coluna; c++) {
                    float diferenca = entrada[c] - pesos[n][c];
                    soma += diferenca * diferenca;
                }
                float distancia = sqrt(soma);
                if (distancia < menorDistancia) {
                    menorDistancia = distancia;
                    indiceVencedor = n;
                }
            }

            // --------- Distância do vizinho (dij)^2 ---------
            vector<float> distanciasVizinho(NUM_NEURONIOS, 0.0f);
            int linhaVencedor = indiceVencedor / 5;
            int colunaVencedor = indiceVencedor % 5;
            for (int n = 0; n < NUM_NEURONIOS; n++) {
                int linhaN = n / 5;
                int colunaN = n % 5;
                float dist = sqrtf(static_cast<float>((linhaVencedor - linhaN) * (linhaVencedor - linhaN) +
                                                      (colunaVencedor - colunaN) * (colunaVencedor - colunaN)));
                distanciasVizinho[n] = dist * dist; // (dij)^2   
            }   

            // --------- Função de vizinhança ---------
            vector<float> influencia(NUM_NEURONIOS, 0.0f);
            for (int n = 0; n < NUM_NEURONIOS; n++) {
                influencia[n] = expf(-distanciasVizinho[n] / (2.0f * sigma * sigma));
            }

            // --------- Atualizar pesos ---------
            for (int n = 0; n < NUM_NEURONIOS; n++) {
                for (int c = 0; c < coluna; c++) {
                    pesos[n][c] += taxaAprendizado * influencia[n] * (entrada[c] - pesos[n][c]);
                }
            }

            // --------- Atualizar sigma e taxa (USANDO k) -------------
            sigma = sigmaInicial * expf(-static_cast<float>(k) / tau);
            taxaAprendizado = taxaAprendizadoInicial * expf(-static_cast<float>(k) / tau);

            // imprimir progresso
            if (k % 100 == 0) { 
                cout << "Treinadas " << k << " de " << static_cast<int>(totalIteracoes) << " entradas." << endl;
                cout << "Sigma: " << sigma << endl;
                cout << "Taxa de Aprendizado: " << taxaAprendizado << endl;
            }
        }
    }
    // --- Salvar pesos ---
    ofstream wout("pesos_som.csv");
    for (int n = 0; n < NUM_NEURONIOS; n++) {
        // converte de [0,1] para [0,255]
        wout << pesos[n][0] * 255.0f << "\n";
    }
    wout.close();

    cout << "✅ Treinamento concluído!" << endl;
    cout << "✅ Pesos salvos em pesos_som.csv" << endl;
}

vector<float> lerPesos(const string& caminhoCSV) {
    vector<float> pesos;
    ifstream arquivo(caminhoCSV);
    if (!arquivo.is_open()) {
        cerr << "Erro ao abrir o arquivo de pesos: " << caminhoCSV << endl;
        return pesos;
    }

    string linha;
    while (getline(arquivo, linha)) {
        stringstream ss(linha);
        float valor;
        ss >> valor;
        pesos.push_back(valor);
    }

    arquivo.close();
    cout << "Pesos carregados: " << pesos.size() << endl;
    return pesos;
}

// Função que aplica o SOM na imagem
void usarRede(const string& caminhoEntrada, const string& caminhoSaida, const string& caminhoPesos) {
    // 1. Ler pesos do CSV
    vector<float> pesos_som = lerPesos(caminhoPesos);
    if (pesos_som.empty()) {
        cerr << "Erro: não há pesos carregados." << endl;
        return;
    }

    // 2. Carregar imagem PNG (em tons de cinza)
    int largura, altura, canais;
    unsigned char* img = stbi_load(caminhoEntrada.c_str(), &largura, &altura, &canais, 1); // Transforma em tons de cinza

    if (!img) {
        cerr << "Erro ao carregar imagem: " << caminhoEntrada << endl;
        return;
    }

    vector<unsigned char> img_saida(largura * altura);

    // 3. Aplicar o SOM (substituir cada pixel pelo peso mais próximo)
    for (int i = 0; i < largura * altura; i++) {
        float pixel = img[i];
        float melhorDif = 1e9;
        float melhorPeso = 0;

        for (float w : pesos_som) {
            float dif = fabs(pixel - w);
            if (dif < melhorDif) {
                melhorDif = dif;
                melhorPeso = w;
            }
        }

        img_saida[i] = static_cast<unsigned char>(melhorPeso);
    }

    // 4. Salvar imagem resultante
    if (stbi_write_png(caminhoSaida.c_str(), largura, altura, 1, img_saida.data(), largura) == 0) {
        cerr << "Erro ao salvar imagem: " << caminhoSaida << endl;
    } else {
        cout << "Imagem reduzida salva em: " << caminhoSaida << endl;
    }

    stbi_image_free(img);
}

