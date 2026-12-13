#pragma once
#include <string>

namespace luz::menu {
enum Command {
    DayPart, Hour, Minute, Pace, Traffic, Parked, Crowds, Fade,
    FreezeTime, FreezeWeather, Hazards, Cabin,
    WeatherPick, ScenePick, ResetWorld, Refill, Sweat, Laundry, Dry, Soak,
    WashCar, FixTyres, FixEngine, OpenGlass, CloseGlass, ResetLights
};
struct Session {
    int minutes = -1, weather = -1, scene = -1, pace = 2, fade = 0;
    int traffic = 100, parked = 100, crowds = 100;
    bool paused = false, hold = false, hazards = false, cabin = false;
    int running = -1;
};
struct Climate { const char* key; const wchar_t* name; };
inline constexpr Climate climates[] = {
    {"sunny",L"Sunny"}, {"am_clear",L"Clear"}, {"highpressure",L"High pressure"},
    {"am_mixed",L"Mixed clouds"}, {"fog",L"Fog"}, {"am_fog",L"Dense fog"},
    {"am_heavyrain",L"Heavy rain"}, {"am_thunder_storm",L"Thunderstorm"},
    {"am_thunder_lightning_au",L"Lightning"}, {"am_tropical_storm",L"Tropical storm"},
    {"hurricane",L"Hurricane"}, {"",L"Automatic"}
};
struct Scene { const wchar_t* name; int minutes, weather, traffic; };
inline constexpr Scene scenes[] = {
    {L"Golden Hour",1110,1,100}, {L"Vice Paradise",840,0,100}, {L"Neon Nights",1380,1,100},
    {L"Rainy Vice",1290,6,100}, {L"Tropical Storm",1020,9,100}, {L"Silent Morning",345,4,100},
    {L"Midnight Drive",60,1,20}, {L"First Light",375,3,100}, {L"High Noon",720,2,100}
};
inline constexpr int pacePercent[] = {25,50,100,200,400,800};
inline constexpr int fadeSeconds[] = {0,5,15,30};
inline std::wstring clockLabel(int m) {
    if (m < 0) return L"–";
    return (m<600 ? L"0" : L"") + std::to_wstring(m/60) + (m%60<10 ? L":0" : L":") + std::to_wstring(m%60);
}
inline int nextDayPart(int m, int d) {
    return d>0 ? (m/360+1)%4*360 : ((m+1439)%1440)/360*360;
}
inline int shiftClock(int m, int delta) { return (m + delta + 1440) % 1440; }
}  // namespace luz::menu
