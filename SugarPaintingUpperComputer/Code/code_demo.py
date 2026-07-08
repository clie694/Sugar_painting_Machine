from Image_Gcode import ImageToGCode
from ComfyUI_text_to_image import ComfyUIClient
from gcode_settings import BASE_DIR, load_settings
import os
import sys
from pathlib import Path

# 获取当前编号
def get_next_number():
    number_file = BASE_DIR / "image_number.txt"
    if number_file.exists():
        with open(number_file, "r", encoding="utf-8") as f:
            current = int(f.read().strip())
        next_num = current + 1
    else:
        next_num = 1
    with open(number_file, "w", encoding="utf-8") as f:
        f.write(str(next_num))
    return next_num

def main(prompt=None, width=120, height=180, target_width_mm=None, target_height_mm=None):
    # 获取下一个编号
    image_number = get_next_number()
    print(f"当前图片编号: {image_number}")
    settings = load_settings()
    print(f"本次使用配置: comfyui={settings['comfyui_base_url']}")
    print(f"本次保存目录: image={settings['image_output_dir']}, gcode={settings['gcode_output_dir']}, preview={settings['preview_output_dir']}")
    
    #初始化
    comfy = ComfyUIClient(
        base_url=settings["comfyui_base_url"],
        #base_url="http://127.0.0.1:6006/api",  # autodl云服务器
        workflow_path=settings["workflow_path"],
        output_dir=settings["image_output_dir"]
    )
    converter = ImageToGCode()
    # 生成图片
    if prompt is None:
        prompt = "一个可爱的蜡笔小新一笔画形象，不要颜色填充，不要阴影部分，背景为纯白色，黑色线条"

    print(f"开始生成图片... (尺寸: {width}x{height})")
    image_path = comfy.generate(prompt, width=width, height=height, image_number=image_number)

    print("图片路径:", image_path)
    #生成 GCode
    gcode_save_path = image_path.replace(".png", ".txt")

    print("开始生成GCode...")
    gcode = converter.convert(
        image_path=image_path,
        save_path=gcode_save_path,
        image_number=image_number,
        target_width_mm=target_width_mm,
        target_height_mm=target_height_mm
    )
    print("GCode生成完成:", gcode_save_path)
    
    # 保存到gcode文件夹中，命名为create_gcode编号.txt
    gcode_dir = Path(settings["gcode_output_dir"])  # gcode文件夹路径
    gcode_dir.mkdir(parents=True, exist_ok=True)  # 确保gcode文件夹存在
    gcode_save_path_final = gcode_dir / f"create_gcode{image_number}.txt"
    
    with open(gcode_save_path_final, "w", encoding="utf-8", newline="") as f:
        f.write(gcode)
    print("GCode已保存到gcode文件夹:", gcode_save_path_final.as_posix())

    return gcode, image_number

if __name__ == "__main__":
    # 从命令行参数获取prompt和尺寸
    # 用法: python code_demo.py "prompt内容" [width] [height]
    prompt = None
    width = 120  # 默认宽度6cm对应的像素
    height = 180  # 默认高度9cm对应的像素

    print(f"初始参数：width={width}, height={height}, prompt={prompt}")
    
    if len(sys.argv) > 1:
        # 直接使用第一个参数作为prompt，因为UI已经正确传递了整个prompt作为单个参数
        prompt = sys.argv[1]
        print(f"收到prompt参数：{prompt}")
        
        # 检查是否有尺寸参数
        if len(sys.argv) > 2 and sys.argv[2].isdigit():
            width = int(sys.argv[2])
            print(f"收到width参数：{width}")
        if len(sys.argv) > 3 and sys.argv[3].isdigit():
            height = int(sys.argv[3])
            print(f"收到height参数：{height}")
    else:
        print("未收到命令行参数，使用默认值")

    target_width_mm = None
    target_height_mm = None
    if len(sys.argv) > 4:
        try:
            target_width_mm = float(sys.argv[4])
            print(f"收到target_width_mm参数：{target_width_mm}")
        except ValueError:
            pass
    if len(sys.argv) > 5:
        try:
            target_height_mm = float(sys.argv[5])
            print(f"收到target_height_mm参数：{target_height_mm}")
        except ValueError:
            pass

    print(f"最终使用参数：width={width}, height={height}, target_width_mm={target_width_mm}, target_height_mm={target_height_mm}")
    result, image_number = main(prompt, width=width, height=height, target_width_mm=target_width_mm, target_height_mm=target_height_mm)
    print(f"\n生成完成，图片编号: {image_number}")
    print("最终GCode内容：\n", result)
