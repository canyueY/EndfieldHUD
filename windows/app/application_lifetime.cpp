// Visible run loop, ordered shutdown and teardown of the Application owner.
#include "app/application_impl.hpp"
#include "modules/start_settings_hub.hpp"
#include "modules/start_clash_canvas.hpp"
#include <cstdio>
#include <iostream>
#include <fstream>
#include <wtsapi32.h>
#include <uiautomation.h>

namespace endfield::app {
void Application::Impl::cleanup(){if(cleaned)return;cleaned=true;ready=false;stopping=true;tray.reset();
    if(displayNotification){UnregisterPowerSettingNotification(static_cast<HPOWERNOTIFY>(displayNotification));displayNotification=nullptr;}
    if(sessionNotification&&host.hwnd()){WTSUnRegisterSessionNotification(static_cast<HWND>(host.hwnd()));sessionNotification=false;}
    if(mediaPicker)mediaPicker->cancel();mediaPicker.reset();
    // The HUD drop route and the UI Automation tree stop before any owner
    // goes: clients holding fragments get UIA_E_ELEMENTNOTAVAILABLE.
    hudDrop->owner=nullptr;hudDrop->paths.clear();hudDropActive=false;dropHoverOwner=nullptr;
    if(automation){automation->shutdown();automation.reset();UiaDisconnectAllProviders();}
    projectionHandoff.cancel();projectionDrop->enabled=false;if(shelf)shelf->setExternalDropCallbacks({},now());releaseProjection();
    if(projectionIsolation){registry.remove(*projectionIsolation);projectionIsolation.reset();}
    try{composition.detach(renderer);}catch(...){renderer.reset();}
    // GPU release in reverse registration order: Archive/Calendar/Work Mode
    // fields borrow Notes' activated TSF manager, so Notes releases last.
    if(renderer.stats().initialized)registry.releaseAll(renderer);
    if(moduleContrast&&renderer.stats().initialized){try{(void)moduleContrast->scene.releaseResources(renderer);}catch(...){}}moduleContrast.reset();
    // Owners are destroyed in the established order after every GPU release.
    const auto drop=[&](std::unique_ptr<ModuleOwner>&adapter){unregisterModule(adapter);};
    if(clockAutomation){registry.remove(*clockAutomation);clockAutomation.reset();}
    if(navigationAutomation){registry.remove(*navigationAutomation);navigationAutomation.reset();}
    // Added module owners may borrow Notes' TSF manager: destroy them first,
    // after withdrawing every area service and any pending area dialog.
    // The ID card presenter borrows the label scene and SourceScene and is
    // connected to the profile area's feed: disconnect before the area goes.
    if(idCard){idCard->disconnect();idCard.reset();}
    areaPicker={};if(areaHost)areaHost->clearServices();
    facilityOwner=nullptr;
    for(auto it=externalModules.rbegin();it!=externalModules.rend();++it){registry.remove(*it->owner);it->owner.reset();}externalModules.clear();
    // Area exports finished or were cancelled with their owners; the second
    // executor joins before the shared one (its completions post the same notice).
    if(longWork){longWork->waitIdle();longWork->drain();longWork.reset();}
    archive=nullptr;drop(archiveModuleOwner);
    calendar=nullptr;drop(calendarModuleOwner);calendarState.reset();calendarNotifications.reset();if(utility&&calendarRoute)utility->invalidate(calendarRoute,false);calendarRepository.reset();calendarCivil.reset();calendarFixture.reset();
    // Projection's page borrows Notes' TSF manager and the shared Context too.
    drop(projectionModuleOwner);drop(settingsModuleOwner);settingsUI.reset();dropBatteryOwner();workModeCanvas=nullptr;drop(workModeModuleOwner);workMode.reset();drop(notesCentreModuleOwner);drop(notesModuleOwner);notes.reset();
    activityTelemetry.reset();activityPlan.stop();activityProbe.reset();
    drop(shelfModuleOwner);shelf.reset();dropClipboardOwner();dropVolumeOwner();dropEventLogOwner();dropStorageOwner();storage.reset();dropActivityOwner();activity.reset();
    reader=nullptr;drop(readerModuleOwner);readerOwner.reset();game=nullptr;drop(gameModuleOwner);gameSession.reset();map=nullptr;drop(mapModuleOwner);mapSaves.reset();mapStore.reset();if(utility&&mapLoadRoute)utility->invalidate(mapLoadRoute);
    // The shared design Context outlives every design owner (they borrow it).
    // A canvas still registered is an owner missing above: the Context then
    // stays to member destruction (every owner is declared after it).
    bool designKept{};
    if(hudElements){registry.remove(*hudElements);hudElements.reset();}
    // The power sheet is not a registered Canvas, but its arena borrows the
    // Context's deadlines too. Detach its controls/layers and destroy it while
    // that Context is still alive, including when the sheet was dismissed.
    if(powerSheet){
        if(designOverlay)designOverlay->context().overlay().dismissSheet();
        powerSheet.reset();
    }
    if(designOverlay){registry.remove(*designOverlay);
        if(designOverlay->context().canvases().empty())designOverlay.reset();
        else{designKept=true;const char*line="EndfieldHUD teardown: a design canvas outlived its owner's drop; the shared design Context is kept\n";std::fputs(line,stderr);OutputDebugStringA(line);}}
    designClipboard.reset();
    // Retire state routes before the shared file executor; accepted immutable
    // writes finish on its existing shutdown barrier, with callbacks dead.
    // The audio worker restores owned per-app levels and joins before the HWND
    // that receives its notice is destroyed.
    if(audio)audio->stop();audio.reset();
    if(clipboardProvider)clipboardProvider->close();clipboardProvider.reset();
    if(systemServices)systemServices->stop();systemServices.reset();
    archiveService.reset();settingsSaves.reset();eventSaves.reset();utility.reset();activityCatalog.reset();activityDisk.reset();
    if(mediaBroker){try{mediaBroker->collectRetired();if(archiveMediaClient)mediaBroker->detachClient(archiveMediaClient);if(notesMediaClient)mediaBroker->detachClient(notesMediaClient);}catch(...){}mediaBroker.reset();}
    mediaVideos.reset();mediaImages.reset();if(mediaDecoder)mediaDecoder->stop();mediaDecoder.reset();
    backdrop.reset();renderer.reset();try{host.setCursor(nullptr);host.destroy();}catch(...){}
    need(production()||!designKept,"Every design owner is dropped before the shared design Context");
}

// The owner drops cleanup runs in its order and a module repair runs alone
// (the registry slot, the canvas, its artwork and icon queues go; the data
// services stay).
void Application::Impl::dropActivityOwner(){unregisterModule(activityModuleOwner);}
void Application::Impl::dropStorageOwner(){unregisterModule(storageModuleOwner);}
void Application::Impl::dropEventLogOwner(){eventLogCanvas=nullptr;unregisterModule(eventLogModuleOwner);}
void Application::Impl::dropClipboardOwner(){clipboardCanvas=nullptr;unregisterModule(clipboardModuleOwner);}
void Application::Impl::dropBatteryOwner(){unregisterModule(batteryModuleOwner);battery=nullptr;}
void Application::Impl::dropVolumeOwner(){volumeCanvas=nullptr;unregisterModule(volumeModuleOwner);if(utility&&volumeIconRoute){utility->invalidate(volumeIconRoute);volumeIconRoute=0;}volumeIcons.reset();}

int Application::Impl::runVisible(){
    // The design density for the first opening, derived before its clock starts.
    holdDesignDensity();
    // Initialization must not consume the opening timeline while the HWND is
    // still hidden. Hotkey openings already use their actual event timestamp.
    const auto openingTime=now();
    if(production()){
        // First run waits for the preference record and its launch marker.
        launchPending=true;
        if(settingsLoaded){launchPending=false;perform(lifecycle.launch(args.startup,settingsSaves&&settingsSaves->status().launched,diagnosticRun()),openingTime);reopenAfterLaunch(openingTime);}
        else if(!settingsSaves){launchPending=false;perform(lifecycle.launch(args.startup,false,true),openingTime);reopenAfterLaunch(openingTime);}
    }else perform(lifecycle.toggle(),openingTime); // An explicit development launch opens at once.
    scheduleDeadline();
    // Opt-in integration verification only on an explicitly isolated data root:
    // real production owners and message loop, exclusively fake power calls.
    wchar_t powerExitAction[16]{};
    if(args.isolatedDataRoot&&GetEnvironmentVariableW(L"ENDFIELDHUD_VERIFY_POWER_EXIT",powerExitAction,16)){
        const std::wstring_view action(powerExitAction);
        need(action==L"shutdown"||action==L"restart","Power exit verification action must be shutdown or restart");
        wchar_t failureMode[2]{};
        const bool rejectPower=GetEnvironmentVariableW(L"ENDFIELDHUD_VERIFY_POWER_FAILURE",failureMode,2)&&failureMode[0]==L'1';
        unsigned shutdownCalls{},restartCalls{},lockCalls{},sleepCalls{},signoutCalls{};
        const auto accepted=[&]{if(rejectPower)SetLastError(ERROR_PRIVILEGE_NOT_HELD);return !rejectPower;};
        powerCalls={[&]{++lockCalls;return true;},[&]{++sleepCalls;return true;},[&]{++shutdownCalls;return accepted();},[&]{++restartCalls;return accepted();},[]{return true;},[]{return false;},[&]{++signoutCalls;SetLastError(ERROR_PRIVILEGE_NOT_HELD);return false;}};
        SetErrorMode(GetErrorMode()|SEM_NOGPFAULTERRORBOX);
        const auto until=Clock::now()+std::chrono::seconds(30);
        while(!settingsLoaded&&Clock::now()<until&&host.pumpOnce(20)){}
        need(settingsLoaded,"Power exit verification loads settings");
        perform(lifecycle.openOverlay(),now());
        while(lifecycle.phase()!=core::SystemOverlayPhase::open&&Clock::now()<until&&host.pumpOnce(20)){}
        wchar_t accountVerification[2]{};
        if(GetEnvironmentVariableW(L"ENDFIELDHUD_VERIFY_REAL_ACCOUNT",accountVerification,2)&&accountVerification[0]==L'1'){
            while((powerAccountIdentity.empty()||!powerAccountAvatar)&&Clock::now()<until&&host.pumpOnce(20)){}
            need(!powerAccountIdentity.empty()&&powerAccountIdentity.find('@')!=std::string::npos&&powerAccountAvatar.has_value()&&powerAccountName!="Endministrator",
                "Real current-user Microsoft email, display name and avatar are loaded");
            std::cout<<"Real Microsoft account fields loaded (values omitted)\n";
        }
        presentPowerSheet(now());
        need(powerSheet&&designOverlay->context().overlay().sheetOpen(),"Production repro opens sheet");
        const auto click=[&](std::string_view id){
            for(auto*c:designOverlay->context().overlay().router().controls())if(c->id()==id){
                const auto r=c->rect(designOverlay->context().overlay().layer());
                const auto plane=core::Projection::viewport(gpu::layerViewportProjection(metrics.pixelWidth,metrics.pixelHeight)*core::Matrix4::scale(metrics.scale,metrics.scale)*source::designBoxWorld(*chromePlan->projection().center),metrics.pixelWidth,metrics.pixelHeight);
                const auto q=plane.project({r.x+r.width*.5,r.y+r.height*.5});need(q.has_value(),"Power control projects to the window");
                const core::Point point{q->x/metrics.scale,q->y/metrics.scale};
                need(point.x>=0&&point.y>=0&&point.x<metrics.width&&point.y<metrics.height,"Power control stays within the window");
                (void)onPointer({PointerKind::down,PointerButton::left,point.x,point.y});
                (void)onPointer({PointerKind::up,PointerButton::left,point.x,point.y});return;
            }
            throw std::runtime_error("Production repro control missing");};
        // Optional renderer evidence from this isolated, fake-power run. This
        // captures only our native render target, never the user's desktop.
        const auto capture=[&](const wchar_t* name){
            wchar_t directory[1024]{};const auto length=GetEnvironmentVariableW(L"ENDFIELDHUD_VERIFY_POWER_CAPTURE",directory,1024);
            if(!length||length>=1024)return;
            const auto end=Clock::now()+std::chrono::milliseconds(250);
            while(Clock::now()<end&&host.pumpOnce(20)){}
            renderer.draw(false);
            const auto image=renderer.readback();const fs::path path(directory);fs::create_directories(path);
            BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);file.bfSize=file.bfOffBits+DWORD(image.pixels.size());
            BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=LONG(image.width);info.biHeight=-LONG(image.height);info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
            std::ofstream output(path/(std::wstring(name)+L".bmp"),std::ios::binary);
            output.write(reinterpret_cast<const char*>(&file),sizeof(file));output.write(reinterpret_cast<const char*>(&info),sizeof(info));
            output.write(reinterpret_cast<const char*>(image.pixels.data()),std::streamsize(image.pixels.size()));need(bool(output),"Power verification captures native pixels");
        };
        capture(L"production-power-menu");
        click("account.open");need(powerSheet->accountOpen(),"Production account header opens the interactive profile");capture(L"production-account-page");
        click("account.back");need(!powerSheet->accountOpen(),"Account Back restores the power menu");
        click("row.lock");need(lockCalls==1&&!quitRequested&&!stopping,"Lock dispatches once without quitting the HUD");
        presentPowerSheet(now());
        click("row.sleep");need(sleepCalls==1&&!quitRequested&&!stopping,"Sleep dispatches once without quitting the HUD");
        presentPowerSheet(now());
        click("account.open");click("account.signout");
        need(signoutCalls==0&&powerSheet->phase()==modules::startmenu::PowerPhase::confirm,"Signout waits for explicit confirmation");
        click("confirm.cancel");need(powerSheet->accountOpen()&&signoutCalls==0,"Cancelling signout preserves the session");
        click("account.signout");click("confirm.ok");
        need(signoutCalls==1&&!quitRequested&&!stopping,"A failed signout leaves the application running");
        designOverlay->context().overlay().clearToast();presentPowerSheet(now());
        wchar_t settingsCapture[2]{};
        if(GetEnvironmentVariableW(L"ENDFIELDHUD_VERIFY_SETTINGS",settingsCapture,2)&&settingsCapture[0]==L'1'){
            designOverlay->context().overlay().dismissSheet();
            perform(lifecycle.selectModule(core::Module::about),now());
            const auto settle=Clock::now()+std::chrono::milliseconds(600);while(Clock::now()<settle&&host.pumpOnce(20)){}
            auto* hub=dynamic_cast<modules::startmenu::StartSettingsHub*>(settingsUI->core().canvas(core::Module::about));
            need(hub!=nullptr,"Settings hub is mounted in production");
            for(const auto category:modules::startmenu::settingsCategories){
                const auto id="settings.category."+std::string(modules::startmenu::settingsLabel(category));
                modules::design::Control* target=nullptr;for(auto* c:hub->page().controls())if(c->id()==id){target=c;break;}
                need(target!=nullptr,"Settings category control exists");
                const auto press=[&](modules::design::Control& control){
                    const auto r=control.rect(hub->root());
                    const auto plane=core::Projection::viewport(gpu::layerViewportProjection(metrics.pixelWidth,metrics.pixelHeight)*core::Matrix4::scale(metrics.scale,metrics.scale)*source::designBoxWorld(*chromePlan->projection().center),metrics.pixelWidth,metrics.pixelHeight);
                    const auto q=plane.project({r.x+r.width*.5,r.y+r.height*.5});need(q.has_value(),"Settings control projects");
                    (void)onPointer({PointerKind::down,PointerButton::left,q->x/metrics.scale,q->y/metrics.scale});
                    (void)onPointer({PointerKind::up,PointerButton::left,q->x/metrics.scale,q->y/metrics.scale});
                };
                press(*target);const auto wait=Clock::now()+std::chrono::milliseconds(500);while(Clock::now()<wait&&host.pumpOnce(20)){}
                need(hub->category()==category,"Native pointer selects the requested Settings category");
                const auto name=L"production-settings-"+std::to_wstring(unsigned(category));capture(name.c_str());
                need(hub->mounted().contentWidth()==modules::startmenu::settingsContentWidth,"Settings content reflows inside the Archive-sized column");
                if(category==modules::startmenu::SettingsCategory::display){
                    need(hub->mounted().performAccessibilityAction("modules",now()),"Modules settings opens");
                    const auto subpage=Clock::now()+std::chrono::milliseconds(500);while(Clock::now()<subpage&&host.pumpOnce(20)){}
                    capture(L"production-settings-modules");
                    auto* back=hub->mounted().header().back();need(back!=nullptr,"The full-width header provides Back");press(*back);
                    const auto returned=Clock::now()+std::chrono::milliseconds(500);while(Clock::now()<returned&&host.pumpOnce(20)){}
                    need(hub->mounted().section()=="main","Native Back returns from the settings sub-page");
                }
            }
            presentPowerSheet(now());
        }
        wchar_t clashVerification[2]{};
        if(GetEnvironmentVariableW(L"ENDFIELDHUD_VERIFY_CLASH",clashVerification,2)&&clashVerification[0]==L'1'){
            designOverlay->context().overlay().dismissSheet();
            perform(lifecycle.selectModule(core::Module::display),now());
            const auto connectedUntil=Clock::now()+std::chrono::seconds(12);
            while(!startClash.state().ready&&Clock::now()<connectedUntil&&host.pumpOnce(20)){}
            need(startClash.state().ready&&!startClash.state().groups.empty()&&startClash.state().version!="stand-in","Native production Clash connects to the real local core");
            auto* clash=dynamic_cast<modules::startmenu::StartClashCanvas*>(settingsUI->core().canvas(core::Module::display));
            need(clash!=nullptr,"Native production Clash canvas is mounted");
            const auto settleClash=[&]{const auto deadline=Clock::now()+std::chrono::milliseconds(600);while(Clock::now()<deadline&&host.pumpOnce(20)){};};
            settleClash();capture(L"production-clash-general");
            clash->setTab(1);settleClash();capture(L"production-clash-proxies");
            clash->setTab(2);settleClash();capture(L"production-clash-profiles");
            clash->setTab(4);settleClash();capture(L"production-clash-connections");
            std::cout<<"Real local Clash core state and native pages loaded (node and connection values omitted)\n";
            presentPowerSheet(now());
        }
        wchar_t homeSearchVerification[2]{};
        if(GetEnvironmentVariableW(L"ENDFIELDHUD_VERIFY_HOME_SEARCH",homeSearchVerification,2)&&homeSearchVerification[0]==L'1'){
            designOverlay->context().overlay().dismissSheet();perform(lifecycle.selectModule(core::Module::system),now());
            const auto settle=Clock::now()+std::chrono::milliseconds(1500);while(Clock::now()<settle&&host.pumpOnce(20)){}
            auto* home=dynamic_cast<modules::startmenu::StartHomeCanvas*>(settingsUI->core().canvas(core::Module::system));need(home!=nullptr,"Home search canvas is mounted");
            modules::design::TextField* field=nullptr;for(auto* c:home->page().controls())if(c->id()=="home.search")field=dynamic_cast<modules::design::TextField*>(c);
            need(field!=nullptr,"Home search field exists");const auto rect=field->rect(home->root());const auto plane=core::Projection::viewport(gpu::layerViewportProjection(metrics.pixelWidth,metrics.pixelHeight)*core::Matrix4::scale(metrics.scale,metrics.scale)*source::designBoxWorld(*chromePlan->projection().center),metrics.pixelWidth,metrics.pixelHeight);
            const auto q=plane.project({rect.x+rect.width/2,rect.y+rect.height/2});need(q.has_value(),"Home search projects");
            (void)onPointer({PointerKind::down,PointerButton::left,q->x/metrics.scale,q->y/metrics.scale});(void)onPointer({PointerKind::up,PointerButton::left,q->x/metrics.scale,q->y/metrics.scale});need(field->editing(),"Native pointer focuses home search");
            (void)onKey({KeyKind::unicodeCharacter,U'记'});(void)onKey({KeyKind::unicodeCharacter,U'事'});
            const auto resultsUntil=Clock::now()+std::chrono::seconds(15);while(startHome.searchResults().empty()&&Clock::now()<resultsUntil&&host.pumpOnce(20)){}
            need(startHome.query()=="记事"&&!startHome.searchResults().empty(),"Native Unicode input reaches Windows search and renders results");
            need(home->editingField()==field,"Search results preserve the focused native editor");capture(L"production-windows-search");
            field->endEditing(true);presentPowerSheet(now());
        }
        click(action==L"restart"?"row.restart":"row.shutdown");
        need(shutdownCalls==0&&restartCalls==0,"Power action waits for confirmation");
        click("confirm.ok");
        need(shutdownCalls==(action==L"shutdown"?1u:0u)&&restartCalls==(action==L"restart"?1u:0u),"Exactly the selected fake power action runs once");
        if(rejectPower){
            const auto&toast=designOverlay->context().overlay().toastState().current();
            need(toast&&toast->caption.find("1314")!=std::string::npos,"A rejected Windows request shows its error code");
            const auto settleUntil=Clock::now()+std::chrono::milliseconds(600);
            while(Clock::now()<settleUntil&&host.pumpOnce(20)){}
            need(!stopping&&!quitRequested&&!closing&&lifecycle.phase()==core::SystemOverlayPhase::open,
                "A rejected Windows power request keeps the HUD running");
            shutdownVisible();powerCalls={};
            std::cout<<"Power failure verification passed (fake OS calls)\n";
            return 0;
        }
        while(!stopping&&Clock::now()<until&&host.pumpOnce(20)){}
        need(stopping,"Production repro drains shutdown");
        shutdownVisible();
        need(!powerSheet&&!designOverlay,"Power sheet and shared Context are released during cleanup");
        powerCalls={};
        std::cout<<"Power exit verification passed (fake OS calls)\n";
        return 0;
    }
    host.run();
    shutdownVisible();
    return 0;
}

