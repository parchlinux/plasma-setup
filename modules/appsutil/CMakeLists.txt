# SPDX-FileCopyrightText: 2026 Parch Linux
#
# SPDX-License-Identifier: GPL-2.0-or-later

ecm_add_qml_module(plasmasetup_appsutil
    URI "org.kde.plasmasetup.appsutil"
    GENERATE_PLUGIN_SOURCE
    SOURCES
        appsutil.cpp
        appsutil.h
)

target_link_libraries(plasmasetup_appsutil PRIVATE
    Qt::Core
    Qt::Qml
    KF6::I18n
)

ecm_finalize_qml_module(plasmasetup_appsutil)
