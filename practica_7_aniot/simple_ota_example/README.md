## Ejercicios básicos

Vamos a partir del ejemplo de OTA básico. Estudia el código, y responde a las siguientes preguntas:

# Cuestión

    ¿Qué entradas tiene la tabla de particiones usada?

    | Nombre   | Tipo | Subtipo  | Tamaño | Función                                           |
    |----------|------|----------|--------|---------------------------------------------------|
    | nvs      | data | nvs      | 0x4000 | Almacena datos de configuración.                  |
    | otadata  | data | ota      | 0x2000 | Guarda el estado de las actualizaciones OTA.      |
    | phy_init | data | phy      | 0x1000 | Almacena datos de configuración del interfaz PHY. |
    | factory  | app  | factory  | 1 MB   | Aplicación inicial de fábrica.                    |
    | ota_0    | app  | ota_0    | 1 MB   | Primera partición para actualizaciones.           |
    | ota_1    | app  | ota_1    | 1 MB   | Segunda partición para actualizaciones.           |
    | nvs_key  | data | nvs_keys | 0x1000 | Almacena claves de cifrado de NVS.                |

    ¿Cómo se llama el fichero de certificado que se incluirá en el binario?
    El fichero se llama ca_cert.pem.

    Contiene el certificado digital que utiliza el ESP32 para verificar la identidad del servidor HTTPS al que se conecta para descargar la nueva versión del firmware.
    
    ¿Cómo y dónde se indica que se debe incluir el certificado?
    Se indica en el archivo CMakeLists.txt, dentro del directorio main del proyecto.

    Se utiliza la directiva:
    idf_component_register(
    SRCS "simple_ota_example.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp_http_client app_update esp_https_ota
                  esp_netif mbedtls nvs_flash esp_wifi esp_psram
    EMBED_TXTFILES "${project_dir}/main/certs/ca_cert.pem")

    ¿Qué es el símbolo server_cert_pem_start?
    Es un símbolo externo que representa la dirección de memoria donde comienza el certificado PEM incorporado en el binario.

    Se declara de la siguiente manera:
    extern const uint8_t server_cert_pem_start[]
    asm("_binary_ca_cert_pem_start");
    Permite acceder desde el código C al contenido del certificado sin necesidad de leerlo desde un archivo externo o desde otra partición de memoria.

    Se utiliza posteriormente en la configuración HTTPS:
    .cert_pem = (char *)server_cert_pem_start
    De esta forma, el cliente HTTPS del ESP32 puede utilizar el certificado para verificar el servidor.

    La declaración y utilización de este símbolo aparecen en el código del ejemplo de ESP-IDF.
    
# Tareas

    Hacer funcionar el ejemplo conectando a un servidor que estará ejecutando en el equipo del profesor en un servidor montado por vosotros mismos. Se usará el certificado proporcionado en el Git (o generado por vosotros) y la red WiFi creada en el laboratorio. Se proporcionaraán los credenciales de la WiFi y la IP del servidor durante el laboratorio.
    Alterar un byte del fichero del certificado y probar nuevamente.
    Seguir los pasos del ejemplo para crear vuestro propio servidor HTTPS y certificado y probad de nuevo.

    Para configurar nuestro servidor HTTPS utilizamos OpenSSL, una herramienta que permite generar claves criptográficas y certificados digitales.

En primer lugar, generamos una clave privada RSA de 2048 bits. Posteriormente, creamos un certificado autofirmado utilizando el algoritmo SHA-256, con una validez de 365 días y asociándolo a la dirección IP del servidor (192.168.1.140).

El certificado se utiliza en el servidor HTTPS para identificarse ante los clientes, mientras que la clave privada permite realizar las operaciones criptográficas necesarias durante el establecimiento de la conexión TLS.

Finalmente, comprobamos la validez del certificado y verificamos la conexión mediante OpenSSL, obteniendo el resultado «Verify return code: 0 (ok)

<div align="center">

![img1](img/img1.png)

*Imagen 1 conexión del servidor https y su puerto *

</div>

