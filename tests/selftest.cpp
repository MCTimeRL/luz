// Offline checks, no game code runs:
//   selftest.exe                                   the console's argument parser and the name table
//   selftest.exe <path>\game_scarlett_master.exe   also the native scan against a game dump (maps
//                                                  the exe as an image, binds natives by id as in game)
#include "../src/core.cpp"

#include <filesystem>

namespace {

int g_failed;

void expect(bool ok, const char* what) {
    printf("%s %s\n", ok ? "pass" : "FAIL", what);
    if (!ok) g_failed++;
}

uint64_t f32(float f) {
    uint32_t b;
    memcpy(&b, &f, 4);
    return b;
}

void parserTests() {
    indexTable();
    auto look = [](const std::string& w, char t, uint64_t out[2]) {
        if (w == "me" && t == 'e') return out[0] = 1, out[1] = 2, true;
        if (w == "$1") return out[0] = 7, out[1] = 8, true;
        return false;
    };
    auto cells = [&](const char* params, const char* line, std::vector<uint64_t> want) {
        std::vector<uint64_t> got;
        std::string err;
        bool ok = consoleArgs(params, consoleTokens(line), 1, look, got, err) && got == want;
        expect(ok, line);
    };
    auto fails = [&](const char* params, const char* line) {
        std::vector<uint64_t> got;
        std::string err;
        bool failed = !consoleArgs(params, consoleTokens(line), 1, look, got, err) && !err.empty();
        expect(failed, (std::string(line) + " is refused: " + err).c_str());
    };
    cells("iii", "SET_CLOCK_TIME 12 0 0", {12, 0, 0});
    cells("iii", "SET_CLOCK_TIME(12, 0, 0)", {12, 0, 0});
    cells("i", "X -1", {0xFFFFFFFFull});
    cells("h", "X \"adder\"", {0xB779A091ull});
    cells("h", "X 0xB779A091", {0xB779A091ull});
    cells("h", "X 0x6B13B6B43F959856", {0x6B13B6B43F959856ull});  // a 64-bit model key stays whole
    cells("i", "X 0x6B13B6B43F959856", {0x3F959856ull});
    cells("f", "X 1.5", {f32(1.5f)});
    cells("f", "X 2", {f32(2.f)});
    cells("eb", "X me false", {1, 2, 0});
    cells("eb", "X 0 on", {0, 0, 1});
    cells("e", "X 1f:2a", {0x1f, 0x2a});
    cells("vf", "X 1 2 3 4", {f32(1.f) | f32(2.f) << 32, f32(3.f), f32(4.f)});
    cells("vf", "X $1 2", {7, 8, f32(2.f)});
    cells("a", "X 0x7FFFFFFFFFFFFFFF", {0x7FFFFFFFFFFFFFFFull});
    cells("a", "X 1.5f", {f32(1.5f)});
    fails("ii", "X 1");
    fails("i", "X 1 2");
    fails("f", "X abc");
    fails("v", "X 1 2");
    fails("e", "X somebody");
    uint64_t c[3] = {5, 1, 0xFFFFFFFF};
    expect(formatCells("ibi", c, 3) == "5, true, -1", "formatCells ibi");
    {
        const std::vector<std::string> ls = {"> GET_ENTITY_COORDS me", "x 12.5, y -3.0", "Größe ok"};
        expect(consoleSelectionText(ls, 0, 2, 0, 19) == "GET_ENTITY_COORDS", "console selection: one word");
        expect(consoleSelectionText(ls, 1, 2, 0, 13) == "COORDS me\r\nx ", "console selection: backwards, two lines");
        expect(consoleSelectionText(ls, 2, 2, 2, 5) == "ößе" || consoleSelectionText(ls, 2, 2, 2, 5) == "öße",
               "console selection: columns are characters");
        expect(consoleSelectionText(ls, 0, 0, 9, 99) == "> GET_ENTITY_COORDS me\r\nx 12.5, y -3.0\r\nGröße ok",
               "console selection: everything, clamped");
    }
    uint64_t key = 0x6B13B6B43F959856ull;
    expect(formatCells("h", &key, 1) == "0x6B13B6B43F959856", "formatCells shows a 64-bit model key whole");
    expect(formatCells("i", c, 3) == "5, 1, 0xFFFFFFFF", "formatCells: cells that don't fit the types show raw");
    auto n = nativeByName("SET_ENTITY_COORDS");
    expect(n && n->id == 0xF9F5FD94F97BC258ull && std::string(n->params) == "evbbbbf", "name table: SET_ENTITY_COORDS");
    auto un = nativeByName("_0XF8D9720AB9633C40");  // the console upper-cases what is typed
    expect(un && un->id == 0xF8D9720AB9633C40ull, "name table: an unnamed native by its typed name");
    expect(cellsOf("v") == 2 && cellsOf("") == 0 && cellsOf("c4") == 4 && cellsOf("i") == 1, "cellsOf");
}

__declspec(noinline) void fakeNative(NativeContext* c) { c->ret[0] = c->args[0] + 1; }

// The tracer's thunk and hook on a stand-in handler: counts, dedups, skips our own calls.
void tracerTests() {
    wchar_t tmp[MAX_PATH];
    GetTempPathW(MAX_PATH, tmp);
    g_home = std::wstring(tmp) + L"lh-tracetest";
    CreateDirectoryW(g_home.c_str(), nullptr);
    std::wstring log = lhDevDir() + L"\\LuzTrace.log";
    DeleteFileW(log.c_str());
    MH_Initialize();
    g_natives[0x1111] = reinterpret_cast<void*>(&fakeNative);
    expect(traceNatives("0x1111").find("tracing 1 natives") == 0, "trace a native by id");
    void (*volatile call)(NativeContext*) = &fakeNative;
    auto run = [&](uint64_t arg) {
        uint64_t args[1] = {arg}, ret[4] = {};
        NativeContext c{args, ret, 1, 1};
        call(&c);
        return ret[0];
    };
    expect(run(41) == 42 && run(41) == 42 && run(7) == 8, "traced handler still works");
    t_ours = true;
    run(99);
    t_ours = false;
    expect(traceStop().find("stopped tracing 1") == 0, "untrace");
    expect(run(5) == 6, "handler works after untrace");
    std::string text;
    if (FILE* f = _wfopen(log.c_str(), L"r")) {
        char b[512];
        while (fgets(b, sizeof(b), f)) text += b;
        fclose(f);
    }
    auto count = [&](const char* s) {
        size_t n = 0;
        for (size_t at = text.find(s); at != std::string::npos; at = text.find(s, at + 1)) n++;
        return n;
    };
    expect(count("_0x0000000000001111(41) -> 42") == 1, "a call is logged once with its argument and result");
    expect(count("_0x0000000000001111(7) -> 8") == 1, "a different call is logged");
    expect(count("(99)") == 0 && count("(5)") == 0, "our own calls and calls after untrace are not logged");
    expect(count("called 3 times") == 1, "the total counts the game's calls only");
    g_natives.erase(0x1111);
}

bool g_faultNow;
int g_flakyCalls;
__declspec(noinline) void flakyNative(NativeContext* c) {
    g_flakyCalls++;
    if (g_faultNow) *static_cast<volatile int*>(nullptr) = 1;
    c->ret[0] = 7;
}

// Issue #9: a native that faults 3 plugin calls in a row is not called again; the console's calls
// neither count nor are cut off.
void cutoffTests() {
    g_tickThread = GetCurrentThreadId();
    g_current = reinterpret_cast<Script*>(1);  // nativeCall only checks that a script is running
    g_natives[0x2222] = reinterpret_cast<void*>(&flakyNative);
    auto call = [](bool counted) {
        nativeInit(0x2222);
        return (counted ? nativeCall() : nativeCallUncounted())[0];
    };
    g_faultNow = true;
    call(true), call(true);
    expect(nativeLastFault() == static_cast<int>(EXCEPTION_ACCESS_VIOLATION), "a fault is caught and reported");
    g_faultNow = false;
    expect(call(true) == 7, "a success after two faults: still called");
    g_faultNow = true;
    call(true), call(true);
    for (int i = 0; i < 5; i++) call(false);
    g_faultNow = false;
    expect(call(true) == 7, "the console's faults don't count");
    g_faultNow = true;
    call(true), call(true), call(true);
    g_faultNow = false;
    int before = g_flakyCalls;
    expect(call(true) == 0 && g_flakyCalls == before, "after 3 faults in a row it is not called again");
    expect(call(false) == 7, "the console still reaches it");
    g_natives.erase(0x2222);
    g_current = nullptr;
    g_tickThread = 0;
}

// blockGameKey through the real GetAsyncKeyState hook, with a stand-in key reader that holds Up (no key is pressed):
// what the game reads (any caller of GetAsyncKeyState) against what LuzHook reads (keyDownRaw).
SHORT WINAPI upHeld(int vk) { return vk == VK_UP ? static_cast<SHORT>(0x8000) : 0; }

void inputTests() {
    inputStart();  // hooks GetAsyncKeyState in this process, as in the game's
    inputKeySourceForTest(&upHeld);
    auto game = [](int vk) { return GetAsyncKeyState(vk) < 0; };
    inputEndFrame();
    expect(game(VK_UP) && keyDownRaw(VK_UP), "no block: the game sees Up held");
    blockGameKey(VK_UP);
    blockGameKey(VK_RETURN);
    inputEndFrame();  // the frame the menu asked it in
    expect(!game(VK_UP) && keyDownRaw(VK_UP), "Up blocked: the game sees nothing, LuzHook still sees Up held");
    inputEndFrame();  // a frame with no block asked (the menu closed)
    expect(game(VK_UP), "the block lapses the next frame: the game sees Up again");
    blockGameKey(VK_RETURN);
    inputEndFrame();
    expect(game(VK_UP), "a block on another key leaves Up to the game");
}

}  // namespace

