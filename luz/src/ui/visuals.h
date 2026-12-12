#pragma once
#include "feed.h"
#include <string>
#include <vector>

namespace luz::ui {
class Kit;
struct Gfx;
enum class Sky { Dawn, Day, Sunset, Dusk, Night };
inline Sky skyAt(int h) {
    if (h < 0 || h > 23) return Sky::Sunset;
    if (h < 5 || h >= 23) return Sky::Night;
    if (h < 8) return Sky::Dawn;
    if (h < 17) return Sky::Day;
    if (h < 20) return Sky::Sunset;
    return Sky::Dusk;
}
struct Appearance {
    int transparency = 20, blur = 45, neon = 65;
    bool animate = true, reduced = false, banner = true, sound = false;
    std::string design = "auto";
    void load(const std::wstring &file);
    bool motion() const { return animate && !reduced; }
    Sky sky() const;
};

struct Message {
    Entry data;
    int count = 1;
    double start = 0;
    float y = -1;
};
class Notices {
  public:
    void start(bool manager);
    void stop();
    void tick(double t, bool open, const Appearance &look);
    bool active() const { return !shown_.empty(); }
    void paint(Kit &kit, Gfx &g, float w, double t, float hide, float offset = 0);
    static std::vector<Message> history();

  private:
    bool started_ = false, manager_ = false;
    unsigned seen_ = 0;
    double last_ = 0;
    std::vector<Message> shown_;
};
} // namespace luz::ui
