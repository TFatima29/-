#pragma once
#include "types.h"
#include "board.h"

// ---------------------------------------------------------------------------
//  Rules  –  Russian checkers move generation
//  * Mandatory capture
//  * Man can only move forward; captures in all 4 diagonals
//  * King moves any distance diagonally; captures over any distance
//  * Promotion stops a multi-jump sequence
// ---------------------------------------------------------------------------
class Rules
{
public:
    // All valid moves for the given colour (captures are mandatory)
    static QVector<Move> getValidMoves(const Board& board, PieceColor color);

    // Moves available for one specific piece (respects team-wide mandatory capture)
    static QVector<Move> getPieceMoves(const Board& board, const Position& pos);

    // Check if the current player (whose turn it is) has lost / drawn
    static GameResult checkGameOver(const Board& board, PieceColor turn);

private:
    static bool isPromRow(PieceColor c, int row);

    // Collect all capture sequences starting at pos on this board snapshot
    static QVector<Move> capturesFrom(const Board& board, const Position& pos);

    // Recursive DFS for capture chains
    static void findCaptures(Board board, Position pos, Piece piece,
                              Move current, QVector<Move>& out);

    // Non-capture diagonal moves for one piece
    static QVector<Move> simpleMoves(const Board& board, const Position& pos);
};
