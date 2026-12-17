#pragma once
#include "afxcmn.h"
#include <afxdb.h>
#include <atlimage.h>
#include <vector>

class CkursovayaDlg : public CDialogEx
{
public:
    CkursovayaDlg(CWnd* pParent = nullptr);
    ~CkursovayaDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_KURSOVAYA_DIALOG };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    DECLARE_MESSAGE_MAP()

private:
    HICON m_hIcon;
    CDatabase m_db;
    CImage m_CurrentAuditorPhoto;
    CBrush m_RoleBrush;
    CBrush m_VerdictBrush;

    int m_nCurrentUserId;
    int m_nCurrentOrgId;
    CString m_strCurrentUserName;
    CString m_strCurrentUserRole;

    CEdit m_EditInput;
    CListBox m_ListResults;
    CListCtrl m_ListReportColored;
    CComboBox m_ComboStandard;

    CComboBox m_ComboPolicy;
    CStatic m_LblStandard;
    CStatic m_LblPolicy;
    CStatic m_LblUserRole;
    CStatic m_LblVerdictCard;
    CStatic m_PhotoBox;
    CButton m_BtnDbManager;
    CButton m_BtnStats;
    CButton m_BtnSwitchUser;

    std::vector<int> m_StandardIds;
    std::vector<int> m_PolicyIds;

    void AddReportRow(const CString& strStatus, const CString& strPoints, const CString& strDesc);
    void ClearResults();
    void SetVerdictCard(int nState, const CString& strText);
    void ConnectToDatabase();
    void LoadListsFromDB();
    void LoadAuditorPhoto(int nAuditorId);
    void CheckPolicyWithDB(int nStandardId, const CString& strStandardName, const CString& strPolicy);
    void UpdateMainLayout(int cx, int cy);
    void ApplyUserSession(int nUserId, int nOrgId, const CString& strName, const CString& strRole);

public:
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    afx_msg void OnCustomDrawReport(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnBnClickedButtonCheck();
    afx_msg void OnBnClickedButtonExit();
    afx_msg void OnBnClickedButtonClear();
    afx_msg void OnBnClickedButtonLoad();
    afx_msg void OnBnClickedUnload();
    afx_msg void OnBnClickedButtonDbManager();
    afx_msg void OnBnClickedButtonStats();
    afx_msg void OnCbnSelchangePolicy();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    afx_msg void OnBnClickedButtonSwitchUser();
};
