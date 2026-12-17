#include "pch.h"
#include "kursovaya.h"
#include "LoginDlg.h"

#define IDC_EDIT_LOGIN_USER  3001
#define IDC_EDIT_LOGIN_PASS  3002
#define IDC_BTN_DO_LOGIN     3003
#define IDC_BTN_DO_CANCEL    3004

CLoginDlg::CLoginDlg(CDatabase* pDB, CWnd* pParent)
    : CDialogEx(IDD_ABOUTBOX, pParent), m_pDB(pDB), m_nLoggedAuditorId(0), m_nLoggedOrgId(1)
{
}

BEGIN_MESSAGE_MAP(CLoginDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BTN_DO_LOGIN, &CLoginDlg::OnBnClickedLogin)
    ON_BN_CLICKED(IDC_BTN_DO_CANCEL, &CLoginDlg::OnBnClickedCancel)
END_MESSAGE_MAP()

BOOL CLoginDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    CWnd* pChild = GetWindow(GW_CHILD);
    while (pChild)
    {
        CWnd* pNext = pChild->GetWindow(GW_HWNDNEXT);
        pChild->DestroyWindow();
        pChild = pNext;
    }

    SetWindowText(_T("Аутентификация пользователя"));
    MoveWindow(0, 0, 420, 250);
    CenterWindow();

    CFont* pFont = GetFont();

    m_LblTitle.Create(_T("Вход в систему аудита парольных политик"), WS_CHILD | WS_VISIBLE | SS_CENTER,
        CRect(20, 18, 385, 42), this);
    m_LblTitle.SetFont(pFont);

    m_LblLogin.Create(_T("Логин:"), WS_CHILD | WS_VISIBLE,
        CRect(35, 62, 130, 84), this);
    m_LblLogin.SetFont(pFont);

    m_EditLogin.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        CRect(135, 58, 370, 86), this, IDC_EDIT_LOGIN_USER);
    m_EditLogin.SetFont(pFont);

    m_LblPass.Create(_T("Пароль:"), WS_CHILD | WS_VISIBLE,
        CRect(35, 106, 130, 128), this);
    m_LblPass.SetFont(pFont);

    m_EditPass.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_PASSWORD | ES_AUTOHSCROLL,
        CRect(135, 102, 370, 130), this, IDC_EDIT_LOGIN_PASS);
    m_EditPass.SetFont(pFont);

    m_BtnLogin.Create(_T("Войти"), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
        CRect(70, 155, 195, 192), this, IDC_BTN_DO_LOGIN);
    m_BtnLogin.SetFont(pFont);

    m_BtnExit.Create(_T("Выход"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(215, 155, 340, 192), this, IDC_BTN_DO_CANCEL);
    m_BtnExit.SetFont(pFont);

    m_EditLogin.SetFocus();
    return FALSE;
}

void CLoginDlg::OnOK()
{
    OnBnClickedLogin();
}

void CLoginDlg::OnBnClickedLogin()
{
    if (!m_pDB || !m_pDB->IsOpen())
    {
        AfxMessageBox(_T("Нет подключения к базе данных!"), MB_ICONERROR);
        return;
    }

    CString strLogin, strPass;
    m_EditLogin.GetWindowText(strLogin);
    m_EditPass.GetWindowText(strPass);
    strLogin.Trim();

    if (strLogin.IsEmpty() || strPass.IsEmpty())
    {
        AfxMessageBox(_T("Введите логин и пароль!"), MB_ICONWARNING);
        return;
    }

    strLogin.Replace(_T("'"), _T("''"));
    strPass.Replace(_T("'"), _T("''"));

    try
    {
        CRecordset rs(m_pDB);
        CString strSQL;
        strSQL.Format(_T("SELECT AUDITOR_ID, FULL_NAME, ROLE_NAME, ORG_ID FROM AUDITORS WHERE LOWER(LOGIN) = LOWER('%s') AND PASSWORD_HASH = '%s'"),
            strLogin, strPass);
        rs.Open(CRecordset::forwardOnly, strSQL);

        if (!rs.IsEOF())
        {
            CString strId, strOrgId;
            rs.GetFieldValue((short)0, strId);
            rs.GetFieldValue((short)1, m_strLoggedName);
            rs.GetFieldValue((short)2, m_strLoggedRole);
            rs.GetFieldValue((short)3, strOrgId);
            m_nLoggedAuditorId = _ttoi(strId);
            m_nLoggedOrgId = _ttoi(strOrgId);
            rs.Close();
            EndDialog(IDOK);
        }
        else
        {
            rs.Close();
            AfxMessageBox(_T("Неверный логин или пароль!"), MB_ICONERROR);
            m_EditPass.SetWindowText(_T(""));
            m_EditPass.SetFocus();
        }
    }
    catch (CDBException* e)
    {
        AfxMessageBox(e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CLoginDlg::OnBnClickedCancel()
{
    EndDialog(IDCANCEL);
}
