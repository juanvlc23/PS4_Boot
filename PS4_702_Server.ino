#include <WiFi.h>
#include <WebServer.h>
#include "SPIFFS.h"


WebServer server(80);

String mode = "AP";        // "AP" o "STA"
String ssid = "ESP32_GODLHEN";
String password = "12345678";
IPAddress apIP(192, 168, 4, 1);  // IP por defecto del AP

// --------- Funciones auxiliares ---------
String scanNetworks() {
  String html = "<form method='POST' action='/connect'>";
  int n = WiFi.scanNetworks();
  if(n == 0){
    html += "No se encontraron redes WiFi.<br>";
  } else {
    for (int i = 0; i < n; ++i) {
      html += "<input type='radio' name='ssid' value='" + WiFi.SSID(i) + "'>" 
              + WiFi.SSID(i) + " (" + String(WiFi.RSSI(i)) + "dBm)<br>";
    }
  }
  html += "Password: <input type='password' name='password'><br>";
  html += "<input type='submit' value='Conectar'>";
  html += "</form>";
  return html;
}

// --------- Handlers web ---------
void handleRoot() {
  String html = "<h1>Configurar ESP32</h1>";

  // Botón para Modo AP
  html += "<form action='/ap' method='get'>";
  html += "<button type='submit' style='padding:10px 20px; font-size:16px; margin:5px;'>Modo Punto de Acceso (AP)</button>";
  html += "</form>";

  // Botón para Modo STA
  html += "<form action='/sta' method='get'>";
  html += "<button type='submit' style='padding:10px 20px; font-size:16px; margin:5px;'>Modo Cliente WiFi (STA)</button>";
  html += "</form>";

  // Botón para acceder a SPIFFS
  html += "<form action='/spiffs' method='get'>";
  html += "<button type='submit' style='padding:10px 20px; font-size:16px; margin:5px;'>Gestión de SPIFFS</button>";
  html += "</form>";

  server.send(200, "text/html", html);
}

void handleAP() {
  String html = "<h1>Configurar AP</h1>";
  html += "<form method='POST' action='/setap'>";
  html += "SSID: <input type='text' name='ssid'><br>";
  html += "Password: <input type='text' name='password'><br>";
  html += "IP (opcional, por defecto 192.168.4.1): <input type='text' name='ip'><br>";
  html += "<input type='submit' value='Crear AP'>";
  html += "</form>";
  server.send(200, "text/html", html);
}

void handleSetAP() {
  ssid = server.arg("ssid");
  password = server.arg("password");
  String ipStr = server.arg("ip");
  if(ipStr.length() > 0){
    int a,b,c,d;
    if(sscanf(ipStr.c_str(), "%d.%d.%d.%d", &a,&b,&c,&d) == 4){
      apIP = IPAddress(a,b,c,d);
    }
  }

  // Configura IP primero, luego inicia AP
  WiFi.softAPConfig(apIP, apIP, IPAddress(255,255,255,0));
  WiFi.softAP(ssid.c_str(), password.c_str());
  delay(100);
  mode = "AP";

  String html = "<h1>AP creado!</h1>";
  html += "SSID: " + ssid + "<br>";
  html += "IP: " + apIP.toString() + "<br>";
  server.send(200, "text/html", html);
}

void handleSTA() {
  String html = "<h1>Conectar a WiFi</h1>";
  html += scanNetworks();
  server.send(200, "text/html", html);
}

