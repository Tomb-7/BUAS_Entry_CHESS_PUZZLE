#include "game.h"
#include "tmpl8/surface.h"
#include <cstdio>
#include <iostream>
#include <cmath>
#include <vector>
#include <string>
#include <cstring>

namespace Tmpl8
{
    Surface* pawnSprite;
    Surface* knightSprite;
    Surface* bishopSprite;
    Surface* rookSprite;
    Surface* kingSprite;

    enum class MoveType //
    {
        Pawn,
        Bishop,
        Knight,
        Rook,
        King
    };

    MoveType CharToMove(char c) //map
    {
        switch (c)
        {
        case 'P': return MoveType::Pawn;
        case 'B': return MoveType::Bishop;
        case 'N': return MoveType::Knight;
        case 'R': return MoveType::Rook;
        case 'K': return MoveType::King;
        }

        return MoveType::Pawn;
    }
    // Movement Validator
    // -----------------------------------------------------------
    bool isPathClear(int startX, int startY, int targetX, int targetY, int gridW, int gridH, const std::vector<std::vector<int>>& grid)
    {
        int dx = targetX - startX;
        int dy = targetY - startY;

        int stepX = (dx > 0) - (dx < 0); // -1, 0, or 1
        int stepY = (dy > 0) - (dy < 0); // -1, 0, or 1

        // Reject non straight / non diagonal deltas (safety)
        if (stepX != 0 && stepY != 0 && std::abs(dx) != std::abs(dy)) return false;
        if (stepX == 0 && stepY == 0) return true;

        int x = startX + stepX;
        int y = startY + stepY;

        while (x != targetX || y != targetY)
        {
            if (x < 0 || x >= gridW || y < 0 || y >= gridH) return false;
            if (grid[y][x] == 1) return false; // hit a wall '#'
            x += stepX;
            y += stepY;
        }
        return true;
    };

    bool isValidMove(int startX, int startY, int targetX, int targetY, MoveType move, int gridW, int gridH, const std::vector<std::vector<int>>& grid)
    {
        int dx = targetX - startX;
        int dy = targetY - startY;
        if ((startX == targetX) and (startY == targetY)) {
            return false; // Cursor must not be on the piece to move
        }
		if (startX == targetX && startY == targetY) return false; //stop movement if target is the same as start
        switch (move)
        {
        case MoveType::Bishop:
            if (std::abs(dx) == std::abs(dy))
                return isPathClear(startX, startY, targetX, targetY, gridW, gridH, grid);
            return false;

        case MoveType::Rook:
            if (dx == 0 || dy == 0)
                return isPathClear(startX, startY, targetX, targetY, gridW, gridH, grid);
            return false;

        case MoveType::Knight:
            return (std::abs(dx) == 2 && std::abs(dy) == 1) ||
                (std::abs(dx) == 1 && std::abs(dy) == 2);

        case MoveType::Pawn:
            return dy == -1 && dx == 0;

        case MoveType::King:
            return std::abs(dx) <= 1 && std::abs(dy) <= 1;
        }

        return false;
    };

    int gridW = 0; //inti vars + grid settings
    int gridH = 0;

    std::vector<std::vector<int>> grid;
    const int TILE_SIZE = 64;
    int pieceX = 0;

    int pieceY = 0;

    int startX = 0;
    int startY = 0;

    int cursorX = 0;
    int cursorY = 0;

	std::string moveSequence = ""; //l move sequence (e.g. "RBNK")
    int moveIndex = 0;
    int maxMoves = 0;

    struct Level
    {
        const char** layout;
        int height;
        const char* pieces;
    };

