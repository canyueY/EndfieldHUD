// Focused WARP render of the start-menu power sheet: build it on the shared
// design Context, present it through the CenterOverlay sheet route and force
// real rasterization (menu + confirm phases). Isolates the sheet's drawing
// from the full module coverage. Hidden window, offscreen WARP, no user data.
#include "tools/hud_design_overlay_owner.hpp"
#include "modules/start_power_sheet.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <iostream>
#include <stdexcept>
#include <fstream>
#include <algorithm>
using namespace endfield;
namespace d = modules::design;
namespace m = modules;
namespace gpu = native;
namespace {
unsigned checks{};
void check(bool v, const char* s) { ++checks; if (!v) throw std::runtime_error(s); }
struct Window {
    HWND hwnd{};
    Window() {
        WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"EndfieldPowerSheetHidden";
        check(RegisterClassW(&c) != 0, "Register owned fixture");
        hwnd = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP, c.lpszClassName, L"Synthetic", WS_POPUP, 0, 0, 1000, 640, nullptr, nullptr, c.hInstance, nullptr);
        check(hwnd && !IsWindowVisible(hwnd), "Synthetic window hidden");
    }
    ~Window() { if (hwnd) DestroyWindow(hwnd); UnregisterClassW(L"EndfieldPowerSheetHidden", GetModuleHandleW(nullptr)); }
};
core::ModulePresentationSample sample(core::Module module) {
    core::ModulePresentationSample s;
    s.selected = s.requested = module;
    s.current.module = module; s.current.contentFrame = core::moduleLocalContentFrame(module);
    s.current.designScreen = true; s.current.hostClip = false; s.current.attached = true; s.current.opacity = 1;
    s.acceptsModuleInput = true;
    return s;
}
void run(const std::filesystem::path& shader, const std::filesystem::path& output) {
    Window window;
    gpu::Renderer renderer;
    renderer.initialize(window.hwnd, 1000, 640, {gpu::Driver::warpForTests, shader, gpu::RenderTarget::offscreenForTests});
    const auto save=[&](const char* state){
        if(output.empty())return;
        std::filesystem::create_directories(output);
        const auto image=renderer.readback();
        BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);file.bfSize=file.bfOffBits+DWORD(image.pixels.size());
        BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=LONG(image.width);info.biHeight=-LONG(image.height);info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
        std::ofstream stream(output/(std::string(state)+".bmp"),std::ios::binary);
        stream.write(reinterpret_cast<const char*>(&file),sizeof(file));stream.write(reinterpret_cast<const char*>(&info),sizeof(info));
        stream.write(reinterpret_cast<const char*>(image.pixels.data()),std::streamsize(image.pixels.size()));
        check(bool(stream),"Saved native render evidence");
    };
    gpu::LayerRasterizer raster;
    gpu::LayerComposition composition;
    tools::DesignOverlayOptions overlayOptions;
    overlayOptions.raster.pixelsPerPoint = 1; overlayOptions.window = window.hwnd;
    tools::DesignOverlayOwner overlay(raster, overlayOptions);
    auto& context = overlay.context();
    const app::ClientMetrics metrics{1000, 640, 96, 1, 1000, 640};
    overlay.resize(metrics);
    app::ModuleAppearance appearance; appearance.accentSRGB = {250. / 255, 212. / 255, 31. / 255}; appearance.reduceMotion = true;
    overlay.setAppearance(appearance, 0);
    d::Context::Appearance a; a.reduceMotion = true; a.language = core::Language::simplifiedChinese; context.apply(a, 0);
    overlay.setOverlayVisible(true, 0);
    core::source::DesktopChromeSettings chrome; chrome.viewport = {0, 0, 1000, 640};
    const auto center = core::source::DesktopChromeLayout::make(chrome, {}, {}).designToScreen;
    renderer.setCamera(gpu::layerViewportProjection(1000,640));
    const auto frame = [&](double t) {
        chrome.module = core::Module::system;
        const app::ModuleFrame f{center, chrome, sample(core::Module::system), 1, t, true};
        overlay.update(f);
        overlay.upload(renderer);
        std::vector<gpu::LayerCompositionEntry> entries;
        for (const auto& e : overlay.modalEntries()) entries.push_back(e);
        composition.setEntries(renderer, entries);
        composition.present(renderer);
        renderer.draw(false);
        overlay.collected(renderer);
        return entries.size();
    };
    m::startmenu::StartPowerSheet sheet(context);
    sheet.setAccount("Endministrator", "微软账户");
    sheet.setSleepAvailable(true, "");
    sheet.open({300, 320, 48, 48}, {0, 0, d::metric::boxWidth, d::metric::boxHeight});
    bool dismissed = false;
    context.overlay().presentSheet(sheet.layer(), sheet.controls(), [&]{ dismissed = true; },
        [&](const d::KeyInput& key){ return sheet.key(key); });
    check(context.overlay().sheetOpen(), "The power sheet is open on the overlay");
    const auto menuEntries = frame(0.1);
    std::cout << "  power menu: " << menuEntries << " composed entries, " << raster.stats().entries << " raster entries\n";
    check(menuEntries > 0, "The power menu composes on the overlay");
    const auto image = renderer.readback();
    check(image.width > 0 && image.height > 0, "The power menu renders offscreen");
    check(std::any_of(image.pixels.begin(),image.pixels.end(),[](auto byte){return byte!=0;}),"The render contains visible UI pixels");
    save("power-menu");
    for(auto* c:sheet.controls())if(c->id()=="account.open")c->activate();
    check(sheet.accountOpen(),"The account header opens its interactive page");
    check(frame(.15)>0,"Account page composes through the same native scene");save("account-page");
    for(auto* c:sheet.controls())if(c->id()=="account.signout")c->activate();
    check(frame(.17)>0,"Signout confirmation composes");save("signout-confirm");
    for(auto* c:sheet.controls())if(c->id()=="confirm.cancel")c->activate();
    for(auto* c:sheet.controls())if(c->id()=="account.back")c->activate();
    // Drive shutdown to the confirm phase and render it too.
    for (auto* c : sheet.controls()) if (c->id() == "row.shutdown") c->activate();
    check(sheet.phase() == m::startmenu::PowerPhase::confirm, "Shutdown asks for confirmation");
    const auto confirmEntries = frame(0.2);
    std::cout << "  power confirm: " << confirmEntries << " composed entries\n";
    check(confirmEntries > 0, "The confirm phase composes");
    (void)renderer.readback();
    save("power-confirm");
    context.overlay().dismissSheet();
    check(dismissed && !context.overlay().sheetOpen(), "Dismissing runs the callback and closes the sheet");
    (void)frame(0.3);
}
} // namespace
int wmain(int argc, wchar_t** argv) {
    const auto com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    try {
        check(SUCCEEDED(com) && (argc == 2 || argc == 3), "Pass the shader (native/hud.hlsl) and optional evidence directory");
        std::filesystem::path shader(argv[1]);
        run(shader,argc==3 ? std::filesystem::path(argv[2]) : std::filesystem::path{});
        if (SUCCEEDED(com)) CoUninitialize();
        std::cout << "Power sheet render: " << checks << " checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        if (SUCCEEDED(com)) CoUninitialize();
        std::cerr << "Power sheet render after " << checks << ": " << e.what() << '\n';
        return 1;
    }
}
#else
int main() { return 0; }
#endif
