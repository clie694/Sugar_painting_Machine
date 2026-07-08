# Sugar_painting 糖画项目

糖画制作系统的上位机UI与图像处理模块。

## 项目结构

```
F:\Match\Project\Sugar_painting\Code\
├── ui.py                      # 主界面UI
├── ui_control.py              # 界面控制器
├── code_demo.py               # 图像生成与GCode转换脚本
├── ComfyUI_text_to_image.py   # ComfyUI API客户端
├── Image_Gcode.py             # 图像转GCode处理器
├── Main.py                    # 备用主程序入口
└── *.txt, *.png              # 运行时生成的文件
```

## 文件说明

### 1. ui.py

**功能**：主界面窗口，使用PyQt5构建

**主要内容**：
- `MainWindow` 类：主窗口，包含所有UI组件
- 左侧导航栏：文生图生成、图库选择、管理员模式
- 右侧信息面板：图片预览、参数设置、串口连接
- 底部日志框：显示操作日志

**关键组件**：
- `log_text`：日志显示区域
- `image_label`：图片预览区域
- `text_prompt`：文本描述输入框
- `size_combo`：尺寸选择下拉框

---

### 2. ui_control.py

**功能**：界面控制器，处理UI事件和业务逻辑

**主要内容**：

#### 日志系统
- `UILogHandler` 类：自定义日志处理器，将日志输出到UI的日志框
- `setup_logging()`：初始化日志系统

#### 生成线程
- `GenerateThread` 类：独立的图像生成线程，避免阻塞UI
  - `progress` 信号：生成进度更新
  - `finished` 信号：生成完成
  - `error` 信号：生成错误

#### Controller 类
- `__init__(main_window)`：初始化控制器
- `switch_page(index)`：页面切换
- `on_preview()`：预览按钮事件，加载反二值化预览图
- `generate_image()`：生成图片，支持重新生成确认
- `on_generate_progress(msg)`：生成进度回调
- `on_generate_finished(output, image_number)`：生成完成回调
- `on_generate_error(error_msg)`：生成错误回调
- `load_gallery_images()`：加载图库图片
- `on_gallery_item_clicked(index)`：图库项点击事件
- `on_gallery_size_changed(index)`：图库尺寸变更
- `send_latest_gcode()`：发送GCode到串口
- `connect_port()`：连接串口
- `refresh_ports()`：刷新串口列表

---

### 3. code_demo.py

**功能**：图像生成与GCode转换的独立脚本

**调用流程**：
```
code_demo.py [prompt] [width] [height]
```

**主要内容**：
- `get_next_number()`：获取下一个图片编号
- `main(prompt, width, height)`：主函数
  1. 从ComfyUI生成图片
  2. 将图片转换为GCode
  3. 保存到对应文件夹

**输出文件**：
- 图片：`F:\Match\Project\Sugar_painting\Code\Cus_images\create_image{编号}.png`
- GCode：`F:\Match\Project\Sugar_painting\Code\Cus_Gcode\create_gcode{编号}.txt`

---

### 4. ComfyUI_text_to_image.py

**功能**：ComfyUI API客户端，负责调用AI服务生成图片

**主要内容**：
- `ComfyUIClient` 类
  - `load_workflow()`：加载工作流JSON
  - `prepare_workflow(prompt, width, height)`：修改工作流参数
  - `submit_prompt(workflow)`：提交生成任务
  - `wait_for_result(prompt_id)`：等待生成完成
  - `download_image(image_url, filename)`：下载图片
  - `generate(prompt, width, height, image_number)`：一键生成

**配置**：
- `base_url`：ComfyUI服务器地址（默认：`http://127.0.0.1:8000/api`）
- `workflow_path`：工作流JSON路径

---

### 5. Image_Gcode.py

**功能**：将图像转换为GCode运动指令

**主要内容**：
- `ImageToGCode` 类

- `process_sugar_art_hybrid_logic(image_path)`：图像预处理
  - K-Means色彩量化
  - 高斯模糊
  - Canny边缘检测
  - 连通域过滤
  - 返回：边缘图、原始图像、反二值化图像

- `contours_to_paths_logic(edge_img)`：轮廓提取
- `douglas_peucker_gentle(points)`：道格拉斯-普克路径简化
- `simple_path_order(paths)`：路径排序优化
- `convert(image_path, save_path, image_number)`：转换为GCode
  - 生成物理坐标
  - 生成预览图（反二值化线条图）
  - 输出GCode文件

**参数**：
- `real_width_mm = 300.0`：实际宽度(mm)
- `real_height_mm = 150.0`：实际高度(mm)
- `feedrate = 1500`：进给速率
- `z_up = 125`：抬笔Z坐标
- `z_down = 130`：落笔Z坐标
- `pixel_to_mm = 0.5`：像素到毫米转换因子
- `margin = 10.0`：安全边界(mm)

---

### 6. Main.py

**功能**：备用主程序入口

---

## 数据流与调用关系

### 完整生成流程

```
用户点击"生成"
    ↓
ui.py (MainWindow)
    ↓ 点击事件
ui_control.py (Controller.generate_image)
    ↓
启动 GenerateThread 线程
    ↓
code_demo.py (subprocess.run)
    ↓
ComfyUI_text_to_image.py (ComfyUIClient.generate)
    ↓ AI生成图片
    ↓
Image_Gcode.py (ImageToGCode.convert)
    ↓ 图像处理 + GCode转换
    ├→ Cus_images/create_image{编号}.png
    ├→ Cus_Gcode/create_gcode{编号}.txt
    └→ preview/preview_create_image{编号}.png
    ↓
ui_control.py (on_generate_finished)
    ↓
ui.py (image_label 显示预览图)
```

