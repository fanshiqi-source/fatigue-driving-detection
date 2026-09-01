import cv2
import numpy as np
import torch
import time
import signal
from datetime import datetime
import os
import socket
import threading
from PIL import Image, ImageDraw, ImageFont


# --------------------------
# 巴法云通信模块（优化实时性）
# --------------------------
class BafaCloud:
    def __init__(self, uid, topic, host="bemfa.com", port=8344):
        self.uid = uid
        self.topic = topic
        self.host = host
        self.port = port
        self.socket = None
        self.connected = False
        self.lock = threading.Lock()
        self.last_heartbeat_time = 0
        self.HEARTBEAT_INTERVAL = 30  # 缩短心跳间隔至30秒
        self.LAST_MSG = None  # 仅用于记录，不做去重判断

    def _connect(self):
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket.settimeout(5)  # 缩短连接超时
            self.socket.connect((self.host, self.port))
            self.connected = True
            print(f"已连接到巴法云服务器 {self.host}:{self.port}")

            subscribe_cmd = f"cmd=1&uid={self.uid}&topic={self.topic}\r\n"
            self.socket.sendall(subscribe_cmd.encode('utf-8'))
            print(f"已发送订阅指令: {subscribe_cmd.strip()}")

            response = self.socket.recv(1024).decode('utf-8').strip()
            if "cmd=1&res=1" in response:
                print("巴法云主题订阅成功")
                self.last_heartbeat_time = time.time()
                return True
            else:
                print(f"巴法云订阅失败，响应: {response}")
                self._disconnect()
                return False

        except Exception as e:
            print(f"巴法云连接失败: {str(e)}")
            self._disconnect()
            return False

    def _disconnect(self):
        with self.lock:
            if self.socket:
                try:
                    self.socket.close()
                except Exception as e:
                    print(f"巴法云断开连接错误: {str(e)}")
                self.socket = None
            self.connected = False

    def start(self):
        self.connect_thread = threading.Thread(target=self._connection_worker, daemon=True)
        self.connect_thread.start()
        print(f"巴法云模块初始化，准备连接到 {self.host}:{self.port}")

    def _connection_worker(self):
        """优化连接维护，缩短检测间隔"""
        while True:
            if not self.connected:
                if not self._connect():
                    time.sleep(2)  # 重连间隔从5秒缩短到2秒
            else:
                current_time = time.time()
                if current_time - self.last_heartbeat_time > self.HEARTBEAT_INTERVAL:
                    self._send_heartbeat()
                time.sleep(0.5)  # 状态检查间隔缩短到0.5秒

    def _send_heartbeat(self):
        try:
            with self.lock:
                if self.socket and self.connected:
                    self.socket.sendall("\r\n".encode('utf-8'))
                    self.last_heartbeat_time = time.time()
        except Exception as e:
            print(f"心跳发送失败: {str(e)}")
            self._disconnect()

    def publish(self, message):
        """取消消息去重，确保实时发送"""
        with self.lock:
            if not self.connected or not self.socket:
                return False, "未连接到巴法云"

            try:
                publish_cmd = f"cmd=2&uid={self.uid}&topic={self.topic}&msg={message}\r\n"
                self.socket.sendall(publish_cmd.encode('utf-8'))

                response = self.socket.recv(1024).decode('utf-8').strip()
                if "cmd=2&res=1" in response:
                    self.last_heartbeat_time = time.time()
                    self.LAST_MSG = message  # 仅记录，不用于去重判断
                    return True, f"发布成功: {message}"
                else:
                    return False, f"发布失败，响应: {response}"

            except Exception as e:
                print(f"消息发布错误: {str(e)}")
                self._disconnect()
                return False, f"发布错误: {str(e)}"

    def is_connected(self):
        return self.connected


# --------------------------
# 网络通信模块（提升接收实时性）
# --------------------------
def get_local_ip():
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.connect(("8.8.8.8", 80))
            return s.getsockname()[0]
    except Exception:
        return "0.0.0.0"


