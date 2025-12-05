#include <VitorSerra-project-1_inferencing.h> 

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <WiFi.h>
#include <PubSubClient.h>

const char* ssid = "AMF-CORP";
const char* password = "@MF$4515";

const char* mqtt_server = "test.mosquitto.org"; 
const char* mqtt_topic = "vitor/tinyml/movimento"; 

// --- 3. DEFINIÇÕES DE HARDWARE E OBJETOS ---
Adafruit_MPU6050 mpu;
WiFiClient espClient;
PubSubClient client(espClient);

const int ledVermelho = 4;
const int ledAmarelo = 5;
const int ledVerde = 18;

// --- 4. CONFIGURAÇÕES DO MODELO ---
float confiancaMinima = 0.7; 
static bool debug_nn = false; 

void setup_wifi() {
    delay(10);
    Serial.println();
    Serial.print("Conectando-se a ");
    Serial.println(ssid);

    WiFi.begin(ssid, password);

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println("");
    Serial.println("WiFi conectado");
    Serial.println("Endereço IP: ");
    Serial.println(WiFi.localIP());
}

void reconnect() {
    while (!client.connected()) {
        Serial.print("Tentando conexão MQTT...");
        String clientId = "ESP32Client-";
        clientId += String(random(0xffff), HEX);

        if (client.connect(clientId.c_str())) {
            Serial.println("conectado");
        } else {
            Serial.print("falhou, rc=");
            Serial.print(client.state());
            Serial.println(" tentando novamente em 5 segundos");
            delay(5000);
        }
    }
}

void setup()
{
    Serial.begin(115200);
    while (!Serial);

    setup_wifi();
    client.setServer(mqtt_server, 1883);

    Serial.println("Iniciando Sistema de Inferência TinyML...");

    pinMode(ledVermelho, OUTPUT);
    pinMode(ledAmarelo, OUTPUT);
    pinMode(ledVerde, OUTPUT);
    
    digitalWrite(ledVermelho, LOW);
    digitalWrite(ledAmarelo, LOW);
    digitalWrite(ledVerde, LOW);

    if (!mpu.begin()) {
        Serial.println("ERRO: MPU6050 não encontrado!");
        while (1) { delay(10); }
    }
    Serial.println("MPU6050 Conectado!");

    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
}

void loop()
{
    if (!client.connected()) {
        reconnect();
    }
    client.loop();

    ei_printf("Aguardando dados...\n");

    float buffer[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE] = { 0 };

    for (size_t ix = 0; ix < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE; ix += 3) {
        uint64_t next_tick = micros() + (EI_CLASSIFIER_INTERVAL_MS * 1000);

        sensors_event_t a, g, temp;
        mpu.getEvent(&a, &g, &temp);

        buffer[ix] = a.acceleration.x;
        buffer[ix + 1] = a.acceleration.y;
        buffer[ix + 2] = a.acceleration.z;

        uint64_t time_to_wait = next_tick - micros();
        delayMicroseconds(time_to_wait);
    }

    // --- INFERÊNCIA ---
    signal_t signal;
    int err = numpy::signal_from_buffer(buffer, EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE, &signal);
    if (err != 0) {
        ei_printf("Erro sinal: %d\n", err);
        return;
    }

    ei_impulse_result_t result = { 0 };
    err = run_classifier(&signal, &result, debug_nn);
    if (err != EI_IMPULSE_OK) {
        ei_printf("Erro classificação: %d\n", err);
        return;
    }

    // --- DECISÃO E ENVIO MQTT ---
    
    String classeVencedora = "";
    float maiorConfianca = 0.0;

    for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
        if (result.classification[ix].value > maiorConfianca) {
            maiorConfianca = result.classification[ix].value;
            classeVencedora = String(result.classification[ix].label);
        }
    }
    if (maiorConfianca > confiancaMinima) {
        
        digitalWrite(ledVermelho, LOW);
        digitalWrite(ledAmarelo, LOW);
        digitalWrite(ledVerde, LOW);

        // Prepara mensagem JSON para enviar no MQTT
        // Formato: {"classe": "EixoX", "confianca": 0.98}
        String mensagemMQTT = "{\"classe\": \"" + classeVencedora + "\", \"confianca\": " + String(maiorConfianca) + "}";
        char msgBuffer[100];
        mensagemMQTT.toCharArray(msgBuffer, 100);

        // Verifica qual classe venceu, acende LED e publica
        if (classeVencedora == "EixoX") {
            digitalWrite(ledVermelho, HIGH);
            Serial.println(">>> Eixo X detectado. Publicando MQTT...");
            client.publish(mqtt_topic, msgBuffer);
        }
        else if (classeVencedora == "EixoY") {
            digitalWrite(ledAmarelo, HIGH);
            Serial.println(">>> Eixo Y detectado. Publicando MQTT...");
            client.publish(mqtt_topic, msgBuffer);
        }
        else if (classeVencedora == "EixoZ" || classeVencedora == "shake_z") {
            digitalWrite(ledVerde, HIGH);
            Serial.println(">>> Eixo Z detectado. Publicando MQTT...");
            client.publish(mqtt_topic, msgBuffer);
        }
        else if (classeVencedora == "stoped") {
             Serial.println(">>> Parado.");
        }

    } else {
        Serial.println(">>> Incerteza.");
    }
    
    Serial.println("---------------------------------------");
    delay(100); 
}