#pragma once
#include <afxdb.h>

class CLoginDlg : public CDialogEx
{
public:
    CLoginDlg(CDatabase* pDB, CWnd* pParent = nullptr);

    int m_nLoggedAuditorId;
    int m_nLoggedOrgId;
    CString m_strLoggedName;
    CString m_strLoggedRole;

protected:
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    afx_msg void OnBnClickedLogin();
    afx_msg void OnBnClickedCancel();

    DECLARE_MESSAGE_MAP()

private:
    CDatabase* m_pDB;
    CStatic m_LblTitle;
    CStatic m_LblLogin;
    CStatic m_LblPass;
    CEdit m_EditLogin;
    CEdit m_EditPass;
    CButton m_BtnLogin;
    CButton m_BtnExit;
};
