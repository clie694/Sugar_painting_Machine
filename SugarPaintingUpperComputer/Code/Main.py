from Image_Gcode import ImageToGCode
from ComfyUI_text_to_image import ComfyUIClient
from gcode_settings import load_settings
import os
def main():
    settings = load_settings()
    #初始化
    comfy = ComfyUIClient(
        base_url=settings["comfyui_base_url"],
        #base_url="172.18.104.24:8188/api",
        workflow_path=settings["workflow_path"],
        output_dir=settings["image_output_dir"]
    )
    converter = ImageToGCode()
    # 生成图片
    prompt = "一个可爱的小羊一笔画形象，不要颜色填充，不要阴影部分，背景为纯白色，黑色线条"

    print("开始生成图片...")
    image_path = comfy.generate(prompt)

    print("图片路径:", image_path)
    #生成 GCode
    gcode_save_path = image_path.replace(".jpg", ".txt")

    print("开始生成GCode...")
    gcode = converter.convert(
        image_path=image_path,
        save_path=gcode_save_path
    )
    print("GCode生成完成:", gcode_save_path)

    return gcode

if __name__ == "__main__":
    result = main()
    print("\n最终GCode内容：\n", result)
