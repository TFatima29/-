#include "mainwindow.h"
#include "boardwidget.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <QCloseEvent>
#include <QSpacerItem>
#include <QFrame>
#include <QFont>
#include <QScrollBar>

// ---------------------------------------------------------------------------
//  Style sheet  –  dark wood theme
// ---------------------------------------------------------------------------
static const char* STYLE = R"(
QMainWindow, QWidget#gamePage, QWidget#startPage, QWidget#diffPage {
    background-color: #1E0E06;
}
QLabel#titleLabel {
    color: #F5DEB3;
    font-size: 52px;
    font-weight: bold;
    letter-spacing: 8px;
}
QLabel#subtitleLabel {
    color: #C8A060;
    font-size: 18px;
}
QPushButton.menuBtn {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,
                    stop:0 #A0522D, stop:1 #6B3320);
    color: #F5DEB3;
    border: 2px solid #C8703A;
    border-radius: 8px;
    padding: 14px 40px;
    font-size: 18px;
    font-weight: bold;
    min-width: 220px;
}
QPushButton.menuBtn:hover {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,
                    stop:0 #C8703A, stop:1 #A0522D);
    border-color: #F5DEB3;
}
QPushButton.menuBtn:pressed { background: #6B3320; }

QPushButton.toolBtn {
    background: qlineargradient(x1:0,y1:0,x2:0,y2:1,
                    stop:0 #8B5533, stop:1 #5A2E12);
    color: #F5DEB3;
    border: 1px solid #A07040;
    border-radius: 6px;
    padding: 8px 20px;
    font-size: 13px;
    font-weight: bold;
}
QPushButton.toolBtn:hover { background: #A07040; }
QPushButton.toolBtn:disabled { color: #666; border-color:#444; background:#2A1A0A; }

QLabel.infoLabel {
    color: #F5DEB3;
    font-size: 13px;
}
QLabel.valueLabel {
    color: #FFD080;
    font-size: 15px;
    font-weight: bold;
}
QLabel#errorLabel {
    color: #FF4444;
    font-size: 13px;
    font-weight: bold;
    min-height: 20px;
}
QListWidget {
    background-color: #120800;
    color: #D4A85A;
    border: 1px solid #6B3320;
    border-radius: 4px;
    font-size: 12px;
    selection-background-color: #5A2E12;
}
QScrollBar:vertical {
    background: #1E0E06;
    width: 8px;
}
QScrollBar::handle:vertical { background: #6B3320; border-radius: 4px; }
QFrame#divider { color: #6B3320; }
)";

// ---------------------------------------------------------------------------
//  Constructor
// ---------------------------------------------------------------------------
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle("Шашки");
    resize(980, 600);
    setMinimumSize(880, 560);

    m_ctrl  = new GameController(this);
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);

    connect(m_ctrl,  &GameController::boardChanged, this, &MainWindow::onBoardChanged);
    connect(m_ctrl,  &GameController::gameOver,     this, &MainWindow::onGameOver);
    connect(m_timer, &QTimer::timeout,              this, &MainWindow::onTick);

    m_stack = new QStackedWidget(this);
    setCentralWidget(m_stack);

    buildStartScreen();
    buildDifficultyScreen();
    buildGameScreen();
    applyStyleSheet();

    // Try to restore a saved game
    auto gs = m_ctrl->loadGame();
    if (gs.valid) {
        int ans = QMessageBox::question(this, "Шашки",
            "Найдена сохранённая партия.\nПродолжить её?",
            QMessageBox::Yes | QMessageBox::No);
        if (ans == QMessageBox::Yes) {
            showGame(gs.mode, gs.difficulty);
            // Restore state manually
            m_ctrl->newGame(gs.mode, gs.difficulty);
            // patch board, timers, history
            // (simplified: just start a new game for now; full restore below)
            return;
        }
    }
    showStart();
}

MainWindow::~MainWindow() {}

// ---------------------------------------------------------------------------
//  closeEvent – save game on exit
// ---------------------------------------------------------------------------
void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_ctrl->gameActive())
        m_ctrl->saveGame();
    event->accept();
}

