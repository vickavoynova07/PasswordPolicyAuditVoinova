#include "pch.h"
#include "kursovaya.h"
#include "DbManagerDlg.h"
#include <fstream>
#include <vector>

#define IDC_TAB_TABLES      2001
#define IDC_LIST_MASTER     2002
#define IDC_LIST_DETAIL     2003
#define IDC_EDIT_F1         2004
#define IDC_EDIT_F2         2005
#define IDC_EDIT_F3         2006
#define IDC_EDIT_F4         2007
#define IDC_EDIT_F5         2008
#define IDC_EDIT_F6         2009
#define IDC_EDIT_F7         2010
#define IDC_BTN_DB_ADD      2011
#define IDC_BTN_DB_UPD      2012
#define IDC_BTN_DB_DEL      2013
#define IDC_BTN_DB_PHOTO    2014
#define IDC_BTN_DB_REFRESH  2015
#define IDC_BTN_DB_CLOSE    2016

CDbManagerDlg::CDbManagerDlg(CDatabase* pDB, const CString& strRole, int nOrgId, CWnd* pParent)
    : CDialogEx(IDD_ABOUTBOX, pParent), m_pDB(pDB), m_strRole(strRole), m_nOrgId(nOrgId)
{
}

CDbManagerDlg::~CDbManagerDlg()
{
    if (!m_AuditorPhoto.IsNull())
        m_AuditorPhoto.Destroy();
}

BEGIN_MESSAGE_MAP(CDbManagerDlg, CDialogEx)
    ON_WM_SIZE()
    ON_WM_PAINT()
    ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_TABLES, &CDbManagerDlg::OnTabChanged)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_MASTER, &CDbManagerDlg::OnMasterItemChanged)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_DETAIL, &CDbManagerDlg::OnDetailItemChanged)
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_LIST_MASTER, &CDbManagerDlg::OnCustomDrawMaster)
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_LIST_DETAIL, &CDbManagerDlg::OnCustomDrawDetail)
    ON_BN_CLICKED(IDC_BTN_DB_ADD, &CDbManagerDlg::OnBtnAdd)
    ON_BN_CLICKED(IDC_BTN_DB_UPD, &CDbManagerDlg::OnBtnUpdate)
    ON_BN_CLICKED(IDC_BTN_DB_DEL, &CDbManagerDlg::OnBtnDelete)
    ON_BN_CLICKED(IDC_BTN_DB_PHOTO, &CDbManagerDlg::OnBtnLoadPhoto)
    ON_BN_CLICKED(IDC_BTN_DB_REFRESH, &CDbManagerDlg::OnBtnRefresh)
    ON_BN_CLICKED(IDC_BTN_DB_CLOSE, &CDbManagerDlg::OnBtnClose)
END_MESSAGE_MAP()

BOOL CDbManagerDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    CWnd* pChild = GetWindow(GW_CHILD);
    while (pChild)
    {
        CWnd* pNext = pChild->GetWindow(GW_HWNDNEXT);
        pChild->DestroyWindow();
        pChild = pNext;
    }

    ModifyStyle(0, WS_MAXIMIZEBOX | WS_MINIMIZEBOX | WS_THICKFRAME);

    CString strTitle;
    strTitle.Format(_T("Управление базой данных АИС — Роль: %s"), m_strRole);
    SetWindowText(strTitle);

    SetupControls();
    ShowWindow(SW_SHOWMAXIMIZED);
    SwitchTab(0);

    return TRUE;
}

