#******************************************************************
#
# Institute for System Programming of the Russian Academy of Sciences
# Copyright (C) 2016 ISPRAS
# Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
#
# This program is free software; you can redistribute it and/or
# modify it under the terms of the GNU General Public License
# as published by the Free Software Foundation, Version 3.
#
# This program is distributed in the hope # that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
#
# See the GNU General Public License version 3 for more details.
#
# Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
# binary operators.
#
# Modified by Kirill Brazhnikov, 2026-12-25: it starts only with --run; -h and
# --help show how to run it, also without PyQt5, and so does a call without
# arguments.
#
# Modified by Kirill Brazhnikov, 2026-12-26: moved from misc/net_demo.py; the
# comments name the files by their new places.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

import sys
import time
import socket

HELP = '''\
Usage: python3 misc/scripts/network_demo/net_demo.py --run
       python3 misc/scripts/network_demo/net_demo.py -h | --help

The part of the example syspart-net-demo that runs on this computer: it sends
packets to JetOS (192.168.56.101, port 10001), receives the answers and shows
the speed of the network in a window.

Options:
  --run        open the window and start
  -h, --help   show this help

How to run it, from the top-level directory, while the example runs with the
network device tap0 (jetos/examples/syspart-net-demo/readme.txt). It needs
PyQt5:

    sudo ifconfig tap0 192.168.56.1 && sudo ifconfig tap0 up
    python3 misc/scripts/network_demo/net_demo.py --run
'''

# Before PyQt5 is imported, which a computer may not have.
if __name__ == '__main__' and (
        '--run' not in sys.argv or {'-h', '--help'}.intersection(sys.argv)):
    asked = bool({'-h', '--help'}.intersection(sys.argv))
    print(HELP, end='', file=sys.stdout if asked else sys.stderr)
    sys.exit(0 if asked else 2)

try:
    from PyQt5.QtCore import pyqtSignal, QObject, QThread
    from PyQt5.QtWidgets import (
        QWidget, QMainWindow, QApplication, QProgressBar, QPushButton,
        QLCDNumber, QVBoxLayout, QHBoxLayout, QLabel)
    from PyQt5.QtGui import QFont
except ImportError as e:
    sys.exit('net_demo.py: %s (see --help)' % e)

from time import sleep

SIZE = 1024
MAX_LEN = 4096
class Net(QThread):
    perf_data = pyqtSignal(str, name="changed") #New style signal

    def __init__(self, parent):
        print("INIT")
        QThread.__init__(self,parent)
        self.stop_flag = False

    def run(self):

        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.bind(('192.168.56.1', 10003))
        i = 0
        time_sum = 0
        #count = 128
        count = 90
        times = 100
        sum_val = 0

        j = 0
        while 1:
            j += 1
            if self.stop_flag:
                break
            s.sendto(bytes([count]) + bytes(SIZE - 1), ('192.168.56.101', 10001))

            start = time.time()
            for i in range(count):
                print("receiving", i)
                data = s.recv(4096)
                if data == "":
                    print("no packet !!!");
                print("recv packet ", data[0])
            stop = time.time()

            val = SIZE * count / (stop - start) / 1024 / 1024
            #print(val)
            sum_val += val
            f = round(sum_val / (j + 1), 2)

            print(f)
            self.perf_data.emit("{:.2f}".format(f))


        self.stop_flag = True

        print("Connection closed.")
        s.close()



class Crono(QThread):
    tick = pyqtSignal(int, name="changed") #New style signal

    def __init__(self, parent):
        print("INIT")
        QThread.__init__(self,parent)
        self.stop_flag = False

    def run(self):
        print("check status")
        for x in range(1,101):
            if self.stop_flag:
                break
            self.tick.emit(x)
            time.sleep(0.1)

class Widget(QWidget):

    def __init__(self):
        super(Widget, self).__init__()
        self.lcd = QLCDNumber(self)
        self.lcd.setDigitCount(8)
        self.started = False

        self.startClicked()

        btn_start = QPushButton("Run", self)
        btn_stop = QPushButton("Stop", self)

        btn_start.clicked.connect(self.startClicked)
        btn_stop.clicked.connect(self.stopClicked)

        lbl1 = QLabel('MBps', self)
        lbl1.setFont(QFont('SansSerif', 20))

        hbox = QHBoxLayout()
        hbox.addWidget(self.lcd)
        hbox.addWidget(lbl1)



        hbox2 = QHBoxLayout()
        hbox2.addWidget(btn_start)
        hbox2.addWidget(btn_stop)

        vbox = QVBoxLayout()
        vbox.addLayout(hbox)
        vbox.addLayout(hbox2)
        self.setLayout(vbox)

        self.setGeometry(300, 300, 450, 250)
        self.show()


    def startClicked(self):
        #self.crono = Crono(self)
        #self.crono.start()
        #Connect signal of self.crono to a slot of self.progressBar
        #self.crono.tick.connect(self.prgBar.setValue)
        #self.crono.tick.connect(self.lcd.display)
        if (not self.started):
            self.net = Net(self)
            self.net.start()
            self.net.perf_data.connect(self.lcd.display)
            self.started = True
        #self.net = Net(self)
        #self.net.start()

    def stopClicked(self):
        self.net.stop_flag = True
        self.net.quit()
        self.net.wait()
        self.started = False


if __name__ == '__main__':

    app = QApplication(sys.argv)
    ex = Widget()
    sys.exit(app.exec_())
