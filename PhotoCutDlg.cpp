#include "pch.h"
#include "PhotoCut.h"
#include "PhotoCutDlg.h"
#include "afxdialogex.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

class CAboutDlg : public CDialogEx
{
public:
    CAboutDlg();

    enum { IDD = IDD_ABOUTBOX };

protected:
    virtual void DoDataExchange(CDataExchange* pDX);

protected:
    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()

CPhotoCutDlg::CPhotoCutDlg(CWnd* pParent)
    : CDialogEx(IDD_PHOTOCUT_DIALOG, pParent)
    , m_imageLoaded(false)
    , m_isUpdatingUI(false)
{
    m_hIcon = AfxGetApp()->LoadStandardIcon(IDI_WINLOGO);
}

void CPhotoCutDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_SLIDER_GAUSSIAN, m_sliderGaussian);
    DDX_Control(pDX, IDC_SLIDER_MARKER, m_sliderMarker);
    DDX_Control(pDX, IDC_SLIDER_MERGE, m_sliderMerge);
    DDX_Control(pDX, IDC_EDIT_GAUSSIAN, m_editGaussian);
    DDX_Control(pDX, IDC_EDIT_MARKER, m_editMarker);
    DDX_Control(pDX, IDC_EDIT_MERGE, m_editMerge);
    DDX_Control(pDX, IDC_PICTURE_ORIGINAL, m_pictureOriginal);
    DDX_Control(pDX, IDC_PICTURE_GRAY, m_pictureGray);
    DDX_Control(pDX, IDC_PICTURE_GAUSSIAN, m_pictureGaussian);
    DDX_Control(pDX, IDC_PICTURE_GRADIENT, m_pictureGradient);
    DDX_Control(pDX, IDC_PICTURE_SEGMENTED, m_pictureSegmented);
    DDX_Control(pDX, IDC_PICTURE_FINAL, m_pictureFinal);
}

BEGIN_MESSAGE_MAP(CPhotoCutDlg, CDialogEx)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_BN_CLICKED(IDC_BTN_LOAD, &CPhotoCutDlg::OnBnClickedBtnLoad)
    ON_BN_CLICKED(IDC_BTN_PROCESS, &CPhotoCutDlg::OnBnClickedBtnProcess)
    ON_BN_CLICKED(IDC_BTN_SAVE, &CPhotoCutDlg::OnBnClickedBtnSave)
    ON_BN_CLICKED(IDC_BTN_COMPARE, &CPhotoCutDlg::OnBnClickedBtnCompare)
    ON_WM_HSCROLL()
    ON_EN_CHANGE(IDC_EDIT_GAUSSIAN, &CPhotoCutDlg::OnEnChangeEditGaussian)
    ON_EN_CHANGE(IDC_EDIT_MARKER, &CPhotoCutDlg::OnEnChangeEditMarker)
    ON_EN_CHANGE(IDC_EDIT_MERGE, &CPhotoCutDlg::OnEnChangeEditMerge)
END_MESSAGE_MAP()

BOOL CPhotoCutDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
    ASSERT(IDM_ABOUTBOX < 0xF000);

    CMenu* pSysMenu = GetSystemMenu(FALSE);
    if (pSysMenu != nullptr)
    {
        BOOL bNameValid;
        CString strAboutMenu;
        bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
        ASSERT(bNameValid);
        if (!strAboutMenu.IsEmpty())
        {
            pSysMenu->AppendMenu(MF_SEPARATOR);
            pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
        }
    }

    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    m_sliderGaussian.SetRange(1, 31, TRUE);
    m_sliderGaussian.SetPos(m_imageProcessor.GetGaussianKernelSize());
    m_sliderGaussian.SetTicFreq(2);
    
    m_sliderMarker.SetRange(10, 200, TRUE);
    m_sliderMarker.SetPos(m_imageProcessor.GetMarkerThreshold());
    m_sliderMarker.SetTicFreq(10);
    
    m_sliderMerge.SetRange(5, 100, TRUE);
    m_sliderMerge.SetPos((int)m_imageProcessor.GetMergeThreshold());
    m_sliderMerge.SetTicFreq(5);

    UpdateParameterValues();

    return TRUE;
}

void CPhotoCutDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX)
    {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    }
    else
    {
        CDialogEx::OnSysCommand(nID, lParam);
    }
}

void CPhotoCutDlg::OnPaint()
{
    if (IsIconic())
    {
        CPaintDC dc(this);

        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;

        dc.DrawIcon(x, y, m_hIcon);
    }
    else
    {
        CDialogEx::OnPaint();
    }
}

HCURSOR CPhotoCutDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