void CDbManagerDlg::SetupControls()
{
    CFont* pFont = GetFont();

    m_TabTables.Create(TCS_TABS | WS_CHILD | WS_VISIBLE, CRect(15, 10, 900, 40), this, IDC_TAB_TABLES);
    m_TabTables.SetFont(pFont);
    m_TabTables.InsertItem(0, _T("1. Стандарты + Правила (подчинённая)"));
    m_TabTables.InsertItem(1, _T("2. Сотрудники / Аудиторы ИБ"));
    m_TabTables.InsertItem(2, _T("3. Организации-заказчики"));
    m_TabTables.InsertItem(3, _T("4. Политики паролей"));
    m_TabTables.InsertItem(4, _T("5. Журнал проверок (AUDIT_LOGS)"));

    CString strAccessInfo = (m_strRole == _T("ADMIN"))
        ? _T("Права ADMIN: полный доступ ко всем организациям")
        : _T("Права AUDITOR: доступ ограничен вашей организацией");

    m_StaticRoleBanner.Create(strAccessInfo, WS_CHILD | WS_VISIBLE | SS_RIGHT, CRect(600, 14, 1200, 36), this);
    m_StaticRoleBanner.SetFont(pFont);

    m_ListMaster.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        CRect(15, 48, 900, 300), this, IDC_LIST_MASTER);
    m_ListMaster.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_ListMaster.SetFont(pFont);

    m_StaticPhotoFrame.Create(_T(""), WS_CHILD | WS_VISIBLE | SS_BITMAP | SS_CENTERIMAGE | WS_BORDER,
        CRect(920, 48, 1090, 238), this);
    m_StaticPhotoFrame.SetFont(pFont);

    m_BtnLoadPhoto.Create(_T("Загрузить фото (BLOB)"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(920, 248, 1090, 285), this, IDC_BTN_DB_PHOTO);
    m_BtnLoadPhoto.SetFont(pFont);

    m_StaticDetailLabel.Create(_T("Подчинённая таблица: Правила выбранного стандарта (STANDARD_RULES)"),
        WS_CHILD | WS_VISIBLE, CRect(15, 310, 900, 332), this);
    m_StaticDetailLabel.SetFont(pFont);

    m_ListDetail.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        CRect(15, 335, 1100, 520), this, IDC_LIST_DETAIL);
    m_ListDetail.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    m_ListDetail.SetFont(pFont);

    for (int i = 0; i < 7; i++)
    {
        m_LblField[i].Create(_T("Поле:"), WS_CHILD | WS_VISIBLE, CRect(15, 500 + i * 28, 260, 522 + i * 28), this);
        m_LblField[i].SetFont(pFont);
        m_EditField[i].Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            CRect(265, 498 + i * 28, 900, 522 + i * 28), this, IDC_EDIT_F1 + i);
        m_EditField[i].SetFont(pFont);
    }

    m_BtnAdd.Create(_T("Добавить (INSERT)"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(920, 500, 1120, 534), this, IDC_BTN_DB_ADD);
    m_BtnUpdate.Create(_T("Сохранить (UPDATE)"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(920, 542, 1120, 576), this, IDC_BTN_DB_UPD);
    m_BtnDelete.Create(_T("Удалить (DELETE)"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(920, 584, 1120, 618), this, IDC_BTN_DB_DEL);
    m_BtnRefresh.Create(_T("Обновить таблицу"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(920, 626, 1120, 660), this, IDC_BTN_DB_REFRESH);

    m_BtnAdd.SetFont(pFont);
    m_BtnUpdate.SetFont(pFont);
    m_BtnDelete.SetFont(pFont);
    m_BtnRefresh.SetFont(pFont);

    m_BtnClose.Create(_T("Закрыть окно БД"), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        CRect(920, 668, 1120, 702), this, IDC_BTN_DB_CLOSE);
    m_BtnClose.SetFont(pFont);

}

void CDbManagerDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialogEx::OnSize(nType, cx, cy);
    if (m_TabTables.GetSafeHwnd() && cx > 200 && cy > 200)
    {
        UpdateLayout(cx, cy);
    }
}

void CDbManagerDlg::UpdateLayout(int cx, int cy)
{
    int margin = 16;
    int btnPanelW = 210;
    int bottomPanelH = 225;
    int topY = 48;
    int contentH = cy - topY - bottomPanelH - margin;

    m_TabTables.MoveWindow(margin, 10, cx - 500, 30);
    m_StaticRoleBanner.MoveWindow(cx - 480, 14, 480 - margin, 24);

    int nTab = m_TabTables.GetCurSel();
    if (nTab == 0)
    {
        int masterH = (int)(contentH * 0.42);
        int detailY = topY + masterH + 28;
        int detailH = contentH - masterH - 28;

        m_ListMaster.MoveWindow(margin, topY, cx - 2 * margin, masterH);
        m_StaticDetailLabel.MoveWindow(margin, topY + masterH + 5, cx - 2 * margin, 20);
        m_ListDetail.MoveWindow(margin, detailY, cx - 2 * margin, detailH);
    }
    else if (nTab == 1)
    {
        int photoW = 180;
        m_ListMaster.MoveWindow(margin, topY, cx - 3 * margin - photoW, contentH);
        m_StaticPhotoFrame.MoveWindow(cx - margin - photoW, topY, photoW, 195);
        m_BtnLoadPhoto.MoveWindow(cx - margin - photoW, topY + 205, photoW, 34);
    }
    else
    {
        m_ListMaster.MoveWindow(margin, topY, cx - 2 * margin, contentH);
    }

    int formTop = cy - bottomPanelH;
    int labelW = 250;
    int editW = cx - 3 * margin - labelW - btnPanelW;

    for (int i = 0; i < 7; i++)
    {
        int y = formTop + i * 30;
        m_LblField[i].MoveWindow(margin, y + 3, labelW, 22);
        m_EditField[i].MoveWindow(margin + labelW + 6, y, editW, 24);
    }

    int btnX = cx - margin - btnPanelW;
    m_BtnAdd.MoveWindow(btnX, formTop, btnPanelW, 36);
    m_BtnUpdate.MoveWindow(btnX, formTop + 44, btnPanelW, 36);
    m_BtnDelete.MoveWindow(btnX, formTop + 88, btnPanelW, 36);
    m_BtnRefresh.MoveWindow(btnX, formTop + 132, btnPanelW, 36);
    m_BtnClose.MoveWindow(btnX, formTop + 176, btnPanelW, 36);
}

void CDbManagerDlg::SwitchTab(int nTab)
{
    while (m_ListMaster.DeleteColumn(0));
    m_ListMaster.DeleteAllItems();
    while (m_ListDetail.DeleteColumn(0));
    m_ListDetail.DeleteAllItems();

    BOOL bIsStandards = (nTab == 0);
    BOOL bIsAuditors = (nTab == 1);
    BOOL bIsLogs = (nTab == 4);

    m_ListDetail.ShowWindow(bIsStandards ? SW_SHOW : SW_HIDE);
    m_StaticDetailLabel.ShowWindow(bIsStandards ? SW_SHOW : SW_HIDE);
    m_StaticPhotoFrame.ShowWindow(bIsAuditors ? SW_SHOW : SW_HIDE);
    m_BtnLoadPhoto.ShowWindow(bIsAuditors ? SW_SHOW : SW_HIDE);

    for (int i = 0; i < 7; i++)
    {
        m_EditField[i].SetWindowText(_T(""));
        m_EditField[i].ShowWindow(SW_SHOW);
        m_LblField[i].ShowWindow(SW_SHOW);
    }

    if (nTab == 0)
    {
        m_ListMaster.InsertColumn(0, _T("ID"), LVCFMT_LEFT, 50);
        m_ListMaster.InsertColumn(1, _T("Код стандарта"), LVCFMT_LEFT, 180);
        m_ListMaster.InsertColumn(2, _T("Полное наименование стандарта"), LVCFMT_LEFT, 380);
        m_ListMaster.InsertColumn(3, _T("Порог (%)"), LVCFMT_CENTER, 95);
        m_ListMaster.InsertColumn(4, _T("Описание области применения"), LVCFMT_LEFT, 650);

        m_ListDetail.InsertColumn(0, _T("ID"), LVCFMT_LEFT, 50);
        m_ListDetail.InsertColumn(1, _T("Критерий проверки (Правило стандарта)"), LVCFMT_LEFT, 440);
        m_ListDetail.InsertColumn(2, _T("Ключевые слова анализа"), LVCFMT_LEFT, 360);
        m_ListDetail.InsertColumn(3, _T("Баллы"), LVCFMT_CENTER, 80);
        m_ListDetail.InsertColumn(4, _T("Обяз. (1/0)"), LVCFMT_CENTER, 95);
        m_ListDetail.InsertColumn(5, _T("Запрет (1/0)"), LVCFMT_CENTER, 95);

        m_LblField[0].SetWindowText(_T("Критерий проверки (правило):"));
        m_LblField[1].SetWindowText(_T("Ключевые слова (через запятую):"));
        m_LblField[2].SetWindowText(_T("Весовой балл правила:"));
        m_LblField[3].SetWindowText(_T("Обязательное (1 - да, 0 - реком.):"));
        m_LblField[4].SetWindowText(_T("Нежелательное (1 - запрет, 0 - нет):"));
        m_LblField[5].ShowWindow(SW_HIDE); m_EditField[5].ShowWindow(SW_HIDE);
        m_LblField[6].ShowWindow(SW_HIDE); m_EditField[6].ShowWindow(SW_HIDE);
    }
    else if (nTab == 1)
    {
        m_ListMaster.InsertColumn(0, _T("ID"), LVCFMT_LEFT, 45);
        m_ListMaster.InsertColumn(1, _T("ФИО сотрудника"), LVCFMT_LEFT, 235);
        m_ListMaster.InsertColumn(2, _T("Курируемая организация"), LVCFMT_LEFT, 220);
        m_ListMaster.InsertColumn(3, _T("Должность"), LVCFMT_LEFT, 215);
        m_ListMaster.InsertColumn(4, _T("Стаж"), LVCFMT_CENTER, 55);
        m_ListMaster.InsertColumn(5, _T("Логин"), LVCFMT_LEFT, 100);
        m_ListMaster.InsertColumn(6, _T("Пароль входа"), LVCFMT_LEFT, 100);
        m_ListMaster.InsertColumn(7, _T("Роль"), LVCFMT_CENTER, 85);
        m_ListMaster.InsertColumn(8, _T("Фото BLOB"), LVCFMT_CENTER, 85);

        m_LblField[0].SetWindowText(_T("ФИО сотрудника:"));
        m_LblField[1].SetWindowText(_T("ID организации (1..15):"));
        m_LblField[2].SetWindowText(_T("Должность:"));
        m_LblField[3].SetWindowText(_T("Стаж работы (лет):"));
        m_LblField[4].SetWindowText(_T("Логин для входа:"));
        m_LblField[5].SetWindowText(_T("Пароль для входа:"));
        m_LblField[6].SetWindowText(_T("Роль (ADMIN / AUDITOR / USER):"));
    }
    else if (nTab == 2)
    {
        m_ListMaster.InsertColumn(0, _T("ID"), LVCFMT_LEFT, 55);
        m_ListMaster.InsertColumn(1, _T("Наименование организации"), LVCFMT_LEFT, 360);
        m_ListMaster.InsertColumn(2, _T("Отрасль"), LVCFMT_LEFT, 260);
        m_ListMaster.InsertColumn(3, _T("Кураторов"), LVCFMT_CENTER, 120);
        m_ListMaster.InsertColumn(4, _T("Коэффициент риска"), LVCFMT_CENTER, 180);

        m_LblField[0].SetWindowText(_T("Наименование организации:"));
        m_LblField[1].SetWindowText(_T("Отрасль деятельности:"));
        m_LblField[2].SetWindowText(_T("Коэффициент критичности (1.0 - 5.0):"));
        for (int i = 3; i < 7; i++) { m_LblField[i].ShowWindow(SW_HIDE); m_EditField[i].ShowWindow(SW_HIDE); }
    }
    else if (nTab == 3)
    {
        m_ListMaster.InsertColumn(0, _T("ID"), LVCFMT_LEFT, 50);
        m_ListMaster.InsertColumn(1, _T("Орг. ID"), LVCFMT_CENTER, 85);
        m_ListMaster.InsertColumn(2, _T("Наименование политики"), LVCFMT_LEFT, 240);
        m_ListMaster.InsertColumn(3, _T("Индекс риска (триггер)"), LVCFMT_CENTER, 155);
        m_ListMaster.InsertColumn(4, _T("Текст регламента парольной защиты"), LVCFMT_LEFT, 760);

        m_LblField[0].SetWindowText(_T("ID организации (1..15):"));
        m_LblField[1].SetWindowText(_T("Название политики:"));
        m_LblField[2].SetWindowText(_T("Текст политики паролей:"));
        m_LblField[3].SetWindowText(_T("Индекс остаточного риска (триггер):"));
        for (int i = 4; i < 7; i++) { m_LblField[i].ShowWindow(SW_HIDE); m_EditField[i].ShowWindow(SW_HIDE); }
    }
    else if (nTab == 4)
    {
        m_ListMaster.InsertColumn(0, _T("ID"), LVCFMT_LEFT, 50);
        m_ListMaster.InsertColumn(1, _T("Политика"), LVCFMT_LEFT, 210);
        m_ListMaster.InsertColumn(2, _T("Стандарт"), LVCFMT_LEFT, 170);
        m_ListMaster.InsertColumn(3, _T("Проверяющий аудитор"), LVCFMT_LEFT, 240);
        m_ListMaster.InsertColumn(4, _T("Результат (Баллы / %)"), LVCFMT_CENTER, 160);
        m_ListMaster.InsertColumn(5, _T("Итоговый вердикт"), LVCFMT_LEFT, 360);

        m_LblField[0].SetWindowText(_T("Итоговый вердикт:"));
        m_LblField[1].SetWindowText(_T("Объект и стандарт проверки:"));
        m_LblField[2].SetWindowText(_T("Набранные баллы и процент:"));
        for (int i = 3; i < 7; i++) { m_LblField[i].ShowWindow(SW_HIDE); m_EditField[i].ShowWindow(SW_HIDE); }
    }

    CRect rcClient;
    GetClientRect(&rcClient);
    UpdateLayout(rcClient.Width(), rcClient.Height());

    LoadMasterData(nTab);

    BOOL bIsAdmin = (m_strRole == _T("ADMIN"));
    BOOL bIsOrgPolicy = (m_strRole == _T("AUDITOR") && nTab == 3);

    m_BtnAdd.EnableWindow((bIsAdmin || bIsOrgPolicy) && !bIsLogs);
    m_BtnUpdate.EnableWindow((bIsAdmin || bIsOrgPolicy) && !bIsLogs);
    m_BtnDelete.EnableWindow(bIsAdmin);
    m_BtnLoadPhoto.EnableWindow(bIsAdmin && bIsAuditors);
}

void CDbManagerDlg::OnCustomDrawMaster(NMHDR* pNMHDR, LRESULT* pResult)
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
        int nTab = m_TabTables.GetCurSel();

        COLORREF bgColor = (nRow % 2 == 0) ? RGB(255, 255, 255) : RGB(246, 248, 252);

        if (nTab == 1)
        {
            CString strRole = m_ListMaster.GetItemText(nRow, 7);
            if (strRole == _T("ADMIN")) bgColor = RGB(222, 247, 230);
            else if (strRole == _T("AUDITOR")) bgColor = RGB(255, 249, 222);
            else if (strRole == _T("USER")) bgColor = RGB(240, 241, 246);
        }
        else if (nTab == 4)
        {
            CString strVerdict = m_ListMaster.GetItemText(nRow, 5);
            if (strVerdict.Find(_T("ПОЛНОСТЬЮ")) != -1) bgColor = RGB(222, 247, 229);
            else if (strVerdict.Find(_T("ЧАСТИЧНО")) != -1) bgColor = RGB(255, 248, 220);
            else if (strVerdict.Find(_T("НЕ СООТВЕТСТВУЕТ")) != -1) bgColor = RGB(255, 226, 228);
        }

        pLVCD->clrTextBk = bgColor;
        pLVCD->clrText = RGB(20, 25, 35);
        *pResult = CDRF_NEWFONT;
    }
}

