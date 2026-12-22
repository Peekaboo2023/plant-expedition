#pragma once

#include <SFML/Graphics.hpp>

#include <map>
#include <string>
#include <vector>

class AssetManager {
public:
    bool loadTexture(const std::string& id, const std::string& path);
    bool loadFont(const std::string& id, const std::string& path);
    bool loadDefaultFont();

    const sf::Texture* getTexture(const std::string& id) const;
    const sf::Font* getFont(const std::string& id) const;

    // 检查纹理/字体是否已加载，避免重复IO
    bool hasTexture(const std::string& id) const;
    bool hasFont(const std::string& id) const;

    // 批量加载阳光动画帧（29帧），返回帧数
    int loadSunAnimFrames(const std::string& basePath);
    const std::vector<sf::Texture>& sunAnimFrames() const { return sunAnimFrames_; }

private:
    std::map<std::string, sf::Texture> textures_;
    std::map<std::string, sf::Font> fonts_;
    std::vector<sf::Texture> sunAnimFrames_;
};
