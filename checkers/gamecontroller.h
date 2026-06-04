#pragma once
#include <QObject>
#include <QVector>
#include <QString>
#include "types.h"
#include "board.h"
#include "savemanager.h"

// ---------------------------------------------------------------------------
//  GameController  –  the "brain" that connects Rules, AI, timers and UI
// ---------------------------------------------------------------------------
class GameController : public QObject// ← НАСЛЕДОВАНИЕ!
{
    Q_OBJECT
public:
    explicit GameController(QObject* parent = nullptr);

    // --- Game lifecycle ---
    void newGame(GameMode mode, Difficulty diff = Difficulty::Easy);
    void handleClick(const Position& pos);
    void undoMove();

    // --- Read-only state ---
    Board             board()       const { return m_board; }
    PieceColor        turn()        const { return m_turn; }
    GameMode          mode()        const { return m_mode; }
    Difficulty        difficulty()  const { return m_diff; }
    GameResult        result()      const { return m_result; }
    bool              gameActive()  const { return m_started && m_result == GameResult::None; }
    bool              aiThinking()  const { return m_aiThinking; }
    Position          selected()    const { return m_selected; }
    QVector<Move>     validMoves()  const { return m_pieceMoves; }
    QVector<QString>  moveHistory() const { return m_moveHistory; }
    int               timeWhite()   const { return m_timeWhite; }
    int               timeBlack()   const { return m_timeBlack; }
    QString           errorMsg()    const { return m_errorMsg; }

    // --- Save / load ---
    void     saveGame();
    GameSave loadGame();

    // --- Called every second by UI timer ---
    void tick();

signals:
    void boardChanged();
    void gameOver(GameResult result);

private:
    void selectPiece(const Position& pos);
    void executeMove(const Move& mv);
    void scheduleAI();
    void doAIMove();
    void setError(const QString& msg);
    void clearError();
    void checkGameOver();

    Board              m_board;
    PieceColor         m_turn       = PieceColor::White;
    GameMode           m_mode       = GameMode::TwoPlayers;
    Difficulty         m_diff       = Difficulty::Easy;
    GameResult         m_result     = GameResult::None;
    bool               m_started    = false;
    bool               m_aiThinking = false;
    int                m_aiGen      = 0;    // generation counter to cancel stale AI calls

    Position           m_selected;          // currently selected piece (may be null)
    QVector<Move>      m_pieceMoves;        // valid moves for selected piece
    QVector<Move>      m_undoStack;         // all moves made (for undo)
    QVector<QString>   m_moveHistory;       // notation strings shown in sidebar
    int                m_timeWhite  = 0;
    int                m_timeBlack  = 0;
    QString            m_errorMsg;
};
