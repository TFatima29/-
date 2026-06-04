#include "ai.h"
#include "rules.h"
#include <climits>
#include <cstdlib>
#include <ctime>
#include <algorithm>

// ---------------------------------------------------------------------------
//  Static evaluation: positive = good for aiColor
// ---------------------------------------------------------------------------
int AI::evaluate(const Board& board, PieceColor aiColor)
{
    PieceColor opp = opponent(aiColor);
    int score = 0;

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            Piece p = board.at(r, c);
            if (p.isEmpty()) continue;

            int val = p.isKing() ? 5 : 1;

            // Advancement bonus for Men (closer to promotion = better)
            if (!p.isKing()) {
                int adv = (p.color == PieceColor::White) ? (7 - r) : r;
                val += adv / 4;
            }

            // Если шашка стоит у края (левый или правый столбец), то добавляем 0 очков.
            if (c == 0 || c == 7) val += 0;

            score += (p.color == aiColor) ? val : -val;
        }
    }
    return score;
}

// ---------------------------------------------------------------------------
//  Alpha-beta minimax
// ---------------------------------------------------------------------------
int AI::minimax(Board board, PieceColor color, PieceColor aiColor,
                int depth, int alpha, int beta)
{
    GameResult res = Rules::checkGameOver(board, color);
    if (res != GameResult::None) {
        bool aiWon = (res == GameResult::WhiteWon && aiColor == PieceColor::White) ||
                     (res == GameResult::BlackWon && aiColor == PieceColor::Black);
        return aiWon ? (10000 + depth) : (-10000 - depth);
    }
    if (depth == 0) return evaluate(board, aiColor);

    auto moves = Rules::getValidMoves(board, color);
    bool maximize = (color == aiColor);

    if (maximize) {
        int best = INT_MIN;
        for (auto& m : moves) {//Перебираем ВСЕ возможные ходы. Для каждого
            Board nb = board;//Копируем доску
            nb.applyMove(m);//Делаем этот ход//абстракция
            //   Просто "сделай ход на копии"
            //   Не нужно знать, как внутри меняется массив
            int val = minimax(nb, opponent(color), aiColor, depth - 1, alpha, beta);//Противник, что ты сделаешь на мой ход?
            best  = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {//ищет МИНИМУМ (ходы противника)
        int best = INT_MAX;
        for (auto& m : moves) {
            Board nb = board;
            nb.applyMove(m);
            int val = minimax(nb, opponent(color), aiColor, depth - 1, alpha, beta);//РЕКУРСИЯ! Теперь ход переходит к ДРУГОМУ игроку (к компьютеру)
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

// ---------------------------------------------------------------------------
//  Public: pick the best move
// ---------------------------------------------------------------------------
Move AI::getBestMove(const Board& board, PieceColor color, int depth)
{//Функция getBestMove принадлежит классу AI, возвращает Move (ход), принимает:
   //board - текущую доску
     //   color - цвет, за который играет компьютер
       //   depth - на сколько ходов вперед просчитывать"
    static bool seeded = false;
    if (!seeded) { std::srand(static_cast<unsigned>(std::time(nullptr))); seeded = true; }

    auto moves = Rules::getValidMoves(board, color);//ПОЛУЧАЕМ ВСЕ ХОДЫ
    if (moves.isEmpty()) return {};//ПРОВЕРКА НА ПУСТОТУ

    // Перемешиваем ходы в случайном порядке (алгоритм Фишера-Йетса)
    for (int i = moves.size() - 1; i > 0; --i) {
        int j = std::rand() % (i + 1);
        moves.swapItemsAt(i, j);
    }

    Move best = moves.first();//Предполагаем, что ПЕРВЫЙ ход в списке - лучший. Пока не проверили остальные, запоминаем его.
    int bestVal = INT_MIN;

    for (auto& m : moves) {
        Board nb = board;
        nb.applyMove(m);
        int val = minimax(nb, opponent(color), color, depth - 1, INT_MIN, INT_MAX);
        if (val > bestVal) {
            bestVal = val;
            best    = m;
        }
    }
    return best;
}
