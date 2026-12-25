#!/usr/bin/env python3
"""Send frames to CUBE16 from a computer.

  python cube_send.py                      demo over Wi-Fi (join the CUBE16 network first)
  python cube_send.py --usb COM5           demo over USB (needs: pip install pyserial)

In your own script:
  from cube_send import Cube
  c = Cube()
  c[3, 4, 5] = 255        # x, y, z = brightness 0-255
  c.show()
"""
import argparse, math, socket, time

class Cube:
    def __init__(self, host="192.168.4.1", usb=None):
        self.v = bytearray(4096)
        self.usb = None
        if usb:
            import serial
            self.usb = serial.Serial(usb, 115200)
        else:
            self.addr = (host, 1616)
            self.sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    def __setitem__(self, xyz, b):
        x, y, z = xyz
        if 0 <= x < 16 and 0 <= y < 16 and 0 <= z < 16:
            self.v[z * 256 + y * 16 + x] = max(0, min(255, int(b)))

    def clear(self):
        self.v[:] = bytes(4096)

    def show(self):
        if self.usb:
            self.usb.write(b"CUBE" + self.v)
        else:
            for part in range(4):
                self.sock.sendto(bytes([67, 85, part, 0]) + self.v[part * 1024:(part + 1) * 1024], self.addr)

if __name__ == "__main__":
    a = argparse.ArgumentParser()
    a.add_argument("--host", default="192.168.4.1")
    a.add_argument("--usb")
    o = a.parse_args()
    c, t0 = Cube(o.host, o.usb), time.time()
    while True:                                   # a helix that turns
        t = time.time() - t0
        c.clear()
        for z in range(16):
            for k in range(2):
                q = t * 2 + z * 0.4 + k * math.pi
                c[round(7.5 + 6 * math.cos(q)), round(7.5 + 6 * math.sin(q)), z] = 255
        c.show()
        time.sleep(1 / 30)
