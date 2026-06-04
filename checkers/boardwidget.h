#pragma once
#include <QWidget>
#include "gamecontroller.h"

// ---------------------------------------------------------------------------
//  BoardWidget  –  draws the 8x8 board and handles mouse clicks
//  All moves are made by clicking (no keyboard input)
// ---------------------------------------------------------------------------
class BoardWidget : public QWidget
{
    Q_OBJECT
public:
    explicit BoardWidget(GameController* ctrl, QWidget* parent = nullptr);

    // Fixed cell size (px); total board = CELL * 8
    static constexpr int CELL = 68;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void drawBoard(QPainter& p);
    void drawPiece(QPainter& p, const Position& pos, const Piece& piece, bool selected);
    void drawCoords(QPainter& p);

    GameController* m_ctrl;
};
