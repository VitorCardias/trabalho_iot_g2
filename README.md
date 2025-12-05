# 🧠 Projeto TinyML: Classificador de Movimentos com ESP32

Este projeto utiliza um **ESP32** e um acelerômetro **MPU6050** para classificar movimentos físicos (Eixo X, Y, Z e Parado) utilizando Machine Learning embarcado (TinyML) via **Edge Impulse**. Os resultados são comunicados via protocolo **MQTT**.

---

## 🛠️ Hardware Utilizado
* **Microcontrolador:** ESP32
* **Sensor:** Acelerômetro e Giroscópio MPU6050
* **Atuadores:** 3 LEDs (Vermelho, Amarelo, Verde) para indicação visual
* **Comunicação:** Wi-Fi + MQTT

---

## ⚙️ Parametrização da Janela (Window Settings)

Estes são os parâmetros utilizados na coleta e processamento dos dados no Edge Impulse:

| Parâmetro | Valor | Descrição |
| :--- | :--- | :--- |
| **Window Size** | `2000 ms` | Tamanho da janela de captura |
| **Window Increase** | `80 ms` | Deslocamento da janela |
| **Frequency** | `62.5 Hz` | Taxa de amostragem do sensor |
| **Classes** | `4` | (EixoX, EixoY, EixoZ, Parado) |

---

## 📊 Resultados do Treinamento

Abaixo estão os gráficos gerados após o treinamento da Rede Neural.

### 1. Acurácia e Perda (Accuracy & Loss)
> O gráfico abaixo demonstra a evolução do aprendizado do modelo ao longo das épocas.

![Gráfico de Acurácia e Loss](blob:https://web.whatsapp.com/35cab384-42d6-4108-ab85-7b8e3cf06df0)

* **Acurácia Final:** `98.5%` (Exemplo: edite aqui)
* **Loss Final:** `0.02` (Exemplo: edite aqui)

### 2. Matriz de Confusão (Confusion Matrix)
> A matriz abaixo mostra a performance do modelo em distinguir corretamente cada classe.

![Confusion Matrix](blob:https://web.whatsapp.com/35cab384-42d6-4108-ab85-7b8e3cf06df0)

---

## 📡 Comunicação MQTT

Quando um movimento é detectado com confiança superior a `70%`, o ESP32 publica uma mensagem JSON no tópico MQTT.

**Tópico:** `vitor/tinyml/movimento`

### Exemplo de Mensagem JSON (Payload):

```json
{
  "classe": "EixoX",
  "confianca": 0.98
}