void handleConnect() {
  ssid = server.arg("ssid");
  password = server.arg("password");

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  mode = "STA";

  Serial.println("Intentando conectar a WiFi: " + ssid);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) { // 20 * 500ms = 10s
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  wl_status_t status = WiFi.status();
  Serial.print("Estado WiFi final: ");
  switch(status){
    case WL_CONNECTED: Serial.println("Conectado!"); break;
    case WL_NO_SSID_AVAIL: Serial.println("SSID no disponible"); break;
    case WL_CONNECT_FAILED: Serial.println("Conexión fallida"); break;
    case WL_CONNECTION_LOST: Serial.println("Conexión perdida"); break;
    case WL_DISCONNECTED: Serial.println("Desconectado"); break;
    default: Serial.println("Otro estado"); break;
  }

  String html;
  if(status == WL_CONNECTED){
    Serial.println("IP asignada: " + WiFi.localIP().toString());
    html = "<h1>Conectado a " + ssid + "</h1>";
    html += "IP: " + WiFi.localIP().toString() + "<br>";
  } else {
    Serial.println("No se pudo conectar a WiFi");
    html = "<h1>Error al conectar a " + ssid + "</h1>";
    html += "Se mantiene en modo AP.<br>";
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255,255,255,0));
    WiFi.softAP(ssid.c_str(), password.c_str());
    mode = "AP";
  }
  html += "<br><a href='/'>Volver</a>";
  server.send(200, "text/html", html);
}


void handleStatus() {
  String html = "<h1>Estado WiFi</h1>";
  if(mode == "STA"){
    if(WiFi.status() == WL_CONNECTED){
      html += "Conectado a " + ssid + "<br>";
      html += "IP: " + WiFi.localIP().toString() + "<br>";
      Serial.println("Conectado a WiFi: " + ssid);
      Serial.println("IP asignada: " + WiFi.localIP().toString());
    } else {
      html += "No conectado aún. Intentando...<br>";
      html += "<meta http-equiv='refresh' content='5;url=/status'>";
    }
  } else if(mode == "AP"){
    html += "Modo AP activo.<br>";
    html += "SSID: " + ssid + "<br>";
    html += "IP: " + apIP.toString() + "<br>";
  } else {
    html += "Sin modo seleccionado.<br>";
  }
  html += "<br><a href='/'>Volver</a>";
  server.send(200, "text/html", html);
}

void handleSPIFFSMenu() {
  String html = "<h1>Gestión de SPIFFS</h1>";

  // Información de la partición
  size_t total = SPIFFS.totalBytes();
  size_t used = SPIFFS.usedBytes();
  html += "<p>Tamaño total SPIFFS: " + String(total / 1024.0, 2) + " KB</p>";
  html += "<p>Espacio usado: " + String(used / 1024.0, 2) + " KB</p>";
  html += "<p>Espacio libre: " + String((total - used) / 1024.0, 2) + " KB</p>";

  // Botón: Subir archivo
  html += "<form action='/spiffs/upload' method='get'>";
  html += "<button type='submit' style='padding:10px 20px; font-size:16px; margin:5px;'>Subir Archivo</button>";
  html += "</form>";

  // Botón: Formatear SPIFFS
  html += "<form action='/spiffs/format' method='post'>";
  html += "<button type='submit' style='padding:10px 20px; font-size:16px; margin:5px;' onclick='return confirm(\"¿Seguro que quieres formatear SPIFFS? Esto borrará todos los archivos.\");'>Formatear SPIFFS</button>";
  html += "</form>";

  // Botón: Refrescar listado de archivos
  html += "<form method='get' action='/spiffs'>";
  html += "<button type='submit' style='padding:10px 20px; font-size:16px; margin:5px;'>Refrescar listado</button>";
  html += "</form>";

  // Listado de archivos
  html += "<h3>Archivos actuales:</h3>";
  html += "<ul>";
  File root = SPIFFS.open("/");
  File file = root.openNextFile();
  while(file){
    html += "<li>";
    html += file.name();
    html += " (" + String(file.size()) + " bytes) ";
    html += "<a href='/spiffs/download?name=" + String(file.name()) + "'>Descargar</a> ";
    html += "<a href='/spiffs/delete?name=" + String(file.name()) + "'>Borrar</a>";
    html += "</li>";
    file = root.openNextFile();
  }
  html += "</ul>";

  html += "<br><a href='/'>Volver al menú principal</a>";

  server.send(200, "text/html", html);
}

