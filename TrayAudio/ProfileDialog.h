INT_PTR CALLBACK editProfile(HWND dlg,UINT msg,WPARAM wp,LPARAM lp) {
    auto o=(Output*)GetWindowLongPtrW(dlg,DWLP_USER);
    if (msg==WM_INITDIALOG) {
        o=(Output*)lp;
        SetWindowLongPtrW(dlg,DWLP_USER,lp);
        auto& p=o->profile;
        SetDlgItemTextW(dlg,201,o->label);
        SendDlgItemMessageW(dlg,202,EM_SETLIMITTEXT,79,0);
        SetDlgItemTextW(dlg,202,p.alias);
        CheckDlgButton(dlg,203,p.favorite);
        CheckDlgButton(dlg,204,p.automatic);
        SetDlgItemInt(dlg,205,p.priority,FALSE);
        if (p.start>=0) SetDlgItemInt(dlg,206,p.start,FALSE);
        if (p.limit>=0) SetDlgItemInt(dlg,207,p.limit,FALSE);
        CheckDlgButton(dlg,208,p.calls);
        CheckDlgButton(dlg,209,p.tone);
        return TRUE;
    }
    if (msg!=WM_COMMAND) return FALSE;
    if (LOWORD(wp)==IDCANCEL) { EndDialog(dlg,0); return TRUE; }
    if (LOWORD(wp)!=IDOK) return FALSE;
    auto number=[&](int id) {
        if (!GetWindowTextLengthW(GetDlgItem(dlg,id))) return -1;
        BOOL ok=FALSE;
        UINT v=GetDlgItemInt(dlg,id,&ok,FALSE);
        return ok && v<=100?int(v):101;
    };
    Profile p{};
    GetDlgItemTextW(dlg,202,p.alias,80);
    p.favorite=IsDlgButtonChecked(dlg,203);
    p.automatic=IsDlgButtonChecked(dlg,204);
    p.priority=number(205);
    p.start=number(206);
    p.limit=number(207);
    p.calls=IsDlgButtonChecked(dlg,208);
    p.tone=IsDlgButtonChecked(dlg,209);
    if (!p.valid()) {
        MessageBoxW(dlg,L"Use priority 1-99 and volume 0-100. Activation volume cannot exceed the maximum.",L"TrayAudio",MB_ICONWARNING);
        return TRUE;
    }
    wchar_t key[540];
    profileKey(key,o->id);
    if (writeSetting(dlg,key,p)) {
        o->profile=p;
        EndDialog(dlg,1);
    }
    return TRUE;
}
