#pragma once

#include <algorithm>
                                                                                  
                                                                                
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QString>
#include "core/headers/Utils.h"
#include "gui/headers/QtOwnership.h"

namespace InputRules {

inline void applyPattern(QLineEdit* edit, const char* pattern, int maxLength) {
    edit->setValidator(makeQtOwned<QRegularExpressionValidator>(edit,
        QRegularExpression(QString::fromUtf8(pattern))));
    edit->setMaxLength(maxLength);
}

                                                                                   
inline void nameField(QLineEdit* edit, int maxLength = 40) {
    applyPattern(edit, R"re([A-Za-zА-Яа-яЁё\-' ]*)re", maxLength);
}

                                                                     
inline void titleField(QLineEdit* edit) {
    applyPattern(edit, R"re([A-Za-zА-Яа-яЁё0-9 .,:;!?'"«»()+#&/–—\-]*)re", 150);
}

inline void emailField(QLineEdit* edit) {
    applyPattern(edit, R"re([A-Za-z0-9._%+@\-]*)re", 50);
}

inline void phoneField(QLineEdit* edit) {
    applyPattern(edit, R"re([0-9+()\- ]*)re", 20);
}

                                                                    
inline bool isValidEmail(const QString& s) { return util::isValidEmail(s.toStdString()); }

                                                                                         
                                                           
inline bool isValidPhone(const QString& s) { return util::isValidPhone(s.toStdString()); }

inline void loginField(QLineEdit* edit) { applyPattern(edit, R"re([\p{L}\p{N}._\-]*)re", 30); }

                                                      
inline bool isValidTitle(const QString& s) {
    return std::ranges::any_of(s, [](QChar character) {
        return character.isLetterOrNumber();
    });
}

}                        
