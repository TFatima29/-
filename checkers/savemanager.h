#pragma once
#include "types.h"
#include "board.h"
#include <QString>
#include <QVector>

// ---------------------------------------------------------------------------
//  GameSave  –  full state snapshot for persistence
// ---------------------------------------------------------------------------
struct GameSave {
    bool        valid      = false;
    GameMode    mode       = GameMode::TwoPlayers;
    Difficulty  difficulty = Difficulty::Easy;
    PieceColor  turn       = PieceColor::White;
    Board       board;
    QVector<QString> moveList;
    int         timeWhite  = 0;
    int         timeBlack  = 0;
};

// ---------------------------------------------------------------------------
//  SaveManager  –  text-based file I/O (no database)
// ---------------------------------------------------------------------------
class SaveManager
{
public:
    static bool     save(const GameSave& gs, const QString& path = "savegame.dat");
    static GameSave load(const QString& path = "savegame.dat");
};
