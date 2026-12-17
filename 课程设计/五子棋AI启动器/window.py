import pygame
import pygame.draw

import os
import tkinter
import tkinter.filedialog
import tkinter.messagebox
import threading
import queue

from constants import *
import elements
import core

class MainWindow:
    def __init__(self):
        self.window = pygame.display.set_mode(WINDOW_SIZE)
        pygame.display.set_caption("五子棋AI启动器")
        self.chesses = {}
        self.interaction_thread = threading.Thread(target=self.interact)
        self.interaction_finished = threading.Event()
        self.game_turn = IDLEING
        self.player_decision_queue = queue.Queue()

    def mainloop(self):
        self.interaction_thread.start()
        running = True
        while running:
            self.update()
            for event in pygame.event.get():
                if event.type == pygame.QUIT:
                    running = False
                    break
                elif event.type == pygame.MOUSEBUTTONDOWN:
                    if event.button == pygame.BUTTON_LEFT and self.game_turn == PLAYER_TURN:
                        # new_chess = elements.Chess(self.window, elements.ChessColor.BLACK, pygame.mouse.get_pos())
                        # self.chesses.append(new_chess)
                        mouse_x, mouse_y = pygame.mouse.get_pos()
                        selected_row = round((mouse_y - LINE_START_Y) / GAP_SPACE)
                        selected_col = round((mouse_x - LINE_START_X) / GAP_SPACE)
                        if selected_row < 0 or selected_row >= 15 or selected_col < 0 or selected_col >= 15:
                            continue
                        selected_position = (selected_row, selected_col)
                        # print(selected_position)
                        if selected_position in self.chesses:
                            continue
                        self.player_decision_queue.put(selected_position)
        self.interaction_finished.set()
        self.player_decision_queue.put((-1, -1))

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
        _core.start()
        while not self.interaction_finished.is_set():
            signal = _core.reply_queue.get()
            _core.reply_queue.task_done()
            if signal == SIGNAL_CORE_ERROR:
                error_string = _core.reply_queue.get()
                _core.reply_queue.task_done()
                tool_window.show_error(error_string)
                break
            elif signal == SIGNAL_CORE_RETURN_CODE:
                break
            elif signal == SIGNAL_CHESS_ROLE:
                _core.sending_queue.put('W')
            elif signal == SIGNAL_CORE_READY:
                self.game_turn = PLAYER_TURN
                player_decision = self.player_decision_queue.get()
                self.player_decision_queue.task_done()
                # if player_decision[0] < 0 or player_decision[0] >= 15 or player_decision[1] < 0 or player_decision[1] >= 15:
                #     continue
                new_chess = elements.Chess(self.window, elements.ChessColor.BLACK, player_decision)
                self.chesses[player_decision] = new_chess
                _core.sending_queue.put("{} {}".format(*player_decision))
                self.game_turn = AI_TURN
            elif signal == SIGNAL_CORE_DECISION:
                core_decision = tuple(int(i) for i in _core.reply_queue.get().strip().split())
                _core.reply_queue.task_done()
                new_chess = elements.Chess(self.window, elements.ChessColor.WHITE, core_decision)
                self.chesses[core_decision] = new_chess
                self.game_turn = PLAYER_TURN
                player_decision = self.player_decision_queue.get()
                self.player_decision_queue.task_done()
                new_chess = elements.Chess(self.window, elements.ChessColor.BLACK, player_decision)
                self.chesses[player_decision] = new_chess
                _core.sending_queue.put("{} {}".format(*player_decision))
                self.game_turn = AI_TURN
            elif signal == SIGNAL_ASK_FOR_CORE_PATH:
                _core.sending_queue.put(tool_window.ask_for_core_path())
        _core.sending_queue.put(SIGNAL_GAME_END)
        print("SIGNAL_GAME_END")
        tool_window.destroy_window()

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
            title="请选择AI核心可执行程序位置", parent=self.root, initialdir=os.getcwd(),
            filetypes=(("可执行程序", ".exe"),))
    """
    def ask_for_core_path(self):
        self.root.after(0, self.callers["ask_for_core_path"])
        while not self.callers["ask_for_core_path"].finished:
            pass
        return self.callers["ask_for_core_path"].
    """
    def show_error(self, text):
        tkinter.messagebox.showerror("发生错误", text, parent=self.root)