"""The three pilot cases use the product's actual creation, workbench and slice routes."""
from __future__ import annotations

from hashlib import file_digest
import json
from pathlib import Path
import re
from time import monotonic, sleep
from xml.etree import ElementTree
from zipfile import ZipFile

import qa
from runner import Blocked, Failed


ACTION_EXPECT = {
    "creation.open_smart": {"creation.smart_input_ready"},
    "creation.open_advanced": {"creation.advanced_input_ready"},
    "creation.switch_smart_and_back": {"creation.both_modes_remain_usable"},
    "application.close_main_window": {"application.exit_zero"},
    "creation.open_saved_model": {"creation.preview_shows_fixture_model"},
    "creation.enter_workbench": {"workbench.active_model_matches_fixture"},
    "workbench.run_model_check": {"workbench.check_finishes_on_same_model", "creation.no_new_generation"},
    "slicing.open_project": {"slicing.project_matches_fixture"},
    "slicing.slice_plate": {"slicing.preview_matches_fixture"},
    "slicing.export_gcode": {"slicing.gcode_matches_fixture"},
}


def supports(case):
    return case["profile"] == "offline" and all(ACTION_EXPECT.get(step["action"]) == set(step["expect"])
                                                for step in case["steps"])


def hash_file(path):
    with path.open("rb") as stream:
        return file_digest(stream, "sha256").hexdigest()


def project_values(path):
    with ZipFile(path) as archive:
        model = ElementTree.fromstring(archive.read("Metadata/model_settings.config"))
        config = json.loads(archive.read("Metadata/project_settings.config"))
    if config.get("post_process") or config.get("slicing_pipeline_plugin"):
        raise Blocked("固定项目包含额外的切片插件或后处理脚本")
    return {"plates": len(model.findall("plate")), "objects": len(model.findall("object")),
            "slots": sorted({int(row.get("value")) for row in model.iter("metadata")
                             if row.get("key") == "extruder" and row.get("value")})}


def verify_binding(case, sample, fixture):
    profile = sample / "profile"
    if not profile.is_dir() or not list(profile.glob("*.conf")):
        raise Blocked("样本缺少隔离的 Orca 测试配置")
    if case["fixture_definition"]["kind"] == "local-history":
        source_id = fixture.get("task_id", "")
        group_id = fixture.get("group_id", "")
        pattern = r"[a-f0-9]{8}(?:-[a-f0-9]{4}){3}-[a-f0-9]{12}"
        if not all(isinstance(key, str) and re.fullmatch(pattern, key) for key in (source_id, group_id)):
            raise Blocked("样本缺少明确的历史任务或套图 ID")
        model = qa.contained_file(profile, f"models/downloads/orcaslicer-ai-{source_id}.glb")
        if hash_file(model) != fixture["model_sha256"]:
            raise Blocked("历史资产摘要不匹配")
        qa.contained_file(profile, f"models/advanced-multiview/{group_id}/model-plans/{source_id}.json")
    if case["fixture_definition"]["kind"] == "local-project":
        project = qa.contained_file(sample, fixture["project"])
        if project.suffix.lower() != ".3mf" or project_values(project) != {key: fixture[key] for key in ("plates", "objects", "slots")}:
            raise Blocked("多色 3MF 的盘、对象数或耗材槽位与样本不符")


def gcode_values(path):
    payload = path.read_bytes()
    text = payload.decode("utf-8", errors="replace")
    return {"bytes": len(payload), "sha256": hash_file(path),
            "layers": len(re.findall(r"^;\s*(?:CHANGE_LAYER|LAYER_CHANGE)\b", text, re.M)),
            "tools": sorted({int(x) for x in re.findall(r"^T(\d+)(?=\s|;|$)", text, re.M)})}