Certificado de confianza localizado en :
estefany@estefany-Dell:~/practica_7_aniot/simple_ota_example/main/certs$ ls -l
total 4
-rw-rw-r-- 1 estefany estefany 1123 Dec 30 00:50 ca_cert.pem

<div align="center">

![img2](img/img2.png)

*Directorio web del servidor*
</div>

Código del servidor

```python
Código del server.py para correr el servicio 
import http.server
import ssl
import os

PORT = 8070

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FIRMWARE_DIR = os.path.join(BASE_DIR, "firmware")

os.chdir(FIRMWARE_DIR)

server = http.server.HTTPServer(
    ("0.0.0.0", PORT),
    http.server.SimpleHTTPRequestHandler
)

context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)

context.load_cert_chain(
    certfile=os.path.join(BASE_DIR, "certificados/ca_cert.pem"),
    keyfile=os.path.join(BASE_DIR, "certificados/ca_key.pem")
)

server.socket = context.wrap_socket(
    server.socket,
    server_side=True
)

print("Servidor HTTPS iniciado")
print("Puerto:", PORT)

server.serve_forever()
```

<div align="center">

![img3](img/img3.png)

*Comprobación de la URL del firmware*
</div>

<div align="center">

![img4](img/img4.png)

*Configuración del cliente para la descarga del firnware*
</div>

para la ejecución exitosa de OTA vamos a cambiar el codigo en el CMakeLists.txt principal de simple_ota_example como se indica en el codigo 
```python
project(simple_ota_example VERSION 2)
```
EN las imagenes a continuación se puede observar:
Validación del certificado	
Descarga del firmware	
Escritura en partición OTA	
Finalización de OTA	
Reinicio del ESP32	

<div align="center">

![img5](img/img5.png)

</div>

<div align="center">

![img6](img/img6.png)

</div>

## Ejercicio entregable

Integraremos OTA en la aplicación que hemos ido desarrollando a lo largo de estas prácticas (lectura periódica del sensor de temperatura).

### Tareas

La Siguiente tarea se realizo con la placa ESP32C3

La aplicación inicial corresponderá con una aplicación similar a la de prácticas anteriores: una lectura periódica del sensor de temperatura. Se añadirá la siguiente funcionalidad:

    Cuando se reciba un evento externo (la pulsación de un botón) la aplicación se conectará al servidor HTTPS predefinido y se bajará la nueva imagen.
### Validaciòn 1

    Se trabaja con el código donde el botón boot es el evento externo para muestra, no se tiene una imagn nueva es por esta razon que nos imprime no hay versión superior

<div align="center">

![img8](img/img8.png)

</div>

### Validaciòn 2

<div align="center">

![img9](img/img9.png)

</div>

    Se desarrollará una función de auto-diagnóstico (self-test) que permita decidir si la nueva imagen se comporta de forma correcta.
    se valida con la funcion solicitada la cual verifica la operación de medira la temperatura y que no exista algun error

<div align="center">

![img10](img/img10.png)

</div>

    Se utilizará la opción de rollback para indicar si la nueva imagen se elige para futuros arranques o se marca como inválida.
    Activar el rollback

    ejecutar este comando para cambiar de placa a la ESP32C3 
    cd ~/practica_7_aniot/simple_ota_example
    idf.py set-target esp32c3

<div align="center">

![img7](img/img7.png)

</div>



# Para investigar...

HTTPS (SSL/TLS) no exige tener pre-almacenado el certificado de cada servidor al que nos queramos conectar. Es el propio servidor el que envía el certificado, firmado con la clave privada de una autoridad certificador (CA) que sí debemos conocer. Es un papel similar al de un notario, que valida el certificado de un servidor para que podamos confiar en su identidad.

Investiga qué ofrece ESP-IDF para configurar así nuestro sistema, de modo que no tengamos que cargar el certificado de un servidor concreto, sino el de una CA (o una cadena de CAs). Enlaces recomendados para empezar:

    ESP x509 Certififcate Budle
    ESP-TLS
    Mbed TLS

## Investigación 

