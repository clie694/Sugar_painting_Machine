from PyQt5.QtWidgets import *
from PyQt5.QtCore import *
from PyQt5.QtGui import QFont, QPixmap, QColor, QLinearGradient, QPalette
import sys
from ui_control import Controller
#UI 输入框 → ui_control.py 的 generate_image 方法 → code_demo.py 脚本 → ComfyUI_text_to_image.py 的 ComfyUIClient → ComfyUI API

class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("上位机 UI")
        self.resize(1500, 1000)

        central_widget = QWidget()
        self.setCentralWidget(central_widget)
        main_layout = QHBoxLayout()
        main_layout.setContentsMargins(0, 0, 0, 0)  # 移除主布局边距
        main_layout.setSpacing(0)  # 移除主布局间距
        central_widget.setLayout(main_layout)

        nav_widget = QWidget()
        nav_widget.setObjectName("nav_widget")
        nav_layout = QVBoxLayout()
        nav_layout.setContentsMargins(0, 0, 0, 0)  # 移除所有边距
        nav_layout.setSpacing(0)  # 无间距
        nav_widget.setLayout(nav_layout)

        # 创建顶部导航按钮容器
        top_nav_widget = QWidget()
        top_nav_widget.setObjectName("top_nav_widget")
        top_nav_layout = QVBoxLayout()
        top_nav_layout.setContentsMargins(0, 10, 0, 10)  # 上下边距
        top_nav_layout.setSpacing(0)
        top_nav_widget.setLayout(top_nav_layout)

        # 导航按钮
        self.btn_mode_generate = QPushButton("文生图生成")
        self.btn_mode_gallery = QPushButton("图库选择")
        self.btn_debug = QPushButton("参数调试")
        self.btn_admin = QPushButton("管理员模式")

        # 可选中
        for btn in [self.btn_mode_generate, self.btn_mode_gallery, self.btn_debug, self.btn_admin]:
            btn.setCheckable(True)
            btn.setCursor(Qt.PointingHandCursor)

        self.btn_mode_generate.setChecked(True)

        # 设置导航按钮样式
        for btn in [self.btn_mode_generate, self.btn_mode_gallery, self.btn_debug, self.btn_admin]:
            btn.setFixedHeight(50)
            btn.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Preferred)
            btn.setIconSize(QSize(20, 20))

        top_nav_layout.addWidget(self.btn_mode_generate)
        top_nav_layout.addWidget(self.btn_mode_gallery)
        top_nav_layout.addWidget(self.btn_debug)
        top_nav_layout.addWidget(self.btn_admin)
        top_nav_layout.addStretch()  # 添加弹簧让按钮靠上

        # 将顶部导航添加到主导航
        nav_layout.addWidget(top_nav_widget, 1)  # 占据上部空间

        # 添加弹簧，将串口控制区域向上移动
        nav_layout.addStretch()

        # 添加底部串口控制区域
        bottom_widget = QWidget()
        bottom_widget.setObjectName("bottom_widget")
        bottom_layout = QVBoxLayout()
        bottom_layout.setContentsMargins(10, 10, 10, 30)  # 增加底部边距，向上移动
        bottom_layout.setSpacing(8)

        # 串口选择 - 水平布局
        port_row = QWidget()
        port_row_layout = QHBoxLayout()
        port_row_layout.setContentsMargins(0, 0, 0, 0)
        port_row_layout.setSpacing(5)

        port_label = QLabel("串口:")
        port_label.setObjectName("port_label")
        port_label.setFixedWidth(50)  # 固定标签宽度
        port_row_layout.addWidget(port_label)

        self.port_combo = QComboBox()
        self.port_combo.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Preferred)
        self.port_combo.setMinimumWidth(150)  # 设置最小宽度，确保显示完整信息
        self.port_combo.setSizeAdjustPolicy(QComboBox.AdjustToContents)  # 根据内容调整宽度
        port_row_layout.addWidget(self.port_combo)
        port_row.setLayout(port_row_layout)
        bottom_layout.addWidget(port_row)

        # 第二行：刷新按钮
        self.btn_refresh = QPushButton("刷新")
        self.btn_refresh.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Preferred)
        bottom_layout.addWidget(self.btn_refresh)

        # 第三行：连接按钮
        self.btn_connect = QPushButton("连接")
        self.btn_connect.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Preferred)
        bottom_layout.addWidget(self.btn_connect)

        # 设置按钮等宽
        bottom_widget.setLayout(bottom_layout)
        nav_layout.addWidget(bottom_widget)

        nav_widget.setFixedWidth(180)
        # ===== 右侧主区域 =====
        right_container = QWidget()
        right_container.setObjectName("right_container")
        right_layout = QVBoxLayout()
        right_layout.setContentsMargins(20, 20, 20, 20)  # 添加边距
        right_layout.setSpacing(15)  # 设置间距
        right_container.setLayout(right_layout)

        # 图片预览区域
        self.image_label = QLabel("📷 图片预览区")
        self.image_label.setObjectName("image_label")
        self.image_label.setAlignment(Qt.AlignCenter)
        self.image_label.setScaledContents(True)
        self.image_label.setMinimumHeight(300)

        # ===== 页面切换区 =====
        self.stack = QStackedWidget()
        self.stack.setObjectName("stack")

        # ===== 页面1：文生图 =====
        page_generate = QWidget()
        page_generate.setObjectName("page_generate")
        layout_gen = QVBoxLayout()
        layout_gen.setContentsMargins(0, 0, 0, 0)
        layout_gen.setSpacing(10)

        # 图片预览区域
        preview_widget = QWidget()
        preview_widget.setObjectName("preview_widget")
        preview_layout = QVBoxLayout()
        preview_layout.setContentsMargins(5, 5, 5, 5)
        preview_layout.setSpacing(5)

        preview_label = QLabel("🖼️ 图片预览区")
        preview_label.setObjectName("preview_label")
        preview_layout.addWidget(preview_label)
        preview_layout.addWidget(self.image_label, 1)

        preview_widget.setLayout(preview_layout)
        layout_gen.addWidget(preview_widget, 1)

        page_generate.setLayout(layout_gen)

        # ===== 页面2：图库 =====
        page_gallery = QWidget()
        page_gallery.setObjectName("page_gallery")
        layout_gallery = QVBoxLayout()
        layout_gallery.setContentsMargins(5, 5, 5, 5)
        layout_gallery.setSpacing(10)

        # 网格容器
        scroll = QScrollArea()
        scroll.setWidgetResizable(True)
        scroll.setObjectName("gallery_scroll")

        grid_container = QWidget()
        grid_container.setObjectName("grid_container")
        self.grid_layout = QGridLayout()
        self.grid_layout.setSpacing(15)
        self.grid_layout.setContentsMargins(10, 10, 10, 10)

        # 示例：4列布局
        self.gallery_items = []
        self.current_gallery_item = -1
        for i in range(10):
            label = QLabel(f"photo{i + 1}")
            label.setFixedSize(120, 120)
            label.setAlignment(Qt.AlignCenter)
            label.setCursor(Qt.PointingHandCursor)
            label.setProperty("gallery_index", i)
            label.installEventFilter(self)  # 安装事件过滤器
            self.gallery_items.append(label)

            row = i // 4
            col = i % 4
            self.grid_layout.addWidget(label, row, col)

        grid_container.setLayout(self.grid_layout)
        scroll.setWidget(grid_container)
        layout_gallery.addWidget(scroll, 1)

        # 底部控制区域
        info_widget = QWidget()
        info_widget.setObjectName("gallery_info_widget")
        info_layout = QHBoxLayout()
        info_layout.setContentsMargins(10, 10, 10, 10)
        info_layout.setSpacing(15)

        # 图片大小选择
        size_widget = QWidget()
        size_layout = QHBoxLayout()
        size_layout.setContentsMargins(0, 0, 0, 0)
        size_layout.setSpacing(8)
        size_label = QLabel("尺寸:")
        size_label.setObjectName("size_label")
        size_label.setFixedWidth(60)
        size_layout.addWidget(size_label)
        self.gallery_size_combo = QComboBox()
        self.gallery_size_combo.addItems(["小 (300x200 像素，15cm x 10cm)", "中 (360x240 像素，18cm x 12cm)", "大 (450x300 像素，22.5cm x 15cm)"])
        self.gallery_size_combo.view().setStyleSheet("""
            QListView {
                background: white;
                color: #212529;
                selection-background-color: #dbeafe;
                selection-color: #111827;
                outline: none;
            }
            QListView::item {
                min-height: 28px;
                padding: 6px 10px;
                color: #212529;
                background: white;
            }
            QListView::item:selected,
            QListView::item:selected:active,
            QListView::item:selected:!active {
                background: #dbeafe;
                color: #111827;
            }
        """)
        # self.gallery_size_combo.currentIndexChanged.connect(self.controller.on_gallery_size_changed)
        size_layout.addWidget(self.gallery_size_combo)
        size_widget.setLayout(size_layout)
        
        # 添加尺寸说明
        size_note = QLabel("提示：尺寸代表的是绘画时最大区域，并不代表绘画出的糖画大小，会有所偏差，更大的像素尺寸意味着更精细的细节。")
        size_note.setWordWrap(True)
        size_note.setStyleSheet("color: #666; font-size: 12px;")
        size_layout.addWidget(size_note)

        # 信息显示
        self.gallery_material_label = QLabel("🎨 耗材: --")
        self.gallery_material_label.setObjectName("gallery_material_label")
        self.gallery_cost_label = QLabel("💰 预计费用: ¥ --")
        self.gallery_cost_label.setObjectName("gallery_cost_label")

        # 确定按钮
        self.btn_confirm = QPushButton("✅ 确定")
        self.btn_confirm.setObjectName("btn_confirm")
        self.btn_confirm.setFixedWidth(100)

        info_layout.addWidget(size_widget)
        info_layout.addWidget(self.gallery_material_label)
        info_layout.addWidget(self.gallery_cost_label)
        info_layout.addStretch()
        info_layout.addWidget(self.btn_confirm)

        info_widget.setLayout(info_layout)
        layout_gallery.addWidget(info_widget)

        page_gallery.setLayout(layout_gallery)
        self.stack.addWidget(page_generate)
        self.stack.addWidget(page_gallery)

        # ===== 页面3：管理员模式 =====
        self.page_admin = QWidget()
        self.page_admin.setObjectName("page_admin")
        layout_admin = QVBoxLayout()
        layout_admin.setContentsMargins(5, 5, 5, 5)
        layout_admin.setSpacing(15)

        # 统计信息区域
        stats_group = QGroupBox("📊 设备使用统计")
        stats_group.setObjectName("stats_group")
        stats_layout = QGridLayout()
        stats_layout.setSpacing(12)
        stats_layout.setContentsMargins(15, 20, 15, 15)

        self.label_draw_count = QLabel("🎨 画图次数: 0")
        self.label_draw_count.setObjectName("label_draw_count")
        self.label_generate_count = QLabel("🖼️ 生成图次数: 0")
        self.label_generate_count.setObjectName("label_generate_count")
        self.label_sales_amount = QLabel("💰 共售卖金额: ¥0.00")
        self.label_sales_amount.setObjectName("label_sales_amount")
        self.label_sales_count = QLabel("📦 售卖个数: 0")
        self.label_sales_count.setObjectName("label_sales_count")
        self.label_cost = QLabel("💸 成本: ¥0.00")
        self.label_cost.setObjectName("label_cost")
        self.label_profit = QLabel("📈 盈利: ¥0.00")
        self.label_profit.setObjectName("label_profit")

        for label in [self.label_draw_count, self.label_generate_count,
                      self.label_sales_amount, self.label_sales_count,
                      self.label_cost, self.label_profit]:
            label.setFixedHeight(28)
            label.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Fixed)

        stats_layout.addWidget(self.label_draw_count, 0, 0)
        stats_layout.addWidget(self.label_generate_count, 0, 1)
        stats_layout.addWidget(self.label_sales_amount, 1, 0)
        stats_layout.addWidget(self.label_sales_count, 1, 1)
        stats_layout.addWidget(self.label_cost, 2, 0)
        stats_layout.addWidget(self.label_profit, 2, 1)
        stats_group.setLayout(stats_layout)

        # 可视化图表区域
        chart_group = QGroupBox("📈 销售数据图表")
        chart_group.setObjectName("chart_group")
        chart_layout = QVBoxLayout()
        chart_layout.setContentsMargins(5, 20, 5, 5)

        self.chart_placeholder = QLabel("👤 登录后显示图表")
        self.chart_placeholder.setAlignment(Qt.AlignCenter)
        self.chart_placeholder.setObjectName("chart_placeholder")
        chart_layout.addWidget(self.chart_placeholder)
        chart_group.setLayout(chart_layout)

        layout_admin.addWidget(stats_group)
        layout_admin.addWidget(chart_group)
        layout_admin.addStretch(1)
        self.page_admin.setLayout(layout_admin)

        self.stack.addWidget(self.page_admin)

        # ===== 页面4：参数调试 =====
        self.page_debug = QWidget()
        self.page_debug.setObjectName("page_debug")
        debug_page_layout = QVBoxLayout()
        debug_page_layout.setContentsMargins(0, 0, 0, 0)
        debug_page_layout.setSpacing(0)
        self.debug_scroll_area = QScrollArea()
        self.debug_scroll_area.setWidgetResizable(True)
        self.debug_scroll_area.setFrameShape(QFrame.NoFrame)
        debug_content = QWidget()
        debug_content.setObjectName("debug_content")
        layout_debug = QVBoxLayout()
        layout_debug.setContentsMargins(20, 20, 20, 20)
        layout_debug.setSpacing(12)

        debug_title = QLabel("参数调试")
        debug_title.setObjectName("debug_title")
        debug_title.setStyleSheet("font-size: 18pt; font-weight: 700; border: none;")
        layout_debug.addWidget(debug_title)

        debug_hint = QLabel("调好后先保存参数、ComfyUI地址和路径，再重新生成目标编号的GCode。后续文生图生成也会自动使用这些设置。")
        debug_hint.setWordWrap(True)
        debug_hint.setStyleSheet("color: #666; font-size: 11pt; border: none;")
        layout_debug.addWidget(debug_hint)

        debug_group = QGroupBox("运动参数")
        debug_group.setObjectName("debug_group")
        debug_form = QGridLayout()
        debug_form.setSpacing(12)
        debug_form.setContentsMargins(15, 25, 15, 15)

        self.debug_e_factor = QDoubleSpinBox()
        self.debug_e_factor.setDecimals(6)
        self.debug_e_factor.setRange(0.0, 10.0)
        self.debug_e_factor.setSingleStep(0.01)

        self.debug_z_up = QDoubleSpinBox()
        self.debug_z_up.setDecimals(3)
        self.debug_z_up.setRange(-500.0, 500.0)
        self.debug_z_up.setSingleStep(0.5)

        self.debug_z_down = QDoubleSpinBox()
        self.debug_z_down.setDecimals(3)
        self.debug_z_down.setRange(-500.0, 500.0)
        self.debug_z_down.setSingleStep(0.5)

        self.debug_image_number = QSpinBox()
        self.debug_image_number.setRange(1, 9999)

        debug_form.addWidget(QLabel("E系数 e_factor:"), 0, 0)
        debug_form.addWidget(self.debug_e_factor, 0, 1)
        debug_form.addWidget(QLabel("抬笔高度 z_up:"), 1, 0)
        debug_form.addWidget(self.debug_z_up, 1, 1)
        debug_form.addWidget(QLabel("落笔高度 z_down:"), 2, 0)
        debug_form.addWidget(self.debug_z_down, 2, 1)
        debug_form.addWidget(QLabel("重新生成编号:"), 3, 0)
        debug_form.addWidget(self.debug_image_number, 3, 1)

        debug_group.setLayout(debug_form)
        layout_debug.addWidget(debug_group)

        estimate_group = QGroupBox("预估公式参数")
        estimate_group.setObjectName("estimate_group")
        estimate_form = QGridLayout()
        estimate_form.setSpacing(12)
        estimate_form.setContentsMargins(15, 25, 15, 15)

        self.debug_material_ml_per_e_mm = QDoubleSpinBox()
        self.debug_material_ml_per_e_mm.setDecimals(5)
        self.debug_material_ml_per_e_mm.setRange(0.0, 10.0)
        self.debug_material_ml_per_e_mm.setSingleStep(0.001)

        self.debug_material_price_yuan_per_ml = QDoubleSpinBox()
        self.debug_material_price_yuan_per_ml.setDecimals(3)
        self.debug_material_price_yuan_per_ml.setRange(0.0, 100.0)
        self.debug_material_price_yuan_per_ml.setSingleStep(0.1)

        self.debug_machine_price_yuan_per_min = QDoubleSpinBox()
        self.debug_machine_price_yuan_per_min.setDecimals(3)
        self.debug_machine_price_yuan_per_min.setRange(0.0, 100.0)
        self.debug_machine_price_yuan_per_min.setSingleStep(0.1)

        self.debug_base_service_fee_yuan = QDoubleSpinBox()
        self.debug_base_service_fee_yuan.setDecimals(2)
        self.debug_base_service_fee_yuan.setRange(0.0, 1000.0)
        self.debug_base_service_fee_yuan.setSingleStep(1.0)

        self.debug_serial_line_overhead_sec = QDoubleSpinBox()
        self.debug_serial_line_overhead_sec.setDecimals(3)
        self.debug_serial_line_overhead_sec.setRange(0.0, 10.0)
        self.debug_serial_line_overhead_sec.setSingleStep(0.01)

        self.debug_reset_overhead_sec = QDoubleSpinBox()
        self.debug_reset_overhead_sec.setDecimals(2)
        self.debug_reset_overhead_sec.setRange(0.0, 120.0)
        self.debug_reset_overhead_sec.setSingleStep(0.5)

        estimate_form.addWidget(QLabel("E转耗材 ml/E-mm:"), 0, 0)
        estimate_form.addWidget(self.debug_material_ml_per_e_mm, 0, 1)
        estimate_form.addWidget(QLabel("材料单价 ¥/ml:"), 0, 2)
        estimate_form.addWidget(self.debug_material_price_yuan_per_ml, 0, 3)
        estimate_form.addWidget(QLabel("时间单价 ¥/min:"), 1, 0)
        estimate_form.addWidget(self.debug_machine_price_yuan_per_min, 1, 1)
        estimate_form.addWidget(QLabel("基础费用 ¥:"), 1, 2)
        estimate_form.addWidget(self.debug_base_service_fee_yuan, 1, 3)
        estimate_form.addWidget(QLabel("单行通信耗时 s:"), 2, 0)
        estimate_form.addWidget(self.debug_serial_line_overhead_sec, 2, 1)
        estimate_form.addWidget(QLabel("复位额外耗时 s:"), 2, 2)
        estimate_form.addWidget(self.debug_reset_overhead_sec, 2, 3)

        estimate_group.setLayout(estimate_form)
        layout_debug.addWidget(estimate_group)

        path_group = QGroupBox("路径设置")
        path_group.setObjectName("path_group")
        path_form = QGridLayout()
        path_form.setHorizontalSpacing(10)
        path_form.setVerticalSpacing(10)
        path_form.setContentsMargins(15, 25, 15, 15)

        self.debug_generation_root_dir = QLineEdit()
        self.debug_comfyui_url = QLineEdit()
        self.debug_workflow_path = QLineEdit()
        self.debug_image_dir = QLineEdit()
        self.debug_gcode_dir = QLineEdit()
        self.debug_preview_dir = QLineEdit()
        self.debug_backend_log_dir = QLineEdit()
        self.debug_gallery_image_dir = QLineEdit()
        self.debug_gallery_result_dir = QLineEdit()

        self.btn_debug_generation_root_dir = QPushButton("选择")
        self.btn_debug_apply_generation_root = QPushButton("应用")
        self.btn_debug_workflow_path = QPushButton("选择")
        self.btn_debug_image_dir = QPushButton("选择")
        self.btn_debug_gcode_dir = QPushButton("选择")
        self.btn_debug_preview_dir = QPushButton("选择")
        self.btn_debug_backend_log_dir = QPushButton("选择")
        self.btn_debug_gallery_image_dir = QPushButton("选择")
        self.btn_debug_gallery_result_dir = QPushButton("选择")

        for edit in [
            self.debug_generation_root_dir,
            self.debug_comfyui_url,
            self.debug_workflow_path,
            self.debug_image_dir,
            self.debug_gcode_dir,
            self.debug_preview_dir,
            self.debug_backend_log_dir,
            self.debug_gallery_image_dir,
            self.debug_gallery_result_dir,
        ]:
            edit.setMinimumHeight(32)
            edit.setClearButtonEnabled(True)

        for btn in [
            self.btn_debug_generation_root_dir,
            self.btn_debug_apply_generation_root,
            self.btn_debug_workflow_path,
            self.btn_debug_image_dir,
            self.btn_debug_gcode_dir,
            self.btn_debug_preview_dir,
            self.btn_debug_backend_log_dir,
            self.btn_debug_gallery_image_dir,
            self.btn_debug_gallery_result_dir,
        ]:
            btn.setMinimumHeight(32)
            btn.setFixedWidth(70)

        path_labels = [
            QLabel("生成保存根目录:"),
            QLabel("ComfyUI地址:"),
            QLabel("ComfyUI工作流JSON:"),
            QLabel("AI图片保存目录:"),
            QLabel("GCode保存目录:"),
            QLabel("预览/监视目录:"),
            QLabel("后台日志目录:"),
            QLabel("图库图片目录:"),
            QLabel("图库结果目录:"),
        ]
        for label in path_labels:
            label.setMinimumWidth(155)

        path_form.addWidget(path_labels[0], 0, 0)
        path_form.addWidget(self.debug_generation_root_dir, 0, 1)
        path_form.addWidget(self.btn_debug_generation_root_dir, 0, 2)
        path_form.addWidget(self.btn_debug_apply_generation_root, 0, 3)
        path_form.addWidget(path_labels[1], 1, 0)
        path_form.addWidget(self.debug_comfyui_url, 1, 1, 1, 3)
        path_form.addWidget(path_labels[2], 2, 0)
        path_form.addWidget(self.debug_workflow_path, 2, 1)
        path_form.addWidget(self.btn_debug_workflow_path, 2, 2)
        path_form.addWidget(path_labels[3], 3, 0)
        path_form.addWidget(self.debug_image_dir, 3, 1)
        path_form.addWidget(self.btn_debug_image_dir, 3, 2)
        path_form.addWidget(path_labels[4], 4, 0)
        path_form.addWidget(self.debug_gcode_dir, 4, 1)
        path_form.addWidget(self.btn_debug_gcode_dir, 4, 2)
        path_form.addWidget(path_labels[5], 5, 0)
        path_form.addWidget(self.debug_preview_dir, 5, 1)
        path_form.addWidget(self.btn_debug_preview_dir, 5, 2)
        path_form.addWidget(path_labels[6], 6, 0)
        path_form.addWidget(self.debug_backend_log_dir, 6, 1)
        path_form.addWidget(self.btn_debug_backend_log_dir, 6, 2)
        path_form.addWidget(path_labels[7], 7, 0)
        path_form.addWidget(self.debug_gallery_image_dir, 7, 1)
        path_form.addWidget(self.btn_debug_gallery_image_dir, 7, 2)
        path_form.addWidget(path_labels[8], 8, 0)
        path_form.addWidget(self.debug_gallery_result_dir, 8, 1)
        path_form.addWidget(self.btn_debug_gallery_result_dir, 8, 2)
        for row in range(9):
            path_form.setRowMinimumHeight(row, 36)
        path_form.setColumnStretch(1, 1)
        path_form.setColumnMinimumWidth(0, 155)

        path_group.setLayout(path_form)
        layout_debug.addWidget(path_group)

        debug_buttons = QHBoxLayout()
        debug_buttons.setSpacing(10)
        self.btn_debug_load = QPushButton("读取当前参数")
        self.btn_debug_save = QPushButton("保存参数")
        self.btn_debug_regen = QPushButton("重新生成GCode")
        self.btn_debug_save.setObjectName("btn_debug_save")
        self.btn_debug_regen.setObjectName("btn_debug_regen")
        debug_buttons.addWidget(self.btn_debug_load)
        debug_buttons.addWidget(self.btn_debug_save)
        debug_buttons.addWidget(self.btn_debug_regen)
        debug_buttons.addStretch(1)
        layout_debug.addLayout(debug_buttons)

        self.label_debug_summary = QLabel("等待读取参数...")
        self.label_debug_summary.setObjectName("label_debug_summary")
        self.label_debug_summary.setWordWrap(True)
        self.label_debug_summary.setMinimumHeight(160)
        self.label_debug_summary.setSizePolicy(QSizePolicy.Expanding, QSizePolicy.Minimum)
        self.label_debug_summary.setStyleSheet("background-color: white; border: 1px solid #e9ecef; border-radius: 8px; padding: 12px;")
        layout_debug.addWidget(self.label_debug_summary)
        layout_debug.addStretch(1)

        debug_content.setLayout(layout_debug)
        self.debug_scroll_area.setWidget(debug_content)
        debug_page_layout.addWidget(self.debug_scroll_area)
        self.page_debug.setLayout(debug_page_layout)
        self.stack.addWidget(self.page_debug)

        # 图表相关变量
        self.figure = None
        self.canvas = None

        # ===== 日志 =====
        self.log_text = QTextEdit()
        self.log_text.setObjectName("log_text")
        self.log_text.setFixedHeight(120)
        self.log_text.setPlaceholderText("📝 操作日志将显示在这里...")

        # ===== 组装 =====
        right_layout.addWidget(self.stack, 1)

        # 创建主内容区域
        main_content = QWidget()
        main_content.setObjectName("main_content")
        main_content_layout = QHBoxLayout()
        main_content_layout.setContentsMargins(0, 0, 0, 0)
        main_content_layout.setSpacing(15)

        # 左侧内容区域
        left_content = QWidget()
        left_content.setObjectName("left_content")
        left_layout = QVBoxLayout()
        left_layout.setContentsMargins(0, 0, 0, 0)
        left_layout.addWidget(self.stack, 1)
        left_content.setLayout(left_layout)

        # 右侧信息区域
        self.right_info = QWidget()
        self.right_info.setObjectName("right_info")
        right_info_layout = QVBoxLayout()
        right_info_layout.setContentsMargins(5, 5, 5, 5)
        right_info_layout.setSpacing(12)

        # 文生图设置
        input_group = QGroupBox("⚙️ 文生图设置")
        input_group.setObjectName("input_group")
        input_layout = QVBoxLayout()
        input_layout.setSpacing(10)
        input_layout.setContentsMargins(12, 20, 12, 12)

        prompt_label = QLabel("💬 输入描述")
        prompt_label.setObjectName("prompt_label")
        input_layout.addWidget(prompt_label)

        self.text_prompt = QTextEdit()
        self.text_prompt.setObjectName("text_prompt")
        self.text_prompt.setPlaceholderText("请输入描述，例如：一只可爱的龙 🐉")
        self.text_prompt.setFixedHeight(120)
        input_layout.addWidget(self.text_prompt)

        # 图片大小选择
        size_widget = QWidget()
        size_layout = QHBoxLayout()
        size_layout.setContentsMargins(0, 0, 0, 0)
        size_layout.setSpacing(8)
        size_label = QLabel("尺寸:")
        size_label.setFixedWidth(60)
        size_label.setObjectName("size_label")
        size_layout.addWidget(size_label)
        self.size_combo = QComboBox()
        self.size_combo.setObjectName("size_combo")
        self.size_combo.addItems([
            "小 (300x200 像素，15cm x 10cm)",
            "中 (360x240 像素，18cm x 12cm)",
            "大 (450x300 像素，22.5cm x 15cm)",
        ])
        self.size_combo.view().setStyleSheet("""
            QListView {
                background: white;
                color: #212529;
                selection-background-color: #dbeafe;
                selection-color: #111827;
                outline: none;
            }
            QListView::item {
                min-height: 28px;
                padding: 6px 10px;
                color: #212529;
                background: white;
            }
            QListView::item:selected,
            QListView::item:selected:active,
            QListView::item:selected:!active {
                background: #dbeafe;
                color: #111827;
            }
        """)
        size_layout.addWidget(self.size_combo)
        size_widget.setLayout(size_layout)
        input_layout.addWidget(size_widget)
        
        # 添加尺寸说明
        size_note = QLabel("提示：此处尺寸主要控制AI生成清晰度；实际绘画大小会受线稿主体占画面比例影响。")
        size_note.setWordWrap(True)
        size_note.setStyleSheet("color: #666; font-size: 15px;")
        input_layout.addWidget(size_note)

        # 按钮区域 - 水平布局
        button_layout = QHBoxLayout()
        button_layout.setSpacing(10)

        self.btn_preview = QPushButton("生成图像")
        self.btn_preview.setObjectName("btn_preview")
        self.btn_generate = QPushButton("确定绘画")
        self.btn_generate.setObjectName("btn_generate")

        for btn in [self.btn_preview, self.btn_generate]:
            btn.setFixedHeight(40)
            btn.setCursor(Qt.PointingHandCursor)

        button_layout.addWidget(self.btn_preview)
        button_layout.addWidget(self.btn_generate)
        input_layout.addLayout(button_layout)
        input_group.setLayout(input_layout)
        right_info_layout.addWidget(input_group)

        # 详细信息
        info_group = QGroupBox("📋 详细信息")
        info_group.setObjectName("info_group")
        info_layout = QVBoxLayout()
        info_layout.setSpacing(8)
        info_layout.setContentsMargins(12, 20, 12, 12)

        self.label_length = QLabel("📏 路径长度: --")
        self.label_length.setObjectName("label_length")
        self.label_material = QLabel("🎨 耗材: --")
        self.label_material.setObjectName("label_material")
        self.label_time = QLabel("⏱️ 预计时间: --")
        self.label_time.setObjectName("label_time")
        self.label_cost = QLabel("💰 预计花费: ¥ --")
        self.label_cost.setObjectName("label_cost")

        for lab in [self.label_length, self.label_material, self.label_time, self.label_cost]:
            lab.setFixedHeight(40)
            info_layout.addWidget(lab)

        info_group.setLayout(info_layout)
        right_info_layout.addWidget(info_group)

        # 状态信息
        status_group = QGroupBox("📊 状态信息")
        status_group.setObjectName("status_group")
        status_layout = QVBoxLayout()
        status_layout.setSpacing(8)
        status_layout.setContentsMargins(12, 20, 12, 12)

        self.label_status = QLabel("⏳ 状态：等待操作")
        self.label_status.setObjectName("label_status")
        self.label_status.setFixedHeight(40)

        self.progress_bar = QProgressBar()
        self.progress_bar.setObjectName("progress_bar")
        self.progress_bar.setFixedHeight(20)

        status_layout.addWidget(self.label_status)
        status_layout.addWidget(self.progress_bar)
        status_group.setLayout(status_layout)
        right_info_layout.addWidget(status_group)

        right_info_layout.addStretch(1)
        self.right_info.setLayout(right_info_layout)

        main_content_layout.addWidget(left_content, 3)
        main_content_layout.addWidget(self.right_info, 1)
        main_content.setLayout(main_content_layout)

        right_layout.addWidget(main_content, 1)
        right_layout.addWidget(self.log_text)

        # 添加导航栏到主布局
        nav_widget.setMinimumWidth(220)  # 设置导航栏最小宽度，确保串口信息显示完整
        main_layout.addWidget(nav_widget)
        main_layout.addWidget(right_container)

        # ===== 应用样式 =====
        self.apply_styles()

        # 设置窗口最小尺寸
        self.setMinimumSize(1000, 800)  # 宽度1000px，高度800px

        # 连接按钮事件到控制器方法
        # self.btn_mode_generate.clicked.connect(lambda: self.controller.switch_page(0))
        # self.btn_mode_gallery.clicked.connect(lambda: [self.controller.switch_page(1), self.controller.load_gallery_images()])
        # self.btn_admin.clicked.connect(lambda: self.controller.switch_page(2))

        # self.btn_preview.clicked.connect(self.controller.generate_image)
        # self.btn_generate.clicked.connect(self.controller.send_latest_gcode)
        # self.btn_confirm.clicked.connect(self.controller.on_confirm)

        # 连接串口按钮事件
        # self.btn_refresh.clicked.connect(self.controller.refresh_ports)
        # self.btn_connect.clicked.connect(self.controller.connect_port)
    
    def eventFilter(self, obj, event):
        """事件过滤器，用于处理图库项点击"""
        if event.type() == event.MouseButtonPress:
            if obj in self.gallery_items:
                index = obj.property("gallery_index")
                if index >= 0:
                    self.controller.on_gallery_item_clicked(index)
                    return True
        return super().eventFilter(obj, event)

    def apply_styles(self):
        """应用柔和的现代化样式"""
        # 设置全局字体
        font = QFont("Microsoft YaHei UI", 9)
        self.setFont(font)

        # 导航栏专用字体
        nav_font = QFont("Microsoft YaHei UI", 10)
        for btn in [self.btn_mode_generate, self.btn_mode_gallery, self.btn_debug, self.btn_admin]:
            btn.setFont(nav_font)

        # 应用主样式表
        style_sheet = """
        /* 左侧导航栏 - 柔和的侧边栏 */
        QWidget#nav_widget {
            background-color: #ffffff;
            border-right: 1px solid #e9ecef;
        }
        
        /* 导航栏串口控制区域 - 设置为透明背景 */
        QWidget#bottom_widget {
            background-color: transparent;  /* 改为透明，继承导航栏背景 */
            border-top: 1px solid #e9ecef;
            padding: 10px;
        }
        
        /* 串口行容器 */
        QWidget#port_row {
            background-color: #ffffff;  /* 与导航栏背景一致 */
        }
        
        /* 串口标签 */
        QLabel#port_label {
            font-weight: 500;
            color: #495057;
            font-size: 9pt;
            padding: 0px;
            background-color: #ffffff;  /* 与导航栏背景一致 */
        }
        
        /* 导航栏中的组合框 */
        QComboBox#port_combo {
            border: 1px solid #ced4da;
            border-radius: 4px;
            padding: 6px 8px;
            background-color: #ffffff;  /* 与导航栏背景一致 */
            min-height: 32px;
            font-size: 9pt;
        }
        
        /* 导航栏中的按钮 - 垂直排列，统一宽度 */
        QPushButton#btn_refresh, QPushButton#btn_connect {
            background-color: #6c757d;
            border: none;
            border-radius: 4px;
            color: white;
            padding: 8px 0px;
            font-weight: normal;
            font-size: 9pt;
            min-height: 32px;
        }
        
        QPushButton#btn_refresh:hover, QPushButton#btn_connect:hover {
            background-color: #5a6268;
        }
        
        QPushButton#btn_refresh:pressed, QPushButton#btn_connect:pressed {
            background-color: #545b62;
        }
        
        /* 特殊按钮颜色 - 连接按钮 */
        QPushButton#btn_connect {
            background-color: #dc3545;
        }
        
        QPushButton#btn_connect:hover {
            background-color: #c82333;
        }
        
        QPushButton#btn_connect:pressed {
            background-color: #bd2130;
        }
        

        
        /* 导航按钮 - 柔和扁平风格 */
        QPushButton[checkable="true"] {
            background-color: transparent;
            border: none;
            border-radius: 8px;
            color: #6c757d;
            padding: 12px 15px;
            margin: 0px 10px;
            text-align: left;
            font-weight: 500;
            min-height: 45px;
            transition: all 0.2s ease;
        }
    
        QPushButton[checkable="true"]:hover {
            background-color: #f1f3f4;
            color: #495057;
            padding-left: 25px;
        }
    
        QPushButton[checkable="true"]:checked {
            background-color: #e3f2fd;
            color: #1976d2;
            border-left: 4px solid #1976d2;
            font-weight: 600;
        }
    
        QPushButton[checkable="true"]:checked:hover {
            background-color: #bbdefb;
        }

            /* 版本标签 */
            QLabel#version_label {
                color: #adb5bd;
                font-size: 9pt;
                font-style: italic;
                padding: 5px 0px;
            }

            /* 通用按钮 */
            QPushButton {
                background-color: #6c757d;
                border: none;
                border-radius: 6px;
                color: white;
                padding: 8px 16px;
                font-weight: 500;
                min-height: 32px;
            }

            QPushButton:hover {
                background-color: #5a6268;
            }

            QPushButton:pressed {
                background-color: #545b62;
            }

            /* 特殊按钮 */
            QPushButton#btn_confirm {
                background-color: #28a745;
            }

            QPushButton#btn_confirm:hover {
                background-color: #218838;
            }

            QPushButton#btn_generate {
                background-color: #6610f2;
            }

            QPushButton#btn_generate:hover {
                background-color: #560bd0;
            }

            QPushButton#btn_connect {
                background-color: #dc3545;
            }

            QPushButton#btn_connect:hover {
                background-color: #c82333;
            }

            QPushButton#btn_preview {
                background-color: #17a2b8;
            }

            QPushButton#btn_preview:hover {
                background-color: #138496;
            }

            QPushButton#btn_preview_image {
                background-color: #6c757d;
            }

            QPushButton#btn_preview_image:hover {
                background-color: #5a6268;
            }

            /* 输入框 */
            QLineEdit, QTextEdit, QComboBox {
                border: 1px solid #dee2e6;
                border-radius: 6px;
                padding: 6px 10px;
                background-color: white;
                min-height: 28px;
                font-size: 9pt;
            }

            QTextEdit {
                padding: 8px;
            }

            QLineEdit:focus, QTextEdit:focus, QComboBox:focus {
                border: 2px solid #80bdff;
                background-color: white;
            }

            QComboBox:on {
                border: 2px solid #1976d2;
                background-color: #eef6ff;
            }

            QComboBox QAbstractItemView {
                border: 1px solid #80bdff;
                border-radius: 6px;
                background-color: white;
                color: #212529;
                outline: none;
                selection-background-color: #dbeafe;
                selection-color: #111827;
                padding: 4px;
            }

            QComboBox QAbstractItemView::item {
                min-height: 28px;
                padding: 6px 10px;
                color: #212529;
                background-color: white;
            }

            QComboBox QAbstractItemView::item:hover {
                background-color: #e7f5ff;
                color: #0b5ed7;
            }

            QComboBox QAbstractItemView::item:selected {
                background-color: #dbeafe;
                color: #111827;
            }

            QComboBox QListView {
                background-color: white;
                color: #212529;
                selection-background-color: #dbeafe;
                selection-color: #111827;
            }

            QComboBox QListView::item {
                min-height: 28px;
                padding: 6px 10px;
                color: #212529;
                background-color: white;
            }

            QComboBox QListView::item:selected,
            QComboBox QListView::item:selected:active,
            QComboBox QListView::item:selected:!active {
                background-color: #dbeafe;
                color: #111827;
            }

            /* 分组框 - 柔和卡片式 */
            QGroupBox {
                border: 1px solid #e9ecef;
                border-radius: 8px;
                margin-top: 8px;
                padding-top: 25px;
                background-color: white;
                font-weight: 600;
                font-size: 9pt;
                color: #495057;
            }

            QGroupBox::title {
                subcontrol-origin: margin;
                subcontrol-position: top left;
                left: 8px;
                padding: 0 6px 0 6px;
                color: #495057;
            }

            /* 标签 */
            QLabel {
                color: #495057;
                font-size: 9pt;
                padding: 1px 0px;
                margin: 0px;
            }

            /* 图片预览区域 */
            QLabel#image_label {
                border: 2px dashed #ced4da;
                border-radius: 8px;
                background-color: #f8f9fa;
                color: #adb5bd;
                padding: 30px;
                font-size: 9pt;
            }

            /* 图库图片项 */
            QLabel {
                border: 1px solid #e9ecef;
                border-radius: 8px;
                background-color: white;
                padding: 5px;
            }

            QLabel:hover {
                border: 2px solid #80bdff;
                background-color: #f8f9fa;
            }

            /* 进度条 */
            QProgressBar {
                border: 1px solid #dee2e6;
                border-radius: 4px;
                background-color: white;
                text-align: center;
                font-size: 9pt;
                padding: 1px;
            }

            QProgressBar::chunk {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                          stop:0 #4dabf7, stop:1 #339af0);
                border-radius: 3px;
            }

            /* 日志区域 */
            QTextEdit#log_text {
                border: 1px solid #e9ecef;
                border-radius: 6px;
                background-color: white;
                font-family: "Segoe UI", "Consolas", monospace;
                font-size: 9pt;
                padding: 8px;
            }

            /* 右侧信息栏 */
            QWidget#right_info {
                background-color: white;
                border-left: 1px solid #e9ecef;
            }

            /* 顶部串口区域 */
            QWidget#top_widget {
                background-color: white;
                border-radius: 8px;
                padding: 12px 20px;
                border: 1px solid #e9ecef;
            }

            /* 组合框 */
            QComboBox::drop-down {
                border: none;
                width: 20px;
            }

            QComboBox::down-arrow {
                width: 12px;
                height: 12px;
            }

            /* 滚动条 */
            QScrollBar:vertical {
                border: none;
                background-color: #f8f9fa;
                width: 8px;
                border-radius: 4px;
            }

            QScrollBar::handle:vertical {
                background-color: #adb5bd;
                border-radius: 4px;
                min-height: 20px;
            }

            QScrollBar::handle:vertical:hover {
                background-color: #6c757d;
            }

            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
                height: 0px;
            }

            /* 预览标签 */
            QLabel#preview_label {
                font-weight: 600;
                color: #495057;
                padding: 4px 0px;
                font-size: 9pt;
            }

            /* 统计信息标签 */
            QLabel[label_draw_count], QLabel[label_generate_count],
            QLabel[label_sales_amount], QLabel[label_sales_count],
            QLabel[label_cost], QLabel[label_profit],
            QLabel[label_length], QLabel[label_material],
            QLabel[label_time], QLabel[gallery_material_label],
            QLabel[gallery_cost_label] {
                padding: 4px 2px;
                margin: 2px 0px;
            }

            /* 状态标签 */
            QLabel#label_status {
                background-color: #e7f5ff;
                border-radius: 6px;
                padding: 6px 10px;
                font-weight: 500;
                color: #1976d2;
            }

            /* 占位符文本 */
            QLabel#chart_placeholder {
                color: #adb5bd;
                font-style: italic;
                padding: 20px;
            }

        """

        self.setStyleSheet(style_sheet)

        # 为图库图片项设置渐变背景
        for i, label in enumerate(self.gallery_items):
            label.setStyleSheet(f"""
                QLabel {{
                    border: 1px solid #e9ecef;
                    border-radius: 8px;
                    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                              stop:0 #f8f9fa, stop:1 white);
                    padding: 10px;
                    color: #6c757d;
                }}
                QLabel:hover {{
                    border: 2px solid #80bdff;
                    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                                              stop:0 #e7f5ff, stop:1 #f1f8ff);
                }}
            """)

        # 设置图片预览区域
        self.image_label.setAlignment(Qt.AlignCenter)

        # 设置按钮样式
        self.port_combo.setFixedHeight(30)# 串口选择框固定高度

        # 初始化控制器
        self.controller = Controller(self)

        # 连接按钮事件到控制器方法
        self.btn_mode_generate.clicked.connect(lambda: self.controller.switch_page(0))
        self.btn_mode_gallery.clicked.connect(lambda: [self.controller.switch_page(1), self.controller.load_gallery_images()])
        self.btn_admin.clicked.connect(lambda: self.controller.switch_page(2))
        self.btn_debug.clicked.connect(lambda: self.controller.switch_page(3))

        self.btn_preview.clicked.connect(self.controller.generate_image)
        self.btn_generate.clicked.connect(self.controller.send_latest_gcode)
        self.btn_confirm.clicked.connect(self.controller.on_confirm)
        self.btn_debug_load.clicked.connect(self.controller.load_debug_settings)
        self.btn_debug_save.clicked.connect(self.controller.save_debug_settings)
        self.btn_debug_regen.clicked.connect(self.controller.regenerate_debug_gcode)
        self.btn_debug_generation_root_dir.clicked.connect(self.controller.choose_debug_generation_root_dir)
        self.btn_debug_apply_generation_root.clicked.connect(self.controller.apply_debug_generation_root)
        self.btn_debug_workflow_path.clicked.connect(self.controller.choose_debug_workflow_path)
        self.btn_debug_image_dir.clicked.connect(self.controller.choose_debug_image_dir)
        self.btn_debug_gcode_dir.clicked.connect(self.controller.choose_debug_gcode_dir)
        self.btn_debug_preview_dir.clicked.connect(self.controller.choose_debug_preview_dir)
        self.btn_debug_backend_log_dir.clicked.connect(self.controller.choose_debug_backend_log_dir)
        self.btn_debug_gallery_image_dir.clicked.connect(self.controller.choose_debug_gallery_image_dir)
        self.btn_debug_gallery_result_dir.clicked.connect(self.controller.choose_debug_gallery_result_dir)
        self.debug_e_factor.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_z_up.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_z_down.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_material_ml_per_e_mm.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_material_price_yuan_per_ml.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_machine_price_yuan_per_min.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_base_service_fee_yuan.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_serial_line_overhead_sec.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_reset_overhead_sec.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_image_number.valueChanged.connect(self.controller.update_debug_summary)
        self.debug_generation_root_dir.textChanged.connect(self.controller.update_debug_summary)
        self.debug_comfyui_url.textChanged.connect(self.controller.update_debug_summary)
        self.debug_workflow_path.textChanged.connect(self.controller.update_debug_summary)
        self.debug_image_dir.textChanged.connect(self.controller.update_debug_summary)
        self.debug_gcode_dir.textChanged.connect(self.controller.update_debug_summary)
        self.debug_preview_dir.textChanged.connect(self.controller.update_debug_summary)
        self.debug_backend_log_dir.textChanged.connect(self.controller.update_debug_summary)
        self.debug_gallery_image_dir.textChanged.connect(self.controller.update_debug_summary)
        self.debug_gallery_result_dir.textChanged.connect(self.controller.update_debug_summary)

        # 连接串口按钮事件
        self.btn_refresh.clicked.connect(self.controller.refresh_ports)
        self.btn_connect.clicked.connect(self.controller.connect_port)

        # 连接图库尺寸选择事件
        self.gallery_size_combo.currentIndexChanged.connect(self.controller.on_gallery_size_changed)

    # ===== 页面切换 =====



if __name__ == '__main__':
    app = QApplication(sys.argv)
    app.setStyle("Fusion")
    win = MainWindow()
    win.show()
    sys.exit(app.exec_())
