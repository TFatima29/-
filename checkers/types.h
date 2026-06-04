#pragma once
#include <QVector>
#include <QString>
#include <QChar>

// ---------------------------------------------------------------------------
//  Enumerations
// ---------------------------------------------------------------------------
enum class PieceColor { None, White, Black };
enum class PieceType  { None, Man, King };
enum class GameMode   { TwoPlayers, VsComputer };
enum class Difficulty { Easy = 1, Medium = 2, Hard = 3 };
enum class GameResult { None, WhiteWon, BlackWon, Draw };

// ---------------------------------------------------------------------------
//  Piece
// ---------------------------------------------------------------------------
struct Piece {
    PieceColor color = PieceColor::None;
    PieceType  type  = PieceType::None;
     // ОДИНАКОВЫЙ метод, но РАЗНОЕ поведение!
    bool isEmpty() const { return color == PieceColor::None; }
    bool isKing()  const { return type  == PieceType::King;  }
};

inline PieceColor opponent(PieceColor c)
{
    return (c == PieceColor::White) ? PieceColor::Black : PieceColor::White;
}

// ---------------------------------------------------------------------------
//  Position  (row 0 = top, row 7 = bottom)
// ---------------------------------------------------------------------------
struct Position {
    int row = -1, col = -1;

    bool isValid() const { return row >= 0 && row < 8 && col >= 0 && col < 8; }
    bool isNull()  const { return row < 0; }

    bool operator==(const Position& o) const { return row == o.row && col == o.col; }
    bool operator!=(const Position& o) const { return !(*this == o); }
};

// ---------------------------------------------------------------------------
//  Captured piece info  (for undo)
// ---------------------------------------------------------------------------
struct CapturedInfo {
    Position pos;
    Piece    piece;
};

// ---------------------------------------------------------------------------
//  Move
//  path[0]       = starting square
//  path[1..last] = consecutive landing squares
//  For a simple step: path has exactly 2 entries, captured is empty.
//  For a single jump: path has 2 entries, captured has 1 entry.
//  For multi-jump:    path has N+1 entries, captured has N entries.
// ---------------------------------------------------------------------------
struct Move {
    QVector<Position>     path;
    QVector<CapturedInfo> captured;
    bool                  promoted = false;   // piece becomes king during this move

    Position from() const { return path.isEmpty() ? Position{} : path.first(); }
    Position to()   const { return path.isEmpty() ? Position{} : path.last();  }
    bool isCapture() const { return !captured.isEmpty(); }
    bool isValid()   const { return path.size() >= 2; }

    // Russian checkers notation, e.g. "C3-D4" or "C3:E5"
    QString toNotation() const {
        if (!isValid()) return "?";
        auto ps = [](const Position& p) -> QString {
            return QString(QChar('A' + p.col)) + QString::number(p.row + 1);
        };
        return ps(from()) + (isCapture() ? QStringLiteral(":") : QStringLiteral("-")) + ps(to());
    }
};
