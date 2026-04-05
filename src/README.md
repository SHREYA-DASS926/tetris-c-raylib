# Tetris in C with Raylib

A fully featured Tetris game built in C using the Raylib graphics library.

## Features
- All 7 Tetrominoes with custom colors
- Ghost piece, animated row clears
- Score, Level, Lines tracking
- High score saved to file
- Sound effects generated in code
- Difficulty selector — Easy, Normal, Hard
- Start screen and Game Over screen

## Controls
- Left / Right arrow — move piece
- Up arrow — rotate piece
- Down arrow — fast drop
- R — restart

## How to compile
gcc src/main.c -o tetris.exe -Iinclude -Llib -lraylib -lopengl32 -lgdi32 -lwinmm -lm

## Built with
- C language
- Raylib 5.x