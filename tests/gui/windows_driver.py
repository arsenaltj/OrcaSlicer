"""Windows-only window driver for one sandboxed Orca test process."""
from __future__ import annotations

import ctypes
from ctypes import wintypes
import os
from pathlib import Path
import re
import subprocess
from time import monotonic, sleep

from runner import Blocked, Failed
import qa


user32 = ctypes.WinDLL("user32", use_last_error=True)
user32.SetProcessDpiAwarenessContext.argtypes = (wintypes.HANDLE,)
user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
user32.OpenInputDesktop.argtypes = (wintypes.DWORD, wintypes.BOOL, wintypes.DWORD)
user32.OpenInputDesktop.restype = wintypes.HANDLE
user32.CloseDesktop.argtypes = (wintypes.HANDLE,)
user32.GetUserObjectInformationW.argtypes = (wintypes.HANDLE, ctypes.c_int, wintypes.LPVOID, wintypes.DWORD,
                                          ctypes.POINTER(wintypes.DWORD))
user32.IsHungAppWindow.argtypes = (wintypes.HWND,)
user32.IsHungAppWindow.restype = wintypes.BOOL
user32.GetDpiForWindow.argtypes = (wintypes.HWND,)
user32.GetDpiForWindow.restype = wintypes.UINT


class GuiThreadInfo(ctypes.Structure):
    _fields_ = [("cbSize", wintypes.DWORD), ("flags", wintypes.DWORD),
                ("hwndActive", wintypes.HWND), ("hwndFocus", wintypes.HWND),
                ("hwndCapture", wintypes.HWND), ("hwndMenuOwner", wintypes.HWND),
                ("hwndMoveSize", wintypes.HWND), ("hwndCaret", wintypes.HWND), ("rcCaret", wintypes.RECT)]


user32.GetGUIThreadInfo.argtypes = (wintypes.DWORD, ctypes.POINTER(GuiThreadInfo))
user32.GetGUIThreadInfo.restype = wintypes.BOOL

import pywintypes
import win32api
import win32con
import win32event
import win32gui
import win32job
import win32process
from PIL import ImageGrab
from pywinauto import Desktop, keyboard, mouse
from pywinauto.uia_defines import NoPatternInterfaceError


POLL = 0.4


def require_desktop() -> None:
    desktop = user32.OpenInputDesktop(0, False, 0x0001)
    if not desktop:
        raise Blocked("Windows 交互桌面不可访问")
    try:
        name = ctypes.create_unicode_buffer(128)
        needed = wintypes.DWORD()
        if not user32.GetUserObjectInformationW(desktop, 2, name, ctypes.sizeof(name), ctypes.byref(needed)):
            raise Blocked("Windows 交互桌面不可识别")
        if name.value.casefold() != "default":
            raise Blocked("Windows 交互桌面已锁定或处于系统提示")
    finally:
        user32.CloseDesktop(desktop)


def in_rect(point, bounds):
    x, y = point
    left, top, right, bottom = bounds
    return left <= x < right and top <= y < bottom


def center(bounds):
    left, top, right, bottom = bounds
    return (left + right) // 2, (top + bottom) // 2


def rect(element):
    value = element.rectangle()
    return value.left, value.top, value.right, value.bottom


