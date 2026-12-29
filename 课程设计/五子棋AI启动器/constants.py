import collections

import pygame

APP_BASE_NAME = "Five_in_a_Row"

# Constants in communication between graphics and core.
SIGNAL_CORE_ERROR = 0
SIGNAL_CORE_RETURN_CODE = 1
SIGNAL_CHESS_ROLE = 2
SIGNAL_CORE_DECISION = 3
SIGNAL_GAME_END = 4
SIGNAL_ASK_FOR_CORE_PATH = 5
SIGNAL_CORE_READY = 6
SIGNAL_CORE_STARTED = 7

# Constants in graphics
Size = collections.namedtuple("Size", ("width", "height"))

WINDOW_SIZE = Size(800, 600)
BACKGROUND_COLOR = (255, 231, 162)
CHESS_FIELD_COLOR = (112, 81, 0)
CHESS_FIELD_RECT = pygame.Rect(150, 50, 500, 500)
CHESS_RADIUS = 10

# Colors (r, g, b)
BLACK = (0, 0, 0)
WHITE = (255, 255, 255)
YELLOW = (255, 238, 0)
RED = (255, 0, 0)
GREEN = (0, 255, 0)

GAP_SPACE = 3 * CHESS_RADIUS
LINE_START_X = WINDOW_SIZE.width // 2 - GAP_SPACE * 7
LINE_START_Y = WINDOW_SIZE.height // 2 - GAP_SPACE * 7
LINE_END_X = WINDOW_SIZE.width // 2 + GAP_SPACE * 7
LINE_END_Y = WINDOW_SIZE.height // 2 + GAP_SPACE * 7

# Constants for game procedure.
IDLEING = 0
PLAYER_TURN = 1
AI_TURN = 2
GAME_NOT_RUNNING = 3

# The sential class. We prefer `is` to `==` when predicating whether an object is the sential or not.
class Sential:
    def __eq__(self, other):
        return other is self

    def __ne__(self, other):
        return other is not self

# A sential indicating there will not more decision which can be received.
DECISION_END = Sential()