const int LDR_PIN = A0;           
const int THRESHOLD = 100;        
const int BIT_DELAY = 1000;       
const int SAMPLE_DELAY = 500;     
const int TIMEOUT = 15000;        

const int LEDS[] = {8, 3, 4, 5, 6, 7}; 
const int NUM_LEDS = 6;

int leituraAnterior = 0;
unsigned long ultimaLeitura = 0;

void setup() {
  Serial.begin(900);
  pinMode(LDR_PIN, INPUT);

  for (int i = 0; i < NUM_LEDS; i++) {
    pinMode(LEDS[i], OUTPUT);
    digitalWrite(LEDS[i], LOW);
  }

  delay(1000);
  int leituraAmbiente = analogRead(LDR_PIN);
  Serial.print("[DEBUG] Leitura ambiente: ");
  Serial.println(leituraAmbiente);
  Serial.print("[DEBUG] Threshold atual: ");
  Serial.println(THRESHOLD);

  Serial.println("[DEBUG] Iniciando monitoramento contínuo do LDR...");
  Serial.println("---");
}

void loop() {
  int leituraAtual = analogRead(LDR_PIN);

  if (leituraAtual >= THRESHOLD) {
    modoEspera();   
    delay(10);      
    return;         
  }

  Serial.println("[DEBUG] Luz detectada - iniciando recepção...");
  if (aguardarSinalInicio()) {
    Serial.println("[DEBUG] Sinal de INICIO detectado!");
    delay(100);

    if (aguardarBitInicio()) {
      Serial.println("[DEBUG] Bit de início detectado!");
      byte byteInicio = receberByte();

      Serial.print("[DEBUG] Byte de início recebido: 0x");
      Serial.println(byteInicio, HEX);

      if (byteInicio == 0xFF) {
        Serial.println("[DEBUG] Byte de início válido (0xFF)");
        delay(20);
        byte tamanho = receberByte();

        Serial.print("[DEBUG] Tamanho da mensagem: ");
        Serial.println(tamanho);

        if (tamanho > 0 && tamanho < 100) {
          String mensagem = "";

          Serial.println("[DEBUG] Recebendo caracteres...");
          for (int i = 0; i < tamanho; i++) {
            delay(20);
            byte caractere = receberByte();
            Serial.print("[DEBUG] Caractere ");
            Serial.print(i + 1);
            Serial.print(": '");
            Serial.print((char)caractere);
            Serial.print("' (0x");
            Serial.print(caractere, HEX);
            Serial.println(")");
            mensagem += (char)caractere;
          }

          delay(20);
          byte byteFim = receberByte();

          Serial.print("[DEBUG] Byte de fim recebido: 0x");
          Serial.println(byteFim, HEX);

          if (byteFim == 0xFE) {
            Serial.println("[DEBUG] Byte de fim válido (0xFE)");
            Serial.println("[DEBUG] Aguardando sinal de FIM (2s de luz)...");
            if (aguardarSinalFim()) {
              Serial.println("[DEBUG] Sinal de FIM detectado!");
              Serial.println();
              Serial.println("========================================");
              Serial.println(">>> MENSAGEM RECEBIDA COM SUCESSO <<<");
              Serial.print(">>> MENSAGEM: ");
              Serial.println(mensagem);
              Serial.println("========================================");
              Serial.println();
            } else {
              Serial.println("[ERRO] Sinal de fim não detectado!");
            }
          } else {
            Serial.println("[ERRO] Byte de fim inválido!");
          }
        } else {
          Serial.println("[ERRO] Tamanho de mensagem inválido!");
        }
      } else {
        Serial.println("[ERRO] Byte de início inválido!");
      }
    } else {
      Serial.println("[DEBUG] Timeout aguardando bit de início");
    }
  }

  delay(10);
}

