import pygame
import pygame.draw

import os
import io
import tkinter
import tkinter.filedialog
import tkinter.messagebox
import threading
import queue

from constants import *
import elements
import core
import errors

class MainWindow:
    def __init__(self):
        self.window = pygame.display.set_mode(WINDOW_SIZE)
        pygame.display.set_caption("五子棋AI启动器")
        self.chesses = {}
        self.interaction_thread = threading.Thread(target=self.interact)
        self.interaction_finished = threading.Event()
        self.game_turn = GAME_NOT_RUNNING
        self.player_decision_queue = queue.Queue()

    def mainloop(self):
        self.last_selected_position = None
        self.interaction_thread.start()
        running = True
        while running:
            self.update()
            for event in pygame.event.get():
                if event.type == pygame.QUIT:
                    running = False
                    break
                elif event.type == pygame.MOUSEBUTTONDOWN:
                    if event.button == pygame.BUTTON_LEFT:
                        mouse_x, mouse_y = pygame.mouse.get_pos()
                        if self.game_turn == PLAYER_TURN:
                            if CHESS_FIELD_RECT.collidepoint(mouse_x, mouse_y):
                                selected_row = round((mouse_y - LINE_START_Y) / GAP_SPACE)
                                selected_col = round((mouse_x - LINE_START_X) / GAP_SPACE)
                                if selected_row < 0 or selected_row >= 15 or selected_col < 0 or selected_col >= 15:
                                    continue
                                selected_position = (selected_row, selected_col)
                                if selected_position not in self.chesses:
                                    self.player_decision_queue.put(selected_position)
        self.interaction_finished.set()
        self.player_decision_queue.put(DECISION_END)

    def update(self):
        self.window.fill(BACKGROUND_COLOR)

        pygame.draw.rect(self.window, CHESS_FIELD_COLOR, CHESS_FIELD_RECT)
        for i in range(15):
            line_y = LINE_START_Y + i * GAP_SPACE
            pygame.draw.line(self.window, BLACK, (LINE_START_X, line_y), (LINE_END_X, line_y))
        for i in range(15):
            line_x = LINE_START_X + i * GAP_SPACE
            pygame.draw.line(self.window, BLACK, (line_x, LINE_START_Y), (line_x, LINE_END_Y))

        for chess in self.chesses.values():
            chess.draw()
        
        pygame.display.update()

    def interact(self):
        tool_window = ToolWindow()
        _core = core.Core()
        self.game_turn = IDLEING
        _core.start()
        player_chess = 'B'
        AI_chess = 'B' if player_chess == 'W' else 'W'
        with open(os.path.join(os.path.dirname(__file__), "game_record.txt"), "w") as record_file:
            while not self.interaction_finished.is_set():
                signal = _core.reply_queue.get()
                _core.reply_queue.task_done()
                if signal == SIGNAL_CORE_STARTED:
                    pass
                elif signal == SIGNAL_CORE_ERROR:
                    error_string = _core.reply_queue.get()
                    _core.reply_queue.task_done()
                    tool_window.show_error(error_string)
                    break
                elif signal == SIGNAL_CORE_RETURN_CODE:
                    returncode = _core.reply_queue.get() # Return code
                    _core.reply_queue.task_done()
                    tool_window.show_info(f"AI核心已退出，返回值为{returncode}。")
                    break
                elif signal == SIGNAL_ASK_FOR_CORE_PATH:
                    _core.sending_queue.put(tool_window.ask_for_core_path())
                elif signal == SIGNAL_CHESS_ROLE:
                    _core.sending_queue.put(AI_chess)
                elif signal == SIGNAL_CORE_READY:
                    try:
                        if player_chess == 'B':
                            self.game_turn = PLAYER_TURN
                            self.send_player_decision(_core, record_file)
                            self.game_turn = AI_TURN
                        else:
                            self.game_turn = AI_TURN
                    except errors.GameExit:
                        break
                elif signal == SIGNAL_CORE_DECISION:
                    try:
                        self.receive_core_decision(_core, record_file)
                        self.game_turn = PLAYER_TURN
                        self.send_player_decision(_core, record_file)
                        self.game_turn = AI_TURN
                    except errors.GameExit:
                        break
        _core.sending_queue.put(SIGNAL_GAME_END)
        tool_window.destroy_window()
        self.game_turn = GAME_NOT_RUNNING

    def send_player_decision(self, _core, record_file=None):
        while True:
            player_decision = self.player_decision_queue.get()
            if player_decision is DECISION_END:
                raise errors.GameExit
            elif player_decision[0] < 0 or player_decision[0] >= 15 or player_decision[1] < 0 or player_decision[1] >= 15:
                continue
            elif player_decision in self.chesses:
                continue
            break
        if isinstance(record_file, io.IOBase):
            print("Player:", player_decision, file=record_file)
        new_chess = elements.Chess(self.window, elements.ChessColor.BLACK, player_decision)
        self.chesses[player_decision] = new_chess
        if hasattr(self, "last_selected_position") and self.last_selected_position is not None:
            self.chesses[self.last_selected_position].selected = False
        self.last_selected_position = player_decision
        new_chess.selected = True
        if self.check_win(player_decision[0], player_decision[1], elements.ChessColor.BLACK):
            raise errors.GameExit
        _core.sending_queue.put("{} {}".format(*player_decision))
        self.player_decision_queue.task_done()

    def receive_core_decision(self, _core, record_file=None):
        core_decision = tuple(int(i) for i in _core.reply_queue.get().strip().split())
        if isinstance(record_file, io.IOBase):
            print("AI:", core_decision, file=record_file)
        new_chess = elements.Chess(self.window, elements.ChessColor.WHITE, core_decision)
        self.chesses[core_decision] = new_chess
        if hasattr(self, "last_selected_position") and self.last_selected_position is not None:
            self.chesses[self.last_selected_position].selected = False
        self.last_selected_position = core_decision
        new_chess.selected = True
        _core.reply_queue.task_done()
        if self.check_win(core_decision[0], core_decision[1], elements.ChessColor.WHITE):
            raise errors.GameExit

    def check_win(self, new_row: int, new_col: int, chess_color: elements.ChessColor) -> bool:
        if not (0 <= new_row < 15 and 0 <= new_col < 15):
            # raise ValueError("The new position is invalid.")
            return False
        new_pos_gen = (
            lambda i: (new_row - i, new_col),
            lambda i: (new_row - i, new_col + i),
            lambda i: (new_row, new_col + i),
            lambda i: (new_row + i, new_col + i),
            lambda i: (new_row + i, new_col),
            lambda i: (new_row + i, new_col - i),
            lambda i: (new_row, new_col - i),
            lambda i: (new_row - i, new_col - i)
        )
        for direction in range(4):
            chess_count = 1
            for j in range(2):
                pos_gen = new_pos_gen[direction + j * 4]
                for i in range(1, 5):
                    pos = pos_gen(i)
                    if not (0 <= pos[0] < 15 and 0 <= pos[1] < 15) or \
                        pos not in self.chesses or \
                        self.chesses[pos].color != chess_color:
                        break
                    chess_count += 1
            if chess_count >= 5:
                pos_gen = new_pos_gen[direction]
                for i in range(-4, 5):
                    pos = pos_gen(i)
                    if not (0 <= pos[0] < 15 and 0 <= pos[1] < 15) or \
                        pos not in self.chesses or \
                        self.chesses[pos].color != chess_color:
                        continue
                    self.chesses[pos].in_a_line = True
                return True
        return False

