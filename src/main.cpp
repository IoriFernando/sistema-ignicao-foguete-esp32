#include <WiFi.h>
#include <WebServer.h>

// -------- CONFIGURAÇÕES --------
const char* ssid = "Teste";
const char* password = "teste123";

const int relePin = 33;   // Pino do relé
bool releState = false;    // Estado do relé
unsigned long releOnTime = 0;          // Momento em que o relé foi ligado
const unsigned long releDuration = 5000; // 5 segundos
bool releTemporizado = false;          // Controle do temporizador

WebServer server(80);      // Cria servidor na porta 80

// -------- PÁGINA HTML --------
const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Controle de Relé ESP32</title>
  <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
  <style>
    :root {
      --primary-color: #2c3e50;
      --secondary-color: #3498db;
      --success-color: #2ecc71;
      --danger-color: #e74c3c;
      --light-color: #ecf0f1;
      --dark-color: #34495e;
      --shadow: 0 4px 6px rgba(0, 0, 0, 0.1);
      --radius: 12px;
    }

    * {
      margin: 0;
      padding: 0;
      box-sizing: border-box;
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
    }

    body {
      background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
      min-height: 100vh;
      display: flex;
      justify-content: center;
      align-items: center;
      padding: 20px;
    }

    .container {
      background-color: white;
      border-radius: var(--radius);
      box-shadow: var(--shadow);
      width: 100%;
      max-width: 500px;
      padding: 30px;
      text-align: center;
    }

    h1 {
      color: var(--primary-color);
      margin-bottom: 10px;
      font-size: 1.8rem;
    }

    .subtitle {
      color: #7f8c8d;
      margin-bottom: 30px;
      font-size: 1rem;
    }

    .status-container {
      background-color: var(--light-color);
      border-radius: var(--radius);
      padding: 20px;
      margin: 25px 0;
      transition: all 0.3s ease;
    }

    .status-label {
      font-size: 0.9rem;
      color: #7f8c8d;
      margin-bottom: 5px;
    }

    .status-indicator {
      display: flex;
      align-items: center;
      justify-content: center;
      font-size: 1.5rem;
      font-weight: bold;
      gap: 10px;
    }

    .status-dot {
      width: 20px;
      height: 20px;
      border-radius: 50%;
      background-color: var(--danger-color);
      transition: all 0.3s ease;
    }

    .status-dot.active {
      background-color: var(--success-color);
      box-shadow: 0 0 10px var(--success-color);
    }

    .status-text {
      color: var(--dark-color);
    }

    .btn-toggle {
      background: linear-gradient(to right, var(--secondary-color), #2980b9);
      color: white;
      border: none;
      border-radius: var(--radius);
      padding: 18px 30px;
      font-size: 1.2rem;
      font-weight: bold;
      cursor: pointer;
      transition: all 0.3s ease;
      box-shadow: var(--shadow);
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 12px;
      margin: 0 auto 30px;
      width: 100%;
      max-width: 300px;
    }

    .btn-toggle:hover {
      transform: translateY(-3px);
      box-shadow: 0 6px 12px rgba(0, 0, 0, 0.15);
    }

    .btn-toggle:active {
      transform: translateY(1px);
    }

    .btn-toggle:disabled {
      background: #bdc3c7;
      cursor: not-allowed;
      transform: none;
      box-shadow: none;
    }

    .last-update {
      font-size: 0.8rem;
      color: #95a5a6;
      margin-top: 20px;
    }

    .device-info {
      display: flex;
      justify-content: space-between;
      margin-top: 30px;
      padding-top: 20px;
      border-top: 1px solid #eee;
      font-size: 0.85rem;
      color: #7f8c8d;
    }

    .info-item {
      display: flex;
      flex-direction: column;
      align-items: center;
    }

    .info-value {
      font-weight: bold;
      color: var(--primary-color);
      margin-top: 5px;
    }

    .loading {
      display: none;
      margin: 20px auto;
      width: 40px;
      height: 40px;
      border: 4px solid #f3f3f3;
      border-top: 4px solid var(--secondary-color);
      border-radius: 50%;
      animation: spin 1s linear infinite;
    }

    @keyframes spin {
      0% { transform: rotate(0deg); }
      100% { transform: rotate(360deg); }
    }

    @media (max-width: 600px) {
      .container {
        padding: 20px;
      }
      
      h1 {
        font-size: 1.5rem;
      }
      
      .btn-toggle {
        padding: 16px 20px;
        font-size: 1.1rem;
      }
      
      .device-info {
        flex-direction: column;
        gap: 15px;
      }
    }

    @media (max-width: 400px) {
      .container {
        padding: 15px;
      }
      
      h1 {
        font-size: 1.3rem;
      }
      
      .btn-toggle {
        padding: 14px 15px;
        font-size: 1rem;
      }
    }

    /* Animações para feedback visual */
    @keyframes pulse {
      0% { transform: scale(1); }
      50% { transform: scale(1.05); }
      100% { transform: scale(1); }
    }

    .pulse {
      animation: pulse 0.5s ease;
    }
  </style>
</head>
<body>
  <div class="container">
    <h1><i class="fas fa-microchip"></i> Controle de Relé ESP32</h1>
    <p class="subtitle">Controle remoto do dispositivo via interface web</p>
    
    <div class="status-container">
      <div class="status-label">ESTADO ATUAL</div>
      <div class="status-indicator">
        <div class="status-dot" id="statusDot"></div>
        <span class="status-text" id="statusText">DESLIGADO</span>
      </div>
    </div>
    
    <button class="btn-toggle" id="toggleButton" onclick="toggleRele()">
      <i class="fas fa-power-off"></i>
      <span id="buttonText">LIGAR RELÉ</span>
    </button>
    
    <div class="loading" id="loadingSpinner"></div>
    
    <div class="last-update">
      <i class="far fa-clock"></i> Última atualização: <span id="lastUpdate">--:--:--</span>
    </div>
    
    <div class="device-info">
      <div class="info-item">
        <span><i class="fas fa-wifi"></i> Status da Conexão</span>
        <span class="info-value" id="connectionStatus">Conectado</span>
      </div>
      <div class="info-item">
        <span><i class="fas fa-sync-alt"></i> Atualização Automática</span>
        <span class="info-value">5 segundos</span>
      </div>
    </div>
  </div>

  <script>
    // Estado inicial
    let releState = false;
    let lastUpdateTime = null;
    
    // Elementos da interface
    const toggleButton = document.getElementById('toggleButton');
    const buttonText = document.getElementById('buttonText');
    const statusText = document.getElementById('statusText');
    const statusDot = document.getElementById('statusDot');
    const loadingSpinner = document.getElementById('loadingSpinner');
    const lastUpdateElement = document.getElementById('lastUpdate');
    const connectionStatusElement = document.getElementById('connectionStatus');
    
    // Função para atualizar a interface baseada no estado
    function updateInterface(state) {
      releState = state;
      
      if (state) {
        toggleButton.disabled = true;

        setTimeout(() => {
          toggleButton.disabled = false;
          checkStatus(); // força atualização após 5s
        }, 5200);
      }

      if (state) {
        statusText.textContent = 'LIGADO';
        statusDot.classList.add('active');
        buttonText.textContent = 'DESLIGAR RELÉ';
        toggleButton.style.background = 'linear-gradient(to right, var(--danger-color), #c0392b)';
      } else {
        statusText.textContent = 'DESLIGADO';
        statusDot.classList.remove('active');
        buttonText.textContent = 'LIGAR RELÉ';
        toggleButton.style.background = 'linear-gradient(to right, var(--secondary-color), #2980b9)';
      }
      
      // Efeito de animação
      statusDot.classList.add('pulse');
      setTimeout(() => {
        statusDot.classList.remove('pulse');
      }, 500);
      
      // Atualizar horário da última atualização
      const now = new Date();
      lastUpdateTime = now;
      lastUpdateElement.textContent = `${now.getHours().toString().padStart(2, '0')}:${now.getMinutes().toString().padStart(2, '0')}:${now.getSeconds().toString().padStart(2, '0')}`;
    }
    
    // Função para alternar o estado do relé
    async function toggleRele() {
      // Desabilitar o botão durante a requisição
      toggleButton.disabled = true;
      loadingSpinner.style.display = 'block';
      
      try {
        const response = await fetch('/toggle');
        
        if (!response.ok) {
          throw new Error(`Erro na requisição: ${response.status}`);
        }
        
        const data = await response.json();
        updateInterface(data.state === 'LIGADO' || data.state === true);
        
        // Feedback visual de sucesso
        toggleButton.style.animation = 'none';
        setTimeout(() => {
          toggleButton.style.animation = 'pulse 0.5s ease';
        }, 10);
        
      } catch (error) {
        console.error('Erro ao alternar relé:', error);
        connectionStatusElement.textContent = 'Desconectado';
        connectionStatusElement.style.color = 'var(--danger-color)';
        
        // Reverter para estado anterior
        updateInterface(releState);
        
        // Mostrar mensagem de erro
        alert('Erro ao comunicar com o dispositivo. Verifique a conexão e tente novamente.');
      } finally {
        // Reabilitar o botão
        toggleButton.disabled = false;
        loadingSpinner.style.display = 'none';
      }
    }
    
    // Função para verificar o status do relé periodicamente
    async function checkStatus() {
      try {
        const response = await fetch('/status');
        
        if (!response.ok) {
          throw new Error(`Erro na requisição: ${response.status}`);
        }
        
        const data = await response.json();
        updateInterface(data.state === 'LIGADO' || data.state === true);
        
        // Atualizar status da conexão
        connectionStatusElement.textContent = 'Conectado';
        connectionStatusElement.style.color = 'var(--primary-color)';
        
      } catch (error) {
        console.error('Erro ao verificar status:', error);
        connectionStatusElement.textContent = 'Desconectado';
        connectionStatusElement.style.color = 'var(--danger-color)';
      }
    }
    
    // Inicializar a interface
    function init() {
      // Verificar status inicial
      checkStatus();
      
      // Configurar atualização automática a cada 5 segundos
      setInterval(checkStatus, 5000);
      
      // Atualizar horário a cada segundo (apenas visual)
      setInterval(() => {
        if (lastUpdateTime) {
          const now = new Date();
          const diff = Math.floor((now - lastUpdateTime) / 1000);
          
          // Se passou mais de 10 segundos da última atualização bem-sucedida
          if (diff > 10) {
            connectionStatusElement.textContent = 'Atualizando...';
            connectionStatusElement.style.color = '#f39c12';
          }
        }
      }, 1000);
    }
    
    // Inicializar quando a página carregar
    window.addEventListener('DOMContentLoaded', init);
  </script>
</body>
</html>
)rawliteral";