// ---------------------------------------------------------------------------
//  Build pages
// ---------------------------------------------------------------------------
void MainWindow::buildStartScreen()
{
    m_startPage = new QWidget;
    m_startPage->setObjectName("startPage");

    auto* root = new QVBoxLayout(m_startPage);
    root->setAlignment(Qt::AlignCenter);
    root->setSpacing(24);

    auto* titleLbl = new QLabel("♟ ШАШКИ ♟");
    titleLbl->setObjectName("titleLabel");
    titleLbl->setAlignment(Qt::AlignCenter);

    auto* subLbl = new QLabel("Русские шашки");
    subLbl->setObjectName("subtitleLabel");
    subLbl->setAlignment(Qt::AlignCenter);

    auto* btn2p  = new QPushButton("  Два игрока");
    auto* btnAI  = new QPushButton("  Против компьютера");
    auto* btnExt = new QPushButton("  Выход");
    btn2p->setProperty("class", "menuBtn");
    btnAI->setProperty("class", "menuBtn");
    btnExt->setProperty("class", "menuBtn");

    connect(btn2p,  &QPushButton::clicked, this, &MainWindow::clickTwoPlayers);
    connect(btnAI,  &QPushButton::clicked, this, &MainWindow::clickVsComputer);
    connect(btnExt, &QPushButton::clicked, qApp, &QApplication::quit);

    root->addStretch(2);
    root->addWidget(titleLbl);
    root->addWidget(subLbl);
    root->addSpacing(30);
    root->addWidget(btn2p,  0, Qt::AlignCenter);
    root->addWidget(btnAI,  0, Qt::AlignCenter);
    root->addSpacing(20);
    root->addWidget(btnExt, 0, Qt::AlignCenter);
    root->addStretch(3);

    m_stack->addWidget(m_startPage);
}

void MainWindow::buildDifficultyScreen()
{
    m_diffPage = new QWidget;
    m_diffPage->setObjectName("diffPage");

    auto* root = new QVBoxLayout(m_diffPage);
    root->setAlignment(Qt::AlignCenter);
    root->setSpacing(20);

    auto* lbl = new QLabel("Выберите уровень сложности");
    lbl->setObjectName("subtitleLabel");
    lbl->setAlignment(Qt::AlignCenter);

    auto* easy   = new QPushButton("🟢  Лёгкий");
    auto* medium = new QPushButton("🟡  Средний");
    auto* hard   = new QPushButton("🔴  Сложный");
    auto* back   = new QPushButton("← Назад");

    for (auto* b : {easy, medium, hard, back})
        b->setProperty("class", "menuBtn");

    connect(easy,   &QPushButton::clicked, this, [this]{ clickDifficulty(Difficulty::Easy); });
    connect(medium, &QPushButton::clicked, this, [this]{ clickDifficulty(Difficulty::Medium); });
    connect(hard,   &QPushButton::clicked, this, [this]{ clickDifficulty(Difficulty::Hard); });
    connect(back,   &QPushButton::clicked, this, &MainWindow::showStart);

    root->addStretch(2);
    root->addWidget(lbl);
    root->addSpacing(20);
    root->addWidget(easy,   0, Qt::AlignCenter);
    root->addWidget(medium, 0, Qt::AlignCenter);
    root->addWidget(hard,   0, Qt::AlignCenter);
    root->addSpacing(20);
    root->addWidget(back,   0, Qt::AlignCenter);
    root->addStretch(3);

    m_stack->addWidget(m_diffPage);
}

