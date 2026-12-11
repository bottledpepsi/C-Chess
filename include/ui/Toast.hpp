#pragma once

#include <SFML/Graphics.hpp>

#include <string>

#include "../app/AssetManager.hpp"
#include "../render/BoardLayout.hpp"

// A short message that fades out over the bottom of the board.
class Toast {
public:
    explicit Toast(AssetManager &assets);

    void show(const std::string &message, float seconds = 4.f);

    void draw(sf::RenderTarget &target, const BoardLayout &layout);

private:
    AssetManager &assets_;
    std::string message_;
    float duration_ = 0.f;
    sf::Clock clock_;
};
