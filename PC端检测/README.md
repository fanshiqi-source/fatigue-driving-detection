# PC端疲劳检测程序

本目录包含PC端疲劳检测程序的运行依赖文件。

## 文件说明

| 文件 | 说明 |
|------|------|
| `best.pt` | YOLOv5训练好的疲劳检测模型权重（13.8MB） |
| `simhei.ttf` | 中文字体文件，用于OpenCV绘制中文文字 |
| `fatigue_detection.py` | PC端疲劳检测主程序（**需自行放置**） |

## 运行依赖

1. **Python环境**：Python 3.8+
2. **YOLOv5框架**：需要将 [yolov5-7.0](https://github.com/ultralytics/yolov5/tree/v7.0) 克隆到本目录的上级目录（即与 `STM32工程`、`微信小程序` 同级）
3. **Python依赖包**：
   ```
   pip install torch torchvision opencv-python pillow numpy
   ```

## 目录结构要求

```
fatigue-driving-detection/
├── PC端检测/
│   ├── best.pt              # 模型权重
│   ├── simhei.ttf           # 中文字体
│   └── fatigue_detection.py  # 检测程序（需自行放置）
├── yolov5-7.0/               # YOLOv5框架（需自行克隆）
├── STM32工程/
└── 微信小程序/
```

## 运行方式

```bash
cd PC端检测
python fatigue_detection.py
```

程序启动后会：
1. 加载YOLOv5模型和 `best.pt` 权重
2. 开启摄像头进行实时疲劳检测
3. 启动TCP服务器（端口6666）等待STM32连接
4. 连接巴法云，将检测结果同步到微信小程序
