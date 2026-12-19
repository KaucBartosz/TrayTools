#define LEGACY_TEST
#include "TrayShortcut.cpp"
#include <cstdio>
#define CHECK(x) do { if(!(x)){ printf("FAIL line %d: %s\n",__LINE__,#x); return 1; } } while(0)

void screenshot(HWND h,const char* path="editor.bmp"){
    RECT r; GetClientRect(h,&r);
    HDC screen=GetDC(h),dc=CreateCompatibleDC(screen);
    BITMAPINFO b{};
    b.bmiHeader={40,r.right,-r.bottom,1,32,BI_RGB,0,0,0,0,0};
    void* bits;
    HBITMAP image=CreateDIBSection(screen,&b,DIB_RGB_COLORS,&bits,nullptr,0);
    auto prev=SelectObject(dc,image);
    ShowWindow(h,SW_SHOWNOACTIVATE); UpdateWindow(h);
    PrintWindow(h,dc,PW_CLIENTONLY);
    GdiFlush();
    DWORD size=r.right*r.bottom*4;
    BITMAPFILEHEADER f{0x4d42,54+size,0,0,54};
    auto file=fopen(path,"wb");
    if(file){
        fwrite(&f,14,1,file); fwrite(&b,40,1,file); fwrite(bits,1,size,file);
        fclose(file);
    }
    SelectObject(dc,prev); DeleteObject(image); DeleteDC(dc); ReleaseDC(h,screen);
}
// The copied test executable only writes a marker inside its temporary directory.
int launchTests(){
    wchar_t temp[MAX_PATH],exe[MAX_PATH];
    CHECK(GetTempPathW(MAX_PATH,temp) && GetModuleFileNameW(nullptr,exe,MAX_PATH));
    auto dir=wstring(temp)+L"TrayShortcut space "+std::to_wstring(GetCurrentProcessId());
    CHECK(CreateDirectoryW(dir.c_str(),nullptr));
    for(auto ext:{L".exe",L".bat",L".cmd"}){
        auto file=dir+L"\\TrayShortcut probe"+ext;
        auto marker=dir+L"\\passed.txt";
        if(!wcscmp(ext,L".exe")){
            CHECK(CopyFileW(exe,file.c_str(),TRUE));
        } else {
            auto script=_wfopen(file.c_str(),L"wb");
            CHECK(script);
            fputs("@echo ok>passed.txt\r\n",script);
            fclose(script);
        }
        Job j{nullptr,Action::Open,0,L"\""+file+L"\""};
        execute(j);
        CHECK(!j.error);
        for(int i=0;i<100 && GetFileAttributesW(marker.c_str())==INVALID_FILE_ATTRIBUTES;i++) Sleep(50);
        Sleep(150);
        CHECK(DeleteFileW(marker.c_str()));
        CHECK(DeleteFileW(file.c_str()));
    }
    CHECK(RemoveDirectoryW(dir.c_str()));
    puts("PASS launching quoted EXE, BAT and CMD paths with spaces");
    return 0;
}
wstring dispatched;
BOOL WINAPI captureLaunch(SHELLEXECUTEINFOW* info){
    if(info->lpParameters || info->lpVerb || !info->lpFile) return FALSE;
    dispatched=info->lpFile;
    return TRUE;
}
BOOL WINAPI checkAdvanced(SHELLEXECUTEINFOW* info){
    return info->lpVerb && wstring(info->lpVerb)==L"runas" && info->nShow==SW_SHOWMAXIMIZED &&
        info->lpParameters && wstring(info->lpParameters)==L"--test \"with spaces\"" &&
        info->lpDirectory && wstring(info->lpDirectory)==expand(L"%TEMP%");
}
int probeActions(){
    int passed=0;
    for(auto& row:actions()){
        if(row.cmd==drawerLink) continue;
        bool ok=TrayActions::send(row.cmd,row.endpoint.c_str(),true);
        printf("Command %u probe %s\n",row.cmd,ok?"OK":"failed");
        CHECK(ok);
        passed++;
    }
    printf("%d supported actions probed\n",passed);
    puts("PASS running TrayTools IPC without invoking actions");
    return 0;
}
int dropTests(){
    auto drop=new DrawerDrop(54);
    for(auto cf:{CLIPFORMAT(CF_HDROP),DrawerDrop::url(),CLIPFORMAT(CF_UNICODETEXT)}){
        IDataObject* data=nullptr;
        CHECK(SUCCEEDED(SHCreateDataObject(nullptr,0,nullptr,nullptr,IID_PPV_ARGS(&data))));
        wchar_t files[]=L"D:\\My Games\\test.exe\0D:\\More\\Shortcut.lnk\0";
        wchar_t url[]=L"https://example.org/page";
        bool paths=cf==CF_HDROP;
        STGMEDIUM m{};m.tymed=TYMED_HGLOBAL;
        m.hGlobal=GlobalAlloc(GHND,paths?sizeof(DROPFILES)+sizeof(files):sizeof(url));
        auto ptr=(DROPFILES*)GlobalLock(m.hGlobal);CHECK(ptr);
        if(paths){
            ptr->pFiles=sizeof(DROPFILES);ptr->fWide=TRUE;
            memcpy(ptr+1,files,sizeof(files));
        } else memcpy(ptr,url,sizeof(url));
        GlobalUnlock(m.hGlobal);
        auto format=DrawerDrop::format(cf);
        CHECK(SUCCEEDED(data->SetData(&format,&m,TRUE)));
        DWORD effect=DROPEFFECT_COPY;
        drop->DragEnter(data,0,{},&effect);CHECK(effect==DROPEFFECT_COPY);
        drop->Drop(data,0,{},&effect);
        CHECK(effect==DROPEFFECT_COPY && dropGroup==54);
        if(paths){CHECK(dropped.size()==2 && dropped.front()==files && identify(dropped.back()).icon==47);}
        else {CHECK(dropped.size()==1 && dropped.front()==url);}
        dropped.clear();data->Release();
    }
    drop->Release();
    puts("PASS OLE drop of multiple files, Windows shortcut, browser URL and Unicode text");
    return 0;
}
int newTests(){
    // A v1.3 export with one drawer and one member.
    Writer old;
    for(auto n:{0x13315354,1,1,1,1,50}) old.num(n);
    old.str(L"Legacy");for(auto n:{48,456,28,0,1,0}) old.num(n);
    old.str(L"Web");old.str(L"https://example.org");
    for(auto n:{1,32,456,50}) old.num(n);
    old.str(L"");old.str(L"");old.num(0);old.num(0);
    Config model;
    CHECK(decode(old.b,model));assignIds(model);
    CHECK(model.items[0].group==model.drawers[0].id && model.defaults.open==200);
    Writer v15;
    for(auto n:{0x15315354,1,1,200,350,1,1,1,1,50}) v15.num(n);
    v15.str(L"Saved drawer");
    for(auto n:{48,456,28,0,1,0,300,700,1,0,0,1,1,0,0,2,1,8}) v15.num(n);
    v15.str(L"Next");v15.str(L"Media / Next");
    for(auto n:{1,47,456,50}) v15.num(n);
    v15.str(L"");v15.str(L"");
    for(auto n:{0,0,20,4,0,500}) v15.num(n);
    v15.str(L"");v15.num(0);
    Config v15copy;CHECK(decode(v15.b,v15copy));assignIds(v15copy);
    CHECK(v15copy.items[0].action==4 && v15copy.items[0].group==v15copy.drawers[0].id &&
          v15copy.drawers[0].timing.close==700 && !v15copy.hidden && !v15copy.startMode);
    puts("PASS Layout15 migration without auto-start or hiding");
    model.defaults={25,2800,false,false};
    auto& d=model.drawers.front();
    d.layout=2;d.theme=2;d.alpha=true;d.inherit=false;d.timing={0,430,true,false};
    auto action=model.items[0];action.action=drawerLink;action.link=d.id;action.id=++serial;
    auto group=action;group.id=++serial;group.action=launchGroup;group.link=0;
    group.members={action.id,model.items[0].id};
    model.items.push_back(action);model.items.push_back(group);
    Config after;
    CHECK(decode(encode(model),after));assignIds(after);
    CHECK(after.items.back().members.front()==after.items[1].id && after.items[1].link==after.drawers.front().id);
    CHECK(after.defaults.close==2800 && after.drawers[0].timing.open==0 && after.drawers[0].alpha);
    model.items.back().members.push_back(group.id);
    CHECK(!decode(encode(model),after));
    auto report=std::make_shared<CheckReport>();report->snapshot=after;
    report->snapshot.items.push_back(after.items.front());
    inspectTargets(new std::shared_ptr<CheckReport>(report));
    CHECK(report->duplicates==1 && report->valid==4);
    after.detach(after.items[1].id);CHECK(after.items.back().members.size()==1);
    TrayActions::Request req{TrayActions::Next,1,{}};
    COPYDATASTRUCT packet{TrayActions::tag,sizeof(req),&req};
    CHECK(TrayActions::parse((LPARAM)&packet,2,4));
    CHECK(!TrayActions::parse((LPARAM)&packet,5,6));
    packet.cbData--;CHECK(!TrayActions::parse((LPARAM)&packet,2,4));
    Timing timing;
    HWND h=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(5),nullptr,timingDialog,(LPARAM)&timing);
    CHECK(h && field(h,60)==L"200" && field(h,61)==L"350");
    DestroyWindow(h);
    Batch batch;batch.candidates=items;
    h=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(6),nullptr,batchDialog,(LPARAM)&batch);
    CHECK(h && SendDlgItemMessageW(h,66,LB_GETSELCOUNT,0,0)==int(items.size()));DestroyWindow(h);
    Shortcut temp;
    ActionPicker picker{temp,actions()};
    h=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(7),nullptr,pickAction,(LPARAM)&picker);
    CHECK(h && SendDlgItemMessageW(h,73,LB_GETCOUNT,0,0)==int(picker.rows.size()));DestroyWindow(h);
    auto tools=discover(L"..",0);
    CHECK(tools.candidates.size()<=5);
    puts("PASS v1.3 migration, links, groups, timing, duplicate scan, discovery, action picker and packet checks");
    return 0;
}
int layoutTests(const wstring& root,bool preview){
    CHECK(restore(config,root.c_str(),root.c_str()));
    CHECK(items.size()==2 && drawers.size()==1 && items[0].visible!=items[1].visible);
    Drawer other;other.name=L"Projects";other.id=++serial;other.icon=55;
    drawers.push_back(other);
    CHECK(!config.occupied(other));
    items.clear();
    for(int i=0;i<10;i++){
        Shortcut s; s.id=++serial;s.name=art[i].name;s.icon=i;s.rgb=colors[i];
        s.target=L"%SystemRoot%\\explorer.exe";items.push_back(s);
    }
    config.moveAll(0,other.id);
    CHECK(config.occupied(other) && !config.shown(items.front()));
    config.enabled=false;
    CHECK(!config.occupied(other) && config.shown(items.front()));
    config.enabled=true;
    items.back().group=drawers.front().id;
    CHECK(config.occupied(drawers.front()) && config.occupied(other));
    config.moveAll(drawers.front().id,0);
    CHECK(!items.back().group && !config.occupied(drawers.front()));
    auto first=items[0].id;
    reorder(first,items[3].id);
    CHECK(items[3].id==first);
    reorder(first,items[9].id);
    CHECK(items[3].id==first);
    items[0].launch={L"--test \"with spaces\"",L"%TEMP%",2,true};
    Job j{nullptr,Action::Open,0,items[0].target};
    j.options=items[0].launch;execute(j,checkAdvanced);CHECK(!j.error);
    auto ico=artwork(18,colors[0],32);
    CHECK(raster(items.back(),nullptr,ico));DestroyIcon(ico);
    CHECK(std::any_of(items.back().pixels.begin(),items.back().pixels.end(),[](DWORD v){return v!=0;}));
    CHECK(raster(items.back(),L"editor.png",nullptr));
    auto custom=iconFor(items.back(),16);CHECK(custom);DestroyIcon(custom);
    config.middle=3;
    auto b=encode(config);Config restored;
    CHECK(decode(b,restored) && encode(restored)==b);
    CHECK(persist(config,root.c_str()) && restore(restored,root.c_str(),root.c_str()));
    CHECK(restored.items[0].launch.admin && restored.middle==3 && restored.items[0].group==restored.drawers[1].id);
    CHECK(restored.items.back().pixels==items.back().pixels);
    b.pop_back();CHECK(!decode(b,restored));
    b[0]=0;CHECK(!decode(b,restored));
    Editor e(items[0]);
    HWND editor=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(1),nullptr,dialog,(LPARAM)&e);
    CHECK(editor && choice(editor,20)==2 && field(editor,13)==items[0].name && e.s.icon==items[0].icon);
    DestroyWindow(editor);
    HWND h=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(2),nullptr,advanced,(LPARAM)&items[0].launch);
    CHECK(h && choice(h,32)==2 && IsDlgButtonChecked(h,33));DestroyWindow(h);
    h=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(3),nullptr,drawerDialog,(LPARAM)&other);
    CHECK(h && choice(h,42)==1);
    SendDlgItemMessageW(h,302,BM_CLICK,0,0);CHECK(other.icon==50);
    if(preview) screenshot(h,"drawer.bmp");
    DestroyWindow(h);
    h=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(4),nullptr,review,(LPARAM)&config);
    CHECK(h && field(h,50).find(L"(ADMIN)")!=wstring::npos); DestroyWindow(h);
    CHECK(!newTests());
    CHECK(!dropTests());
    if(preview){
        Tray::hwnd=CreateWindowW(L"STATIC",L"Test",WS_POPUP,0,0,0,0,nullptr,nullptr,nullptr,nullptr);
        CHECK(Tray::hwnd);
        for(int i=0;i<8;i++){
            panel.show(other.id,false);CHECK(panel.h && panel.ids.size()==9);
            SendMessageW(panel.h,WM_MOUSEMOVE,0,MAKELPARAM(14,14));
            CHECK(panel.hot==0);
            if(!i){
                screenshot(panel.h,"panel.bmp");
                SendMessageW(panel.h,WM_CHAR,L'j',0);
                CHECK(panel.ids.size()==1 && panel.hot==0);
                SendMessageW(panel.h,WM_KEYDOWN,VK_ESCAPE,0);
                CHECK(panel.ids.size()==9 && panel.h);
                SendMessageW(panel.h,WM_LBUTTONDOWN,0,MAKELPARAM(panel.width-panel.bar*2,panel.height-4));
                CHECK(panel.pinned);
                panel.pin();CHECK(!panel.pinned);
            }
            panel.close();CHECK(!panel.h && panel.icons.empty());
        }
        for(int layout:{1,2}){
            drawers[1].layout=layout;drawers[1].alpha=true;drawers[1].theme=1;
            panel.show(other.id,false);CHECK(panel.h && !panel.dark && panel.list==(layout==1));
            if(layout==1) CHECK(panel.cols==1);
            screenshot(panel.h,layout==1?"list.bmp":"compact.bmp");panel.close();
        }
        drawers[1]=other;
        Shortcut action;action.action=drawerLink;action.link=other.id;action.id=++serial;
        items.push_back(action);
        Shortcut launcher;launcher.action=launchGroup;launcher.members={action.id,action.id};
        openItem(launcher);CHECK(panel.h && queue15.size()==1);
        runNext();CHECK(panel.h && queue15.empty());
        panel.close();items.pop_back();
        puts("PASS list/compact layouts, pin, search, Escape and group execution");
        auto popup=CreatePopupMenu();
        drawerCommands(popup,drawers[1],41000);
        auto members=GetSubMenu(popup,3);CHECK(members);
        populateMembers(members);
        CHECK(GetMenuItemCount(members)==int(items.size()) && GetMenuItemID(members,1)==41011);
        DestroyMenu(popup);
        drawers[1].sections={{L"Games"},{L""}};
        drawers[1].remember=true;drawers[1].locked=true;drawers[1].startPinned=true;
        drawers[1].positioned=true;drawers[1].x=-40000;drawers[1].y=-40000;
        items[0].section=1;items[1].section=2;items[0].alternate=items[1].id;
        items.back().group=drawers.front().id;
        panel.show(other.id,false);panel.pin();
        HWND a=panel.h;
        CHECK(panel.pinned && a);
        RECT pos;GetWindowRect(a,&pos);CHECK(MonitorFromRect(&pos,MONITOR_DEFAULTTONULL));
        panel.show(drawers.front().id,false);panel.pin();
        CHECK(panel.h!=a && IsWindow(a) && panel.pinned);
        auto pins=takePins();CHECK(pins.size()==2);
        restorePins(pins);CHECK(takePins().size()==2);
        Config modern;CHECK(decode(encode(config),modern));assignIds(modern);
        CHECK(modern.drawers[1].sections.size()==2 && modern.drawers[1].locked && modern.drawers[1].startPinned);
        CHECK(modern.items[0].alternate==modern.items[1].id && modern.items[0].section==1);
        items[0].section=items[1].section=0;items[0].alternate=0;
        drawers[1]=other;
        items.back().group=0;
        puts("PASS two pinned windows, offscreen recovery, sections and secondary shortcut");
        items.back().visible=false;
        saved=config;
        panel.show(other.id,false);
        auto source=items.front().id;
        auto destination=MAKELPARAM(panel.cell+14,14);
        SendMessageW(panel.h,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(14,14));
        SendMessageW(panel.h,WM_MOUSEMOVE,MK_LBUTTON,destination);
        SendMessageW(panel.h,WM_LBUTTONUP,0,destination);
        CHECK(items[1].id==source && panel.h);
        config.middle=0;
        SendMessageW(panel.h,WM_MBUTTONUP,0,MAKELPARAM(14,14));
        CHECK(!panel.h);
        for(auto id:installed) hide(id);
        installed.clear();
        DestroyWindow(Tray::hwnd); Tray::hwnd=nullptr;
        puts("PASS drawer membership menu, mouse drag, persistence and middle click");
        puts("PASS 8 popup cycles, hit testing and rendering");
    }
    puts("PASS migration, multiple drawers, visibility, reorder, advanced launch, icon embedding, layout and dialogs");
    return 0;
}
LRESULT CALLBACK testHost(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_COPYDATA) return Tools::receive(w,l);
    return DefWindowProcW(h,msg,w,l);
}
int bridgeTests(int mask,bool orphan,bool checkOnly){
    if(checkOnly){
        for(int i=0;i<5;i++) if(mask&(1<<i)){
            CHECK(Tools::compatible(i));CHECK(!Tools::control(i,Bridge::IsHidden));
        }
        puts("PASS native visibility restored after owner exit");return 0;
    }
    CHECK(!Bridge::host());
    WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=L"TrayShortcut";cls.lpfnWndProc=testHost;
    CHECK(RegisterClassW(&cls));
    Tray::hwnd=CreateWindowW(cls.lpszClassName,L"TrayShortcut",WS_POPUP,0,0,0,0,nullptr,nullptr,cls.hInstance,nullptr);
    CHECK(Tray::hwnd && Bridge::host()==Tray::hwnd);
    if(mask==16){
        CHECK(!Tools::window(4));
        Shortcut find;find.action=TrayActions::Find;find.id=++serial;find.name=L"Find cursor";
        CHECK(!Tools::onDemand(find));
        config.startMode=2;
        CHECK(Tools::onDemand(find) && Tools::pending.size()==1);
        for(int i=0;i<30 && !Tools::window(4);i++) Sleep(100);
        auto h=Tools::window(4);CHECK(h);
        DWORD pid=0;GetWindowThreadProcessId(h,&pid);
        auto proc=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|SYNCHRONIZE,FALSE,pid);
        DWORD n=MAX_PATH;wchar_t file[MAX_PATH]{};
        CHECK(proc && QueryFullProcessImageNameW(proc,0,file,&n));
        CHECK(!_wcsicmp(file,Tools::executablePath(4).c_str()));
        CHECK(Tools::onDemand(find)==false);
        Tools::retry();CHECK(Tools::pending.empty());
        PostMessageW(h,WM_CLOSE,0,0);CHECK(WaitForSingleObject(proc,5000)==WAIT_OBJECT_0);
        CloseHandle(proc);
        puts("PASS opt-in start on demand, readiness and Find cursor dispatch");return 0;
    }
    auto rows=actions();
    Tools::Manager manager;
    auto h=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(9),nullptr,Tools::manager,(LPARAM)&manager);
    CHECK(h);
    for(int i=0;i<5;i++){
        bool exists=bool(mask&(1<<i));
        CHECK(Tools::available(i)==exists);
        CHECK((std::find(manager.rows.begin(),manager.rows.end(),i)!=manager.rows.end())==exists);
        if(exists) CHECK(Tools::compatible(i));
    }
    if(!orphan && mask) screenshot(h,"manager.bmp");
    DestroyWindow(h);
    if(mask==3 && !orphan){
        auto dlg=CreateDialogParamW(nullptr,MAKEINTRESOURCEW(10),nullptr,Tools::wizard,(LPARAM)&rows);
        CHECK(dlg && SendDlgItemMessageW(dlg,110,LB_GETCOUNT,0,0)==int(rows.size()));
        CHECK(!IsDlgButtonChecked(dlg,112));
        screenshot(dlg,"subset.bmp");DestroyWindow(dlg);
    }
    if(!mask){
        CHECK(rows.empty());puts("PASS standalone, no attached utilities");return 0;
    }
    CHECK(!rows.empty());
    for(auto& row:rows) CHECK(mask&(1<<Tools::index(row.cmd)));
    Tools::generate(rows,true,true);
    auto n=items.size();items.front().name=L"Custom name";
    Tools::generate(rows,true,true);
    CHECK(items.size()==n && drawers.size()==1 && items.front().name==L"Custom name");
    refresh();
    CHECK(installed.size()==1 && installed.front()==drawers.front().id);
    Tools::syncTools();
    for(auto& s:items){
        int i=Tools::index(s.action);
        CHECK(Tools::control(i,Bridge::IsHidden)==1);
        Bridge::Snapshot state{};
        CHECK(Tools::query(s,state));
        CHECK(state.tip[0]);
        CHECK(std::any_of(std::begin(state.pixels),std::end(state.pixels),[](DWORD pixel){return (pixel>>24)!=0;}));
    }
    printf("PASS mask %d, %zu actions, manager, wizard refresh, native hiding, live icon pixels and tips\n",mask,n);
    if(orphan){fflush(stdout);ExitProcess(0);}
    panel.show(drawers.front().id,false);
    CHECK(panel.h);panel.pin();
    screenshot(panel.h,mask==3?"partial.bmp":"integrated.bmp");
    panel.close();
    config.enabled=false;Tools::syncTools();
    for(int i=0;i<5;i++) if(mask&(1<<i)) CHECK(Tools::control(i,Bridge::IsHidden)==0);
    config.enabled=true;Tools::syncTools();
    for(auto& s:items) s.group=0;
    Tools::syncTools();
    for(int i=0;i<5;i++) if(mask&(1<<i)) CHECK(Tools::control(i,Bridge::IsHidden)==0);
    Tools::release();
    for(auto id:installed) hide(id);
    DestroyWindow(Tray::hwnd);
    puts("PASS restore on disable and last action removal");
    return 0;
}
int wmain(int argc,wchar_t** argv){
    if(!_wcsicmp(wcsrchr(argv[0],L'\\')?wcsrchr(argv[0],L'\\')+1:argv[0],L"TrayShortcut probe.exe")){
        auto f=fopen("passed.txt","wx");
        if(!f) return 1;
        fclose(f);
        return 0;
    }
    OleInitialize(nullptr);
    if(argc>=3 && !wcscmp(argv[1],L"bridge")) return bridgeTests(_wtoi(argv[2]),argc>=4 && !wcscmp(argv[3],L"orphan"),argc>=4 && !wcscmp(argv[3],L"verify"));
    if(argc>1 && !wcscmp(argv[1],L"probe")) return probeActions();
    CHECK(identify(L"  \"D:\\My Games\\test.EXE\" ").label==L"test");
    CHECK(identify(L"C:\\A.BAT").icon==26 && identify(L"C:\\b.CmD").icon==26);
    CHECK(identify(L"D:\\manual.pdf").type==L"File or folder");
    CHECK(identify(L"D:\\test.lnk").icon==47);
    CHECK(identify(L"%SystemRoot%",true).type==L"Folder");
    CHECK(identify(L"\\\\server\\share\\folder\\").label==L"folder");
    CHECK(identify(L"HTTPS://example.org/a%20b").label==L"example.org");
    CHECK(identify(L"http://example.org").web);
    for(auto invalid:{L"",L"cmd",L"javascript:foo",L"http://",L"C:bad",L"\"C:\\a.exe\" -flag",L"..\\b"})
        CHECK(!identify(invalid));
    Job missing{nullptr,Action::Open,0,L"%SystemRoot%\\TrayShortcut.missing.test"};
    execute(missing); CHECK(missing.error);
    Job real{nullptr,Action::Icon,0,L"%SystemRoot%\\explorer.exe"};
    execute(real); CHECK(real.icon);
    puts("PASS targets, missing file and original icon");
    for(auto raw:{L"%SystemRoot%",L"https://example.org/a%20b",L"%SystemRoot%\\win.ini"}){
        Job open{nullptr,Action::Open,0,raw};
        execute(open,captureLaunch);
        CHECK(!open.error && dispatched==identify(raw).path);
    }
    puts("PASS folder, web and document dispatch (simulated shell)");

    auto count=[](DWORD kind){ return GetGuiResources(GetCurrentProcess(),kind); };
    auto gdi=count(GR_GDIOBJECTS),user=count(GR_USEROBJECTS);
    for(int i=0;i<56;i++){
        for(int j=0;j<i;j++) CHECK(memcmp(art[i].rows,art[j].rows,24)!=0);
        for(int size:{16,20,24,32}) for(auto color:colors){
            auto icon=artwork(i,color,size); CHECK(icon); DestroyIcon(icon);
        }
    }
    CHECK(count(GR_GDIOBJECTS)==gdi && count(GR_USEROBJECTS)==user);
    puts("PASS 2688 icon renders and GDI/USER handles");
    for(int i=0;i<20;i++){
        Editor e(Shortcut{});
        HWND h=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1),nullptr,dialog,(LPARAM)&e);
        CHECK(h);
        const wchar_t dropped[]=L"D:\\Projects\\Test.lnk\0";
        HGLOBAL data=GlobalAlloc(GHND,sizeof(DROPFILES)+sizeof(dropped));
        auto drop=(DROPFILES*)GlobalLock(data);
        CHECK(drop);
        drop->pFiles=sizeof(DROPFILES); drop->fWide=TRUE;
        memcpy(drop+1,dropped,sizeof(dropped));
        GlobalUnlock(data);
        SendMessageW(h,WM_DROPFILES,(WPARAM)data,0);
        CHECK(e.s.target==dropped && field(h,13)==L"Test");
        SetDlgItemTextW(h,10,L"\"D:\\Games\\Retro Games.exe\"");
        CHECK(field(h,13)==L"Retro Games");
        SendDlgItemMessageW(h,108,BM_CLICK,0,0);
        SendDlgItemMessageW(h,205,BM_CLICK,0,0);
        CHECK(e.s.icon==8 && e.s.rgb==colors[5]);
        if(!i && argc>1 && !wcscmp(argv[1],L"preview")) screenshot(h);
        SetDlgItemTextW(h,13,L"My game");
        SetDlgItemTextW(h,10,L"https://example.org");
        CHECK(!IsWindowEnabled(GetDlgItem(h,15)) && field(h,13)==L"My game" && e.s.icon==8);
        DestroyWindow(h);
        if(i==2){gdi=count(GR_GDIOBJECTS);user=count(GR_USEROBJECTS);}
    }
    CHECK(count(GR_GDIOBJECTS)<=gdi && count(GR_USEROBJECTS)<=user);
    puts("PASS 20 editor cycles, name, icon, color, URL and handle stability");
    wstring root=L"Software\\TrayTools\\TrayShortcutTest-"+std::to_wstring(GetCurrentProcessId());
    Shortcut a{L"",L"%TEMP%\\a b.cmd",L"Test & \u0141\u00f3d\u017a",48,0x001234,false};
    CHECK(save(a,root.c_str()));
    auto records=load(root.c_str());
    CHECK(records.size()==1 && records[0].name==a.name && records[0].target==a.target);
    CHECK(records[0].rgb==a.rgb && !records[0].visible && records[0].icon==original);
    Shortcut b=a; b.key.clear(); b.icon=0; b.rgb=0; b.visible=true;
    CHECK(save(b,root.c_str()) && load(root.c_str()).size()==2);
    CHECK(!layoutTests(root,argc>1 && !wcscmp(argv[1],L"preview")));
    CHECK(removeEntry(a,root.c_str()) && load(root.c_str()).size()==1);
    CHECK(removeEntry(b,root.c_str()) && load(root.c_str()).empty());
    CHECK(!RegDeleteKeyW(HKEY_CURRENT_USER,root.c_str()));
    puts("PASS registry round trip, duplicate targets, deletion");
    if(argc>1 && !wcscmp(argv[1],L"live")) CHECK(!launchTests());
    OleUninitialize();
    return 0;
}