// Subida real de archivos
void handleSPIFFSDoUpload() {
  HTTPUpload& upload = server.upload();
  if(upload.status == UPLOAD_FILE_START){
    String path = "/" + upload.filename;
    Serial.println("Subiendo archivo: " + path);
    File f = SPIFFS.open(path, FILE_WRITE);
    if(f) f.close();
  } else if(upload.status == UPLOAD_FILE_WRITE){
    File f = SPIFFS.open("/" + upload.filename, FILE_APPEND);
    if(f){
      f.write(upload.buf, upload.currentSize);
      f.close();
    }
  } else if(upload.status == UPLOAD_FILE_END){
    Serial.println("Archivo subido: " + upload.filename);
    server.sendHeader("Location","/spiffs"); // Redirige al menú SPIFFS
    server.send(303);
  }
}

void handleSPIFFSUpload() {
  String html = "<h1>Subir Archivo a SPIFFS</h1>";

  html += "<form id='uploadForm' method='POST' action='/spiffs/doUpload' enctype='multipart/form-data'>";
  html += "<input type='file' name='file' id='fileInput'><br><br>";
  html += "<button type='submit' style='padding:10px 20px; font-size:16px;'>Subir Archivo</button>";
  html += "</form>";

  // Barra de progreso + porcentaje
  html += "<br><progress id='progressBar' value='0' max='100' style='width:300px; height:20px;'></progress>";
  html += "<span id='progressText'> 0%</span>";

  // Botón volver
  html += "<br><br><form action='/spiffs' method='get'>";
  html += "<button type='submit' style='padding:8px 15px; font-size:14px;'>Volver al menú SPIFFS</button>";
  html += "</form>";

  // JavaScript para progreso de subida
  html += R"rawliteral(
  <script>
    const form = document.getElementById('uploadForm');
    const fileInput = document.getElementById('fileInput');
    const progressBar = document.getElementById('progressBar');
    const progressText = document.getElementById('progressText');

    form.addEventListener('submit', function(e) {
      if(fileInput.files.length == 0){
        alert("Selecciona un archivo primero");
        e.preventDefault();
        return;
      }

      e.preventDefault();
      const file = fileInput.files[0];
      const xhr = new XMLHttpRequest();

      xhr.open("POST", "/spiffs/doUpload", true);

      xhr.upload.onprogress = function(event) {
        if (event.lengthComputable) {
          let percent = (event.loaded / event.total) * 100;
          progressBar.value = percent;
          progressText.textContent = Math.round(percent) + "%";
        }
      };

      xhr.onload = function() {
        if(xhr.status == 200 || xhr.status == 303) {
          progressText.textContent = " ¡Subida completada!";
          setTimeout(()=>{ window.location.href = "/spiffs"; }, 1200);
        } else {
          alert("Error subiendo archivo");
        }
      };

      const formData = new FormData();
      formData.append("file", file);
      xhr.send(formData);
    });
  </script>
  )rawliteral";

  server.send(200, "text/html", html);
}


// Descargar archivo
void handleSPIFFSDownload() {
  if(!server.hasArg("name")){
    server.send(400, "text/plain", "Falta parámetro 'name'");
    return;
  }
  String path = server.arg("name");
  File f = SPIFFS.open(path, "r");
  if(!f){
    server.send(404, "text/plain", "Archivo no encontrado");
    return;
  }
  server.streamFile(f, "application/octet-stream");
  f.close();
}

// Borrar archivo
void handleSPIFFSDelete() {
  if(!server.hasArg("name")){
    server.send(400, "text/plain", "Falta parámetro 'name'");
    return;
  }

  String path = server.arg("name");

  // Corrección crítica → SPIFFS usa rutas que empiezan por "/"
  if(!path.startsWith("/")) {
    path = "/" + path;
  }

  Serial.println("Intentando borrar: " + path);

  // Intentamos abrir y cerrar por si estaba bloqueado
  File f = SPIFFS.open(path, "r");
  if(f){
    f.close();
  }

  if(SPIFFS.remove(path)){
    Serial.println("Archivo borrado OK: " + path);
    server.sendHeader("Location","/spiffs");
    server.send(303);
  } else {
    Serial.println("Error al borrar: " + path);
    server.send(500, "text/plain", "Error al borrar archivo en SPIFFS");
  }
}


