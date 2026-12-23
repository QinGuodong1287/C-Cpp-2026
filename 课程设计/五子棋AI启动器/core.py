from enum import Enum
import threading
import subprocess
import os
import queue

import winpty

from constants import *

class Core:
    def __init__(self):
        self.core_thread = threading.Thread(target=self.core_procedure)
        self.error_string = ""
        self.reply_queue = queue.Queue()
        self.sending_queue = queue.Queue()
        self.stdout_lines = queue.Queue()
        self.stderr_lines = queue.Queue()
        self.core_exited = threading.Event()

    def start(self):
        self.core_thread.start()

    def core_procedure(self):
        core_path = os.path.join(os.path.dirname(__file__), "AI_core.exe")
        if not os.path.exists(core_path):
            # core_path = self.tool_window.ask_for_core_path()
            self.reply_queue.put(SIGNAL_ASK_FOR_CORE_PATH)
            core_path = self.sending_queue.get()
            self.sending_queue.task_done()
        if not os.path.exists(core_path):
            self.error_string = "找不到AI核心可执行程序，无法启动。"
            self.reply_queue.put(SIGNAL_CORE_ERROR)
            self.reply_queue.put(self.error_string)
            return
        try:
            AI_core = subprocess.Popen(core_path, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            # AI_core = AICoreProcess(core_path)
            threading.Thread(target=self.io_handler, args=(AI_core.stdout.readline, self.stdout_lines)).start()
            threading.Thread(target=self.io_handler, args=(AI_core.stderr.readline, self.stderr_lines)).start()
        except Exception as e:
            self.error_string = str(e)
            self.reply_queue.put(SIGNAL_CORE_ERROR)
            self.reply_queue.put(str(e))
            return
        def write(data: str):
            nonlocal AI_core
            AI_core.stdin.write(data.encode())
            AI_core.stdin.flush()
        self.reply_queue.put(SIGNAL_CORE_STARTED)
        self.reply_queue.put(SIGNAL_CHESS_ROLE)
        AI_chess_role = self.sending_queue.get().strip()
        self.sending_queue.task_done()
        write(AI_chess_role + '\n')
        AI_core_reply, AI_core_error = self.read()
        if AI_core_error:
            self.reply_queue.put(SIGNAL_CORE_ERROR)
            self.reply_queue.put(AI_core_error.strip())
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
                self.reply_queue.put(SIGNAL_CORE_ERROR)
                self.reply_queue.put(AI_core_error.strip())
                break
            self.reply_queue.put(SIGNAL_CORE_DECISION)
            self.reply_queue.put(AI_core_reply.strip())
        AI_core_return_code = AI_core.wait()
        self.reply_queue.put(SIGNAL_CORE_RETURN_CODE)
        self.reply_queue.put(AI_core_return_code)
        self.core_exited.set()

    def io_handler(self, io_readline, q):
        while not self.core_exited.is_set():
            q.put(io_readline())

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

class AICoreProcess:
    class ProcessIO:
        class StandardIO(Enum):
            STDIN = 0
            STDOUT = 1
            STDERR = 2

        def __init__(self, process, standard_io):
            assert(standard_io, AICoreProcess.ProcessIO.StandardIO)
            self.process = process
            self.standard_io = standard_io

        def read(self):
            if self.standard_io not in (
                AICoreProcess.ProcessIO.StandardIO.STDOUT,
               AICoreProcess.ProcessIO.StandardIO.STDERR):
                raise NotImplementedError("The read operation is not implemented.")
            data = self.process.read()
            if hasattr(data, "encode") and callable(data.encode):
                return data.encode()
            else:
                return data

        def write(self, data):
            if self.standard_io != AICoreProcess.ProcessIO.StandardIO.STDIN:
                raise NotImplementedError("The write operation is not implemented.")
            if hasattr(data, "decode") and callable(data.decode):
                data = data.decode()
            return self.process.write(data)

        def flush(self):
            return self.process.flush()

        def close(self):
            return self.process.close()

    def __init__(self, core_path: str):
        self.core_path = core_path
        self.process = winpty.PtyProcess.spawn([core_path])
        self.stdin = AICoreProcess.ProcessIO(self.process, AICoreProcess.ProcessIO.StandardIO.STDIN)
        self.stdout = AICoreProcess.ProcessIO(self.process, AICoreProcess.ProcessIO.StandardIO.STDOUT)
        self.stderr = AICoreProcess.ProcessIO(self.process, AICoreProcess.ProcessIO.StandardIO.STDERR)

    def wait(self):
        self.process.wait()

def readline(io):
    line = []
    while True:
        ch = io.read(1)
        line.append(ch)
        if ch == b'\n':
            break
    return b''.join(line).strip()