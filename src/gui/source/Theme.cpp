#include "gui/headers/Theme.h"
#include <QApplication>
#include <QFont>
#include <QString>
#include <QStringList>

void Theme::apply(QApplication& app) {
                                                                                 
    QFont font;
    font.setFamilies({"Source Serif 4", "Georgia", "Times New Roman"});
    font.setPointSize(11);
    QApplication::setFont(font);

    app.setStyleSheet(QString::fromUtf8(R"qss(
QWidget { background-color: #F4EDE0; color: #2B2118; }
QLabel { background: transparent; }
QCheckBox { background: transparent; }

QLabel#brand { font-family: 'Playfair Display', 'Georgia', 'Times New Roman', serif; font-size: 28px;
               font-weight: 700; color: #7A1F2B; }
QLabel#tagline { color: #6B5B4B; font-size: 12px; }
QLabel#userChip { color: #6B5B4B; padding: 4px 10px; border: 1px solid #D9CBB3; border-radius: 3px;
                  background-color: #FBF7EE; }
QFrame#header { background-color: #F4EDE0; border-bottom: 1px solid #D9CBB3; }

QTabWidget::pane { border: 1px solid #D9CBB3; background-color: #F4EDE0; top: -1px; }
QTabBar::tab { background: transparent; color: #6B5B4B; padding: 10px 16px; margin-right: 2px;
               border-bottom: 3px solid transparent; font-weight: 600; }
QTabBar::tab:selected { color: #7A1F2B; border-bottom: 3px solid #7A1F2B; }
QTabBar::tab:hover:!selected { color: #2B2118; }

QTableView { background-color: #FBF7EE; alternate-background-color: #F6EFE1; gridline-color: #E4D8C2;
             border: 1px solid #D9CBB3; selection-background-color: #E9D3CF; selection-color: #2B2118; }
QHeaderView::section { background-color: #EFE6D3; color: #6B5B4B; padding: 8px 6px; border: none;
                       border-bottom: 1px solid #D9CBB3; font-weight: 700; }
QTableCornerButton::section { background-color: #EFE6D3; border: none; }

QPushButton { background-color: transparent; color: #7A1F2B; border: 1px solid #7A1F2B; border-radius: 3px;
              padding: 6px 14px; font-weight: 600; }
QPushButton:hover { background-color: #EFDCD8; }
QPushButton:pressed { background-color: #E4C9C4; }
QPushButton:disabled { color: #A89B8B; border-color: #CFC3B0; }
QPushButton[primary="true"] { background-color: #7A1F2B; color: #FBF7EE; padding: 8px 20px; }
QPushButton[primary="true"]:hover { background-color: #8F2633; }
QPushButton[primary="true"]:pressed { background-color: #651823; }
QPushButton[primary="true"]:disabled { background-color: #CFC3B0; color: #F4EDE0; border-color: #CFC3B0; }

QLineEdit, QSpinBox, QDoubleSpinBox, QDateEdit, QComboBox, QTextEdit, QPlainTextEdit, QTextBrowser {
    background-color: #FBF7EE; border: 1px solid #D9CBB3; border-radius: 3px; padding: 5px 8px;
    selection-background-color: #7A1F2B; selection-color: #FBF7EE; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateEdit:focus, QComboBox:focus { border: 1px solid #7A1F2B; }
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { color: #A89B8B; background-color: #F0E9DB; }
QComboBox QAbstractItemView { background-color: #FBF7EE; border: 1px solid #D9CBB3;
                              selection-background-color: #7A1F2B; selection-color: #FBF7EE; }
QComboBox::drop-down { border: none; width: 22px; }

QGroupBox { border: 1px solid #D9CBB3; border-radius: 4px; margin-top: 16px; padding-top: 10px; }
QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #7A1F2B; font-weight: 700; }

QMenuBar { background-color: #EFE6D3; }
QMenuBar::item { padding: 6px 12px; background: transparent; }
QMenuBar::item:selected { background-color: #E4D8C2; }
QMenu { background-color: #FBF7EE; border: 1px solid #D9CBB3; }
QMenu::item { padding: 6px 26px; }
QMenu::item:selected { background-color: #7A1F2B; color: #FBF7EE; }
QMenu::separator { height: 1px; background: #D9CBB3; margin: 4px 8px; }
QStatusBar { background-color: #EFE6D3; color: #6B5B4B; }

QProgressBar { border: 1px solid #D9CBB3; border-radius: 3px; background-color: #FBF7EE; text-align: center; }
QProgressBar::chunk { background-color: #7A1F2B; }

QScrollBar:vertical { background: #F4EDE0; width: 12px; margin: 0; }
QScrollBar::handle:vertical { background: #D9CBB3; border-radius: 5px; min-height: 24px; }
QScrollBar::handle:vertical:hover { background: #BFA98A; }
QScrollBar:horizontal { background: #F4EDE0; height: 12px; margin: 0; }
QScrollBar::handle:horizontal { background: #D9CBB3; border-radius: 5px; min-width: 24px; }
QScrollBar::handle:horizontal:hover { background: #BFA98A; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }

QToolTip { background-color: #FBF7EE; color: #2B2118; border: 1px solid #D9CBB3; padding: 4px; }
QMessageBox QLabel { color: #2B2118; }
)qss"));
}
