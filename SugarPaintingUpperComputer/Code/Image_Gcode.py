# -*- coding: utf-8 -*-
import cv2
import numpy as np
import math
import os
from pathlib import Path
from scipy.interpolate import splprep, splev
from scipy.spatial.distance import euclidean
from gcode_settings import load_settings


class ImageToGCode:
    def __init__(self):
        # --- 你的固定硬件参数 (单位均为 mm) ---
        self.real_width_mm = 300.0
        self.real_height_mm = 150.0
        self.feedrate = 1500
        settings = load_settings()
        self.z_up = settings["z_up"]
        self.z_down = settings["z_down"]
        self.retract = 0.2
        self.prime = 0.2
        # E-axis travel per 1 mm of XY drawing distance.
        # Tune this by material flow: total_E ~= total_XY_path_length * e_factor.
        # Manual test sample averaged about 0.33 E/mm but was slightly underfilled.
        self.e_factor = settings["e_factor"]

        self.pixel_to_mm = 0.5
        self.margin = 10.0

    def process_sugar_art_hybrid_logic(self, image_path, min_edge_area=10):
        img = cv2.imdecode(np.fromfile(image_path, dtype=np.uint8), cv2.IMREAD_COLOR)
        if img is None: raise ValueError(f"图片读取失败: {image_path}")

        data = img.reshape((-1, 3)).astype(np.float32)
        criteria = (cv2.TERM_CRITERIA_EPS + cv2.TERM_CRITERIA_MAX_ITER, 10, 1.0)
        K = 11
        _, label, center = cv2.kmeans(data, K, None, criteria, 10, cv2.KMEANS_RANDOM_CENTERS)
        center = np.uint8(center)
        quantized = center[label.flatten()].reshape(img.shape)
        quantized2 = cv2.GaussianBlur(quantized, (3, 3), 1)
        canny_img = cv2.Canny(quantized2, 50, 150)
        nb_components, output, stats, _ = cv2.connectedComponentsWithStats(canny_img, 8)
        filtered = np.zeros_like(canny_img)
        for i in range(1, nb_components):
            if stats[i, cv2.CC_STAT_AREA] >= min_edge_area:
                filtered[output == i] = 255
        return filtered, img, quantized2

    def contours_to_paths_logic(self, edge_img, min_length=5):
        binary = np.where(edge_img > 0, 255, 0).astype(np.uint8)
        contours, _ = cv2.findContours(binary, cv2.RETR_LIST, cv2.CHAIN_APPROX_NONE)
        paths = []
        for contour in contours:
            path = contour.reshape(-1, 2)
            if len(path) < min_length: continue
            paths.append(path.astype(np.float64))
        return paths

    def douglas_peucker_gentle(self, points, epsilon=0.1):
        if len(points) <= 2: return points
        v = points[-1] - points[0]
        norm_v = np.linalg.norm(v)
        if norm_v == 0:
            dist = np.linalg.norm(points - points[0], axis=1)
        else:
            dist = np.abs(v[0] * (points[0][1] - points[:, 1]) - v[1] * (points[0][0] - points[:, 0])) / norm_v
        idx = np.argmax(dist)
        if dist[idx] > epsilon:
            left = self.douglas_peucker_gentle(points[:idx + 1], epsilon)
            right = self.douglas_peucker_gentle(points[idx:], epsilon)
            return np.vstack((left[:-1], right))
        return np.array([points[0], points[-1]])

    def simple_path_order(self, paths):
        if len(paths) <= 1: return paths
        unvisited = list(range(len(paths)))
        ordered = []
        current_point = np.array([0, 0])
        while unvisited:
            best_idx, min_d, reverse = -1, float('inf'), False
            for i in unvisited:
                d0 = euclidean(current_point, paths[i][0])
                d1 = euclidean(current_point, paths[i][-1])
                if d0 < min_d: min_d, best_idx, reverse = d0, i, False
                if d1 < min_d: min_d, best_idx, reverse = d1, i, True
            path = paths[best_idx][::-1] if reverse else paths[best_idx]
            ordered.append(path)
            current_point = path[-1]
            unvisited.remove(best_idx)
        return ordered

    def convert(
        self,
        image_path,
        save_path="output_scaled.txt",
        image_number=None,
        target_width_mm=None,
        target_height_mm=None,
    ):
        edge_img, _, quantized2 = self.process_sugar_art_hybrid_logic(image_path)
        h, w = edge_img.shape
        raw_paths = self.contours_to_paths_logic(edge_img, min_length=5)
        refined_paths = [self.douglas_peucker_gentle(p, epsilon=0.1) for p in raw_paths]

        if not refined_paths:
            print("未找到有效路径！")
            return

        if image_number is not None:
            preview_dir = Path(load_settings()["preview_output_dir"])
            preview_dir.mkdir(parents=True, exist_ok=True)
            inverted_edge = cv2.bitwise_not(edge_img)
            preview_path = preview_dir / f"preview_create_image{image_number}.png"
            cv2.imwrite(str(preview_path), inverted_edge)
            print(f"反二值化预览图已保存至: {preview_path.as_posix()}")

        all_pts = np.vstack(refined_paths)
        min_p = np.min(all_pts, axis=0)
        max_p = np.max(all_pts, axis=0)

        img_w_px = max_p[0] - min_p[0]
        img_h_px = max_p[1] - min_p[1]

        if img_w_px <= 0 or img_h_px <= 0:
            print("路径外接框无效！")
            return

        if target_width_mm is not None and target_height_mm is not None:
            target_width_mm = min(float(target_width_mm), self.real_width_mm)
            target_height_mm = min(float(target_height_mm), self.real_height_mm)
            eff_px_to_mm = min(target_width_mm / img_w_px, target_height_mm / img_h_px)
            actual_w_mm = img_w_px * eff_px_to_mm
            actual_h_mm = img_h_px * eff_px_to_mm
            origin_x = (self.real_width_mm - actual_w_mm) / 2
            origin_y = (self.real_height_mm - actual_h_mm) / 2
            print(
                f"目标主体尺寸: {target_width_mm:.1f}x{target_height_mm:.1f}mm, "
                f"实际主体尺寸: {actual_w_mm:.1f}x{actual_h_mm:.1f}mm"
            )
        else:
            current_w_mm = img_w_px * self.pixel_to_mm
            current_h_mm = img_h_px * self.pixel_to_mm
            limit_w = self.real_width_mm - 2 * self.margin
            limit_h = self.real_height_mm - 2 * self.margin

            scale_factor = 1.0
            if current_w_mm > limit_w or current_h_mm > limit_h:
                scale_factor = min(limit_w / current_w_mm, limit_h / current_h_mm)
                print(f"缩放因子: {scale_factor:.4f}")

            eff_px_to_mm = self.pixel_to_mm * scale_factor
            origin_x = self.margin
            origin_y = self.margin
        ordered_paths = self.simple_path_order(refined_paths)

        # --- 核心改进：G代码坐标转换算法加固 ---
        gcode = ["G21", "G90", "M82", f"G0 Z{self.z_up} F{self.feedrate}"]
        e_value = 0.0

        # 用于回显验证的数据
        debug_lines = []
        gcode = ["G21", "G90", "M82", f"G0 Z{self.z_up} F{self.feedrate}"]
        e_value = 0.0

        for path in ordered_paths:
            def transform(pt):
                tx = (pt[0] - min_p[0]) * eff_px_to_mm + origin_x
                ty = (max_p[1] - pt[1]) * eff_px_to_mm + origin_y
                return tx, ty

            x0, y0 = transform(path[0])
            # 移动到起点
            gcode.append(f"G0 X{x0:.3f} Y{y0:.3f} F3000")
            # 下笔
            gcode.append(f"G1 Z{self.z_down} F{self.feedrate}")

            # 起点预挤出 (prime)
            # 这里的 prime 原本是 0.2mm，按比例换算：0.2 * 3.1847
            e_value += self.prime
            gcode.append(f"G1 E{e_value:.6f} F{self.feedrate}")

            prev_pos = (x0, y0)
            for pt in path[1:]:
                tx, ty = transform(pt)
                # 计算物理移动距离 (mm)
                dist = math.sqrt((tx - prev_pos[0]) ** 2 + (ty - prev_pos[1]) ** 2)

                # 核心计算：距离 * 挤出系数
                e_value += dist * self.e_factor

                gcode.append(f"G1 X{tx:.3f} Y{ty:.3f} E{e_value:.6f} F{self.feedrate}")
                prev_pos = (tx, ty)

            # 抬笔前后的回抽 (retract)
            e_value -= self.retract
            gcode.append(f"G1 E{e_value:.6f} F{self.feedrate}")
            gcode.append(f"G0 Z{self.z_up}")

        gcode.append("G0 Z0\nG0 X0 Y0\nM30")

        return "\n".join(gcode)

        # --- 新增回显验证函数 ---
        #self.visualize_gcode_debug(debug_lines)
        #print(f"生成成功！物理尺寸: {img_w_px * eff_px_to_mm:.1f}x{img_h_px * eff_px_to_mm:.1f}mm")

    def visualize_gcode_debug(self, debug_lines):
        """
        在 300x150 的画布上回显生成的物理坐标，验证是否偏移或消失
        """
        # 创建一个代表 300mm x 150mm 场地的画布 (1mm = 2px 方便查看)
        canvas_scale = 3
        c_w = int(self.real_width_mm * canvas_scale)
        c_h = int(self.real_height_mm * canvas_scale)
        # 白色背景
        canvas = np.ones((c_h, c_w, 3), dtype=np.uint8) * 255

        # 画出 margin 边界框 (蓝色)
        m = int(self.margin * canvas_scale)
        cv2.rectangle(canvas, (m, m), (c_w - m, c_h - m), (255, 0, 0), 2)

        for line in debug_lines:
            for i in range(len(line) - 1):
                pt1 = (int(line[i][0] * canvas_scale), c_h - int(line[i][1] * canvas_scale))
                pt2 = (int(line[i + 1][0] * canvas_scale), c_h - int(line[i + 1][1] * canvas_scale))
                cv2.line(canvas, pt1, pt2, (0, 0, 255), 2)  # 红色路径

        debug_dir = Path(load_settings()["preview_output_dir"])
        debug_dir.mkdir(parents=True, exist_ok=True)
        debug_img_path = debug_dir / "gcode_verify_preview.png"
        cv2.imwrite(str(debug_img_path), canvas)
        print(f"验证图已保存至: {debug_img_path.as_posix()} (红色为路径，蓝色为安全边界)")
