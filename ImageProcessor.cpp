#include "pch.h"
#include "ImageProcessor.h"
#include <algorithm>
#include <set>

ImageProcessor::ImageProcessor()
    : m_gaussianKernelSize(5)
    , m_markerThreshold(50)
    , m_mergeThreshold(20.0)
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

    GaussianFilter();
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

void ImageProcessor::MergeOverSegmentedRegions()
{
    if (m_markers.empty() || m_markers.type() != CV_32S)
    {
        return;
    }
    
    cv::Mat markers = m_markers.clone();
    int maxLabel = 0;
    
    for (int i = 0; i < markers.rows; i++)
    {
        for (int j = 0; j < markers.cols; j++)
        {
            int label = markers.at<int>(i, j);
            if (label > maxLabel)
            {
                maxLabel = label;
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
            parent[std::max(x, y)] = std::min(x, y);
        }
    };
    
    std::set<std::pair<int, int>> adjacentRegions;
    
    for (int i = 1; i < markers.rows - 1; i++)
    {
        for (int j = 1; j < markers.cols - 1; j++)
        {
            int current = markers.at<int>(i, j);
            if (current <= 0) continue;
            
            int neighbors[4] = 
            {
                markers.at<int>(i-1, j),
                markers.at<int>(i+1, j),
                markers.at<int>(i, j-1),
                markers.at<int>(i, j+1)
            };
            
            for (int k = 0; k < 4; k++)
            {
                int neighbor = neighbors[k];
                if (neighbor > 0 && neighbor != current)
                {
                    int a = std::min(current, neighbor);
                    int b = std::max(current, neighbor);
                    adjacentRegions.insert({a, b});
                }
            }
        }
    }
    
    for (const auto& pair : adjacentRegions)
    {
        int region1 = find(pair.first);
        int region2 = find(pair.second);
        
        if (region1 == region2) continue;
        
        double similarity = ComputeRegionSimilarity(region1, region2, markers, m_grayImage);
        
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
            if (label > 0)
            {
                mergedMarkers.at<int>(i, j) = find(label);
            }
        }
    }
    
    m_markers = mergedMarkers.clone();
}

double ImageProcessor::ComputeRegionSimilarity(int region1, int region2, const cv::Mat& markers, const cv::Mat& grayImage)
{
    double mean1 = 0.0, mean2 = 0.0;
    int count1 = 0, count2 = 0;
    
    for (int i = 0; i < markers.rows; i++)
    {
        for (int j = 0; j < markers.cols; j++)
        {
            int label = markers.at<int>(i, j);
            if (label == region1)
            {
                mean1 += grayImage.at<uchar>(i, j);
                count1++;
            }
            else if (label == region2)
            {
                mean2 += grayImage.at<uchar>(i, j);
                count2++;
            }
        }
    }
    
    if (count1 == 0 || count2 == 0)
    {
        return 255.0;
    }
    
    mean1 /= count1;
    mean2 /= count2;
    
    return std::abs(mean1 - mean2);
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
