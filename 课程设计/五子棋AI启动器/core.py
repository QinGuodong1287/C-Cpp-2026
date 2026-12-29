from enum import Enum
import threading
import subprocess
import os
import sys
import queue
from typing import Self

from constants import *

PIPE_BASE_NAME_CORE_INPUT = f"{APP_BASE_NAME}_core_input"
PIPE_BASE_NAME_CORE_OUTPUT = f"{APP_BASE_NAME}_core_output"
PIPE_BASE_NAME_CORE_ERROR = f"{APP_BASE_NAME}_core_error"
if sys.platform == "win32":
    PIPE_NAME_CORE_INPUT = fr"\\.\pipe\{PIPE_BASE_NAME_CORE_INPUT}"
    PIPE_NAME_CORE_OUTPUT = fr"\\.\pipe\{PIPE_BASE_NAME_CORE_OUTPUT}"
    PIPE_NAME_CORE_ERROR = fr"\\.\pipe\{PIPE_BASE_NAME_CORE_ERROR}"
else:
    PIPE_NAME_CORE_INPUT = PIPE_BASE_NAME_CORE_INPUT
    PIPE_NAME_CORE_OUTPUT = PIPE_BASE_NAME_CORE_OUTPUT
    PIPE_NAME_CORE_ERROR = PIPE_BASE_NAME_CORE_ERROR

class ComMode(Enum):
    CONSOLE = 0
    WIN32_PIPE = 1
    LINUX_PIPE = 2
    MACOS_PIPE = 3

