#include "gamecontroller.h"
#include "rules.h"
#include "ai.h"
#include <QTimer>
#include <algorithm>

GameController::GameController(QObject* parent) : QObject(parent) {}

// ---------------------------------------------------------------------------
// newGame
// ---------------------------------------------------------------------------
void GameController::newGame(GameMode mode, Difficulty diff)
{
    m_mode = mode;
    m_diff = diff;
    m_board.reset();
    m_turn = PieceColor::White;
    m_result = GameResult::None;
    m_started = true;
    m_aiThinking = false;
    ++m_aiGen;
    m_selected = {};
    m_pieceMoves.clear();
    m_undoStack.clear();
    m_moveHistory.clear();
    m_timeWhite = m_timeBlack = 0;
    m_errorMsg.clear();
    emit boardChanged();
}

// ---------------------------------------------------------------------------
// tick (called every second by the UI timer)
// ---------------------------------------------------------------------------
void GameController::tick()
{
    if (!gameActive() || m_aiThinking) return;
    if (m_turn == PieceColor::White) ++m_timeWhite;
    else ++m_timeBlack;
    emit boardChanged();
}

// ---------------------------------------------------------------------------
// handleClick – main entry for mouse events from the board widget
// ---------------------------------------------------------------------------
void GameController::handleClick(const Position& pos)
{
    if (!gameActive() || m_aiThinking) return;
    // In VS Computer mode, black = AI; ignore human clicks for black
    if (m_mode == GameMode::VsComputer && m_turn == PieceColor::Black) return;

    clearError();
    Piece clicked = m_board.at(pos);

    if (!m_selected.isNull()) {
        // --- a piece is already selected ---
        // Did the player click a valid destination?
        for (auto& mv : m_pieceMoves) {
            if (mv.to() == pos) {
                executeMove(mv);
                return;
            }
        }
        // Clicked own piece → re-select
        if (clicked.color == m_turn) {
            selectPiece(pos);
            return;
        }
        // Clicked elsewhere → deselect
        m_selected = {};
        m_pieceMoves.clear();
        emit boardChanged();
        return;
    }

    // --- nothing selected yet ---
    if (clicked.isEmpty()) return;
    if (clicked.color != m_turn) {
        setError("Это не ваша шашка!");
        return;
    }
    selectPiece(pos);
}

// ---------------------------------------------------------------------------
// selectPiece
// ---------------------------------------------------------------------------
void GameController::selectPiece(const Position& pos)
{
    auto moves = Rules::getPieceMoves(m_board, pos);
    if (moves.isEmpty()) {
        // Check whether the team has mandatory captures (then this piece just has none)
        auto all = Rules::getValidMoves(m_board, m_turn);
        if (!all.isEmpty() && all.first().isCapture())
            setError("Взятие обязательно!");
        else
            setError("Нет ходов для этой шашки");
        return;
    }
    m_selected = pos;
    m_pieceMoves = moves;
    emit boardChanged();
}

// ---------------------------------------------------------------------------
// executeMove
// ---------------------------------------------------------------------------
void GameController::executeMove(const Move& mv)
{
    m_undoStack.append(mv);
    m_moveHistory.append(mv.toNotation());
    m_board.applyMove(mv);
    m_selected = {};
    m_pieceMoves.clear();
    m_turn = opponent(m_turn);
    checkGameOver();
    emit boardChanged();

    if (gameActive() && m_mode == GameMode::VsComputer && m_turn == PieceColor::Black)
        scheduleAI();
}

// ---------------------------------------------------------------------------
// AI scheduling
// ---------------------------------------------------------------------------
void GameController::scheduleAI()
{
    m_aiThinking = true;
    int gen = ++m_aiGen;
    // Delay varies by difficulty to feel more natural
    int ms = (m_diff == Difficulty::Easy) ? 400
             : (m_diff == Difficulty::Medium) ? 700 : 1000;

    QTimer::singleShot(ms, this, [this, gen] {
        if (gen != m_aiGen) return; // move was undone → cancel
        doAIMove();
    });
}

void GameController::doAIMove()
{
    int depth = (m_diff == Difficulty::Easy) ? 2
                : (m_diff == Difficulty::Medium) ? 4 : 6;

    Move mv = AI::getBestMove(m_board, PieceColor::Black, depth);
    m_aiThinking = false;

    if (mv.isValid()) {
        m_undoStack.append(mv);
        m_moveHistory.append(mv.toNotation());
        m_board.applyMove(mv);
        m_turn = PieceColor::White;
        checkGameOver();
    }
    emit boardChanged();
}

// ---------------------------------------------------------------------------
// undoMove
// ---------------------------------------------------------------------------
void GameController::undoMove()
{
    if (m_aiThinking) {
        m_aiThinking = false;
        ++m_aiGen; // cancel pending AI timer
    }

    if (m_undoStack.isEmpty()) return;

    if (m_mode == GameMode::VsComputer) {
        // Undo AI move + player move as a pair
        int toUndo = std::min(2, static_cast<int>(m_undoStack.size()));
        for (int i = 0; i < toUndo; ++i) {
            m_board.undoMove(m_undoStack.last());
            m_undoStack.removeLast();
            if (!m_moveHistory.isEmpty()) m_moveHistory.removeLast();
        }
        m_turn = PieceColor::White;
    } else {
        m_board.undoMove(m_undoStack.last());
        m_undoStack.removeLast();
        if (!m_moveHistory.isEmpty()) m_moveHistory.removeLast();
        m_turn = opponent(m_turn);
    }

    m_selected = {};
    m_pieceMoves.clear();
    m_result = GameResult::None;
    emit boardChanged();
}

// ---------------------------------------------------------------------------
// checkGameOver
// ---------------------------------------------------------------------------
void GameController::checkGameOver()
{
    m_result = Rules::checkGameOver(m_board, m_turn);
    if (m_result != GameResult::None)
        emit gameOver(m_result);
}

// ---------------------------------------------------------------------------
// Error messages (auto-clear after 2 s)
// ---------------------------------------------------------------------------
void GameController::setError(const QString& msg)
{
    m_errorMsg = msg;
    emit boardChanged();

    QTimer::singleShot(2000, this, [this] {
        m_errorMsg.clear();
        emit boardChanged();
    });
}

void GameController::clearError()
{
    if (!m_errorMsg.isEmpty()) {
        m_errorMsg.clear();
        emit boardChanged();
    }
}

// ---------------------------------------------------------------------------
// Save / load
// ---------------------------------------------------------------------------
void GameController::saveGame()
{
    if (!m_started) return;

    GameSave gs;
    gs.mode = m_mode;
    gs.difficulty = m_diff;
    gs.turn = m_turn;
    gs.board = m_board;
    gs.moveList = m_moveHistory;
    gs.timeWhite = m_timeWhite;
    gs.timeBlack = m_timeBlack;
    SaveManager::save(gs);
}

GameSave GameController::loadGame()
{
    return SaveManager::load();
}