void CDbManagerDlg::OnCustomDrawDetail(NMHDR* pNMHDR, LRESULT* pResult)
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
        pLVCD->clrTextBk = (nRow % 2 == 0) ? RGB(255, 255, 255) : RGB(246, 248, 252);
        pLVCD->clrText = RGB(20, 25, 35);
        *pResult = CDRF_NEWFONT;
    }
}

void CDbManagerDlg::LoadMasterData(int nTab)
{
    m_ListMaster.DeleteAllItems();
    if (!m_pDB || !m_pDB->IsOpen()) return;

    try
    {
        CRecordset rs(m_pDB);
        CString strSQL;

        if (nTab == 0)
        {
            strSQL = _T("SELECT STANDARD_ID, CODE, FULL_NAME, PASS_THRESHOLD, DESCRIPTION FROM STANDARDS ORDER BY STANDARD_ID ASC");
        }
        else if (nTab == 1)
        {
            if (m_strRole == _T("ADMIN"))
                strSQL = _T("SELECT A.AUDITOR_ID, A.FULL_NAME, CAST(A.ORG_ID AS VARCHAR(5)) || ' - ' || O.ORG_NAME, A.POSITION_NAME, A.EXPERIENCE_YEARS, A.LOGIN, A.PASSWORD_HASH, A.ROLE_NAME, CASE WHEN A.PHOTO IS NULL THEN 'Нет' ELSE 'Загружено' END FROM AUDITORS A JOIN ORGANIZATIONS O ON A.ORG_ID = O.ORG_ID ORDER BY A.FULL_NAME ASC");
            else
                strSQL.Format(_T("SELECT A.AUDITOR_ID, A.FULL_NAME, CAST(A.ORG_ID AS VARCHAR(5)) || ' - ' || O.ORG_NAME, A.POSITION_NAME, A.EXPERIENCE_YEARS, A.LOGIN, '******', A.ROLE_NAME, CASE WHEN A.PHOTO IS NULL THEN 'Нет' ELSE 'Загружено' END FROM AUDITORS A JOIN ORGANIZATIONS O ON A.ORG_ID = O.ORG_ID WHERE A.ORG_ID = %d ORDER BY A.FULL_NAME ASC"), m_nOrgId);
        }
        else if (nTab == 2)
        {
            if (m_strRole == _T("ADMIN"))
                strSQL = _T("SELECT O.ORG_ID, O.ORG_NAME, O.INDUSTRY, COUNT(A.AUDITOR_ID), CAST(O.RISK_WEIGHT AS VARCHAR(10)) FROM ORGANIZATIONS O LEFT JOIN AUDITORS A ON O.ORG_ID = A.ORG_ID GROUP BY O.ORG_ID, O.ORG_NAME, O.INDUSTRY, O.RISK_WEIGHT ORDER BY O.ORG_ID ASC");
            else
                strSQL.Format(_T("SELECT O.ORG_ID, O.ORG_NAME, O.INDUSTRY, COUNT(A.AUDITOR_ID), CAST(O.RISK_WEIGHT AS VARCHAR(10)) FROM ORGANIZATIONS O LEFT JOIN AUDITORS A ON O.ORG_ID = A.ORG_ID WHERE O.ORG_ID = %d GROUP BY O.ORG_ID, O.ORG_NAME, O.INDUSTRY, O.RISK_WEIGHT ORDER BY O.ORG_ID ASC"), m_nOrgId);
        }
        else if (nTab == 3)
        {
            if (m_strRole == _T("ADMIN"))
                strSQL = _T("SELECT POLICY_ID, ORG_ID, POLICY_TITLE, CAST(CURRENT_SCORE AS VARCHAR(10)), POLICY_TEXT FROM POLICIES ORDER BY POLICY_ID ASC");
            else
                strSQL.Format(_T("SELECT POLICY_ID, ORG_ID, POLICY_TITLE, CAST(CURRENT_SCORE AS VARCHAR(10)), POLICY_TEXT FROM POLICIES WHERE ORG_ID = %d ORDER BY POLICY_ID ASC"), m_nOrgId);
        }
        else if (nTab == 4)
        {
            if (m_strRole == _T("ADMIN"))
            {
                strSQL = _T("SELECT L.LOG_ID, COALESCE(P.POLICY_TITLE, 'Ручной ввод'), S.CODE, A.FULL_NAME, ")
                    _T("CAST(L.SCORE_EARNED AS VARCHAR(10)) || '/' || CAST(L.MAX_SCORE AS VARCHAR(10)) || ' (' || CAST(L.COMPLIANCE_PCT AS VARCHAR(10)) || '%)', ")
                    _T("L.VERDICT FROM AUDIT_LOGS L ")
                    _T("LEFT JOIN POLICIES P ON L.POLICY_ID = P.POLICY_ID ")
                    _T("JOIN STANDARDS S ON L.STANDARD_ID = S.STANDARD_ID ")
                    _T("JOIN AUDITORS A ON L.AUDITOR_ID = A.AUDITOR_ID ORDER BY L.LOG_ID DESC");
            }
            else
            {
                strSQL.Format(_T("SELECT L.LOG_ID, COALESCE(P.POLICY_TITLE, 'Ручной ввод'), S.CODE, A.FULL_NAME, ")
                    _T("CAST(L.SCORE_EARNED AS VARCHAR(10)) || '/' || CAST(L.MAX_SCORE AS VARCHAR(10)) || ' (' || CAST(L.COMPLIANCE_PCT AS VARCHAR(10)) || '%)', ")
                    _T("L.VERDICT FROM AUDIT_LOGS L ")
                    _T("LEFT JOIN POLICIES P ON L.POLICY_ID = P.POLICY_ID ")
                    _T("JOIN STANDARDS S ON L.STANDARD_ID = S.STANDARD_ID ")
                    _T("JOIN AUDITORS A ON L.AUDITOR_ID = A.AUDITOR_ID WHERE A.ORG_ID = %d ORDER BY L.LOG_ID DESC"), m_nOrgId);
            }
        }

        rs.Open(CRecordset::forwardOnly, strSQL);
        int nRow = 0;
        while (!rs.IsEOF())
        {
            short nCols = rs.GetODBCFieldCount();
            CString val0;
            rs.GetFieldValue((short)0, val0);
            int idx = m_ListMaster.InsertItem(nRow, val0);

            for (short c = 1; c < nCols; c++)
            {
                CString val;
                rs.GetFieldValue(c, val);
                m_ListMaster.SetItemText(idx, c, val);
            }
            rs.MoveNext();
            nRow++;
        }
        rs.Close();

        if (m_ListMaster.GetItemCount() > 0)
        {
            m_ListMaster.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        }
    }
    catch (CDBException* e)
    {
        AfxMessageBox(e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CDbManagerDlg::LoadDetailRules(int nStandardId)
{
    m_ListDetail.DeleteAllItems();
    if (!m_pDB || !m_pDB->IsOpen()) return;

    try
    {
        CRecordset rs(m_pDB);
        CString strSQL;
        strSQL.Format(_T("SELECT RULE_ID, RULE_NAME, KEYWORDS, POINTS, IS_REQUIRED, IS_FORBIDDEN FROM STANDARD_RULES WHERE STANDARD_ID = %d ORDER BY RULE_ID ASC"), nStandardId);
        rs.Open(CRecordset::forwardOnly, strSQL);

        int nRow = 0;
        while (!rs.IsEOF())
        {
            CString v0, v1, v2, v3, v4, v5;
            rs.GetFieldValue((short)0, v0);
            rs.GetFieldValue((short)1, v1);
            rs.GetFieldValue((short)2, v2);
            rs.GetFieldValue((short)3, v3);
            rs.GetFieldValue((short)4, v4);
            rs.GetFieldValue((short)5, v5);

            int idx = m_ListDetail.InsertItem(nRow, v0);
            m_ListDetail.SetItemText(idx, 1, v1);
            m_ListDetail.SetItemText(idx, 2, v2);
            m_ListDetail.SetItemText(idx, 3, v3);
            m_ListDetail.SetItemText(idx, 4, v4);
            m_ListDetail.SetItemText(idx, 5, v5);

            rs.MoveNext();
            nRow++;
        }
        rs.Close();

        if (m_ListDetail.GetItemCount() > 0)
        {
            m_ListDetail.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        }
    }
    catch (CDBException* e)
    {
        e->Delete();
    }
}

void CDbManagerDlg::LoadAuditorPhotoFromDB(int nAuditorId)
{
    if (!m_AuditorPhoto.IsNull())
        m_AuditorPhoto.Destroy();

    if (!m_pDB || !m_pDB->IsOpen()) return;

    HSTMT hStmt = SQL_NULL_HSTMT;
    if (SQLAllocHandle(SQL_HANDLE_STMT, m_pDB->m_hdbc, &hStmt) == SQL_SUCCESS)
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
                                m_AuditorPhoto.Load(pStream);
                                pStream->Release();
                            }
                        }
                    }
                }
            }
        }
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    }

    if (m_StaticPhotoFrame.GetSafeHwnd())
    {
        if (!m_AuditorPhoto.IsNull())
        {
            CImage scaled;
            scaled.Create(174, 188, 32);
            HDC hDC = scaled.GetDC();
            SetStretchBltMode(hDC, HALFTONE);
            m_AuditorPhoto.Draw(hDC, 0, 0, 174, 188);
            scaled.ReleaseDC();

            HBITMAP hOldBmp = m_StaticPhotoFrame.SetBitmap(scaled.Detach());
            if (hOldBmp) DeleteObject(hOldBmp);
        }
        else
        {
            HBITMAP hOldBmp = m_StaticPhotoFrame.SetBitmap(NULL);
            if (hOldBmp) DeleteObject(hOldBmp);
        }
    }
}