// Crash reports (crash.cpp) in a folder of their own: an unreported crash of the last session is kept, a report is
// written with the plugin and natives that ran, getLastCrash gives it once, and a clean exit ends the session.
void crashTests() {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring home = std::wstring(temp) + L"luzhook-crashtest";
    const std::wstring dir = home + L"\\crash";
    std::error_code ec;
    std::filesystem::remove_all(home, ec);  // a run before this one
    CreateDirectoryW(home.c_str(), nullptr);
    CreateDirectoryW(dir.c_str(), nullptr);
    auto put = [](const std::wstring& p, const char* s) {
        FILE* f = _wfopen(p.c_str(), L"wb");
        if (f) fputs(s, f), fclose(f);
    };
    auto get = [](const std::wstring& p) {
        std::string s;
        FILE* f = _wfopen(p.c_str(), L"rb");
        if (!f) return s;
        char b[4096];
        size_t n;
        while ((n = fread(b, 1, sizeof(b), f)) > 0) s.append(b, n);
        fclose(f);
        return s;
    };
    put(dir + L"\\session.txt", "state=running\nstart=20261212-010203\n");  // the last game: neither ended nor reported
    put(home + L"\\LuzHook.log", "the last session's log\n");
    crashBegin(home);
    expect(get(dir + L"\\20261212-010203-no-report\\LuzHook.log") == "the last session's log\n",
           "crash: the log of a session that died unreported is kept before a new one begins");
    char buf[1024];
    expect(getLastCrash(buf, sizeof(buf)) > 0 && std::string(buf).find("kind=no-report") != std::string::npos,
           "crash: getLastCrash tells of the unreported end");
    ackLastCrash();
    expect(getLastCrash(buf, sizeof(buf)) == 0, "crash: after ackLastCrash there is nothing to show");
    expect(get(dir + L"\\session.txt").rfind("state=running", 0) == 0, "crash: this session is marked running");

    HMODULE plugin = GetModuleHandleW(L"kernel32.dll");  // stands in for a plugin whose script runs
    crashScript(plugin);
    crashNote(0x6471F11FF69D8A77ull);  // PLAYER_PED_ID
    crashNote(0xF9F5FD94F97BC258ull);  // SET_ENTITY_COORDS
    EXCEPTION_RECORD rec{};
    rec.ExceptionCode = EXCEPTION_ACCESS_VIOLATION;
    rec.ExceptionAddress = reinterpret_cast<void*>(&GetTickCount64);
    rec.NumberParameters = 2;
    rec.ExceptionInformation[0] = 0;
    rec.ExceptionInformation[1] = 0x10;
    CONTEXT ctx{};
    RtlCaptureContext(&ctx);
    EXCEPTION_POINTERS ep{&rec, &ctx};
    crashReportForTest(&ep);
    crashScript(nullptr);
    const int n = getLastCrash(buf, sizeof(buf));
    const std::string last = n > 0 ? buf : "";
    const size_t at = last.find("folder=");
    std::wstring folder;
    if (at != std::string::npos) {
        std::string f = last.substr(at + 7, last.find('\n', at) - at - 7);
        folder.assign(f.begin(), f.end());
    }
    const std::string report = get(folder + L"\\report.txt");
    expect(last.find("kind=crash") != std::string::npos && last.find("access violation") != std::string::npos,
           "crash: getLastCrash gives the exception");
    expect(report.find("read of 0x10") != std::string::npos && report.find("KERNEL32.DLL") != std::string::npos &&
               report.find("SET_ENTITY_COORDS") != std::string::npos && report.find("PLAYER_PED_ID") != std::string::npos,
           "crash: report.txt says where, which script ran, and the last natives by name");
    WIN32_FILE_ATTRIBUTE_DATA a{};
    expect(GetFileAttributesExW((folder + L"\\minidump.dmp").c_str(), GetFileExInfoStandard, &a) && a.nFileSizeLow > 0,
           "crash: a minidump is written");
    expect(get(dir + L"\\session.txt").rfind("state=crashed", 0) == 0, "crash: the session is marked crashed");
}