// Formatear SPIFFS
void handleSPIFFSFormat() {
  bool ok = SPIFFS.format();
  String html = "<h1>Formateo SPIFFS</h1>";
  if(ok){
    html += "SPIFFS formateado correctamente.<br>";
  } else {
    html += "Error al formatear SPIFFS.<br>";
  }
  html += "<br><a href='/spiffs'>Volver al menú SPIFFS</a>";
  server.send(200, "text/html", html);
}



void setup() {
  Serial.begin(115200);

  // --------- Inicializar SPIFFS ---------
  if (!SPIFFS.begin(true)) {
    Serial.println("❌ Error montando SPIFFS");
  } else {
    Serial.println("✅ SPIFFS montado correctamente");
  }

  // Arranque seguro en AP
  WiFi.softAPConfig(apIP, apIP, IPAddress(255,255,255,0));
  WiFi.softAP(ssid.c_str(), password.c_str());
  delay(100);

  // --------- Rutas del menú que ya tenías ---------
  server.on("/", handleRoot);
  server.on("/ap", handleAP);
  server.on("/setap", HTTP_POST, handleSetAP);
  server.on("/sta", handleSTA);
  server.on("/connect", HTTP_POST, handleConnect);
  server.on("/status", handleStatus);
  server.on("/spiffs", handleSPIFFSMenu);

  // --------- Gestión de archivos SPIFFS ---------
  server.on("/spiffs/upload", handleSPIFFSUpload);
  server.on("/spiffs/doUpload", HTTP_POST, [](){ server.send(200); }, handleSPIFFSDoUpload);
  server.on("/spiffs/download", handleSPIFFSDownload);
  server.on("/spiffs/delete", handleSPIFFSDelete);
  server.on("/spiffs/format", HTTP_POST, handleSPIFFSFormat);

  // --------- AUTO HOSTING de cualquier web subida a SPIFFS ---------
  server.onNotFound([]() {
    String path = server.uri();
/*
    // Si acceden a "/" intentamos cargar index702.html
    if (path == "/") {
      path = "/index702.html";
    }
*/
    File file = SPIFFS.open(path, "r");
    if (!file) {
      server.send(404, "text/plain", "❌ Archivo no encontrado en SPIFFS");
      return;
    }

    // Detectar tipo MIME
    String type = "text/plain";
    if (path.endsWith(".html")) type = "text/html";
    else if (path.endsWith(".css")) type = "text/css";
    else if (path.endsWith(".js")) type = "application/javascript";
    else if (path.endsWith(".png")) type = "image/png";
    else if (path.endsWith(".jpg") || path.endsWith(".jpeg")) type = "image/jpeg";
    else if (path.endsWith(".gif")) type = "image/gif";

    // Forzar que el navegador no cachee (así los cambios se ven al refrescar)
    server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    server.sendHeader("Pragma", "no-cache");
    server.sendHeader("Expires", "-1");

    // Enviar archivo
    server.streamFile(file, type);
    file.close();
  });

  // Iniciar servidor
  server.begin();
  Serial.println("🌐 Servidor web iniciado en puerto 80");
}


void loop() {
  server.handleClient();

  if(mode=="STA"){
    wl_status_t status = WiFi.status();
    switch(status){
      case WL_NO_SHIELD: Serial.println("No hay shield"); break;
      case WL_IDLE_STATUS: Serial.println("Idle"); break;
      case WL_NO_SSID_AVAIL: Serial.println("SSID no disponible"); break;
      case WL_SCAN_COMPLETED: Serial.println("Scan completado"); break;
      case WL_CONNECTED: Serial.println("Conectado!"); Serial.println(WiFi.localIP()); break;
      case WL_CONNECT_FAILED: Serial.println("Conexión fallida"); break;
      case WL_CONNECTION_LOST: Serial.println("Conexión perdida"); break;
      case WL_DISCONNECTED: Serial.println("Desconectado"); break;
    }
    delay(2000); // cada 2s imprime estado
  }
}

