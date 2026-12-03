// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// Opens the plugin help (sftpx.chm). The plugin picks the CHM itself instead of the host's
// OpenHtmlHelp(), because the host looks only in <Salamander>\help\<HELPDIR of its .slg>\ and its
// Czech .slg has HELPDIR "ENGLISH". Lookup order (first existing file wins):
//   <plugin dir>\help\<lang>\sftpx.chm, <plugin dir>\help\english\sftpx.chm,
//   <Salamander dir>\help\<lang>\sftpx.chm, <Salamander dir>\help\english\sftpx.chm
// where <lang> is "czech" when the plugin loaded its Czech language module, otherwise "english".
// 'contextID' == 0 opens the contents (default topic), otherwise the topic mapped to that ID
// in the [MAP]/[ALIAS] sections of sftpx.hhp. If no CHM is found, a plugin message box tells
// where the file is expected. 'parent' is the parent of that message box.
BOOL OpenPluginHelp(HWND parent, UINT contextID = 0);
