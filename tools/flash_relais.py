"""Met à jour le relais depuis le PC, par la carte principale (USB) puis l'UART.

    python tools/flash_relais.py COM5 [relay/.pio/build/c3mini/firmware.bin]

Utiliser le python de PlatformIO (il a pyserial) :
    & "$env:USERPROFILE\\.platformio\\penv\\Scripts\\python.exe" tools\\flash_relais.py COM5

Le port est ouvert sans toucher DTR/RTS : la carte principale ne redémarre pas.
Refusé par la carte si la bande tourne ou si une séance est en cours.
"""
import sys
import time

import serial

CHUNK = 192


def main():
    port = sys.argv[1] if len(sys.argv) > 1 else "COM5"
    path = sys.argv[2] if len(sys.argv) > 2 else "relay/.pio/build/c3mini/firmware.bin"
    img = open(path, "rb").read()
    # Bloc de signature Secure Boot V2 en fin d'image (tools/signer.py) : sans lui, le relais
    # refuserait l'image à la fin du transfert (4 min 30 perdues).
    if not (len(img) % 4096 == 0 and img[-4096] == 0xE7 and img[-4095] == 0x02):
        raise SystemExit("Image non signée : le relais la refuserait (clé absente à la compilation ? voir tools/signer.py)")

    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, 0.02
    s.dtr = False
    s.rts = False
    s.open()
    time.sleep(0.3)
    s.reset_input_buffer()

    def cmd(line, timeout):
        s.write((line + "\r\n").encode())
        end = time.time() + timeout
        buf = b""
        while time.time() < end:
            buf += s.read(max(1, s.in_waiting))   # lire ce qui est arrivé, sans attendre 256 octets
            while b"\n" in buf:
                one, buf = buf.split(b"\n", 1)
                t = one.decode("utf-8", "replace").strip()
                if t.startswith("ROTA OK"):
                    return int(t.split()[2])
                if t.startswith("ROTA ERREUR"):
                    raise SystemExit("Refusé : " + t[12:])
        raise SystemExit("Pas de réponse de la carte principale à : " + line[:20])

    print("Relais : %d octets, début (effacement ~10 s)…" % len(img))
    cmd("rota_debut %d" % len(img), 30)
    t0 = time.time()
    for off in range(0, len(img), CHUNK):
        done = cmd("rota_data " + img[off:off + CHUNK].hex(), 15)
        if done != off + len(img[off:off + CHUNK]):
            raise SystemExit("Décalage : %d au lieu de %d" % (done, off + CHUNK))
        if (off // CHUNK) % 100 == 0:
            print("  %3d %%  (%d s)" % (100 * done // len(img), time.time() - t0))
    cmd("rota_fin", 20)
    print("Terminé en %d s : le relais redémarre et valide la nouvelle version au 1er PING." % (time.time() - t0))
    s.close()


if __name__ == "__main__":
    main()