    // Levels
    // -----------------------------------------------------------
    const char* level1[] =
    {
                "#######",
                "#...#G#",
                "#.#.#.#",
                "#P#...#",
                "#######"
    };
    const char* level2[] =
    {
                "#######",
                "#...#G#",
                "#.#...#",
                "#.P.#.#",
                "#######"
    };
    const char* level3[] =
    {
                "#######",
                "#.....#",
                "#.#.#.#",
                "#.P##G#",
                "#######"
    };
    const char* level4[] =
    {
                "#####",
                "#G..#",
                "#...#",
                "#P..#",
                "#####"
    };
    const char* level5[] =
    {
                "#######",
                "#..G..#",
                "#.###.#",
                "#.....#",
                "#P.#..#",
                "#######"
    };
    const char* level6[] = {
            "#######",
            "##..#.#",
            "####..#",
            "#.P##.#",
            "#G#...#",
            "#######"
    };
    const char* level7[] = {
            "#...#.#",
            "##G#P.#",
            "###.#.#",
            "#.##..#",
            "###.#.#",
    };
    const char* level8[] = {
            "#######",
            "##.##.#",
            "###...#",
            "#.P##.#",
            "#G#...#",
            "#######"
    };
    const char* level9[] = {
            "########",
            "#...####",
            "##.....#",
            "#.#.#.##",
            "#P.###G#",
            "########"
    };
    const char* level10[] = {
            "#######",
            "#P#...#",
            "#.#.#.#",
            "#...#G#",
            "#######"
    };

    Level levels[] =
    {
        {level1,5,"RRRRR"},
        {level2,5,"NBR"},
        {level3,5,"KBKN"},
        {level4,5,"BNP"},
        {level5,6,"NBNN"},
        {level6,6,"NBNNK"},
        {level7,5,"BRNNN"},
        {level8,6,"NNBRRRB"},
        {level9,6,"KBNRB"},
        {level10,5,"NNNN"}

    };

    int currentLevel = 0;
    const int LEVEL_COUNT = sizeof(levels) / sizeof(Level);

    // Load Level
    // -----------------------------------------------------------

    void LoadLevel(int index)
    {
        Level& lvl = levels[index];

        gridH = lvl.height;
        gridW = strlen(lvl.layout[0]);

        grid.clear();
        grid.resize(gridH, std::vector<int>(gridW));

        for (int y = 0; y < gridH; y++)
        {
            for (int x = 0; x < gridW; x++)
            {
                char tile = lvl.layout[y][x];

                if (tile == '#') grid[y][x] = 1;
                else if (tile == 'G') grid[y][x] = 2;
                else grid[y][x] = 0;

				if (tile == 'P') //get peice starting position
                {
                    pieceX = x;
                    pieceY = y;

                    startX = x;
                    startY = y;
                }
            }
        }

        cursorX = pieceX;
        cursorY = pieceY;

		moveSequence = lvl.pieces; // get move sequence for level
        maxMoves = moveSequence.length();
        moveIndex = 0;
    }

    // Initialize
    // -----------------------------------------------------------

	void Game::Init() // load first level and sprite refs
    {
        LoadLevel(0);
        pawnSprite = new Surface("assets/Pawn.png");
        knightSprite = new Surface("assets/Knight.png");
        bishopSprite = new Surface("assets/Bishop.png");
        rookSprite = new Surface("assets/Rook.png");
        kingSprite = new Surface("assets/King.png");

    }

    // Shutdown
    // -----------------------------------------------------------

    void Game::Shutdown()
    {
    }

    // Main Tick
    // -----------------------------------------------------------