// The getters snap asks: named ones that take the entity (or nothing) and give a value back; none that hands out
// something new each call.
void snapTests() {
    std::vector<std::string> g = snapGettersForTest();
    auto has = [&](const char* n) { return std::find(g.begin(), g.end(), n) != g.end(); };
    printf("snap asks %zu getters\n", g.size());
    expect(g.size() > 200, "snap: a few hundred getters");
    expect(has("GET_ENTITY_HEALTH") && has("GET_ENTITY_COORDS") && has("IS_PED_IN_ANY_VEHICLE") && has("GET_CLOCK_HOURS"),
           "snap: health, position, in a vehicle, the clock");
    expect(!has("GET_RANDOM_INT_IN_RANGE") && !has("GET_GAME_TIMER") && !has("GET_FRAME_COUNT"),
           "snap: no random numbers, timers or frame counts");
    expect(std::none_of(g.begin(), g.end(), [](const std::string& s) { return s.rfind("_0x", 0) == 0; }),
           "snap: no unnamed natives");
}

// The console's "press": the plugins get the key down, then up the next frame, then the next key.
std::vector<std::pair<DWORD, BOOL>> g_pressed;
void pressedHandler(DWORD vk, WORD, BYTE, BOOL, BOOL, BOOL, BOOL up) { g_pressed.push_back({vk, up}); }
void pressTests() {
    {
        std::lock_guard<std::mutex> lock(g_kbLock);
        g_keyboard.push_back(pressedHandler);
    }
    pressKey(VK_F2, 1);
    pressKey(VK_DOWN, 2);
    expect(pressPending() == 3, "press: three keys queued");
    for (int i = 0; i < 8; i++) pollKeyboard();
    const std::vector<std::pair<DWORD, BOOL>> want = {{VK_F2, FALSE}, {VK_F2, TRUE}, {VK_DOWN, FALSE}, {VK_DOWN, TRUE},
                                                      {VK_DOWN, FALSE}, {VK_DOWN, TRUE}};
    std::vector<std::pair<DWORD, BOOL>> got;
    for (auto& p : g_pressed) if (p.first == VK_F2 || p.first == VK_DOWN) got.push_back(p);
    expect(got == want && pressPending() == 0, "press: down, then up the next frame, in order");
    std::lock_guard<std::mutex> lock(g_kbLock);
    g_keyboard.clear();
}

