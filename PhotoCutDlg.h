#pragma once

#include "ImageProcessor.h"

class CPhotoCutDlg : public CDialogEx
{
public:
    CPhotoCutDlg(CWnd* pParent = nullptr);

    enum { IDD = IDD_PHOTOCUT_DIALOG };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

protected:
    HICON m_hIcon;

    virtual BOOL OnInitDialog();
    afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
    afx_msg void OnPaint();
    afx_msg HCURSOR OnQueryDragIcon();
    DECLARE_MESSAGE_MAP()

private:
    ImageProcessor m_imageProcessor;
    
    CSliderCtrl m_sliderGaussian;
    CSliderCtrl m_sliderMarker;
    CSliderCtrl m_sliderMerge;
    
    CEdit m_editGaussian;
    CEdit m_editMarker;
    CEdit m_editMerge;

    CStatic m_pictureOriginal;
    CStatic m_pictureGray;
    CStatic m_pictureGaussian;
    CStatic m_pictureGradient;
    CStatic m_pictureSegmented;
    CStatic m_pictureFinal;

    CBitmap m_bmpOriginal;
    CBitmap m_bmpGray;
    CBitmap m_bmpGaussian;
    CBitmap m_bmpGradient;
    CBitmap m_bmpSegmented;
    CBitmap m_bmpFinal;

    bool m_imageLoaded;
    bool m_isUpdatingUI;

    void UpdateParameterValues();
    void DisplayImage(const cv::Mat& image, CStatic& pictureControl, CBitmap& bitmap);
    void DisplayAllImages();
    void MatToBitmap(const cv::Mat& mat, CBitmap& bitmap);

public:
    afx_msg void OnBnClickedBtnLoad();
    afx_msg void OnBnClickedBtnProcess();
    afx_msg void OnBnClickedBtnSave();
    afx_msg void OnBnClickedBtnCompare();
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnEnChangeEditGaussian();
    afx_msg void OnEnChangeEditMarker();
    afx_msg void OnEnChangeEditMerge();
};