El protocolo HTTPS utiliza TLS/SSL para establecer comunicaciones seguras entre un cliente y un servidor. Para comprobar la identidad del servidor, no es necesario almacenar su certificado individual en el dispositivo.

En su lugar, podemos almacenar el certificado de una autoridad certificadora (CA) de confianza. Cuando el ESP32-C3 se conecta al servidor HTTPS, este le envía su certificado digital y el dispositivo comprueba que ha sido firmado por una CA de confianza.

De esta manera se permite verificar diferentes servidores sin tener que incorporar el certificado individual de cada uno en el firmware.

En la practica se utilizó una placa ESP32-C3 y ESP-IDF v6.1, por lo cual se investigó las herramientas que ofrece esta plataforma para implementar este sistema.

¿Qué ofrece ESP-IDF para ESP32-C3?
ESP-IDF proporciona tres componentes principales para gestionar las conexiones HTTPS y la validación de certificados:
1. ESP x509 Certificate Bundle.
2. ESP-TLS.
3. Mbed TLS.

2.1. ESP x509 Certificate Bundle
ESP-IDF incorpora ESP x509 Certificate Bundle, un sistema que permite almacenar y utilizar un conjunto de certificados raíz de autoridades certificadoras.

Su objetivo es evitar que tengamos que incluir en el firmware el certificado individual de cada servidor al que queremos conectarnos.

Sus principales características son:
- Incorpora certificados raíz de autoridades certificadoras reconocidas.
- Permite añadir certificados CA personalizados.
- Comprueba la cadena de certificación del servidor.
- Facilita las conexiones HTTPS con distintos servidores.
- Permite actualizar el conjunto de certificados de confianza.
El bundle incluye certificados raíz procedentes del almacén de Mozilla (NSS), aunque también permite incorporar certificados propios.

Aplicación en ESP32-C3: se puede configurar el dispositivo para que utilice este conjunto de certificados y compruebe si el certificado recibido del servidor HTTPS pertenece a una cadena de confianza.

Documentación: ESP x509 Certificate Bundle para ESP32-C3

2.2. ESP-TLS
ESP-TLS es el componente de ESP-IDF que proporciona una interfaz para establecer conexiones TLS seguras.

En la placa ESP32-C3 permite:
- Establecer conexiones TLS con servidores HTTPS.
- Validar certificados digitales.
- Comprobar la cadena de certificación.
- Verificar el nombre del servidor.
- Utilizar ESP x509 Certificate Bundle para comprobar la identidad del servidor.
Para utilizar el bundle, ESP-TLS permite configurar la función:
.crt_bundle_attach = esp_crt_bundle_attach,

Esta configuración indica que se debe utilizar el conjunto de certificados CA para verificar el certificado presentado por el servidor.

Por tanto, ESP-TLS actúa como intermediario entre la aplicación y la biblioteca criptográfica que realiza las comprobaciones de seguridad. Espressif Systems

Documentación: ESP-TLS para ESP32-C3
2.3. Mbed TLS
Mbed TLS es la biblioteca criptográfica utilizada por ESP-IDF para implementar las comunicaciones TLS.

Se encarga de las operaciones necesarias para comprobar la seguridad de la conexión, entre ellas:
- Verificar las firmas digitales de los certificados.
- Validar certificados X.509.
- Comprobar las cadenas de certificación.
- Participar en el establecimiento de la conexión TLS.
También permite trabajar directamente con certificados y almacenes de confianza.

En el proyecto, Mbed TLS trabaja junto con ESP-TLS para verificar que el servidor HTTPS es legítimo y que su certificado pertenece a una cadena de confianza. Espressif Systems

Documentación: Mbed TLS en ESP-IDF
3. ¿Cómo se configura en ESP32-C3?
ESP-IDF permite configurar el Certificate Bundle mediante menuconfig.

Las opciones principales son:
Parámetro	Función
CONFIG_MBEDTLS_CERTIFICATE_BUNDLE	Activa el uso del conjunto de certificados.
CONFIG_MBEDTLS_DEFAULT_CERTIFICATE_BUNDLE	Selecciona los certificados raíz predeterminados.
CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE_PATH	Permite indicar certificados CA propios.
El sistema genera el bundle durante la compilación y lo incorpora al firmware.