void CPhotoCutDlg::UpdateParameterValues()
{
    CString str;
    
    str.Format(_T("%d"), m_imageProcessor.GetGaussianKernelSize());
    m_editGaussian.SetWindowText(str);
    
    str.Format(_T("%d"), m_imageProcessor.GetMarkerThreshold());
    m_editMarker.SetWindowText(str);
    
    str.Format(_T("%.1f"), m_imageProcessor.GetMergeThreshold());
    m_editMerge.SetWindowText(str);
}

void CPhotoCutDlg::OnBnClickedBtnLoad()
{
    CFileDialog dlg(TRUE, NULL, NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
        _T("图像文件 (*.jpg;*.jpeg;*.png;*.bmp;*.tif)|*.jpg;*.jpeg;*.png;*.bmp;*.tif|所有文件 (*.*)|*.*||"));
    
    if (dlg.DoModal() == IDOK)
    {
        CString filePath = dlg.GetPathName();
        
        if (m_imageProcessor.LoadImage(filePath))
        {
            m_imageLoaded = true;
            DisplayAllImages();
        }
        else
        {
            AfxMessageBox(_T("无法加载图像，请检查文件格式是否正确。"), MB_ICONERROR);
        }
    }
}

void CPhotoCutDlg::OnBnClickedBtnProcess()
{
    if (!m_imageLoaded)
    {
        AfxMessageBox(_T("请先加载图像。"), MB_ICONWARNING);
        return;
    }
    
    m_imageProcessor.ProcessImage();
    DisplayAllImages();
}

void CPhotoCutDlg::OnBnClickedBtnSave()
{
    if (!m_imageLoaded)
    {
        AfxMessageBox(_T("请先加载并处理图像。"), MB_ICONWARNING);
        return;
    }
    
    CFileDialog dlg(FALSE, _T("png"), NULL, OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT,
        _T("PNG文件 (*.png)|*.png|JPEG文件 (*.jpg)|*.jpg|BMP文件 (*.bmp)|*.bmp|所有文件 (*.*)|*.*||"));
    
    if (dlg.DoModal() == IDOK)
    {
        CString filePath = dlg.GetPathName();
        
        if (m_imageProcessor.SaveResult(filePath))
        {
            AfxMessageBox(_T("图像保存成功！"), MB_ICONINFORMATION);
        }
        else
        {
            AfxMessageBox(_T("保存失败，请检查路径是否正确。"), MB_ICONERROR);
        }
    }
}

void CPhotoCutDlg::OnBnClickedBtnCompare()
{
    if (!m_imageLoaded)
    {
        AfxMessageBox(_T("请先加载并处理图像。"), MB_ICONWARNING);
        return;
    }
    
    cv::Mat original = m_imageProcessor.GetOriginalImage();
    cv::Mat finalImage = m_imageProcessor.GetFinalImage();
    
    if (original.empty() || finalImage.empty())
    {
        AfxMessageBox(_T("没有可对比的图像。"), MB_ICONWARNING);
        return;
    }
    
    cv::Mat comparison;
    cv::hconcat(original, finalImage, comparison);
    
    cv::namedWindow("原图 vs 分割结果", cv::WINDOW_NORMAL);
    cv::imshow("原图 vs 分割结果", comparison);
    cv::waitKey(0);
    cv::destroyWindow("原图 vs 分割结果");
}

void CPhotoCutDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar)
{
    if (m_isUpdatingUI)
    {
        CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
        return;
    }
    
    m_isUpdatingUI = true;
    
    CSliderCtrl* pSlider = (CSliderCtrl*)pScrollBar;
    
    if (pSlider == &m_sliderGaussian)
    {
        int value = m_sliderGaussian.GetPos();
        if (value % 2 == 0)
        {
            value++;
            m_sliderGaussian.SetPos(value);
        }
        m_imageProcessor.SetGaussianKernelSize(value);
    }
    else if (pSlider == &m_sliderMarker)
    {
        m_imageProcessor.SetMarkerThreshold(m_sliderMarker.GetPos());
    }
    else if (pSlider == &m_sliderMerge)
    {
        m_imageProcessor.SetMergeThreshold((double)m_sliderMerge.GetPos());
    }
    
    UpdateParameterValues();
    
    m_isUpdatingUI = false;
    
    CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CPhotoCutDlg::OnEnChangeEditGaussian()
{
    if (m_isUpdatingUI)
    {
        return;
    }
    
    CString str;
    m_editGaussian.GetWindowText(str);
    int value = _ttoi(str);
    
    if (value >= 1 && value <= 31)
    {
        if (value % 2 == 0)
        {
            value++;
        }
        
        m_isUpdatingUI = true;
        m_imageProcessor.SetGaussianKernelSize(value);
        m_sliderGaussian.SetPos(value);
        m_isUpdatingUI = false;
    }
}

void CPhotoCutDlg::OnEnChangeEditMarker()
{
    if (m_isUpdatingUI)
    {
        return;
    }
    
    CString str;
    m_editMarker.GetWindowText(str);
    int value = _ttoi(str);
    
    if (value >= 10 && value <= 200)
    {
        m_isUpdatingUI = true;
        m_imageProcessor.SetMarkerThreshold(value);
        m_sliderMarker.SetPos(value);
        m_isUpdatingUI = false;
    }
}

void CPhotoCutDlg::OnEnChangeEditMerge()
{
    if (m_isUpdatingUI)
    {
        return;
    }
    
    CString str;
    m_editMerge.GetWindowText(str);
    double value = _ttof(str);
    
    if (value >= 5.0 && value <= 100.0)
    {
        m_isUpdatingUI = true;
        m_imageProcessor.SetMergeThreshold(value);
        m_sliderMerge.SetPos((int)value);
        m_isUpdatingUI = false;
    }
}

void CPhotoCutDlg::DisplayAllImages()
{
    cv::Mat original = m_imageProcessor.GetOriginalImage();
    cv::Mat gray = m_imageProcessor.GetGrayImage();
    cv::Mat gaussian = m_imageProcessor.GetGaussianImage();
    cv::Mat gradient = m_imageProcessor.GetGradientImage();
    cv::Mat segmented = m_imageProcessor.GetSegmentedImage();
    cv::Mat finalImage = m_imageProcessor.GetFinalImage();
    
    if (!original.empty())
    {
        DisplayImage(original, m_pictureOriginal, m_bmpOriginal);
    }
    
    if (!gray.empty())
    {
        cv::Mat grayDisplay;
        cv::cvtColor(gray, grayDisplay, cv::COLOR_GRAY2BGR);
        DisplayImage(grayDisplay, m_pictureGray, m_bmpGray);
    }
    
    if (!gaussian.empty())
    {
        cv::Mat gaussianDisplay;
        cv::cvtColor(gaussian, gaussianDisplay, cv::COLOR_GRAY2BGR);
        DisplayImage(gaussianDisplay, m_pictureGaussian, m_bmpGaussian);
    }
    
    if (!gradient.empty())
    {
        cv::Mat gradientDisplay;
        cv::cvtColor(gradient, gradientDisplay, cv::COLOR_GRAY2BGR);
        DisplayImage(gradientDisplay, m_pictureGradient, m_bmpGradient);
    }
    
    if (!segmented.empty())
    {
        DisplayImage(segmented, m_pictureSegmented, m_bmpSegmented);
    }
    
    if (!finalImage.empty())
    {
        DisplayImage(finalImage, m_pictureFinal, m_bmpFinal);
    }
}

void CPhotoCutDlg::DisplayImage(const cv::Mat& image, CStatic& pictureControl, CBitmap& bitmap)
{
    if (image.empty())
    {
        return;
    }
    
    MatToBitmap(image, bitmap);
    
    pictureControl.ModifyStyle(0xF, SS_BITMAP | SS_CENTERIMAGE);
    pictureControl.SetBitmap(bitmap);
}

void CPhotoCutDlg::MatToBitmap(const cv::Mat& mat, CBitmap& bitmap)
{
    if (mat.empty())
    {
        return;
    }
    
    if (bitmap.m_hObject != NULL)
    {
        bitmap.DeleteObject();
    }
    
    cv::Mat displayMat;
    CRect rect;
    
    CStatic* pTemp = (CStatic*)GetDlgItem(IDC_PICTURE_ORIGINAL);
    pTemp->GetClientRect(&rect);
    
    int width = rect.Width();
    int height = rect.Height();
    
    if (width <= 0 || height <= 0)
    {
        width = 300;
        height = 200;
    }
    
    cv::Mat resized;
    double scaleX = (double)width / mat.cols;
    double scaleY = (double)height / mat.rows;
    double scale = min(scaleX, scaleY);
    
    cv::resize(mat, resized, cv::Size(), scale, scale, cv::INTER_AREA);
    
    cv::cvtColor(resized, displayMat, cv::COLOR_BGR2RGB);
    
    BITMAPINFOHEADER bi = { 0 };
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = displayMat.cols;
    bi.biHeight = -displayMat.rows;
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    bi.biCompression = BI_RGB;
    
    CDC* pDC = GetDC();
    bitmap.CreateCompatibleBitmap(pDC, displayMat.cols, displayMat.rows);
    
    SetDIBits(pDC->m_hDC, (HBITMAP)bitmap, 0, displayMat.rows,
        displayMat.data, (BITMAPINFO*)&bi, DIB_RGB_COLORS);
    
    ReleaseDC(pDC);
}
