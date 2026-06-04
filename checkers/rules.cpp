#include "rules.h"

// Four diagonal directions
static const int DIRS[4][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};

bool Rules::isPromRow(PieceColor c, int row)
{
    return (c == PieceColor::White && row == 0) ||
           (c == PieceColor::Black && row == 7);
}

// ---------------------------------------------------------------------------
//  findCaptures  –  recursive DFS, board is a local copy per call
// ---------------------------------------------------------------------------
void Rules::findCaptures(Board board, Position pos, Piece piece,
                          Move current, QVector<Move>& out)
{
    bool found = false;

    if (piece.isKing()) {
        // King: scan each direction for the first enemy, then try all landings past it
        for (auto& d : DIRS) {
            // --- locate nearest piece in this direction ---
            int r = pos.row + d[0], c = pos.col + d[1];
            Position ep{-1,-1};
            while (r>=0 && r<8 && c>=0 && c<8) {
                Piece cur = board.at(r, c);
                if (!cur.isEmpty()) {
                    if (cur.color == opponent(piece.color)) ep = {r, c};
                    break;   // stop whether friend or foe
                }
                r += d[0]; c += d[1];
            }
            if (ep.isNull()) continue;

            // --- try every landing square past the enemy ---
            int lr = ep.row + d[0], lc = ep.col + d[1];
            while (lr>=0 && lr<8 && lc>=0 && lc<8 && board.at(lr,lc).isEmpty()) {
                Position lp{lr, lc};

                Move nm = current;
                nm.path.append(lp);
                nm.captured.append({ep, board.at(ep)});
                found = true;

                Board nb = board;
                nb.set(pos, {});
                nb.set(ep,  {});
                nb.set(lp, piece);

                QVector<Move> sub;
                findCaptures(nb, lp, piece, nm, sub);
                if (!sub.isEmpty()) out.append(sub);
                else                out.append(nm);

                lr += d[0]; lc += d[1];
            }
        }
    } else {
        // Man: jump exactly one step over an enemy in any of the 4 diagonals
        for (auto& d : DIRS) {
            int er = pos.row + d[0], ec = pos.col + d[1];
            int lr = pos.row + 2*d[0], lc = pos.col + 2*d[1];

            if (er<0||er>=8||ec<0||ec>=8) continue;
            if (lr<0||lr>=8||lc<0||lc>=8) continue;

            Piece enemy = board.at(er, ec);
            if (enemy.color != opponent(piece.color)) continue;
            if (!board.at(lr, lc).isEmpty()) continue;

            Position ep{er,ec}, lp{lr,lc};
            bool prom = isPromRow(piece.color, lr);

            Move nm = current;
            nm.path.append(lp);
            nm.captured.append({ep, enemy});
            nm.promoted = current.promoted || prom;
            found = true;

            Board nb = board;
            nb.set(pos, {});
            nb.set(ep,  {});
            nb.set(lp, piece);

            if (prom) {
                // Russian checkers rule: promotion stops the chain
                out.append(nm);
            } else {
                QVector<Move> sub;
                findCaptures(nb, lp, piece, nm, sub);
                if (!sub.isEmpty()) out.append(sub);
                else                out.append(nm);
            }
        }
    }

    (void)found; // silence unused-variable warning
}

QVector<Move> Rules::capturesFrom(const Board& board, const Position& pos)
{
    QVector<Move> result;
    Piece p = board.at(pos);
    if (p.isEmpty()) return result;

    Move start;
    start.path.append(pos);
    findCaptures(board, pos, p, start, result);
    return result;
}

QVector<Move> Rules::simpleMoves(const Board& board, const Position& pos)
{
    QVector<Move> result;
    Piece p = board.at(pos);
    if (p.isEmpty()) return result;

    if (p.isKing()) {
        for (auto& d : DIRS) {
            int r = pos.row + d[0], c = pos.col + d[1];
            while (r>=0&&r<8&&c>=0&&c<8 && board.at(r,c).isEmpty()) {
                Move m;
                m.path = {pos, {r, c}};
                result.append(m);
                r += d[0]; c += d[1];
            }
        }
    } else {
        int fwd = (p.color == PieceColor::White) ? -1 : 1;
        for (int dc : {-1, 1}) {
            int r = pos.row + fwd, c = pos.col + dc;
            if (r>=0&&r<8&&c>=0&&c<8 && board.at(r,c).isEmpty()) {
                Move m;
                m.path = {pos, {r, c}};
                m.promoted = isPromRow(p.color, r);
                result.append(m);
            }
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
//  Public interface
// ---------------------------------------------------------------------------
QVector<Move> Rules::getValidMoves(const Board& board, PieceColor color)
{
    // Collect all captures for the whole team
    QVector<Move> caps;
    for (int r=0; r<8; ++r)
        for (int c=0; c<8; ++c)
            if (board.at(r,c).color == color)
                caps += capturesFrom(board, {r,c});

    if (!caps.isEmpty()) return caps;   // mandatory capture

    QVector<Move> result;
    for (int r=0; r<8; ++r)
        for (int c=0; c<8; ++c)
            if (board.at(r,c).color == color)
                result += simpleMoves(board, {r,c});
    return result;
}

QVector<Move> Rules::getPieceMoves(const Board& board, const Position& pos)
{
    PieceColor color = board.at(pos).color;
    if (color == PieceColor::None) return {};

    // Does the whole team have mandatory captures?
    QVector<Move> teamCaps;
    for (int r=0; r<8; ++r)
        for (int c=0; c<8; ++c)
            if (board.at(r,c).color == color)
                teamCaps += capturesFrom(board, {r,c});

    if (!teamCaps.isEmpty()) {
        // Return only this piece's captures (if any)
        QVector<Move> mine;
        for (auto& m : teamCaps)
            if (m.from() == pos) mine.append(m);
        return mine;
    }

    return simpleMoves(board, pos);
}

GameResult Rules::checkGameOver(const Board& board, PieceColor turn)
{
    if (board.countPieces(PieceColor::White) == 0) return GameResult::BlackWon;
    if (board.countPieces(PieceColor::Black) == 0) return GameResult::WhiteWon;

    if (getValidMoves(board, turn).isEmpty())
        return (turn == PieceColor::White) ? GameResult::BlackWon : GameResult::WhiteWon;

    return GameResult::None;
}
