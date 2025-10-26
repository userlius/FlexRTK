/*****************************************************************
* @file:      resultstatistics.cpp
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#include "resultstatistics.h"
#include <cmath>

ResultStatistics::ResultStatistics()
{
    reset();
}

void ResultStatistics::reset()
{
    m_totalPoints = 0;
    m_qualityPoints.clear();
    m_sumHeight = 0.0;
    m_sumHeightSquared = 0.0;
    m_sumSpeed = 0.0;
    m_maxSpeed = 0.0;
    m_sumVerticalSpeed = 0.0;
    m_maxVerticalSpeed = 0.0;
    m_maxVerticalAccel = 0.0;
    m_prevVerticalSpeed = 0.0;
    m_firstPoint = true;
    m_satelliteDistribution.clear();
}

void ResultStatistics::addResult(double lat, double lon, double height, double vEast, double vNorth, double vUp, int quality, int satellites)
{
    m_totalPoints++;
    
    m_qualityPoints[quality]++;
    
    m_sumHeight += height;
    m_sumHeightSquared += height * height;
    
    double speed = std::sqrt(vEast*vEast + vNorth*vNorth + vUp*vUp);
    m_sumSpeed += speed;
    m_maxSpeed = std::max(m_maxSpeed, speed);
    
    m_sumVerticalSpeed += vUp;
    m_maxVerticalSpeed = std::max(m_maxVerticalSpeed, std::abs(vUp));
    
    if (!m_firstPoint) {
        double verticalAccel = std::abs(vUp - m_prevVerticalSpeed);
        m_maxVerticalAccel = std::max(m_maxVerticalAccel, verticalAccel);
    } else {
        m_firstPoint = false;
    }
    m_prevVerticalSpeed = vUp;
    
    m_satelliteDistribution[satellites]++;
}

int ResultStatistics::getTotalPoints() const
{
    return m_totalPoints;
}

int ResultStatistics::getPointsByQuality(int quality) const
{
    return m_qualityPoints.value(quality, 0);
}

double ResultStatistics::getMeanHeight() const
{
    if (m_totalPoints == 0) return 0.0;
    return m_sumHeight / m_totalPoints;
}

double ResultStatistics::getStdDevHeight() const
{
    if (m_totalPoints <= 1) return 0.0;
    double mean = getMeanHeight();
    double variance = (m_sumHeightSquared / m_totalPoints) - (mean * mean);
    return std::sqrt(variance);
}

double ResultStatistics::getMeanSpeed() const
{
    if (m_totalPoints == 0) return 0.0;
    return m_sumSpeed / m_totalPoints;
}

double ResultStatistics::getMaxSpeed() const
{
    return m_maxSpeed;
}

double ResultStatistics::getVerticalSpeed() const
{
    if (m_totalPoints == 0) return 0.0;
    return m_sumVerticalSpeed / m_totalPoints;
}

QMap<int, int> ResultStatistics::getQualityDistribution() const
{
    return m_qualityPoints;
}

QMap<int, int> ResultStatistics::getSatelliteDistribution() const
{
    return m_satelliteDistribution;
}

MotionState ResultStatistics::getMotionState() const
{
    if (m_totalPoints < 10) return MotionState::UNKNOWN;
    
    const double FLYING_VERT_SPEED_THRESHOLD = 5.0;
    const double FLYING_SPEED_THRESHOLD = 100.0;
    const double FLYING_VERT_ACCEL_THRESHOLD = 5.0;
    
    if (m_maxVerticalSpeed > FLYING_VERT_SPEED_THRESHOLD ||
        m_maxSpeed > FLYING_SPEED_THRESHOLD ||
        m_maxVerticalAccel > FLYING_VERT_ACCEL_THRESHOLD) {
        return MotionState::FLYING;
    }
    
    return MotionState::GROUND;
}

QString ResultStatistics::getMotionStateString() const
{
    switch (getMotionState()) {
        case MotionState::FLYING:
            return "飞行模式";
        case MotionState::GROUND:
            return "车载/行人模式";
        case MotionState::UNKNOWN:
        default:
            return "未知模式";
    }
}

double ResultStatistics::getFixedRate() const
{
    if (m_totalPoints == 0) return 0.0;
    return static_cast<double>(getPointsByQuality(1)) / m_totalPoints * 100.0;
}

double ResultStatistics::getFloatRate() const
{
    if (m_totalPoints == 0) return 0.0;
    return static_cast<double>(getPointsByQuality(2)) / m_totalPoints * 100.0;
}

double ResultStatistics::getSingleRate() const
{
    if (m_totalPoints == 0) return 0.0;
    return static_cast<double>(getPointsByQuality(5)) / m_totalPoints * 100.0;
} 