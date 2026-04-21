#pragma once

class ImageProcessor
{
public:
    ImageProcessor();
    ~ImageProcessor();

    void SetGaussianKernelSize(int size) { m_gaussianKernelSize = size; }
    void SetMarkerThreshold(int threshold) { m_markerThreshold = threshold; }
    void SetMergeThreshold(double threshold) { m_mergeThreshold = threshold; }

    int GetGaussianKernelSize() const { return m_gaussianKernelSize; }
    int GetMarkerThreshold() const { return m_markerThreshold; }
    double GetMergeThreshold() const { return m_mergeThreshold; }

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

    void GaussianFilter();
    void ComputeGradient();
    void ExtractMarkers();
    void WatershedSegmentation();
    void MergeOverSegmentedRegions();
    void ColorizeSegmentation();
    cv::Mat CreateColoredMarkers(const cv::Mat& markers);
    double ComputeRegionSimilarity(int region1, int region2, const cv::Mat& markers, const cv::Mat& grayImage);
};
