#pragma once
#include <QString>

inline QString appStyleSheet()
{
    return R"(
        QWidget {
            background-color: #0f172a;
            color: #e5e7eb;
            font-family: Segoe UI, Arial;
            font-size: 13px;
        }
        QLineEdit, QTextEdit, QComboBox {
            background-color: #111827;
            color: #f9fafb;
            border: 1px solid #334155;
            border-radius: 8px;
            padding: 8px;
        }
        QPushButton {
            background-color: #2563eb;
            color: white;
            border: none;
            border-radius: 8px;
            padding: 8px 12px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #1d4ed8;
        }
        QPushButton:pressed {
            background-color: #1e40af;
        }
        QPushButton#secondaryButton {
            background-color: #334155;
        }
        QPushButton#dangerButton {
            background-color: #dc2626;
        }
        QPushButton#successButton {
            background-color: #16a34a;
        }
        QFrame#card {
            background-color: #111827;
            border: 1px solid #1f2937;
            border-radius: 14px;
        }
        QLabel#title {
            font-size: 24px;
            font-weight: 800;
            color: #ffffff;
        }
        QLabel#sectionTitle {
            font-size: 18px;
            font-weight: 700;
            color: #ffffff;
        }
        QLabel#muted {
            color: #94a3b8;
        }
        QScrollArea {
            border: none;
        }
        QTabWidget::pane {
            border: none;
        }
        QTabBar::tab {
            background-color: #111827;
            color: #cbd5e1;
            padding: 9px 16px;
            border-radius: 8px;
            margin-right: 6px;
        }
        QTabBar::tab:selected {
            background-color: #2563eb;
            color: white;
        }
    
QScrollArea {
    border: none;
    background: transparent;
}

QScrollArea QWidget {
    background: transparent;
}

QScrollBar:horizontal {
    height: 0px;
    background: transparent;
}

QScrollBar::handle:horizontal {
    background: transparent;
}
)";
}