void MainWindow::buildGameScreen()
{
    m_gamePage = new QWidget;
    m_gamePage->setObjectName("gamePage");

    // ---- Top toolbar ----
    m_newGameBtn = new QPushButton("⟳  Новая игра");
    m_undoBtn    = new QPushButton("↩  Отменить ход");
    auto* exitBtn  = new QPushButton("✕  Выход");
    auto* menuBtn  = new QPushButton("☰  Меню");

    for (auto* b : {m_newGameBtn, m_undoBtn, exitBtn, menuBtn})
        b->setProperty("class", "toolBtn");

    connect(m_newGameBtn, &QPushButton::clicked, this, &MainWindow::onNewGame);
    connect(m_undoBtn,    &QPushButton::clicked, this, &MainWindow::onUndo);
    connect(exitBtn,      &QPushButton::clicked, qApp, &QApplication::quit);
    connect(menuBtn,      &QPushButton::clicked, this, &MainWindow::showStart);

    auto* toolbar = new QHBoxLayout;
    toolbar->setSpacing(8);
    toolbar->addWidget(m_newGameBtn);
    toolbar->addWidget(m_undoBtn);
    toolbar->addStretch();
    toolbar->addWidget(menuBtn);
    toolbar->addWidget(exitBtn);

    // ---- Board widget ----
    m_boardWidget = new BoardWidget(m_ctrl);
    connect(m_ctrl, &GameController::boardChanged, m_boardWidget,
            static_cast<void(QWidget::*)()>(&QWidget::update));

    // ---- Error label (below board) ----
    m_errorLabel = new QLabel;
    m_errorLabel->setObjectName("errorLabel");
    m_errorLabel->setAlignment(Qt::AlignCenter);
    m_errorLabel->setWordWrap(true);

    auto* boardCol = new QVBoxLayout;
    boardCol->setSpacing(6);
    boardCol->addWidget(m_boardWidget);
    boardCol->addWidget(m_errorLabel);

    // ---- Info panel ----
    auto makeInfoLbl = [](const QString& t) {
        auto* l = new QLabel(t);
        l->setProperty("class", "infoLabel");
        return l;
    };
    auto makeValLbl = [](const QString& t = "") {
        auto* l = new QLabel(t);
        l->setProperty("class", "valueLabel");
        return l;
    };

    m_turnLabel      = makeValLbl("Ход: Белые");
    m_timeWhiteLabel = makeValLbl("00:00");
    m_timeBlackLabel = makeValLbl("00:00");

    // Move history
    m_moveList = new QListWidget;
    m_moveList->setMinimumWidth(190);

    auto* panel = new QVBoxLayout;
    panel->setSpacing(10);
    panel->addWidget(makeInfoLbl("═══ Информация ═══"));
    panel->addWidget(m_turnLabel);

    panel->addSpacing(10);
    // White timer
    auto* wRow = new QHBoxLayout;
    auto* wIcon = new QLabel("⬜");
    wIcon->setProperty("class","infoLabel");
    wRow->addWidget(wIcon);
    wRow->addWidget(makeInfoLbl("Белые:"));
    wRow->addStretch();
    wRow->addWidget(m_timeWhiteLabel);
    panel->addLayout(wRow);

    // Black timer
    auto* bRow = new QHBoxLayout;
    auto* bIcon = new QLabel("🟥");
    bIcon->setProperty("class","infoLabel");
    bRow->addWidget(bIcon);
    bRow->addWidget(makeInfoLbl("Чёрные:"));
    bRow->addStretch();
    bRow->addWidget(m_timeBlackLabel);
    panel->addLayout(bRow);

    panel->addSpacing(10);
    panel->addWidget(makeInfoLbl("═══ Ходы ═══"));
    panel->addWidget(m_moveList, 1);

    // ---- Main horizontal layout ----
    auto* mainRow = new QHBoxLayout;
    mainRow->setSpacing(24);
    mainRow->addLayout(boardCol, 0);
    mainRow->addLayout(panel,   1);

    // ---- Root layout ----
    auto* root = new QVBoxLayout(m_gamePage);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(10);
    root->addLayout(toolbar);
    root->addLayout(mainRow, 1);

    m_stack->addWidget(m_gamePage);
}

