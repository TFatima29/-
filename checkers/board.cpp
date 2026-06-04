#include "board.h"
#include <cstring>

void Board::reset()
{
    std::memset(grid, 0, sizeof(grid));

    // Черные шашки: строки 0-2 только на темных клетках ((r+c)%2 == 1)
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 8; ++c)
            if ((r + c) % 2 == 1)
                grid[r][c] = {PieceColor::Black, PieceType::Man};

    // WБелые шашки: строки 5-7
    for (int r = 5; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            if ((r + c) % 2 == 1)
                grid[r][c] = {PieceColor::White, PieceType::Man};
}

void Board::applyMove(const Move& m)
{
    Piece p = at(m.from()); // Берем шашку
    set(m.from(), {});// Очищаем начальную клетку
    for (auto& cap : m.captured) set(cap.pos, {}); // Удаляем съеденные шашки
    if (m.promoted) p.type = PieceType::King;// Превращаем в дамку

    set(m.to(), p); // Ставим на новое место
}

void Board::undoMove(const Move& m)
{
    Piece p = at(m.to());
    if (m.promoted) p.type = PieceType::Man;
    set(m.to(), {});
    set(m.from(), p);
    for (auto& cap : m.captured) set(cap.pos, cap.piece);
}

int Board::countPieces(PieceColor c) const
{
    int n = 0;
    for (int r = 0; r < 8; ++r)
        for (int k = 0; k < 8; ++k)
            if (grid[r][k].color == c) ++n;
    return n;
}

int Board::countKings(PieceColor c) const
{
    int n = 0;
    for (int r = 0; r < 8; ++r)
        for (int k = 0; k < 8; ++k)
            if (grid[r][k].color == c && grid[r][k].isKing()) ++n;
    return n;
}
