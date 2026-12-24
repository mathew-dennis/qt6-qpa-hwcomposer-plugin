/****************************************************************************
**
** Copyright (C) 2013 Digia Plc and/or its subsidiary(-ies).
** Contact: http://www.qt-project.org/legal
**
** Based on qeglfshooks_stub.cpp, part of the plugins of the Qt Toolkit.
**
** Copyright (C) 2013 Jolla Ltd.
** Contact: Thomas Perl <thomas.perl@jolla.com>
**
** This file is part of the hwcomposer plugin.
**
** $QT_BEGIN_LICENSE:LGPL$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and Digia.  For licensing terms and
** conditions see http://qt.digia.com/licensing.  For further information
** use the contact form at http://qt.digia.com/contact-us.
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** In addition, as a special exception, Digia gives you certain additional
** rights.  These rights are described in the Digia Qt LGPL Exception
** version 1.1, included in the file LGPL_EXCEPTION.txt in this package.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
**
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include "hwcomposer_context.h"

#include "qeglfscontext.h"
#include "qeglfswindow.h"
#include "hwcomposer_screeninfo.h"
#include "hwcomposer_backend.h"

#include <qcoreapplication.h>
#include <utility>

QT_BEGIN_NAMESPACE

HwComposerContext::HwComposerContext()
    : info(NULL)
    , backend(NULL)
    , m_primaryDisplayId(0)
    , display_off(false)
    , window_created(false)
    , fps(0)
{
    // This actually opens the hwcomposer device
    backend = HwComposerBackend::create();
    HWC_PLUGIN_ASSERT_NOT_NULL(backend);
    m_primaryDisplayId = backend->primaryDisplayId();

    fps = backend->refreshRate();

    info = new HwComposerScreenInfo(backend);
    
    udevInstance = udev_new();
}

HwComposerContext::~HwComposerContext()
{
    // Properly clean up hwcomposer backend
    HwComposerBackend::destroy(backend);

    // Free framebuffer device parameters info
    delete info;
}

EGLNativeDisplayType HwComposerContext::platformDisplay() const
{
    return backend->display();
}

QSizeF HwComposerContext::physicalScreenSize() const
{
    return info->physicalScreenSize();
}

int HwComposerContext::screenDepth() const
{
    return info->screenDepth();
}

QSize HwComposerContext::screenSize() const
{
    return info->screenSize();
}

QSize HwComposerContext::screenSize(uint64_t displayId) const
{
    if (displayId == m_primaryDisplayId)
        return info->screenSize();

    int width = 0;
    int height = 0;
    float physicalWidth = 0;
    float physicalHeight = 0;
    if (!backend->getScreenSizesForDisplay(displayId, &width, &height,
                                           &physicalWidth, &physicalHeight))
        return QSize();
    return QSize(width, height);
}

QSizeF HwComposerContext::physicalScreenSize(uint64_t displayId) const
{
    if (displayId == m_primaryDisplayId)
        return info->physicalScreenSize();

    int width = 0;
    int height = 0;
    float physicalWidth = 0;
    float physicalHeight = 0;
    if (!backend->getScreenSizesForDisplay(displayId, &width, &height,
                                           &physicalWidth, &physicalHeight))
        return QSizeF();
    return QSizeF(physicalWidth, physicalHeight);
}

qreal HwComposerContext::refreshRate(uint64_t displayId) const
{
    return backend->refreshRateForDisplay(displayId);
}

void HwComposerContext::setDisplayPowerState(uint64_t displayId, bool on)
{
    if (displayId == m_primaryDisplayId) {
        sleepDisplay(!on);
        return;
    }

    if (on)
        m_sleepingDisplays.remove(displayId);
    else
        m_sleepingDisplays.insert(displayId);
    backend->setPowerStateForDisplay(displayId, on);
}

uint64_t HwComposerContext::primaryDisplayId() const
{
    return m_primaryDisplayId;
}

bool HwComposerContext::hasDisplay(uint64_t displayId) const
{
    return !screenSize(displayId).isEmpty();
}

void HwComposerContext::setHotplugCallback(
    std::function<void(uint64_t, bool, bool)> callback)
{
    backend->setHotplugCallback(std::move(callback));
}

QList<uint64_t> HwComposerContext::connectedDisplayIds() const
{
    return backend->connectedDisplayIds();
}

QSurfaceFormat HwComposerContext::surfaceFormatFor(const QSurfaceFormat &inputFormat) const
{
    QSurfaceFormat newFormat = inputFormat; 
    if (screenDepth() == 16) {
        newFormat.setRedBufferSize(5);
        newFormat.setGreenBufferSize(6);
        newFormat.setBlueBufferSize(5);
    } else {
        newFormat.setStencilBufferSize(8);
        newFormat.setAlphaBufferSize(8);
        newFormat.setRedBufferSize(8);
        newFormat.setGreenBufferSize(8);
        newFormat.setBlueBufferSize(8);
    }

    return newFormat;
}

EGLNativeWindowType HwComposerContext::createNativeWindow(const QSurfaceFormat &format,
                                                          uint64_t displayId,
                                                          QSize size)
{
    Q_UNUSED(format);

    if (window_created && !backend->supportsMultipleDisplays()) {
        HWC_PLUGIN_FATAL("There can only be one window, someone tried to create more.");
    }

    if (m_windowDisplays.contains(displayId)) {
        qWarning("QPA-HWC: A native window already exists for display %llu, "
                 "refusing to create a second one",
                 static_cast<unsigned long long>(displayId));
        return EGLNativeWindowType{};
    }

    EGLNativeWindowType window = backend->createWindowForDisplay(displayId, size.width(), size.height());
    if (window) {
        window_created = true;
        m_windowDisplays.insert(displayId);
        m_windowToDisplay.insert(window, displayId);
    }
    return window;
}

void HwComposerContext::forgetDisplayWindows(uint64_t displayId)
{
    m_windowDisplays.remove(displayId);
    m_sleepingDisplays.remove(displayId);
    for (auto it = m_windowToDisplay.begin(); it != m_windowToDisplay.end();) {
        if (it.value() == displayId)
            it = m_windowToDisplay.erase(it);
        else
            ++it;
    }
}

void HwComposerContext::destroyNativeWindow(EGLNativeWindowType window)
{
    // Display id 0 is a valid (primary) id, so key off the map itself
    // rather than testing the value.
    if (m_windowToDisplay.contains(window))
        m_windowDisplays.remove(m_windowToDisplay.take(window));
    return backend->destroyWindow(window);
}

void HwComposerContext::swapToWindow(QEglFSContext *context, QPlatformSurface *surface)
{
    // Windows on active external displays keep presenting while the primary
    // display is off; skip swaps only for displays that are powered off.
    if (display_off || !m_sleepingDisplays.isEmpty()) {
        // winId() is WId(m_window); cast back (integer or pointer type).
        const EGLNativeWindowType nativeWindow =
            (EGLNativeWindowType)static_cast<QEglFSWindow *>(surface)->winId();
        const uint64_t displayId =
            m_windowToDisplay.value(nativeWindow, m_primaryDisplayId);
        if ((displayId == m_primaryDisplayId && display_off)
            || m_sleepingDisplays.contains(displayId)) {
            qWarning("Swap requested while display is off");
            return;
        }
    }

    EGLDisplay egl_display = context->eglDisplay();
    EGLSurface egl_surface = context->eglSurfaceForPlatformSurface(surface);
    return backend->swap(egl_display, egl_surface);
}

void HwComposerContext::sleepDisplay(bool sleep)
{
    if (display_off == sleep)
        return;

	struct udev_device *udevDevice = udev_device_new_from_syspath(
        udevInstance, "/sys/class/leds/lcd-backlight");
    if (sleep) {
        if (udevDevice) {
            restoreBrightness = QString(
                udev_device_get_sysattr_value(
                    udevDevice, "brightness"))
                .toInt();
            if (restoreBrightness == 0)
                restoreBrightness = QString(
                    udev_device_get_sysattr_value(
                        udevDevice, "max_brightness"))
                    .toInt();
            udev_device_set_sysattr_value(
                udevDevice, "brightness",
                std::to_string(0).c_str());
        }
        qDebug() << "sleepDisplay:" << restoreBrightness << "> 0";
        display_off = true;
    }

    backend->sleepDisplay(sleep);

    if (!sleep) {
        if (udevDevice && restoreBrightness > 0)
            udev_device_set_sysattr_value(
                udevDevice, "brightness",
                std::to_string(restoreBrightness).c_str());
        qDebug() << "unsleepDisplay: 0 >" << restoreBrightness;
        display_off = false;
    }

    if (udevDevice)
        udev_device_unref(udevDevice);
}

qreal HwComposerContext::refreshRate() const
{
    return fps;
}

bool HwComposerContext::requestUpdate(QEglFSWindow *window)
{
    if (backend)
        return backend->requestUpdate(window);
    return false;
}

QT_END_NAMESPACE
