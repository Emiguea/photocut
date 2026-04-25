#include "pch.h"
#include "ImageProcessor.h"
#include <algorithm>
#include <set>

ImageProcessor::ImageProcessor()
    : m_gaussianKernelSize(5)
    , m_markerThreshold(50)
    , m_mergeThreshold(20.0)
    , m_smoothingMethod(SmoothingMethod::Gaussian)
    , m_bilateralDiameter(9)
    , m_bilateralSigmaColor(75.0)
    , m_bilateralSigmaSpace(75.0)
    , m_anisotropicDiffusionIterations(20)
    , m_anisotropicDiffusionKappa(30.0)
    , m_anisotropicDiffusionGamma(0.25)
{
}

ImageProcessor::~ImageProcessor()
{
}

bool ImageProcessor::LoadImage(const CString& filePath)
{
    std::string strFilePath = CT2A(filePath);
    m_originalImage = cv::imread(strFilePath);
    
    if (m_originalImage.empty())
    {
        return false;
    }

    cv::cvtColor(m_originalImage, m_grayImage, cv::COLOR_BGR2GRAY);
    return true;
}

void ImageProcessor::ProcessImage()
{
    if (m_grayImage.empty())
    {
        return;
    }

    switch (m_smoothingMethod)
    {
        case SmoothingMethod::Gaussian:
            GaussianFilter();
            break;
        case SmoothingMethod::Bilateral:
            BilateralFilter();
            break;
        case SmoothingMethod::AnisotropicDiffusion:
            AnisotropicDiffusionFilter();
            break;
        default:
            GaussianFilter();
            break;
    }
    ComputeGradient();
    ExtractMarkers();
    WatershedSegmentation();
    MergeOverSegmentedRegions();
    ColorizeSegmentation();
}

void ImageProcessor::GaussianFilter()
{
    int kernelSize = m_gaussianKernelSize;
    if (kernelSize % 2 == 0)
    {
        kernelSize++;
    }
    
    cv::GaussianBlur(m_grayImage, m_gaussianImage, cv::Size(kernelSize, kernelSize), 0, 0);
}

void ImageProcessor::BilateralFilter()
{
    cv::bilateralFilter(m_grayImage, m_gaussianImage, m_bilateralDiameter, m_bilateralSigmaColor, m_bilateralSigmaSpace);
}

void ImageProcessor::AnisotropicDiffusionFilter()
{
    cv::Mat grayFloat;
    m_grayImage.convertTo(grayFloat, CV_32F);
    
    int rows = grayFloat.rows;
    int cols = grayFloat.cols;
    
    cv::Mat paddedImage;
    cv::copyMakeBorder(grayFloat, paddedImage, 1, 1, 1, 1, cv::BORDER_REFLECT);
    
    cv::Mat current(rows, cols, CV_32F);
    cv::Mat next(rows, cols, CV_32F);
    
    grayFloat.copyTo(current);
    
    const float kappa = static_cast<float>(m_anisotropicDiffusionKappa);
    const float kappa2 = kappa * kappa;
    const float gamma = std::min(static_cast<float>(m_anisotropicDiffusionGamma), 0.25f);
    const int iterations = m_anisotropicDiffusionIterations;
    
    const int lutSize = 512;
    std::vector<float> diffusionLUT(lutSize);
    
    for (int i = 0; i < lutSize; i++)
    {
        float grad = static_cast<float>(i);
        diffusionLUT[i] = std::exp(-(grad * grad) / kappa2);
    }
    
    const float minValue = 0.0f;
    const float maxValue = 255.0f;
    
    for (int iter = 0; iter < iterations; iter++)
    {
        float* nextRow = next.ptr<float>(0);
        
        for (int i = 0; i < rows; i++)
        {
            const float* paddedPrevRow = paddedImage.ptr<float>(i);
            const float* paddedCurrRow = paddedImage.ptr<float>(i + 1);
            const float* paddedNextRow = paddedImage.ptr<float>(i + 2);
            
            for (int j = 0; j < cols; j++)
            {
                float center = paddedCurrRow[j + 1];
                
                float north = paddedPrevRow[j + 1];
                float south = paddedNextRow[j + 1];
                float east = paddedCurrRow[j + 2];
                float west = paddedCurrRow[j];
                
                float gradN = north - center;
                float gradS = south - center;
                float gradE = east - center;
                float gradW = west - center;
                
                int gN = static_cast<int>(std::abs(gradN));
                int gS = static_cast<int>(std::abs(gradS));
                int gE = static_cast<int>(std::abs(gradE));
                int gW = static_cast<int>(std::abs(gradW));
                
                gN = std::min(gN, lutSize - 1);
                gS = std::min(gS, lutSize - 1);
                gE = std::min(gE, lutSize - 1);
                gW = std::min(gW, lutSize - 1);
                
                float cN = diffusionLUT[gN];
                float cS = diffusionLUT[gS];
                float cE = diffusionLUT[gE];
                float cW = diffusionLUT[gW];
                
                float delta = gamma * (
                    cN * gradN +
                    cS * gradS +
                    cE * gradE +
                    cW * gradW
                );
                
                float newValue = center + delta;
                nextRow[j] = std::max(minValue, std::min(maxValue, newValue));
            }
            
            nextRow += cols;
        }
        
        std::swap(current, next);
        
        cv::copyMakeBorder(current, paddedImage, 1, 1, 1, 1, cv::BORDER_REFLECT);
    }
    
    current.convertTo(m_gaussianImage, CV_8U);
}

