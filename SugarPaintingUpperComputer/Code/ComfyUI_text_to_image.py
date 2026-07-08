#调取ComfyUI的API，发送需求，获得图片并保留到本地文件夹
import requests
import json
import time
import os
import secrets
from pathlib import Path

class ComfyUIClient:
    def __init__(self, base_url, workflow_path, output_dir="./outputs"):
        """
        :param base_url: ComfyUI地址 (如 http://127.0.0.1:6006/api)
        :param workflow_path: 工作流JSON路径
        :param output_dir: 本地保存目录
        """
        self.base_url = base_url.rstrip("/")
        self.active_base_url = self.base_url
        self.workflow_path = workflow_path
        self.output_dir = Path(output_dir)
        self.output_dir.mkdir(parents=True, exist_ok=True)
        self.session = requests.Session()
        # 避免 requests 读取系统代理后把本地/云端 ComfyUI 请求错误地发往代理。
        self.session.trust_env = False

    def _alternate_base_urls(self):
        seen = set()
        if self.base_url.endswith("/api"):
            candidates = [self.active_base_url]
            root_url = self.base_url[:-4].rstrip("/")
            if root_url:
                candidates.append(root_url)
        else:
            candidates = [f"{self.base_url}/api", self.active_base_url]
        for url in candidates:
            if url and url not in seen:
                seen.add(url)
                yield url

    def _request(self, method, path, **kwargs):
        last_error = None
        for base_url in self._alternate_base_urls():
            url = f"{base_url}{path}"
            try:
                response = self.session.request(method, url, timeout=30, **kwargs)
            except requests.RequestException as e:
                last_error = e
                continue
            if response.status_code == 404:
                last_error = Exception(f"{url} 返回404")
                continue
            self.active_base_url = base_url
            return response
        if last_error:
            raise ConnectionError(
                f"无法连接ComfyUI云端地址: {self.base_url}{path}\n"
                "已在程序内禁用系统代理。如果浏览器也无法打开该云端地址，"
                "请检查AutoDL/云端转发是否开启、端口是否正确、地址是否过期。\n"
                f"原始错误: {last_error}"
            ) from last_error
        raise ConnectionError(f"无法连接ComfyUI: {self.base_url}{path}")

    #加载工作流
    def load_workflow(self):
        with open(self.workflow_path, "r", encoding="utf-8") as f:
            return json.load(f)

    def _set_input_if_exists(self, workflow, node_id, input_name, value, only_plain_value=False):
        node = workflow.get(str(node_id))
        if not node:
            return False
        inputs = node.get("inputs", {})
        if input_name not in inputs:
            return False
        if only_plain_value and isinstance(inputs[input_name], list):
            return False
        inputs[input_name] = value
        return True

    def _set_random_seed(self, workflow):
        seed = secrets.randbelow(2**63 - 1)
        changed = False
        for node in workflow.values():
            if node.get("class_type") == "KSampler" and "seed" in node.get("inputs", {}):
                node["inputs"]["seed"] = seed
                changed = True
        if not changed:
            self._set_input_if_exists(workflow, "7", "seed", seed)
        return seed

    def _set_prompt(self, workflow, prompt):
        changed = False
        # 普通工作流：CLIPTextEncode 节点 6 直接接收文本。
        changed |= self._set_input_if_exists(workflow, "6", "text", prompt, only_plain_value=True)
        # 增强工作流：提示词通常经过 DF_Text -> ShowText -> promptConcat。
        changed |= self._set_input_if_exists(workflow, "27", "Text", prompt)
        changed |= self._set_input_if_exists(workflow, "23", "text_0", prompt)
        changed |= self._set_input_if_exists(workflow, "23", "text", prompt, only_plain_value=True)
        if not changed:
            raise KeyError("未找到可写入正向提示词的工作流节点，请检查 workflow JSON")

    #修改参数
    def prepare_workflow(self, prompt, width, height):
        workflow = self.load_workflow()

        model_prompt = str(prompt).strip()
        seed = self._set_random_seed(workflow)
        self._set_prompt(workflow, model_prompt)
        workflow["4"]["inputs"]["width"] = width
        workflow["4"]["inputs"]["height"] = height
        print(f"本次ComfyUI seed: {seed}")
        print(f"本次ComfyUI prompt: {model_prompt}")

        return workflow
    #提交任务
    def submit_prompt(self, workflow):
        response = self._request("POST", "/prompt", json={"prompt": workflow})

        if response.status_code != 200:
            raise Exception(f"提交失败: {response.text}")

        prompt_id = response.json()["prompt_id"]
        print(f"提交成功: {prompt_id}")
        print(f"ComfyUI API地址: {self.active_base_url}")

        return prompt_id
    #等待生成完成
    def wait_for_result(self, prompt_id, timeout=600):
        start_time = time.time()

        while True:
            if time.time() - start_time > timeout:
                raise TimeoutError("生成超时")

            res = self._request("GET", f"/history/{prompt_id}")
            data = res.json()

            if prompt_id in data:
                outputs = data[prompt_id]["outputs"]

                for node_id, output in outputs.items():
                    if "images" in output:
                        filename = output["images"][0]["filename"]
                        image_url = f"{self.active_base_url}/view?filename={filename}"

                        print(f"生成完成: {filename}")
                        return filename, image_url

            time.sleep(1)
    #下载图片
    def download_image(self, image_url, filename):
        save_path = self.output_dir / filename

        response = self.session.get(image_url, timeout=30)

        if response.status_code == 200:
            with open(save_path, "wb") as f:
                f.write(response.content)

            print(f"已保存: {save_path.as_posix()}")
            return str(save_path)
        else:
            raise Exception("下载失败")
    #一键生成
    def generate(self, prompt, width=720, height=720, image_number=None):
        workflow = self.prepare_workflow(prompt, width, height)
        prompt_id = self.submit_prompt(workflow)
        filename, image_url = self.wait_for_result(prompt_id)
        
        # 如果提供了编号，重命名文件
        if image_number is not None:
            # 获取文件扩展名
            ext = os.path.splitext(filename)[1]
            # 新的文件名
            new_filename = f"create_image{image_number}{ext}"
            new_save_path = self.output_dir / new_filename
            
            # 下载并保存为新文件名
            response = self.session.get(image_url, timeout=30)
            if response.status_code == 200:
                with open(new_save_path, "wb") as f:
                    f.write(response.content)
                print(f"已保存: {new_save_path.as_posix()}")
                return str(new_save_path)
            else:
                raise Exception("下载失败")
        else:
            local_path = self.download_image(image_url, filename)
            return local_path