class Core:
    def __init__(self):
        self.error_string = ""
        self.core_path = os.path.join(os.path.dirname(__file__), "AI_core.exe")
        self.core_thread = None
        self.reply_queue = queue.Queue()
        self.sending_queue = queue.Queue()
        self.stdout_lines = queue.Queue()
        self.stderr_lines = queue.Queue()
        self.core_exited = threading.Event()

    def start(self):
        self.core_thread = threading.Thread(target=self.core_procedure)
        while True:
            try:
                self.reply_queue.get_nowait()
                self.reply_queue.task_done()
            except queue.Empty:
                break
        while True:
            try:
                self.sending_queue.get_nowait()
                self.sending_queue.task_done()
            except queue.Empty:
                break
        while True:
            try:
                self.stdout_lines.get_nowait()
                self.stdout_lines.task_done()
            except queue.Empty:
                break
        while True:
            try:
                self.stderr_lines.get_nowait()
                self.stderr_lines.task_done()
            except queue.Empty:
                break
        self.core_exited.clear()
        self.core_thread.start()

    def core_procedure(self):
        if not os.path.exists(self.core_path):
            # core_path = self.tool_window.ask_for_core_path()
            self.reply_queue.put(SIGNAL_ASK_FOR_CORE_PATH)
            self.core_path = self.sending_queue.get()
            self.sending_queue.task_done()
        if not os.path.exists(self.core_path):
            self.reply_error("找不到AI核心可执行程序，无法启动。")
            return
        args = [self.core_path]
        if sys.platform == "win32":
            input_pipe, output_pipe, error_pipe = self.create_pipe()
            if input_pipe:
                args.append("-input_pipe")
                args.append(PIPE_NAME_CORE_INPUT)
            if output_pipe:
                args.append("-output_pipe")
                args.append(PIPE_NAME_CORE_OUTPUT)
            if error_pipe:
                args.append("-error_pipe")
                args.append(PIPE_NAME_CORE_ERROR)
        try:
            if sys.platform == "win32":
                AI_core = subprocess.Popen(args)
            else:
                AI_core = subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            if sys.platform == "win32":
                import win32pipe
                if input_pipe:
                    win32pipe.ConnectNamedPipe(input_pipe, None)
                if output_pipe:
                    win32pipe.ConnectNamedPipe(output_pipe, None)
                    out = output_pipe
                    out_com_mode = ComMode.WIN32_PIPE
                else:
                    out = AI_core.stdout
                    out_com_mode = ComMode.CONSOLE
                if error_pipe:
                    win32pipe.ConnectNamedPipe(error_pipe, None)
                    err = error_pipe
                    err_com_mode = ComMode.WIN32_PIPE
                else:
                    err = AI_core.stderr
                    err_com_mode = ComMode.WIN32_PIPE
            else:
                out = AI_core.stdout
                out_com_mode = ComMode.CONSOLE
                err = AI_core.stderr
                err_com_mode = ComMode.CONSOLE
            threading.Thread(target=self.io_handler, args=(out, self.stdout_lines, out_com_mode)).start()
            threading.Thread(target=self.io_handler, args=(err, self.stderr_lines, err_com_mode)).start()
        except Exception as e:
            self.reply_error(str(e))
            return
        if sys.platform == "win32" and input_pipe:
            import win32file
            def write(data: str):
                nonlocal input_pipe
                win32file.WriteFile(input_pipe, data.encode())
        else:
            def write(data: str):
                nonlocal AI_core
                AI_core.stdin.write(data.encode())
                AI_core.stdin.flush()
        self.reply_queue.put(SIGNAL_CORE_STARTED)
        try:
            self.reply_queue.put(SIGNAL_CHESS_ROLE)
            AI_chess_role = self.sending_queue.get().strip()
            self.sending_queue.task_done()
            write(AI_chess_role + '\n')
            AI_core_reply, AI_core_error = self.read()
            if AI_core_error:
                self.reply_error(AI_core_error.strip())
                return
            self.reply_queue.put(SIGNAL_CORE_READY)
            if AI_chess_role == 'B':
                self.reply_queue.put(SIGNAL_CORE_DECISION)
                self.reply_queue.put(AI_core_reply.strip())
            else:
                # write(self.sending_queue.get() + '\n')
                # self.sending_queue.task_done()
                pass
            while True:
                player_decision = self.sending_queue.get()
                self.sending_queue.task_done()
                if player_decision == SIGNAL_GAME_END or player_decision.strip() == "-1 -1":
                    write("-1 -1\n")
                    break
                # (AI_core_reply, AI_core_error) = AI_core.communicate('\n'.join((player_decision.strip(), '')).encode())
                # AI_core.stdin.write((player_decision + '\n').encode())
                # AI_core.stdin.flush()
                write(player_decision + '\n')
                AI_core_reply, AI_core_error = self.read()
                if AI_core_error:
                    self.reply_error(AI_core_error.strip())
                    break
                self.reply_queue.put(SIGNAL_CORE_DECISION)
                self.reply_queue.put(AI_core_reply.strip())
            AI_core_return_code = AI_core.wait()
            self.reply_queue.put(SIGNAL_CORE_RETURN_CODE)
            self.reply_queue.put(AI_core_return_code)
        finally:
            self.core_exited.set()
            if sys.platform == "win32":
                self.close_pipe(input_pipe, output_pipe, error_pipe)

    def io_handler(self, io_, q, com_mode: ComMode):
        if com_mode == ComMode.WIN32_PIPE:
            import win32file, pywintypes
            import io
            buffer = io.BytesIO()
            while not self.core_exited.is_set():
                try:
                    data = win32file.ReadFile(io_, 1)[1]
                    if data == b'\n':
                        buffer.write(data)
                        length = buffer.seek(0, io.SEEK_CUR)
                        buffer.seek(0, io.SEEK_SET)
                        q.put(buffer.read(length).strip())
                        buffer.seek(0, io.SEEK_SET)
                    else:
                        buffer.write(data)
                except pywintypes.error as e:
                    if e.args[0] == 109: # Pipe is closed.
                        break
                    else:
                        raise
            buffer.close()
        else:
            while not self.core_exited.is_set():
                q.put(io_.readline())

    @staticmethod
    def read_nowait(q: queue.Queue) -> str:
        try:
            data = q.get_nowait().decode()
            q.task_done()
        except queue.Empty:
            data = ""
        return data

    def read(self) -> tuple:
        out = b""
        err = b""
        while not self.core_exited.is_set() and not out and not err:
            try:
                out = self.stdout_lines.get_nowait()
                self.stdout_lines.task_done()
            except queue.Empty:
                pass
            try:
                err = self.stderr_lines.get_nowait()
                self.stderr_lines.task_done()
            except queue.Empty:
                pass
        return (out.decode(), err.decode())

    def reply_error(self, error_string: str):
        self.error_string = error_string
        self.reply_queue.put(SIGNAL_CORE_ERROR)
        self.reply_queue.put(error_string)

    """(input_pipe, output_pipe, error_pipe)"""
    def create_pipe(self):
        if sys.platform == "win32":
            import win32pipe, pywintypes
            try:
                input_pipe = win32pipe.CreateNamedPipe(
                    PIPE_NAME_CORE_INPUT,
                    win32pipe.PIPE_ACCESS_OUTBOUND,
                    win32pipe.PIPE_TYPE_BYTE | win32pipe.PIPE_WAIT,
                    1, 65536, 65536, 0, None
                )
            except pywintypes.error:
                input_pipe = None
            try:
                output_pipe = win32pipe.CreateNamedPipe(
                    PIPE_NAME_CORE_OUTPUT,
                    win32pipe.PIPE_ACCESS_INBOUND,
                    win32pipe.PIPE_TYPE_BYTE | win32pipe.PIPE_WAIT,
                    1, 65536, 65536, 0, None
                )
            except pywintypes.error:
                output_pipe = None
            try:
                error_pipe = win32pipe.CreateNamedPipe(
                    PIPE_NAME_CORE_ERROR,
                    win32pipe.PIPE_ACCESS_INBOUND,
                    win32pipe.PIPE_TYPE_BYTE | win32pipe.PIPE_WAIT,
                    1, 65536, 65536, 0, None
                )
            except pywintypes.error:
                error_pipe = None
            return (input_pipe, output_pipe, error_pipe)
        else:
            return (None, None, None)

    def close_pipe(self, input_pipe, output_pipe, error_pipe):
        if sys.platform == "win32":
            import win32file, win32pipe
            win32pipe.DisconnectNamedPipe(input_pipe)
            win32pipe.DisconnectNamedPipe(output_pipe)
            win32pipe.DisconnectNamedPipe(error_pipe)
            win32file.CloseHandle(input_pipe)
            win32file.CloseHandle(output_pipe)
            win32file.CloseHandle(error_pipe)