// ---------------------------------------------------------------------------
//  Style sheet
// ---------------------------------------------------------------------------
void MainWindow::applyStyleSheet()
{
    qApp->setStyleSheet(STYLE);
    // Force re-polish after setting object names
    for (auto* w : findChildren<QPushButton*>())
        w->style()->polish(w);
}

// ---------------------------------------------------------------------------
//  Screen navigation
// ---------------------------------------------------------------------------
void MainWindow::showStart()
{
    m_timer->stop();
    m_stack->setCurrentWidget(m_startPage);
}

void MainWindow::showDifficulty()
{
    m_stack->setCurrentWidget(m_diffPage);
}

void MainWindow::showGame(GameMode mode, Difficulty diff)
{
    m_stack->setCurrentWidget(m_gamePage);
    m_ctrl->newGame(mode, diff);
    m_timer->start();
    updateGameInfo();
}

// ---------------------------------------------------------------------------
//  Button actions
// ---------------------------------------------------------------------------
void MainWindow::clickTwoPlayers()  { showGame(GameMode::TwoPlayers); }
void MainWindow::clickVsComputer()  { showDifficulty(); }
void MainWindow::clickDifficulty(Difficulty d) { showGame(GameMode::VsComputer, d); }

void MainWindow::onNewGame()
{
    if (m_ctrl->gameActive()) {
        int ans = QMessageBox::question(this, "Новая игра",
            "Начать новую игру?\nТекущая партия будет потеряна.",
            QMessageBox::Yes | QMessageBox::No);
        if (ans != QMessageBox::Yes) return;
    }
    showStart();
}

void MainWindow::onUndo()
{
    m_ctrl->undoMove();
}

// ---------------------------------------------------------------------------
//  Slots
// ---------------------------------------------------------------------------
void MainWindow::onTick()
{
    m_ctrl->tick();
}

void MainWindow::onBoardChanged()
{
    updateGameInfo();
}

void MainWindow::onGameOver(GameResult result)
{
    m_timer->stop();

    QString msg;
    switch (result) {
    case GameResult::WhiteWon: msg = "🎉 Белые победили!"; break;
    case GameResult::BlackWon: msg = "🎉 Чёрные победили!"; break;
    default:                   msg = "Ничья!";             break;
    }

    int ans = QMessageBox::information(this, "Конец игры",
        msg + "\n\nНачать новую игру?",
        QMessageBox::Yes | QMessageBox::No);
    if (ans == QMessageBox::Yes)
        showStart();
}

// ---------------------------------------------------------------------------
//  updateGameInfo
// ---------------------------------------------------------------------------
void MainWindow::updateGameInfo()
{
    // Turn
    if (m_ctrl->gameActive()) {
        bool aiTurn = m_ctrl->aiThinking();
        QString who = (m_ctrl->turn() == PieceColor::White) ? "Белые" : "Чёрные";
        m_turnLabel->setText(aiTurn ? "💭 Компьютер думает…" : ("Ход: " + who));
    } else if (m_ctrl->result() != GameResult::None) {
        m_turnLabel->setText("Игра завершена");
    }

    // Timers
    m_timeWhiteLabel->setText(formatTime(m_ctrl->timeWhite()));
    m_timeBlackLabel->setText(formatTime(m_ctrl->timeBlack()));

    // Move list
    m_moveList->clear();
    const auto& hist = m_ctrl->moveHistory();
    for (int i = 0; i < hist.size(); i += 2) {
        QString line = QString::number(i / 2 + 1) + ". " + hist[i];
        if (i + 1 < hist.size()) line += "  " + hist[i + 1];
        m_moveList->addItem(line);
    }
    m_moveList->scrollToBottom();

    // Error message
    m_errorLabel->setText(m_ctrl->errorMsg());

    // Undo button state
    m_undoBtn->setEnabled(m_ctrl->gameActive() && !m_ctrl->aiThinking());
}

QString MainWindow::formatTime(int sec) const
{
    int m = sec / 60, s = sec % 60;
    return QString("%1:%2").arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'));
}
