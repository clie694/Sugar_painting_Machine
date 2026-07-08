import json
import sys
from pathlib import Path


def get_app_dir():
    if getattr(sys, "frozen", False):
        return Path(sys.executable).resolve().parent
    return Path(__file__).resolve().parent


BASE_DIR = get_app_dir()
SETTINGS_PATH = BASE_DIR / "gcode_settings.json"

DEFAULT_SETTINGS = {
    "e_factor": 0.38,
    "z_up": 53.0,
    "z_down": 65.0,
    "material_ml_per_e_mm": 0.01,
    "material_price_yuan_per_ml": 0.2,
    "machine_price_yuan_per_min": 0.1,
    "base_service_fee_yuan": 0.0,
    "serial_line_overhead_sec": 0.02,
    "reset_overhead_sec": 5.0,
    "comfyui_base_url": "http://127.0.0.1:8000/api",
    "generation_root_dir": str(BASE_DIR),
    "workflow_path": str(BASE_DIR.parent / "workflow" / "image_z_image_turbo_fun_union_controlnet.json"),
    "image_output_dir": str(BASE_DIR / "Cus_images"),
    "gcode_output_dir": str(BASE_DIR / "Cus_Gcode"),
    "preview_output_dir": str(BASE_DIR / "preview"),
    "backend_log_dir": str(BASE_DIR / "logs"),
    "gallery_image_dir": str(BASE_DIR.parent / "Cus_images"),
    "gallery_result_dir": str(BASE_DIR.parent / "Cus_output"),
}

FLOAT_KEYS = {
    "e_factor",
    "z_up",
    "z_down",
    "material_ml_per_e_mm",
    "material_price_yuan_per_ml",
    "machine_price_yuan_per_min",
    "base_service_fee_yuan",
    "serial_line_overhead_sec",
    "reset_overhead_sec",
}
STRING_KEYS = {"comfyui_base_url"}
PATH_KEYS = {
    "generation_root_dir",
    "workflow_path",
    "image_output_dir",
    "gcode_output_dir",
    "preview_output_dir",
    "backend_log_dir",
    "gallery_image_dir",
    "gallery_result_dir",
}


def _normalize_path(value):
    path = Path(str(value)).expanduser()
    if not path.is_absolute():
        path = BASE_DIR / path
    return path.as_posix()


def load_settings():
    settings = DEFAULT_SETTINGS.copy()
    if SETTINGS_PATH.exists():
        try:
            data = json.loads(SETTINGS_PATH.read_text(encoding="utf-8"))
            for key in FLOAT_KEYS:
                if key in data:
                    settings[key] = float(data[key])
            for key in STRING_KEYS:
                if key in data and str(data[key]).strip():
                    settings[key] = str(data[key]).strip()
            for key in PATH_KEYS:
                if key in data and str(data[key]).strip():
                    settings[key] = _normalize_path(data[key])
        except (OSError, ValueError, TypeError):
            pass
    return settings


def save_settings(settings):
    data = load_settings()
    for key in FLOAT_KEYS:
        if key in settings:
            data[key] = float(settings[key])
    for key in STRING_KEYS:
        if key in settings and str(settings[key]).strip():
            data[key] = str(settings[key]).strip()
    for key in PATH_KEYS:
        if key in settings and str(settings[key]).strip():
            data[key] = _normalize_path(settings[key])
    SETTINGS_PATH.write_text(
        json.dumps(data, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )
    return data
