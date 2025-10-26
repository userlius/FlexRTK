/*****************************************************************
* @file:      resultstatistics.h
* @author:    [Huichao Liu]
* @date:      2025-10-26
* @copyright: Copyright (c) 2025, [FlexRTK], All Rights Reserved.
* @official account: [不知名的导航员]
* @brief:     
******************************************************************/
#ifndef RESULTSTATISTICS_H
#define RESULTSTATISTICS_H

#include <QMap>
#include <QString>
#include <cmath>

enum class MotionState {
    UNKNOWN,
    FLYING,
    GROUND
};

class ResultStatistics {
public:
    ResultStatistics();
    void reset();
    void addResult(double lat, double lon, double height, double vEast, double vNorth, double vUp, int quality, int satellites);
    int getTotalPoints() const;
    int getPointsByQuality(int quality) const;
    double getMeanHeight() const;
    double getStdDevHeight() const;
    double getMeanSpeed() const;
    double getMaxSpeed() const;
    double getVerticalSpeed() const;
    QMap<int, int> getQualityDistribution() const;
    QMap<int, int> getSatelliteDistribution() const;
    
    MotionState getMotionState() const;
    QString getMotionStateString() const;
    
    double getFixedRate() const;
    double getFloatRate() const;
    double getSingleRate() const;

private:
    int m_totalPoints = 0;
    QMap<int, int> m_qualityPoints;
    QMap<int, int> m_satelliteDistribution;
    double m_sumHeight = 0.0;
    double m_sumHeightSquared = 0.0;
    double m_sumSpeed = 0.0;
    double m_maxSpeed = 0.0;
    double m_sumVerticalSpeed = 0.0;
    double m_maxVerticalSpeed = 0.0;
    double m_maxVerticalAccel = 0.0;
    double m_prevVerticalSpeed = 0.0;
    bool m_firstPoint = true;
};

#endif 