const int laserPin = 2;          
const int ledPins[] = {3, 4, 5, 6, 7, 8}; 
const int ledVerde = 12;         
const int ledVermelho = 13;      

const int bitDelay = 980;        
const int numLeds = sizeof(ledPins) / sizeof(ledPins[0]);

bool enviando = false;           

void setup() {
  pinMode(laserPin, OUTPUT);
  digitalWrite(laserPin, LOW);

  pinMode(ledVerde, OUTPUT);
  pinMode(ledVermelho, OUTPUT);
  digitalWrite(ledVerde, HIGH);   
  digitalWrite(ledVermelho, LOW); 

  for (int i = 0; i < numLeds; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }

  Serial.begin(9600);
  Serial.println("Digite uma mensagem e pressione Enter para enviar via laser:"); // o codigo do receptor só suporta uma letra por vez
}

void loop() {

  if (Serial.available() > 0) {
    enviando = true;
    String msg = Serial.readStringUntil('\n');
    msg.trim();

    if (msg.length() > 0) {
      Serial.print("Enviando mensagem: ");
      Serial.println(msg);

      digitalWrite(laserPin, HIGH);
      ligarTodosLeds();
      delay(2000);
      digitalWrite(laserPin, LOW);
      apagarLeds();
      delay(500);

      for (int i = 0; i < msg.length(); i++) {
        char c = msg[i];
        Serial.print("Caractere: ");
        Serial.print(c);
        Serial.print(" -> ");

        for (int b = 7; b >= 0; b--) {
          int bitValue = (c >> b) & 1;
          Serial.print(bitValue);

          if (bitValue == 1) {
            digitalWrite(laserPin, HIGH);
            ligarBitsUm();
          } else {
            digitalWrite(laserPin, LOW);
            ligarBitsZero();
          }

          delay(bitDelay);
          apagarLeds();
        }

        Serial.println();
        digitalWrite(laserPin, LOW);
        delay(bitDelay * 2);
      }

      Serial.println("Mensagem enviada!");
      Serial.println("---------------------------");
    }

    enviando = false;
  } 
  else {

    animacaoIdle();
  }
}

void ligarBitsUm() {
  apagarLeds();
  digitalWrite(3, HIGH);
  digitalWrite(4, HIGH);
  digitalWrite(ledVerde, HIGH);
  digitalWrite(ledVermelho, LOW);
}

void ligarBitsZero() {
  apagarLeds();
  for (int i = 0; i < numLeds; i++) {
    digitalWrite(ledPins[i], HIGH);
  }
  digitalWrite(ledVerde, LOW);
  digitalWrite(ledVermelho, HIGH);
}

void ligarTodosLeds() {
  for (int i = 0; i < numLeds; i++) {
    digitalWrite(ledPins[i], HIGH);
  }
}

void apagarLeds() {
  for (int i = 0; i < numLeds; i++) {
    digitalWrite(ledPins[i], LOW);
  }
}

void animacaoIdle() {
  static unsigned long ultimoTempo = 0;
  static int ledAtual = 0;
  static int brilho = 0;
  static int direcao = 5; 

  if (millis() - ultimoTempo > 150) {
    apagarLeds();
    digitalWrite(ledPins[ledAtual], HIGH);

    ledAtual++;
    if (ledAtual >= numLeds) {
      ledAtual = 0;
    }

    ultimoTempo = millis();
  }

  brilho += direcao;
  if (brilho <= 0 || brilho >= 255) direcao = -direcao;

  analogWrite(ledVermelho, brilho);
  analogWrite(ledVerde, LOW);

  delay(10); 
}