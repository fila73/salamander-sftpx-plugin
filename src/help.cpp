// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"
#include "help.h"

static const wchar_t* const PLUGIN_CHM_NAME = L"sftpx.chm";

// HtmlHelpW commands (htmlhelp.h values; hhctrl.ocx is loaded dynamically, htmlhelp.lib is not linked)
#define PLUGIN_HH_DISPLAY_TOC 0x0001
#define PLUGIN_HH_HELP_CONTEXT 0x000F

typedef HWND(WINAPI* FHtmlHelpW)(HWND hwndCaller, LPCWSTR pszFile, UINT uCommand, DWORD_PTR dwData);

static FHtmlHelpW GetHtmlHelpW()
{
    static FHtmlHelpW htmlHelpW = NULL;
    if (htmlHelpW == NULL)
    {
        // hhctrl.ocx is never freed: help windows may outlive any call of ours
        HMODULE hhctrl = LoadLibraryW(L"hhctrl.ocx");
        if (hhctrl != NULL)
            htmlHelpW = (FHtmlHelpW)GetProcAddress(hhctrl, "HtmlHelpW");
    }
    return htmlHelpW;
}

// "czech" if the loaded language module is czech.slg, otherwise "english"
static const wchar_t* GetPluginHelpLanguage()
{
    wchar_t path[MAX_PATH];
    if (HLanguage != NULL && HLanguage != DLLInstance &&
        GetModuleFileNameW(HLanguage, path, MAX_PATH) != 0)
    {
        const wchar_t* name = wcsrchr(path, L'\\');
        name = (name != NULL) ? name + 1 : path;
        if (_wcsnicmp(name, L"czech", 5) == 0)
            return L"czech";
    }
    return L"english";
}

// directory of module 'module' (NULL = the host exe), without a trailing backslash
static BOOL GetModuleDir(HMODULE module, wchar_t* dir)
{
    DWORD len = GetModuleFileNameW(module, dir, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
        return FALSE;
    wchar_t* slash = wcsrchr(dir, L'\\');
    if (slash == NULL)
        return FALSE;
    *slash = 0;
    return TRUE;
}

static BOOL BuildChmPath(wchar_t* buf, const wchar_t* dir, const wchar_t* lang)
{
    int n = _snwprintf_s(buf, MAX_PATH, _TRUNCATE, L"%s\\help\\%s\\%s", dir, lang, PLUGIN_CHM_NAME);
    return n > 0;
}

static BOOL ChmExists(const wchar_t* path)
{
    DWORD attr = GetFileAttributesW(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static BOOL FindPluginChm(wchar_t* chmPath, wchar_t* expectedDir)
{
    const wchar_t* lang = GetPluginHelpLanguage();
    wchar_t pluginDir[MAX_PATH];
    wchar_t hostDir[MAX_PATH];
    BOOL havePluginDir = GetModuleDir(DLLInstance, pluginDir);
    BOOL haveHostDir = GetModuleDir(NULL, hostDir);

    expectedDir[0] = 0;
    if (havePluginDir)
        _snwprintf_s(expectedDir, MAX_PATH, _TRUNCATE, L"%s\\help\\%s", pluginDir, lang);

    const wchar_t* dirs[4] = {havePluginDir ? pluginDir : NULL, havePluginDir ? pluginDir : NULL,
                              haveHostDir ? hostDir : NULL, haveHostDir ? hostDir : NULL};
    const wchar_t* langs[4] = {lang, L"english", lang, L"english"};
    for (int i = 0; i < 4; i++)
    {
        if (dirs[i] != NULL && BuildChmPath(chmPath, dirs[i], langs[i]) && ChmExists(chmPath))
            return TRUE;
    }
    return FALSE;
}

BOOL OpenPluginHelp(HWND parent, UINT contextID)
{
    CALL_STACK_MESSAGE2("OpenPluginHelp(, %u)", contextID);
    wchar_t chmPath[MAX_PATH];
    wchar_t expectedDir[MAX_PATH];
    if (!FindPluginChm(chmPath, expectedDir))
    {
        char dirA[MAX_PATH];
        if (WideCharToMultiByte(CP_ACP, 0, expectedDir, -1, dirA, MAX_PATH, NULL, NULL) == 0)
            dirA[0] = 0;
        char text[2 * MAX_PATH + 300];
        _snprintf_s(text, _TRUNCATE, LoadStr(IDS_HELP_NOT_FOUND), "sftpx.chm", dirA);
        SalamanderGeneral->SalMessageBox(parent, text, LoadStr(IDS_PLUGINNAME), MB_OK | MB_ICONEXCLAMATION);
        return FALSE;
    }

    FHtmlHelpW htmlHelpW = GetHtmlHelpW();
    if (htmlHelpW == NULL)
    {
        SalamanderGeneral->SalMessageBox(parent, LoadStr(IDS_HELP_CANNOT_OPEN), LoadStr(IDS_PLUGINNAME),
                                         MB_OK | MB_ICONEXCLAMATION);
        return FALSE;
    }

    HWND owner = SalamanderGeneral->GetMainWindowHWND();
    HWND helpWnd = NULL;
    if (contextID != 0)
        helpWnd = htmlHelpW(owner, chmPath, PLUGIN_HH_HELP_CONTEXT, contextID);
    if (helpWnd == NULL) // contents, also when the context ID is not mapped in the CHM
        helpWnd = htmlHelpW(owner, chmPath, PLUGIN_HH_DISPLAY_TOC, 0);
    return helpWnd != NULL;
}
