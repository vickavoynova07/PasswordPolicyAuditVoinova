#include "pch.h"
#include "framework.h"
#include "kursovaya.h"
#include "kursovayaDlg.h"
#include "DbManagerDlg.h"
#include "LoginDlg.h"
#include "afxdialogex.h"
#include <locale.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define IDC_COMBO_POLICY        1051
#define IDC_BUTTON_DB_MANAGER   1052
#define IDC_BUTTON_STATS        1053
#define IDC_LIST_REPORT_COLORED 1054
#define IDC_BUTTON_SWITCH_USER  1055

class CAboutDlg : public CDialogEx
{
public:
    CAboutDlg() : CDialogEx(IDD_ABOUTBOX) {}
#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_ABOUTBOX };
#endif
protected:
    virtual void DoDataExchange(CDataExchange* pDX) { CDialogEx::DoDataExchange(pDX); }
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

CkursovayaDlg::CkursovayaDlg(CWnd* pParent)
    : CDialogEx(IDD_KURSOVAYA_DIALOG, pParent), m_nCurrentUserId(0), m_nCurrentOrgId(1)
{
    m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

CkursovayaDlg::~CkursovayaDlg()
{
    if (!m_CurrentAuditorPhoto.IsNull())
        m_CurrentAuditorPhoto.Destroy();
    if (m_db.IsOpen())
        m_db.Close();
}

void CkursovayaDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_EDIT1, m_EditInput);
    DDX_Control(pDX, IDC_LIST_RESULTS, m_ListResults);
    DDX_Control(pDX, IDC_COMBO_STANDARD, m_ComboStandard);
}

BEGIN_MESSAGE_MAP(CkursovayaDlg, CDialogEx)
    ON_WM_SIZE()
    ON_WM_CTLCOLOR()
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_LIST_REPORT_COLORED, &CkursovayaDlg::OnCustomDrawReport)
    ON_BN_CLICKED(IDC_BUTTON_CHECK, &CkursovayaDlg::OnBnClickedButtonCheck)
    ON_BN_CLICKED(IDC_BUTTON_EXIT, &CkursovayaDlg::OnBnClickedButtonExit)
    ON_BN_CLICKED(IDC_BUTTON_CLEAR, &CkursovayaDlg::OnBnClickedButtonClear)
    ON_BN_CLICKED(IDC_BUTTON_LOAD, &CkursovayaDlg::OnBnClickedButtonLoad)
    ON_BN_CLICKED(IDC_UNLOAD, &CkursovayaDlg::OnBnClickedUnload)
    ON_BN_CLICKED(IDC_BUTTON_DB_MANAGER, &CkursovayaDlg::OnBnClickedButtonDbManager)
    ON_BN_CLICKED(IDC_BUTTON_STATS, &CkursovayaDlg::OnBnClickedButtonStats)
    ON_BN_CLICKED(IDC_BUTTON_SWITCH_USER, &CkursovayaDlg::OnBnClickedButtonSwitchUser)
    ON_CBN_SELCHANGE(IDC_COMBO_POLICY, &CkursovayaDlg::OnCbnSelchangePolicy)
END_MESSAGE_MAP()

