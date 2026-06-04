#include "savemanager.h"
#include <QFile>
#include <QTextStream>

bool SaveManager::save(const GameSave& gs, const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    QTextStream out(&f);

    out << "MODE="  << (gs.mode == GameMode::TwoPlayers ? "2P" : "AI") << "\n";
    out << "LEVEL=" << static_cast<int>(gs.difficulty) << "\n";
    out << "TURN="  << (gs.turn == PieceColor::White ? "WHITE" : "BLACK") << "\n";

    // Board: 64 chars row by row
    // W = white man, w = white king, B = black man, b = black king, . = empty
    QString boardStr;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            Piece p = gs.board.at(r, c);
            if      (p.isEmpty())                                          boardStr += '.';
            else if (p.color == PieceColor::White && !p.isKing())         boardStr += 'W';
            else if (p.color == PieceColor::White &&  p.isKing())         boardStr += 'w';
            else if (p.color == PieceColor::Black && !p.isKing())         boardStr += 'B';
            else                                                           boardStr += 'b';
        }
    }
    out << "BOARD=" << boardStr << "\n";
    out << "MOVES=" << gs.moveList.join(",") << "\n";
    out << "TIME_W=" << gs.timeWhite << "\n";
    out << "TIME_B=" << gs.timeBlack << "\n";
    return true;
}

GameSave SaveManager::load(const QString& path)
{
    GameSave gs;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return gs;
    QTextStream in(&f);

    // Start with a cleared board
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            gs.board.set(r, c, {});

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.startsWith("MODE="))
            gs.mode = (line.mid(5) == "2P") ? GameMode::TwoPlayers : GameMode::VsComputer;
        else if (line.startsWith("LEVEL="))
            gs.difficulty = static_cast<Difficulty>(line.mid(6).toInt());
        else if (line.startsWith("TURN="))
            gs.turn = (line.mid(5) == "WHITE") ? PieceColor::White : PieceColor::Black;
        else if (line.startsWith("BOARD=")) {
            QString s = line.mid(6);
            for (int i = 0; i < 64 && i < s.size(); ++i) {
                int r = i / 8, c = i % 8;
                char ch = s[i].toLatin1();
                if      (ch == 'W') gs.board.set(r, c, {PieceColor::White, PieceType::Man});
                else if (ch == 'w') gs.board.set(r, c, {PieceColor::White, PieceType::King});
                else if (ch == 'B') gs.board.set(r, c, {PieceColor::Black, PieceType::Man});
                else if (ch == 'b') gs.board.set(r, c, {PieceColor::Black, PieceType::King});
            }
        }
        else if (line.startsWith("MOVES=")) {
            QString s = line.mid(6);
            if (!s.isEmpty()) gs.moveList = s.split(",");
        }
        else if (line.startsWith("TIME_W=")) gs.timeWhite = line.mid(7).toInt();
        else if (line.startsWith("TIME_B=")) gs.timeBlack = line.mid(7).toInt();
    }
    gs.valid = true;
    return gs;
}
