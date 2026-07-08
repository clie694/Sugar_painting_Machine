from PyQt5.QtWidgets import QDialog, QLabel, QLineEdit, QPushButton, QVBoxLayout, QHBoxLayout, QMessageBox, QFileDialog
from PyQt5.QtCore import Qt, QSize, QThread, QTimer, pyqtSignal
from PyQt5.QtGui import QPixmap
import matplotlib.pyplot as plt
from matplotlib.backends.backend_qt5agg import FigureCanvasQTAgg as FigureCanvas
import matplotlib
matplotlib.rcParams['font.sans-serif'] = ['Microsoft YaHei', 'SimHei', 'STSong']
matplotlib.rcParams['axes.unicode_minus'] = False
import numpy as np
import os
import glob
import time
import logging
import re
import zlib
import contextlib
import io
from datetime import datetime
from pathlib import Path
from Image_Gcode import ImageToGCode
from gcode_settings import BASE_DIR, SETTINGS_PATH, load_settings, save_settings

# 尝试导入串口库
try:
    import serial
    import serial.tools.list_ports
    HAS_SERIAL = True
except ImportError:
    HAS_SERIAL = False
    print("警告: 未安装 pyserial 库，串口功能不可用")

# 自定义日志处理器，将日志输出到UI的日志框
class UILogHandler(logging.Handler):
    def __init__(self, log_text):
        super().__init__()
        self.log_text = log_text
        self.setFormatter(logging.Formatter('%(asctime)s - %(message)s', datefmt='%H:%M:%S'))
    
    def emit(self, record):
        msg = self.format(record)
        if self.log_text:
            # 在日志框中添加新的日志信息
            self.log_text.append(msg)
            # 自动滚动到底部
            self.log_text.verticalScrollBar().setValue(self.log_text.verticalScrollBar().maximum())

class GenerateThread(QThread):
    progress = pyqtSignal(str)
    finished = pyqtSignal(str, int)
    error = pyqtSignal(str)
    
    def __init__(self, prompt, width, height, target_width_mm=None, target_height_mm=None, backend_log_path=None):
        super().__init__()
        self.prompt = prompt
        self.width = width
        self.height = height
        self.target_width_mm = target_width_mm
        self.target_height_mm = target_height_mm
        self.backend_log_path = backend_log_path

    def _append_backend_log(self, title, text):
        if not self.backend_log_path or not text:
            return
        try:
            log_path = Path(self.backend_log_path)
            log_path.parent.mkdir(parents=True, exist_ok=True)
            with open(log_path, "a", encoding="utf-8", errors="replace") as f:
                f.write(f"\n===== {title} {time.strftime('%Y-%m-%d %H:%M:%S')} =====\n")
                f.write(text)
                if not text.endswith("\n"):
                    f.write("\n")
        except OSError:
            pass
    
    def run(self):
        try:
            self.progress.emit("正在连接ComfyUI服务...")
            from code_demo import main as generate_main

            stdout_buffer = io.StringIO()
            stderr_buffer = io.StringIO()
            with contextlib.redirect_stdout(stdout_buffer), contextlib.redirect_stderr(stderr_buffer):
                _, image_number = generate_main(
                    self.prompt,
                    width=self.width,
                    height=self.height,
                    target_width_mm=self.target_width_mm,
                    target_height_mm=self.target_height_mm,
                )
            self._append_backend_log("code_demo stdout", stdout_buffer.getvalue())
            self._append_backend_log("code_demo stderr", stderr_buffer.getvalue())
            self.progress.emit("生成完成，正在处理...")
            logging.info("图像与GCode生成完成，详细输出已写入后台日志")
            self.finished.emit("", image_number)
        except Exception as e:
            self._append_backend_log("生成异常", str(e))
            self.error.emit(str(e))


class SerialSendThread(QThread):
    monitor = pyqtSignal(str)
    status = pyqtSignal(str)
    completed = pyqtSignal(bool, str)

    def __init__(
        self,
        serial_port,
        gcode_content,
        start_cmd,
        end_cmd,
        ok_timeout=30.0,
        reset_interval=1000,
        reset_cmd="G28 X Y",
        reset_lift_cmd=None,
        reset_ready_cmd="G1002",
        reset_drop_cmd=None,
    ):
        super().__init__()
        self.serial_port = serial_port
        self.gcode_content = gcode_content
        self.start_cmd = start_cmd
        self.end_cmd = end_cmd
        self.ok_timeout = ok_timeout
        self.reset_interval = reset_interval
        self.reset_cmd = reset_cmd
        self.reset_lift_cmd = reset_lift_cmd
        self.reset_ready_cmd = reset_ready_cmd
        self.reset_drop_cmd = reset_drop_cmd
        self._stop_requested = False

    def stop(self):
        self._stop_requested = True

    def _write_line(self, line):
        data = (line.rstrip("\r\n") + "\r\n").encode("utf-8")
        self.serial_port.write(data)
        self.serial_port.flush()

    def _read_available_text(self):
        if self.serial_port.in_waiting <= 0:
            return ""
        data = self.serial_port.read(self.serial_port.in_waiting)
        return data.decode("utf-8", errors="ignore")

    def _wait_for_ok(self, timeout=None):
        response = ""
        start = time.time()
        wait_timeout = self.ok_timeout if timeout is None else timeout
        while time.time() - start < wait_timeout:
            if self._stop_requested:
                return False, response
            chunk = self._read_available_text()
            if chunk:
                response += chunk
                if "ok" in response.lower():
                    return True, response
            time.sleep(0.01)
        return False, response

    def run(self):
        try:
            if self.serial_port.in_waiting > 0:
                self.serial_port.read(self.serial_port.in_waiting)

            start_line = self.start_cmd.strip()
            self.monitor.emit(f"发出：{start_line}")
            self._write_line(start_line)
            start_ok, start_response = self._wait_for_ok(timeout=2.0)
            start_response = start_response.strip()
            if start_response:
                self.monitor.emit(f"返回：{start_response}")
                self.status.emit(start_response)
            if start_ok:
                self.status.emit("G1001 U1 M0")

            lines = [line.strip() for line in self.gcode_content.splitlines() if line.strip()]
            total = len(lines)
            for index, line in enumerate(lines, 1):
                if self._stop_requested:
                    self.completed.emit(False, "发送已停止")
                    return

                self.monitor.emit(f"发出[{index}/{total}]：{line}")
                self._write_line(line)
                ok, response = self._wait_for_ok()
                response_text = response.strip() if response.strip() else "(无返回)"
                self.monitor.emit(f"返回[{index}/{total}]：{response_text}")
                self.status.emit(response_text)
                if not ok:
                    self.completed.emit(False, f"等待第 {index} 行 OK 超时：{line}")
                    return

                if total > self.reset_interval and index % self.reset_interval == 0 and index < total:
                    if self.reset_lift_cmd:
                        self.monitor.emit(f"发出复位前抬笔[{index}/{total}]：{self.reset_lift_cmd}")
                        self._write_line(self.reset_lift_cmd)
                        lift_ok, lift_response = self._wait_for_ok()
                        lift_response_text = lift_response.strip() if lift_response.strip() else "(无返回)"
                        self.monitor.emit(f"返回复位前抬笔[{index}/{total}]：{lift_response_text}")
                        self.status.emit(lift_response_text)
                        if not lift_ok:
                            self.completed.emit(False, f"等待第 {index} 行后的抬笔 OK 超时：{self.reset_lift_cmd}")
                            return

                    self.monitor.emit(f"发出复位[{index}/{total}]：{self.reset_cmd}")
                    self._write_line(self.reset_cmd)
                    reset_ok, reset_response = self._wait_for_ok()
                    reset_response_text = reset_response.strip() if reset_response.strip() else "(无返回)"
                    self.monitor.emit(f"返回复位[{index}/{total}]：{reset_response_text}")
                    self.status.emit(reset_response_text)
                    if not reset_ok:
                        self.completed.emit(False, f"等待第 {index} 行后的复位 OK 超时：{self.reset_cmd}")
                        return

                    if self.reset_ready_cmd:
                        self.monitor.emit(f"发出复位后准备[{index}/{total}]：{self.reset_ready_cmd}")
                        self._write_line(self.reset_ready_cmd)
                        ready_ok, ready_response = self._wait_for_ok()
                        ready_response_text = ready_response.strip() if ready_response.strip() else "(无返回)"
                        self.monitor.emit(f"返回复位后准备[{index}/{total}]：{ready_response_text}")
                        self.status.emit(ready_response_text)
                        if not ready_ok:
                            self.completed.emit(False, f"等待第 {index} 行后的准备指令 OK 超时：{self.reset_ready_cmd}")
                            return

                    if self.reset_drop_cmd:
                        self.monitor.emit(f"发出复位后落笔[{index}/{total}]：{self.reset_drop_cmd}")
                        self._write_line(self.reset_drop_cmd)
                        drop_ok, drop_response = self._wait_for_ok()
                        drop_response_text = drop_response.strip() if drop_response.strip() else "(无返回)"
                        self.monitor.emit(f"返回复位后落笔[{index}/{total}]：{drop_response_text}")
                        self.status.emit(drop_response_text)
                        if not drop_ok:
                            self.completed.emit(False, f"等待第 {index} 行后的落笔 OK 超时：{self.reset_drop_cmd}")
                            return

            end_line = self.end_cmd.strip()
            self.monitor.emit(f"发出：{end_line}")
            self._write_line(end_line)
            end_ok, end_response = self._wait_for_ok(timeout=2.0)
            end_response = end_response.strip()
            if end_response:
                self.monitor.emit(f"返回：{end_response}")
                self.status.emit(end_response)
            if end_ok:
                self.status.emit("G1001 U1 M1")

            self.completed.emit(True, "GCode逐行发送完成")
        except Exception as e:
            self.completed.emit(False, str(e))