BOOL CkursovayaDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);
    ModifyStyle(0, WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_THICKFRAME);

    CWnd* pChild = GetWindow(GW_CHILD);
    while (pChild)
    {
        TCHAR clsName[64] = { 0 };
        GetClassName(pChild->GetSafeHwnd(), clsName, 63);
        if (_tcsicmp(clsName, _T("Static")) == 0)
            pChild->ShowWindow(SW_HIDE);
        pChild = pChild->GetWindow(GW_HWNDNEXT);
    }

    ConnectToDatabase();
    if (!m_db.IsOpen())
    {
        EndDialog(IDCANCEL);
        return FALSE;
    }

    CLoginDlg loginDlg(&m_db, this);
    if (loginDlg.DoModal() != IDOK)
    {
        EndDialog(IDCANCEL);
        return FALSE;
    }

    CFont* pFont = GetFont();

    m_ListResults.ShowWindow(SW_HIDE);
    m_ListReportColored.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
        CRect(380, 240, 1200, 650), this, IDC_LIST_REPORT_COLORED);
    m_ListReportColored.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_ListReportColored.SetFont(pFont);
    m_ListReportColored.InsertColumn(0, _T("Статус"), LVCFMT_CENTER, 95);
    m_ListReportColored.InsertColumn(1, _T("Баллы"), LVCFMT_CENTER, 85);
    m_ListReportColored.InsertColumn(2, _T("Критерий проверки стандарта"), LVCFMT_LEFT, 720);

    m_LblUserRole.Create(_T(""), WS_CHILD | WS_VISIBLE | SS_LEFT | WS_BORDER, CRect(20, 16, 350, 56), this);
    m_LblUserRole.SetFont(pFont);

    m_PhotoBox.Create(_T(""), WS_CHILD | WS_VISIBLE | SS_BITMAP | SS_CENTERIMAGE | WS_BORDER,
        CRect(95, 68, 275, 258), this);
    m_PhotoBox.SetFont(pFont);

    m_LblPolicy.Create(_T("Шаблон политики организации:"), WS_CHILD | WS_VISIBLE, CRect(20, 272, 350, 292), this);
    m_LblPolicy.SetFont(pFont);

    m_ComboPolicy.Create(WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
        CRect(20, 296, 350, 520), this, IDC_COMBO_POLICY);
    m_ComboPolicy.SetFont(pFont);

    m_BtnDbManager.Create(_T("Управление базой данных"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(20, 340, 350, 378), this, IDC_BUTTON_DB_MANAGER);
    m_BtnDbManager.SetFont(pFont);

    m_BtnStats.Create(_T("Статистика аудитора"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(20, 386, 350, 424), this, IDC_BUTTON_STATS);
    m_BtnStats.SetFont(pFont);

    m_BtnSwitchUser.Create(_T("Сменить пользователя"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(20, 432, 350, 470), this, IDC_BUTTON_SWITCH_USER);
    m_BtnSwitchUser.SetFont(pFont);

    m_LblVerdictCard.Create(_T(" ИТОГ ПРОВЕРКИ:\n Ожидание запуска анализа..."),
        WS_CHILD | WS_VISIBLE | SS_LEFT | WS_BORDER, CRect(20, 484, 350, 564), this);
    m_LblVerdictCard.SetFont(pFont);

    m_LblStandard.Create(_T("Стандарт проверки:"), WS_CHILD | WS_VISIBLE, CRect(380, 20, 515, 42), this);
    m_LblStandard.SetFont(pFont);

    ApplyUserSession(loginDlg.m_nLoggedAuditorId, loginDlg.m_nLoggedOrgId,
        loginDlg.m_strLoggedName, loginDlg.m_strLoggedRole);

    ShowWindow(SW_SHOWMAXIMIZED);
    return TRUE;
}

void CkursovayaDlg::ApplyUserSession(int nUserId, int nOrgId, const CString& strName, const CString& strRole)
{
    m_nCurrentUserId = nUserId;
    m_nCurrentOrgId = nOrgId;
    m_strCurrentUserName = strName;
    m_strCurrentUserRole = strRole;

    if (m_RoleBrush.GetSafeHandle())
        m_RoleBrush.DeleteObject();

    if (m_strCurrentUserRole == _T("ADMIN"))
        m_RoleBrush.CreateSolidBrush(RGB(220, 247, 228));
    else if (m_strCurrentUserRole == _T("AUDITOR"))
        m_RoleBrush.CreateSolidBrush(RGB(255, 248, 218));
    else
        m_RoleBrush.CreateSolidBrush(RGB(238, 240, 246));

    CString strTitle;
    strTitle.Format(_T("АИС аудита парольных политик | %s [Роль: %s]"), m_strCurrentUserName, m_strCurrentUserRole);
    SetWindowText(strTitle);

    CString strRoleText;
    strRoleText.Format(_T(" Пользователь: %s\n Роль доступа: %s"), m_strCurrentUserName, m_strCurrentUserRole);
    m_LblUserRole.SetWindowText(strRoleText);
    m_LblUserRole.Invalidate();

    BOOL bCanUseDb = (m_strCurrentUserRole != _T("USER"));
    m_BtnDbManager.EnableWindow(bCanUseDb);
    m_BtnStats.EnableWindow(bCanUseDb);

    m_EditInput.SetWindowText(_T(""));
    ClearResults();
    LoadListsFromDB();
    LoadAuditorPhoto(m_nCurrentUserId);
}

void CkursovayaDlg::OnBnClickedButtonSwitchUser()
{
    if (!m_db.IsOpen()) return;

    CLoginDlg loginDlg(&m_db, this);
    if (loginDlg.DoModal() == IDOK)
    {
        ApplyUserSession(loginDlg.m_nLoggedAuditorId, loginDlg.m_nLoggedOrgId,
            loginDlg.m_strLoggedName, loginDlg.m_strLoggedRole);
    }
}

void CkursovayaDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialogEx::OnSize(nType, cx, cy);
    if (m_EditInput.GetSafeHwnd() && m_ComboPolicy.GetSafeHwnd() && cx > 400 && cy > 300)
    {
        UpdateMainLayout(cx, cy);
    }
}

void CkursovayaDlg::UpdateMainLayout(int cx, int cy)
{
    int margin = 20;
    int leftPanelW = 340;
    int rightX = leftPanelW + 2 * margin;
    int rightW = cx - rightX - margin;
    int bottomBarH = 52;
    int topBarH = 54;

    m_LblUserRole.MoveWindow(margin, 14, leftPanelW, 42);

    int photoW = 175;
    int photoH = 190;
    m_PhotoBox.MoveWindow(margin + (leftPanelW - photoW) / 2, 68, photoW, photoH);

    m_LblPolicy.MoveWindow(margin, 272, leftPanelW, 20);
    m_ComboPolicy.MoveWindow(margin, 295, leftPanelW, 240);

    m_BtnDbManager.MoveWindow(margin, 336, leftPanelW, 38);
    m_BtnStats.MoveWindow(margin, 382, leftPanelW, 38);
    m_BtnSwitchUser.MoveWindow(margin, 428, leftPanelW, 38);

    m_LblVerdictCard.MoveWindow(margin, 480, leftPanelW, 82);

    m_LblStandard.MoveWindow(rightX, 20, 140, 24);
    if (m_ComboStandard.GetSafeHwnd())
        m_ComboStandard.MoveWindow(rightX + 145, 16, 260, 240);

    CWnd* pBtnCheck = GetDlgItem(IDC_BUTTON_CHECK);
    if (pBtnCheck)
        pBtnCheck->MoveWindow(rightX + 420, 14, 190, 32);

    int workH = cy - topBarH - bottomBarH - margin;
    int editH = (int)(workH * 0.30);
    int listY = topBarH + editH + 14;
    int listH = workH - editH - 14;

    m_EditInput.MoveWindow(rightX, topBarH, rightW, editH);
    m_ListReportColored.MoveWindow(rightX, listY, rightW, listH);
    m_ListReportColored.SetColumnWidth(2, rightW - 205);

    int btnY = cy - bottomBarH + 8;
    int btnW = (rightW - 30) / 4;
    CWnd* pLoad = GetDlgItem(IDC_BUTTON_LOAD);
    CWnd* pUnload = GetDlgItem(IDC_UNLOAD);
    CWnd* pClear = GetDlgItem(IDC_BUTTON_CLEAR);
    CWnd* pExit = GetDlgItem(IDC_BUTTON_EXIT);

    if (pLoad)   pLoad->MoveWindow(rightX, btnY, btnW, 34);
    if (pUnload) pUnload->MoveWindow(rightX + btnW + 10, btnY, btnW, 34);
    if (pClear)  pClear->MoveWindow(rightX + 2 * (btnW + 10), btnY, btnW, 34);
    if (pExit)   pExit->MoveWindow(rightX + 3 * (btnW + 10), btnY, btnW, 34);
}

void CkursovayaDlg::SetVerdictCard(int nState, const CString& strText)
{
    if (m_VerdictBrush.GetSafeHandle())
        m_VerdictBrush.DeleteObject();

    if (nState == 1)
        m_VerdictBrush.CreateSolidBrush(RGB(209, 247, 221));
    else if (nState == 2)
        m_VerdictBrush.CreateSolidBrush(RGB(255, 246, 205));
    else if (nState == 3)
        m_VerdictBrush.CreateSolidBrush(RGB(255, 218, 221));
    else
        m_VerdictBrush.CreateSolidBrush(RGB(242, 245, 250));

    m_LblVerdictCard.SetWindowText(strText);
    m_LblVerdictCard.Invalidate();
}

HBRUSH CkursovayaDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd->GetSafeHwnd() == m_LblUserRole.GetSafeHwnd() && m_RoleBrush.GetSafeHandle())
    {
        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(RGB(20, 30, 45));
        return (HBRUSH)m_RoleBrush.GetSafeHandle();
    }
    if (pWnd->GetSafeHwnd() == m_LblVerdictCard.GetSafeHwnd() && m_VerdictBrush.GetSafeHandle())
    {
        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(RGB(15, 20, 30));
        return (HBRUSH)m_VerdictBrush.GetSafeHandle();
    }
    return hbr;
}