void modoEspera() {
  static unsigned long ultimaTroca = 0;
  static int indiceAtual = 0;

  const unsigned long INTERVALO = 200; 

  if (millis() - ultimaTroca >= INTERVALO) {
    ultimaTroca = millis();

    ledsApagar();
    digitalWrite(LEDS[indiceAtual], HIGH);

    indiceAtual++;
    if (indiceAtual >= NUM_LEDS) indiceAtual = 0;
  }
}

byte receberByte() {
  byte dados = 0;
  Serial.println("[DEBUG] Recebendo byte...");

  for (int i = 7; i >= 0; i--) {
    delay(SAMPLE_DELAY);
    int leitura = analogRead(LDR_PIN);
    bool bit = (leitura < THRESHOLD);

    Serial.print("[DEBUG] Bit ");
    Serial.print(7 - i);
    Serial.print(": Leitura=");
    Serial.print(leitura);
    Serial.print(" -> ");
    Serial.println(bit ? "1 (LUZ)" : "0 (ESCURO)");

    if (bit) {
      ledsRecebendo1();
    } else {
      ledsRecebendo0();
    }

    if (bit) {
      dados |= (1 << i);
    }

    delay(SAMPLE_DELAY);
  }

  ledsApagar(); 

  Serial.print("[DEBUG] Byte completo: 0b");
  Serial.print(dados, BIN);
  Serial.print(" (0x");
  Serial.print(dados, HEX);
  Serial.print(") = '");
  if (dados >= 32 && dados <= 126) Serial.print((char)dados);
  Serial.println("'");

  delay(500);
  return dados;
}

void ledsApagar() {
  for (int i = 0; i < NUM_LEDS; i++) digitalWrite(LEDS[i], LOW);
}

void ledsRecebendo0() {
  for (int i = 0; i < NUM_LEDS; i++) digitalWrite(LEDS[i], HIGH);
}

void ledsRecebendo1() {
  ledsApagar();
  digitalWrite(3, HIGH);
  digitalWrite(8, HIGH);
}

bool aguardarBitInicio() {
  unsigned long inicio = millis();
  Serial.println("[DEBUG] Função aguardarBitInicio() chamada");

  while (millis() - inicio < TIMEOUT) {
    int leitura = analogRead(LDR_PIN);
    if (leitura < THRESHOLD) {
      Serial.println("[DEBUG] Luz detectada abaixo do threshold!");
      delay(BIT_DELAY);
      return true;
    }
    delay(1);
  }
  Serial.println("[DEBUG] Timeout atingido em aguardarBitInicio()");
  return false;
}

bool aguardarSinalInicio() {
  unsigned long inicio = millis();
  unsigned long tempoLuzContinua = 0;
  bool luzDetectada = false;

  while (millis() - inicio < TIMEOUT) {
    int leitura = analogRead(LDR_PIN);

    if (leitura < THRESHOLD) {
      if (!luzDetectada) {
        luzDetectada = true;
        tempoLuzContinua = millis();
        Serial.println("[DEBUG] Luz detectada, contando tempo...");
      }
      if (millis() - tempoLuzContinua >= 1600) {
        Serial.print("[DEBUG] Luz contínua por ");
        Serial.print(millis() - tempoLuzContinua);
        Serial.println("ms - Sinal de início confirmado!");
        return true;
      }
    } else {
      luzDetectada = false;
    }
    delay(10);
  }
  return false;
}

bool aguardarSinalFim() {
  unsigned long inicio = millis();
  unsigned long tempoLuzContinua = 0;
  bool luzDetectada = false;

  while (millis() - inicio < 3000) {
    int leitura = analogRead(LDR_PIN);

    if (leitura < THRESHOLD) {
      if (!luzDetectada) {
        luzDetectada = true;
        tempoLuzContinua = millis();
        Serial.println("[DEBUG] Luz de fim detectada, contando tempo...");
      }
      if (millis() - tempoLuzContinua >= 1800) {
        Serial.print("[DEBUG] Luz contínua por ");
        Serial.print(millis() - tempoLuzContinua);
        Serial.println("ms - Sinal de fim confirmado!");
        return true;
      }
    } else {
      luzDetectada = false;
    }
    delay(10);
  }
  return false;
}