// Save backups (saves.cpp) on a save folder of its own: one at the start, none while nothing changed, one when a
// save changed; a restore asked for comes back at the next start and the saves it replaced are kept.
void savesTests() {
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring root = std::wstring(temp) + L"luzhook-savestest", home = root + L"\\Luz", data = root + L"\\data";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);  // a run before this one
    CreateDirectoryW(root.c_str(), nullptr);
    CreateDirectoryW(home.c_str(), nullptr);
    CreateDirectoryW((home + L"\\settings").c_str(), nullptr);
    CreateDirectoryW(data.c_str(), nullptr);
    const std::wstring saves = data + L"\\saves", slot = saves + L"\\SARC0015~x";
    CreateDirectoryW(saves.c_str(), nullptr);
    CreateDirectoryW(slot.c_str(), nullptr);
    auto put = [](const std::wstring& p, const char* s) {
        FILE* f = _wfsopen(p.c_str(), L"wb", _SH_DENYWR);
        if (f) fputs(s, f), fclose(f);
    };
    auto get = [](const std::wstring& p) {
        std::string s;
        if (FILE* f = _wfsopen(p.c_str(), L"rb", _SH_DENYNO)) {
            char b[256];
            size_t n;
            while ((n = fread(b, 1, sizeof(b), f)) > 0) s.append(b, n);
            fclose(f);
        }
        return s;
    };
    WritePrivateProfileStringW(L"LuzHook", L"saves", saves.c_str(), (home + L"\\settings\\LuzHook.ini").c_str());
    put(slot + L"\\0", "first");
    auto count = [] {
        char b[4096];
        getSaveBackups(b, sizeof(b));
        int n = 0;
        for (const char* p = b; *p; p++) n += *p == '\n';
        return n;
    };
    savesBegin(home);
    expect(count() == 1, "saves: a backup when the game starts");
    Sleep(1100);
    savesBegin(home);
    expect(count() == 1, "saves: none while nothing changed");
    char list[4096];
    getSaveBackups(list, sizeof(list));
    const std::string first(list, strchr(list, '\t') - list);
    Sleep(1100);
    put(slot + L"\\0", "second");
    expect(savesBackup("before-test") == 1 && count() == 2, "saves: savesBackup copies now");
    expect(savesRestore("..\\x") == 0 && savesRestore("nothing") == 0, "saves: no restore of a name that is not a backup");
    expect(savesRestore(first.c_str()) == 1, "saves: a restore is asked for");
    Sleep(1100);
    savesBegin(home);
    expect(get(slot + L"\\0") == "first", "saves: the backup is back at the next start");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW((data + L"\\saves-before-luz-*").c_str(), &fd);
    bool kept = false;
    if (h != INVALID_HANDLE_VALUE) {
        kept = get(data + L"\\" + fd.cFileName + L"\\SARC0015~x\\0") == "second";
        FindClose(h);
    }
    expect(kept, "saves: the saves it replaced are kept beside them");
}

