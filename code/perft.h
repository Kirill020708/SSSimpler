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
            moveGenerator.computePinnedPiecesW(board);
        } else {
            friendPieces = board.blackPieces;
            opponentPieces = board.whitePieces;
            moveGenerator.computePinnedPiecesB(board);
        }

        
        bool wasInCheck = moveGenerator.isInCheck(board, color);

        Board boardCopy = board;
        Bitboard pieces = friendPieces & board.pawns;
        Bitboard allPieces = board.whitePieces | board.blackPieces;;

        int sum = 0;

        constexpr ull br = (ull(0xff) << 8);
        constexpr ull wr = (ull(0xff) << 48);

        if (depth == 1 &&
            (((color == WHITE) ? (boardCopy.whitePinned) : (boardCopy.blackPinned)) & pieces) == 0 &&
            !wasInCheck && board.enPassantColumn == NO_EN_PASSANT &&
            (pieces & ((color == WHITE) ? br : wr)) == 0) {
                
            if (color == WHITE) {
                Bitboard pawnsAttack =
                (((pieces & (~boardHelper.getColumn(7))) >> 7) | ((pieces & (~boardHelper.getColumn(0))) >> 9)) &
                opponentPieces;

                sum += __builtin_popcountll(
                    ((pieces >> 8) & (~(allPieces))) |
                    (((pieces & wr) >> 16) & (~(allPieces | (allPieces >> 8))))
                );
                sum += __builtin_popcountll(((pieces & (~boardHelper.getColumn(7))) >> 7) & opponentPieces);
                sum += __builtin_popcountll(((pieces & (~boardHelper.getColumn(0))) >> 9) & opponentPieces);
            } else {
                Bitboard pawnsAttack =
                (((pieces & (~boardHelper.getColumn(0))) << 7) | ((pieces & (~boardHelper.getColumn(7))) << 9)) &
                opponentPieces;

                sum += __builtin_popcountll(
                    ((pieces << 8) & (~(allPieces))) |
                    (((pieces & br) << 16) & (~(allPieces | (allPieces << 8))))
                );
                sum += __builtin_popcountll(((pieces & (~boardHelper.getColumn(0))) << 7) & opponentPieces);
                sum += __builtin_popcountll(((pieces & (~boardHelper.getColumn(7))) << 9) & opponentPieces);
            }
        } else {

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.pawnMoves(board, startSquare);
            moves &= (~friendPieces);
            
            bool isPieceBound = (color == WHITE) ? (boardCopy.whitePinned.getBit(startSquare)) : (boardCopy.blackPinned.getBit(startSquare));
            isPieceBound |= (board.kings & (1ull << startSquare)) != 0;

            if(depth == 1 && !isPieceBound && !wasInCheck)
                if (!(((color == WHITE && startSquare < 16) || (color == BLACK && startSquare >= 48)))) {
                    auto mv=moves&(~opponentPieces);
                    if(!(mv&((1ull<<(startSquare-7))|(1ull<<(startSquare-9))|(1ull<<(startSquare+7))|(1ull<<(startSquare+9))))){
                        sum += __builtin_popcountll(moves);
                        continue;
                    }
                }

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();
                bool isMoveBound = isPieceBound;

                bool isCapt = opponentPieces.getBit(targetSquare);

                if (!isCapt && (((startSquare ^ targetSquare)) & 7) && ((board.pawns >> startSquare))) // En passant
                    isMoveBound = 1;

                // isMoveBound |= (!isCapt & ((startSquare^targetSquare)|
                //                           ((startSquare^targetSquare)>>1)|
                //                           ((startSquare^targetSquare)>>2)) & ull(board.pawns >> targetSquare));

                if (((color == WHITE && targetSquare < 8) || (color == BLACK && targetSquare >= 56))) { // promotion
                    Move promotionMoves[4];
                    promotionMoves[0] = Move(startSquare, targetSquare, KNIGHT);
                    promotionMoves[1] = Move(startSquare, targetSquare, BISHOP);
                    promotionMoves[2] = Move(startSquare, targetSquare, ROOK);
                    promotionMoves[3] = Move(startSquare, targetSquare, QUEEN);
                    for (int i = 0; i < 4; i++) {
                        board.makeMoveLightPerft(promotionMoves[i]);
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
                        board.makeMoveLightPerft(Move(startSquare, targetSquare, NOPIECE));
                        if (moveGenerator.isInCheck(board, color)) {
                            memcpy(&board, &boardCopy, 104);
                            continue;
                        }
                        memcpy(&board, &boardCopy, 104);
                        sum++;
                        continue;
                    }
                    board.makeMoveLightPerft(Move(startSquare, targetSquare, NOPIECE));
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
    }

        pieces = friendPieces & (~board.pawns);

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.nonPawnMoves(board, startSquare);
            moves &= (~friendPieces);
            
            bool isPieceBound = (color == WHITE) ? (boardCopy.whitePinned.getBit(startSquare)) : (boardCopy.blackPinned.getBit(startSquare));
            isPieceBound |= (board.kings & (1ull << startSquare)) != 0;
            
            if(depth==1 && !isPieceBound && !wasInCheck){
                sum += __builtin_popcountll(moves);
                continue;
            }

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();
                bool isMoveBound = isPieceBound;

                if (depth == 1) {
                    board.makeMoveLightPerft(Move(startSquare, targetSquare, NOPIECE));
                    if (moveGenerator.isInCheck(board, color)) {
                        memcpy(&board, &boardCopy, 104);
                        continue;
                    }
                    memcpy(&board, &boardCopy, 104);
                    sum++;
                    continue;
                }
                board.makeMoveLightPerft(Move(startSquare, targetSquare, NOPIECE));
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
                mainBoard.makeMoveLightPerft(move);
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