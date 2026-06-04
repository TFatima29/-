#pragma once
#include <QMainWindow>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>
#include <QStackedWidget>
#include <QWidget>
#include "gamecontroller.h"

class BoardWidget;

// ---------------------------------------------------------------------------
//  MainWindow  –  top-level UI with start screen + game screen
// ---------------------------------------------------------------------------
class MainWindow : public QMainWindow // ← НАСЛЕДОВАНИЕ!
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onBoardChanged();
    void onGameOver(GameResult result);
    void onNewGame();
    void onUndo();
    void onTick();

    // Start / difficulty screens
    void clickTwoPlayers();
    void clickVsComputer();
    void clickDifficulty(Difficulty d);

private:
    void buildStartScreen();
    void buildDifficultyScreen();
    void buildGameScreen();
    void applyStyleSheet();

    void showStart();
    void showDifficulty();
    void showGame(GameMode mode, Difficulty diff = Difficulty::Easy);

    void updateGameInfo();
    QString formatTime(int seconds) const;

    // --- Widgets ---
    QStackedWidget* m_stack = nullptr;

    // Start screen
    QWidget* m_startPage = nullptr;

    // Difficulty screen
    QWidget* m_diffPage = nullptr;

    // Game screen
    QWidget*      m_gamePage       = nullptr;
    BoardWidget*  m_boardWidget    = nullptr;
    QLabel*       m_turnLabel      = nullptr;
    QLabel*       m_timeWhiteLabel = nullptr;
    QLabel*       m_timeBlackLabel = nullptr;
    QListWidget*  m_moveList       = nullptr;
    QLabel*       m_errorLabel     = nullptr;
    QPushButton*  m_undoBtn        = nullptr;
    QPushButton*  m_newGameBtn     = nullptr;

    // --- Logic ---
    GameController* m_ctrl  = nullptr;
    QTimer*         m_timer = nullptr;
};