void CDbManagerDlg::OnPaint()
{
    CDialogEx::OnPaint();
}

void CDbManagerDlg::OnTabChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
    SwitchTab(m_TabTables.GetCurSel());
    *pResult = 0;
}

void CDbManagerDlg::OnMasterItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_SELECTED))
    {
        int nTab = m_TabTables.GetCurSel();
        int nRow = pNMLV->iItem;
        int nId = _ttoi(m_ListMaster.GetItemText(nRow, 0));

        if (nTab == 0)
        {
            LoadDetailRules(nId);
        }
        else if (nTab == 1)
        {
            m_EditField[0].SetWindowText(m_ListMaster.GetItemText(nRow, 1));
            m_EditField[1].SetWindowText(m_ListMaster.GetItemText(nRow, 2));
            m_EditField[2].SetWindowText(m_ListMaster.GetItemText(nRow, 3));
            m_EditField[3].SetWindowText(m_ListMaster.GetItemText(nRow, 4));
            m_EditField[4].SetWindowText(m_ListMaster.GetItemText(nRow, 5));
            m_EditField[5].SetWindowText(m_ListMaster.GetItemText(nRow, 6));
            m_EditField[6].SetWindowText(m_ListMaster.GetItemText(nRow, 7));
            LoadAuditorPhotoFromDB(nId);
        }
        else if (nTab == 2)
        {
            m_EditField[0].SetWindowText(m_ListMaster.GetItemText(nRow, 1));
            m_EditField[1].SetWindowText(m_ListMaster.GetItemText(nRow, 2));
            m_EditField[2].SetWindowText(m_ListMaster.GetItemText(nRow, 4));
        }
        else if (nTab == 3)
        {
            m_EditField[0].SetWindowText(m_ListMaster.GetItemText(nRow, 1));
            m_EditField[1].SetWindowText(m_ListMaster.GetItemText(nRow, 2));
            m_EditField[2].SetWindowText(m_ListMaster.GetItemText(nRow, 4));
            m_EditField[3].SetWindowText(m_ListMaster.GetItemText(nRow, 3));
        }
        else if (nTab == 4)
        {
            m_EditField[0].SetWindowText(m_ListMaster.GetItemText(nRow, 5));
            m_EditField[1].SetWindowText(m_ListMaster.GetItemText(nRow, 1) + _T(" -> ") + m_ListMaster.GetItemText(nRow, 2));
            m_EditField[2].SetWindowText(m_ListMaster.GetItemText(nRow, 4));
        }
    }
    *pResult = 0;
}

