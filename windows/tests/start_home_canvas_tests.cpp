#include "modules/start_home_canvas.hpp"
#include "tests/hud_design_oracle.hpp"
#include "tests/start_text_editor_host.hpp"
#include <iostream>
#include <stdexcept>

namespace s = endfield::modules::startmenu;
namespace d = endfield::modules::design;
namespace {
unsigned checks{};
void check(bool value, const char* why) {
    ++checks;
    if (!value) throw std::runtime_error(why);
}
bool hasSuffix(std::string_view value, std::string_view suffix) {
    return value.size() >= suffix.size() && value.compare(value.size() - suffix.size(), suffix.size(), suffix) == 0;
}
d::Layer* findLayer(d::Layer& layer, std::string_view suffix) {
    if (hasSuffix(layer.id(), suffix)) return &layer;
    for (auto* child : layer.children()) if (auto* found = findLayer(*child, suffix)) return found;
    return nullptr;
}
d::Control* findControl(d::Canvas& canvas, std::string_view suffix) {
    for (auto* control : canvas.page().controls()) if (hasSuffix(control->id(), suffix)) return control;
    return nullptr;
}
endfield::core::Language zh() { return endfield::core::Language::simplifiedChinese; }
void home() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    endfield::tests::StartTextHost editor;context.setEditorHost(&editor);
    d::Context::Appearance appearance;
    appearance.language = zh();
    appearance.accentHex = "FAD41F";
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    s::StartHomeModel model;
    s::StartHomeCanvas canvas(context, model);
    canvas.show(1);
    canvas.setActive(true, 1);
    check(canvas.header().titleTexts().first == "首页", "Home uses the module title");
    const auto* backdrop = findLayer(canvas.root(), "home.backdrop");
    const auto& channels = backdrop && backdrop->content() ? (*backdrop->content())["backgroundColor"]["sRGB"].array() : ehud::data::Json::Array{};
    check(backdrop && channels.size() == 4 && channels[0].number() == 0 && channels[3].number() == 0, "The start centre backdrop is fully transparent");
    auto* notepad = findControl(canvas, "home.app.notepad");
    check(notepad != nullptr, "A pinned app is a prototype tile");
    notepad->activate();
    check(canvas.actions().size() == 1 && canvas.actions()[0].actionId == "launch:notepad" && canvas.actions()[0].expectedRevision == model.revision(),
        "An app tile emits launch:<key> at the current revision");
    auto* search = dynamic_cast<d::TextField*>(findControl(canvas, "home.search"));
    check(search != nullptr, "Home has a search field");
    search->activate();
    check(editor.active==search&&canvas.editingField()==search,"Clicking home search attaches the native editor and registers its focus");
    editor.value="记事";search->editorChanged(editor.value);
    check(model.query() == "记事" && model.searchGeneration() == 1 && canvas.actions().size() == 1,
        "A search keystroke filters in place and emits no action");
    check(findControl(canvas, "home.app.notepad") == notepad, "Filtering does not rebuild the page");
    check(!notepad->layer().hidden(), "A matching tile stays visible");
    auto* edge = findControl(canvas, "home.app.edge");
    check(edge && edge->layer().hidden(), "A non-matching tile is hidden");
    search->setText("");search->editorChanged("");
    check(!edge->layer().hidden(), "Clearing the query restores the tiles");
    search->endEditing(true);check(!canvas.editingText()&&!editor.active,"Home search releases the text editor after commit");
    auto* category = findControl(canvas, "home.cat.c0");
    check(category != nullptr, "A category tile exists");
    category->activate();
    check(canvas.actions().size() == 1 && findControl(canvas, "home.back") != nullptr, "A category opens the sub-page without an action");
}
void searchCatalog() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    d::Context::Appearance appearance;
    appearance.language = zh();
    appearance.accentHex = "FAD41F";
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    s::StartHomeModel model;
    model.setItems({{"hud.notes", "便笺", "Notes", "open:notes", "notes"},
        {"hud.eventLog", "事件日志", "Event Log", "open:eventLog", "eventLog"}});
    s::StartHomeCanvas canvas(context, model);
    canvas.show(1);
    canvas.setActive(true, 1);
    auto* search = dynamic_cast<d::TextField*>(findControl(canvas, "home.search"));
    auto* heading = findLayer(canvas.root(), "home.sec.matches");
    check(heading && heading->hidden(), "The matches section stays hidden without a query");
    check(findControl(canvas, "home.match.hud.notes") != nullptr, "Model rows join the search catalog");
    search->onChange("便笺");
    check(heading && !heading->hidden(), "A query reveals the matches section");
    auto* notes = findControl(canvas, "home.match.hud.notes");
    check(notes && !notes->layer().hidden(), "A matching model row is visible");
    notes->activate();
    check(canvas.actions().size() == 1 && canvas.actions()[0].actionId == "open:notes", "A model match emits its open action");
    search->onChange("关于");
    auto* about = findControl(canvas, "home.match.set.about");
    check(about && !about->layer().hidden(), "Settings categories are searchable");
    about->activate();
    check(canvas.actions().back().actionId == "settings:about", "A settings match deep links its category");
    search->onChange("计算");
    auto* calc = findControl(canvas, "home.match.sys.calculator");
    check(calc && !calc->layer().hidden(), "System places join the search catalog");
    auto* module = findControl(canvas, "home.match.m.hotkeys");
    check(module && module->layer().hidden(), "A non-matching catalog row stays hidden");
    search->onChange("");
    check(heading->hidden(), "Clearing the query hides the matches section again");
    check(notes->layer().hidden(), "Match tiles hide with the section");
    check(!findControl(canvas, "home.app.notepad")->layer().hidden(), "The pinned grid returns");
}
void filteredEmpty() {
    endfield::tests::design_oracle::FakeMeasurer measurer;
    d::Context context(measurer, d::asciiUppercase);
    d::Context::Appearance appearance;
    appearance.language = zh();
    appearance.accentHex = "FAD41F";
    appearance.reduceMotion = true;
    context.apply(appearance, 1);
    s::StartHomeModel model;
    s::StartHomeCanvas canvas(context, model);
    canvas.show(1);
    canvas.setActive(true, 1);
    auto* search = dynamic_cast<d::TextField*>(findControl(canvas, "home.search"));
    search->onChange("zzzznothingmatches");
    auto* empty = findLayer(canvas.root(), "home.empty");
    check(empty && !empty->hidden(), "A query with no match shows the empty state");
    auto* notepad = findControl(canvas, "home.app.notepad");
    check(notepad && notepad->layer().hidden(), "No-match hides every tile");
    check(canvas.actions().empty(), "Filtering emits no action");
}
void liveSearchResults(){
    endfield::tests::design_oracle::FakeMeasurer measurer;d::Context context(measurer,d::asciiUppercase);
    d::Context::Appearance appearance;appearance.reduceMotion=true;context.apply(appearance,1);
    endfield::tests::StartTextHost editor;context.setEditorHost(&editor);
    s::StartHomeModel model;s::StartHomeCanvas canvas(context,model);canvas.show(1);canvas.setActive(true,1);
    std::string requested;model.onSearch=[&](const std::string& query){requested=query;};
    auto* field=dynamic_cast<d::TextField*>(findControl(canvas,"home.search"));field->activate();editor.value="记事";field->editorChanged(editor.value);
    check(requested=="记事","Typing requests the Windows search provider");
    check(model.searching(),"Windows search displays a pending state while querying the index");
    model.setSearchResults("old query",{{"os.old","Old","","search:os.old","old"}});
    check(model.searchResults().empty(),"Stale Windows search responses are ignored");
    s::HomeItem appHit{"os.app.0","记事本","应用","search:os.app.0","app:notepad","app","",true,true,d::ImageSource{d::ImageSource::Kind::memory,"home.search.icon.1",{},1}};
    s::HomeItem fileHit{"os.file.1","记事文件","文件 · 文档","search:os.file.1","C:\\notes.txt","document","",false,true,std::nullopt};
    s::HomeItem webHit{"os.web","在浏览器搜索","记事","search:os.web","https://www.bing.com/search?q=记事","web","",false,false,std::nullopt};
    model.setSearchResults("记事",{appHit,fileHit,webHit});
    check(!model.searching(),"A current search response ends the loading state");
    check(findControl(canvas,"home.search")==field&&canvas.editingField()==field&&editor.active==field,"Asynchronous results preserve the native editor and input focus");
    check(findControl(canvas,"home.match.os.app.0")!=nullptr,"Real Windows search results appear in the home page");
    check(findLayer(canvas.root(),"home.match.os.app.0.icon.border")!=nullptr,"Real icon renders inside an Endfield bordered frame");
    // Enter launches Best Match directly, like Windows Start Menu.
    field->onReturn();
    check(canvas.actions().size()==1&&canvas.actions().back().actionId=="search:os.app.0","Enter launches the best match");
    // Down moves highlight to the next item (document comes before web) and Enter launches it.
    d::KeyInput down;down.virtualKey=d::key::down;check(canvas.keyDown(down,2),"Down highlights the next Windows search result");
    field->onReturn();
    check(canvas.actions().back().actionId=="search:os.file.1","Enter launches the keyboard-selected result (documents ordered before web)");
    // Quick action chips (Admin / Locate) emit their dedicated actions.
    auto* adminChip=findControl(canvas,"home.match.os.app.0.admin");
    auto* revealChip=findControl(canvas,"home.match.os.file.1.reveal");
    check(adminChip!=nullptr&&revealChip!=nullptr,"Eligible search rows expose Admin and Locate quick action chips");
    adminChip->activate();
    check(canvas.actions().back().actionId=="search-admin:os.app.0","Admin chip emits search-admin action");
    revealChip->activate();
    check(canvas.actions().back().actionId=="search-reveal:os.file.1","Locate chip emits search-reveal action");
    // Category filter tabs filter results cleanly.
    auto* docTab=findControl(canvas,"home.filter.doc");
    check(docTab!=nullptr,"Category filter bar is present in Windows search mode");
    docTab->activate();
    check(!findControl(canvas,"home.match.os.file.1")->layer().hidden(),"Document filter keeps document results visible");
    check(findControl(canvas,"home.match.os.app.0")->layer().hidden(),"Document filter hides app results");
    findControl(canvas,"home.filter.all")->activate();
    // Anti-flicker: typing a new query keeps previous results visible while searching.
    editor.value="记事本";field->editorChanged(editor.value);
    check(model.searching()&&!model.searchResults().empty(),"Typing keeps previous search results visible while searching");
    const auto before=canvas.actions().size();
    editor.value="";field->editorChanged(editor.value);field->onReturn();
    check(canvas.actions().size()==before,"Enter in an empty search does not launch any app");
    // Keyword hit stays visible and Tab cycles filter tabs.
    editor.value="亮度";field->editorChanged(editor.value);
    model.setSearchResults("亮度",{{"os.web","在浏览器搜索","亮度","search:os.web","https://www.bing.com/search?q=亮度","web"},
        {"os.setting.display","显示设置","Windows 设置","search:os.setting.display","ms-settings:display","setting"}});
    auto* setting=findControl(canvas,"home.match.os.setting.display");
    check(setting&&!setting->layer().hidden(),"A provider row stays when its title does not contain the query");
    d::KeyInput tab;tab.virtualKey=d::key::tab;check(canvas.keyDown(tab,3),"Tab cycles the category filter bar");
    // Calculator result becomes Best Match and exposes Copy chip.
    editor.value="12*4";field->editorChanged(editor.value);
    model.setSearchResults("12*4",{{"os.calc","= 48","计算结果 · 回车或点击复制","search:os.calc","copy:48","calc","48"}});
    check(findControl(canvas,"home.match.os.calc.copy")!=nullptr,"Calculator result exposes a Copy quick action chip");
    // IME marked return only commits phrase without launching.
    const auto beforePhrase=canvas.actions().size();
    editor.value="画图";field->armMarkedReturn();field->editorChanged(editor.value);
    check(canvas.actions().size()==beforePhrase,"Enter that confirms an IME phrase only submits the query");

    // Customizable pinned apps: pin from search result, persist via save/load, unpin, and reset.
    check(model.pinCustomApp("WeChat","app:Tencent.WeChat"),"Custom Windows app can be pinned to Home");
    check(model.isPinnedTarget("app:Tencent.WeChat"),"Pinned target is tracked");
    const auto savedPins=model.savePinned();
    s::StartHomeModel restored;
    restored.loadPinned(savedPins);
    check(restored.isPinnedTarget("app:Tencent.WeChat"),"Pinned apps survive JSON save/load");
    check(model.unpinApp("app:Tencent.WeChat")&&!model.isPinnedTarget("app:Tencent.WeChat"),"Pinned app can be unpinned");
    // Live Tasks counter shortcut jumps directly to Tasks.
    model.setActiveTaskCount(3);
    auto* tasksBadge=findControl(canvas,"home.tasks.badge");
    check(tasksBadge!=nullptr,"Home shows live Tasks counter shortcut");
    tasksBadge->activate();
    check(canvas.actions().back().actionId=="open:hotkeys","Tasks badge opens the Tasks module");
}
} // namespace

int main() {
    try {
        home();
        searchCatalog();
        filteredEmpty();
        liveSearchResults();
        std::cout << "PASS " << checks << " start home canvas checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << ": " << error.what() << '\n';
        return 1;
    }
}