void ImageProcessor::ComputeGradient()
{
    cv::Mat gradX, gradY;
    cv::Sobel(m_gaussianImage, gradX, CV_32F, 1, 0, 3);
    cv::Sobel(m_gaussianImage, gradY, CV_32F, 0, 1, 3);
    
    cv::magnitude(gradX, gradY, m_gradientImage);
    cv::normalize(m_gradientImage, m_gradientImage, 0, 255, cv::NORM_MINMAX, CV_8U);
}

void ImageProcessor::ExtractMarkers()
{
    cv::Mat binary;
    cv::threshold(m_gradientImage, binary, m_markerThreshold, 255, cv::THRESH_BINARY);
    
    cv::Mat distTransform;
    cv::distanceTransform(binary, distTransform, cv::DIST_L2, 3);
    cv::normalize(distTransform, distTransform, 0, 1.0, cv::NORM_MINMAX);
    
    cv::Mat sureForeground;
    cv::threshold(distTransform, sureForeground, 0.4, 1.0, cv::THRESH_BINARY);
    sureForeground.convertTo(sureForeground, CV_8U);
    
    cv::Mat unknown;
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::dilate(binary, unknown, kernel);
    unknown = unknown - sureForeground * 255;
    
    cv::Mat markers;
    cv::connectedComponents(sureForeground, markers);
    markers = markers + 1;
    
    markers.setTo(0, unknown == 255);
    
    m_markers = markers.clone();
    
    m_markersImage = CreateColoredMarkers(markers);
}

void ImageProcessor::WatershedSegmentation()
{
    if (m_markers.empty())
    {
        return;
    }
    
    cv::Mat markers32S;
    m_markers.convertTo(markers32S, CV_32S);
    
    cv::watershed(m_originalImage, markers32S);
    
    m_markers = markers32S.clone();
    m_segmentedImage = CreateColoredMarkers(markers32S);
}

struct RegionStats
{
    double sumGray;
    int pixelCount;
    
    RegionStats() : sumGray(0.0), pixelCount(0) {}
};