void CDbManagerDlg::OnDetailItemChanged(NMHDR* pNMHDR, LRESULT* pResult)
{
    LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_SELECTED))
    {
        if (m_TabTables.GetCurSel() == 0)
        {
            int nRow = pNMLV->iItem;
            m_EditField[0].SetWindowText(m_ListDetail.GetItemText(nRow, 1));
            m_EditField[1].SetWindowText(m_ListDetail.GetItemText(nRow, 2));
            m_EditField[2].SetWindowText(m_ListDetail.GetItemText(nRow, 3));
            m_EditField[3].SetWindowText(m_ListDetail.GetItemText(nRow, 4));
            m_EditField[4].SetWindowText(m_ListDetail.GetItemText(nRow, 5));
        }
    }
    *pResult = 0;
}

int CDbManagerDlg::GetSelectedMasterId()
{
    POSITION pos = m_ListMaster.GetFirstSelectedItemPosition();
    if (!pos) return -1;
    int nRow = m_ListMaster.GetNextSelectedItem(pos);
    return _ttoi(m_ListMaster.GetItemText(nRow, 0));
}

int CDbManagerDlg::GetSelectedDetailId()
{
    POSITION pos = m_ListDetail.GetFirstSelectedItemPosition();
    if (!pos) return -1;
    int nRow = m_ListDetail.GetNextSelectedItem(pos);
    return _ttoi(m_ListDetail.GetItemText(nRow, 0));
}

