#pragma once

#include <string>

#include "../chess/chess.hpp"

// Maps a piece to the AssetManager texture key registered in App.cpp
// (for example "w_knight"). Returns "" for an empty square.
inline std::string pieceTextureKey(const chess::Piece piece) {
    const std::string colorPrefix = piece.color() == chess::Color::WHITE ? "w_" : "b_";

    switch (piece.type().internal()) {
        case chess::PieceType::underlying::PAWN:
            return colorPrefix + "pawn";
        case chess::PieceType::underlying::KNIGHT:
            return colorPrefix + "knight";
        case chess::PieceType::underlying::BISHOP:
            return colorPrefix + "bishop";
        case chess::PieceType::underlying::ROOK:
            return colorPrefix + "rook";
        case chess::PieceType::underlying::QUEEN:
            return colorPrefix + "queen";
        case chess::PieceType::underlying::KING:
            return colorPrefix + "king";
        default:
            return "";
    }
}
