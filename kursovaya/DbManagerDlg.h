#pragma once
#include <afxdb.h>
#include <atlimage.h>
#include <vector>

class CDbManagerDlg : public CDialogEx
{
public:
    CDbManagerDlg(CDatabase* pDB, const CString& strRole, int nOrgId, CWnd* pParent = nullptr);
    virtual ~CDbManagerDlg();

protected:
    virtual BOOL OnInitDialog();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnPaint();
    afx_msg void OnTabChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnMasterItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDetailItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnCustomDrawMaster(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnCustomDrawDetail(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnBtnAdd();
    afx_msg void OnBtnUpdate();
    afx_msg void OnBtnDelete();
    afx_msg void OnBtnLoadPhoto();
    afx_msg void OnBtnRefresh();
    afx_msg void OnBtnClose();

    DECLARE_MESSAGE_MAP()

private:
    CDatabase* m_pDB;
    CString m_strRole;
    int m_nOrgId;
    CTabCtrl m_TabTables;
    CListCtrl m_ListMaster;
    CListCtrl m_ListDetail;
    CStatic m_StaticDetailLabel;
    CStatic m_StaticPhotoFrame;
    CStatic m_StaticRoleBanner;
    CImage m_AuditorPhoto;

    CStatic m_LblField[7];
    CEdit m_EditField[7];

    CButton m_BtnAdd;
    CButton m_BtnUpdate;
    CButton m_BtnDelete;
    CButton m_BtnLoadPhoto;
    CButton m_BtnRefresh;
    CButton m_BtnClose;

    void SetupControls();
    void UpdateLayout(int cx, int cy);
    void SwitchTab(int nTab);
    void LoadMasterData(int nTab);
    void LoadDetailRules(int nStandardId);
    void LoadAuditorPhotoFromDB(int nAuditorId);
    int GetSelectedMasterId();
    int GetSelectedDetailId();
    CString EscapeSQL(const CString& str);
};
