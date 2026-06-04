#pragma once
#include "types.h"
#include "board.h"

// ---------------------------------------------------------------------------
//  AI  –  minimax with alpha-beta pruning
//  Easy   → depth 2   (random among top moves)
//  Medium → depth 4
//  Hard   → depth 6
// ---------------------------------------------------------------------------
class AI
{
public:
    static Move getBestMove(const Board& board, PieceColor color, int depth);

private:
    static int evaluate(const Board& board, PieceColor aiColor);
    static int minimax(Board board, PieceColor color, PieceColor aiColor,
                       int depth, int alpha, int beta);
};
