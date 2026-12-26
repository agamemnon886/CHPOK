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
# comments name the files by their new places; written anew in simple steps with
# comments, for readers who know C better than Python, without the code that
# nothing used; the mean speed is right from the first round on; it no longer
# waits forever for a packet that is lost.
#
#-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

# The part of the example syspart-net-demo that runs on the computer. It
# measures how fast JetOS sends packets over the network, and shows the speed in
# a window.
#
# It works in rounds. In each one, it sends a packet to JetOS, whose first byte
# says how many packets JetOS shall send (jetos/examples/syspart-net-demo/P1).
# It takes the time until all of them are here. The window shows the mean speed
# of all rounds.

import os
import socket
import sys
import time

# The directory misc/scripts: the line "from common import ..." below looks
# there for the other script, as #include does with the option -I of a C
# compiler.
sys.path[0] = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# If make has started this script, Python keeps the compiled scripts in
# build/pycache. If somebody starts it by hand, Python doesn't keep them.
sys.dont_write_bytecode = sys.pycache_prefix is None

from common import command_line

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

# This comes before PyQt5 is imported: the help has to work on a computer that
# doesn't have it.
if __name__ == '__main__':
    command_line.show_help_if_asked(HELP)
    if '--run' not in sys.argv:
        sys.stderr.write(HELP)
        sys.exit(2)

# PyQt5 is a library for programs with windows and buttons. It also has the
# threads that work together with them.
try:
    from PyQt5.QtCore import QThread, pyqtSignal
    from PyQt5.QtGui import QFont
    from PyQt5.QtWidgets import (
        QApplication, QHBoxLayout, QLabel, QLCDNumber, QPushButton,
        QVBoxLayout, QWidget)
except ImportError as error:
    sys.exit('net_demo.py: %s (see --help)' % error)

# The addresses and ports of JetOS and of this computer, as the example has them
# (jetos/examples/syspart-net-demo/P2/components-glue/components.c).
JETOS = ('192.168.56.101', 10001)
COMPUTER = ('192.168.56.1', 10003)

PACKET_SIZE = 1024          # the bytes of each packet
PACKETS = 90                # how many packets JetOS sends in a round
LARGEST_PACKET = 4096       # more bytes of a packet aren't read
TIMEOUT = 1.0               # how long to wait for a packet, in seconds: much
                            # longer than JetOS needs for a whole round
MEGABYTE = 1024 * 1024


# The measurement. It is a thread of its own, so that the window goes on working
# while this waits for packets. start() starts the thread, which runs run().
class Measurement(QThread):
    # A signal to the window with the speed, as a text: speed.emit(text) in this
    # thread calls the function that was given to speed.connect(), in the thread
    # of the window.
    speed = pyqtSignal(str)

    def __init__(self, parent):
        # super() stands for the class QThread.
        super().__init__(parent)
        print('INIT')
        # The window sets it to end the measurement after this round.
        self.stop_flag = False

    # Does rounds until the window sets stop_flag.
    def run(self):
        # A socket for UDP packets.
        connection = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        connection.bind(COMPUTER)
        connection.settimeout(TIMEOUT)
        total = 0               # the sum of the speeds of all rounds
        rounds = 0              # their number
        while not self.stop_flag:
            speed = self.measure(connection)
            if speed is None:
                # This round doesn't count. The next one starts.
                continue
            total += speed
            rounds += 1
            mean = round(total / rounds, 2)
            print(mean)
            self.speed.emit('%.2f' % mean)
        print('Connection closed.')
        connection.close()

    # Does one round.
    #
    #   connection    the socket
    #   returns       the speed in megabytes per second, or None if a packet
    #                 didn't come: with UDP, the network may lose packets
    def measure(self, connection):
        # bytes([90]) is a byte with this value, and bytes(3) are three zeros.
        # JetOS answers with packets of the same size.
        question = bytes([PACKETS]) + bytes(PACKET_SIZE - 1)
        connection.sendto(question, JETOS)

        start = time.time()
        for i in range(PACKETS):
            print('receiving', i)
            try:
                # Waits until a packet is here, but not longer than TIMEOUT.
                packet = connection.recv(LARGEST_PACKET)
            except socket.timeout:
                print('no packet !!!')
                return None
            if len(packet) > 0:
                # The first byte is its number.
                print('recv packet ', packet[0])
        stop = time.time()
        return PACKET_SIZE * PACKETS / MEGABYTE / (stop - start)


# The window: the speed, and under it the buttons Run and Stop.
class Window(QWidget):
    def __init__(self):
        # super() stands for the class QWidget.
        super().__init__()
        self.measurement = None     # the measurement that runs, or None

        # The speed, in digits like those of a pocket calculator.
        self.display = QLCDNumber(self)
        self.display.setDigitCount(8)
        unit = QLabel('MBps', self)
        unit.setFont(QFont('SansSerif', 20))

        # A click on a button calls the function that connect() is given.
        run_button = QPushButton('Run', self)
        run_button.clicked.connect(self.start)
        stop_button = QPushButton('Stop', self)
        stop_button.clicked.connect(self.stop)

        # QHBoxLayout puts things next to each other, QVBoxLayout one above the
        # other.
        speed_row = QHBoxLayout()
        speed_row.addWidget(self.display)
        speed_row.addWidget(unit)
        button_row = QHBoxLayout()
        button_row.addWidget(run_button)
        button_row.addWidget(stop_button)
        rows = QVBoxLayout()
        rows.addLayout(speed_row)
        rows.addLayout(button_row)
        self.setLayout(rows)

        # The place on the screen, the width and the height.
        self.setGeometry(300, 300, 450, 250)
        self.show()
        # The first measurement starts without a click.
        self.start()

    # Starts a measurement, if none runs.
    def start(self):
        if self.measurement is None:
            self.measurement = Measurement(self)
            self.measurement.speed.connect(self.display.display)
            self.measurement.start()

    # Ends the measurement: waits until its round is complete.
    def stop(self):
        if self.measurement is not None:
            self.measurement.stop_flag = True
            self.measurement.wait()
            self.measurement = None


if __name__ == '__main__':
    application = QApplication(sys.argv)
    window = Window()
    # Runs until the window is closed.
    sys.exit(application.exec_())
