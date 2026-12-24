/****************************************************************************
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

#ifndef HWCOMPOSER_BACKEND_V20_H
#define HWCOMPOSER_BACKEND_V20_H

#ifdef HWC_PLUGIN_HAVE_HWCOMPOSER1_API

#include "hwcomposer_backend.h"
// libhybris access to the native hwcomposer window
#include <hwcomposer_window.h>

#include <hybris/hwc2/hwc2_compatibility_layer.h>

#include <QObject>
#include <QBasicTimer>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QWindow>

class HwcProcs_v20;
class HWC2Window;

class HwComposerBackend_v20 : public QObject, public HwComposerBackend {
public:
    HwComposerBackend_v20(hw_module_t *hwc_module, void *libminisf);
    virtual ~HwComposerBackend_v20();

    virtual EGLNativeDisplayType display();
    virtual EGLNativeWindowType createWindow(int width, int height);
    virtual EGLNativeWindowType createWindowForDisplay(uint64_t displayId, int width, int height);
    virtual void destroyWindow(EGLNativeWindowType window);
    virtual void swap(EGLNativeDisplayType display, EGLSurface surface);
    virtual void sleepDisplay(bool sleep);
    virtual float refreshRate();
    virtual bool getScreenSizes(int *width, int *height, float *physical_width, float *physical_height);
    virtual uint64_t primaryDisplayId() const;
    virtual bool supportsMultipleDisplays() const { return true; }
    virtual bool getScreenSizesForDisplay(uint64_t displayId, int *width, int *height,
                                          float *physical_width, float *physical_height);
    virtual float refreshRateForDisplay(uint64_t displayId);
    virtual void setPowerStateForDisplay(uint64_t displayId, bool on);
    virtual void setHotplugCallback(HotplugCallback callback);
    virtual QList<uint64_t> connectedDisplayIds() const;

    virtual bool requestUpdate(QEglFSWindow *window) Q_DECL_OVERRIDE;

    void timerEvent(QTimerEvent *) Q_DECL_OVERRIDE;
    void handleVSyncEvent();
    bool event(QEvent *e) Q_DECL_OVERRIDE;

    void onHotplugReceived(int32_t sequenceId, hwc2_display_t display,
                           bool connected, bool primaryDisplay);

    static int composerSequenceId;

private:
    hwc2_compat_display_t *displayForId(uint64_t displayId);
    bool selectVsyncDisplayId(uint64_t *displayId) const;
    bool armVsync();
    void disableActiveVsync();

    hwc2_compat_device_t* hwc2_device;
    hwc2_compat_display_t* hwc2_primary_display;
    QHash<uint64_t, hwc2_compat_display_t *> hwc2_displays;
    QSet<uint64_t> m_connectedDisplays;
    QSet<uint64_t> m_sleepingDisplays;
    QSet<uint64_t> m_noVsyncDisplays;
    QMultiHash<uint64_t, HWC2Window *> m_windows;
    HotplugCallback m_hotplugCallback;

    bool m_displayOff;
    uint64_t m_vsyncDisplayId;
    bool m_hasVsyncDisplay;
    bool m_vsyncReceived;
    QBasicTimer m_deliverUpdateTimeout;
    QBasicTimer m_vsyncTimeout;
    QList<QPointer<QWindow>> m_pendingUpdate;
    HwcProcs_v20 *procs;
};

#endif /* HWC_PLUGIN_HAVE_HWCOMPOSER1_API */

#endif /* HWCOMPOSER_BACKEND_V11_H */
