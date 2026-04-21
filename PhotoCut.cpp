#include "pch.h"
#include "PhotoCut.h"
#include "PhotoCutDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CPhotoCutApp, CWinApp)
    ON_COMMAND(ID_APP_ABOUT, &CPhotoCutApp::OnAppAbout)
END_MESSAGE_MAP()

CPhotoCutApp::CPhotoCutApp() noexcept
{
}

CPhotoCutApp theApp;

BOOL CPhotoCutApp::InitInstance()
{
    CWinApp::InitInstance();

    CPhotoCutDlg dlg;
    m_pMainWnd = &dlg;
    INT_PTR nResponse = dlg.DoModal();
    if (nResponse == IDOK)
    {
    }
    else if (nResponse == IDCANCEL)
    {
    }

    return FALSE;
}

int CPhotoCutApp::ExitInstance()
{
    return CWinApp::ExitInstance();
}

void CPhotoCutApp::OnAppAbout()
{
    CDialogEx aboutDlg(IDD_ABOUTBOX);
    aboutDlg.DoModal();
}