// A fresh run after GPU device loss reopens the module the HUD showed.
void Application::Impl::reopenAfterLaunch(double time){
    const auto module=std::exchange(args.reopenModule,std::nullopt);
    if(!module||!visibleMode())return;
    perform(lifecycle.openSettingsModule(*module),time);
    if(session->phase()!=core::VisibilityPhase::concealed&&!closing&&!stopping){host.show();refresh(time);}
}
// ENDFIELDHUD_STARTUP_TRACE / --startup-trace: written once, when both traced
// openings completed or at shutdown with what was recorded (numbers only).
void Application::Impl::writeStartupTrace(){
    if(!startupTrace||startupTraceWritten||args.startupTrace.empty())return;startupTraceWritten=true;
    try{
        std::error_code ignored;fs::create_directories(args.startupTrace.parent_path(),ignored);
        constexpr std::size_t bound=4*1024*1024;
        auto report=startupTrace->report(startup.rows(),preparedMS);
        report["embeddedShaders"]=renderer.stats().embeddedShaders;report["hiddenSyntheticClock"]=!visibleMode();
        if(args.liveDiagnostics.empty())report["openingStages"]=probe.rows; // per traced opening: frame stage calls, totals and maxima (ms)
        ehud::data::detail::replaceFile(args.startupTrace,ehud::data::detail::readFile(args.startupTrace,bound),report.encode(),bound);
    }catch(const std::exception&e){
        if(!production())throw;
        const auto line=std::string("EndfieldHUD startup trace could not be written (")+typeid(e).name()+")\n";std::fputs(line.c_str(),stderr);OutputDebugStringA(line.c_str());
    }
}
void Application::Impl::shutdownVisible(){
    writeStartupTrace();
    if(!args.liveDiagnostics.empty()){
        if(probe.enabled){probe.flush(now());probe.enabled=false;gpu::setTextInputDiagnosticsEnabled(false);}
        Json report=Json::Object{{"scope","Isolated synthetic visible HUD, actual text service, inclusive CPU stage durations; no document text or desktop capture"},{"phases","0 opening/idle; 1 focused editor; 2 focused editor with controlled tilt; 3 after editing"},{"samples",probe.rows}};
        ehud::data::detail::replaceFile(args.liveDiagnostics,std::nullopt,report.encode(),1024*1024);
    }
    ready=false;stopping=true;tray.reset();if(workMode)isolate(workModeModuleOwner,"shutdown",[&]{workMode->shutdown(now());});host.requestStop();if(mediaPicker)mediaPicker->cancel();
    if(!sessionEnded){
        if(archive){bool finished=true;isolate(archiveModuleOwner,"shutdown",[&]{finished=archive->finishEditing(now());});need(finished,"Archive text transaction is still active at shutdown");need(archiveService->flush(),"Archive changes could not be saved; draft retained until explicit shutdown failure");}
        if(calendar){bool dismissed=true;isolate(calendarModuleOwner,"shutdown",[&]{dismissed=calendarModuleOwner->finishEditing(now());});need(dismissed,"Calendar text transaction is still active at shutdown");}need(flushCalendar(),"Calendar changes could not be saved");
        if(readerOwner)need(readerOwner->flush(),"Reader changes could not be saved");
        if(settingsSaves)need(settingsSaves->flush(),"Settings changes could not be saved");if(eventSaves)eventSaves->flush(now());
    }
    projectionHandoff.cancel();projectionDropRoute(false,now());releaseProjection();backdrop.reset();
    if(visibleMode())need(backdrop.stats().hostAttributeRestored,"Source preview could not restore its original host-backdrop flag");
    if(readerTrace)readerTrace->save(args.dataRoot/"reader-scroll-trace.json");cleanup();if(backdropQueue)backdropQueue->finish();pendingShelfReveal.reset();pendingStorageSettings=false;pendingLink.reset(); // A hand-off still pending at quit is dropped (OverlayController).
}

Application::Application(ApplicationOptions options):impl_(std::make_unique<Impl>(std::move(options))){}
Application::~Application()=default;
int Application::run(){
    if(impl_->args.mode==ApplicationMode::hiddenBenchmark)throw std::logic_error("Hidden benchmark runs through runHiddenVerification");
    return impl_->runVisible();
}
void Application::activate(std::span<const std::string>arguments){impl_->forwardedActivation(arguments);}
std::optional<std::optional<core::Module>> Application::takeDeviceRecovery(){
    if(!impl_->deviceLost)return std::nullopt;
    impl_->deviceLost=false;return std::optional<std::optional<core::Module>>(std::in_place,std::exchange(impl_->deviceLostModule,std::nullopt));
}
void* Application::window()const noexcept{return impl_->host.hwnd();}
} // namespace endfield::app
