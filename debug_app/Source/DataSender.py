#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import time
import serial
import threading

from PySide6.QtCore import QObject, Signal

class DataSender(QObject):
	log_message = Signal(str)

	def __init__(self, port: str, rate: float, parent=None):
		super().__init__(parent)
		self.port = port
		self.baud_rate = rate
		self.rate = 1

		self.timer = None
		self._stop_event = threading.Event()

		self.connected = False
		self.mcu = None

		self._running = False
		self.motors_data = {}

	def change_settings(self, port: str, baud_rate: float, motors_data: dict) -> None:
		self.port = port
		self.baud_rate = baud_rate
		self.motors_data = motors_data

	def start_sending(self, once: bool=False) -> None:
		if self.timer is not None and self.timer.is_alive():
			self.log_message.emit("[ERROR] DataSender already running.")
			return

		self._stop_event.clear()

		if self.connected:
			self._close_port()

		self.connect_to_mcu()

		if not self.connected:
			return

		self._running = True
		self.timer = threading.Thread(target=self.send_data, args=(once,), daemon=True)
		self.timer.start()

	def send_data(self, once: bool=False) -> None:
		self.log_message.emit(f"[SYSTEM] Start: port={self.port}, rate={self.rate}s")
		time.sleep(2)
		while not self._stop_event.is_set():
			self.send_once()

			if once or self._stop_event.wait(self.rate):
				break

		self.log_message.emit(f"[SYSTEM] Stopped: port={self.port}")

	def send_once(self) -> None:
		try:
			if self.mcu is None or not self.mcu.is_open:
				raise serial.SerialException("port not open")

			msg = ''

			for motor in self.motors_data:
				data = motor.get_motor_settings()
				msg += (f"{data['intensity']};{data['port']}\n")

			self.mcu.write(msg.encode("utf-8"))
			self.log_message.emit(f"[SEND] port={self.port}\ndata={msg.strip()}")

		except Exception as e:
			self.log_message.emit(f"[ERROR] send_once: {e}")
			self.stop_sending()

	def stop_sending(self) -> None:
		self._stop_event.set()

		if self.timer is not None and self.timer is not threading.current_thread():
			self.timer.join(timeout=2.0)
			self.timer = None

		self._running = False
		self._close_port()

	def _close_port(self) -> None:
		if self.mcu is not None:
			try:
				self.mcu.close()

			except Exception as e:
				self.log_message.emit(f"[SYSTEM] close port: {e}")

			finally:
				self.mcu = None

		self.connected = False

	def connect_to_mcu(self) -> None:
		"""Try connect to MCU by port."""
		try:
			self.mcu = serial.Serial(port=self.port, baudrate=self.baud_rate, timeout=1)
			self.connected = True
			self.log_message.emit(f"[SYSTEM] Connected: {self.port} @ {self.baud_rate}")

		except Exception as e:
			self.connected = False
			self.mcu = None
			self.log_message.emit(f'[ERROR]: It might be because MCU does not connect to {self.port} port.')
			self.log_message.emit(f'[DESCRIPTION]: {e}')