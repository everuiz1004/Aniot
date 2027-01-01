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
