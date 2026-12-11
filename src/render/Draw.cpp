#include "../../include/render/Draw.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
    class RoundedRectShape : public sf::Shape {
    public:
        RoundedRectShape(const sf::Vector2f size, const float radius)
            : size_(size),
              radius_(std::max(0.f, std::min({radius, size.x / 2.f, size.y / 2.f}))) {
            update();
        }

        std::size_t getPointCount() const override {
            return radius_ > 0.f ? 4 * POINTS_PER_CORNER : 4;
        }

        sf::Vector2f getPoint(const std::size_t index) const override {
            if (radius_ <= 0.f) {
                switch (index) {
                    case 0: return {0.f, 0.f};
                    case 1: return {size_.x, 0.f};
                    case 2: return {size_.x, size_.y};
                    default: return {0.f, size_.y};
                }
            }

            // Corners run clockwise from the top-right one.
            const std::size_t corner = index / POINTS_PER_CORNER;
            const std::size_t step = index % POINTS_PER_CORNER;

            const sf::Vector2f centres[4] = {
                {size_.x - radius_, radius_},
                {size_.x - radius_, size_.y - radius_},
                {radius_, size_.y - radius_},
                {radius_, radius_}
            };

            const float degrees = static_cast<float>(corner) * 90.f - 90.f +
                                  90.f * static_cast<float>(step) /
                                  static_cast<float>(POINTS_PER_CORNER - 1);
            const float radians = degrees * std::numbers::pi_v<float> / 180.f;

            return {
                centres[corner].x + radius_ * std::cos(radians),
                centres[corner].y + radius_ * std::sin(radians)
            };
        }

    private:
        static constexpr std::size_t POINTS_PER_CORNER = 8;

        sf::Vector2f size_;
        float radius_;
    };
}

namespace draw {
    void roundedRect(
        sf::RenderTarget &target,
        const sf::FloatRect &rect,
        const float radius,
        const sf::Color fill,
        const std::optional<sf::Color> border,
        const float borderWidth
    ) {
        if (rect.size.x <= 0.f || rect.size.y <= 0.f) {
            return;
        }

        RoundedRectShape shape(rect.size, radius);
        shape.setPosition(rect.position);
        shape.setFillColor(fill);

        if (border.has_value()) {
            shape.setOutlineColor(*border);
            shape.setOutlineThickness(-borderWidth);
        }

        target.draw(shape);
    }

    void text(
        sf::RenderTarget &target,
        const sf::Font &font,
        const std::string &string,
        const unsigned int characterSize,
        const sf::Color colour,
        const sf::Vector2f position,
        const Anchor anchor,
        const bool bold
    ) {
        sf::Text label(font, sf::String::fromUtf8(string.begin(), string.end()), characterSize);
        label.setFillColor(colour);
        if (bold) {
            label.setStyle(sf::Text::Bold);
        }

        const sf::FloatRect bounds = label.getLocalBounds();

        float originX = bounds.position.x;
        float originY = bounds.position.y;

        switch (anchor) {
            case Anchor::TopLeft:
                break;
            case Anchor::TopCenter:
                originX += bounds.size.x / 2.f;
                break;
            case Anchor::TopRight:
                originX += bounds.size.x;
                break;
            case Anchor::MidLeft:
                originY += bounds.size.y / 2.f;
                break;
            case Anchor::Center:
                originX += bounds.size.x / 2.f;
                originY += bounds.size.y / 2.f;
                break;
            case Anchor::MidRight:
                originX += bounds.size.x;
                originY += bounds.size.y / 2.f;
                break;
        }

        label.setOrigin({originX, originY});
        label.setPosition({std::round(position.x), std::round(position.y)});
        target.draw(label);
    }

    float textWidth(
        const sf::Font &font,
        const std::string &string,
        const unsigned int characterSize,
        const bool bold
    ) {
        sf::Text label(font, sf::String::fromUtf8(string.begin(), string.end()), characterSize);
        if (bold) {
            label.setStyle(sf::Text::Bold);
        }
        return label.getLocalBounds().size.x;
    }

    unsigned int fontSize(const float baseSize, const float scale) {
        return std::max(1u, static_cast<unsigned int>(std::lround(baseSize * scale)));
    }
}
