// perfomance test

#pragma once

#include "moveListGeneration.h"
#include "board.h"

MoveListGenerator moveListGeneratorForPerft;

struct Perftester {
    bool stopPertft;

    int perft(Board &board, int color, int depth) {
        if (depth == 0)
            return 1;

        Bitboard friendPieces, opponentPieces;

        if (color == WHITE) {
            friendPieces = board.whitePieces;
            opponentPieces = board.blackPieces;
        } else {
            friendPieces = board.blackPieces;
            opponentPieces = board.whitePieces;
        }

        moveGenerator.computePinnedPiecesW(board);
        moveGenerator.computePinnedPiecesB(board);
        Board boardCopy = board;

        int sum = 0;

        Bitboard pieces = friendPieces & board.pawns;
        bool wasInCheck = moveGenerator.isInCheck(board, color);

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.moves(board, startSquare);
            moves &= (~friendPieces);
            
            bool isPieceBound = (color == WHITE) ? (boardCopy.whitePinned.getBit(startSquare)) : (boardCopy.blackPinned.getBit(startSquare));
            isPieceBound |= (board.kings & (1ull << startSquare)) != 0;

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();
                bool isMoveBound = isPieceBound;

                bool isCapt = opponentPieces.getBit(targetSquare);

                if (!isCapt && boardHelper.columns[startSquare] != boardHelper.columns[targetSquare] && ((board.pawns & (1ull << startSquare)) != 0)) // En passant
                    isMoveBound = 1;

                if (((color == WHITE && targetSquare < 8) || (color == BLACK && targetSquare >= 56))) { // promotion
                    Move promotionMoves[4];
                    promotionMoves[0] = Move(startSquare, targetSquare, KNIGHT);
                    promotionMoves[1] = Move(startSquare, targetSquare, BISHOP);
                    promotionMoves[2] = Move(startSquare, targetSquare, ROOK);
                    promotionMoves[3] = Move(startSquare, targetSquare, QUEEN);
                    for (int i = 0; i < 4; i++) {
                        board.makeMoveLight(promotionMoves[i]);
                        if (wasInCheck || isMoveBound) {
                            if (moveGenerator.isInCheck(board, color)) {
                                memcpy(&board, &boardCopy, 104);
                                continue;
                            }
                        }
                        if (depth == 1) {
                            sum++;
                            memcpy(&board, &boardCopy, 104);
                            continue;
                        }
                        sum += perft(board, board.boardColor, depth - 1);
                        memcpy(&board, &boardCopy, 104);
                    }
                } else {
                    if (depth == 1) {
                        if (wasInCheck || isMoveBound) {
                            board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                            if (moveGenerator.isInCheck(board, color)) {
                                memcpy(&board, &boardCopy, 104);
                                continue;
                            }
                            memcpy(&board, &boardCopy, 104);
                        }
                        sum++;
                        continue;
                    }
                    board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                    if (wasInCheck || isMoveBound) {
                        if (moveGenerator.isInCheck(board, color)) {
                            memcpy(&board, &boardCopy, 104);
                            continue;
                        }
                    }
                    sum += perft(board, board.boardColor, depth - 1);
                    memcpy(&board, &boardCopy, 104);
                }
            }
        }

        pieces = friendPieces & (~board.pawns);

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.moves(board, startSquare);
            moves &= (~friendPieces);
            
            bool isPieceBound = (color == WHITE) ? (boardCopy.whitePinned.getBit(startSquare)) : (boardCopy.blackPinned.getBit(startSquare));
            isPieceBound |= (board.kings & (1ull << startSquare)) != 0;

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();
                bool isMoveBound = isPieceBound;

                bool isCapt = opponentPieces.getBit(targetSquare);

                if (!isCapt && boardHelper.columns[startSquare] != boardHelper.columns[targetSquare] && ((board.pawns & (1ull << startSquare)) != 0)) // En passant
                    isMoveBound = 1;

                if (depth == 1) {
                    if (wasInCheck || isMoveBound) {
                        board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                        if (moveGenerator.isInCheck(board, color)) {
                            memcpy(&board, &boardCopy, 104);
                            continue;
                        }
                        memcpy(&board, &boardCopy, 104);
                    }
                    sum++;
                    continue;
                }
                board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                if (wasInCheck || isMoveBound) {
                    if (moveGenerator.isInCheck(board, color)) {
                        memcpy(&board, &boardCopy, 104);
                        continue;
                    }
                }
                sum += perft(board, board.boardColor, depth - 1);
                memcpy(&board, &boardCopy, 104);
            }
        }
        return sum;
    }

    void perfTest(int maxDepth) {
        Board boardCopy = mainBoard;
        for (int depth = 1; depth <= maxDepth; depth++) {
            std::chrono::steady_clock::time_point timeBegin = std::chrono::steady_clock::now();
            int color = mainBoard.boardColor;
            moveListGeneratorForPerft.generateMovesForPerft(mainBoard, color, depth);
            ll nodes = 0;
            for (int currentMove = 0; currentMove < moveListGeneratorForPerft.moveListSize[depth]; currentMove++) {
                Move move = moveListGeneratorForPerft.moveList[depth][currentMove];
                mainBoard.makeMoveLight(move);
                int nmb = perft(mainBoard, color == WHITE ? BLACK : WHITE, depth - 1);
                cout << move.convertToUCI() << ' ' << nmb << '\n';
                mainBoard = boardCopy;
                nodes += nmb;
            }
            std::chrono::steady_clock::time_point timeEnd = std::chrono::steady_clock::now();
            ll time = std::chrono::duration_cast<std::chrono::microseconds>(timeEnd - timeBegin).count();
            cout << "depth " << depth << " nodes " << nodes << " nodes/sec " << nodes * (1000000) / time << " time "
                 << ld(time) / 1e6 << "s\n\n";
        }
    }
};

Perftester perftester;