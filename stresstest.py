import socket
import threading
import time

HOST = '127.0.0.1'
PORT = 6667
PASSWORD = "default"
NUM_CLIENTS = 100        # Number of concurrent connections
MESSAGES_PER_CLIENT = 20  # Messages sent per client
CHANNEL = "#testchannel"

def simulate_client(client_id):
    nick = f"user_{client_id}"
    user = f"usr_{client_id}"
    
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(5.0)
        s.connect((HOST, PORT))

        # 1. Send PASS first
        s.sendall(f"PASS {PASSWORD}\r\n".encode())
        time.sleep(0.01)

        # 2. Send NICK and USER
        s.sendall(f"NICK {nick}\r\nUSER {user} 0 * :{user}\r\n".encode())
        time.sleep(0.05)

        # 3. Join Channel
        s.sendall(f"JOIN {CHANNEL}\r\n".encode())
        time.sleep(0.05)

        # 4. Message Flood & Buffer Assembly Test
        for i in range(MESSAGES_PER_CLIENT):
            s.sendall(f"PRIVMSG {CHANNEL} :Message {i} from {nick}\r\n".encode())

            # Send partial command chunk across packets
            s.sendall(b"PI")
            time.sleep(0.001)
            s.sendall(b"NG :chunktest\r\n")

        # 5. Clean Quit
        s.sendall(b"QUIT :Done\r\n")
        s.close()
        print(f"[+] Client {client_id} finished cleanly.")

    except Exception as e:
        print(f"[!] Client {client_id} error: {e}")

def run_stress_test():
    print(f"Starting stress test with PASS={PASSWORD} on {HOST}:{PORT}...")
    threads = []
    start_time = time.time()

    for i in range(NUM_CLIENTS):
        t = threading.Thread(target=simulate_client, args=(i,))
        threads.append(t)
        t.start()
        # Stagger slightly so accept() doesn't drop connections on backlog overflow
        time.sleep(0.005)

    for t in threads:
        t.join()

    duration = time.time() - start_time
    print(f"\nTest finished in {duration:.2f} seconds.")

if __name__ == '__main__':
    run_stress_test()