### 预览流程

```
用户点击"预览"
    ↓
ui_control.py (Controller.on_preview)
    ↓
查找 preview/preview_create_image*.png
    ↓
显示二值化反二值化的线条预览图
```

### 绘画流程

```
用户点击"确定绘画"
    ↓
ui_control.py (Controller.send_latest_gcode)
    ↓
读取 Cus_Gcode/create_gcode{编号}.txt
    ↓
发送到串口设备
```

---

## 串口通信协议

### 协议概述

串口通信使用自定义指令格式，指令以 `\r\n` 结尾。协议包含连接握手、GCode发送、状态查询等功能。

### 指令格式

```
G1001 U{X} {命令码}{数据}\r\n
```

- `G1001`：固定协议头
- `U{X}`：设备/单元标识
- `{命令码}`：具体命令（H/M/L等）
- `{数据}`：命令参数

---

### 1. 连接握手协议

**功能**：上位机与下位机建立连接，验证通信正常

**上位机发送**：
```
G1001 U0 H0\r\n
```
- `H0`：握手命令

**下位机回应**：
```
G1001 L0 H0\r\n
```
- `L0`：确认标识

**代码位置**：`ui_control.py` - `Controller.connect_port()`

---

### 2. 开始绘画指令

**功能**：通知下位机开始接收GCode数据

**上位机发送**：
```
G1001 U1 M0\r\n
```
- `U1`：目标单元1
- `M0`：开始绘画模式

**代码位置**：`ui_control.py` - `Controller.send_latest_gcode()`

---

### 3. 结束绘画指令

**功能**：通知下位机绘画完成

**上位机发送**：
```
G1001 U1 M1\r\n
```
- `U1`：目标单元1
- `M1`：结束绘画模式

**代码位置**：`ui_control.py` - `Controller.send_latest_gcode()`

---

### 4. 状态查询

**功能**：查询下位机当前状态

**上位机发送**：
```
G1001 U1 S0\r\n
```
- `S0`：状态查询命令

**下位机回应**：返回当前状态信息

**代码位置**：`ui_control.py` - `Controller.check_device_status()`

---

### 5. 挤出机倍率查询

**功能**：获取挤出机的倍率参数

**上位机发送**：
```
G1001 U2 M0\r\n
```
- `U2`：挤出机单元
- `M0`：查询命令

**下位机回应**：返回倍率值

**代码位置**：`ui_control.py` - `Controller.get_extrusion_factor()`

---

### 完整绘画流程时序

```
上位机                    下位机
   |                         |
   |---- G1001 U0 H0 ------>|  连接握手
   |<--- G1001 L0 H0 -------|  握手成功
   |                         |
   |---- G1001 U1 S0 ------>|  查询状态
   |<--- 状态数据 -----------|  返回状态
   |                         |
   |---- G1001 U2 M0 ------>|  查询倍率
   |<--- 倍率数据 -----------|  返回倍率
   |                         |
   |---- G1001 U1 M0 ------>|  开始绘画
   |---- GCode 数据 -------->|  发送GCode
   |---- GCode 数据 -------->|  ...
   |<--- ok ----------------|  绘画完成确认
   |---- G1001 U1 M1 ------>|  结束绘画
   |                         |
```

---

### GCode数据发送

GCode内容通过串口分块发送，每块1024字节：

```python
chunk_size = 1024
for i in range(0, len(gcode_bytes), chunk_size):
    chunk = gcode_bytes[i:i+chunk_size]
    serial_port.write(chunk)
    serial_port.flush()
    time.sleep(0.01)  # 避免缓冲区溢出
```

---

## 文件夹结构

```
F:\Match\Project\Sugar_painting\Code\
├── ui.py                     # 主UI
├── ui_control.py             # 控制器
├── code_demo.py              # 生成脚本
├── ComfyUI_text_to_image.py  # ComfyUI客户端
├── Image_Gcode.py            # 图像转换器
├── Main.py                   # 备用入口
│
├── Cus_images/               # 生成的原始图片
│   └── create_image{编号}.png
│
├── Cus_Gcode/                # 转换后的GCode文件
│   └── create_gcode{编号}.txt
│
├── preview/                  # 二值化反二值化预览图
│   └── preview_create_image{编号}.png
│
├── outputs/                  # 旧版本输出目录（保留）
│
├── image_number.txt          # 当前图片编号计数器
│
└── *.pyc                    # Python编译文件
```

---

## 依赖项

- Python 3.x
- PyQt5：GUI框架
- PySerial：串口通信
- OpenCV (cv2)：图像处理
- NumPy：数值计算
- SciPy：科学计算
- Matplotlib：图表绘制
- requests：HTTP请求（ComfyUI通信）

---

## 使用说明

### 启动UI

```bash
python ui.py
```

### 单独测试图像生成

```bash
python code_demo.py "描述内容" 宽度 高度
```

例如：
```bash
python code_demo.py "一个可爱的蜡笔小新" 180 120
```

---

## 注意事项

1. **ComfyUI服务**：确保ComfyUI服务在 `http://127.0.0.1:8000/api` 运行
2. **串口连接**：绘画前需先连接串口
3. **编号管理**：`image_number.txt` 记录当前编号，删除可重置
4. **预览图**：每次生成会覆盖 `preview/preview_create_image*.png`