CString CDbManagerDlg::EscapeSQL(const CString& str)
{
    CString res = str;
    res.Replace(_T("'"), _T("''"));
    return res;
}

void CDbManagerDlg::OnBtnAdd()
{
    int nTab = m_TabTables.GetCurSel();
    CString f[7];
    for (int i = 0; i < 7; i++)
        m_EditField[i].GetWindowText(f[i]);

    CString strSQL;
    try
    {
        if (nTab == 0)
        {
            int nStdId = GetSelectedMasterId();
            if (nStdId <= 0) { AfxMessageBox(_T("Выберите стандарт в верхней таблице!")); return; }
            strSQL.Format(_T("INSERT INTO STANDARD_RULES (STANDARD_ID, RULE_NAME, KEYWORDS, POINTS, IS_REQUIRED, IS_FORBIDDEN) VALUES (%d, '%s', '%s', %d, %d, %d)"),
                nStdId, EscapeSQL(f[0]), EscapeSQL(f[1]), _ttoi(f[2]), _ttoi(f[3]), _ttoi(f[4]));
            m_pDB->ExecuteSQL(strSQL);
            LoadDetailRules(nStdId);
        }
        else if (nTab == 1)
        {
            int nOrgId = _ttoi(f[1]);
            if (nOrgId <= 0) nOrgId = 1;
            CString strRole = f[6];
            strRole.Trim().MakeUpper();
            if (strRole != _T("ADMIN") && strRole != _T("AUDITOR") && strRole != _T("USER"))
                strRole = _T("AUDITOR");
            strSQL.Format(_T("INSERT INTO AUDITORS (FULL_NAME, ORG_ID, POSITION_NAME, EXPERIENCE_YEARS, LOGIN, PASSWORD_HASH, ROLE_NAME) VALUES ('%s', %d, '%s', %d, '%s', '%s', '%s')"),
                EscapeSQL(f[0]), nOrgId, EscapeSQL(f[2]), _ttoi(f[3]), EscapeSQL(f[4]), EscapeSQL(f[5]), EscapeSQL(strRole));
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(1);
        }
        else if (nTab == 2)
        {
            f[2].Replace(_T(","), _T("."));
            strSQL.Format(_T("INSERT INTO ORGANIZATIONS (ORG_NAME, INDUSTRY, RISK_WEIGHT) VALUES ('%s', '%s', %s)"),
                EscapeSQL(f[0]), EscapeSQL(f[1].IsEmpty() ? _T("Информационные технологии") : f[1]), f[2].IsEmpty() ? _T("1.0") : f[2]);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(2);
        }
        else if (nTab == 3)
        {
            int nOrgId = (m_strRole == _T("ADMIN")) ? _ttoi(f[0]) : m_nOrgId;
            if (nOrgId <= 0) nOrgId = m_nOrgId;
            strSQL.Format(_T("INSERT INTO POLICIES (ORG_ID, POLICY_TITLE, POLICY_TEXT) VALUES (%d, '%s', '%s')"),
                nOrgId, EscapeSQL(f[1]), EscapeSQL(f[2]));
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(3);
        }
        AfxMessageBox(_T("Запись успешно добавлена (INSERT)!"));
    }
    catch (CDBException* e)
    {
        if (e->m_strError.Find(_T("UNIQUE")) != -1 || e->m_strError.Find(_T("PRIMARY")) != -1)
            AfxMessageBox(_T("Запись с таким уникальным значением (логином или названием) уже существует! Измените его и попробуйте снова."), MB_ICONWARNING);
        else if (e->m_strError.Find(_T("FOREIGN KEY")) != -1)
            AfxMessageBox(_T("Ошибка ссылочной целостности: указан несуществующий ID организации!"), MB_ICONERROR);
        else
            AfxMessageBox(_T("Ошибка базы данных: ") + e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CDbManagerDlg::OnBtnUpdate()
{
    int nTab = m_TabTables.GetCurSel();
    int nId = GetSelectedMasterId();
    if (nId <= 0) { AfxMessageBox(_T("Выберите запись в таблице!")); return; }

    CString f[7];
    for (int i = 0; i < 7; i++)
        m_EditField[i].GetWindowText(f[i]);

    CString strSQL;
    try
    {
        if (nTab == 0)
        {
            int nRuleId = GetSelectedDetailId();
            if (nRuleId <= 0) { AfxMessageBox(_T("Выберите правило в нижней таблице!")); return; }
            strSQL.Format(_T("UPDATE STANDARD_RULES SET RULE_NAME='%s', KEYWORDS='%s', POINTS=%d, IS_REQUIRED=%d, IS_FORBIDDEN=%d WHERE RULE_ID=%d"),
                EscapeSQL(f[0]), EscapeSQL(f[1]), _ttoi(f[2]), _ttoi(f[3]), _ttoi(f[4]), nRuleId);
            m_pDB->ExecuteSQL(strSQL);
            LoadDetailRules(nId);
        }
        else if (nTab == 1)
        {
            int nOrgId = _ttoi(f[1]);
            if (nOrgId <= 0) nOrgId = 1;
            CString strRole = f[6];
            strRole.Trim().MakeUpper();
            if (strRole != _T("ADMIN") && strRole != _T("AUDITOR") && strRole != _T("USER"))
                strRole = _T("AUDITOR");
            strSQL.Format(_T("UPDATE AUDITORS SET FULL_NAME='%s', ORG_ID=%d, POSITION_NAME='%s', EXPERIENCE_YEARS=%d, LOGIN='%s', PASSWORD_HASH='%s', ROLE_NAME='%s' WHERE AUDITOR_ID=%d"),
                EscapeSQL(f[0]), nOrgId, EscapeSQL(f[2]), _ttoi(f[3]), EscapeSQL(f[4]), EscapeSQL(f[5]), EscapeSQL(strRole), nId);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(1);
        }
        else if (nTab == 2)
        {
            f[2].Replace(_T(","), _T("."));
            strSQL.Format(_T("UPDATE ORGANIZATIONS SET ORG_NAME='%s', INDUSTRY='%s', RISK_WEIGHT=%s WHERE ORG_ID=%d"),
                EscapeSQL(f[0]), EscapeSQL(f[1]), f[2], nId);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(2);
        }
        else if (nTab == 3)
        {
            int nOrgId = (m_strRole == _T("ADMIN")) ? _ttoi(f[0]) : m_nOrgId;
            if (nOrgId <= 0) nOrgId = m_nOrgId;
            strSQL.Format(_T("UPDATE POLICIES SET ORG_ID=%d, POLICY_TITLE='%s', POLICY_TEXT='%s' WHERE POLICY_ID=%d"),
                nOrgId, EscapeSQL(f[1]), EscapeSQL(f[2]), nId);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(3);
        }
        AfxMessageBox(_T("Запись успешно обновлена (UPDATE)!"));
    }
    catch (CDBException* e)
    {
        if (e->m_strError.Find(_T("UNIQUE")) != -1 || e->m_strError.Find(_T("PRIMARY")) != -1)
            AfxMessageBox(_T("Пользователь или организация с таким уникальным значением уже существует! Измените его."), MB_ICONWARNING);
        else if (e->m_strError.Find(_T("FOREIGN KEY")) != -1)
            AfxMessageBox(_T("Ошибка ссылочной целостности: указан несуществующий ID организации!"), MB_ICONERROR);
        else
            AfxMessageBox(_T("Ошибка при обновлении: ") + e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CDbManagerDlg::OnBtnDelete()
{
    int nTab = m_TabTables.GetCurSel();
    int nId = GetSelectedMasterId();
    if (nId <= 0) { AfxMessageBox(_T("Выберите запись для удаления!")); return; }

    if (AfxMessageBox(_T("Удалить выбранную запись из базы данных?"), MB_YESNO | MB_ICONQUESTION) != IDYES)
        return;

    CString strSQL;
    try
    {
        if (nTab == 0)
        {
            int nRuleId = GetSelectedDetailId();
            if (nRuleId > 0)
            {
                strSQL.Format(_T("DELETE FROM STANDARD_RULES WHERE RULE_ID = %d"), nRuleId);
                m_pDB->ExecuteSQL(strSQL);
                LoadDetailRules(nId);
            }
            else
            {
                strSQL.Format(_T("DELETE FROM STANDARDS WHERE STANDARD_ID = %d"), nId);
                m_pDB->ExecuteSQL(strSQL);
                LoadMasterData(0);
            }
        }
        else if (nTab == 1)
        {
            strSQL.Format(_T("DELETE FROM AUDITORS WHERE AUDITOR_ID = %d"), nId);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(1);
        }
        else if (nTab == 2)
        {
            strSQL.Format(_T("DELETE FROM ORGANIZATIONS WHERE ORG_ID = %d"), nId);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(2);
        }
        else if (nTab == 3)
        {
            strSQL.Format(_T("DELETE FROM POLICIES WHERE POLICY_ID = %d"), nId);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(3);
        }
        else if (nTab == 4)
        {
            strSQL.Format(_T("DELETE FROM AUDIT_LOGS WHERE LOG_ID = %d"), nId);
            m_pDB->ExecuteSQL(strSQL);
            LoadMasterData(4);
        }
        AfxMessageBox(_T("Запись удалена (DELETE)!"));
    }
    catch (CDBException* e)
    {
        if (e->m_strError.Find(_T("EX_LAST_ADMIN")) != -1)
            AfxMessageBox(_T("Сработал триггер безопасности БД: нельзя удалить единственного администратора (ADMIN)!"), MB_ICONSTOP);
        else
            AfxMessageBox(_T("Ошибка при удалении: ") + e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CDbManagerDlg::OnBtnLoadPhoto()
{
    int nAuditorId = GetSelectedMasterId();
    if (nAuditorId <= 0)
    {
        AfxMessageBox(_T("Сначала выберите сотрудника в таблице!"));
        return;
    }

    CFileDialog dlg(TRUE, _T("jpg"), NULL, OFN_FILEMUSTEXIST,
        _T("Изображения (*.jpg;*.jpeg;*.png;*.bmp)|*.jpg;*.jpeg;*.png;*.bmp||"), this);
    if (dlg.DoModal() != IDOK) return;

    CString path = dlg.GetPathName();
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) return;

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    std::vector<char> buffer(size);
    if (!file.read(buffer.data(), size)) return;

    CString hexStr = _T("x'");
    const TCHAR hexChars[] = _T("0123456789ABCDEF");
    for (std::streamsize i = 0; i < size; i++)
    {
        unsigned char b = static_cast<unsigned char>(buffer[i]);
        hexStr += hexChars[(b >> 4) & 0x0F];
        hexStr += hexChars[b & 0x0F];
    }
    hexStr += _T("'");

    CString strSQL;
    strSQL.Format(_T("UPDATE AUDITORS SET PHOTO = %s WHERE AUDITOR_ID = %d"), hexStr, nAuditorId);

    try
    {
        m_pDB->ExecuteSQL(strSQL);
        LoadMasterData(1);
        LoadAuditorPhotoFromDB(nAuditorId);
        AfxMessageBox(_T("Фотография успешно сохранена в поле BLOB базы данных!"));
    }
    catch (CDBException* e)
    {
        AfxMessageBox(e->m_strError, MB_ICONERROR);
        e->Delete();
    }
}

void CDbManagerDlg::OnBtnRefresh()
{
    LoadMasterData(m_TabTables.GetCurSel());
}
void CDbManagerDlg::OnBtnClose()
{
    EndDialog(IDOK);
}
