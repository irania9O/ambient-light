import sys
import random
import requests
from PyQt6.QtWidgets import (
    QApplication, QWidget, QPushButton, QColorDialog, QVBoxLayout, QHBoxLayout,
    QInputDialog, QLabel, QScrollArea, QGroupBox
)
from PyQt6.QtGui import QColor
from PyQt6.QtCore import Qt, QTimer

from screenCapture import ScreenCapturer

LED_DEVICE_URL = "http://192.168.4.1/setsequence"
BRIGHTNESS_URL = "http://192.168.4.1/setbrightness"
TIMEOUT = 0.5  

class LEDColorPicker(QWidget):
    def __init__(self):
        super().__init__()
        self.setStyleSheet("""
            QWidget {
                background-color: #121212;
                color: #E0E0E0;
                font-family: Segoe UI;
                font-size: 13px;
            }
        """)

        self.setStyleSheet("""
            QWidget {
                background-color: #121212;
                color: #E0E0E0;
                font-family: Segoe UI;
            }

            QPushButton {
                background-color: #2D2D2D;
                color: white;
                border-radius: 6px;
                padding: 6px 10px;
            }

            QPushButton:hover {
                background-color: #3A3A3A;
            }

            QPushButton:pressed {
                background-color: #0078D7;
            }

            QGroupBox {
                border: 1px solid #333;
                border-radius: 6px;
                margin-top: 6px;
            }

            QScrollArea {
                border: none;
            }

        """)


        self.setWindowTitle("LED Color Picker - Edge LEDs")
        self.smooth_factor = 1
        # self.top_count, ok1 = QInputDialog.getInt(self, "Top LEDs", "How many LEDs are on the top edge?", min=0)
        # if not ok1: sys.exit()
        # self.bottom_count, ok2 = QInputDialog.getInt(self, "Bottom LEDs", "How many LEDs are on the bottom edge?", min=0)
        # if not ok2: sys.exit()
        # self.left_count, ok3 = QInputDialog.getInt(self, "Left LEDs", "How many LEDs are on the left edge?", min=0)
        # if not ok3: sys.exit()
        # self.right_count, ok4 = QInputDialog.getInt(self, "Right LEDs", "How many LEDs are on the right edge?", min=0)
        # if not ok4: sys.exit()

        self.top_count = 22
        self.bottom_count = 8
        self.left_count = 15
        self.right_count = 15

        self.led_counts = {
            "bottom": self.bottom_count,
            "right": self.right_count,
            "top": self.top_count,
            "left": self.left_count,
        }

        self.led_colors = []
        self.color_boxes = []
        self.brightness = 100

        main_layout = QVBoxLayout()

        self.edge_indices = {}
        current_index = 0

        self.mode = QLabel("Manual Mode")
        self.mode.setStyleSheet("""
            color: Blue;
            font-size: 18px;
            font-weight: bold;
        """)

        main_layout.addWidget(self.mode)


        for edge, count in self.led_counts.items():
            if count == 0:
                continue
            h_layout = QHBoxLayout()
            label = QLabel(f"LED {edge}:")
            h_layout.addWidget(label)

            start_index = current_index
            for i in range(count):
                btn = QPushButton(f"{i+1}")
                btn.setFixedSize(50, 30)
                index = current_index
                btn.clicked.connect(lambda _, idx=index: self.pick_color(idx))

                color_box = QLabel()
                color_box.setFixedSize(20, 20)
                color_box.setStyleSheet("background-color: white")
                self.color_boxes.append(color_box)
                self.led_colors.append(QColor("white"))

                h_layout.addWidget(btn)
                h_layout.addWidget(color_box)
                current_index += 1

            end_index = current_index - 1
            self.edge_indices[edge] = (start_index, end_index)

            edge_color_btn = QPushButton(f"Assign Colors for {edge}")
            edge_color_btn.clicked.connect(lambda _, e=edge: self.set_edge_color(e))
            h_layout.addWidget(edge_color_btn)

            group = QGroupBox()
            group.setLayout(h_layout)
            scroll = QScrollArea()
            scroll.setWidgetResizable(True)
            scroll.setWidget(group)
            scroll.setFixedHeight(80)
            main_layout.addWidget(scroll)


        random_btn = QPushButton("Assign Random Colors")
        random_btn.clicked.connect(self.random_colors)
        main_layout.addWidget(random_btn)

        brightness_btn = QPushButton("Adjust Brightness (1 to 100)")
        brightness_btn.clicked.connect(self.set_brightness)
        main_layout.addWidget(brightness_btn)

        send_btn = QPushButton("Send Colors To LED")
        send_btn.clicked.connect(self.send_colors)
        main_layout.addWidget(send_btn)

        anal_btn = QPushButton("Start Analyze")
        anal_btn.clicked.connect(self.start_analyze)
        main_layout.addWidget(anal_btn)

        stop_btn = QPushButton("Stop Analyze")
        stop_btn.clicked.connect(self.stop_analyze)
        main_layout.addWidget(stop_btn)


        self.setLayout(main_layout)

        self.toast_label = QLabel("", self)
        self.toast_label.setStyleSheet("""
            background-color: rgba(0,0,0,180);
            color: white;
            padding: 8px;
            border-radius: 5px;
        """)
        self.toast_label.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.toast_label.setVisible(False)

    def show_toast(self, message, duration_ms=2000):
        self.toast_label.setText(message)
        self.toast_label.adjustSize()
        x = (self.width() - self.toast_label.width()) // 2
        y = self.height() - self.toast_label.height() - 20
        self.toast_label.move(x, y)
        self.toast_label.setVisible(True)
        QTimer.singleShot(duration_ms, lambda: self.toast_label.setVisible(False))

    def pick_color(self, index):
        color = QColorDialog.getColor(
            initial=self.led_colors[index],
            parent=self,
            options=QColorDialog.ColorDialogOption.ShowAlphaChannel
        )
        if color.isValid():
            self.led_colors[index] = color
            self.color_boxes[index].setStyleSheet(f"background-color: {color.name()}")

    def set_edge_color(self, edge):
        start, end = self.edge_indices[edge]
        color = QColorDialog.getColor(
            initial=self.led_colors[start],
            parent=self,
            options=QColorDialog.ColorDialogOption.ShowAlphaChannel
        )
        if color.isValid():
            for i in range(start, end + 1):
                self.led_colors[i] = color
                self.color_boxes[i].setStyleSheet(f"background-color: {color.name()}")
            self.send_colors()

    def random_colors(self):
        for i in range(len(self.led_colors)):
            color = QColor(random.randint(0,255), random.randint(0,255), random.randint(0,255))
            self.led_colors[i] = color
            self.color_boxes[i].setStyleSheet(f"background-color: {color.name()}")
        self.send_colors()

    def set_brightness(self):
        value, ok = QInputDialog.getInt(
            self, "Brightness", "Brightness value (1 to 100):",
            value=self.brightness, min=1, max=100
        )
        if ok:
            self.brightness = value
            try:
                response = requests.post(
                    BRIGHTNESS_URL,
                    json={"brightness": self.brightness},
                    headers={"Content-Type": "application/json"},
                    timeout=TIMEOUT
                )
                if response.status_code == 200:
                    self.show_toast(f"Assigned Brightness: {self.brightness}")
                else:
                    self.show_toast(f"Error Assigning Brightness: {response.status_code}")
            except Exception as e:
                self.show_toast(f"Failed To Connect To Device")

    def send_colors(self):
        sequence = [
            [c.red(), c.green(), c.blue()]
            for c in self.led_colors
        ]
        try:
            response = requests.post(
                LED_DEVICE_URL,
                json={"sequence": sequence},
                headers={"Content-Type": "application/json"},
                timeout=TIMEOUT
            )
            if response.status_code == 200:
                self.show_toast("Colors were sent successfully!")
            else:
                self.show_toast(f"Error sending colors: {response.status_code}")
        except Exception as e:
            self.show_toast(f"Cannot connect to LED device")
    
    def update_from_screen(self):
        target_colors = self.screen_capturer.capture()

        for i, (tr, tg, tb) in enumerate(target_colors):
            current = self.led_colors[i]

            cr = current.red()
            cg = current.green()
            cb = current.blue()

            r = cr + (tr - cr) * self.smooth_factor
            g = cg + (tg - cg) * self.smooth_factor
            b = cb + (tb - cb) * self.smooth_factor

            color = QColor(int(r), int(g), int(b))
            self.led_colors[i] = color
            self.color_boxes[i].setStyleSheet(f"background-color: {color.name()}")

        self.send_colors()


    def start_analyze(self):
        self.mode.setText("Analyze Mode")

        self.screen_capturer = ScreenCapturer(
            self.top_count,
            self.bottom_count,
            self.left_count,
            self.right_count
        )

        self.analyze_timer = QTimer(self)
        self.analyze_timer.timeout.connect(self.update_from_screen)
        self.analyze_timer.start(120)  # ~33 FPS

    def stop_analyze(self):
        self.mode.setText("Manual Mode")

        if hasattr(self, "analyze_timer") and self.analyze_timer.isActive():
            self.analyze_timer.stop()
            self.show_toast("Analyze stopped")




if __name__ == "__main__":
    app = QApplication(sys.argv)
    window = LEDColorPicker()
    window.resize(800, 400)
    window.show()
    sys.exit(app.exec())