class ToolWindow:
    class Caller:
        def __init__(self, func):
            self.func = func
            self.result = None
            self.finished = False

        def __call__(self, *args, **kwargs):
            self.result = self.func(*args, **kwargs)
            self.finished = True
            return self.result

    def __init__(self):
        self.root = tkinter.Tk()
        self.root.title("五子棋AI启动器 工具窗口")
        self.root.withdraw()
        self.window_destroyed = False
        """
        self.callers = {
            "ask_for_core_path": ToolWindow.Caller(self.__ask_for_core_path)
        }
        """

    def __del__(self):
        if not self.window_destroyed:
            self.destroy_window()
            self.window_destroyed = True

    def destroy_window(self):
        self.root.destroy()
        self.window_destroyed = True

    def ask_for_core_path(self):
        return tkinter.filedialog.askopenfilename(
            title="请选择AI核心可执行程序位置", parent=self.root, initialdir=os.getcwd()
        )
    """
    def ask_for_core_path(self):
        self.root.after(0, self.callers["ask_for_core_path"])
        while not self.callers["ask_for_core_path"].finished:
            pass
        return self.callers["ask_for_core_path"].
    """
    def show_error(self, text):
        tkinter.messagebox.showerror("发生错误", text, parent=self.root)

    def show_info(self, text):
        tkinter.messagebox.showinfo("提示", text, parent=self.root)