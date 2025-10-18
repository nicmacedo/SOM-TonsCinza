import numpy as np
import matplotlib.pyplot as plt
import csv

# Lê o arquivo com os pesos
with open("pesos_som.csv", "r") as f:
    reader = csv.reader(f)
    pesos_som = [float(row[0]) for row in reader]

# Verifica se há 25 valores
if len(pesos_som) != 25:
    raise ValueError(f"O arquivo deve conter 25 valores, mas tem {len(pesos_som)}")

# Converte para matriz 5x5
som_matrix = np.array(pesos_som).reshape((5, 5))

print("Matriz SOM 5x5 (valores dos neurônios):")
print(som_matrix)

# Normaliza os valores para visualização (0–1)
som_norm = som_matrix / 255.0

# Exibe o mapa SOM em tons de cinza
plt.imshow(som_norm, cmap='gray', interpolation='nearest')
plt.title("Mapa SOM 5x5 - Tons de Cinza")
plt.colorbar(label='Intensidade (0–255)')
plt.show()