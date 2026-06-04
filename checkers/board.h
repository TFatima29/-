#pragma once
#include "types.h"
#include <cstring>

// ---------------------------------------------------------------------------
//  Board  –  stores the 8x8 grid and applies / undoes moves
// ---------------------------------------------------------------------------
class Board
{
public:
    //ИНКАПСУЛЯЦИЯ (сокрытие данных) ПРИВАТНЫЕ ДАННЫЕ - скрыты от внешнего мира!
        Piece grid[8][8];  // никто не может обратиться к grid напрямую
    Board()              { reset(); }
    Board(const Board& o){ std::memcpy(grid, o.grid, sizeof(grid)); }
    Board& operator=(const Board& o){ std::memcpy(grid, o.grid, sizeof(grid)); return *this; }

    void reset();

    Piece at(int r, int c)           const { return (r>=0&&r<8&&c>=0&&c<8) ? grid[r][c] : Piece{}; }
    Piece at(const Position& p)      const { return at(p.row, p.col); }
    void  set(int r, int c, const Piece& p)      { if(r>=0&&r<8&&c>=0&&c<8) grid[r][c]=p; }
    void  set(const Position& p, const Piece& v) { set(p.row, p.col, v); }

    void applyMove(const Move& m);
    void undoMove (const Move& m);

    int countPieces(PieceColor c) const;
    int countKings (PieceColor c) const;
};