class SocketServer:
    def __init__(self, host, port, bafa_cloud=None):
        self.host = host
        self.port = port
        self.server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.SERVER_DOWN_CMD = "SERVER_DOWN\n"
        self.TIME_CMD_PREFIX = ""  # 时间指令前缀
        self.lock = threading.Lock()
        self.bafa_cloud = bafa_cloud

        try:
            self.server_socket.bind((host, port))
            self.server_socket.listen(1)
            print(f"服务器启动，监听 {host}:{port}")
        except Exception as e:
            print(f"服务器绑定失败: {e}")
            raise

        self.client_socket = None
        self.client_addr = None
        self.is_running = True
        self.connect_thread = threading.Thread(target=self._background_listen, daemon=True)
        self.connect_thread.start()
        self.receive_thread = None

    def _background_listen(self):
        while self.is_running:
            with self.lock:
                has_client = self.client_socket is not None

            if not has_client:
                try:
                    self.server_socket.settimeout(0.5)  # 缩短连接超时
                    client_sock, addr = self.server_socket.accept()
                    with self.lock:
                        self.client_socket = client_sock
                        self.client_addr = addr
                    print(f"单片机 {addr} 已连接")
                    time.sleep(1)
                    # 发送当前时间给刚连接的单片机
                    self._send_current_time()

                    self._start_receive_thread()
                except socket.timeout:
                    continue
                except Exception as e:
                    if self.is_running:
                        print(f"连接错误: {e}")
                    continue
            threading.Event().wait(0.2)  # 缩短等待间隔

    def _send_current_time(self):
        """获取当前时间并发送给单片机"""
        if not self.client_socket:
            return False

        try:
            # 获取当前时间，格式为：年月日时分秒（例如：20230806153045）
            current_time = datetime.now().strftime("%Y%m%d%H%M%S")
            # 构建时间指令，方便单片机识别
            time_command = f"{self.TIME_CMD_PREFIX}{current_time}\n"
            self.client_socket.sendall(time_command.encode('utf-8'))
            print(f"已向单片机发送当前时间: {time_command.strip()}")
            return True
        except Exception as e:
            print(f"发送时间失败: {e}")
            self.close_client()
            return False

    def _start_receive_thread(self):
        if self.receive_thread and self.receive_thread.is_alive():
            return

        self.receive_thread = threading.Thread(target=self._receive_messages, daemon=True)
        self.receive_thread.start()
        print("已启动单片机消息接收线程")

    def _normalize_data_format(self, raw_data):
        """标准化为#x#y#z#temp格式（x/y/z为0/1，temp为温度值）"""
        # 1. 清洗原始数据：保留#，去除首尾空白和换行符
        cleaned = raw_data.strip().replace('\r', '').replace('\n', '')

        # 2. 按#分割数据，得到各字段（x, y, z, temp）
        parts = cleaned.split('#')  # 例如 "1#1#1#25" 分割后为 ["", "1", "1", "1", "25"]（注意首个可能为空）

        # 3. 处理前3个状态位（x, y, z）：确保为0或1，不足则补0
        status = []
        for i in range(1, 4):  # 从索引1开始（跳过分割后可能的空首元素）
            if i < len(parts):
                # 提取字段并清洗（去除空白，只保留0/1）
                part = parts[i].strip()
                status.append(part if part in ["0", "1"] else "0")
            else:
                # 字段不存在时补0
                status.append("0")

        # 4. 处理温度字段：保留原始值（若不存在则留空）
        temp = parts[4].strip() if len(parts) >= 5 else ""  # 索引4对应温度（因首元素可能为空）

        # 5. 组合为标准化格式：#x#y#z#temp
        return f"#{status[0]}#{status[1]}#{status[2]}#{temp}"

    def _receive_messages(self):
        """优化接收逻辑，降低超时，实时转发"""
        while self.is_running:
            with self.lock:
                client_sock = self.client_socket

            if not client_sock:
                break

            try:
                client_sock.settimeout(0.3)  # 接收超时缩短到0.5秒
                data = client_sock.recv(1024).decode('utf-8')
                if data:
                    print(f"收到单片机原始消息: {repr(data)}")
                    normalized_data = self._normalize_data_format(data)
                    print(f"标准化后的数据: {normalized_data}")

                    # 实时转发，连接异常时主动重连
                    if self.bafa_cloud:
                        if not self.bafa_cloud.is_connected():
                            print("巴法云未连接，尝试立即重连...")
                            self.bafa_cloud._connect()  # 主动触发重连

                        if self.bafa_cloud.is_connected():
                            success, msg = self.bafa_cloud.publish(normalized_data)
                            print(f"转发到巴法云: {msg}")
                        else:
                            print("重连失败，无法转发消息")
                    else:
                        print("巴法云实例未初始化")
            except socket.timeout:
                continue  # 快速循环，不阻塞
            except Exception as e:
                print(f"接收消息错误: {e}")
                self.close_client()
                break

        print("单片机消息接收线程已退出")

    def send_data(self, data):
        with self.lock:
            client_sock = self.client_socket

        if client_sock:
            try:
                client_sock.sendall(data.encode('utf-8'))
                return True
            except Exception as e:
                print(f"发送失败: {e}")
                self.close_client()
        return False

    def close_client(self):
        with self.lock:
            if self.client_socket:
                try:
                    self.client_socket.sendall(self.SERVER_DOWN_CMD.encode('utf-8'))
                except Exception as e:
                    print(f"发送下线通知失败: {e}")
                try:
                    self.client_socket.close()
                except Exception as e:
                    print(f"关闭客户端错误: {e}")
                self.client_socket = None
                self.client_addr = None

    def close_server(self):
        self.is_running = False
        self.close_client()
        try:
            if self.server_socket:
                self.server_socket.close()
        except Exception as e:
            print(f"关闭服务器错误: {e}")


