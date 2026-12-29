import pygame

from enum import Enum

from constants import *

class ChessColor(Enum):
    BLACK = 1
    WHITE = 2

class Chess:
    def __init__(self, surface: pygame.Surface, color: ChessColor, position):
        assert isinstance(surface, pygame.Surface)
        assert isinstance(color, ChessColor)
        self.surface = surface
        self.color = color
        self.position = position # `position` is related to the board field.
        self.in_a_line = False
        self.selected = False
        if color == ChessColor.BLACK:
            self.display_color = BLACK
        elif color == ChessColor.WHITE:
            self.display_color = WHITE
        else:
            raise ValueError("Invalid chess color: {}".format(color))

    def draw(self):
        point = (
            LINE_START_X + self.position[1] * GAP_SPACE,
            LINE_START_Y + self.position[0] * GAP_SPACE
        )
        if self.selected:
            pygame.draw.circle(self.surface, GREEN, point, CHESS_RADIUS + 3)
        elif self.in_a_line:
            pygame.draw.circle(self.surface, RED, point, CHESS_RADIUS + 3)
        pygame.draw.circle(self.surface, self.display_color, point, CHESS_RADIUS)