int wmain(int argc, wchar_t** argv) {
    parserTests();
    savesTests();
    pressTests();
    snapTests();
    crashTests();
    tracerTests();
    inputTests();    cutoffTests();
    // Before any search (or after one that found nothing) every feature that needs an engine pattern is off, and says
    // which pattern.
    expect(patternNeed({P_PIN, P_UNPIN}) == "off: engine pattern pin, unpin not found in this game (see LuzHook.log)",
           "no patterns resolved: spawning and pin are off, with the reason");
    {
        char pats[256];
        getPatterns(pats, sizeof(pats));
        expect(std::string(pats).rfind("0 of 6 engine patterns resolved; not found: pin, unpin, script_call", 0) == 0, pats);
    }
    if (argc >= 2) {
        g_base = reinterpret_cast<uint8_t*>(LoadLibraryExW(argv[1], nullptr, LOAD_LIBRARY_AS_IMAGE_RESOURCE)) - 2;
        if (reinterpret_cast<uintptr_t>(g_base) < 0x1000) { fprintf(stderr, "cannot map %ls\n", argv[1]); return 2; }
        size_t n = scanNatives();
        auto rva = [](uint64_t id) {
            auto it = g_natives.find(id);
            return it == g_natives.end() ? 0ull : static_cast<unsigned long long>(static_cast<uint8_t*>(it->second) - g_base);
        };
        printf("build %u, natives %zu, PLAYER_PED_ID +0x%llX, GET_FRAME_COUNT +0x%llX\n",
               ntOf(g_base)->FileHeader.TimeDateStamp, n, rva(kPlayerPedId), rva(kGetFrameCount));
        expect(n == 6820 && rva(kPlayerPedId) == 0x4504480 && rva(kGetFrameCount) == 0x3E85700 &&
                   rva(0xF9F5FD94F97BC258ull) == 0x3C13760,  // SET_ENTITY_COORDS
               "native scan");
        expect(namesGamePdb(g_base), "the game is known by its PDB name");
        expect(!namesGamePdb(reinterpret_cast<uint8_t*>(GetModuleHandleW(L"kernel32.dll"))),
               "another module is not taken for the game");
        // The natives "flow pass" calls by id (Discovery bit, stats bus pass and result), at their handlers in
        // natcalls.json of build 1.0.2.1.
        expect(rva(0xF7049FB4CE6EA969ull) == 0x3CD8A00 && rva(0xB3482A05B38622A2ull) == 0x44643D0 &&
                   rva(0xD247C0815238CA93ull) == 0x4464380,
               "flow pass natives F704 / B348 / D247 bound as in build 1.0.2.1");
        // The exe functions flow.cpp calls directly (kScriptCall, kNewObj): int3 padding, then their first 16 bytes.
        struct { uint32_t rva; uint8_t head[16]; const char* what; } fns[] = {
            {0x3DE1F10, {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B},
             "script_call 0x3DE1F10 starts as in build 1.0.2.1"},
            {0x7CD470, {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8D, 0x5C, 0x24, 0x28, 0x48, 0x89, 0xCE, 0x48},
             "newobj helper 0x7CD470 starts as in build 1.0.2.1"},
        };
        for (auto& fn : fns)
            expect(g_base[fn.rva - 1] == 0xCC && memcmp(g_base + fn.rva, fn.head, 16) == 0, fn.what);
        // The engine patterns (patterns.cpp): each matches exactly once in this exe, at the address the code called
        // or read before they replaced it.
        ULONGLONG t0 = GetTickCount64();
        patternsResolve(g_base);
        printf("patterns searched in %llu ms\n", GetTickCount64() - t0);
        const uint32_t was[P_COUNT] = {0x381A110, 0x205D410, 0x3DE1F10, 0x7CD470, 0xABCE178, 0xABCE1E8};
        for (int i = 0; i < P_COUNT; i++) {
            const PatternResult& r = pattern(static_cast<EnginePattern>(i));
            unsigned long long at = r.at ? static_cast<unsigned long long>(r.at - g_base) : 0;
            char what[128];
            snprintf(what, sizeof(what), "pattern %s: %d match, game+0x%llX (1.0.2.1 address 0x%X)", r.name, r.matches, at,
                     was[i]);
            expect(r.matches == 1 && at == was[i], what);
            printf("  %s\n", what);
        }
        char pats[256];
        getPatterns(pats, sizeof(pats));
        expect(strcmp(pats, "6 of 6 engine patterns resolved") == 0 && patternNeed({P_PIN, P_UNPIN}).empty(), pats);
        // flow jump's GC check (kTlsHeap, kHeapCollections): the allocator's mov rcx, [r14+0x1470] and the collection's
        // two inc qword [rsi+0x3978].
        const uint8_t heap[] = {0x49, 0x8B, 0x8E, 0x70, 0x14, 0, 0}, count[] = {0x48, 0xFF, 0x86, 0x78, 0x39, 0, 0};
        expect(memcmp(g_base + 0x5369279, heap, 7) == 0 && memcmp(g_base + 0x3E1B20D, count, 7) == 0 &&
                   memcmp(g_base + 0x3E1B347, count, 7) == 0,
               "VM heap at TLS +0x1470 and its collection count at +0x3978 as in build 1.0.2.1");
    }
    printf(g_failed ? "FAIL (%d)\n" : "PASS\n", g_failed);
    return g_failed ? 1 : 0;
}
