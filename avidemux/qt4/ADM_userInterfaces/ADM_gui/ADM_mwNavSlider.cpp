
/***************************************************************************
Custom slider
***************************************************************************/

/***************************************************************************
*                                                                         *
*   This program is free software; you can redistribute it and/or modify  *
*   it under the terms of the GNU General Public License as published by  *
*   the Free Software Foundation; either version 2 of the License, or     *
*   (at your option) any later version.                                   *
*                                                                         *
***************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include "ADM_inttype.h"
#include <QPainter>
#include <QSlider>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QWheelEvent>
#include "ADM_mwNavSlider.h"
#include "ADM_assert.h"
#include "ADM_default.h"
/**
    \fn ADM_QSlider
*/
ADM_mwNavSlider::ADM_mwNavSlider(QWidget *parent) : ADM_flyNavSlider(parent)
{
    segments = NULL;
    numOfSegments = 0;
}
/**
    \fn dtor
*/
ADM_mwNavSlider::~ADM_mwNavSlider()
{
    if (segments)
        delete [] segments;
    segments = NULL;
}
/**
    \fn drawCutPoints
*/
void ADM_mwNavSlider::drawCutPoints(void)
{
    if (!segments || numOfSegments < 2 || !totalDuration)
        return;

    int pos, prevpos;
    prevpos = -1;
    QPainter painter(this);
    for (uint32_t i=1; i<numOfSegments; i++)
    {
        if (segments[i] == ADM_NO_PTS)
            continue;
        pos = (int)(((double)segments[i] * width()) / (double)totalDuration);
        if (pos < 1) pos = 1;
        if (pos > width() - 1) pos = width() - 1;
        if (pos == prevpos)
            painter.setPen(Qt::darkMagenta);
        else
            painter.setPen(Qt::red);
        prevpos = pos;

        if(layoutDirection() == Qt::LeftToRight)
            painter.drawLine(pos, 1, pos, height() - 3);
        else
            painter.drawLine(width() - pos, 1, width() - pos, height() - 3);
    }
}

/**
    \fn drawSaveRanges
*/
void ADM_mwNavSlider::drawSaveRanges(void)
{
    if (saveRanges.empty() || !totalDuration)
        return;

    QStyleOptionSlider option;
    initStyleOption(&option);
    QRect groove = style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, this);
    if (!groove.isValid() || groove.height() <= 0)
        groove = QRect(0, height() / 2 - 3, width(), 6);

    QRect highlight = groove.adjusted(0, -3, 0, 3);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(46, 160, 67, 110));

    for (uint32_t i = 0; i < saveRanges.size(); i++)
    {
        uint64_t start = saveRanges[i].first;
        uint64_t end = saveRanges[i].second;
        if (start > end)
        {
            uint64_t tmp = start;
            start = end;
            end = tmp;
        }
        if (start >= totalDuration)
            continue;
        if (end > totalDuration)
            end = totalDuration;
        if (start >= end)
            continue;

        int x1 = (int)(((double)start * width()) / (double)totalDuration);
        int x2 = (int)(((double)end * width()) / (double)totalDuration);
        if (layoutDirection() != Qt::LeftToRight)
        {
            int rx1 = width() - x2;
            int rx2 = width() - x1;
            x1 = rx1;
            x2 = rx2;
        }
        if (x2 <= x1)
            x2 = x1 + 2;
        QRect rangeRect(x1, highlight.top(), x2 - x1, highlight.height());
        painter.drawRoundedRect(rangeRect, 3, 3);
    }
}

/**
    \fn paintEvent
*/
void ADM_mwNavSlider::paintEvent(QPaintEvent *event)
{
    QSlider::paintEvent(event);

    drawSaveRanges();
    drawSelection();
    drawCutPoints();
}
/**
    \fn setMarkerA
*/
void ADM_mwNavSlider::setMarkerA(uint64_t frameIndex)
{
    setMarkers(frameIndex, markerBTime);
}
/**
    \fn setMarkerB
*/
void ADM_mwNavSlider::setMarkerB(uint64_t frameIndex)
{
    setMarkers(markerATime, frameIndex);
}
/**
    \fn setMarkers
*/
void ADM_mwNavSlider::setMarkers(uint64_t frameIndexA, uint64_t frameIndexB)
{
    if (frameIndexA > totalDuration)
        printf("[ADM_QSlider] Marker A is out of bounds (%" PRIu64", %" PRIu64")\n", markerATime, totalDuration);
    else if (frameIndexB > totalDuration)
        printf("[ADM_QSlider] Marker B is out of bounds (%" PRIu64", %" PRIu64")\n", markerBTime, totalDuration);
    else
    {
        markerATime = frameIndexA;
        markerBTime = frameIndexB;

        repaint();
    }
}
/**
    \fn setTotalDuration
*/
void ADM_mwNavSlider::setTotalDuration(uint64_t duration)
{
    totalDuration = duration;
    repaint();
}
/**
    \fn setSegments
*/
void ADM_mwNavSlider::setSegments(uint32_t numOfSegs, uint64_t * segPts)
{
    if (segments)
        delete [] segments;
    segments = new uint64_t[numOfSegs];
    for (uint32_t i=0; i<numOfSegs; i++)
        segments[i] = segPts[i];
    numOfSegments = numOfSegs;
}
/**
    \fn setSaveRanges
*/
void ADM_mwNavSlider::setSaveRanges(const std::vector<std::pair<uint64_t, uint64_t> > &ranges)
{
    saveRanges = ranges;
    repaint();
}
/*
    \fn wheelEvent
 */
void ADM_mwNavSlider::wheelEvent(QWheelEvent *e)
{
#if QT_VERSION < QT_VERSION_CHECK(5,0,0)
    //printf("Wheel : %d\n",e->delta());
    emit sliderAction(e->delta());
#else
    emit sliderAction(e->angleDelta().ry());
#endif
}
//EOF