void ImageProcessor::MergeOverSegmentedRegions()
{
    if (m_markers.empty() || m_markers.type() != CV_32S)
    {
        return;
    }
    
    cv::Mat markers = m_markers.clone();
    int rows = markers.rows;
    int cols = markers.cols;
    
    int maxLabel = 0;
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            int label = markers.at<int>(i, j);
            if (label > maxLabel)
            {
                maxLabel = label;
            }
        }
    }
    
    if (maxLabel <= 1)
    {
        return;
    }
    
    std::vector<RegionStats> regionStats(maxLabel + 1);
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            int label = markers.at<int>(i, j);
            if (label > 0)
            {
                uchar grayValue = m_grayImage.at<uchar>(i, j);
                regionStats[label].sumGray += grayValue;
                regionStats[label].pixelCount++;
            }
        }
    }
    
    std::set<std::pair<int, int>> adjacentRegions;
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            int label = markers.at<int>(i, j);
            if (label <= 0) continue;
            
            if (j + 1 < cols)
            {
                int rightNeighbor = markers.at<int>(i, j + 1);
                if (rightNeighbor > 0 && rightNeighbor != label)
                {
                    int a = std::min(label, rightNeighbor);
                    int b = std::max(label, rightNeighbor);
                    adjacentRegions.insert({a, b});
                }
            }
            
            if (i + 1 < rows)
            {
                int downNeighbor = markers.at<int>(i + 1, j);
                if (downNeighbor > 0 && downNeighbor != label)
                {
                    int a = std::min(label, downNeighbor);
                    int b = std::max(label, downNeighbor);
                    adjacentRegions.insert({a, b});
                }
            }
        }
    }
    
    std::vector<int> parent(maxLabel + 1);
    for (int i = 0; i <= maxLabel; i++)
    {
        parent[i] = i;
    }
    
    auto find = [&](int x)
    {
        while (parent[x] != x)
        {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    };
    
    auto unite = [&](int x, int y)
    {
        x = find(x);
        y = find(y);
        if (x != y)
        {
            if (x > y) std::swap(x, y);
            parent[y] = x;
            
            if (x < (int)regionStats.size() && y < (int)regionStats.size())
            {
                regionStats[x].sumGray += regionStats[y].sumGray;
                regionStats[x].pixelCount += regionStats[y].pixelCount;
            }
        }
    };
    
    for (const auto& pair : adjacentRegions)
    {
        int region1 = find(pair.first);
        int region2 = find(pair.second);
        
        if (region1 == region2) continue;
        
        if (region1 >= (int)regionStats.size() || region2 >= (int)regionStats.size())
        {
            continue;
        }
        
        const RegionStats& stats1 = regionStats[region1];
        const RegionStats& stats2 = regionStats[region2];
        
        if (stats1.pixelCount == 0 || stats2.pixelCount == 0)
        {
            continue;
        }
        
        double mean1 = stats1.sumGray / stats1.pixelCount;
        double mean2 = stats2.sumGray / stats2.pixelCount;
        double similarity = std::abs(mean1 - mean2);
        
        if (similarity < m_mergeThreshold)
        {
            unite(region1, region2);
        }
    }
    
    cv::Mat mergedMarkers = markers.clone();
    for (int i = 0; i < markers.rows; i++)
    {
        for (int j = 0; j < markers.cols; j++)
        {
            int label = markers.at<int>(i, j);
            if (label > 0 && label <= maxLabel)
            {
                mergedMarkers.at<int>(i, j) = find(label);
            }
        }
    }
    
    m_markers = mergedMarkers.clone();
}

void ImageProcessor::ColorizeSegmentation()
{
    if (m_markers.empty())
    {
        return;
    }
    
    m_finalImage = CreateColoredMarkers(m_markers);
    
    cv::Mat overlay;
    cv::addWeighted(m_originalImage, 0.5, m_finalImage, 0.5, 0, overlay);
    m_finalImage = overlay.clone();
}

cv::Mat ImageProcessor::CreateColoredMarkers(const cv::Mat& markers)
{
    cv::Mat markers8U;
    markers.convertTo(markers8U, CV_8U);
    
    std::vector<cv::Vec3b> colors;
    colors.push_back(cv::Vec3b(0, 0, 0));
    
    for (int i = 1; i < 256; i++)
    {
        int b = cv::theRNG().uniform(0, 256);
        int g = cv::theRNG().uniform(0, 256);
        int r = cv::theRNG().uniform(0, 256);
        colors.push_back(cv::Vec3b((uchar)b, (uchar)g, (uchar)r));
    }
    
    cv::Mat dst(markers.size(), CV_8UC3);
    
    for (int i = 0; i < markers.rows; i++)
    {
        for (int j = 0; j < markers.cols; j++)
        {
            int index = markers8U.at<uchar>(i, j);
            if (index < (int)colors.size())
            {
                dst.at<cv::Vec3b>(i, j) = colors[index];
            }
            else
            {
                dst.at<cv::Vec3b>(i, j) = cv::Vec3b(255, 255, 255);
            }
        }
    }
    
    cv::Mat contours;
    cv::Canny(markers8U, contours, 1, 255);
    dst.setTo(cv::Scalar(255, 255, 255), contours);
    
    return dst;
}

bool ImageProcessor::SaveResult(const CString& filePath)
{
    if (m_finalImage.empty())
    {
        return false;
    }
    
    std::string strFilePath = CT2A(filePath);
    return cv::imwrite(strFilePath, m_finalImage);
}
