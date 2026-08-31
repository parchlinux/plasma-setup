# SPDX-FileCopyrightText: 2026 Parch Linux
#
# SPDX-License-Identifier: GPL-2.0-or-later

ecm_add_qml_module(plasmasetup_bootcutil
    URI "org.kde.plasmasetup.bootcutil"
    GENERATE_PLUGIN_SOURCE
    SOURCES
        bootcutil.cpp
        bootcutil.h
)

target_link_libraries(plasmasetup_bootcutil PRIVATE
    Qt::Core
    Qt::Qml
    KF6::I18n
)

ecm_finalize_qml_module(plasmasetup_bootcutil)