class WindowsApp:
    def __init__(self, executable: Path, profile: Path, evidence: Path):
        self.executable, self.profile, self.directory = executable, profile, evidence
        self.job = self.process = self.pid = self.main = None
        self.driver = Desktop(backend="uia")
        self.artifacts = []
        self.capture_bounds = None

    def __enter__(self):
        self.job = win32job.CreateJobObject(None, "")
        settings = win32job.QueryInformationJobObject(self.job, win32job.JobObjectExtendedLimitInformation)
        settings["BasicLimitInformation"]["LimitFlags"] |= win32job.JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        win32job.SetInformationJobObject(self.job, win32job.JobObjectExtendedLimitInformation, settings)
        return self

    def __exit__(self, *unused):
        if self.job:
            self.job.Close()
        if self.process:
            self.process.Close()

    @property
    def exit_code(self):
        if self.process and win32event.WaitForSingleObject(self.process, 0) == win32event.WAIT_OBJECT_0:
            return win32process.GetExitCodeProcess(self.process)
        return None

    def start(self):
        env = {key: value for key, value in os.environ.items() if not key.upper().startswith(
            ("ORCASLICER_AI_", "TRIPO_", "YOYOCLAW_", "HY3D_", "HONOR_AI_"))}
        env["ORCASLICER_AI_OUTPUT_DIR"] = str(self.profile / "models")
        args = subprocess.list2cmdline([str(self.executable), "--datadir", str(self.profile)])
        self.process, thread, self.pid, _ = win32process.CreateProcess(str(self.executable), args, None, None,
            False, win32con.CREATE_SUSPENDED | win32con.CREATE_UNICODE_ENVIRONMENT, env,
            str(self.executable.parent), win32process.STARTUPINFO())
        try:
            win32job.AssignProcessToJobObject(self.job, self.process)
            win32process.ResumeThread(thread)
        except pywintypes.error as error:
            win32api.TerminateProcess(self.process, 1)
            raise Blocked(f"无法隔离测试进程 · {error.winerror}") from error
        finally:
            thread.Close()
        qa.write_json(self.directory / "launch.json", {"pid": self.pid, "exe": str(self.executable),
                                                        "profile": str(self.profile)})
        self.artifacts.append(self.directory / "launch.json")
        self.main = self.wait("Orca 主窗口", self.find_main, 45)
        self.usable()

    def owned(self, handle):
        try:
            return handle and win32gui.IsWindow(handle) and win32process.GetWindowThreadProcessId(handle)[1] == self.pid
        except pywintypes.error:
            return False

    def windows(self):
        handles = []
        win32gui.EnumWindows(lambda hwnd, rows: rows.append(hwnd) or True, handles)
        return [hwnd for hwnd in handles if self.owned(hwnd) and win32gui.IsWindowVisible(hwnd)]

    def find_main(self):
        return next((hwnd for hwnd in self.windows() if win32gui.GetWindowText(hwnd).endswith(self.executable.stem)
            and not win32gui.GetWindow(hwnd, win32con.GW_OWNER)), None)

    def wait(self, label, predicate, seconds=20):
        deadline = monotonic() + seconds
        while True:
            code = self.exit_code
            if code is not None:
                raise Failed(f"测试应用提前退出 · 退出码 {code} · 等待 {label}")
            require_desktop()
            if self.main and not self.owned(win32gui.GetForegroundWindow()):
                raise Blocked("等待期间测试实例失去前台")
            if value := predicate():
                return value
            if monotonic() >= deadline:
                if self.main and user32.IsHungAppWindow(self.main):
                    raise Failed(f"主窗口未响应 · 等待 {label} 超过 {seconds} 秒")
                if self.main and not win32gui.IsWindowEnabled(self.main):
                    raise Blocked(f"有弹窗仍未关闭 · 等待 {label} 超过 {seconds} 秒")
                raise Failed(f"等待 {label} 超过 {seconds} 秒")
            sleep(POLL)

    def usable(self, hwnd=None):
        require_desktop()
        if (code := self.exit_code) is not None:
            raise Failed(f"测试应用提前退出 · 退出码 {code}")
        target = hwnd or self.main
        if not self.owned(target):
            raise Blocked("测试窗口不存在或进程身份已改变")
        if user32.IsHungAppWindow(target):
            raise Failed("测试窗口未响应")
        front = win32gui.GetForegroundWindow()
        if not self.owned(front):
            raise Blocked("测试实例失去前台 · 可能存在系统弹窗或其他程序占用桌面")
        if not win32gui.IsWindowEnabled(target):
            raise Blocked("测试窗口被未登记的弹窗阻塞")
        return target

    def elements(self, hwnd=None):
        handle = hwnd or self.main
        if not self.owned(handle) or user32.IsHungAppWindow(handle):
            return []
        try:
            return self.driver.window(handle=handle).wrapper_object().descendants()
        except (pywintypes.error, RuntimeError):
            if not self.owned(handle):
                return []
            raise

    def select(self, names, *, hwnd=None, kinds=(), prefix=False, contains=False, unique=True):
        if isinstance(names, str):
            names = (names,)
        handle = hwnd or self.main
        if not self.owned(handle):
            return None
        bounds = win32gui.GetWindowRect(handle)
        matches = []
        for element in self.elements(handle):
            info = element.element_info
            text = info.name.strip()
            name_matches = (any(name in text for name in names) if contains else
                            text.startswith(names) if prefix else text in names)
            if (name_matches and (not kinds or info.control_type in kinds)
                    and info.visible and in_rect(center(rect(element)), bounds)):
                matches.append(element)
        if unique and len(matches) > 1:
            raise Blocked(f"控件定位重复 · {names}")
        return matches[0] if matches else None

    def locate(self, names, *, hwnd=None, kinds=(), seconds=20, prefix=False, contains=False, unique=True):
        return self.wait(names, lambda: self.select(names, hwnd=hwnd, kinds=kinds, prefix=prefix, contains=contains,
                                                      unique=unique), seconds)

    def window_with(self, name, seconds=20):
        def find():
            return next((handle for handle in self.windows() if self.select(name, hwnd=handle)), None)
        return self.wait(name, find, seconds)

    def click(self, names, *, hwnd=None, kinds=("Button", "Pane", "TabItem"), seconds=20, prefix=False):
        item = self.locate(names, hwnd=hwnd, kinds=kinds, seconds=seconds, prefix=prefix)
        self.click_point(center(rect(item)), hwnd)

    def click_point(self, point, hwnd=None):
        target = self.usable(hwnd)
        hit = win32gui.WindowFromPoint(point)
        if not self.owned(hit) or win32gui.GetAncestor(hit, win32con.GA_ROOT) != target:
            raise Blocked("目标位置被其他窗口遮挡")
        mouse.click(coords=point)

    def key(self, keys, hwnd=None):
        target = self.usable(hwnd)
        if win32gui.GetForegroundWindow() != target:
            raise Blocked("键盘焦点未落在目标窗口")
        keyboard.send_keys(keys, pause=0.04, vk_packet=False)

    def dialog(self, names, seconds=20):
        if isinstance(names, str):
            names = (names,)
        return self.wait(names, lambda: next((hwnd for hwnd in self.windows() if hwnd != self.main
            and any(text in win32gui.GetWindowText(hwnd) for text in names)), None), seconds)

    def filename(self, dialog, path, verb):
        def filename_box():
            named = self.select(("文件名(N):", "文件名", "File name:", "File name"), hwnd=dialog, kinds=("Edit",))
            if named:
                return named
            info = GuiThreadInfo(cbSize=ctypes.sizeof(GuiThreadInfo))
            thread, _ = win32process.GetWindowThreadProcessId(dialog)
            if user32.GetGUIThreadInfo(thread, ctypes.byref(info)):
                focus = info.hwndFocus
                if self.owned(focus) and win32gui.GetAncestor(focus, win32con.GA_ROOT) == dialog:
                    if win32gui.GetClassName(focus) == "Edit":
                        return self.driver.window(handle=focus).wrapper_object()
            editors = []

            def collect(handle, _):
                if win32gui.IsWindowVisible(handle) and win32gui.GetClassName(handle) == "Edit":
                    current = handle
                    while current and current != dialog:
                        if win32gui.GetDlgCtrlID(current) == 1148:
                            editors.append(handle)
                            break
                        current = win32gui.GetParent(current)
                return True

            win32gui.EnumChildWindows(dialog, collect, None)
            if len(editors) == 1:
                return self.driver.window(handle=editors[0]).wrapper_object()
            return None

        box = self.wait("文件名输入框", filename_box, 12)
        self.usable(dialog)
        try:
            box.set_edit_text(str(path))
        except (NoPatternInterfaceError, AttributeError) as error:
            raise Blocked("文件名输入框不支持值写入") from error
        if box.get_value() != str(path):
            raise Blocked("文件名输入框未接受指定路径")
        self.click_point(center(rect(box)), dialog)
        self.key("{ENTER}", dialog)
        self.wait(f"{verb}对话框关闭", lambda: not win32gui.IsWindow(dialog), 20)

    def image(self, hwnd=None):
        target = hwnd or self.main
        if not self.owned(target):
            return None
        if not self.owned(win32gui.GetForegroundWindow()):
            return None
        bounds = wintypes.RECT()
        if ctypes.windll.dwmapi.DwmGetWindowAttribute(target, 9, ctypes.byref(bounds), ctypes.sizeof(bounds)):
            return None
        left, top, right, bottom = bounds.left, bounds.top, bounds.right, bounds.bottom
        bounds = (left, top, right, bottom)
        if right - left < 100 or bottom - top < 90:
            return None
        if not all(self.owned(win32gui.WindowFromPoint(point)) for point in (
                (left + 18, top + 18), (right - 18, top + 18), (left + 18, bottom - 18),
                (right - 18, bottom - 18), center(bounds))):
            return None
        self.capture_bounds = bounds
        return ImageGrab.grab(bbox=bounds, all_screens=True).convert("RGB")

    def capture(self, name):
        shot = self.image()
        if shot:
            path = self.directory / (name + ".jpeg")
            thumbnail = shot.copy()
            thumbnail.thumbnail((1440, 960))
            thumbnail.save(path, quality=86)
            self.artifacts.append(path)
        return shot

    def attach(self, name, content):
        path = self.directory / name
        qa.write_json(path, content)
        self.artifacts.append(path)

    def evidence(self, number, status, detail, root):
        tag = f"step-{number:02d}-{status}"
        self.capture(tag)
        self.attach(tag + ".json", {"detail": detail, "app_pid": self.pid, "exit_code": self.exit_code})
        if status != "passed":
            observations = []
            for hwnd in self.windows():
                observations.append({"window": win32gui.GetWindowText(hwnd), "enabled": bool(win32gui.IsWindowEnabled(hwnd))})
            self.attach(tag + "-windows.json", observations)
            log = self.directory / (tag + "-application.log")
            log_names = [*sorted((self.profile / "log").glob("debug*.log.0")), self.profile / "log/orca-ai-sidecar.log"]
            lines = []
            for path in log_names:
                if path.is_file():
                    with path.open("rb") as stream:
                        stream.seek(max(0, path.stat().st_size - 24000))
                        tail = stream.read().decode("utf-8", errors="replace").replace("\x00", "")
                    lines.extend(line[:400] for line in tail.splitlines() if re.search(
                        r"(?i)\b(error|warning|fatal|repair|slic(?:ed|ing)|artifact)\b", line)
                        and not re.search(r"(?i)\b(token|credential|api.?key|authorization|prompt|https?://)\b", line))
            if lines:
                qa.write_text(log, "\n".join(lines[-35:]) + "\n")
                self.artifacts.append(log)
        attachments, self.artifacts = self.artifacts, []
        return [path.relative_to(root).as_posix() for path in attachments]

    def close_request(self):
        self.usable()
        win32gui.PostMessage(self.main, win32con.WM_CLOSE, 0, 0)

    def clean_close(self):
        if self.exit_code is not None:
            return "测试实例已正常退出" if self.exit_code == 0 else f"测试实例已退出 · 退出码 {self.exit_code}"
        if not self.owned(self.main):
            return "未找到可关闭的测试窗口"
        try:
            self.close_request()
            deadline = monotonic() + 16
            dismissed = set()
            while monotonic() < deadline:
                if (code := self.exit_code) is not None:
                    return "测试实例已正常退出" if code == 0 else f"测试实例已退出 · 退出码 {code}"
                require_desktop()
                front = win32gui.GetForegroundWindow()
                if front != self.main and self.owned(front) and front not in dismissed:
                    title = win32gui.GetWindowText(front)
                    for marker, button in (("保存", ("否", "不保存")), ("未保存的更改", ("放弃", "Discard"))):
                        if marker in title:
                            if item := self.select(button, hwnd=front, kinds=("Button", "Pane")):
                                self.click_point(center(rect(item)), front)
                                dismissed.add(front)
                                break
                sleep(POLL)
        except (Blocked, Failed, pywintypes.error) as error:
            return f"测试实例清理被阻塞 · {error}"
        return "测试实例未在清理时限内退出"