También permite añadir certificados personalizados en formato PEM o DER, respetando la extensión correspondiente al formato. Espressif Systems
4. Aplicación a nuestro proyecto OTA
En nuestra práctica se utilizo la placa ESP32-C3 que descarga firmware desde un servidor HTTPS.

Actualmente, el proyecto incorpora el certificado de nuestra CA mediante el archivo:
main/certs/ca_cert.pem

El código utiliza esta configuración:
extern const uint8_t server_cert_pem_start[]
    asm("_binary_ca_cert_pem_start");

Y configura el cliente HTTPS mediante:
.cert_pem = (char *)server_cert_pem_start,

Esto permite verificar el servidor utilizando el certificado proporcionado directamente a la aplicación.
¿Cómo lo cambiaríamos?
Primero incluiríamos:
#include "esp_crt_bundle.h"

Después, modificaríamos la configuración del cliente HTTPS:
esp_http_client_config_t config = {
    .url = CONFIG_EXAMPLE_FIRMWARE_UPGRADE_URL,
    .crt_bundle_attach = esp_crt_bundle_attach,
    .event_handler = _http_event_handler,
    .keep_alive_enable = true,
};

De esta forma, se sustituiria la referencia directa al certificado por el uso del Certificate Bundle.

La API esp_http_client de ESP-IDF admite expresamente esta configuración mediante el campo crt_bundle_attach. Espressif Systems

Importante: como nuestro servidor utiliza una CA propia, no podemos utilizar únicamente el conjunto público predeterminado. Tenemos que incorporar nuestra CA personalizada al bundle mediante CONFIG_MBEDTLS_CUSTOM_CERTIFICATE_BUNDLE_PATH. De lo contrario, el ESP32-C3 no reconocerá esa CA como una autoridad de confianza. Espressif Systems
5. Ventajas de este mecanismo
Configuración actual	ESP x509 Certificate Bundle
Se incorpora el certificado de nuestra CA directamente al cliente.	Se utiliza un almacén de certificados CA.
La aplicación está vinculada al certificado configurado.	Se pueden aceptar distintos servidores certificados por las CA incluidas.
Hay que gestionar los certificados individualmente.	Se centraliza la gestión de las autoridades de confianza.
Si cambia la CA, puede ser necesario modificar el firmware.	Se pueden incorporar nuevas CA al bundle y actualizarlo mediante OTA.
Hay que tener en cuenta que el bundle también ocupa espacio en la memoria Flash y que sus certificados deben mantenerse actualizados.

Además, la validación TLS requiere que el reloj del ESP32-C3 tenga una fecha y hora correctas para comprobar la vigencia de los certificados.
### Conclusión
ESP-IDF ofrece para la placa ESP32-C3 el mecanismo ESP x509 Certificate Bundle, que permite realizar conexiones HTTPS seguras sin necesidad de almacenar el certificado individual de cada servidor.

Este sistema trabaja conjuntamente con ESP-TLS y Mbed TLS para verificar los certificados digitales y sus cadenas de confianza.

En la práctica OTA podemos incorporar el certificado de nuestra autoridad certificadora al bundle y modificar el cliente HTTPS para utilizar esp_crt_bundle_attach.

De esta manera, la placa  ESP32-C3 podrá verificar servidores que presenten certificados firmados por una CA de confianza, sin tener que incorporar directamente el certificado de cada servidor en el código de la aplicación.
7. Documentación oficial para ESP32-C3
1. ESP x509 Certificate Bundle – ESP32-C3
2. ESP-TLS – ESP32-C3
3. Mbed TLS – ESP-IDF
4. ESP HTTP Client – ESP32-C3

Resultado de la investigación: la plca ESP32-C3 sí dispone de las herramientas necesarias para implementar la validación HTTPS mediante certificados de autoridades certificadoras, utilizando ESP-IDF v6.1. La solución más adecuada para la práctica es ESP x509 Certificate Bundle con CA personalizada.