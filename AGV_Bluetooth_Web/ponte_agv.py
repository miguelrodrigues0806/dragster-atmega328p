import asyncio
import functools
import http.server
import socket
import threading
import serial
import websockets

# --- CONFIGURAÇÃO ---
PORTA_COM = "COM9"     # <-- altera para a porta COM do teu HC-05
BAUD_RATE = 9600
HTTP_PORT = 8000       # porta da página HTML
WS_PORT = 8765         # porta do WebSocket

clientes = set()
ser = None

def obter_ip_local():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        return s.getsockname()[0]
    except Exception:
        return "127.0.0.1"
    finally:
        s.close()

def iniciar_servidor_http():
    handler = functools.partial(http.server.SimpleHTTPRequestHandler)
    httpd = http.server.ThreadingHTTPServer(("0.0.0.0", HTTP_PORT), handler)
    httpd.serve_forever()

async def ler_serial_para_clientes():
    loop = asyncio.get_running_loop()
    while True:
        if ser and ser.in_waiting > 0:
            dados = await loop.run_in_executor(None, ser.read, ser.in_waiting)
            texto = dados.decode("utf-8", errors="ignore")
            if texto and clientes:
                websockets.broadcast(clientes, texto)
        await asyncio.sleep(0.02)

async def gerir_cliente(websocket):
    clientes.add(websocket)
    print(f"[WS] Dispositivo ligado ({websocket.remote_address[0]})")
    try:
        async for mensagem in websocket:
            if ser and ser.is_open:
                ser.write((mensagem.strip() + "\n").encode("utf-8"))
                print(f"[TX -> HC-05] {mensagem.strip()}")
    except websockets.ConnectionClosed:
        pass
    finally:
        clientes.remove(websocket)
        print("[WS] Dispositivo desligado")

async def main():
    global ser
    ip = obter_ip_local()

    # Abrir porta COM do HC-05
    try:
        ser = serial.Serial(PORTA_COM, BAUD_RATE, timeout=0.05)
        print(f"[OK] Ligado ao HC-05 em {PORTA_COM} @ {BAUD_RATE}")
    except Exception as e:
        print(f"[ERRO] Não foi possível abrir {PORTA_COM}: {e}")
        return

    # Arrancar servidor HTTP numa thread separada
    t = threading.Thread(target=iniciar_servidor_http, daemon=True)
    t.start()

    print("\n==============================================")
    print(f" Abre no tablet/telemóvel (mesmo Wi-Fi):")
    print(f" http://{ip}:{HTTP_PORT}/painel_agv.html")
    print("==============================================\n")

    async with websockets.serve(gerir_cliente, "0.0.0.0", WS_PORT):
        await ler_serial_para_clientes()

if __name__ == "__main__":
    asyncio.run(main())