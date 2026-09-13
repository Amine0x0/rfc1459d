import socket
import threading
import time

HOST = '127.0.0.1'
PORT = 6667
PASSWORD = "default"
NUM_CLIENTS = 100
MESSAGES_PER_CLIENT = 50
CHANNEL = "#testchannel"

# Synchronize all threads so they flood the server at the exact same instant
barrier = threading.Barrier(NUM_CLIENTS)

def simulate_client(client_id):
    nick = f"user_{client_id}"
    user = f"usr_{client_id}"
    
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(3.0)
        s.connect((HOST, PORT))

        # 1. Batch registration sequence into a single TCP payload
        handshake = (
            f"PASS {PASSWORD}\r\n"
            f"NICK {nick}\r\n"
            f"USER {user} 0 * :{user}\r\n"
            f"JOIN {CHANNEL}\r\n"
        ).encode()
        s.sendall(handshake)

        # Wait until all threads complete handshake before launching flood
        barrier.wait()

        # 2. Build bulk payload for continuous high-speed injection
        msg_payload = bytearray()
        for i in range(MESSAGES_PER_CLIENT):
            msg_payload.extend(f"PRIVMSG {CHANNEL} :Fast message {i} from {nick}\r\n".encode())
            # Intentionally split commands across frame boundaries to stress ring buffers
            msg_payload.extend(b"PI")
            msg_payload.extend(b"NG :chunktest\r\n")

        msg_payload.extend(b"QUIT :Done\r\n")

        # 3. Burst transmit full payload without delays
        s.sendall(msg_payload)

        # Short drain to allow server to process output before closing socket
        try:
            s.settimeout(0.5)
            while s.recv(4096):
                pass
        except socket.timeout:
            pass

        s.close()
        print(f"[+] Client {client_id} finished cleanly.")

    except Exception as e:
        print(f"[!] Client {client_id} error: {e}")

def run_stress_test():
    print(f"Starting high-velocity stress test on {HOST}:{PORT}...")
    threads = []
    
    for i in range(NUM_CLIENTS):
        t = threading.Thread(target=simulate_client, args=(i,))
        threads.append(t)
        t.start()

    start_time = time.time()

    for t in threads:
        t.join()

    duration = time.time() - start_time
    total_cmds = NUM_CLIENTS * (MESSAGES_PER_CLIENT * 2 + 5)
    
    print(f"\n[+] Test finished in {duration:.2f} seconds.")
    print(f"[+] Throughput: {total_cmds / duration:.2f} commands/sec")

if __name__ == '__main__':
    run_stress_test()