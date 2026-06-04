#include "boardwidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QRadialGradient>
#include <QLinearGradient>
#include <QSet>

BoardWidget::BoardWidget(GameController* ctrl, QWidget* parent)
    : QWidget(parent), m_ctrl(ctrl)
{
    setFixedSize(CELL * 8, CELL * 8);
    setCursor(Qt::PointingHandCursor);
}

void BoardWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;
    int col = event->pos().x() / CELL;
    int row = event->pos().y() / CELL;
    if (row >= 0 && row < 8 && col >= 0 && col < 8)
        m_ctrl->handleClick({row, col});
}

void BoardWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    drawBoard(p);
}

// ---------------------------------------------------------------------------
//  drawBoard
// ---------------------------------------------------------------------------
void BoardWidget::drawBoard(QPainter& p)
{
    const int sz = CELL;
    Board  board     = m_ctrl->board();
    Position sel     = m_ctrl->selected();
    auto validMoves  = m_ctrl->validMoves();

    // Collect all valid destination squares
    QSet<int> dests; // encoded as row*8+col
    for (auto& mv : validMoves)
        dests.insert(mv.to().row * 8 + mv.to().col);

    // --- Draw cells ---
    static const QColor DARK ("#7A4E2D");
    static const QColor LIGHT("#F0D9B5");
    static const QColor SEL_OVERLAY(255, 230, 0, 90);
    static const QColor LAST_OVERLAY(0, 160, 255, 50);

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            QRect cell(c * sz, r * sz, sz, sz);
            bool dark = (r + c) % 2 == 1;
            p.fillRect(cell, dark ? DARK : LIGHT);

            // Selected piece highlight
            if (!sel.isNull() && Position{r, c} == sel && dark)
                p.fillRect(cell, SEL_OVERLAY);

            // Valid destination indicator
            if (dark && dests.contains(r * 8 + c)) {
                p.save();
                p.setBrush(QColor(50, 200, 80, 150));
                p.setPen(QPen(QColor(30, 160, 60), 2));
                int margin = sz / 4;
                p.drawEllipse(cell.adjusted(margin, margin, -margin, -margin));
                p.restore();
            }
        }
    }

    // --- Draw grid border ---
    p.save();
    p.setPen(QPen(QColor("#3A1A00"), 3));
    p.drawRect(rect().adjusted(1, 1, -2, -2));
    p.restore();

    // --- Draw pieces ---
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            Piece piece = board.at(r, c);
            if (piece.isEmpty()) continue;
            drawPiece(p, {r, c}, piece, Position{r, c} == sel);
        }
    }
}

// ---------------------------------------------------------------------------
//  drawPiece  –  gradient circle + optional king crown
// ---------------------------------------------------------------------------
void BoardWidget::drawPiece(QPainter& p, const Position& pos, const Piece& piece, bool selected)
{
    const int sz = CELL;
    QRect cell(pos.col * sz, pos.row * sz, sz, sz);
    QPoint center = cell.center();
    int radius = sz * 2 / 5;

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);

    // Shadow
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 60));
    p.drawEllipse(center + QPoint(3, 4), radius, radius);

    // Base and highlight colours
    QColor base, hilite, edge;
    if (piece.color == PieceColor::White) {
        base   = QColor("#E8D5A3");
        hilite = QColor("#FFFFFF");
        edge   = QColor("#C8A060");
    } else {
        base   = QColor("#7A0000");
        hilite = QColor("#D00000");
        edge   = QColor("#3A0000");
    }

    // Radial gradient for 3D look
    QRadialGradient grad(center - QPoint(radius / 4, radius / 4), radius * 1.2);
    grad.setColorAt(0.0, hilite);
    grad.setColorAt(0.5, base);
    grad.setColorAt(1.0, edge);

    // Selection ring
    if (selected) {
        p.setPen(QPen(QColor("#FFD700"), 4));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(center, radius + 4, radius + 4);
    }

    // Piece body
    p.setPen(QPen(edge.darker(150), 1.5));
    p.setBrush(QBrush(grad));
    p.drawEllipse(center, radius, radius);

    // King indicator: draw a small crown symbol "♛"
    if (piece.isKing()) {
        QFont font("Arial", radius / 2, QFont::Bold);
        p.setFont(font);
        p.setPen((piece.color == PieceColor::White) ? QColor("#7A4000") : QColor("#FFD700"));
        p.drawText(cell, Qt::AlignCenter, QString::fromUtf8("♛"));
    }

    p.restore();
}