void CkursovayaDlg::OnCustomDrawReport(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMLVCUSTOMDRAW pLVCD = reinterpret_cast<LPNMLVCUSTOMDRAW>(pNMHDR);
    *pResult = CDRF_DODEFAULT;

    if (pLVCD->nmcd.dwDrawStage == CDDS_PREPAINT)
    {
        *pResult = CDRF_NOTIFYITEMDRAW;
    }
    else if (pLVCD->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
    {
        int nRow = (int)pLVCD->nmcd.dwItemSpec;
        CString strStatus = m_ListReportColored.GetItemText(nRow, 0);

        COLORREF bgColor = RGB(255, 255, 255);
        if (strStatus == _T("[OK]"))
            bgColor = RGB(222, 247, 229);
        else if (strStatus == _T("[WARN]") || strStatus == _T("[INFO]"))
            bgColor = RGB(255, 249, 220);
        else if (strStatus == _T("[FAIL]"))
            bgColor = RGB(255, 225, 228);

        pLVCD->clrTextBk = bgColor;
        pLVCD->clrText = RGB(20, 25, 35);
        *pResult = CDRF_NEWFONT;
    }
}

void CkursovayaDlg::ConnectToDatabase()
{
    try
    {
        m_db.OpenEx(_T("DSN=PasswordAuditDSN;"), CDatabase::noOdbcDialog);
    }
    catch (CDBException* e)
    {
        AfxMessageBox(_T("Ошибка подключения к БД PasswordAuditDSN:\n") + e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CkursovayaDlg::LoadListsFromDB()
{
    if (!m_db.IsOpen()) return;

    m_ComboStandard.ResetContent();
    m_StandardIds.clear();
    m_ComboPolicy.ResetContent();
    m_PolicyIds.clear();

    try
    {
        CRecordset rsStd(&m_db);
        rsStd.Open(CRecordset::forwardOnly, _T("SELECT STANDARD_ID, CODE FROM STANDARDS ORDER BY STANDARD_ID ASC"));
        while (!rsStd.IsEOF())
        {
            CString strId, strCode;
            rsStd.GetFieldValue((short)0, strId);
            rsStd.GetFieldValue((short)1, strCode);
            m_StandardIds.push_back(_ttoi(strId));
            m_ComboStandard.AddString(strCode);
            rsStd.MoveNext();
        }
        rsStd.Close();
        if (m_ComboStandard.GetCount() > 0) m_ComboStandard.SetCurSel(0);

        m_PolicyIds.push_back(0);
        m_ComboPolicy.AddString(_T("Ручной ввод или загрузка из файла"));

        CRecordset rsPol(&m_db);
        CString strPolSQL;
        if (m_strCurrentUserRole == _T("ADMIN"))
            strPolSQL = _T("SELECT P.POLICY_ID, O.ORG_NAME, P.POLICY_TITLE FROM POLICIES P JOIN ORGANIZATIONS O ON P.ORG_ID = O.ORG_ID ORDER BY P.POLICY_ID ASC");
        else
            strPolSQL.Format(_T("SELECT P.POLICY_ID, O.ORG_NAME, P.POLICY_TITLE FROM POLICIES P JOIN ORGANIZATIONS O ON P.ORG_ID = O.ORG_ID WHERE P.ORG_ID = %d ORDER BY P.POLICY_ID ASC"), m_nCurrentOrgId);

        rsPol.Open(CRecordset::forwardOnly, strPolSQL);
        while (!rsPol.IsEOF())
        {
            CString strId, strOrg, strTitle;
            rsPol.GetFieldValue((short)0, strId);
            rsPol.GetFieldValue((short)1, strOrg);
            rsPol.GetFieldValue((short)2, strTitle);
            m_PolicyIds.push_back(_ttoi(strId));
            m_ComboPolicy.AddString(strTitle + _T(" — ") + strOrg);
            rsPol.MoveNext();
        }
        rsPol.Close();
        m_ComboPolicy.SetCurSel(0);
    }
    catch (CDBException* e)
    {
        AfxMessageBox(e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CkursovayaDlg::LoadAuditorPhoto(int nAuditorId)
{
    if (!m_CurrentAuditorPhoto.IsNull())
        m_CurrentAuditorPhoto.Destroy();

    if (!m_db.IsOpen()) return;

    HSTMT hStmt = SQL_NULL_HSTMT;
    if (SQLAllocHandle(SQL_HANDLE_STMT, m_db.m_hdbc, &hStmt) == SQL_SUCCESS)
    {
        CString strSQL;
        strSQL.Format(_T("SELECT PHOTO FROM AUDITORS WHERE AUDITOR_ID = %d"), nAuditorId);

        if (SQLExecDirect(hStmt, (SQLTCHAR*)(LPCTSTR)strSQL, SQL_NTS) == SQL_SUCCESS)
        {
            if (SQLFetch(hStmt) == SQL_SUCCESS)
            {
                std::vector<BYTE> imgData;
                BYTE chunk[4096];
                SQLLEN cbData = 0;

                while (true)
                {
                    SQLRETURN ret = SQLGetData(hStmt, 1, SQL_C_BINARY, chunk, sizeof(chunk), &cbData);
                    if (ret == SQL_NO_DATA || cbData == SQL_NULL_DATA || cbData <= 0)
                        break;

                    SQLLEN bytesRead = (cbData > (SQLLEN)sizeof(chunk)) ? sizeof(chunk) : cbData;
                    imgData.insert(imgData.end(), chunk, chunk + bytesRead);

                    if (ret == SQL_SUCCESS)
                        break;
                }

                if (!imgData.empty())
                {
                    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, imgData.size());
                    if (hMem)
                    {
                        void* pBuf = GlobalLock(hMem);
                        if (pBuf)
                        {
                            memcpy(pBuf, imgData.data(), imgData.size());
                            GlobalUnlock(hMem);

                            IStream* pStream = nullptr;
                            if (SUCCEEDED(CreateStreamOnHGlobal(hMem, TRUE, &pStream)))
                            {
                                m_CurrentAuditorPhoto.Load(pStream);
                                pStream->Release();
                            }
                        }
                    }
                }
            }
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    if (m_PhotoBox.GetSafeHwnd())
    {
        if (!m_CurrentAuditorPhoto.IsNull())
        {
            CImage scaled;
            scaled.Create(169, 184, 32);
            HDC hDC = scaled.GetDC();
            SetStretchBltMode(hDC, HALFTONE);
            m_CurrentAuditorPhoto.Draw(hDC, 0, 0, 169, 184);
            scaled.ReleaseDC();

            HBITMAP hOldBmp = m_PhotoBox.SetBitmap(scaled.Detach());
            if (hOldBmp) DeleteObject(hOldBmp);
        }
        else
        {
            HBITMAP hOldBmp = m_PhotoBox.SetBitmap(NULL);
            if (hOldBmp) DeleteObject(hOldBmp);
        }
    }
}

void CkursovayaDlg::OnCbnSelchangePolicy()
{
    int sel = m_ComboPolicy.GetCurSel();
    if (sel <= 0 || sel >= (int)m_PolicyIds.size() || !m_db.IsOpen())
        return;

    int nPolId = m_PolicyIds[sel];
    try
    {
        CRecordset rs(&m_db);
        CString strSQL;
        strSQL.Format(_T("SELECT POLICY_TEXT FROM POLICIES WHERE POLICY_ID = %d"), nPolId);
        rs.Open(CRecordset::forwardOnly, strSQL);
        if (!rs.IsEOF())
        {
            CString strText;
            rs.GetFieldValue((short)0, strText);
            m_EditInput.SetWindowText(strText);
        }
        rs.Close();
    }
    catch (CDBException* e)
    {
        e->Delete();
    }
}

void CkursovayaDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
        CDialogEx::OnSysCommand(nID, lParam);
}

void CkursovayaDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);
        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        dc.DrawIcon((rect.Width() - cxIcon + 1) / 2, (rect.Height() - cyIcon + 1) / 2, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

HCURSOR CkursovayaDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CkursovayaDlg::AddReportRow(const CString& strStatus, const CString& strPoints, const CString& strDesc)
{
    int idx = m_ListReportColored.GetItemCount();
    m_ListReportColored.InsertItem(idx, strStatus);
    m_ListReportColored.SetItemText(idx, 1, strPoints);
    m_ListReportColored.SetItemText(idx, 2, strDesc);
    m_ListResults.AddString(strStatus + _T(" (") + strPoints + _T(") ") + strDesc);
}

void CkursovayaDlg::ClearResults()
{
    m_ListReportColored.DeleteAllItems();
    m_ListResults.ResetContent();
    SetVerdictCard(0, _T(" ИТОГ ПРОВЕРКИ:\n Ожидание запуска анализа..."));
}

void CkursovayaDlg::OnBnClickedButtonCheck()
{
    int nSelect = m_ComboStandard.GetCurSel();
    if (nSelect == CB_ERR || nSelect >= (int)m_StandardIds.size())
    {
        AfxMessageBox(_T("Пожалуйста, выберите стандарт из списка!"), MB_ICONWARNING);
        return;
    }

    CString strStandard;
    m_ComboStandard.GetLBText(nSelect, strStandard);
    int nStandardId = m_StandardIds[nSelect];

    CString strPolicy;
    m_EditInput.GetWindowText(strPolicy);
    if (strPolicy.IsEmpty())
    {
        AfxMessageBox(_T("Поле текста политики паролей пустое!"), MB_ICONERROR);
        return;
    }

    ClearResults();
    CheckPolicyWithDB(nStandardId, strStandard, strPolicy);
}

void CkursovayaDlg::CheckPolicyWithDB(int nStandardId, const CString& strStandardName, const CString& strPolicy)
{
    if (!m_db.IsOpen()) return;

    CString strLower = strPolicy;
    strLower.MakeLower();

    int nEarnedPoints = 0;
    int nMaxPoints = 0;
    CString strFullReport;

    try
    {
        CRecordset rsRules(&m_db);
        CString strSQL;
        strSQL.Format(_T("SELECT RULE_NAME, KEYWORDS, POINTS, IS_REQUIRED, IS_FORBIDDEN FROM STANDARD_RULES WHERE STANDARD_ID = %d ORDER BY RULE_ID ASC"), nStandardId);
        rsRules.Open(CRecordset::forwardOnly, strSQL);

        while (!rsRules.IsEOF())
        {
            CString strRuleName, strKeywords, strPts, strReq, strForb;
            rsRules.GetFieldValue((short)0, strRuleName);
            rsRules.GetFieldValue((short)1, strKeywords);
            rsRules.GetFieldValue((short)2, strPts);
            rsRules.GetFieldValue((short)3, strReq);
            rsRules.GetFieldValue((short)4, strForb);

            int nPts = _ttoi(strPts);
            int nReq = _ttoi(strReq);
            int nForb = _ttoi(strForb);
            nMaxPoints += nPts;

            BOOL bFound = FALSE;
            int nPos = 0;
            CString token = strKeywords.Tokenize(_T(","), nPos);
            while (!token.IsEmpty())
            {
                token.Trim();
                token.MakeLower();
                if (!token.IsEmpty() && strLower.Find(token) != -1)
                {
                    bFound = TRUE;
                    break;
                }
                token = strKeywords.Tokenize(_T(","), nPos);
            }

            CString strStatus, strPtsText, strDesc;
            strPtsText.Format(_T("0 / %d"), nPts);

            if (nForb == 1)
            {
                if (!bFound)
                {
                    nEarnedPoints += nPts;
                    strStatus = _T("[OK]");
                    strPtsText.Format(_T("+%d / %d"), nPts, nPts);
                    strDesc = strRuleName;
                }
                else
                {
                    strStatus = _T("[WARN]");
                    strDesc = _T("Обнаружено нежелательное требование: ") + strRuleName;
                }
            }
            else
            {
                if (bFound)
                {
                    nEarnedPoints += nPts;
                    strStatus = _T("[OK]");
                    strPtsText.Format(_T("+%d / %d"), nPts, nPts);
                    strDesc = strRuleName;
                }
                else if (nReq == 1)
                {
                    strStatus = _T("[FAIL]");
                    strDesc = _T("Не выполнено обязательное требование: ") + strRuleName;
                }
                else
                {
                    strStatus = _T("[INFO]");
                    strDesc = _T("Рекомендуется: ") + strRuleName;
                }
            }

            AddReportRow(strStatus, strPtsText, strDesc);
            strFullReport += strStatus + _T(" ") + strDesc + _T("; ");
            rsRules.MoveNext();
        }
        rsRules.Close();

        CString strProcSQL;
        strProcSQL.Format(_T("SELECT OUT_PCT, OUT_VERDICT FROM SP_CALC_COMPLIANCE(%d, %d, %d)"),
            nStandardId, nEarnedPoints, nMaxPoints);

        CRecordset rsProc(&m_db);
        rsProc.Open(CRecordset::forwardOnly, strProcSQL);

        CString strPct = _T("0.00"), strVerdict = _T("НЕ ОПРЕДЕЛЕНО");
        if (!rsProc.IsEOF())
        {
            rsProc.GetFieldValue((short)0, strPct);
            rsProc.GetFieldValue((short)1, strVerdict);
        }
        rsProc.Close();

        strPct.Replace(_T(","), _T("."));

        int nVerdictState = 3;
        CString strTotalStatus = _T("НЕ ПРОЙДЕНО");
        if (strVerdict.Find(_T("ПОЛНОСТЬЮ")) != -1)
        {
            nVerdictState = 1;
            strTotalStatus = _T("ПРОЙДЕНО");
        }
        else if (strVerdict.Find(_T("ЧАСТИЧНО")) != -1)
        {
            nVerdictState = 2;
            strTotalStatus = _T("ЧАСТИЧНО");
        }

        CString strCardText;
        strCardText.Format(_T(" СТАТУС: %s (%s%%)\n Баллы: %d из %d\n %s"),
            strTotalStatus, strPct, nEarnedPoints, nMaxPoints, strVerdict);
        SetVerdictCard(nVerdictState, strCardText);

        m_ListResults.AddString(_T("ИТОГ (") + strPct + _T("%): ") + strVerdict);

        if (m_strCurrentUserRole != _T("USER"))
        {
            CString strPolicyIdSQL = _T("NULL");
            int polSel = m_ComboPolicy.GetCurSel();
            if (polSel > 0 && polSel < (int)m_PolicyIds.size())
                strPolicyIdSQL.Format(_T("%d"), m_PolicyIds[polSel]);

            strVerdict.Replace(_T("'"), _T("''"));
            strFullReport.Replace(_T("'"), _T("''"));
            if (strFullReport.GetLength() > 1800) strFullReport = strFullReport.Left(1800);

            CString strInsertLog;
            strInsertLog.Format(
                _T("INSERT INTO AUDIT_LOGS (POLICY_ID, STANDARD_ID, AUDITOR_ID, SCORE_EARNED, MAX_SCORE, COMPLIANCE_PCT, VERDICT, REPORT_DETAILS) ")
                _T("VALUES (%s, %d, %d, %d, %d, %s, '%s', '%s')"),
                strPolicyIdSQL, nStandardId, m_nCurrentUserId, nEarnedPoints, nMaxPoints, strPct, strVerdict, strFullReport);

            m_db.ExecuteSQL(strInsertLog);
        }
    }
    catch (CDBException* e)
    {
        AfxMessageBox(_T("Ошибка при работе с БД: ") + e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CkursovayaDlg::OnBnClickedButtonDbManager()
{
    if (!m_db.IsOpen()) return;

    CDbManagerDlg dlg(&m_db, m_strCurrentUserRole, m_nCurrentOrgId, this);
    dlg.DoModal();

    LoadListsFromDB();
    LoadAuditorPhoto(m_nCurrentUserId);
}

void CkursovayaDlg::OnBnClickedButtonStats()
{
    if (!m_db.IsOpen()) return;

    try
    {
        CString strSQL;
        strSQL.Format(_T("SELECT TOTAL_CHECKS, AVG_COMPLIANCE, PASSED_COUNT FROM SP_AUDITOR_STATS(%d)"), m_nCurrentUserId);
        CRecordset rs(&m_db);
        rs.Open(CRecordset::forwardOnly, strSQL);

        if (!rs.IsEOF())
        {
            CString strTotal, strAvg, strPassed;
            rs.GetFieldValue((short)0, strTotal);
            rs.GetFieldValue((short)1, strAvg);
            rs.GetFieldValue((short)2, strPassed);

            CString msg;
            msg.Format(_T("Статистика аудитора:\n\n")
                _T("Специалист: %s\n")
                _T("Всего выполнено проверок: %s\n")
                _T("Успешно прошли аудит: %s\n")
                _T("Средний балл соответствия: %s%%"),
                m_strCurrentUserName, strTotal, strPassed, strAvg);
            AfxMessageBox(msg, MB_ICONINFORMATION);
        }
        rs.Close();
    }
    catch (CDBException* e)
    {
        AfxMessageBox(e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CkursovayaDlg::OnBnClickedButtonExit()
{
    EndDialog(IDCANCEL);
}

void CkursovayaDlg::OnBnClickedButtonClear()
{
    m_EditInput.SetWindowText(_T(""));
    ClearResults();
    m_ComboPolicy.SetCurSel(0);
    m_EditInput.SetFocus();
}

void CkursovayaDlg::OnBnClickedButtonLoad()
{
    CFileDialog fileDlg(TRUE, _T("txt"), NULL,
        OFN_HIDEREADONLY | OFN_FILEMUSTEXIST,
        _T("Текстовые файлы (*.txt)|*.txt|Все файлы (*.*)|*.*||"), this);

    if (fileDlg.DoModal() == IDOK)
    {
        CString filePath = fileDlg.GetPathName();
        char* pOldLocale = _strdup(setlocale(LC_CTYPE, NULL));
        setlocale(LC_CTYPE, ".65001");

        CStdioFile file;
        CString strFileContent;
        if (file.Open(filePath, CFile::modeRead))
        {
            CString strLine;
            while (file.ReadString(strLine))
            {
                strFileContent += strLine + _T("\r\n");
            }
            file.Close();
            m_EditInput.SetWindowText(strFileContent);
            m_ComboPolicy.SetCurSel(0);
        }
        else
        {
            AfxMessageBox(_T("Не удалось открыть файл!"), MB_ICONERROR);
        }
        setlocale(LC_CTYPE, pOldLocale);
        free(pOldLocale);
    }
}

void CkursovayaDlg::OnBnClickedUnload()
{
    if (m_ListResults.GetCount() == 0)
    {
        AfxMessageBox(_T("Нет результатов для сохранения!"));
        return;
    }

    CFileDialog saveDlg(FALSE, _T("txt"), _T("results.txt"),
        OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
        _T("Текстовые файлы (*.txt)|*.txt||"));

    if (saveDlg.DoModal() == IDOK)
    {
        CString path = saveDlg.GetPathName();
        FILE* pFile = NULL;
        _tfopen_s(&pFile, path, _T("w, ccs=UTF-8"));
        if (pFile != NULL)
        {
            for (int i = 0; i < m_ListResults.GetCount(); i++)
            {
                CString strLine;
                m_ListResults.GetText(i, strLine);
                fputws(strLine, pFile);
                fputws(L"\r\n", pFile);
            }
            fclose(pFile);
            AfxMessageBox(_T("Отчёт успешно сохранён в файл!"));
        }
        else
        {
            AfxMessageBox(_T("Ошибка при создании файла!"));
        }
    }
}
