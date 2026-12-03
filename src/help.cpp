// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"
#include "help.h"

#include <string>
#include <vector>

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

// full path of 'module' (NULL = the host exe), any length; "" on failure
static std::wstring GetModulePath(HMODULE module)
{
    std::vector<wchar_t> buf(32768);
    DWORD len = GetModuleFileNameW(module, buf.data(), (DWORD)buf.size());
    if (len == 0 || len >= buf.size())
        return std::wstring();
    return std::wstring(buf.data(), len);
}

// directory of 'module' without a trailing backslash; "" on failure
static std::wstring GetModuleDir(HMODULE module)
{
    std::wstring path = GetModulePath(module);
    size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
}

// "czech" if the loaded language module is czech.slg, otherwise "english"
static const wchar_t* GetPluginHelpLanguage()
{
    if (HLanguage == NULL || HLanguage == DLLInstance)
        return L"english";
    std::wstring path = GetModulePath(HLanguage);
    size_t slash = path.find_last_of(L"\\/");
    const wchar_t* name = path.c_str() + (slash == std::wstring::npos ? 0 : slash + 1);
    return _wcsnicmp(name, L"czech", 5) == 0 ? L"czech" : L"english";
}

static BOOL ChmExists(const std::wstring& path)
{
    DWORD attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static BOOL FindPluginChm(std::wstring& chmPath, std::wstring& expectedDir)
{
    std::wstring lang = GetPluginHelpLanguage();
    std::wstring pluginDir = GetModuleDir(DLLInstance);
    std::wstring hostDir = GetModuleDir(NULL);

    expectedDir = pluginDir.empty() ? std::wstring() : pluginDir + L"\\help\\" + lang;

    std::vector<std::wstring> candidates;
    if (!pluginDir.empty())
    {
        candidates.push_back(pluginDir + L"\\help\\" + lang + L"\\" + PLUGIN_CHM_NAME);
        candidates.push_back(pluginDir + L"\\help\\english\\" + PLUGIN_CHM_NAME);
    }
    if (!hostDir.empty())
    {
        candidates.push_back(hostDir + L"\\help\\" + lang + L"\\" + PLUGIN_CHM_NAME);
        candidates.push_back(hostDir + L"\\help\\english\\" + PLUGIN_CHM_NAME);
    }
    for (const std::wstring& c : candidates)
    {
        if (ChmExists(c))
        {
            chmPath = c;
            return TRUE;
        }
    }
    return FALSE;
}

// "Help not found" box. The folder goes to Salamander's (ANSI) message box only when it converts to the ANSI
// code page without loss; otherwise a Unicode MessageBoxW shows it exactly.
static void ShowHelpNotFound(HWND parent, const char* chmName, const std::wstring& folder)
{
    const char* fmt = LoadStr(IDS_HELP_NOT_FOUND);
    BOOL lossy = FALSE;
    int n = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, folder.c_str(), -1, NULL, 0, NULL, &lossy);
    if (n > 0 && !lossy)
    {
        std::vector<char> folderA(n);
        WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, folder.c_str(), -1, folderA.data(), n, NULL, NULL);
        std::vector<char> text(strlen(fmt) + strlen(chmName) + folderA.size() + 16);
        _snprintf_s(text.data(), text.size(), _TRUNCATE, fmt, chmName, folderA.data());
        SalamanderGeneral->SalMessageBox(parent, text.data(), LoadStr(IDS_PLUGINNAME), MB_OK | MB_ICONEXCLAMATION);
        return;
    }
    int fn = MultiByteToWideChar(CP_ACP, 0, fmt, -1, NULL, 0);
    std::vector<wchar_t> fmtW(fn > 0 ? fn : 1, 0);
    if (fn > 0)
        MultiByteToWideChar(CP_ACP, 0, fmt, -1, fmtW.data(), fn);
    wchar_t chmNameW[64] = L"";
    MultiByteToWideChar(CP_ACP, 0, chmName, -1, chmNameW, _countof(chmNameW));
    std::vector<wchar_t> text(fmtW.size() + folder.size() + 80);
    _snwprintf_s(text.data(), text.size(), _TRUNCATE, fmtW.data(), chmNameW, folder.c_str()); // %s = wide here
    wchar_t titleW[200] = L"";
    MultiByteToWideChar(CP_ACP, 0, LoadStr(IDS_PLUGINNAME), -1, titleW, _countof(titleW));
    MessageBoxW(parent, text.data(), titleW, MB_OK | MB_ICONEXCLAMATION);
}

BOOL OpenPluginHelp(HWND parent, UINT contextID)
{
    CALL_STACK_MESSAGE2("OpenPluginHelp(, %u)", contextID);
    std::wstring chmPath;
    std::wstring expectedDir;
    if (!FindPluginChm(chmPath, expectedDir))
    {
        ShowHelpNotFound(parent, "sftpx.chm", expectedDir);
        return FALSE;
    }

    FHtmlHelpW htmlHelpW = GetHtmlHelpW();
    if (htmlHelpW == NULL)
    {
        SalamanderGeneral->SalMessageBox(parent, LoadStr(IDS_HELP_CANNOT_OPEN), LoadStr(IDS_PLUGINNAME),
                                         MB_OK | MB_ICONEXCLAMATION);
        return FALSE;
    }

    // ">main": the plugin's own window type from the .hhp (own TOC), not the host's shared $global_ssdefault
    chmPath += L">main";
    HWND owner = SalamanderGeneral->GetMainWindowHWND();
    HWND helpWnd = NULL;
    if (contextID != 0)
        helpWnd = htmlHelpW(owner, chmPath.c_str(), PLUGIN_HH_HELP_CONTEXT, contextID);
    if (helpWnd == NULL) // contents, also when the context ID is not mapped in the CHM
        helpWnd = htmlHelpW(owner, chmPath.c_str(), PLUGIN_HH_DISPLAY_TOC, 0);
    return helpWnd != NULL;
}