class Controller:
    def __init__(self, main_window):
        self.main_window = main_window
        self.current_gallery_item = -1
        self.generate_thread = None
        self.send_thread = None
        self.has_generated_in_session = False
        self._last_gcode_monitor_crc = None
        self.is_painting = False
        self.backend_log_dir = None
        self.backend_log_path = None
        
        # 初始化日志处理器，将日志输出到UI的日志框
        self.setup_logging()
        self.setup_serial_status_polling()
    
    def setup_logging(self):
        """设置日志处理器"""
        # 创建日志处理器
        log_handler = UILogHandler(self.main_window.log_text)
        
        # 获取根日志记录器
        logger = logging.getLogger()
        logger.setLevel(logging.INFO)
        
        # 清除现有的处理器
        for handler in logger.handlers[:]:
            logger.removeHandler(handler)
        
        # 添加自定义处理器
        logger.addHandler(log_handler)
        self._configure_backend_log_file(load_settings()["backend_log_dir"])
        
        # 测试日志
        logging.info("系统启动成功，日志系统已初始化")
        if self.backend_log_path:
            logging.info(f"后台日志文件: {self.backend_log_path.as_posix()}")

    def setup_serial_status_polling(self):
        self.serial_status_timer = QTimer(self.main_window)
        self.serial_status_timer.timeout.connect(self.poll_serial_status)
        self.serial_status_timer.start(200)

    def set_status_text(self, text):
        if hasattr(self.main_window, "label_status") and self.main_window.label_status:
            self.main_window.label_status.setText(text)

    def update_status_from_serial_text(self, text):
        if text is None:
            return False
        status_text = str(text).strip()
        if not status_text:
            return False

        if "G1001 U1 M1" in status_text:
            self.is_painting = False
            self.set_status_text("✅ 状态：绘画结束")
            logging.info("状态同步：绘画结束")
            return True
        if "G1001 U1 M0" in status_text:
            self.is_painting = True
            self.set_status_text("🎨 状态：绘画中")
            logging.info("状态同步：开始绘画")
            return True
        if "G1001 L0 H0" in status_text:
            self.set_status_text("✅ 状态：下位机连接成功")
            logging.info("状态同步：下位机连接成功")
            return True
        if "G1001 L1 S0" in status_text:
            self.is_painting = False
            self.set_status_text("🔄 状态：平台初始化")
            logging.info("状态同步：平台初始化")
            return True
        if "G1001 L1 S1" in status_text:
            self.is_painting = False
            self.set_status_text("🌡️ 状态：温度初始化")
            logging.info("状态同步：温度初始化")
            return True
        if "G1001 L1 S2" in status_text:
            self.is_painting = False
            self.set_status_text("✅ 状态：设备已就绪")
            logging.info("状态同步：设备已就绪")
            return True
        if self.is_painting and re.search(r"\bok\b", status_text, re.IGNORECASE):
            self.set_status_text("🎨 状态：绘画中")
            return True
        return False

    def poll_serial_status(self):
        try:
            if self.send_thread is not None and self.send_thread.isRunning():
                return
            port = getattr(self.main_window, "serial_port", None)
            if not port or not port.isOpen() or port.in_waiting <= 0:
                return
            data = port.read(port.in_waiting)
            text = data.decode("utf-8", errors="ignore").strip()
            if text:
                logging.info(f"串口状态接收: {text}")
                self.update_status_from_serial_text(text)
        except Exception as e:
            logging.warning(f"串口状态轮询失败: {e}")

    def _configure_backend_log_file(self, log_dir, include_ui_snapshot=False):
        logger = logging.getLogger()
        for handler in logger.handlers[:]:
            if getattr(handler, "_sugar_backend_file_handler", False):
                logger.removeHandler(handler)
                handler.close()

        backend_dir = Path(log_dir).expanduser()
        try:
            backend_dir.mkdir(parents=True, exist_ok=True)
        except OSError as e:
            logging.warning(f"后台日志目录创建失败: {backend_dir.as_posix()}，原因: {e}")
            self.backend_log_dir = None
            self.backend_log_path = None
            return
        self.backend_log_dir = backend_dir.as_posix()
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        self.backend_log_path = backend_dir / f"sugar_painting_{timestamp}.log"

        try:
            file_handler = logging.FileHandler(self.backend_log_path, encoding="utf-8")
        except OSError as e:
            logging.warning(f"后台日志文件创建失败: {self.backend_log_path.as_posix()}，原因: {e}")
            self.backend_log_dir = None
            self.backend_log_path = None
            return
        file_handler._sugar_backend_file_handler = True
        file_handler.setFormatter(logging.Formatter("%(asctime)s - %(levelname)s - %(message)s"))
        logger.addHandler(file_handler)

        if include_ui_snapshot and hasattr(self.main_window, "log_text") and self.main_window.log_text:
            snapshot = self.main_window.log_text.toPlainText()
            if snapshot:
                with open(self.backend_log_path, "a", encoding="utf-8") as f:
                    f.write("===== 当前UI日志快照 =====\n")
                    f.write(snapshot)
                    f.write("\n===== 后续后台日志 =====\n")
    
    def switch_page(self, index):
        """页面切换逻辑"""
        logging.info(f"切换到页面: {index}")
        if index == 2:  # 管理员页面
            if not self.show_login_dialog():
                return
            self.update_admin_stats()
            self.update_admin_chart()
        
        self.main_window.stack.setCurrentIndex(index)
        self.main_window.btn_mode_generate.setChecked(index == 0)
        self.main_window.btn_mode_gallery.setChecked(index == 1)
        self.main_window.btn_admin.setChecked(index == 2)
        self.main_window.btn_debug.setChecked(index == 3)
        
        if index == 0:
            self.main_window.image_label.show()
            self.main_window.right_info.show()
            self.main_window.log_text.show()
            try:
                self.update_estimate_for_number(self.get_current_number())
            except Exception as e:
                logging.warning(f"切换到主页面时更新预估失败: {e}")
        elif index == 3:
            self.main_window.image_label.hide()
            self.main_window.right_info.hide()
            self.main_window.log_text.show()
            self.load_debug_settings()
        else:
            self.main_window.image_label.hide()
            self.main_window.right_info.hide()
            self.main_window.log_text.hide()

    def _configured_path(self, key, settings=None):
        active_settings = settings or load_settings()
        return Path(active_settings[key]).expanduser()

    def _display_path(self, path):
        return Path(path).as_posix()

    def _apply_debug_settings_to_ui(self, settings):
        self.main_window.debug_comfyui_url.setText(settings["comfyui_base_url"])
        self.main_window.debug_generation_root_dir.setText(settings["generation_root_dir"])
        self.main_window.debug_workflow_path.setText(settings["workflow_path"])
        self.main_window.debug_image_dir.setText(settings["image_output_dir"])
        self.main_window.debug_gcode_dir.setText(settings["gcode_output_dir"])
        self.main_window.debug_preview_dir.setText(settings["preview_output_dir"])
        self.main_window.debug_backend_log_dir.setText(settings["backend_log_dir"])
        self.main_window.debug_gallery_image_dir.setText(settings["gallery_image_dir"])
        self.main_window.debug_gallery_result_dir.setText(settings["gallery_result_dir"])
        self.main_window.debug_material_ml_per_e_mm.setValue(settings["material_ml_per_e_mm"])
        self.main_window.debug_material_price_yuan_per_ml.setValue(settings["material_price_yuan_per_ml"])
        self.main_window.debug_machine_price_yuan_per_min.setValue(settings["machine_price_yuan_per_min"])
        self.main_window.debug_base_service_fee_yuan.setValue(settings["base_service_fee_yuan"])
        self.main_window.debug_serial_line_overhead_sec.setValue(settings["serial_line_overhead_sec"])
        self.main_window.debug_reset_overhead_sec.setValue(settings["reset_overhead_sec"])

    def _choose_directory(self, line_edit, title):
        current = Path(line_edit.text().strip()).expanduser() if line_edit.text().strip() else BASE_DIR
        start_dir = current if current.exists() else BASE_DIR
        directory = QFileDialog.getExistingDirectory(self.main_window, title, str(start_dir))
        if directory:
            line_edit.setText(directory)
            logging.info(f"{title}: {Path(directory).as_posix()}")
            self.update_debug_summary()

    def _apply_generation_root_to_output_dirs(self, root_dir):
        root = Path(root_dir).expanduser()
        self.main_window.debug_generation_root_dir.setText(root.as_posix())
        self.main_window.debug_image_dir.setText((root / "Cus_images").as_posix())
        self.main_window.debug_gcode_dir.setText((root / "Cus_Gcode").as_posix())
        self.main_window.debug_preview_dir.setText((root / "preview").as_posix())
        logging.info(
            "已应用生成保存根目录: "
            f"root={root.as_posix()}, "
            f"AI图片={(root / 'Cus_images').as_posix()}, "
            f"GCode={(root / 'Cus_Gcode').as_posix()}, "
            f"预览={(root / 'preview').as_posix()}"
        )
        self.update_debug_summary()

    def choose_debug_generation_root_dir(self):
        current = Path(self.main_window.debug_generation_root_dir.text().strip()).expanduser()
        start_dir = current if current.exists() else BASE_DIR
        directory = QFileDialog.getExistingDirectory(self.main_window, "选择生成保存根目录", str(start_dir))
        if directory:
            self._apply_generation_root_to_output_dirs(directory)

    def apply_debug_generation_root(self):
        root_dir = self.main_window.debug_generation_root_dir.text().strip()
        if not root_dir:
            QMessageBox.warning(self.main_window, "提示", "请先填写或选择生成保存根目录")
            return
        self._apply_generation_root_to_output_dirs(root_dir)

    def choose_debug_workflow_path(self):
        current = Path(self.main_window.debug_workflow_path.text().strip()).expanduser()
        start_dir = current.parent if current.exists() else BASE_DIR
        file_path, _ = QFileDialog.getOpenFileName(
            self.main_window,
            "选择ComfyUI工作流JSON",
            str(start_dir),
            "JSON Files (*.json);;All Files (*)",
        )
        if file_path:
            self.main_window.debug_workflow_path.setText(file_path)
            logging.info(f"选择ComfyUI工作流JSON: {Path(file_path).as_posix()}")
            self.update_debug_summary()

    def choose_debug_image_dir(self):
        self._choose_directory(self.main_window.debug_image_dir, "选择AI图片保存目录")

    def choose_debug_gcode_dir(self):
        self._choose_directory(self.main_window.debug_gcode_dir, "选择GCode保存目录")

    def choose_debug_preview_dir(self):
        self._choose_directory(self.main_window.debug_preview_dir, "选择预览/监视目录")

    def choose_debug_backend_log_dir(self):
        self._choose_directory(self.main_window.debug_backend_log_dir, "选择后台日志目录")

    def choose_debug_gallery_image_dir(self):
        self._choose_directory(self.main_window.debug_gallery_image_dir, "选择图库图片目录")

    def choose_debug_gallery_result_dir(self):
        self._choose_directory(self.main_window.debug_gallery_result_dir, "选择图库结果目录")
    
    def _latest_generated_number(self):
        """Return the newest image number that has both a generated image or gcode."""
        settings = load_settings()
        number_file = BASE_DIR / "image_number.txt"
        candidates = []

        if number_file.exists():
            try:
                candidates.append(int(number_file.read_text(encoding="utf-8").strip()))
            except ValueError:
                pass

        for pattern, directory in (
            ("create_image*.png", self._configured_path("image_output_dir", settings)),
            ("create_gcode*.txt", self._configured_path("gcode_output_dir", settings)),
        ):
            if directory.exists():
                for file in directory.glob(pattern):
                    match = re.search(r"(\d+)", file.stem)
                    if match:
                        candidates.append(int(match.group(1)))

        return max(candidates) if candidates else 1

    def _debug_settings_from_ui(self):
        return {
            "e_factor": self.main_window.debug_e_factor.value(),
            "z_up": self.main_window.debug_z_up.value(),
            "z_down": self.main_window.debug_z_down.value(),
            "material_ml_per_e_mm": self.main_window.debug_material_ml_per_e_mm.value(),
            "material_price_yuan_per_ml": self.main_window.debug_material_price_yuan_per_ml.value(),
            "machine_price_yuan_per_min": self.main_window.debug_machine_price_yuan_per_min.value(),
            "base_service_fee_yuan": self.main_window.debug_base_service_fee_yuan.value(),
            "serial_line_overhead_sec": self.main_window.debug_serial_line_overhead_sec.value(),
            "reset_overhead_sec": self.main_window.debug_reset_overhead_sec.value(),
            "comfyui_base_url": self.main_window.debug_comfyui_url.text().strip(),
            "generation_root_dir": self.main_window.debug_generation_root_dir.text().strip(),
            "workflow_path": self.main_window.debug_workflow_path.text().strip(),
            "image_output_dir": self.main_window.debug_image_dir.text().strip(),
            "gcode_output_dir": self.main_window.debug_gcode_dir.text().strip(),
            "preview_output_dir": self.main_window.debug_preview_dir.text().strip(),
            "backend_log_dir": self.main_window.debug_backend_log_dir.text().strip(),
            "gallery_image_dir": self.main_window.debug_gallery_image_dir.text().strip(),
            "gallery_result_dir": self.main_window.debug_gallery_result_dir.text().strip(),
        }

    def _gcode_stats(self, gcode_file):
        coord_re = re.compile(r"([XYZE])([-+]?\d*\.?\d+)")
        x = y = e = None
        segment_count = 0
        xy_length = 0.0
        xy_e = 0.0
        prime = 0.0
        retract = 0.0
        max_e = None
        missing_f = 0

        for raw in Path(gcode_file).read_text(encoding="utf-8", errors="ignore").splitlines():
            line = raw.strip()
            if line.startswith("G1") and "F" not in line:
                missing_f += 1
            if not (line.startswith("G0") or line.startswith("G1")):
                continue

            vals = {m.group(1): float(m.group(2)) for m in coord_re.finditer(line)}
            old_e = e
            delta_e = 0.0
            if "E" in vals:
                e = vals["E"]
                max_e = e if max_e is None else max(max_e, e)
                if old_e is not None:
                    delta_e = e - old_e
                if delta_e < 0:
                    retract += -delta_e

            if "X" in vals or "Y" in vals:
                nx = vals.get("X", x)
                ny = vals.get("Y", y)
                if x is not None and y is not None and line.startswith("G1"):
                    dist = ((nx - x) ** 2 + (ny - y) ** 2) ** 0.5
                    if dist > 1e-9 and delta_e > 0:
                        xy_length += dist
                        xy_e += delta_e
                        segment_count += 1
                x, y = nx, ny
            elif line.startswith("G1") and "E" in vals and delta_e > 0:
                prime += delta_e

        return {
            "segment_count": segment_count,
            "xy_length": xy_length,
            "xy_e": xy_e,
            "avg_e": xy_e / xy_length if xy_length else 0.0,
            "max_e": max_e or 0.0,
            "prime": prime,
            "retract": retract,
            "missing_f": missing_f,
        }

    def estimate_gcode_metrics(self, gcode_file=None, gcode_content=None, settings=None):
        active_settings = settings or load_settings()
        if gcode_content is None:
            gcode_content = Path(gcode_file).read_text(encoding="utf-8", errors="ignore")

        coord_re = re.compile(r"([XYZEF])([-+]?\d*\.?\d+)")
        x = y = z = e = None
        feedrate = 1500.0
        absolute_xyz = True
        absolute_e = True

        line_count = 0
        draw_segment_count = 0
        draw_path_mm = 0.0
        travel_path_mm = 0.0
        positive_e_mm = 0.0
        draw_e_mm = 0.0
        prime_e_mm = 0.0
        retract_e_mm = 0.0
        motion_time_sec = 0.0

        for raw in gcode_content.splitlines():
            line = raw.split(";", 1)[0].strip()
            if not line:
                continue
            line_count += 1
            upper = line.upper()
            if upper.startswith("G90"):
                absolute_xyz = True
                continue
            if upper.startswith("G91"):
                absolute_xyz = False
                continue
            if upper.startswith("M82"):
                absolute_e = True
                continue
            if upper.startswith("M83"):
                absolute_e = False
                continue
            if not (upper.startswith("G0") or upper.startswith("G1")):
                continue

            vals = {m.group(1): float(m.group(2)) for m in coord_re.finditer(upper)}
            current_feedrate = vals.get("F", feedrate)
            if current_feedrate > 0:
                feedrate = current_feedrate

            old_x, old_y, old_z, old_e = x, y, z, e
            nx, ny, nz, ne = x, y, z, e
            if "X" in vals:
                nx = vals["X"] if absolute_xyz or x is None else x + vals["X"]
            if "Y" in vals:
                ny = vals["Y"] if absolute_xyz or y is None else y + vals["Y"]
            if "Z" in vals:
                nz = vals["Z"] if absolute_xyz or z is None else z + vals["Z"]
            if "E" in vals:
                ne = vals["E"] if absolute_e or e is None else e + vals["E"]

            dx = (nx - old_x) if nx is not None and old_x is not None else 0.0
            dy = (ny - old_y) if ny is not None and old_y is not None else 0.0
            dz = (nz - old_z) if nz is not None and old_z is not None else 0.0
            de = (ne - old_e) if ne is not None and old_e is not None else 0.0
            xy_dist = (dx ** 2 + dy ** 2) ** 0.5
            xyz_dist = (dx ** 2 + dy ** 2 + dz ** 2) ** 0.5
            motion_dist = max(xyz_dist, abs(de) if xyz_dist <= 1e-9 else 0.0)

            if motion_dist > 1e-9 and feedrate > 0:
                motion_time_sec += motion_dist / feedrate * 60.0

            if upper.startswith("G1") and de > 0:
                positive_e_mm += de
                if xy_dist > 1e-9:
                    draw_path_mm += xy_dist
                    draw_e_mm += de
                    draw_segment_count += 1
                else:
                    prime_e_mm += de
            if de < 0:
                retract_e_mm += abs(de)
            if xy_dist > 1e-9 and not (upper.startswith("G1") and de > 0):
                travel_path_mm += xy_dist

            x, y, z, e = nx, ny, nz, ne

        reset_interval = 1000
        reset_count = (line_count - 1) // reset_interval if line_count > reset_interval else 0
        extra_reset_commands = reset_count * 4
        start_end_commands = 2
        command_count = line_count + extra_reset_commands + start_end_commands
        communication_time_sec = command_count * active_settings["serial_line_overhead_sec"]
        reset_time_sec = reset_count * active_settings["reset_overhead_sec"]
        total_time_sec = motion_time_sec + communication_time_sec + reset_time_sec

        material_ml = positive_e_mm * active_settings["material_ml_per_e_mm"]
        material_cost_yuan = material_ml * active_settings["material_price_yuan_per_ml"]
        time_cost_yuan = (total_time_sec / 60.0) * active_settings["machine_price_yuan_per_min"]
        total_cost_yuan = active_settings["base_service_fee_yuan"] + material_cost_yuan + time_cost_yuan

        return {
            "line_count": line_count,
            "command_count": command_count,
            "reset_count": reset_count,
            "draw_segment_count": draw_segment_count,
            "draw_path_mm": draw_path_mm,
            "travel_path_mm": travel_path_mm,
            "positive_e_mm": positive_e_mm,
            "draw_e_mm": draw_e_mm,
            "prime_e_mm": prime_e_mm,
            "retract_e_mm": retract_e_mm,
            "motion_time_sec": motion_time_sec,
            "communication_time_sec": communication_time_sec,
            "reset_time_sec": reset_time_sec,
            "total_time_sec": total_time_sec,
            "material_ml": material_ml,
            "material_cost_yuan": material_cost_yuan,
            "time_cost_yuan": time_cost_yuan,
            "total_cost_yuan": total_cost_yuan,
        }

    def _format_length(self, mm):
        return f"{mm / 1000:.2f} m" if mm >= 1000 else f"{mm:.1f} mm"

    def _format_duration(self, seconds):
        total_seconds = max(0, int(round(seconds)))
        minutes, sec = divmod(total_seconds, 60)
        hours, minutes = divmod(minutes, 60)
        if hours:
            return f"{hours}小时{minutes}分{sec}秒"
        if minutes:
            return f"{minutes}分{sec}秒"
        return f"{sec}秒"

    def update_estimate_display(self, gcode_file=None, gcode_content=None):
        try:
            metrics = self.estimate_gcode_metrics(gcode_file=gcode_file, gcode_content=gcode_content)
            self.main_window.label_length.setText(f"📏 路径长度: {self._format_length(metrics['draw_path_mm'])}")
            self.main_window.label_material.setText(f"🎨 耗材: {metrics['material_ml']:.2f} ml")
            self.main_window.label_time.setText(f"⏱️ 预计时间: {self._format_duration(metrics['total_time_sec'])}")
            self.main_window.label_cost.setText(f"💰 预计花费: ¥{metrics['total_cost_yuan']:.2f}")
            logging.info(
                "预估结果: "
                f"路径={metrics['draw_path_mm']:.1f}mm, "
                f"E={metrics['positive_e_mm']:.3f}mm, "
                f"耗材={metrics['material_ml']:.3f}ml, "
                f"时间={metrics['total_time_sec']:.1f}s, "
                f"费用=¥{metrics['total_cost_yuan']:.2f}"
            )
            return metrics
        except Exception as e:
            logging.warning(f"预估信息更新失败: {e}")
            return None

    def update_estimate_for_number(self, number):
        gcode_file = self._configured_path("gcode_output_dir") / f"create_gcode{number}.txt"
        if gcode_file.exists():
            return self.update_estimate_display(gcode_file=gcode_file)
        logging.info(f"暂无可预估的GCode文件: {self._display_path(gcode_file)}")
        return None

    def update_debug_summary(self):
        settings = self._debug_settings_from_ui()
        number = self.main_window.debug_image_number.value()
        size_config = self.get_size_config(self.main_window.size_combo.currentIndex())
        generation_root_dir = self._configured_path("generation_root_dir", settings)
        workflow_path = self._configured_path("workflow_path", settings)
        comfyui_base_url = settings.get("comfyui_base_url", "")
        image_dir = self._configured_path("image_output_dir", settings)
        gcode_dir = self._configured_path("gcode_output_dir", settings)
        preview_dir = self._configured_path("preview_output_dir", settings)
        backend_log_dir = self._configured_path("backend_log_dir", settings)
        gallery_image_dir = self._configured_path("gallery_image_dir", settings)
        gallery_result_dir = self._configured_path("gallery_result_dir", settings)
        image_file = image_dir / f"create_image{number}.png"
        gcode_file = gcode_dir / f"create_gcode{number}.txt"

        lines = [
            f"配置文件：{self._display_path(SETTINGS_PATH)}",
            f"当前参数：e_factor={settings['e_factor']:.6f}, z_up={settings['z_up']:.3f}, z_down={settings['z_down']:.3f}",
            f"预估参数：{settings['material_ml_per_e_mm']:.5f} ml/E-mm, ¥{settings['material_price_yuan_per_ml']:.3f}/ml, ¥{settings['machine_price_yuan_per_min']:.3f}/min, 基础¥{settings['base_service_fee_yuan']:.2f}",
            f"当前尺寸档：AI生成 {size_config['image_width_px']}x{size_config['image_height_px']}px",
            f"目标编号：{number}",
            f"ComfyUI地址：{comfyui_base_url}",
            f"生成保存根目录：{'存在' if generation_root_dir.exists() else '不存在'} - {self._display_path(generation_root_dir)}",
            f"工作流JSON：{'存在' if workflow_path.exists() else '不存在'} - {self._display_path(workflow_path)}",
            f"AI图片目录：{'存在' if image_dir.exists() else '不存在'} - {self._display_path(image_dir)}",
            f"GCode目录：{'存在' if gcode_dir.exists() else '不存在'} - {self._display_path(gcode_dir)}",
            f"预览/监视目录：{'存在' if preview_dir.exists() else '不存在'} - {self._display_path(preview_dir)}",
            f"后台日志目录：{'存在' if backend_log_dir.exists() else '不存在'} - {self._display_path(backend_log_dir)}",
            f"当前后台日志文件：{self._display_path(self.backend_log_path) if self.backend_log_path else '未创建'}",
            f"图库图片目录：{'存在' if gallery_image_dir.exists() else '不存在'} - {self._display_path(gallery_image_dir)}",
            f"图库结果目录：{'存在' if gallery_result_dir.exists() else '不存在'} - {self._display_path(gallery_result_dir)}",
            f"图片文件：{'存在' if image_file.exists() else '不存在'} - {self._display_path(image_file)}",
            f"GCode文件：{'存在' if gcode_file.exists() else '不存在'} - {self._display_path(gcode_file)}",
        ]

        if gcode_file.exists():
            stats = self._gcode_stats(gcode_file)
            metrics = self.estimate_gcode_metrics(gcode_file=gcode_file, settings=settings)
            lines.extend([
                "",
                f"XY出料路径总长：{stats['xy_length']:.3f} mm",
                f"XY路径累计E：{stats['xy_e']:.3f} mm",
                f"平均流量：{stats['avg_e']:.6f} E/mm",
                f"最大E坐标：{stats['max_e']:.3f} mm",
                f"起笔prime累计：{stats['prime']:.3f} mm",
                f"回抽累计：{stats['retract']:.3f} mm",
                f"缺少F的G1行数：{stats['missing_f']}",
                f"预计耗材：{metrics['material_ml']:.3f} ml",
                f"预计时间：{self._format_duration(metrics['total_time_sec'])}",
                f"预计花费：¥{metrics['total_cost_yuan']:.2f}",
            ])

        self.main_window.label_debug_summary.setText("\n".join(lines))

    def update_gcode_monitor(self, gcode_file, gcode_content, start_cmd="", end_cmd="", status="准备发送", response="", reset_lift_cmd=None, reset_ready_cmd="G1002", reset_drop_cmd=None):
        reset_interval = 1000
        reset_cmd = "G28 X Y"
        gcode_lines = [line.strip() for line in gcode_content.splitlines() if line.strip()]
        reset_count = (len(gcode_lines) - 1) // reset_interval if len(gcode_lines) > reset_interval else 0
        payload_lines = []
        if start_cmd.strip():
            payload_lines.append(start_cmd.strip())
        for index, line in enumerate(gcode_lines, 1):
            payload_lines.append(line)
            if len(gcode_lines) > reset_interval and index % reset_interval == 0 and index < len(gcode_lines):
                if reset_lift_cmd:
                    payload_lines.append(reset_lift_cmd)
                payload_lines.append(reset_cmd)
                if reset_ready_cmd:
                    payload_lines.append(reset_ready_cmd)
                if reset_drop_cmd:
                    payload_lines.append(reset_drop_cmd)
        if end_cmd.strip():
            payload_lines.append(end_cmd.strip())
        payload = "\r\n".join(payload_lines) + "\r\n"
        gcode_bytes = gcode_content.encode("utf-8")
        crc32 = zlib.crc32(gcode_bytes) & 0xFFFFFFFF
        line_count = len(gcode_lines)
        summary = (
            f"{status} | 文件: {gcode_file}\n"
            f"GCode行数: {line_count} | GCode字节数: {len(gcode_bytes)} | "
            f"发送方式: 逐行发送并等待OK | CRC32: {crc32:08X}"
        )
        if reset_count:
            summary += f"\n中途复位: 每{reset_interval}行"
            if reset_lift_cmd:
                summary += f"先插入抬笔 {reset_lift_cmd}，再插入复位 {reset_cmd}"
            else:
                summary += f"插入复位 {reset_cmd}"
            if reset_ready_cmd:
                summary += f"，复位后插入准备 {reset_ready_cmd}"
            if reset_drop_cmd:
                summary += f"，复位后插入落笔 {reset_drop_cmd}"
            summary += f"，预计{reset_count}次"
        else:
            summary += f"\n中途复位: GCode未超过{reset_interval}行，不插入复位"
        if start_cmd:
            summary += f"\n开始命令: {start_cmd.strip()}"
        if end_cmd:
            summary += f"\n结束命令: {end_cmd.strip()}"
        if response:
            summary += f"\n下位机回应: {response.strip()}"

        if hasattr(self.main_window, "log_text") and self.main_window.log_text:
            self.main_window.log_text.append("\n========== GCode发送监视 ==========")
            self.main_window.log_text.append(summary)
            self._last_gcode_monitor_crc = crc32
            self.main_window.log_text.verticalScrollBar().setValue(
                self.main_window.log_text.verticalScrollBar().maximum()
            )

        try:
            monitor_path = self._configured_path("preview_output_dir") / "last_sent_gcode_payload.txt"
            monitor_path.parent.mkdir(parents=True, exist_ok=True)
            with open(monitor_path, "w", encoding="utf-8", newline="") as f:
                f.write(payload)
        except OSError as e:
            logging.warning(f"保存发送监视文件失败: {e}")

    def append_serial_monitor(self, message):
        if hasattr(self.main_window, "log_text") and self.main_window.log_text:
            self.main_window.log_text.append(message)
            self.main_window.log_text.verticalScrollBar().setValue(
                self.main_window.log_text.verticalScrollBar().maximum()
            )

    def on_serial_send_completed(self, success, message):
        self.send_thread = None
        self.main_window.btn_generate.setEnabled(True)
        self.append_serial_monitor(f"发送结果：{message}")
        if success:
            self.is_painting = False
            self.set_status_text("✅ 状态：绘画结束")
            QMessageBox.information(self.main_window, "成功", message)
        else:
            self.is_painting = False
            self.set_status_text("❌ 状态：发送失败")
            QMessageBox.warning(self.main_window, "发送失败", message)

    def load_debug_settings(self):
        settings = load_settings()
        self.main_window.debug_e_factor.setValue(settings["e_factor"])
        self.main_window.debug_z_up.setValue(settings["z_up"])
        self.main_window.debug_z_down.setValue(settings["z_down"])
        self._apply_debug_settings_to_ui(settings)
        self.main_window.debug_image_number.setValue(self._latest_generated_number())
        self.update_debug_summary()
        logging.info("调试参数已读取")

    def save_debug_settings(self):
        settings = save_settings(self._debug_settings_from_ui())
        failed_dirs = []
        for key in (
            "generation_root_dir",
            "image_output_dir",
            "gcode_output_dir",
            "preview_output_dir",
            "backend_log_dir",
            "gallery_image_dir",
            "gallery_result_dir",
        ):
            try:
                Path(settings[key]).mkdir(parents=True, exist_ok=True)
            except OSError as e:
                failed_dirs.append(f"{key}: {settings[key]} ({e})")
        new_log_dir = Path(settings["backend_log_dir"]).as_posix()
        if new_log_dir != self.backend_log_dir:
            self._configure_backend_log_file(new_log_dir, include_ui_snapshot=True)
        self._apply_debug_settings_to_ui(settings)
        self.update_debug_summary()
        logging.info(
            "调试参数和路径已保存: "
            f"e_factor={settings['e_factor']:.6f}, "
            f"z_up={settings['z_up']:.3f}, z_down={settings['z_down']:.3f}, "
            f"material_ml_per_e_mm={settings['material_ml_per_e_mm']:.5f}, "
            f"material_price={settings['material_price_yuan_per_ml']:.3f}, "
            f"time_price={settings['machine_price_yuan_per_min']:.3f}, "
            f"comfyui_base_url={settings['comfyui_base_url']}, "
            f"generation_root={settings['generation_root_dir']}, "
            f"image_dir={settings['image_output_dir']}, "
            f"gcode_dir={settings['gcode_output_dir']}, "
            f"preview_dir={settings['preview_output_dir']}, "
            f"backend_log_dir={settings['backend_log_dir']}, "
            f"gallery_image_dir={settings['gallery_image_dir']}, "
            f"gallery_result_dir={settings['gallery_result_dir']}, "
            f"settings={SETTINGS_PATH.as_posix()}"
        )
        if self.backend_log_path:
            logging.info(f"当前后台日志文件: {self.backend_log_path.as_posix()}")
        if failed_dirs:
            logging.warning("部分目录创建失败: " + " | ".join(failed_dirs))
            QMessageBox.warning(
                self.main_window,
                "目录创建失败",
                "部分目录无法创建，请检查权限或路径是否存在：\n" + "\n".join(failed_dirs),
            )
        QMessageBox.information(self.main_window, "保存成功", "参数和路径已保存。")

    def regenerate_debug_gcode(self):
        settings = save_settings(self._debug_settings_from_ui())
        number = self.main_window.debug_image_number.value()
        size_config = self.get_size_config(self.main_window.size_combo.currentIndex())
        image_file = Path(settings["image_output_dir"]) / f"create_image{number}.png"
        gcode_file = Path(settings["gcode_output_dir"]) / f"create_gcode{number}.txt"

        if not image_file.exists():
            QMessageBox.warning(self.main_window, "图片不存在", f"找不到图片文件：\n{image_file}")
            self.update_debug_summary()
            return

        try:
            converter = ImageToGCode()
            gcode = converter.convert(
                str(image_file),
                image_number=number,
            )
            if not gcode:
                raise ValueError("没有生成有效GCode")
            gcode_file.parent.mkdir(parents=True, exist_ok=True)
            gcode_file.write_text(gcode, encoding="utf-8")
            self.update_estimate_display(gcode_file=gcode_file)
            self.update_debug_summary()
            logging.info(
                f"已重新生成GCode {gcode_file} "
                f"(e_factor={settings['e_factor']:.6f}, z_up={settings['z_up']:.3f}, z_down={settings['z_down']:.3f})"
            )
            QMessageBox.information(self.main_window, "生成成功", f"已重新生成：\n{gcode_file}")
        except Exception as e:
            logging.error(f"调试页重新生成GCode失败: {e}")
            import traceback
            traceback.print_exc()
            QMessageBox.warning(self.main_window, "生成失败", f"重新生成GCode失败：{e}")

    def on_preview(self):
        """预览按钮点击事件"""
        logging.info("查看预览")
        
        try:
            settings = load_settings()
            # 首先查找preview目录中的反二值化预览图片
            preview_dir = Path(settings["preview_output_dir"])
            if preview_dir.exists():
                # 查找所有preview_create_image开头的图片
                preview_files = list(preview_dir.glob("preview_create_image*.png"))
                if preview_files:
                    # 打印所有找到的预览图片及其修改时间
                    logging.info(f"找到{len(preview_files)}个反二值化预览图片:")
                    for file in preview_files:
                        mod_time = os.path.getmtime(file)
                        mod_time_str = time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(mod_time))
                        logging.info(f"  {self._display_path(file)} - 修改时间: {mod_time_str}")
                    
                    # 按修改时间排序，获取最新的图片
                    preview_files.sort(key=os.path.getmtime, reverse=True)
                    latest_preview = preview_files[0]
                    
                    # 打印最新的图片信息
                    mod_time = os.path.getmtime(latest_preview)
                    mod_time_str = time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(mod_time))
                    logging.info(f"最新的反二值化预览图片: {self._display_path(latest_preview)} - 修改时间: {mod_time_str}")
                    
                    # 显示图片到UI
                    pixmap = QPixmap(str(latest_preview))
                    if not pixmap.isNull():
                        # 获取预览区域的尺寸，如果为0则使用默认尺寸
                        label_size = self.main_window.image_label.size()
                        if label_size.width() <= 0 or label_size.height() <= 0:
                            label_size = QSize(600, 400)
                        
                        # 调整图片大小以适应显示区域，确保图片完全在区域内
                        scaled_pixmap = pixmap.scaled(
                            label_size,
                            aspectRatioMode=Qt.KeepAspectRatio,  # 保持宽高比
                            transformMode=Qt.SmoothTransformation  # 平滑转换
                        )
                        self.main_window.image_label.setPixmap(scaled_pixmap)
                        self.main_window.image_label.setAlignment(Qt.AlignCenter)  # 居中显示
                        self.main_window.image_label.setText("")  # 清空提示文本
                        logging.info("反二值化预览图片显示成功")
                        return
                    else:
                        logging.info("反二值化预览图片加载失败，尝试加载原始图片")
                else:
                    logging.info("preview目录中没有反二值化预览图片，尝试加载原始图片")
            else:
                logging.info("preview目录不存在，尝试加载原始图片")
            
            # 如果没有反二值化预览图片，加载原始图片
            outputs_dir = Path(settings["image_output_dir"])
            if not outputs_dir.exists():
                logging.info("AI图片保存目录不存在")
                return
            
            # 查找所有create_image开头的图片
            preview_files = list(outputs_dir.glob("create_image*.png"))
            if not preview_files:
                logging.info("AI图片保存目录中没有create_image开头的预览图片")
                return
            
            # 打印所有找到的预览图片及其修改时间
            logging.info(f"找到{len(preview_files)}个原始预览图片:")
            for file in preview_files:
                mod_time = os.path.getmtime(file)
                mod_time_str = time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(mod_time))
                logging.info(f"  {self._display_path(file)} - 修改时间: {mod_time_str}")
            
            # 按修改时间排序，获取最新的图片
            preview_files.sort(key=os.path.getmtime, reverse=True)
            latest_preview = preview_files[0]
            
            # 打印最新的图片信息
            mod_time = os.path.getmtime(latest_preview)
            mod_time_str = time.strftime('%Y-%m-%d %H:%M:%S', time.localtime(mod_time))
            logging.info(f"最新的原始预览图片: {self._display_path(latest_preview)} - 修改时间: {mod_time_str}")
            
            # 显示图片到UI
            pixmap = QPixmap(str(latest_preview))
            if not pixmap.isNull():
                # 获取预览区域的尺寸，如果为0则使用默认尺寸
                label_size = self.main_window.image_label.size()
                if label_size.width() <= 0 or label_size.height() <= 0:
                    label_size = QSize(600, 400)
                
                # 调整图片大小以适应显示区域，确保图片完全在区域内
                scaled_pixmap = pixmap.scaled(
                    label_size,
                    aspectRatioMode=Qt.KeepAspectRatio,  # 保持宽高比
                    transformMode=Qt.SmoothTransformation  # 平滑转换
                )
                self.main_window.image_label.setPixmap(scaled_pixmap)
                self.main_window.image_label.setAlignment(Qt.AlignCenter)  # 居中显示
                self.main_window.image_label.setText("")  # 清空提示文本
                logging.info("原始预览图片显示成功")
            else:
                logging.info("原始预览图片加载失败")
        except Exception as e:
            logging.error(f"on_preview发生异常: {e}")
            import traceback
            traceback.print_exc()
    
    def generate_image(self):
        """生成图片并转换为GCode"""
        logging.info("=== generate_image 开始 ===")
        
        # 只提示本次软件运行期间的重复生成；旧缓存不再触发首次确认。
        if self.has_generated_in_session:
            reply = QMessageBox.question(self.main_window, "确认重新生成", 
                                         "您已经生成过图像，是否要重新生成？",
                                         QMessageBox.Yes | QMessageBox.No, QMessageBox.No)
            if reply == QMessageBox.No:
                logging.info("用户取消重新生成")
                return
            logging.info("用户确认重新生成")
        
        prompt = self.main_window.text_prompt.toPlainText()
        if not prompt:
            logging.info("请输入描述内容")
            return
        
        size_config = self.get_size_config(self.main_window.size_combo.currentIndex())
        width = size_config["image_width_px"]
        height = size_config["image_height_px"]
        
        logging.info(f"开始生成图片，描述：{prompt}")
        logging.info(
            f"AI生成尺寸：{width}x{height}px；"
            "GCode按原稳定比例转换，不再强制拉满主体外接框"
        )
        settings = load_settings()
        logging.info(f"本次生成配置文件: {SETTINGS_PATH.as_posix()}")
        logging.info(f"本次ComfyUI地址: {settings['comfyui_base_url']}")
        logging.info(f"本次生成保存根目录: {settings['generation_root_dir']}")
        logging.info(f"本次AI图片目录: {settings['image_output_dir']}")
        logging.info(f"本次GCode目录: {settings['gcode_output_dir']}")
        logging.info(f"本次预览目录: {settings['preview_output_dir']}")
        if self.backend_log_path:
            logging.info(f"本次后台日志文件: {self.backend_log_path.as_posix()}")
        
        self.generate_thread = GenerateThread(
            prompt,
            width,
            height,
            backend_log_path=self.backend_log_path,
        )
        self.generate_thread.progress.connect(self.on_generate_progress)
        self.generate_thread.finished.connect(self.on_generate_finished)
        self.generate_thread.error.connect(self.on_generate_error)
        self.generate_thread.start()
        logging.info("生成线程已启动")
    
    def on_generate_progress(self, msg):
        logging.info(f"生成进度: {msg}")
        self.main_window.image_label.setText(f"⏳ {msg}")
        self.main_window.image_label.setAlignment(Qt.AlignCenter)
    
    def on_generate_finished(self, output, image_number):
        logging.info(f"=== 生成完成，编号: {image_number} ===")
        self.has_generated_in_session = True
        self.update_estimate_for_number(image_number)
        self.on_preview()
    
    def on_generate_error(self, error_msg):
        logging.error(f"=== 生成错误: {error_msg} ===")
        self.main_window.image_label.setText("❌ 生成失败")
        self.main_window.image_label.setAlignment(Qt.AlignCenter)
        QMessageBox.warning(self.main_window, "错误", f"生成失败: {error_msg}")

    def get_size_config(self, size_index):
        size_configs = {
            0: {
                "image_width_px": 300,
                "image_height_px": 200,
            },
            1: {
                "image_width_px": 360,
                "image_height_px": 240,
            },
            2: {
                "image_width_px": 450,
                "image_height_px": 300,
            },
        }
        return size_configs.get(size_index, size_configs[1])
    
    def load_gallery_images(self):
        """加载图库图片"""
        logging.info("开始加载图库图片...")
        images_dir = load_settings()["gallery_image_dir"]
        images_dir = images_dir.replace("\\", "/")  # 统一路径分隔符
        logging.info(f"图片目录: {images_dir}")
        logging.info(f"目录是否存在: {os.path.exists(images_dir)}")
        
        # 确保images目录存在
        if not os.path.exists(images_dir):
            os.makedirs(images_dir, exist_ok=True)
            logging.info(f"已创建images目录: {images_dir}")
            return
        
        # 列出目录中所有文件
        all_files = os.listdir(images_dir)
        logging.info(f"目录中实际存在的文件: {all_files}")
        
        # 查找1-10的图片
        for i in range(10):
            image_path = os.path.join(images_dir, f"photo{i + 1}.jpg").replace("\\", "/")
            logging.info(f"检查图片 {i+1}: {image_path}, 存在: {os.path.exists(image_path)}")
            if os.path.exists(image_path):
                pixmap = QPixmap(image_path)
                if not pixmap.isNull():
                    # 缩放图片以适应图库格子（120x120）
                    scaled_pixmap = pixmap.scaled(
                        110, 110,
                        aspectRatioMode=Qt.KeepAspectRatio,
                        transformMode=Qt.SmoothTransformation
                    )
                    self.main_window.gallery_items[i].setPixmap(scaled_pixmap)
                    self.main_window.gallery_items[i].setText("")
                    logging.info(f"加载图片成功: {image_path}")
                else:
                    self.main_window.gallery_items[i].setText(f"图片{i + 1}\n(加载失败)")
                    logging.info(f"图片加载失败: {image_path}")
            else:
                self.main_window.gallery_items[i].setText(f"图片{i + 1}\n(不存在)")
                logging.info(f"图片不存在: {image_path}")
        logging.info("图库图片加载完成")
    
    def on_gallery_item_clicked(self, index):
        """图库项目点击事件"""
        logging.info(f"=== on_gallery_item_clicked 被调用，index={index} ===")
        
        try:
            # 先恢复上一个选中图片的原始状态
            if self.current_gallery_item != -1 and self.current_gallery_item != index:
                prev_index = self.current_gallery_item
                original_dir = load_settings()["gallery_image_dir"]
                original_path = os.path.join(original_dir, f"photo{prev_index + 1}.jpg").replace("\\", "/")
                if os.path.exists(original_path):
                    original_pixmap = QPixmap(original_path)
                    if not original_pixmap.isNull():
                        scaled_pixmap = original_pixmap.scaled(
                            110, 110,
                            aspectRatioMode=Qt.KeepAspectRatio,
                            transformMode=Qt.SmoothTransformation
                        )
                        self.main_window.gallery_items[prev_index].setPixmap(scaled_pixmap)
                        self.main_window.gallery_items[prev_index].setText("")
                        logging.info(f"已恢复图片{prev_index + 1}的原始状态")
            
            self.current_gallery_item = index
            self.calculate_gallery_cost(index)
            
            # 显示反二值化后的图片
            result_dir = load_settings()["gallery_result_dir"]
            result_dir = result_dir.replace("\\", "/")
            result_image_path = os.path.join(result_dir, f"photo{index + 1}_result.jpg").replace("\\", "/")
            
            logging.info(f"结果图片路径: {result_image_path}")
            logging.info(f"结果图片是否存在: {os.path.exists(result_image_path)}")
            
            if os.path.exists(result_image_path):
                from PIL import Image
                img = Image.open(result_image_path)
                img = img.point(lambda x: 255 - x)
                img_rgb = img.convert("RGB")
                img_data = img_rgb.tobytes()
                from PyQt5.QtGui import QImage
                qimage = QImage(img_data, img.width, img.height, img.width * 3, QImage.Format_RGB888)
                pixmap = QPixmap.fromImage(qimage)
                
                if not pixmap.isNull():
                    scaled_pixmap = pixmap.scaled(
                        110, 110,
                        aspectRatioMode=Qt.KeepAspectRatio,
                        transformMode=Qt.SmoothTransformation
                    )
                    self.main_window.gallery_items[index].setPixmap(scaled_pixmap)
                    self.main_window.gallery_items[index].setText("")
                    logging.info(f"显示反二值化图片成功: {result_image_path}")
                else:
                    logging.info(f"图片加载失败: {result_image_path}")
            else:
                logging.info(f"结果图片不存在: {result_image_path}")
        except Exception as e:
            logging.error(f"on_gallery_item_clicked发生异常: {e}")
            import traceback
            traceback.print_exc()
    
    def on_gallery_size_changed(self):
        """图库大小选择变化事件"""
        if self.current_gallery_item != -1:
            self.calculate_gallery_cost(self.current_gallery_item)
    
    def calculate_gallery_cost(self, index):
        """计算图库项目成本"""
        size_index = self.main_window.gallery_size_combo.currentIndex()
        size_multiplier = [1, 2, 3]  # Small, Medium, Large
        
        base_material = index + 1
        base_cost = (index + 1) * 2.5
        
        material = f"{base_material * size_multiplier[size_index]}ml"
        cost = base_cost * size_multiplier[size_index]
        
        self.main_window.gallery_material_label.setText(f"🎨 耗材: {material}")
        self.main_window.gallery_cost_label.setText(f"💰 预计费用: ¥{cost:.2f}")
    
    def get_current_number(self):
        """获取当前编号"""
        number_file = BASE_DIR / "image_number.txt"
        if number_file.exists():
            return int(number_file.read_text(encoding="utf-8").strip())
        return 1
    
    def send_latest_gcode(self):
        """发送最新编号的GCode到串口"""
        logging.info("确定绘画按钮被点击")
         
        try:
            if self.send_thread is not None and self.send_thread.isRunning():
                QMessageBox.information(self.main_window, "提示", "GCode正在发送中，请等待完成")
                return

            # 检查串口是否连接
            if not hasattr(self.main_window, 'serial_port') or not self.main_window.serial_port or not self.main_window.serial_port.isOpen():
                logging.info("串口未连接")
                QMessageBox.warning(self.main_window, "提示", "请先连接串口")
                return
            
            # 检查下位机状态
            logging.info("检查下位机状态...")
            can_paint = self.check_device_status()
            if not can_paint:
                return
            
            # 获取挤出机基础倍率
            extrusion_factor = self.get_extrusion_factor()
            if extrusion_factor is None:
                return
            
            # 获取当前编号
            current_number = self.get_current_number()
            logging.info(f"当前编号: {current_number}")
            
            # 读取对应的GCode文件
            gcode_dir = load_settings()["gcode_output_dir"]
            gcode_dir = gcode_dir.replace("\\", "/")
            gcode_file = os.path.join(gcode_dir, f"create_gcode{current_number}.txt").replace("\\", "/")
            logging.info(f"GCode文件路径: {gcode_file}")
            logging.info(f"GCode文件是否存在: {os.path.exists(gcode_file)}")
            
            if not os.path.exists(gcode_file):
                logging.info(f"GCode文件不存在: {gcode_file}")
                QMessageBox.warning(self.main_window, "提示", f"GCode文件不存在: {gcode_file}")
                return
            
            # 读取GCode内容
            with open(gcode_file, 'r', encoding='utf-8') as f:
                gcode_content = f.read()
            
            # 根据挤出机倍率调整E值
            if extrusion_factor != 1.0:
                gcode_content = self.adjust_e_values(gcode_content, extrusion_factor)
                logging.info(f"已根据挤出机倍率 {extrusion_factor} 调整E值")
            
            logging.info(f"GCode内容长度: {len(gcode_content)} 字符")
            self.update_estimate_display(gcode_content=gcode_content)
            
            # 发送开始绘画命令
            start_cmd = "G1001 U1 M0\r\n"
            settings = load_settings()
            reset_lift_cmd = f"G0 Z{settings['z_up']:.3f} F1500"
            reset_ready_cmd = "G1002"
            reset_drop_cmd = f"G1 Z{settings['z_down']:.3f} F1500"
            self.update_gcode_monitor(
                gcode_file,
                gcode_content,
                start_cmd=start_cmd,
                status="准备发送",
                reset_lift_cmd=reset_lift_cmd,
                reset_ready_cmd=reset_ready_cmd,
                reset_drop_cmd=reset_drop_cmd,
            )

            end_cmd = "G1001 U1 M1\r\n"
            self.send_thread = SerialSendThread(
                self.main_window.serial_port,
                gcode_content,
                start_cmd,
                end_cmd,
                ok_timeout=30.0,
                reset_lift_cmd=reset_lift_cmd,
                reset_ready_cmd=reset_ready_cmd,
                reset_drop_cmd=reset_drop_cmd,
            )
            self.send_thread.monitor.connect(self.append_serial_monitor)
            self.send_thread.status.connect(self.update_status_from_serial_text)
            self.send_thread.completed.connect(self.on_serial_send_completed)
            self.main_window.btn_generate.setEnabled(False)
            self.append_serial_monitor("开始逐行发送GCode，每行等待下位机返回ok后再发送下一行。")
            self.send_thread.start()
                 
        except Exception as e:
            logging.error(f"发送GCode时出错: {e}")
            import traceback
            traceback.print_exc()
            QMessageBox.warning(self.main_window, "错误", f"发送GCode失败: {str(e)}")
    
    def get_extrusion_factor(self):
        """获取挤出机基础倍率"""
        logging.info("获取挤出机基础倍率...")
        
        try:
            # 发送查询倍率命令
            query_cmd = "G1001 U2 M0\r\n"  # 假设的查询命令，需要根据实际协议调整
            logging.info(f"发送查询倍率命令: {query_cmd.strip()}")
            self.main_window.serial_port.write(query_cmd.encode('utf-8'))
            
            # 等待回应
            response = b""
            start_time = time.time()
            timeout = 5  # 5秒超时
            
            while time.time() - start_time < timeout:
                if self.main_window.serial_port.in_waiting > 0:
                    response += self.main_window.serial_port.read(self.main_window.serial_port.in_waiting)
                    response_str = response.decode('utf-8', errors='ignore')
                    logging.info(f"收到倍率数据: {response_str.strip()}")
                    self.update_status_from_serial_text(response_str)
                    
                    # 解析倍率数据
                    # 假设回应格式为 "G1001 U2 M0 F1.0"，其中 F 后面的数值是倍率
                    if "G1001 U2 M0" in response_str:
                        # 提取倍率值
                        import re
                        match = re.search(r'F([0-9.]+)', response_str)
                        if match:
                            factor = float(match.group(1))
                            logging.info(f"获取到挤出机倍率: {factor}")
                            return factor
                time.sleep(0.1)
            
            # 超时未收到回应，使用默认值
            logging.info("获取倍率超时，使用默认值 1.0")
            return 1.0
            
        except Exception as e:
            logging.error(f"获取挤出机倍率时出错: {e}")
            # 出错时使用默认值
            return 1.0
    
    def adjust_e_values(self, gcode_content, factor):
        """根据倍率调整G代码中的E值"""
        lines = gcode_content.split('\n')
        adjusted_lines = []
        
        for line in lines:
            line = line.strip()
            if line and line.startswith('G1') and 'E' in line:
                # 提取E值并调整
                import re
                match = re.search(r'E([-+]?\d*\.?\d+)', line)
                if match:
                    e_value = float(match.group(1))
                    adjusted_e = e_value * factor
                    # 替换E值
                    adjusted_line = re.sub(r'E([-+]?\d*\.?\d+)', f'E{adjusted_e:.6f}', line)
                    adjusted_lines.append(adjusted_line)
                else:
                    adjusted_lines.append(line)
            else:
                adjusted_lines.append(line)
        
        return '\n'.join(adjusted_lines)
    
    def check_device_status(self):
        """检查下位机状态"""
        logging.info("开始检查下位机状态...")
        
        try:
            # 清空缓冲区
            if self.main_window.serial_port.in_waiting > 0:
                buffer_data = self.main_window.serial_port.read(self.main_window.serial_port.in_waiting)
                buffer_text = buffer_data.decode('utf-8', errors='ignore')
                logging.info(f"清空缓冲区数据: {buffer_text.strip()}")
                self.update_status_from_serial_text(buffer_text)
            
            # 等待下位机发送状态
            logging.info("等待下位机发送状态...")
            response = b""
            start_time = time.time()
            timeout = 10  # 增加超时时间到10秒
            
            while time.time() - start_time < timeout:
                if self.main_window.serial_port.in_waiting > 0:
                    response += self.main_window.serial_port.read(self.main_window.serial_port.in_waiting)
                    status_str = response.decode('utf-8', errors='ignore')
                    logging.info(f"收到状态数据: {status_str.strip()}")
                    self.update_status_from_serial_text(status_str)
                    
                    # 检查状态是否允许绘画
                    # 适配具体的下位机协议格式
                    if "G1001 L1 S2" in status_str:
                        logging.info("下位机状态就绪，可以开始绘画")
                        return True
                    elif "G1001 L1 S0" in status_str:
                        logging.info("下位机状态：平台初始化中")
                        QMessageBox.warning(self.main_window, "提示", "下位机正在平台初始化，请稍等片刻再试")
                        return False
                    elif "G1001 L1 S1" in status_str:
                        logging.info("下位机状态：温度初始化中")
                        QMessageBox.warning(self.main_window, "提示", "下位机正在温度初始化，请稍等片刻再试")
                        return False
                time.sleep(0.1)
            
            # 超时未收到状态
            logging.info("等待超时，未收到下位机状态")
            QMessageBox.warning(self.main_window, "提示", "未收到下位机状态，请检查设备连接")
            return False
            
        except Exception as e:
            logging.error(f"检查下位机状态时出错: {e}")
            QMessageBox.warning(self.main_window, "错误", f"检查设备状态失败: {str(e)}")
            return False
    
    def on_confirm(self):
        """图库确定按钮点击事件"""
        logging.info("图库确定按钮被点击")
        logging.info(f"当前选择的图片索引: {self.current_gallery_item}")
        
        try:
            # 检查是否选择了图片
            if self.current_gallery_item == -1:
                logging.info("请先选择一张图片")
                QMessageBox.warning(self.main_window, "提示", "请先选择一张图片")
                return
            
            # 读取对应的GCode文件
            gcode_dir = load_settings()["gcode_output_dir"]
            gcode_dir = gcode_dir.replace("\\", "/")
            gcode_file = os.path.join(gcode_dir, f"photo{self.current_gallery_item + 1}_output.txt").replace("\\", "/")
            logging.info(f"GCode文件路径: {gcode_file}")
            logging.info(f"GCode文件是否存在: {os.path.exists(gcode_file)}")
            
            if not os.path.exists(gcode_file):
                logging.info(f"GCode文件不存在: {gcode_file}")
                QMessageBox.warning(self.main_window, "提示", f"GCode文件不存在: {gcode_file}")
                return
            
            # 读取GCode内容
            with open(gcode_file, 'r') as f:
                gcode_content = f.read()
            
            logging.info(f"读取GCode文件: {gcode_file}")
            logging.info(f"GCode内容长度: {len(gcode_content)} 字符")
            
            # 检查串口是否连接
            if hasattr(self.main_window, 'serial_port') and self.main_window.serial_port and self.main_window.serial_port.isOpen():
                try:
                    # 发送GCode到串口
                    self.main_window.serial_port.write(gcode_content.encode('utf-8'))
                    logging.info("GCode已发送到串口")
                    QMessageBox.information(self.main_window, "成功", "GCode已发送到串口设备")
                except Exception as e:
                    logging.error(f"发送GCode到串口失败: {e}")
                    QMessageBox.warning(self.main_window, "错误", f"发送GCode到串口失败: {e}")
            else:
                logging.info("串口未连接，请先连接串口")
                QMessageBox.warning(self.main_window, "提示", "串口未连接，请先连接串口")
        except Exception as e:
            logging.error(f"on_confirm方法发生异常: {e}")
            import traceback
            traceback.print_exc()
    
    def show_login_dialog(self):
        """显示管理员登录对话框"""
        dialog = QDialog(self.main_window)
        dialog.setWindowTitle("运营数据")
        dialog.resize(350, 200)
        dialog.setStyleSheet("""
            QDialog {
                background-color: white;
                border-radius: 10px;
            }
            QLabel {
                color: #495057;
                font-weight: 500;
            }
            QLineEdit {
                border: 1px solid #dee2e6;
                border-radius: 6px;
                padding: 8px 12px;
                background-color: white;
                font-size: 9pt;
            }
            QLineEdit:focus {
                border: 2px solid #80bdff;
            }
            QPushButton {
                background-color: #6c757d;
                border: none;
                border-radius: 6px;
                color: white;
                padding: 8px 16px;
                font-weight: 500;
                min-width: 80px;
            }
            QPushButton:hover {
                background-color: #5a6268;
            }
            QPushButton:pressed {
                background-color: #545b62;
            }
        """)
        
        layout = QVBoxLayout()
        layout.setContentsMargins(20, 20, 20, 20)
        layout.setSpacing(15)
        
        # 账号
        account_row = QHBoxLayout()
        account_label = QLabel("账号:")
        account_label.setFixedWidth(60)
        self.account_input = QLineEdit()
        self.account_input.setPlaceholderText("请输入账号")
        account_row.addWidget(account_label)
        account_row.addWidget(self.account_input)
        layout.addLayout(account_row)
        
        # 密码
        password_row = QHBoxLayout()
        password_label = QLabel("密码:")
        password_label.setFixedWidth(60)
        self.password_input = QLineEdit()
        self.password_input.setEchoMode(QLineEdit.Password)
        self.password_input.setPlaceholderText("请输入密码")
        password_row.addWidget(password_label)
        password_row.addWidget(self.password_input)
        layout.addLayout(password_row)
        
        # 按钮
        button_row = QHBoxLayout()
        button_row.addStretch()
        
        btn_ok = QPushButton("确定")
        btn_ok.setFixedWidth(80)
        btn_ok.clicked.connect(lambda: self.check_login(dialog))
        
        btn_cancel = QPushButton("取消")
        btn_cancel.setFixedWidth(80)
        btn_cancel.clicked.connect(dialog.reject)
        
        button_row.addWidget(btn_ok)
        button_row.addWidget(btn_cancel)
        layout.addLayout(button_row)
        
        dialog.setLayout(layout)
        
        return dialog.exec_() == QDialog.Accepted
    
    def check_login(self, dialog):
        """检查登录凭证"""
        account = self.account_input.text()
        password = self.password_input.text()
        
        if account == "admin" and password == "admin":
            dialog.accept()
        else:
            QMessageBox.warning(self.main_window, "登录失败", "账号或密码错误")
    
    def update_admin_stats(self):
        """更新管理员统计数据"""
        # 这里可以添加实际的统计数据逻辑
        stats = {
            "total_usage": 123,
            "image_generated": 45,
            "total_sales": 678.90,
            "total_items": 89,
            "total_cost": 345.67,
            "profit": 333.23
        }
        
        self.main_window.label_draw_count.setText(f"🎨 画图次数: {stats['total_usage']}")
        self.main_window.label_generate_count.setText(f"🖼️ 生成图次数: {stats['image_generated']}")
        self.main_window.label_sales_amount.setText(f"💰 共售卖金额: ¥{stats['total_sales']:.2f}")
        self.main_window.label_sales_count.setText(f"📦 售卖个数: {stats['total_items']}")
        self.main_window.label_cost.setText(f"💸 成本: ¥{stats['total_cost']:.2f}")
        self.main_window.label_profit.setText(f"📈 盈利: ¥{stats['profit']:.2f}")
    
    def update_admin_chart(self):
        """更新管理员图表"""
        try:
            # 模拟销售数据
            dates = ['1月', '2月', '3月', '4月', '5月', '6月']
            sales = [120, 190, 150, 230, 290, 320]
            
            # 清空之前的图表
            if hasattr(self.main_window, 'chart_placeholder'):
                # 隐藏占位符
                self.main_window.chart_placeholder.hide()
                
                # 获取图表布局
                chart_group = self.main_window.chart_placeholder.parent()
                chart_layout = chart_group.layout()
                
                # 清空布局
                for i in reversed(range(chart_layout.count())):
                    widget = chart_layout.itemAt(i).widget()
                    if widget and widget != self.main_window.chart_placeholder:
                        widget.deleteLater()
                
                # 创建新的图表
                fig, ax = plt.subplots(figsize=(6, 4))
                ax.plot(dates, sales, marker='o', color='#007bff', linewidth=2)
                ax.set_title('销售趋势', fontsize=12)
                ax.set_xlabel('月份')
                ax.set_ylabel('销售额 (¥)')
                ax.grid(True, linestyle='--', alpha=0.7)
                
                # 创建画布并添加到布局
                canvas = FigureCanvas(fig)
                chart_layout.addWidget(canvas)
                
                # 调整布局
                chart_group.adjustSize()
            
        except ImportError:
            # 如果没有安装matplotlib，显示提示
            if hasattr(self.main_window, 'chart_placeholder'):
                self.main_window.chart_placeholder.setText("📊 matplotlib未安装，无法显示图表")
                self.main_window.chart_placeholder.show()
    
    def refresh_ports(self):
        """刷新串口列表"""
        print("刷新串口列表")
        # 清空现有列表
        self.main_window.port_combo.clear()
        
        if not HAS_SERIAL:
            self.main_window.port_combo.addItem("未安装 pyserial")
            return
        
        try:
            # 列出所有可用串口
            ports = serial.tools.list_ports.comports()
            if not ports:
                self.main_window.port_combo.addItem("无可用串口")
                return
            
            for port in ports:
                port_info = f"{port.device} - {port.description}"
                self.main_window.port_combo.addItem(port_info)
            
            print(f"找到 {len(ports)} 个串口")
        except Exception as e:
            print(f"刷新串口列表失败: {e}")
            self.main_window.port_combo.addItem("检测失败")
    
    def connect_port(self):
        """连接串口并执行握手协议"""
        print("连接串口")
        
        if not HAS_SERIAL:
            QMessageBox.warning(self.main_window, "错误", "未安装 pyserial 库")
            return
        
        # 获取选中的串口
        selected_text = self.main_window.port_combo.currentText()
        if not selected_text or "未安装" in selected_text or "无可用" in selected_text or "检测失败" in selected_text:
            QMessageBox.warning(self.main_window, "错误", "请先选择有效的串口")
            return
        
        # 提取串口设备名
        port_device = selected_text.split(" - ")[0]
        
        try:
            # 关闭已存在的串口
            if hasattr(self.main_window, 'serial_port') and self.main_window.serial_port:
                try:
                    self.main_window.serial_port.close()
                except:
                    pass
            
            # 打开新串口
            self.main_window.serial_port = serial.Serial(
                port=port_device,
                baudrate=115200,
                timeout=3  # 增加超时时间
            )
            
            if not self.main_window.serial_port.isOpen():
                raise Exception("串口未打开")
            
            print(f"成功打开串口: {port_device}")
            print("开始执行握手协议...")
            self.set_status_text("⏳ 状态：正在连接下位机")
            
            # 发送握手信号
            handshake_cmd = "G1001 U0 H0\r\n"
            self.main_window.serial_port.write(handshake_cmd.encode('utf-8'))
            print(f"发送握手信号: {handshake_cmd.strip()}")
            
            # 等待回应
            response = b""
            start_time = time.time()
            timeout = 5  # 5秒超时
            
            while time.time() - start_time < timeout:
                if self.main_window.serial_port.in_waiting > 0:
                    response += self.main_window.serial_port.read(self.main_window.serial_port.in_waiting)
                    if b"G1001 L0 H0" in response:
                        print("收到握手回应: G1001 L0 H0")
                        self.update_status_from_serial_text(response.decode("utf-8", errors="ignore"))
                        QMessageBox.information(self.main_window, "成功", f"串口连接成功！\n端口: {port_device}\n握手协议验证通过")
                        return
                time.sleep(0.1)
            
            # 超时未收到回应
            print("握手超时，未收到回应")
            self.main_window.serial_port.close()
            self.set_status_text("❌ 状态：下位机连接失败")
            QMessageBox.warning(self.main_window, "错误", f"连接失败: 握手超时，未收到下位机回应")
                
        except Exception as e:
            print(f"连接串口失败: {e}")
            self.set_status_text("❌ 状态：串口连接失败")
            if hasattr(self.main_window, 'serial_port') and self.main_window.serial_port:
                try:
                    self.main_window.serial_port.close()
                except:
                    pass
            QMessageBox.warning(self.main_window, "错误", f"连接串口失败: {str(e)}")