    void Game::Tick(float deltaTime)
    {
        //printf("DEBUGTick running\n");
        //printf("DEBUGpawnSprite: %p\n", pawnSprite); 

        pressed = keys & ~held;
        released = ~keys & held;
        held = keys;

        if (pressed[SDL_SCANCODE_W]) cursorY--; //movement
        if (pressed[SDL_SCANCODE_S]) cursorY++;
        if (pressed[SDL_SCANCODE_A]) cursorX--;
        if (pressed[SDL_SCANCODE_D]) cursorX++;

        // Clamp cursor to game space
        if (cursorX < 0) cursorX = 0;
        if (cursorX >= gridW) cursorX = gridW - 1;


        if (cursorY < 0) cursorY = 0;
        if (cursorY >= gridH) cursorY = gridH - 1;

		// Attempt move if space is pressed:

        if (pressed[SDL_SCANCODE_SPACE])
        {
            if (moveIndex < maxMoves)
            {
                MoveType currentMove = CharToMove(moveSequence[moveIndex]);

                if (grid[cursorY][cursorX] != 1)
                {
                    if (isValidMove(pieceX, pieceY, cursorX, cursorY, currentMove, gridW, gridH, grid))
                    {
                        pieceX = cursorX;
                        pieceY = cursorY;

                        moveIndex++;
                    }
                }
            }
        }
        if (pressed[SDL_SCANCODE_R]) //reset code
        {
            LoadLevel(currentLevel);
        }

        if (grid[pieceY][pieceX] == 2) //win check
        {
            currentLevel++;

            if (currentLevel < LEVEL_COUNT)
            {
                LoadLevel(currentLevel);
            }
        }

        // Rendering
        // -------------------------------------------------------

        screen->Clear(0x446a73); //set void

        for (int y = 0; y < gridH; y++)
        {
            for (int x = 0; x < gridW; x++)
            {
                int sx = x * TILE_SIZE;
                int sy = y * TILE_SIZE;

                int baseColor = 0x000000;

                if (grid[y][x] == 1) baseColor = 0x446a73;
                if (grid[y][x] == 2) baseColor = 0xe5ffe6;

                // draw base tile
                screen->Bar(sx, sy, sx + TILE_SIZE, sy + TILE_SIZE, baseColor);

                bool validMove = false;

                if (moveIndex < moveSequence.size())
                {
                    MoveType currentMove = CharToMove(moveSequence[moveIndex]);

                    if (grid[y][x] != 1 &&
                        !(x == pieceX && y == pieceY) &&
                        isValidMove(pieceX, pieceY, x, y, currentMove, gridW, gridH, grid))
                    {
                        validMove = true;
                    }
                }

				if (validMove) // highlight valid moves
                {
                    screen->Bar(
                        sx + 10, sy + 10,
                        sx + TILE_SIZE - 10, sy + TILE_SIZE - 10,
                        0x8eb4bd
                    );
                }
            }
        }

        // Player
        int px = pieceX * TILE_SIZE;
        int py = pieceY * TILE_SIZE;

        Surface* playerSprite = pawnSprite;

        if (moveIndex < moveSequence.size()) // safety check for edge case
        {
            MoveType currentMove = CharToMove(moveSequence[moveIndex]);

            switch (currentMove)
            {
            case MoveType::Pawn:   playerSprite = pawnSprite; break;
            case MoveType::Knight: playerSprite = knightSprite; break;
            case MoveType::Bishop: playerSprite = bishopSprite; break;
            case MoveType::Rook:   playerSprite = rookSprite; break;
            case MoveType::King:   playerSprite = kingSprite; break;
            }
        }
        //screen->Bar(px, py, px + TILE_SIZE, py + TILE_SIZE, 0xff0000); //DEBUG
        playerSprite->CopyTo(screen, px, py); //player sprite
        int cx = cursorX * TILE_SIZE;
        int cy = cursorY * TILE_SIZE;
        int cursor_offset = (25);
        screen->Bar(cx + cursor_offset, cy + cursor_offset, cx + TILE_SIZE - cursor_offset, cy + TILE_SIZE - cursor_offset, 0x5c5185); // cursor

        // UI
        screen->Print("LEVEL:", 10, 10, 0xffffff);
        screen->Print(std::to_string(currentLevel + 1).c_str(), 80, 10, 0xffffff);

		screen->Print("MOVE:", 10, 30, 0xffffff); // current move

		if (moveIndex < moveSequence.size()) // safety check for edge case
        {
            char m[2] = { moveSequence[moveIndex], 0 };
			screen->Print(m, 80, 30, 0xffffff); // current move (m=current move, 80=x offset, 30=y offset)
        }
        
        screen->Print("MOVES LEFT:", 10, 50, 0xffffff);

		std::string remaining = moveSequence.substr(moveIndex); // get remaining moves as str
        screen->Print(remaining.c_str(), 140, 50, 0xffffff); //moves remaining
    }

};