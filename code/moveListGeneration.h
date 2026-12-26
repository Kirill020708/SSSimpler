// generates list of moves for current position

#pragma once

#include "move.h"
#include "magicNumbers.h"
#include "moveGeneration.h"
#include "board.h"
#include "pieceSquareTable.h"
#include "historyHelper.h"

const int maxListSize = 256;

// score: 10 bits for history (or see) < 2 bit for killer < 16 bits for mvv-lva < 1 bit for TT move

struct MoveListGenerator {
    const int killerMoveShift = 10, captureShift = 12, hashMoveShift = 28;

    Move moveList[maxDepth][maxListSize];
    int moveListSize[maxDepth];

    Move hashMove;

    Move killerMove, killerBackup;

    int material[6] = {0, moveOrderPawn, moveOrderKnight, moveOrderBishop, moveOrderRook, moveOrderQueen};

    inline void generateMoves(Board &board, HistoryHelper &historyHelper, int color, int depth, bool doSort,
                              bool onlyCaptures) {
        Board boardCopy = board;
        moveListSize[depth] = 0;

        Bitboard friendPieces, opponentPieces;

        if (color == WHITE) {
            friendPieces = board.whitePieces;
            opponentPieces = board.blackPieces;
        } else {
            friendPieces = board.blackPieces;
            opponentPieces = board.whitePieces;
        }

        bool wasInCheck = moveGenerator.isInCheck(board, color);

        Bitboard pieces = friendPieces;
        int currentEvaluation = board.evaluation;

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();

            bool isPieceBound = (color == WHITE) ? (board.whitePinned.getBit(startSquare)) : (board.blackPinned.getBit(startSquare));
            // int occup = board.occupancyPiece(startSquare);
            isPieceBound |= (board.kings & (1ull << startSquare)) != 0;

            Bitboard moves = moveGenerator.moves(board, startSquare);
            if (onlyCaptures) {
                moves &= opponentPieces;
            }
            moves &= (~friendPieces);

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();

                bool isCapt = opponentPieces.getBit(targetSquare);

                bool isMoveBound = isPieceBound;

                if (!isCapt && boardHelper.columns[startSquare] != boardHelper.columns[targetSquare] && ((board.pawns & (1ull << startSquare)) != 0)) // En passant
                    isMoveBound = 1;

                int captureCoeff = 0, isCapture = 0;
                if (isCapt) {
                    isCapture = 1;
                    // cout<<Move(startSquare,targetSquare,0).convertToUCI()<<'
                    // '<<moveGenerator.sseEval(targetSquare,color,startSquare)<<'\n';
                    int attackingPiece = board.occupancyPiece(startSquare);
                    int capturedPiece = board.occupancyPiece(targetSquare);

                    int historyScore = historyHelper.getScore(board, color, Move(startSquare, targetSquare, NOPIECE));
                    int normHistoryScore = historyScore - historyHelper.maxHistoryScore;
                    float historyScoreF = float(normHistoryScore) / historyHelper.maxHistoryScore;

                    if (onlyCaptures && !moveGenerator.seeEval(board, targetSquare, color, startSquare, -qsBadCapturesMargin))
                        continue;

                    if (moveGenerator.seeEval(board, targetSquare, color, startSquare, -badCapturesBase - normHistoryScore * badCapturesHistory / 512))
                        captureCoeff += (1 << 15);

                    captureCoeff += (material[capturedPiece] + historyScore * moveOrderHistoryScore / 16);

                    // cout<<Move(startSquare,targetSquare,0).convertToUCI()<<' '<<captureEval<<'\n';
                } else
                    captureCoeff =
                        (1 << 15); // if move isn't capture, make it's value below winning SSE but before loosing

                if (((color == WHITE && targetSquare < 8) || (color == BLACK && targetSquare >= 56)) &&
                    ((board.pawns & (1ull << startSquare)) != 0)) { // promotion
                    Move promotionMoves[4];
                    promotionMoves[0] =
                        Move(startSquare, targetSquare, KNIGHT, (material[KNIGHT] + captureCoeff) << captureShift);
                    promotionMoves[1] =
                        Move(startSquare, targetSquare, BISHOP, (material[BISHOP] + captureCoeff) << captureShift);
                    promotionMoves[2] = Move(startSquare, targetSquare, ROOK, (material[ROOK] + captureCoeff) << captureShift);
                    promotionMoves[3] = Move(startSquare, targetSquare, QUEEN, (material[QUEEN] + captureCoeff) << captureShift);
                    
                    for (int i = 0; i < 4; i++) {
                        if (wasInCheck || isMoveBound) {
                            board.makeMoveLight(promotionMoves[i]);
                            if (moveGenerator.isInCheck(board, color)) {
                                memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                                continue;
                            }
                            memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                        }
                        if (promotionMoves[i] == hashMove)
                            promotionMoves[i].score += (1 << hashMoveShift);
                        moveList[depth][moveListSize[depth]++] = promotionMoves[i];
                    }
                } else {
                    if (wasInCheck || isMoveBound) {
                        board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                        if (moveGenerator.isInCheck(board, color)) {
                            memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                            continue;
                        }
                        memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                    }
                    Move move = Move(startSquare, targetSquare, NOPIECE);
                    move.score += (captureCoeff << captureShift);

                    move.score += historyHelper.getScore(board, color, move);
                    
                    if (move == hashMove)
                        move.score += (1 << hashMoveShift);
                    if (move == killerMove)
                        move.score += (1 << (killerMoveShift + 1));
                    else if (move == killerBackup)
                        move.score += (1 << killerMoveShift);
                    moveList[depth][moveListSize[depth]++] = move;
                }
            }
        }
        if (doSort){
            int n = moveListSize[depth];

            for (int i = 1; i < n; i++) {
                Move key = moveList[depth][i];
                int j = i - 1;
                while (j >= 0 && key < moveList[depth][j]) {
                    moveList[depth][j + 1] = moveList[depth][j];
                    j--;
                }
                moveList[depth][j + 1] = key;
            }
        }
    }

    inline void generateMovesForPerft(Board &board, int color, int depth) { // optimized gen without scores
        Board boardCopy = board;
        moveListSize[depth] = 0;

        Bitboard friendPieces, opponentPieces;

        if (color == WHITE) {
            friendPieces = board.whitePieces;
            opponentPieces = board.blackPieces;
        } else {
            friendPieces = board.blackPieces;
            opponentPieces = board.whitePieces;
        }

        Bitboard pieces = friendPieces & board.pawns;

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.moves(board, startSquare);
            moves &= (~friendPieces);

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();

                if (((color == WHITE && targetSquare < 8) || (color == BLACK && targetSquare >= 56))) { // promotion
                    Move promotionMoves[4];
                    promotionMoves[0] = Move(startSquare, targetSquare, KNIGHT);
                    promotionMoves[1] = Move(startSquare, targetSquare, BISHOP);
                    promotionMoves[2] = Move(startSquare, targetSquare, ROOK);
                    promotionMoves[3] = Move(startSquare, targetSquare, QUEEN);
                    for (int i = 0; i < 4; i++) {
                        board.makeMoveLight(promotionMoves[i]);
                        if (moveGenerator.isInCheck(board, color)) {
                            memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                            continue;
                        }
                        moveList[depth][moveListSize[depth]++] = promotionMoves[i];
                        memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                    }
                } else {
                    board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                    if (moveGenerator.isInCheck(board, color)) {
                        memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                        continue;
                    }
                    moveList[depth][moveListSize[depth]++] = Move(startSquare, targetSquare, NOPIECE);
                }
                memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
            }
        }

        pieces = friendPieces & (~board.pawns);

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.moves(board, startSquare);
            moves &= (~friendPieces);

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();

                board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                if (moveGenerator.isInCheck(board, color)) {
                    memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                    continue;
                }
                moveList[depth][moveListSize[depth]++] = Move(startSquare, targetSquare, NOPIECE);
                
                memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
            }
        }
    }

    bool isStalled(Board &board, int color) {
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

        bool wasInCheck = moveGenerator.isInCheck(board, color);
        
        Board boardCopy = board;
        
        Bitboard pieces = friendPieces & (~board.pawns);

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.nonPawnMoves(board, startSquare);
            moves &= (~friendPieces);
            
            bool isPieceBound = (color == WHITE) ? (board.whitePinned.getBit(startSquare)) : (board.blackPinned.getBit(startSquare));
            isPieceBound |= (board.kings & (1ull << startSquare)) != 0;

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();
                bool isMoveBound = isPieceBound;

                bool isCapt = opponentPieces.getBit(targetSquare);

                if (wasInCheck || isMoveBound) {
                    board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                    if (moveGenerator.isInCheck(board, color)) {
                        memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                        continue;
                    }
                    memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                }
                return false;
            }
        }

        pieces = friendPieces & board.pawns;

        while (pieces > 0) {
            int startSquare = pieces.getFirstBitNumberAndExclude();
            Bitboard moves = moveGenerator.pawnMoves(board, startSquare);
            moves &= (~friendPieces);
            
            bool isPieceBound = (color == WHITE) ? (board.whitePinned.getBit(startSquare)) : (board.blackPinned.getBit(startSquare));
            isPieceBound |= (board.kings & (1ull << startSquare)) != 0;

            while (moves > 0) {
                int targetSquare = moves.getFirstBitNumberAndExclude();
                bool isMoveBound = isPieceBound;

                bool isCapt = opponentPieces.getBit(targetSquare);

                if (!isCapt && boardHelper.columns[startSquare] != boardHelper.columns[targetSquare]) // En passant
                    isMoveBound = 1;

                if (((color == WHITE && targetSquare < 8) || (color == BLACK && targetSquare >= 56))) { // promotion
                    Move promotionMoves[4];
                    promotionMoves[0] =
                        Move(startSquare, targetSquare, KNIGHT, pieceSquareTable.materialEval[KNIGHT] << captureShift);
                    promotionMoves[1] =
                        Move(startSquare, targetSquare, BISHOP, pieceSquareTable.materialEval[BISHOP] << captureShift);
                    promotionMoves[2] =
                        Move(startSquare, targetSquare, ROOK, pieceSquareTable.materialEval[ROOK] << captureShift);
                    promotionMoves[3] =
                        Move(startSquare, targetSquare, QUEEN, pieceSquareTable.materialEval[QUEEN] << captureShift);
                    for (int i = 0; i < 4; i++) {
                        if (wasInCheck || isMoveBound) {
                            board.makeMoveLight(promotionMoves[i]);
                            if (moveGenerator.isInCheck(board, color)) {
                                memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                                continue;
                            }
                            memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                        }
                        return false;
                    }
                } else {
                    if (wasInCheck || isMoveBound) {
                        board.makeMoveLight(Move(startSquare, targetSquare, NOPIECE));
                        if (moveGenerator.isInCheck(board, color)) {
                            memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                            continue;
                        }
                        memcpy(&board, &boardCopy, BOARD_COPY_SIZE);
                    }
                    return false;
                }
            }
        }
        return true;
    }
};