class Pilot:
    def __init__(self, app, fixture, sample):
        self.app, self.fixture, self.sample = app, fixture, sample
        self.operations = dict(zip(ACTION_EXPECT, (self.smart, self.advanced, self.round_trip, self.close,
            self.open_saved, self.handoff, self.model_check, self.open_project, self.slice_plate, self.export)))

    def step(self, action, expect):
        if ACTION_EXPECT.get(action) != set(expect):
            raise Blocked(f"驱动与断言定义不一致 · {action}")
        return self.operations[action]()

    def smart(self):
        self.app.locate("智能模式")
        self.app.click("智能模式")
        self.app.locate("上传图片", kinds=("Text",))
        self.app.locate("描述词", kinds=("Text",))
        return "智能模式显示上传、描述输入和模式切换"

    def advanced(self):
        self.app.click("高级模式")
        self.app.locate("新建创作")
        self.app.locate("描述词", kinds=("Text",))
        return "高级模式显示新建创作和描述输入"

    def round_trip(self):
        self.smart()
        self.app.capture("smart-return")
        self.advanced()
        return "切回智能并再次进入高级，两页均显示对应创作输入"

    def close(self):
        self.app.close_request()
        deadline = monotonic() + 15
        while (code := self.app.exit_code) is None and monotonic() < deadline:
            sleep(0.3)
        if code != 0:
            raise Failed(f"空闲创作窗口关闭后未正常结束 · 退出码 {code}")
        return "从高级模式关闭当前测试进程，退出码 0"

    def task_reads(self):
        logs = self.app.profile / "log/orca-ai-sidecar.log"
        if not logs.is_file():
            return []
        event = re.compile(r'\b(GET|POST)\s+(/v1/[^\s?\"]+)')
        return [match.groups() for match in event.finditer(logs.read_text(encoding="utf-8", errors="replace"))]

    def open_saved(self):
        self.advanced()
        # The frozen profile contains precisely one group and its original 3D job.
        from windows_driver import center, rect, user32, win32gui

        card = self.app.select("advanced-history-group-" + self.fixture["group_id"])
        if card:
            self.app.click_point(center(rect(card)))
        else:
            count = self.app.locate("1 组套图", kinds=("Text",))
            left, _, _, bottom = rect(count)
            frame_left, _, frame_right, _ = win32gui.GetWindowRect(self.app.main)
            dpi = user32.GetDpiForWindow(self.app.main)
            if not dpi or left < frame_left + (frame_right - frame_left) * .65:
                raise Blocked("无法确定历史套图列表的卡片位置")
            self.app.click_point((left + round(90 * dpi / 96), bottom + round(44 * dpi / 96)))
        # AdvancedStageTabs paints its labels in one panel on this build.
        new_creation = self.app.locate("新建创作")
        left, top, right, _ = rect(new_creation)
        frame_left, frame_top, frame_right, frame_bottom = win32gui.GetWindowRect(self.app.main)
        dpi = user32.GetDpiForWindow(self.app.main)
        tab = (left + right) // 2 - round(24 * dpi / 96), top - round(37 * dpi / 96)
        if not dpi or tab[0] >= frame_left + (frame_right - frame_left) * .36 or tab[1] >= frame_top + (frame_bottom - frame_top) * .24:
            raise Blocked("无法确定高级模式的 3D 标签位置")
        self.app.click_point(tab)
        self.app.locate("3D模型选择", kinds=("Text",))
        self.app.locate("进入工作台", seconds=100)
        expected = f'/v1/orcaslicer/model-jobs/{self.fixture["task_id"]}/artifact'
        reads = self.app.wait("历史资产被读取", lambda: [path for verb, path in self.task_reads()
                                                  if verb == "GET" and path == expected], 45)
        self.app.attach("restored-asset.json", {"task": self.fixture["task_id"], "model_sha256": self.fixture["model_sha256"],
                                                "asset_reads": reads})
        self.verify_rotation()
        return f'历史 GLB 已载入并可旋转 · {self.fixture["task_id"]}'

    def verify_rotation(self):
        from PIL import ImageChops, ImageStat
        from windows_driver import win32gui, mouse

        before = self.app.image()
        if not before:
            raise Blocked("无法采集同一测试窗口的 3D 预览")
        bounds = win32gui.GetWindowRect(self.app.main)
        x, y, right, bottom = bounds
        width, height = right - x, bottom - y
        start = (x + round(width * 0.52), y + round(height * 0.47))
        end = (x + round(width * 0.59), y + round(height * 0.50))
        self.app.usable()
        hit = win32gui.WindowFromPoint(start)
        if not self.app.owned(hit) or not self.app.owned(win32gui.WindowFromPoint(end)):
            raise Blocked("3D 旋转区域被其他窗口遮挡")
        self.app.capture("history-before-rotation")
        mouse.move(coords=start)
        mouse.press(coords=start)
        try:
            sleep(0.12)
            mouse.move(coords=end)
            sleep(0.18)
        finally:
            mouse.release(coords=end)
        sleep(0.4)
        after = self.app.capture("history-rotated")
        # Compare the central model region, excluding the moving pointer and button labels.
        crop = (int(width * .410), int(height * .28), int(width * .575), int(height * .65))
        diff = ImageChops.difference(before.crop(crop), after.crop(crop)) if after else None
        if not diff or sum(ImageStat.Stat(diff).mean) < 8:
            raise Failed("拖动后 3D 模型区域未出现预期变化")

    def lineage(self):
        downloads = self.app.profile / "models/downloads"
        original = f'orcaslicer-ai-{self.fixture["task_id"]}.glb'
        out = []
        for manifest in downloads.glob("orcaslicer-ai-native-workbench-partition-*.json"):
            data = qa.load_json(manifest)
            if any(isinstance(data.get(key), str) and Path(data[key]).name == original for key in ("source_model",)):
                out.append(manifest.name)
        return out

    def handoff(self):
        self.app.click("进入工作台")
        self.app.wait("工作台自动检查完成并保留历史来源", self.lineage, 345)
        self.app.locate("检查通过", seconds=50, unique=False)
        self.app.attach("workbench-origin.json", {"job": self.fixture["task_id"], "derived_files": self.lineage()})
        return "工作台修复件的来源指向同一历史资产，自动检查通过"

    def model_check(self):
        self.app.click(("通过", "检查"), seconds=30)
        modal = self.app.window_with("保留当前模型", seconds=100)
        self.app.locate("未发现拓扑异常", hwnd=modal)
        self.app.capture("check-result")
        self.app.click("保留当前模型", hwnd=modal)
        self.app.locate("检查通过", unique=False)
        repaired = self.lineage()
        if not repaired:
            raise Failed("完成复检后缺少同源修复件")
        posts = [path for verb, path in self.task_reads() if verb == "POST" and any(
            name in path for name in ("model-jobs", "generate", "designs"))]
        self.app.attach("history-requests.json", {"derived_files": repaired, "generation_posts": posts})
        if posts:
            raise Failed("历史恢复流程意外提交了新的生成请求")
        return "复检未发现拓扑异常，工作台保留同源模型，生成请求 0 次"

    def open_project(self):
        self.app.locate("智能模式")
        self.app.key("^o")
        dialog = self.app.dialog(("选择一个文件", "Open Project"))
        project = qa.contained_file(self.sample, self.fixture["project"])
        self.app.filename(dialog, project, "项目打开")
        self.app.locate("保存工程（3MF）", seconds=45)
        from windows_driver import win32gui
        if project.stem not in win32gui.GetWindowText(self.app.main):
            raise Failed("主窗口未显示指定项目名")
        settings = project_values(project)
        self.app.attach("opened-project.json", {"filename": project.name, "sha256": hash_file(project), **settings})
        return f'主窗口打开 {project.name} · {settings["plates"]} 盘 · {settings["objects"]} 个对象 · 槽位 {settings["slots"]}'

    def slice_plate(self):
        self.app.click("Orca原生切片")
        self.app.click("开始切片")
        self.app.locate("切片完成", seconds=105, prefix=True)
        self.app.locate("去打印")
        self.move_layer_slider()
        return "Orca 原生切片完成，操作层滑块后预览有对应变化"

    def move_layer_slider(self):
        from PIL import ImageChops, ImageStat

        before = self.app.image()
        if not before:
            raise Blocked("无法采集同一测试窗口的逐层预览")
        left, top, _, _ = self.app.capture_bounds
        width, height = before.size
        pixels = before.load()
        rows = range(round(.24 * height), round(.75 * height), 2)
        columns = range(round(.93 * width), round(.985 * width))

        def yellow_support(column):
            return sum(1 for row in rows if (color := pixels[column, row])[0] >= 190
                       and color[1] >= 135 and color[2] <= 100)

        track = max(columns, key=yellow_support)
        if yellow_support(track) < len(rows) / 2:
            raise Failed("逐层预览没有可定位的垂直层滑块")
        self.app.capture("native-preview-before-slider")
        self.app.click_point((left + track, top + round(height * .54)))
        roi = (round(width * .405), round(height * .26), round(width * .68), round(height * .58))

        def changed():
            after = self.app.image()
            return (after and after.size == before.size
                    and sum(ImageStat.Stat(ImageChops.difference(before.crop(roi), after.crop(roi))).mean) >= 3)

        self.app.wait("层滑块操作后工具路径变化", changed, 10)
        self.app.capture("native-preview-layer-changed")

    def export(self):
        self.app.click("去打印")
        self.app.click("开始打印")
        modal = self.app.dialog("打印确认")
        self.app.locate(f'实际使用耗材：{len(self.fixture["slots"])} 个', hwnd=modal, contains=True)
        self.app.capture("print-confirmation")
        self.app.click(("导出到电脑...", "导出到电脑…", "导出到电脑"), hwnd=modal)
        dialog = self.app.dialog(("G-code文件另存为", "Save G-code"))
        output = self.app.directory / "native.gcode"
        self.app.filename(dialog, output, "保存")
        self.app.wait("本地 G-code 文件", lambda: output.is_file() and output.stat().st_size > 0, 30)
        result = gcode_values(output)
        self.app.attach("gcode-check.json", result)
        self.app.artifacts.append(output)
        expected_tools = [slot - 1 for slot in self.fixture["slots"]]
        if result["layers"] != self.fixture["layers"] or result["tools"] != expected_tools:
            raise Failed(f'G-code 层数或工具与预期不一致 · 实际 {result["layers"]} 层 · {result["tools"]}')
        self.app.click("逐层预览")
        return f'本地导出成功 · {result["layers"]} 层 · 工具命令 ' + "、".join(f"T{n}" for n in result["tools"])
