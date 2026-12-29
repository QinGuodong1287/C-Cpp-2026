class InvalidChessPosition(Exception):
    pass

class ChessExists(InvalidChessPosition):
    pass

class GameExit(Exception):
    pass