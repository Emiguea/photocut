#pragma once

enum class SmoothingMethod
{
    Gaussian,
    Bilateral,
    AnisotropicDiffusion
};

class ImageProcessor
{
public:
    ImageProcessor();
    ~ImageProcessor();

    void SetGaussianKernelSize(int size) { m_gaussianKernelSize = size; }
    void SetMarkerThreshold(int threshold) { m_markerThreshold = threshold; }
    void SetMergeThreshold(double threshold) { m_mergeThreshold = threshold; }
    void SetSmoothingMethod(SmoothingMethod method) { m_smoothingMethod = method; }
    void SetBilateralDiameter(int d) { m_bilateralDiameter = d; }
    void SetBilateralSigmaColor(double sigma) { m_bilateralSigmaColor = sigma; }
    void SetBilateralSigmaSpace(double sigma) { m_bilateralSigmaSpace = sigma; }
    void SetAnisotropicDiffusionIterations(int iterations) { m_anisotropicDiffusionIterations = iterations; }
    void SetAnisotropicDiffusionKappa(double kappa) { m_anisotropicDiffusionKappa = kappa; }
    void SetAnisotropicDiffusionGamma(double gamma) { m_anisotropicDiffusionGamma = gamma; }

    int GetGaussianKernelSize() const { return m_gaussianKernelSize; }
    int GetMarkerThreshold() const { return m_markerThreshold; }
    double GetMergeThreshold() const { return m_mergeThreshold; }
    SmoothingMethod GetSmoothingMethod() const { return m_smoothingMethod; }
    int GetBilateralDiameter() const { return m_bilateralDiameter; }
    double GetBilateralSigmaColor() const { return m_bilateralSigmaColor; }
    double GetBilateralSigmaSpace() const { return m_bilateralSigmaSpace; }
    int GetAnisotropicDiffusionIterations() const { return m_anisotropicDiffusionIterations; }
    double GetAnisotropicDiffusionKappa() const { return m_anisotropicDiffusionKappa; }
    double GetAnisotropicDiffusionGamma() const { return m_anisotropicDiffusionGamma; }

    bool LoadImage(const CString& filePath);
    void ProcessImage();
    bool SaveResult(const CString& filePath);

    cv::Mat GetOriginalImage() const { return m_originalImage; }
    cv::Mat GetGrayImage() const { return m_grayImage; }
    cv::Mat GetGaussianImage() const { return m_gaussianImage; }
    cv::Mat GetGradientImage() const { return m_gradientImage; }
    cv::Mat GetSegmentedImage() const { return m_segmentedImage; }
    cv::Mat GetFinalImage() const { return m_finalImage; }
    cv::Mat GetMarkersImage() const { return m_markersImage; }

private:
    cv::Mat m_originalImage;
    cv::Mat m_grayImage;
    cv::Mat m_gaussianImage;
    cv::Mat m_gradientImage;
    cv::Mat m_segmentedImage;
    cv::Mat m_finalImage;
    cv::Mat m_markersImage;
    cv::Mat m_markers;

    int m_gaussianKernelSize;
    int m_markerThreshold;
    double m_mergeThreshold;
    SmoothingMethod m_smoothingMethod;
    int m_bilateralDiameter;
    double m_bilateralSigmaColor;
    double m_bilateralSigmaSpace;
    int m_anisotropicDiffusionIterations;
    double m_anisotropicDiffusionKappa;
    double m_anisotropicDiffusionGamma;

    void GaussianFilter();
    void BilateralFilter();
    void AnisotropicDiffusionFilter();
    void ComputeGradient();
    void ExtractMarkers();
    void WatershedSegmentation();
    void MergeOverSegmentedRegions();
    void ColorizeSegmentation();
    cv::Mat CreateColoredMarkers(const cv::Mat& markers);
};