# --------------------------
# 疲劳检测核心类
# --------------------------
class FatigueMonitor:
    def __init__(self):
        # 模型设置
        self.model_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "best.pt")
        self.source = 0  # 摄像头编号
        self.yolov5_dir = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "yolov5-7.0")

        # 置信度阈值
        self.conf_threshold = 0.35
        self.iou_threshold = 0.45

        # 模型加载
        try:
            if os.path.exists(self.yolov5_dir):
                self.model = torch.hub.load(
                    self.yolov5_dir, 'custom', path=self.model_path, source='local', force_reload=True
                )
            else:
                self.model = torch.hub.load('ultralytics/yolov5', 'custom', path=self.model_path, force_reload=True)
            self.model.conf = self.conf_threshold
            self.model.iou = self.iou_threshold
            print(f"模型包含类别: {self.model.names}")
        except Exception as e:
            print(f"模型加载失败: {str(e)}")
            raise

        # 视频捕获
        self.cap = cv2.VideoCapture(self.source)
        if not self.cap.isOpened():
            raise IOError("无法打开视频源")

        # 连接状态跟踪
        self.last_connection_state = False
        self._reset_fatigue_state()

        # 阈值设置
        self.EYE_CLOSED_THRESHOLD = 40
        self.YAWNING_THRESHOLD = 10
        self.FATIGUE_ALERT_LEVEL = 55
        self.FATIGUE_DISPLAY_THRESHOLD = 5

        # 状态记录
        self.alert_active = False
        self.fatigue_events = []

        # 中文字体
        self.font_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "simhei.ttf")
        self.font = self._load_chinese_font()

        # 巴法云配置
        self.bafa_uid = "4ae22719b5fb48c2ad2de96371ac3386"
        self.bafa_topic = "car"
        self.bafa_cloud = BafaCloud(self.bafa_uid, self.bafa_topic)
        self.bafa_cloud.start()

        # 网络通信
        self.HOST = get_local_ip()
        self.PORT = 6666
        self.socket_server = SocketServer(self.HOST, self.PORT, bafa_cloud=self.bafa_cloud)
        self.FATIGUE_COMMAND = "FATIGUE_ALERT\n"

        # 注册信号处理
        self._register_signal_handlers()

    def _register_signal_handlers(self):
        def handle_exit(signum, frame):
            print(f"\n收到退出信号({signum})，正在关闭服务器...")
            self.cleanup_and_exit()

        for sig in [signal.SIGINT, signal.SIGTERM]:
            try:
                signal.signal(sig, handle_exit)
            except:
                pass

    def cleanup_and_exit(self):
        if self.bafa_cloud.is_connected():
            self.bafa_cloud.publish("#system:exit#")

        self.cap.release()
        cv2.destroyAllWindows()
        self.socket_server.close_server()
        print("程序已安全退出")
        exit(0)

    def _reset_fatigue_state(self):
        self.eye_closed_frames = 0
        self.yawning_frames = 0
        self.fatigue_level = 0
        self.fatigue_detected = False
        self.consecutive_fatigue_frames = 0
        self.alert_active = False

    def _load_chinese_font(self):
        try:
            if os.path.exists(self.font_path):
                return ImageFont.truetype(self.font_path, 20)
            else:
                system_fonts = ["simhei.ttf", "microsoftyahei.ttc", "simsun.ttc"]
                for font in system_fonts:
                    try:
                        return ImageFont.truetype(font, 20)
                    except:
                        continue
            print(f"警告: 未找到中文字体文件")
            return None
        except Exception as e:
            print(f"字体加载失败: {str(e)}")
            return None

    def cv2_add_chinese_text(self, img, text, position, font_size=20, color=(255, 255, 255)):
        if self.font is None:
            return cv2.putText(img, text, position, cv2.FONT_HERSHEY_SIMPLEX, font_size / 10, color, 2)

        img_pil = Image.fromarray(cv2.cvtColor(img, cv2.COLOR_BGR2RGB))
        draw = ImageDraw.Draw(img_pil)
        try:
            font = ImageFont.truetype(self.font_path, font_size)
        except:
            font = self.font
        draw.text(position, text, font=font, fill=color)
        return cv2.cvtColor(np.array(img_pil), cv2.COLOR_RGB2BGR)

    def update_fatigue_level(self, detections):
        current_eye_closed = False
        current_yawning = False
        detected_classes = []

        for *box, conf, cls in detections.xyxy[0]:
            cls_id = int(cls)
            cls_name = self.model.names[cls_id]
            detected_classes.append(f"{cls_name}: {conf:.2f}")

            if cls_name == 'closed_eye':
                current_eye_closed = True
            elif cls_name == 'open_mouth' and conf > 0.4:
                current_yawning = True

        print(f"检测到: {', '.join(detected_classes)}")

        if current_eye_closed:
            self.eye_closed_frames += 1
            print(f"检测到闭眼，累计帧数: {self.eye_closed_frames}")
        else:
            self.eye_closed_frames = max(0, self.eye_closed_frames - 3)

        if current_yawning:
            self.yawning_frames += 1
            print(f"检测到打哈欠，累计帧数: {self.yawning_frames}")
        else:
            self.yawning_frames = max(0, self.yawning_frames - 2)

        eye_factor = min(1.0, self.eye_closed_frames / self.EYE_CLOSED_THRESHOLD)
        yawn_factor = min(1.0, self.yawning_frames / self.YAWNING_THRESHOLD)
        self.fatigue_level = int((eye_factor * 55) + (yawn_factor * 55))
        print(f"当前疲劳等级: {self.fatigue_level}%")

        if self.fatigue_level >= self.FATIGUE_ALERT_LEVEL:
            self.consecutive_fatigue_frames += 1
            self.alert_active = self.consecutive_fatigue_frames >= self.FATIGUE_DISPLAY_THRESHOLD
            self.fatigue_detected = self.alert_active
            if self.alert_active:
                self.fatigue_events.append({
                    'time': datetime.now(),
                    'level': self.fatigue_level
                })
        else:
            self.consecutive_fatigue_frames = 0
            self.alert_active = False
            self.fatigue_detected = False

        return current_eye_closed, current_yawning

    def draw_visualization(self, img, has_connection):
        h, w, _ = img.shape

        if not has_connection:
            img = self.cv2_add_chinese_text(
                img, "等待MCU连接...",
                (w // 2 - 100, h // 2),
                24, (0, 0, 255)
            )
            img = self.cv2_add_chinese_text(
                img, f"服务器: {self.HOST}:{self.PORT}",
                (10, 400), 16, (255, 165, 0)
            )
            return img

        results = self.model(img)
        eye_closed, yawning = self.update_fatigue_level(results)

        for *box, conf, cls in results.xyxy[0]:
            x1, y1, x2, y2 = map(int, box)
            cls_name = self.model.names[int(cls)]
            color = (0, 255, 0) if cls_name == 'open_eye' else \
                (0, 0, 255) if cls_name == 'closed_eye' else \
                    (0, 255, 255) if cls_name == 'open_mouth' else \
                        (255, 0, 0)
            cv2.rectangle(img, (x1, y1), (x2, y2), color, 2)
            img = self.cv2_add_chinese_text(img, f"{cls_name}: {conf:.2f}", (x1, y1 - 30), 16, color)

        bar_x, bar_y = 10, h - 40
        cv2.rectangle(img, (bar_x, bar_y), (bar_x + 200, bar_y + 20), (200, 200, 200), -1)
        fill_length = int(200 * min(1.0, self.fatigue_level / 100))
        fill_color = (0, 255, 0) if self.fatigue_level < 30 else (0, 255, 255) if self.fatigue_level < 70 else (
            0, 0, 255)
        cv2.rectangle(img, (bar_x, bar_y), (bar_x + fill_length, bar_y + 20), fill_color, -1)

        img = self.cv2_add_chinese_text(img, f"疲劳等级: {self.fatigue_level}%", (bar_x + 210, bar_y + 5), 18,
                                        (255, 255, 255))

        if self.alert_active:
            img = self.cv2_add_chinese_text(img, "警告: 检测到疲劳驾驶!", (w - 300, 20), 22, (0, 0, 255))

            text = "疲劳驾驶"
            text_size = (len(text) * 40, 55)
            text_x, text_y = (w - text_size[0]) // 2, (h // 2) + 10

            overlay = img.copy()
            cv2.rectangle(overlay, (text_x - 10, text_y - text_size[1] - 10),
                          (text_x + text_size[0] + 10, text_y + 10), (255, 255, 255), -1)
            cv2.addWeighted(overlay, 0.5, img, 0.5, 0, img)

            img = self.cv2_add_chinese_text(img, text, (text_x, text_y), 50, (0, 0, 255))

            if int(time.time() * 2) % 2 == 0:
                cv2.rectangle(img, (0, 0), (w, h), (0, 0, 255), 5)

        with self.socket_server.lock:
            client_addr = self.socket_server.client_addr
        img = self.cv2_add_chinese_text(img, f"已连接: {client_addr[0]}", (10, 400), 16, (0, 255, 0))
        img = self.cv2_add_chinese_text(img, f"服务器: {self.HOST}:{self.PORT}", (10, 380), 16, (255, 165, 0))

        bafa_status = "已连接" if self.bafa_cloud.is_connected() else "未连接"
        img = self.cv2_add_chinese_text(img, f"巴法云状态: {bafa_status}", (10, 420), 16,
                                        (0, 255, 0) if bafa_status == "已连接" else (0, 0, 255))

        return img

    def run(self):
        print("疲劳驾驶监测系统启动中...")
        print("请做出闭眼和打哈欠动作测试")
        print("按 'q' 键退出")

        try:
            while self.cap.isOpened():
                ret, frame = self.cap.read()
                if not ret:
                    break
                frame = cv2.flip(frame, 1)

                with self.socket_server.lock:
                    has_connection = self.socket_server.client_socket is not None

                if has_connection and not self.last_connection_state:
                    print("检测到重新连接，重置疲劳状态")
                    self._reset_fatigue_state()

                self.last_connection_state = has_connection

                output_frame = self.draw_visualization(frame, has_connection)

                if has_connection and self.fatigue_detected:
                    if self.socket_server.send_data(self.FATIGUE_COMMAND):
                        print(f"发送疲劳指令到单片机: {self.FATIGUE_COMMAND.strip()}")

                cv2.imshow('疲劳驾驶监测系统', output_frame)
                if cv2.waitKey(1) == ord('q'):
                    break
        except Exception as e:
            print(f"运行出错: {str(e)}")
        finally:
            self.cleanup_and_exit()


if __name__ == "__main__":
    try:
        monitor = FatigueMonitor()
        monitor.run()
    except Exception as e:
        print(f"程序初始化出错: {str(e)}")
        exit(1)
