import pygame

import window

if __name__ == "__main__":
    print("Hello from Five in a Row AI Launcher!")
    pygame.init()
    try:
        window.MainWindow().mainloop()
    finally:
        pygame.quit()