// -------- FUNÇÕES DO SERVIDOR --------
void handleRoot() {
  server.send_P(200, "text/html", htmlPage);
}

void handleToggle() {
  if (!releState) {
    releState = true;
    digitalWrite(relePin, HIGH);

    releOnTime = millis();
    releTemporizado = true;

    server.send(200, "application/json", "{\"state\":\"LIGADO\"}");
  } else {
    server.send(200, "application/json", "{\"state\":\"LIGADO\"}");
  }
}
void handleStatus() {
  String stateStr = releState ? "LIGADO" : "DESLIGADO";
  String json = "{\"state\":\"" + stateStr + "\"}";
  server.send(200, "application/json", json);
}

// -------- SETUP --------
void setup() {
  Serial.begin(115200);

  pinMode(relePin, OUTPUT);
  digitalWrite(relePin, LOW); // Relé desligado inicialmente

  // Conectar Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi conectado!");
  Serial.print("IP do ESP32: ");
  Serial.println(WiFi.localIP());

  // Rotas do servidor
  server.on("/", handleRoot);
  server.on("/toggle", handleToggle);
  server.on("/status", handleStatus);

  server.begin();
  Serial.println("Servidor síncrono iniciado!");
}

// -------- LOOP --------
void loop() {
  server.handleClient();

  // Verifica se o relé está temporizado
  if (releTemporizado && releState) {
    if (millis() - releOnTime >= releDuration) {
      // Desliga o relé após 5 segundos
      digitalWrite(relePin, LOW);
      releState = false;
      releTemporizado = false;

      Serial.println("Relé desligado automaticamente após 5 segundos");
    }
  }
}