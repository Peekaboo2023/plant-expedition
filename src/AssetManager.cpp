#include "AssetManager.h"

bool AssetManager::loadTexture(const std::string& id, const std::string& path) {
    // 已加载则跳过，避免重复IO
    if (textures_.find(id) != textures_.end()) return true;

    sf::Texture texture;
    if (!texture.loadFromFile(path)) {
        return false;
    }

    texture.setSmooth(true);
    textures_[id] = std::move(texture);
    return true;
}

bool AssetManager::loadFont(const std::string& id, const std::string& path) {
    if (fonts_.find(id) != fonts_.end()) return true;

    sf::Font font;
    if (!font.loadFromFile(path)) {
        return false;
    }

    fonts_[id] = std::move(font);
    return true;
}

bool AssetManager::hasTexture(const std::string& id) const {
    return textures_.find(id) != textures_.end();
}

bool AssetManager::hasFont(const std::string& id) const {
    return fonts_.find(id) != fonts_.end();
}

int AssetManager::loadSunAnimFrames(const std::string& basePath) {
    if (!sunAnimFrames_.empty()) return static_cast<int>(sunAnimFrames_.size());

    sunAnimFrames_.reserve(29);
    for (int i = 1; i <= 29; ++i) {
        sf::Texture tex;
        if (tex.loadFromFile(basePath + std::to_string(i) + ".png")) {
            sunAnimFrames_.push_back(std::move(tex));
        }
    }
    return static_cast<int>(sunAnimFrames_.size());
}

bool AssetManager::loadDefaultFont() {
    const std::vector<std::string> candidates = {
        "assets/fonts/biaozhuncuhei.ttf",
        "assets/fonts/simhei.ttf",
        "assets/fonts/msyh.ttc",
        "C:/Windows/Fonts/simhei.ttf",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/simsun.ttc",
    };

    for (const auto& path : candidates) {
        if (loadFont("default", path)) {
            return true;
        }
    }

    return false;
}

const sf::Texture* AssetManager::getTexture(const std::string& id) const {
    const auto it = textures_.find(id);
    if (it == textures_.end()) {
        return nullptr;
    }

    return &it->second;
}

const sf::Font* AssetManager::getFont(const std::string& id) const {
    auto it = fonts_.find(id);
    if (it == fonts_.end() && id == "stat_number") {
        it = fonts_.find("default");
    }
    if (it == fonts_.end()) {
        return nullptr;
    }

    return &it->second;
}
